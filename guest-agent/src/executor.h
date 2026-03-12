#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "protocol.h"

/*
 * Execute commands received from the host.
 * Forks a child process, captures stdout/stderr,
 * and streams output back to host via protocol.
 */

typedef struct {
    pid_t pid;
    int stdout_fd;
    int stderr_fd;
    char id[PROTO_MAX_ID];
} exec_handle_t;

/* Execute a command asynchronously. Returns handle for monitoring. */
int exec_start(const char *id, const char *command, exec_handle_t *handle);

/* Poll for output from running command. Sends to host via proto_fd. */
int exec_poll(exec_handle_t *handle, int proto_fd);

/* Wait for command to finish. Returns exit code. */
int exec_wait(exec_handle_t *handle);

#endif /* EXECUTOR_H */
