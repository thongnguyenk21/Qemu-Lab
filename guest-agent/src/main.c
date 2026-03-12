/*
 * guest-agent — Lightweight agent running inside QEMU guest VMs.
 *
 * Communicates with the host via virtio-serial.
 * Receives commands, executes them (optionally wrapped with debug tools),
 * and streams output + artifacts back to the host.
 *
 * Usage: guest-agent [device-path]
 *   Default device: /dev/virtio-ports/qemu-lab.0
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>

#include "protocol.h"
#include "executor.h"
#include "collector.h"

#define DEFAULT_DEVICE "/dev/virtio-ports/qemu-lab.0"
#define MAX_ACTIVE_CMDS 16

static volatile int running = 1;

static void signal_handler(int sig)
{
    (void)sig;
    running = 0;
}

static void setup_signals(void)
{
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = signal_handler;
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);
}

int main(int argc, char *argv[])
{
    const char *device = DEFAULT_DEVICE;
    if (argc > 1)
        device = argv[1];

    setup_signals();

    int fd = proto_open(device);
    if (fd < 0) {
        fprintf(stderr, "guest-agent: failed to open %s\n", device);
        return 1;
    }

    proto_send_ready(fd);
    fprintf(stderr, "guest-agent: ready on %s\n", device);

    exec_handle_t active[MAX_ACTIVE_CMDS];
    int active_count = 0;
    memset(active, 0, sizeof(active));

    while (running) {
        /* Poll active commands for output */
        for (int i = 0; i < active_count; i++) {
            int ret = exec_poll(&active[i], fd);
            if (ret != 0) {
                /* Command finished */
                int code = exec_wait(&active[i]);
                proto_send_exit(fd, active[i].id, code);
                /* Remove from active list */
                active[i] = active[active_count - 1];
                active_count--;
                i--;
            }
        }

        /* Check for new messages from host */
        message_t msg;
        int ret = proto_recv(fd, &msg);
        if (ret < 0)
            continue;

        switch (msg.type) {
        case MSG_CMD:
            if (active_count < MAX_ACTIVE_CMDS) {
                exec_start(msg.id, msg.payload, &active[active_count]);
                active_count++;
            } else {
                proto_send_err(fd, msg.id, "too many active commands",
                               strlen("too many active commands"));
                proto_send_exit(fd, msg.id, -1);
            }
            break;

        case MSG_GET:
            collect_file(fd, msg.id, msg.payload);
            break;

        case MSG_PUT:
            /* TODO: receive file from host */
            break;

        case MSG_PIN:
            proto_send_pong(fd);
            break;

        case MSG_UNKNOWN:
            break;
        }
    }

    proto_close(fd);
    fprintf(stderr, "guest-agent: shutting down\n");
    return 0;
}
