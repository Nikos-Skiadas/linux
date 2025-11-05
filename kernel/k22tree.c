// SPDX-License-Identifier: GPL-2.0
#include <linux/syscalls.h>
#include <linux/kernel.h>
#include <linux/uaccess.h>     // For copy_from_user / copy_to_user
#include <linux/sched/signal.h> // For thread_group_leader
#include <linux/rcupdate.h>     // For RCU locks
#include <linux/sched/task.h>   // For get_task_comm
#include <uapi/linux/k22info.h> // Our custom struct header

/**
 * @brief Recursive DFS helper function to traverse the process tree.
 *
 * @param task          The current task_struct being processed.
 * @param buf           The user-space buffer.
 * @param entries_written Pointer to the count of entries successfully written.
 * @param total_found   Pointer to the total count of processes found.
 * @param max_entries   The maximum number of entries the user buffer can hold.
 * @param copy_failed   Flag to indicate if a copy_to_user has failed.
 */

static void k22_dfs_recursive(struct task_struct *task,
                              struct k22info __user *buf,
                              int *entries_written,
                              int *total_found,
                              int max_entries,
                              int *copy_failed)
{
    struct task_struct *child_task;
    struct k22info k_info; // Local kernel-space buffer

    // If a copy has already failed, just keep counting processes
    // but don't try to write any more data.
    if (*copy_failed) {
        if (!thread_group_leader(task))
            return;
        
        (*total_found)++;
        
        // We still need to recurse to count all children
        rcu_read_lock();
        list_for_each_entry_rcu(child_task, &task->children, sibling) {
            k22_dfs_recursive(child_task, buf, entries_written, total_found, max_entries, copy_failed);
        }
        rcu_read_unlock();
        return;
    }

    // 1. Process only thread group leaders (i.e., processes)
    if (!thread_group_leader(task)) {
        return;
    }

    // --- 2. Process this node (Pre-order) ---
    (*total_found)++;

    // 3. Only proceed if we have space in the user buffer
    if (*entries_written < max_entries) {

        // --- 4. Read data *INSIDE* RCU lock ---
        // This is the critical read-only section
        rcu_read_lock();

        get_task_comm(k_info.comm, task);
        k_info.pid = task->pid;
        k_info.nvcsw = task->nvcsw;
        k_info.nivcsw = task->nivcsw;
        k_info.start_time = task->start_time;

        k_info.parent_pid = (task->real_parent) ? task->real_parent->pid : 0;

        struct task_struct *youngest_child = list_first_entry_or_null(&task->children, struct task_struct, sibling);
        k_info.first_child_pid = (youngest_child) ? youngest_child->pid : 0;

        k_info.next_sibling_pid = 0;
        if (task->real_parent && !list_is_last(&task->sibling, &task->real_parent->children)) {
            struct task_struct *sibling_task = list_next_entry(task, sibling);
            if (sibling_task)
                k_info.next_sibling_pid = sibling_task->pid;
        }
        
        // --- 5. Release lock *BEFORE* blocking operation ---
        rcu_read_unlock();

        // --- 6. Copy to user-space (This can block/sleep) ---
        if (copy_to_user(&buf[*entries_written], &k_info, sizeof(struct k22info))) {
            *copy_failed = 1; // Set the flag on failure
        } else {
            (*entries_written)++; // Success!
        }

    } // End of 'if (*entries_written < max_entries)'

    // --- 7. Recurse into children (must be under RCU lock) ---
    rcu_read_lock();
    list_for_each_entry_rcu(child_task, &task->children, sibling) {
        k22_dfs_recursive(child_task, buf, entries_written, total_found, max_entries, copy_failed);
    }
    rcu_read_unlock();
}


/*
 * Main syscall implementation
 */
SYSCALL_DEFINE2(k22tree, struct k22info __user *, buf, int __user *, ne)
{
    int user_ne;
    int total_processes_found = 0;
    int processes_written = 0;
    int copy_failed = 0; // Our new failure flag
    int ret = 0;

    // --- 1. Argument Validation ---
    if (buf == NULL || ne == NULL)
        return -EINVAL;
    
    if (copy_from_user(&user_ne, ne, sizeof(int)))
        return -EFAULT;
    
    if (user_ne < 1)
        return -EINVAL;

    // --- 2. Start DFS Traversal ---
    // No lock here; the recursive function handles its own locks.
    k22_dfs_recursive(&init_task, buf, &processes_written, &total_processes_found, user_ne, &copy_failed);

    // --- 3. Set Return Value ---
    if (copy_failed) {
        // A copy_to_user failed midway.
        ret = -EFAULT;
    } else if (total_processes_found < user_ne) {
        // Finished, everything fit. Update user's 'ne'.
        if (copy_to_user(ne, &total_processes_found, sizeof(int))) {
            ret = -EFAULT;
        } else {
            ret = total_processes_found;
        }
    } else {
        // Buffer was full (or exactly full).
        ret = total_processes_found;
    }

    return ret;
}
