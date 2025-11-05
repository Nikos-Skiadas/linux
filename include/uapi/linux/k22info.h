#ifndef _UAPI_LINUX_K22INFO_H
#define _UAPI_LINUX_K22INFO_H

#include <linux/types.h>

/*
 * \u0391\u03c5\u03c4\u03ae \u03b5\u03af\u03bd\u03b1\u03b9 \u03b7 \u03b4\u03bf\u03bc\u03ae \u03c0\u03bf\u03c5 \u03c3\u03c4\u03ad\u03bb\u03bd\u03bf\u03c5\u03bc\u03b5 \u03c3\u03c4\u03bf user-space
 * \u03b3\u03b9\u03b1 \u03ba\u03ac\u03b8\u03b5 \u03b4\u03b9\u03b5\u03c1\u03b3\u03b1\u03c3\u03af\u03b1 \u03c0\u03bf\u03c5 \u03b2\u03c1\u03af\u03c3\u03ba\u03bf\u03c5\u03bc\u03b5.
 */
struct k22info {
    char comm[64];                  /* name of the executable */
    pid_t pid;                      /* process ID */
    pid_t parent_pid;               /* parent process ID */
    pid_t first_child_pid;          /* PID of youngest child */
    pid_t next_sibling_pid;         /* PID of next sibling */
    unsigned long nvcsw;            /* number of voluntary context switches */
    unsigned long nivcsw;           /* number of involuntary context switches */
    unsigned long start_time;       /* monotonic start time in nanoseconds */
};

#endif /* _UAPI_LINUX_K22INFO_H */
