#include "marks_route.h"
#include "../storage/marks_db.h"
#include "../models/mark.h"
#include "../utils/response.h"
#include "../utils/json_helper.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int mark_to_json(const Mark *m, char *buf, int buf_size) {
    char esub[MAX_SUBJECT_NAME], eexam[MAX_EXAM_TYPE];
    int pct;
    json_escape(m->subject,   esub,  sizeof(esub));
    json_escape(m->exam_type, eexam, sizeof(eexam));
    pct = m->max_marks > 0 ? (m->marks * 100 / m->max_marks) : 0;
    return snprintf(buf, buf_size,
        "{\"id\":%d,\"student_id\":%d,\"subject\":\"%s\","
        "\"exam_type\":\"%s\",\"date\":\"%s\","
        "\"marks\":%d,\"max_marks\":%d,"
        "\"percentage\":%d,\"grade\":\"%c\"}",
        m->id, m->student_id, esub, eexam, m->date,
        m->marks, m->max_marks, pct,
        marks_grade(m->marks, m->max_marks));
}

/* GET /api/marks  — supports ?student_id=&subject= */
void get_marks_route(int client_fd, const HttpRequest *req) {
    Mark marks[MAX_MARKS];
    char json[65536];
    char entry[512], subj_filter[MAX_SUBJECT_NAME];
    int  count, offset = 0, written = 0, i;
    int  sid_filter = query_get_int(req->query, "student_id", 0);
    query_get(req->query, "subject", subj_filter, sizeof(subj_filter));

    count = load_marks(marks, MAX_MARKS);

    offset += snprintf(json + offset, sizeof(json) - offset, "[");
    for (i = 0; i < count; i++) {
        if (sid_filter > 0 && marks[i].student_id != sid_filter) continue;
        if (subj_filter[0] && strcmp(marks[i].subject, subj_filter) != 0) continue;

        int w = mark_to_json(&marks[i], entry, sizeof(entry));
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

/* GET /api/marks/{student_id} */
void get_marks_by_student_route(int client_fd, const char *path) {
    Mark marks[MAX_MARKS];
    char json[32768], entry[512];
    int  count, offset = 0, written = 0, i, sid;
    const char *id_str = strrchr(path, '/');
    if (!id_str) { send_404(client_fd); return; }
    sid = atoi(id_str + 1);

    count = load_marks(marks, MAX_MARKS);
    offset += snprintf(json + offset, sizeof(json) - offset, "[");
    for (i = 0; i < count; i++) {
        if (marks[i].student_id != sid) continue;
        int w = mark_to_json(&marks[i], entry, sizeof(entry));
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

/* POST /api/marks */
void create_mark_route(int client_fd, const char *body) {
    Mark  marks[MAX_MARKS], nm;
    char  json[512];
    int   count;
    time_t now;
    struct tm *t;

    if (!body || !*body) { send_400(client_fd, "Empty body"); return; }

    memset(&nm, 0, sizeof(nm));
    nm.student_id = json_get_int(body, "student_id");
    nm.marks      = json_get_int(body, "marks");
    nm.max_marks  = json_get_int(body, "max_marks");
    json_get_str(body, "subject",   nm.subject,   MAX_SUBJECT_NAME);
    json_get_str(body, "exam_type", nm.exam_type, MAX_EXAM_TYPE);
    json_get_str(body, "date",      nm.date,      MAX_DATE_LEN);

    if (nm.student_id <= 0)
        { send_400(client_fd, "student_id is required"); return; }
    if (!nm.subject[0])
        { send_400(client_fd, "subject is required"); return; }
    if (nm.marks < 0)
        { send_400(client_fd, "marks cannot be negative"); return; }
    if (nm.max_marks <= 0) nm.max_marks = 100;
    if (nm.marks > nm.max_marks)
        { send_400(client_fd, "marks cannot exceed max_marks"); return; }
    if (!nm.exam_type[0]) strncpy(nm.exam_type, "General", MAX_EXAM_TYPE);
    if (!nm.date[0]) {
        now = time(NULL); t = localtime(&now);
        strftime(nm.date, MAX_DATE_LEN, "%Y-%m-%d", t);
    }

    count = load_marks(marks, MAX_MARKS);
    nm.id = get_next_mark_id(marks, count);
    marks[count++] = nm;

    if (save_marks(marks, count) < 0) {
        send_error(client_fd, HTTP_500, "Save failed"); return;
    }

    mark_to_json(&nm, json, sizeof(json));
    send_created(client_fd, json);
    printf("[ROUTE] Created mark id=%d student=%d %s\n",
           nm.id, nm.student_id, nm.subject);
}

/* DELETE /api/marks/{id} */
void delete_mark_route(int client_fd, const char *path) {
    Mark marks[MAX_MARKS], updated[MAX_MARKS];
    int  count, new_count = 0, i, target, found = 0;
    const char *id_str = strrchr(path, '/');
    if (!id_str) { send_404(client_fd); return; }
    target = atoi(id_str + 1);

    count = load_marks(marks, MAX_MARKS);
    for (i = 0; i < count; i++) {
        if (marks[i].id == target) found = 1;
        else updated[new_count++] = marks[i];
    }
    if (!found) { send_404(client_fd); return; }
    save_marks(updated, new_count);
    send_json_response(client_fd, "{\"message\":\"Mark deleted\"}");
}
