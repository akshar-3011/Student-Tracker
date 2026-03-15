#include "health_route.h"
#include "../utils/response.h"
#include "../middleware/middleware.h"
#include <stdio.h>

void health_route(int client_fd) {
    char json[256];
    snprintf(json, sizeof(json),
        "{\"status\":\"ok\",\"service\":\"Student Tracker\","
        "\"version\":\"2.0\",\"uptime\":%ld,\"requests\":%ld}",
        get_uptime_seconds(), get_total_requests());
    send_json_response(client_fd, json);
}
