#include "marks_db.h"
#include "file_db.h"
#include "config.h"
#include "../utils/json_helper.h"
#include <stdio.h>
#include <string.h>

#define BUF_SIZE 65536

int load_marks(Mark *marks, int max) {
    char buf[BUF_SIZE];
    char MARKS_FILE[512];
    int  count = 0;
    const char *cursor;

    data_path("marks.json", MARKS_FILE, sizeof(MARKS_FILE));
    fdb_ensure(MARKS_FILE, "[]");
    if (fdb_read(MARKS_FILE, buf, BUF_SIZE) < 0) return 0;

    cursor = buf;
    while (count < max) {
        char obj[512];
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

        marks[count].id         = json_get_int(obj, "id");
        marks[count].student_id = json_get_int(obj, "student_id");
        marks[count].marks      = json_get_int(obj, "marks");
        marks[count].max_marks  = json_get_int(obj, "max_marks");
        json_get_str(obj, "subject",   marks[count].subject,   MAX_SUBJECT_NAME);
        json_get_str(obj, "exam_type", marks[count].exam_type, MAX_EXAM_TYPE);
        json_get_str(obj, "date",      marks[count].date,      MAX_DATE_LEN);

        if (marks[count].max_marks <= 0) marks[count].max_marks = 100;
        if (marks[count].id > 0) count++;
    }
    printf("[MARKS_DB] Loaded %d marks\n", count);
    return count;
}

int save_marks(const Mark *marks, int count) {
    char buf[BUF_SIZE];
    char MARKS_FILE[512];
    int  offset = 0, i;

    data_path("marks.json", MARKS_FILE, sizeof(MARKS_FILE));

    offset += snprintf(buf + offset, BUF_SIZE - offset, "[\n");
    for (i = 0; i < count; i++) {
        char esub[MAX_SUBJECT_NAME], eexam[MAX_EXAM_TYPE];
        json_escape(marks[i].subject,   esub,  sizeof(esub));
        json_escape(marks[i].exam_type, eexam, sizeof(eexam));
        offset += snprintf(buf + offset, BUF_SIZE - offset,
            "  {\n"
            "    \"id\": %d,\n"
            "    \"student_id\": %d,\n"
            "    \"subject\": \"%s\",\n"
            "    \"exam_type\": \"%s\",\n"
            "    \"date\": \"%s\",\n"
            "    \"marks\": %d,\n"
            "    \"max_marks\": %d\n"
            "  }%s\n",
            marks[i].id, marks[i].student_id,
            esub, eexam, marks[i].date,
            marks[i].marks, marks[i].max_marks,
            i < count - 1 ? "," : "");
    }
    offset += snprintf(buf + offset, BUF_SIZE - offset, "]\n");

    return fdb_write(MARKS_FILE, buf, offset);
}

int get_next_mark_id(const Mark *marks, int count) {
    int max = 0, i;
    for (i = 0; i < count; i++) if (marks[i].id > max) max = marks[i].id;
    return max + 1;
}
