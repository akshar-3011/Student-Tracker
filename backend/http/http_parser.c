#include "http_parser.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

/* URL-decode a single %XX sequence in-place */
static void url_decode(const char *src, char *dest, int dest_size) {
    int i = 0;
    while (*src && i < dest_size - 1) {
        if (*src == '%' && isxdigit((unsigned char)src[1])
                        && isxdigit((unsigned char)src[2])) {
            char hex[3] = { src[1], src[2], 0 };
            dest[i++] = (char)strtol(hex, NULL, 16);
            src += 3;
        } else if (*src == '+') {
            dest[i++] = ' ';
            src++;
        } else {
            dest[i++] = *src++;
        }
    }
    dest[i] = '\0';
}

int parse_http_request(const char *raw, HttpRequest *req) {
    char full_path[MAX_PATH_LEN + MAX_QUERY_LEN];
    const char *body_start, *cl_header, *q;
    int tokens;

    if (!raw || !req || !*raw) return 0;

    memset(req, 0, sizeof(*req));

    /* ── Step 1: Method + full path (may include ?query) ── */
    tokens = sscanf(raw, "%15s %1023s", req->method, full_path);
    if (tokens != 2) return 0;

    /* ── Step 2: Split path and query string ── */
    q = strchr(full_path, '?');
    if (q) {
        int path_len = (int)(q - full_path);
        if (path_len >= MAX_PATH_LEN) path_len = MAX_PATH_LEN - 1;
        strncpy(req->path, full_path, path_len);
        req->path[path_len] = '\0';
        url_decode(q + 1, req->query, MAX_QUERY_LEN);
    } else {
        snprintf(req->path, MAX_PATH_LEN, "%s", full_path);
        req->path[MAX_PATH_LEN - 1] = '\0';
        req->query[0] = '\0';
    }

    /* ── Step 3: Content-Length header ── */
    cl_header = strstr(raw, "Content-Length: ");
    if (!cl_header) cl_header = strstr(raw, "content-length: ");
    if (cl_header) {
        cl_header += strlen("Content-Length: ");
        req->content_length = atoi(cl_header);
    }

    /* ── Step 4: Body (after blank line) ── */
    body_start = strstr(raw, "\r\n\r\n");
    if (body_start) {
        body_start += 4;
        int body_len = (int)strlen(body_start);
        if (body_len > MAX_BODY_LEN - 1) body_len = MAX_BODY_LEN - 1;
        snprintf(req->body, MAX_BODY_LEN, "%s", body_start);
        req->body[body_len] = '\0';
    }

    printf("[PARSER] %-7s %s%s%s\n", req->method, req->path,
           req->query[0] ? "?" : "", req->query);
    return 1;
}

/* Extract a value from a query string:  key=value&key2=value2 */
void query_get(const char *query, const char *key, char *dest, int dest_size) {
    char search[256];
    const char *start, *end;
    int len;

    dest[0] = '\0';
    if (!query || !key || !*query) return;

    snprintf(search, sizeof(search), "%s=", key);
    start = strstr(query, search);
    if (!start) return;
    start += strlen(search);
    end = strchr(start, '&');
    len = end ? (int)(end - start) : (int)strlen(start);
    if (len >= dest_size) len = dest_size - 1;
    strncpy(dest, start, len);
    dest[len] = '\0';
}

int query_get_int(const char *query, const char *key, int default_val) {
    char buf[32];
    query_get(query, key, buf, sizeof(buf));
    if (!buf[0]) return default_val;
    return atoi(buf);
}
