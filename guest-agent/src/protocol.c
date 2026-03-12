/*
 * protocol.c — Host ↔ Guest communication over virtio-serial.
 */

#include "protocol.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>

int proto_open(const char *device_path)
{
    int fd = open(device_path, O_RDWR | O_NOCTTY);
    if (fd < 0) {
        perror("proto_open");
        return -1;
    }
    return fd;
}

void proto_close(int fd)
{
    if (fd >= 0)
        close(fd);
}

/* Read a line (up to '\n') from fd into buf. Returns length or -1. */
static int read_line(int fd, char *buf, size_t max)
{
    size_t pos = 0;
    while (pos < max - 1) {
        char c;
        ssize_t n = read(fd, &c, 1);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (n == 0)
            return -1; /* EOF */
        if (c == '\n') {
            buf[pos] = '\0';
            return (int)pos;
        }
        buf[pos++] = c;
    }
    buf[pos] = '\0';
    return (int)pos;
}

int proto_recv(int fd, message_t *msg)
{
    char line[PROTO_MAX_LINE];
    int len = read_line(fd, line, sizeof(line));
    if (len <= 0)
        return -1;

    memset(msg, 0, sizeof(*msg));

    /* Parse message type */
    if (strncmp(line, "CMD ", 4) == 0) {
        msg->type = MSG_CMD;
        /* CMD <id> <command> */
        char *p = line + 4;
        char *space = strchr(p, ' ');
        if (!space)
            return -1;
        size_t id_len = (size_t)(space - p);
        if (id_len >= PROTO_MAX_ID)
            id_len = PROTO_MAX_ID - 1;
        memcpy(msg->id, p, id_len);
        msg->id[id_len] = '\0';
        strncpy(msg->payload, space + 1, PROTO_MAX_LINE - 1);
    } else if (strncmp(line, "PUT ", 4) == 0) {
        msg->type = MSG_PUT;
        /* PUT <id> <path> <size> */
        char *p = line + 4;
        char *space1 = strchr(p, ' ');
        if (!space1)
            return -1;
        size_t id_len = (size_t)(space1 - p);
        if (id_len >= PROTO_MAX_ID)
            id_len = PROTO_MAX_ID - 1;
        memcpy(msg->id, p, id_len);
        msg->id[id_len] = '\0';

        char *space2 = strrchr(space1 + 1, ' ');
        if (!space2)
            return -1;
        size_t path_len = (size_t)(space2 - (space1 + 1));
        if (path_len >= PROTO_MAX_LINE)
            path_len = PROTO_MAX_LINE - 1;
        memcpy(msg->payload, space1 + 1, path_len);
        msg->payload[path_len] = '\0';
        msg->size = (uint64_t)strtoull(space2 + 1, NULL, 10);
    } else if (strncmp(line, "GET ", 4) == 0) {
        msg->type = MSG_GET;
        /* GET <id> <path> */
        char *p = line + 4;
        char *space = strchr(p, ' ');
        if (!space)
            return -1;
        size_t id_len = (size_t)(space - p);
        if (id_len >= PROTO_MAX_ID)
            id_len = PROTO_MAX_ID - 1;
        memcpy(msg->id, p, id_len);
        msg->id[id_len] = '\0';
        strncpy(msg->payload, space + 1, PROTO_MAX_LINE - 1);
    } else if (strncmp(line, "PIN", 3) == 0) {
        msg->type = MSG_PIN;
    } else {
        msg->type = MSG_UNKNOWN;
    }

    return 0;
}

static int send_fmt(int fd, const char *fmt, ...)
{
    char buf[PROTO_MAX_LINE];
    va_list ap;
    va_start(ap, fmt);
    int len = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if (len < 0)
        return -1;

    ssize_t written = 0;
    while (written < len) {
        ssize_t n = write(fd, buf + written, (size_t)(len - written));
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        written += n;
    }
    return 0;
}

int proto_send_out(int fd, const char *id, const char *data, size_t len)
{
    (void)len;
    return send_fmt(fd, "OUT %s %s\n", id, data);
}

int proto_send_err(int fd, const char *id, const char *data, size_t len)
{
    (void)len;
    return send_fmt(fd, "ERR %s %s\n", id, data);
}

int proto_send_exit(int fd, const char *id, int code)
{
    return send_fmt(fd, "EXIT %s %d\n", id, code);
}

int proto_send_file(int fd, const char *id, const char *path)
{
    struct stat st;
    if (stat(path, &st) < 0)
        return -1;

    FILE *f = fopen(path, "rb");
    if (!f)
        return -1;

    send_fmt(fd, "FILE %s %s %llu\n", id, path, (unsigned long long)st.st_size);

    char buf[4096];
    size_t remaining = (size_t)st.st_size;
    while (remaining > 0) {
        size_t chunk = remaining < sizeof(buf) ? remaining : sizeof(buf);
        size_t n = fread(buf, 1, chunk, f);
        if (n == 0)
            break;
        ssize_t w = write(fd, buf, n);
        if (w < 0) {
            fclose(f);
            return -1;
        }
        remaining -= n;
    }

    fclose(f);
    return 0;
}

int proto_send_ready(int fd)
{
    return send_fmt(fd, "RDY\n");
}

int proto_send_pong(int fd)
{
    return send_fmt(fd, "PON\n");
}
