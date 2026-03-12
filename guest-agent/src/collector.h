#ifndef COLLECTOR_H
#define COLLECTOR_H

#include "protocol.h"

/*
 * Collect artifacts from guest after command execution.
 * Watches for core dumps, log files, trace data, etc.
 */

/* Collect a specific file and send to host */
int collect_file(int proto_fd, const char *id, const char *path);

/* Scan for core dumps in common locations and send to host */
int collect_coredumps(int proto_fd, const char *id);

/* Collect all files matching a glob pattern */
int collect_glob(int proto_fd, const char *id, const char *pattern);

#endif /* COLLECTOR_H */
