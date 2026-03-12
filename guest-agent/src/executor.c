/*
 * executor.c — Fork and execute commands, capture stdout/stderr.
 */

#include "executor.h"
#include "protocol.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/wait.h>

int exec_start(const char *id, const char *command, exec_handle_t *handle)
{
    int stdout_pipe[2];
    int stderr_pipe[2];

    if (pipe(stdout_pipe) < 0 || pipe(stderr_pipe) < 0)
        return -1;

    pid_t pid = fork();
    if (pid < 0) {
        close(stdout_pipe[0]); close(stdout_pipe[1]);
        close(stderr_pipe[0]); close(stderr_pipe[1]);
        return -1;
    }

    if (pid == 0) {
        /* Child */
        close(stdout_pipe[0]);
        close(stderr_pipe[0]);
        dup2(stdout_pipe[1], STDOUT_FILENO);
        dup2(stderr_pipe[1], STDERR_FILENO);
        close(stdout_pipe[1]);
        close(stderr_pipe[1]);

        execl("/bin/sh", "sh", "-c", command, NULL);
        _exit(127);
    }

    /* Parent */
    close(stdout_pipe[1]);
    close(stderr_pipe[1]);

    /* Set non-blocking for polling */
    fcntl(stdout_pipe[0], F_SETFL, O_NONBLOCK);
    fcntl(stderr_pipe[0], F_SETFL, O_NONBLOCK);

    handle->pid = pid;
    handle->stdout_fd = stdout_pipe[0];
    handle->stderr_fd = stderr_pipe[0];
    strncpy(handle->id, id, PROTO_MAX_ID - 1);
    handle->id[PROTO_MAX_ID - 1] = '\0';

    return 0;
}

int exec_poll(exec_handle_t *handle, int proto_fd)
{
    char buf[PROTO_MAX_LINE];
    ssize_t n;
    int finished = 0;

    /* Read stdout */
    n = read(handle->stdout_fd, buf, sizeof(buf) - 1);
    if (n > 0) {
        buf[n] = '\0';
        proto_send_out(proto_fd, handle->id, buf, (size_t)n);
    } else if (n == 0) {
        finished++;
    }

    /* Read stderr */
    n = read(handle->stderr_fd, buf, sizeof(buf) - 1);
    if (n > 0) {
        buf[n] = '\0';
        proto_send_err(proto_fd, handle->id, buf, (size_t)n);
    } else if (n == 0) {
        finished++;
    }

    /* Both pipes closed = process done */
    return (finished >= 2) ? 1 : 0;
}

int exec_wait(exec_handle_t *handle)
{
    int status = 0;
    waitpid(handle->pid, &status, 0);
    close(handle->stdout_fd);
    close(handle->stderr_fd);

    if (WIFEXITED(status))
        return WEXITSTATUS(status);
    if (WIFSIGNALED(status))
        return 128 + WTERMSIG(status);
    return -1;
}
