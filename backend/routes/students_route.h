#ifndef STUDENTS_ROUTE_H
#define STUDENTS_ROUTE_H
#include "../http/http_parser.h"
void students_route(int client_fd, const HttpRequest *req);
void student_by_id_route(int client_fd, const char *path);
void create_student_route(int client_fd, const char *body);
void update_student_route(int client_fd, const char *path, const char *body);
void delete_student_route(int client_fd, const char *path);
#endif
