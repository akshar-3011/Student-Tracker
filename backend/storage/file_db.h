#ifndef FILE_DB_H
#define FILE_DB_H

#include <stdio.h>

/*
 * file_db — safe file read/write helpers.
 * All functions use atomic write-then-rename to prevent
 * data corruption if the server crashes mid-save.
 */

/* Read entire file into buffer. Returns bytes read or -1. */
int  fdb_read(const char *path, char *buf, int buf_size);

/* Write buffer to path atomically (write to .tmp, rename). */
int  fdb_write(const char *path, const char *data, int len);

/* Ensure a file exists; create with default content if not. */
int  fdb_ensure(const char *path, const char *default_content);

#endif
