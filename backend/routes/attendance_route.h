#ifndef ATTENDANCE_ROUTE_H
#define ATTENDANCE_ROUTE_H
#include "../http/http_parser.h"
void get_attendance_route(int client_fd, const HttpRequest *req);
void create_attendance_route(int client_fd, const char *body);
void delete_attendance_route(int client_fd, const char *path);
#endif
