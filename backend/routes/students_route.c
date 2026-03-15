#include "students_route.h"
#include "../storage/students_db.h"
#include "../models/student.h"
#include "../utils/response.h"
#include "../utils/json_helper.h"
#include "../http/http_parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ── Serialise one student to JSON string ── */
static int student_to_json(const Student *s, char *buf, int buf_size) {
    int offset = 0, j;
    char ename[MAX_NAME], eemail[MAX_EMAIL], ecourse[MAX_COURSE],
         enotes[MAX_NOTES], ephone[MAX_PHONE];
    json_escape(s->name,   ename,   sizeof(ename));
    json_escape(s->email,  eemail,  sizeof(eemail));
    json_escape(s->phone,  ephone,  sizeof(ephone));
    json_escape(s->course, ecourse, sizeof(ecourse));
    json_escape(s->notes,  enotes,  sizeof(enotes));

    offset += snprintf(buf + offset, buf_size - offset,
        "{"
        "\"id\":%d,"
        "\"name\":\"%s\","
        "\"email\":\"%s\","
        "\"phone\":\"%s\","
        "\"course\":\"%s\","
        "\"year\":%d,"
        "\"semester\":\"%s\","
        "\"notes\":\"%s\","
        "\"enrolled_date\":\"%s\","
        "\"active\":%d,"
        "\"subjects\":[",
        s->id, ename, eemail, ephone, ecourse,
        s->year, s->semester, enotes,
        s->enrolled_date, s->active);

    for (j = 0; j < s->subject_count; j++) {
        char esub[MAX_SUBJECT_LEN];
        json_escape(s->subjects[j], esub, sizeof(esub));
        offset += snprintf(buf + offset, buf_size - offset,
            "\"%s\"%s", esub, j < s->subject_count - 1 ? "," : "");
    }
    offset += snprintf(buf + offset, buf_size - offset, "]}");
    return offset;
}

/* ── Validate student fields ── */
static int validate_student(const Student *s, char *err, int err_size) {
    if (!s->name[0]) {
        snprintf(err, err_size, "name is required"); return 0;
    }
    if (s->year < 1 || s->year > 6) {
        snprintf(err, err_size, "year must be 1-6"); return 0;
    }
    return 1;
}

/* GET /api/students  — supports ?search=&year=&course= */
void students_route(int client_fd, const HttpRequest *req) {
    Student students[MAX_STUDENTS];
    char    json[65536];
    char    entry[1024];
    char    search[128], course_filter[128];
    int     year_filter;
    int     count, offset = 0, i, written = 0;

    query_get(req->query, "search", search, sizeof(search));
    query_get(req->query, "course", course_filter, sizeof(course_filter));
    year_filter = query_get_int(req->query, "year", 0);

    count = load_students(students, MAX_STUDENTS);

    offset += snprintf(json + offset, sizeof(json) - offset, "[");
    for (i = 0; i < count; i++) {
        Student *s = &students[i];

        /* Apply filters */
        if (search[0]) {
            if (!strstr(s->name, search) && !strstr(s->email, search)
                && !strstr(s->course, search)) continue;
        }
        if (course_filter[0] && strcmp(s->course, course_filter) != 0) continue;
        if (year_filter > 0  && s->year != year_filter) continue;

        int w = student_to_json(s, entry, sizeof(entry));
        if (offset + w + 2 < (int)sizeof(json)) {
            if (written > 0)
                offset += snprintf(json + offset, sizeof(json) - offset, ",");
            offset += snprintf(json + offset, sizeof(json) - offset, "%s", entry);
            written++;
        }
    }
    offset += snprintf(json + offset, sizeof(json) - offset, "]");
    send_json_response(client_fd, json);
    printf("[ROUTE] GET /api/students -> %d results\n", written);
}

/* GET /api/students/{id} */
void student_by_id_route(int client_fd, const char *path) {
    Student students[MAX_STUDENTS];
    char    json[1024];
    int     count, i, target_id;
    const char *id_str = strrchr(path, '/');

    if (!id_str || !*(id_str + 1)) { send_404(client_fd); return; }
    target_id = atoi(id_str + 1);
    if (target_id <= 0) { send_400(client_fd, "Invalid student ID"); return; }

    count = load_students(students, MAX_STUDENTS);
    for (i = 0; i < count; i++) {
        if (students[i].id == target_id) {
            student_to_json(&students[i], json, sizeof(json));
            send_json_response(client_fd, json);
            return;
        }
    }
    send_404(client_fd);
}

/* POST /api/students */
void create_student_route(int client_fd, const char *body) {
    Student students[MAX_STUDENTS];
    Student ns;
    char    json[1024], err[128];
    int     count;
    time_t  now;
    struct  tm *t;

    if (!body || !*body) { send_400(client_fd, "Empty body"); return; }

    memset(&ns, 0, sizeof(ns));
    ns.active = 1;
    json_get_str(body, "name",     ns.name,     MAX_NAME);
    json_get_str(body, "email",    ns.email,    MAX_EMAIL);
    json_get_str(body, "phone",    ns.phone,    MAX_PHONE);
    json_get_str(body, "course",   ns.course,   MAX_COURSE);
    json_get_str(body, "semester", ns.semester, 8);
    json_get_str(body, "notes",    ns.notes,    MAX_NOTES);
    ns.year = json_get_int(body, "year");
    if (ns.year < 1) ns.year = 1;
    ns.subject_count = json_get_array(body, "subjects",
                                      ns.subjects, MAX_SUBJECTS, MAX_SUBJECT_LEN);

    /* Auto-set enrolled_date if not provided */
    json_get_str(body, "enrolled_date", ns.enrolled_date, 16);
    if (!ns.enrolled_date[0]) {
        now = time(NULL);
        t   = localtime(&now);
        strftime(ns.enrolled_date, 16, "%Y-%m-%d", t);
    }

    if (!validate_student(&ns, err, sizeof(err))) {
        send_400(client_fd, err); return;
    }

    count = load_students(students, MAX_STUDENTS);
    if (count < 0) count = 0;

    /* Check duplicate email */
    int dup;
    for (dup = 0; dup < count; dup++) {
        if (ns.email[0] && strcmp(students[dup].email, ns.email) == 0) {
            send_400(client_fd, "Email already exists"); return;
        }
    }

    ns.id = get_next_student_id(students, count);
    students[count++] = ns;

    if (save_students(students, count) < 0) {
        send_error(client_fd, HTTP_500, "Failed to save"); return;
    }

    student_to_json(&ns, json, sizeof(json));
    send_created(client_fd, json);
    printf("[ROUTE] Created student id=%d: %s\n", ns.id, ns.name);
}

/* PUT /api/students/{id} */
void update_student_route(int client_fd, const char *path, const char *body) {
    Student students[MAX_STUDENTS];
    char    json[1024], tmp[MAX_NAME];
    int     count, i, target_id;
    const char *id_str = strrchr(path, '/');

    if (!id_str) { send_404(client_fd); return; }
    target_id = atoi(id_str + 1);

    count = load_students(students, MAX_STUDENTS);
    for (i = 0; i < count; i++) {
        if (students[i].id != target_id) continue;

        json_get_str(body, "name",     tmp, MAX_NAME);
        if (tmp[0]) strncpy(students[i].name, tmp, MAX_NAME);

        json_get_str(body, "email", tmp, MAX_EMAIL);
        if (tmp[0]) strncpy(students[i].email, tmp, MAX_EMAIL);

        json_get_str(body, "phone", tmp, MAX_PHONE);
        if (tmp[0]) snprintf(students[i].phone, MAX_PHONE, "%s", tmp);

        json_get_str(body, "course", tmp, MAX_COURSE);
        if (tmp[0]) strncpy(students[i].course, tmp, MAX_COURSE);

        json_get_str(body, "semester", tmp, 8);
        if (tmp[0]) snprintf(students[i].semester, 8, "%s", tmp);

        json_get_str(body, "notes", tmp, MAX_NOTES);
        if (tmp[0]) strncpy(students[i].notes, tmp, MAX_NOTES);

        int yr = json_get_int(body, "year");
        if (yr > 0) students[i].year = yr;

        /* Update active status if provided */
        if (strstr(body, "\"active\""))
            students[i].active = json_get_int(body, "active");

        int sc = json_get_array(body, "subjects",
                                students[i].subjects, MAX_SUBJECTS, MAX_SUBJECT_LEN);
        if (sc > 0) students[i].subject_count = sc;

        save_students(students, count);
        student_to_json(&students[i], json, sizeof(json));
        send_json_response(client_fd, json);
        printf("[ROUTE] Updated student id=%d\n", target_id);
        return;
    }
    send_404(client_fd);
}

/* DELETE /api/students/{id} */
void delete_student_route(int client_fd, const char *path) {
    Student students[MAX_STUDENTS], updated[MAX_STUDENTS];
    int     count, new_count = 0, i, target_id, found = 0;
    const char *id_str = strrchr(path, '/');

    if (!id_str) { send_404(client_fd); return; }
    target_id = atoi(id_str + 1);

    count = load_students(students, MAX_STUDENTS);
    for (i = 0; i < count; i++) {
        if (students[i].id == target_id) found = 1;
        else updated[new_count++] = students[i];
    }

    if (!found) { send_404(client_fd); return; }

    save_students(updated, new_count);
    send_json_response(client_fd, "{\"message\":\"Student deleted\"}");
    printf("[ROUTE] Deleted student id=%d\n", target_id);
}
