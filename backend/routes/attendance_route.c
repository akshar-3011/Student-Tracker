#include "attendance_route.h"
#include "../storage/attendance_db.h"
#include "../models/attendance.h"
#include "../utils/response.h"
#include "../utils/json_helper.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int att_to_json(const Attendance *a, char *buf, int size) {
    char esub[64], estat[MAX_STATUS_LEN];
    json_escape(a->subject, esub,  sizeof(esub));
    json_escape(a->status,  estat, sizeof(estat));
    return snprintf(buf, size,
        "{\"id\":%d,\"student_id\":%d,\"subject\":\"%s\","
        "\"date\":\"%s\",\"status\":\"%s\"}",
        a->id, a->student_id, esub, a->date, estat);
}

/* GET /api/attendance — ?student_id=&subject=&from=&to= */
void get_attendance_route(int client_fd, const HttpRequest *req) {
    Attendance att[MAX_ATTENDANCE];
    char json[65536], entry[256], subj_filter[64], from[16], to[16];
    int  count, offset = 0, written = 0, i;
    int  sid = query_get_int(req->query, "student_id", 0);
    query_get(req->query, "subject", subj_filter, sizeof(subj_filter));
    query_get(req->query, "from",    from,        sizeof(from));
    query_get(req->query, "to",      to,          sizeof(to));

    count = load_attendance(att, MAX_ATTENDANCE);

    offset += snprintf(json + offset, sizeof(json) - offset, "[");
    for (i = 0; i < count; i++) {
        if (sid > 0 && att[i].student_id != sid) continue;
        if (subj_filter[0] && strcmp(att[i].subject, subj_filter) != 0) continue;
        if (from[0] && strcmp(att[i].date, from) < 0) continue;
        if (to[0]   && strcmp(att[i].date, to)   > 0) continue;

        int w = att_to_json(&att[i], entry, sizeof(entry));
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

/* POST /api/attendance */
void create_attendance_route(int client_fd, const char *body) {
    Attendance att[MAX_ATTENDANCE], na;
    char json[256];
    int  count;
    time_t now; struct tm *t;

    if (!body || !*body) { send_400(client_fd, "Empty body"); return; }

    memset(&na, 0, sizeof(na));
    na.student_id = json_get_int(body, "student_id");
    json_get_str(body, "subject", na.subject, 64);
    json_get_str(body, "date",    na.date,    16);
    json_get_str(body, "status",  na.status,  MAX_STATUS_LEN);

    if (na.student_id <= 0)  { send_400(client_fd, "student_id required"); return; }
    if (!na.subject[0])      { send_400(client_fd, "subject required");    return; }
    if (!na.status[0])       strncpy(na.status, "present", MAX_STATUS_LEN);
    if (!na.date[0]) {
        now = time(NULL); t = localtime(&now);
        strftime(na.date, 16, "%Y-%m-%d", t);
    }

    /* Validate status */
    if (strcmp(na.status,"present") && strcmp(na.status,"absent")
        && strcmp(na.status,"late")) {
        send_400(client_fd, "status must be present|absent|late");
        return;
    }

    count = load_attendance(att, MAX_ATTENDANCE);
    na.id = get_next_att_id(att, count);
    att[count++] = na;

    if (save_attendance(att, count) < 0) {
        send_error(client_fd, HTTP_500, "Save failed"); return;
    }

    att_to_json(&na, json, sizeof(json));
    send_created(client_fd, json);
}

/* DELETE /api/attendance/{id} */
void delete_attendance_route(int client_fd, const char *path) {
    Attendance att[MAX_ATTENDANCE], updated[MAX_ATTENDANCE];
    int count, new_count = 0, i, target, found = 0;
    const char *id_str = strrchr(path, '/');
    if (!id_str) { send_404(client_fd); return; }
    target = atoi(id_str + 1);

    count = load_attendance(att, MAX_ATTENDANCE);
    for (i = 0; i < count; i++) {
        if (att[i].id == target) found = 1;
        else updated[new_count++] = att[i];
    }
    if (!found) { send_404(client_fd); return; }
    save_attendance(updated, new_count);
    send_json_response(client_fd, "{\"message\":\"Record deleted\"}");
}
