/*
 * collector.c — Collect artifacts (core dumps, logs, traces) from guest.
 */

#include "collector.h"
#include "protocol.h"

#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <glob.h>

int collect_file(int proto_fd, const char *id, const char *path)
{
    struct stat st;
    if (stat(path, &st) < 0)
        return -1;
    if (!S_ISREG(st.st_mode))
        return -1;

    return proto_send_file(proto_fd, id, path);
}

int collect_coredumps(int proto_fd, const char *id)
{
    /* Common core dump locations */
    const char *patterns[] = {
        "/tmp/core.*",
        "/var/crash/core.*",
        "./core",
        "./core.*",
        NULL
    };

    int count = 0;
    for (int i = 0; patterns[i] != NULL; i++) {
        glob_t g;
        if (glob(patterns[i], GLOB_NOSORT, NULL, &g) == 0) {
            for (size_t j = 0; j < g.gl_pathc; j++) {
                if (collect_file(proto_fd, id, g.gl_pathv[j]) == 0)
                    count++;
            }
            globfree(&g);
        }
    }

    return count;
}

int collect_glob(int proto_fd, const char *id, const char *pattern)
{
    glob_t g;
    int count = 0;

    if (glob(pattern, GLOB_NOSORT, NULL, &g) != 0)
        return 0;

    for (size_t i = 0; i < g.gl_pathc; i++) {
        if (collect_file(proto_fd, id, g.gl_pathv[i]) == 0)
            count++;
    }

    globfree(&g);
    return count;
}
