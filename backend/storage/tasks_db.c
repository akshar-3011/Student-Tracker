#include "tasks_db.h"
#include "file_db.h"
#include "config.h"
#include "../utils/json_helper.h"
#include <stdio.h>
#include <string.h>

#define BUF_SIZE 32768

int load_tasks(Task *tasks, int max) {
    char buf[BUF_SIZE];
    char TASKS_FILE[512];
    int  count = 0;
    const char *cursor;

    data_path("tasks.json", TASKS_FILE, sizeof(TASKS_FILE));
    fdb_ensure(TASKS_FILE, "[]");
    if (fdb_read(TASKS_FILE, buf, BUF_SIZE) < 0) return 0;

    cursor = buf;
    while (count < max) {
        char obj[1024];
        int  depth = 0, i = 0;
        const char *p;

        while (*cursor && *cursor != '{') cursor++;
        if (!*cursor) break;
        p = cursor;
        while (*p) {
            if (*p == '{') depth++;
            else if (*p == '}') { depth--; if (!depth) { i=(int)(p-cursor)+1; break; } }
            p++;
        }
        if (!i || i >= (int)sizeof(obj)) { cursor = p + 1; continue; }

        strncpy(obj, cursor, i); obj[i] = '\0';
        cursor = p + 1;

        tasks[count].id         = json_get_int(obj,  "id");
        tasks[count].student_id = json_get_int(obj,  "student_id");
        tasks[count].completed  = json_get_bool(obj, "completed");
        json_get_str(obj, "title",      tasks[count].title,      MAX_TITLE);
        json_get_str(obj, "subject",    tasks[count].subject,    MAX_SUBJECT);
        json_get_str(obj, "deadline",   tasks[count].deadline,   MAX_DEADLINE);
        json_get_str(obj, "priority",   tasks[count].priority,   MAX_PRIORITY);
        json_get_str(obj, "created_at", tasks[count].created_at, 20);

        if (!tasks[count].priority[0])
            strncpy(tasks[count].priority, "medium", MAX_PRIORITY);

        if (tasks[count].id > 0) count++;
    }
    printf("[TASKS_DB] Loaded %d tasks\n", count);
    return count;
}

int save_tasks(const Task *tasks, int count) {
    char buf[BUF_SIZE];
    char TASKS_FILE[512];
    int  offset = 0, i;

    data_path("tasks.json", TASKS_FILE, sizeof(TASKS_FILE));

    offset += snprintf(buf + offset, BUF_SIZE - offset, "[\n");
    for (i = 0; i < count; i++) {
        char etitle[MAX_TITLE], esub[MAX_SUBJECT];
        json_escape(tasks[i].title,   etitle, sizeof(etitle));
        json_escape(tasks[i].subject, esub,   sizeof(esub));
        offset += snprintf(buf + offset, BUF_SIZE - offset,
            "  {\n"
            "    \"id\": %d,\n"
            "    \"student_id\": %d,\n"
            "    \"title\": \"%s\",\n"
            "    \"subject\": \"%s\",\n"
            "    \"deadline\": \"%s\",\n"
            "    \"priority\": \"%s\",\n"
            "    \"completed\": %s,\n"
            "    \"created_at\": \"%s\"\n"
            "  }%s\n",
            tasks[i].id, tasks[i].student_id,
            etitle, esub, tasks[i].deadline, tasks[i].priority,
            tasks[i].completed ? "true" : "false",
            tasks[i].created_at,
            i < count - 1 ? "," : "");
    }
    offset += snprintf(buf + offset, BUF_SIZE - offset, "]\n");
    return fdb_write(TASKS_FILE, buf, offset);
}

int get_next_id(const Task *tasks, int count) {
    int max = 0, i;
    for (i = 0; i < count; i++) if (tasks[i].id > max) max = tasks[i].id;
    return max + 1;
}
