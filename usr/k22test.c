#include <stdio.h>
#include <stdlib.h>     // For malloc() and free()
#include <unistd.h>
#include <sys/syscall.h>
#include <errno.h>      // For perror()
#include <linux/k22info.h> // The header we installed with 'make headers_install'

// The syscall number we registered
#define __NR_k22tree 467

// We'll start by allocating space for this many entries
#define INITIAL_BUF_SIZE 100

/**
 * @brief Helper function to find a parent's PID in the stack.
 *
 * This function searches the stack backwards from the current 'top'
 * to find the PID of the parent. Because the kernel returns processes
 * in DFS order, the parent *must* be in the stack.
 *
 * @param stack The array of PIDs representing the current ancestry.
 * @param top   The current top index of the stack.
 * @param parent_pid The PID we are searching for.
 * @return The index (depth) of the parent, or -1 if not found.
 */
static int find_parent(int *stack, int top, int parent_pid)
{
    for (int i = top; i >= 0; i--) {
        if (stack[i] == parent_pid) {
            return i; // Found parent at depth 'i'
        }
    }
    // This should never happen if the kernel's DFS is correct
    return -1;
}

int main(void)
{
    struct k22info *buf = NULL; // Our buffer, starts as NULL
    int buf_size = INITIAL_BUF_SIZE;
    int total_procs = 0;
    int ne = 0; // The 'number of entries' we pass to the kernel

    printf("--- Starting k22test ---\n");

    // --- Part 1: Iterative Buffer Allocation ---
    // This loop will run until our buffer is large enough.
    for (;;) {
        // Allocate memory for the buffer
        buf = malloc(buf_size * sizeof(struct k22info));
        if (buf == NULL) {
            perror("Failed to malloc buffer");
            return 1;
        }

        // 'ne' tells the kernel the max entries our buffer can hold
        ne = buf_size;

        printf("- User-space buf. size: %d\n", buf_size);

        // Call our new system call
        total_procs = syscall(__NR_k22tree, buf, &ne);

        printf("- syscall return val:   %d\n", total_procs);

        // --- Check the result ---
        if (total_procs < 0) {
            // A real error occurred (e.g., -EFAULT)
            perror("Syscall error");
            free(buf);
            return 1;
        }

        if (total_procs <= ne) {
            // SUCCESS!
            // The kernel found 'total_procs' and they all fit.
            // 'ne' now holds the *actual* number written (or total_procs).
            // If they are equal, 'ne' wasn't updated, so we use total_procs.
            if (total_procs < ne) {
                // Kernel found fewer than our buffer size and updated 'ne'
                total_procs = ne;
            }
            printf("--- OK --- \n");
            break; // Exit the loop
        }

        // --- Buffer was too small ---
        // 'total_procs' holds the number we *need*.
        // Free the old buffer and loop again with a larger size.
        free(buf);
        buf_size = total_procs + 10; // +10 for safety
    }

    // --- Part 2: Printing the Tree ---
    // If we are here, 'buf' contains 'total_procs' entries in DFS order.

    // This stack will hold the PIDs of the current ancestry path
    int *stack = malloc(total_procs * sizeof(int));
    if (stack == NULL) {
        perror("Failed to malloc stack");
        free(buf);
        return 1;
    }
    int top = 0; // The stack pointer (current depth)

    printf("#comm,pid,ppid,fcldpid,nsblpid,nvcsw,nivcsw,stime\n");

    // Print the root process (index 0) specially
    struct k22info *p = &buf[0];
    printf("%s,%d,%d,%d,%d,%lu,%lu,%lu\n",
           p->comm, p->pid, p->parent_pid, p->first_child_pid,
           p->next_sibling_pid, p->nvcsw, p->nivcsw, p->start_time);
    
    // Add the root process (PID 0 or 1) to the stack
    stack[0] = p->pid;

    // Loop for all other processes
    for (int i = 1; i < total_procs; i++) {
        p = &buf[i];

        // Find the parent's position (depth) in the stack
        int p_pos = find_parent(stack, top, p->parent_pid);
        if (p_pos == -1) {
            // Should not happen, but good to check
            printf("Error: Parent %d not found in stack for child %d!\n", p->parent_pid, p->pid);
            // We can't determine depth, so just reset stack
            top = 0;
            stack[top] = p->pid;
        } else {
            // The new top is one level deeper than the parent
            top = p_pos + 1;
            stack[top] = p->pid; // Add current process to stack at its depth
        }

        // Print dashes (one for each level of depth 'top')
        for (int j = 0; j < top; j++) {
            printf("-");
        }

        // Print the process info
        printf("%s,%d,%d,%d,%d,%lu,%lu,%lu\n",
               p->comm, p->pid, p->parent_pid, p->first_child_pid,
               p->next_sibling_pid, p->nvcsw, p->nivcsw, p->start_time);
    }

    // --- Part 3: Cleanup ---
    free(buf);
    free(stack);
    return 0;
}