#ifndef PLANNER_ROUTE_H
#define PLANNER_ROUTE_H
#include "../http/http_parser.h"
void get_tasks_route(int client_fd, const HttpRequest *req);
void create_task_route(int client_fd, const char *body);
void update_task_route(int client_fd, const char *path, const char *body);
void delete_task_route(int client_fd, const char *path);
#endif
