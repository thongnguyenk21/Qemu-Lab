#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stddef.h>
#include <stdint.h>

/*
 * Host ↔ Guest communication protocol over virtio-serial.
 *
 * Messages are line-based, terminated by '\n'.
 *
 * Host → Guest:
 *   CMD <id> <command>        Execute a command
 *   PUT <id> <path> <size>    Receive a file (followed by <size> bytes of data)
 *   GET <id> <path>           Send a file back to host
 *   PIN                       Ping (keepalive)
 *
 * Guest → Host:
 *   OUT <id> <data>           stdout from command
 *   ERR <id> <data>           stderr from command
 *   EXIT <id> <code>          Command exited with code
 *   FILE <id> <path> <size>   File transfer (followed by <size> bytes)
 *   PON                       Pong response
 *   RDY                       Agent ready
 */

#define PROTO_MAX_LINE   4096
#define PROTO_MAX_ID     32
#define PROTO_MAX_PATH   1024

typedef enum {
    MSG_CMD,
    MSG_PUT,
    MSG_GET,
    MSG_PIN,
    MSG_UNKNOWN
} msg_type_t;

typedef struct {
    msg_type_t type;
    char id[PROTO_MAX_ID];
    char payload[PROTO_MAX_LINE];
    uint64_t size;  /* for PUT: file size */
} message_t;

/* Open communication channel (virtio-serial device path) */
int proto_open(const char *device_path);

/* Close communication channel */
void proto_close(int fd);

/* Read one message from host. Returns 0 on success, -1 on error. */
int proto_recv(int fd, message_t *msg);

/* Send formatted response to host */
int proto_send_out(int fd, const char *id, const char *data, size_t len);
int proto_send_err(int fd, const char *id, const char *data, size_t len);
int proto_send_exit(int fd, const char *id, int code);
int proto_send_file(int fd, const char *id, const char *path);
int proto_send_ready(int fd);
int proto_send_pong(int fd);

#endif /* PROTOCOL_H */
