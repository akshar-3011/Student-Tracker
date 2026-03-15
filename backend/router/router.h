#ifndef ROUTER_H
#define ROUTER_H
#include "../http/http_parser.h"
void route_request(int client_fd, const HttpRequest *request);
#endif
