#include "students_db.h"
#include "file_db.h"
#include "config.h"
#include "../utils/json_helper.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUF_SIZE 65536

int load_students(Student *students, int max) {
    char buf[BUF_SIZE];
    int  count = 0;
    const char *cursor;

    char STUDENTS_FILE[512];
    data_path("students.json", STUDENTS_FILE, sizeof(STUDENTS_FILE));

    fdb_ensure(STUDENTS_FILE, "[]");

    if (fdb_read(STUDENTS_FILE, buf, BUF_SIZE) < 0) {
        fprintf(stderr, "[STUDENTS_DB] Read failed\n");
        return 0;
    }

    cursor = buf;
    while (count < max) {
        char   obj[2048];
        int    depth = 0, i = 0;
        const char *p;

        /* Find start of object */
        while (*cursor && *cursor != '{') cursor++;
        if (!*cursor) break;
        p = cursor;

        /* Extract balanced JSON object */
        while (*p) {
            if (*p == '{') depth++;
            else if (*p == '}') { depth--; if (depth == 0) { i = (int)(p - cursor) + 1; break; } }
            p++;
        }
        if (i == 0) break;
        if (i >= (int)sizeof(obj)) { cursor = p + 1; continue; }

        strncpy(obj, cursor, i);
        obj[i] = '\0';
        cursor = p + 1;

        students[count].id   = json_get_int(obj, "id");
        students[count].year = json_get_int(obj, "year");
        students[count].active = json_get_int(obj, "active");
        if (students[count].active == 0 &&
            !strstr(obj, "\"active\"")) students[count].active = 1; /* default active */

        json_get_str(obj, "name",          students[count].name,          MAX_NAME);
        json_get_str(obj, "email",         students[count].email,         MAX_EMAIL);
        json_get_str(obj, "phone",         students[count].phone,         MAX_PHONE);
        json_get_str(obj, "course",        students[count].course,        MAX_COURSE);
        json_get_str(obj, "semester",      students[count].semester,      8);
        json_get_str(obj, "notes",         students[count].notes,         MAX_NOTES);
        json_get_str(obj, "enrolled_date", students[count].enrolled_date, 16);

        students[count].subject_count = json_get_array(
            obj, "subjects",
            students[count].subjects, MAX_SUBJECTS, MAX_SUBJECT_LEN);

        if (students[count].id > 0) count++;
    }

    printf("[STUDENTS_DB] Loaded %d students\n", count);
    return count;
}

int save_students(const Student *students, int count) {
    char  buf[BUF_SIZE];
    char  STUDENTS_FILE[512];
    int   offset = 0, i, j;

    data_path("students.json", STUDENTS_FILE, sizeof(STUDENTS_FILE));

    offset += snprintf(buf + offset, BUF_SIZE - offset, "[\n");
    for (i = 0; i < count; i++) {
        char ename[MAX_NAME], eemail[MAX_EMAIL],
             ecourse[MAX_COURSE], enotes[MAX_NOTES], ephone[MAX_PHONE];
        json_escape(students[i].name,   ename,   sizeof(ename));
        json_escape(students[i].email,  eemail,  sizeof(eemail));
        json_escape(students[i].phone,  ephone,  sizeof(ephone));
        json_escape(students[i].course, ecourse, sizeof(ecourse));
        json_escape(students[i].notes,  enotes,  sizeof(enotes));

        offset += snprintf(buf + offset, BUF_SIZE - offset,
            "  {\n"
            "    \"id\": %d,\n"
            "    \"name\": \"%s\",\n"
            "    \"email\": \"%s\",\n"
            "    \"phone\": \"%s\",\n"
            "    \"course\": \"%s\",\n"
            "    \"year\": %d,\n"
            "    \"semester\": \"%s\",\n"
            "    \"notes\": \"%s\",\n"
            "    \"enrolled_date\": \"%s\",\n"
            "    \"active\": %d,\n"
            "    \"subjects\": [",
            students[i].id, ename, eemail, ephone, ecourse,
            students[i].year, students[i].semester,
            enotes, students[i].enrolled_date, students[i].active);

        for (j = 0; j < students[i].subject_count; j++) {
            char esub[MAX_SUBJECT_LEN];
            json_escape(students[i].subjects[j], esub, sizeof(esub));
            offset += snprintf(buf + offset, BUF_SIZE - offset,
                "\"%s\"%s", esub,
                j < students[i].subject_count - 1 ? ", " : "");
        }
        offset += snprintf(buf + offset, BUF_SIZE - offset,
            "]\n  }%s\n", i < count - 1 ? "," : "");
    }
    offset += snprintf(buf + offset, BUF_SIZE - offset, "]\n");

    if (fdb_write(STUDENTS_FILE, buf, offset) < 0) {
        fprintf(stderr, "[STUDENTS_DB] Save failed\n");
        return -1;
    }
    printf("[STUDENTS_DB] Saved %d students\n", count);
    return 0;
}

int get_next_student_id(const Student *students, int count) {
    int max = 0, i;
    for (i = 0; i < count; i++)
        if (students[i].id > max) max = students[i].id;
    return max + 1;
}
