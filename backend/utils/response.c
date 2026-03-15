#include "response.h"
#include "../storage/config.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* Write fully, ignoring partial-write edge case on local sockets */
static void write_all(int fd, const char *buf, int len) {
    int sent = 0;
    while (sent < len) {
        int n = (int)write(fd, buf + sent, (size_t)(len - sent));
        if (n <= 0) break;
        sent += n;
    }
}

void send_response(int client_fd, const char *status,
                   const char *content_type, const char *body) {
    char header[1024];
    int  body_len = (int)strlen(body);
    int  hdr_len;

    hdr_len = snprintf(header, sizeof(header),
        "HTTP/1.1 %s\r\n"
        "Content-Type: %s; charset=utf-8\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n"
        "Access-Control-Allow-Origin: %s\r\n"
        "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type, Content-Length, Accept\r\n"
        "Access-Control-Max-Age: 86400\r\n"
        "\r\n",
        status, content_type, body_len,
        get_allowed_origin());

    if (hdr_len > 0 && hdr_len < (int)sizeof(header))
        write_all(client_fd, header, hdr_len);
    if (body_len > 0)
        write_all(client_fd, body, body_len);
}

void send_json_response(int client_fd, const char *json_body) {
    send_response(client_fd, HTTP_200, CONTENT_JSON, json_body);
}

void send_created(int client_fd, const char *json_body) {
    send_response(client_fd, HTTP_201, CONTENT_JSON, json_body);
}

void send_404(int client_fd) {
    send_response(client_fd, HTTP_404, CONTENT_JSON,
                  "{\"error\":\"Not Found\",\"status\":404}");
}

void send_400(int client_fd, const char *message) {
    char body[512];
    snprintf(body, sizeof(body),
             "{\"error\":\"%s\",\"status\":400}", message);
    send_response(client_fd, HTTP_400, CONTENT_JSON, body);
}

void send_error(int client_fd, const char *status, const char *message) {
    char body[512];
    snprintf(body, sizeof(body), "{\"error\":\"%s\"}", message);
    send_response(client_fd, status, CONTENT_JSON, body);
}

void send_405(int client_fd) {
    send_error(client_fd, HTTP_405, "Method Not Allowed");
}
