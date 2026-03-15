#ifndef RESPONSE_H
#define RESPONSE_H

#define HTTP_200 "200 OK"
#define HTTP_201 "201 Created"
#define HTTP_400 "400 Bad Request"
#define HTTP_404 "404 Not Found"
#define HTTP_405 "405 Method Not Allowed"
#define HTTP_500 "500 Internal Server Error"

#define CONTENT_TEXT "text/plain"
#define CONTENT_JSON "application/json"
#define CONTENT_HTML "text/html"

void send_response(int client_fd, const char *status,
                   const char *content_type, const char *body);
void send_json_response(int client_fd, const char *json_body);
void send_created(int client_fd, const char *json_body);
void send_404(int client_fd);
void send_400(int client_fd, const char *message);
void send_error(int client_fd, const char *status, const char *message);
void send_405(int client_fd);

#endif
