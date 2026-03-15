#include "system_routes_route.h"
#include "../utils/response.h"
#include <stdio.h>
#include <string.h>

/*
 * system_routes_route()
 * GET /api/system/routes
 *
 * Returns a JSON array of all registered API routes.
 *
 * This is route introspection — the server exposes its own
 * routing table at runtime. Modern frameworks like Express,
 * Spring Boot, and FastAPI all provide this capability.
 *
 * We maintain the route list manually here as a static table.
 * It must be kept in sync with router.c when routes are added.
 */
void system_routes_route(int client_fd) {
    printf("[ROUTE]  GET /api/system/routes\n");

    /*
     * Route registry — every registered API path in the system.
     * This is the canonical list of what the server can handle.
     */
    static const char *routes[] = {
        "GET  /",
        "GET  /api/health",
        "GET  /api/stats",
        "GET  /api/system/stats",
        "GET  /api/system/routes",
        "GET  /api/students",
        "POST /api/students",
        "GET  /api/students/{id}",
        "PUT  /api/students/{id}",
        "DELETE /api/students/{id}",
        "GET  /api/tasks",
        "POST /api/tasks",
        "PUT  /api/tasks/{id}",
        "DELETE /api/tasks/{id}",
        "GET  /api/marks",
        "POST /api/marks",
        "GET  /api/marks/{student_id}",
        "DELETE /api/marks/{id}",
        NULL  /* sentinel — marks end of array */
    };

    char   json[2048];
    int    offset = 0;
    int    i;

    offset += snprintf(json + offset, sizeof(json) - offset,
        "{\n  \"routes\": [\n");

    for (i = 0; routes[i] != NULL; i++) {
        int is_last = (routes[i + 1] == NULL);
        offset += snprintf(json + offset, sizeof(json) - offset,
            "    \"%s\"%s\n",
            routes[i],
            is_last ? "" : ",");
    }

    offset += snprintf(json + offset, sizeof(json) - offset,
        "  ]\n}");

    send_json_response(client_fd, json);
    printf("[ROUTE]  Returned %d registered routes\n", i);
}
