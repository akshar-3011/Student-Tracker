#include "json_helper.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

/* Skip whitespace */
static const char *skip_ws(const char *p) {
    while (*p && isspace((unsigned char)*p)) p++;
    return p;
}

void json_get_str(const char *json, const char *field,
                  char *dest, int dest_size) {
    char key[128];
    const char *p;
    int i = 0;

    dest[0] = '\0';
    snprintf(key, sizeof(key), "\"%s\"", field);
    p = strstr(json, key);
    if (!p) return;
    p += strlen(key);
    p = skip_ws(p);
    if (*p != ':') return;
    p++;
    p = skip_ws(p);
    if (*p != '"') return;
    p++; /* skip opening quote */

    while (*p && i < dest_size - 1) {
        if (*p == '\\' && *(p+1)) {
            /* Handle common JSON escape sequences */
            p++;
            switch (*p) {
                case '"':  dest[i++] = '"';  break;
                case '\\': dest[i++] = '\\'; break;
                case '/':  dest[i++] = '/';  break;
                case 'n':  dest[i++] = '\n'; break;
                case 't':  dest[i++] = '\t'; break;
                case 'r':  dest[i++] = '\r'; break;
                default:   dest[i++] = *p;   break;
            }
            p++;
        } else if (*p == '"') {
            break; /* closing quote */
        } else {
            dest[i++] = *p++;
        }
    }
    dest[i] = '\0';
}

int json_get_int(const char *json, const char *field) {
    char key[128];
    const char *p;

    snprintf(key, sizeof(key), "\"%s\"", field);
    p = strstr(json, key);
    if (!p) return 0;
    p += strlen(key);
    p = skip_ws(p);
    if (*p != ':') return 0;
    p++;
    p = skip_ws(p);
    return atoi(p);
}

int json_get_bool(const char *json, const char *field) {
    char key[128];
    const char *p;

    snprintf(key, sizeof(key), "\"%s\"", field);
    p = strstr(json, key);
    if (!p) return 0;
    p += strlen(key);
    p = skip_ws(p);
    if (*p != ':') return 0;
    p++;
    p = skip_ws(p);
    return strncmp(p, "true", 4) == 0 ? 1 : 0;
}

int json_get_array(const char *json, const char *field,
                   char dest[][64], int max, int item_max) {
    char key[128];
    const char *p, *end;
    int count = 0;

    snprintf(key, sizeof(key), "\"%s\"", field);
    p = strstr(json, key);
    if (!p) return 0;
    p += strlen(key);
    p = skip_ws(p);
    if (*p != ':') return 0;
    p++;
    p = skip_ws(p);
    if (*p != '[') return 0;
    p++;

    end = strchr(p, ']');
    if (!end) return 0;

    while (p < end && count < max) {
        int i = 0;
        p = skip_ws(p);
        if (*p == ']') break;
        if (*p != '"') { p++; continue; }
        p++; /* skip opening quote */

        while (*p && *p != '"' && p < end && i < item_max - 1)
            dest[count][i++] = *p++;
        dest[count][i] = '\0';

        if (*p == '"') p++; /* skip closing quote */
        count++;
        p = skip_ws(p);
        if (*p == ',') p++;
    }
    return count;
}

void json_escape(const char *src, char *dest, int dest_size) {
    int i = 0;
    while (*src && i < dest_size - 2) {
        switch (*src) {
            case '"':  dest[i++] = '\\'; dest[i++] = '"';  break;
            case '\\': dest[i++] = '\\'; dest[i++] = '\\'; break;
            case '\n': dest[i++] = '\\'; dest[i++] = 'n';  break;
            case '\r': dest[i++] = '\\'; dest[i++] = 'r';  break;
            case '\t': dest[i++] = '\\'; dest[i++] = 't';  break;
            default:   dest[i++] = *src; break;
        }
        src++;
    }
    dest[i] = '\0';
}
