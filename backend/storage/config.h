#ifndef CONFIG_H
#define CONFIG_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * config.h — runtime configuration via environment variables.
 *
 * DATA_DIR  ($DATA_DIR env var)
 *   - Local dev : ../data  (default, relative to binary)
 *   - Railway   : /app/data
 *
 * ALLOWED_ORIGIN ($ALLOWED_ORIGIN env var)
 *   - Local dev : *
 *   - Production: https://your-app.vercel.app
 */

static char _data_dir[512]       = "";
static char _allowed_origin[256] = "";

static inline const char *get_data_dir(void) {
    if (_data_dir[0]) return _data_dir;
    const char *env = getenv("DATA_DIR");
    strncpy(_data_dir,
            (env && *env) ? env : "../data",
            sizeof(_data_dir) - 1);
    _data_dir[sizeof(_data_dir) - 1] = '\0';
    return _data_dir;
}

static inline const char *get_allowed_origin(void) {
    if (_allowed_origin[0]) return _allowed_origin;
    const char *env = getenv("ALLOWED_ORIGIN");
    strncpy(_allowed_origin,
            (env && *env) ? env : "*",
            sizeof(_allowed_origin) - 1);
    _allowed_origin[sizeof(_allowed_origin) - 1] = '\0';
    return _allowed_origin;
}

/* Build a full path like /app/data/students.json */
static inline void data_path(const char *filename, char *out, int out_size) {
    const char *dir = get_data_dir();
    int written = snprintf(out, (size_t)out_size, "%s/%s", dir, filename);
    if (written < 0 || written >= out_size) {
        /* Fallback: truncate safely */
        out[out_size - 1] = '\0';
    }
}

#endif
