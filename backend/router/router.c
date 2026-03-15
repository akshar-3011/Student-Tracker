#include "router.h"
#include "../middleware/middleware.h"
#include "../utils/response.h"
#include "../routes/health_route.h"
#include "../routes/students_route.h"
#include "../routes/planner_route.h"
#include "../routes/marks_route.h"
#include "../routes/stats_route.h"
#include "../routes/attendance_route.h"
#include "../routes/system_stats_route.h"
#include "../routes/system_routes_route.h"
#include <stdio.h>
#include <string.h>

void route_request(int client_fd, const HttpRequest *req) {
    const char *path   = req->path;
    const char *method = req->method;
    const char *body   = req->body;

    /* Middleware */
    if (!run_middleware(req)) {
        send_error(client_fd, HTTP_500, "Blocked by middleware");
        return;
    }

    /* CORS preflight */
    if (strcmp(method, "OPTIONS") == 0) {
        send_response(client_fd, HTTP_200, CONTENT_TEXT, "");
        return;
    }

    /* ── Core routes ── */
    if (strcmp(path, "/")                  == 0) { send_json_response(client_fd, "{\"service\":\"Student Tracker v2\",\"status\":\"running\"}"); return; }
    if (strcmp(path, "/api/health")        == 0) { health_route(client_fd); return; }
    if (strcmp(path, "/api/stats")         == 0) { stats_route(client_fd);  return; }
    if (strcmp(path, "/api/system/stats")  == 0) { system_stats_route(client_fd);  return; }
    if (strcmp(path, "/api/system/routes") == 0) { system_routes_route(client_fd); return; }

    /* ── /api/students ── */
    if (strcmp(path, "/api/students") == 0) {
        if      (strcmp(method, "GET")  == 0) students_route(client_fd, req);
        else if (strcmp(method, "POST") == 0) create_student_route(client_fd, body);
        else send_405(client_fd);
        return;
    }
    if (strncmp(path, "/api/students/", 14) == 0 && strlen(path) > 14) {
        if      (strcmp(method, "GET")    == 0) student_by_id_route(client_fd, path);
        else if (strcmp(method, "PUT")    == 0) update_student_route(client_fd, path, body);
        else if (strcmp(method, "DELETE") == 0) delete_student_route(client_fd, path);
        else send_405(client_fd);
        return;
    }

    /* ── /api/tasks ── */
    if (strcmp(path, "/api/tasks") == 0) {
        if      (strcmp(method, "GET")  == 0) get_tasks_route(client_fd, req);
        else if (strcmp(method, "POST") == 0) create_task_route(client_fd, body);
        else send_405(client_fd);
        return;
    }
    if (strncmp(path, "/api/tasks/", 11) == 0 && strlen(path) > 11) {
        if      (strcmp(method, "PUT")    == 0) update_task_route(client_fd, path, body);
        else if (strcmp(method, "DELETE") == 0) delete_task_route(client_fd, path);
        else send_405(client_fd);
        return;
    }

    /* ── /api/marks ── */
    if (strcmp(path, "/api/marks") == 0) {
        if      (strcmp(method, "GET")  == 0) get_marks_route(client_fd, req);
        else if (strcmp(method, "POST") == 0) create_mark_route(client_fd, body);
        else send_405(client_fd);
        return;
    }
    if (strncmp(path, "/api/marks/", 11) == 0 && strlen(path) > 11) {
        if      (strcmp(method, "GET")    == 0) get_marks_by_student_route(client_fd, path);
        else if (strcmp(method, "DELETE") == 0) delete_mark_route(client_fd, path);
        else send_405(client_fd);
        return;
    }

    /* ── /api/attendance ── */
    if (strcmp(path, "/api/attendance") == 0) {
        if      (strcmp(method, "GET")  == 0) get_attendance_route(client_fd, req);
        else if (strcmp(method, "POST") == 0) create_attendance_route(client_fd, body);
        else send_405(client_fd);
        return;
    }
    if (strncmp(path, "/api/attendance/", 16) == 0 && strlen(path) > 16) {
        if (strcmp(method, "DELETE") == 0) delete_attendance_route(client_fd, path);
        else send_405(client_fd);
        return;
    }

    printf("[ROUTER] 404 -> %s %s\n", method, path);
    send_404(client_fd);
}
