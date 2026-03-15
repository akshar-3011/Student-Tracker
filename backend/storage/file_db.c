#include "file_db.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int fdb_read(const char *path, char *buf, int buf_size) {
    FILE *f = fopen(path, "r");
    int   n;
    if (!f) return -1;
    n = (int)fread(buf, 1, buf_size - 1, f);
    fclose(f);
    if (n < 0) return -1;
    buf[n] = '\0';
    return n;
}

int fdb_write(const char *path, const char *data, int len) {
    char tmp_path[512];
    FILE *f;
    int   written;

    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);

    f = fopen(tmp_path, "w");
    if (!f) {
        fprintf(stderr, "[FILE_DB] Cannot open tmp file: %s\n", tmp_path);
        return -1;
    }

    written = (int)fwrite(data, 1, len, f);
    fflush(f);
    fclose(f);

    if (written != len) {
        fprintf(stderr, "[FILE_DB] Write incomplete\n");
        remove(tmp_path);
        return -1;
    }

    /* Atomic rename */
    if (rename(tmp_path, path) != 0) {
        fprintf(stderr, "[FILE_DB] Rename failed\n");
        remove(tmp_path);
        return -1;
    }
    return 0;
}

int fdb_ensure(const char *path, const char *default_content) {
    FILE *f = fopen(path, "r");
    if (f) { fclose(f); return 0; }

    /* File doesn't exist — create it */
    f = fopen(path, "w");
    if (!f) {
        fprintf(stderr, "[FILE_DB] Cannot create %s\n", path);
        return -1;
    }
    fputs(default_content, f);
    fclose(f);
    printf("[FILE_DB] Created %s\n", path);
    return 0;
}
