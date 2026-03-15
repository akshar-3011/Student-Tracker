#include "planner_route.h"
#include "../storage/tasks_db.h"
#include "../models/task.h"
#include "../utils/response.h"
#include "../utils/json_helper.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int task_to_json(const Task *t, char *buf, int buf_size) {
    char etitle[MAX_TITLE], esub[MAX_SUBJECT];
    json_escape(t->title,   etitle, sizeof(etitle));
    json_escape(t->subject, esub,   sizeof(esub));
    return snprintf(buf, buf_size,
        "{\"id\":%d,\"student_id\":%d,\"title\":\"%s\","
        "\"subject\":\"%s\",\"deadline\":\"%s\","
        "\"priority\":\"%s\",\"completed\":%s,"
        "\"created_at\":\"%s\"}",
        t->id, t->student_id, etitle, esub,
        t->deadline, t->priority,
        t->completed ? "true" : "false",
        t->created_at);
}

/* GET /api/tasks — supports ?student_id=&completed=&priority= */
void get_tasks_route(int client_fd, const HttpRequest *req) {
    Task tasks[MAX_TASKS];
    char json[65536], entry[512], prio_filter[MAX_PRIORITY];
    int  count, offset = 0, written = 0, i;
    int  sid_filter  = query_get_int(req->query, "student_id", 0);
    int  done_filter = query_get_int(req->query, "completed", -1);
    query_get(req->query, "priority", prio_filter, sizeof(prio_filter));

    count = load_tasks(tasks, MAX_TASKS);

    offset += snprintf(json + offset, sizeof(json) - offset, "[");
    for (i = 0; i < count; i++) {
        if (sid_filter > 0 && tasks[i].student_id != sid_filter) continue;
        if (done_filter >= 0 && tasks[i].completed != done_filter) continue;
        if (prio_filter[0] && strcmp(tasks[i].priority, prio_filter) != 0) continue;

        int w = task_to_json(&tasks[i], entry, sizeof(entry));
        if (offset + w + 2 < (int)sizeof(json)) {
            if (written > 0)
                offset += snprintf(json + offset, sizeof(json) - offset, ",");
            offset += snprintf(json + offset, sizeof(json) - offset, "%s", entry);
            written++;
        }
    }
    offset += snprintf(json + offset, sizeof(json) - offset, "]");
    send_json_response(client_fd, json);
}

/* POST /api/tasks */
void create_task_route(int client_fd, const char *body) {
    Task  tasks[MAX_TASKS], nt;
    char  json[512];
    int   count;
    time_t now;
    struct tm *tm_info;
    char  ts[20];

    if (!body || !*body) { send_400(client_fd, "Empty body"); return; }

    memset(&nt, 0, sizeof(nt));
    json_get_str(body, "title",    nt.title,    MAX_TITLE);
    json_get_str(body, "subject",  nt.subject,  MAX_SUBJECT);
    json_get_str(body, "deadline", nt.deadline, MAX_DEADLINE);
    json_get_str(body, "priority", nt.priority, MAX_PRIORITY);
    nt.student_id = json_get_int(body, "student_id");
    nt.completed  = 0;

    if (!nt.title[0]) { send_400(client_fd, "title is required"); return; }
    if (!nt.priority[0]) strncpy(nt.priority, "medium", MAX_PRIORITY);

    now     = time(NULL);
    tm_info = localtime(&now);
    strftime(ts, sizeof(ts), "%Y-%m-%dT%H:%M:%S", tm_info);
    strncpy(nt.created_at, ts, 20);

    count = load_tasks(tasks, MAX_TASKS);
    if (count < 0) count = 0;
    nt.id = get_next_id(tasks, count);
    tasks[count++] = nt;

    if (save_tasks(tasks, count) < 0) {
        send_error(client_fd, HTTP_500, "Save failed"); return;
    }

    task_to_json(&nt, json, sizeof(json));
    send_created(client_fd, json);
    printf("[ROUTE] Created task id=%d: %s\n", nt.id, nt.title);
}

/* PUT /api/tasks/{id} — update title, deadline, priority, completed */
void update_task_route(int client_fd, const char *path, const char *body) {
    Task tasks[MAX_TASKS];
    char json[512], tmp[MAX_TITLE];
    int  count, i, target_id;
    const char *id_str = strrchr(path, '/');

    if (!id_str) { send_400(client_fd, "Invalid path"); return; }
    target_id = atoi(id_str + 1);
    if (target_id <= 0) { send_400(client_fd, "Invalid task ID"); return; }

    count = load_tasks(tasks, MAX_TASKS);
    for (i = 0; i < count; i++) {
        if (tasks[i].id != target_id) continue;

        /* Update only provided fields */
        json_get_str(body, "title",    tmp, MAX_TITLE);
        if (tmp[0]) strncpy(tasks[i].title, tmp, MAX_TITLE);

        json_get_str(body, "subject",  tmp, MAX_SUBJECT);
        if (tmp[0]) snprintf(tasks[i].subject, MAX_SUBJECT, "%s", tmp);

        json_get_str(body, "deadline", tmp, MAX_DEADLINE);
        if (tmp[0]) snprintf(tasks[i].deadline, MAX_DEADLINE, "%s", tmp);

        json_get_str(body, "priority", tmp, MAX_PRIORITY);
        if (tmp[0]) snprintf(tasks[i].priority, MAX_PRIORITY, "%s", tmp);

        /* Toggle completed if provided */
        if (strstr(body, "\"completed\""))
            tasks[i].completed = json_get_bool(body, "completed");

        save_tasks(tasks, count);
        task_to_json(&tasks[i], json, sizeof(json));
        send_json_response(client_fd, json);
        printf("[ROUTE] Updated task id=%d\n", target_id);
        return;
    }
    send_404(client_fd);
}

/* DELETE /api/tasks/{id} */
void delete_task_route(int client_fd, const char *path) {
    Task tasks[MAX_TASKS], updated[MAX_TASKS];
    int  count, new_count = 0, i, target_id, found = 0;
    const char *id_str = strrchr(path, '/');
    if (!id_str) { send_400(client_fd, "Invalid path"); return; }
    target_id = atoi(id_str + 1);

    count = load_tasks(tasks, MAX_TASKS);
    for (i = 0; i < count; i++) {
        if (tasks[i].id == target_id) found = 1;
        else updated[new_count++] = tasks[i];
    }
    if (!found) { send_404(client_fd); return; }

    save_tasks(updated, new_count);
    send_json_response(client_fd, "{\"message\":\"Task deleted\"}");
}
