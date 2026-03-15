#include "system_stats_route.h"
#include "../middleware/middleware.h"
#include "../storage/tasks_db.h"
#include "../storage/students_db.h"
#include "../models/task.h"
#include "../models/student.h"
#include "../utils/response.h"
#include <stdio.h>

/*
 * system_stats_route()
 * GET /api/system/stats
 *
 * Returns live server observability metrics:
 *
 *   uptime          — seconds since server started
 *   total_requests  — requests handled since startup
 *   tasks_count     — current number of tasks in storage
 *   students_count  — current number of students in storage
 *
 * uptime and total_requests come from the middleware module
 * which tracks these values across all requests.
 *
 * tasks_count and students_count are read fresh from disk
 * on each call so they always reflect current data.
 */
void system_stats_route(int client_fd) {
    Task    tasks[MAX_TASKS];
    Student students[MAX_STUDENTS];
    int     task_count, student_count;
    long    uptime, total_requests;
    char    json[512];

    printf("[ROUTE]  GET /api/system/stats\n");

    uptime         = get_uptime_seconds();
    total_requests = get_total_requests();

    task_count    = load_tasks(tasks, MAX_TASKS);
    student_count = load_students(students, MAX_STUDENTS);

    if (task_count    < 0) task_count    = 0;
    if (student_count < 0) student_count = 0;

    snprintf(json, sizeof(json),
        "{\n"
        "  \"uptime\": %ld,\n"
        "  \"total_requests\": %ld,\n"
        "  \"tasks_count\": %d,\n"
        "  \"students_count\": %d\n"
        "}",
        uptime, total_requests, task_count, student_count);

    send_json_response(client_fd, json);
}
