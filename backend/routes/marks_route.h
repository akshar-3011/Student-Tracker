#ifndef MARKS_ROUTE_H
#define MARKS_ROUTE_H
#include "../http/http_parser.h"
void get_marks_route(int client_fd, const HttpRequest *req);
void get_marks_by_student_route(int client_fd, const char *path);
void create_mark_route(int client_fd, const char *body);
void delete_mark_route(int client_fd, const char *path);
#endif
