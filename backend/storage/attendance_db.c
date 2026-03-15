#include "attendance_db.h"
#include "file_db.h"
#include "config.h"
#include "../utils/json_helper.h"
#include <stdio.h>
#include <string.h>

#define BUF_SIZE 65536

int load_attendance(Attendance *att, int max) {
    char buf[BUF_SIZE];
    char ATT_FILE[512];
    int  count = 0;
    const char *cursor;

    data_path("attendance.json", ATT_FILE, sizeof(ATT_FILE));
    fdb_ensure(ATT_FILE, "[]");
    if (fdb_read(ATT_FILE, buf, BUF_SIZE) < 0) return 0;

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

        att[count].id         = json_get_int(obj, "id");
        att[count].student_id = json_get_int(obj, "student_id");
        json_get_str(obj, "subject", att[count].subject, 64);
        json_get_str(obj, "date",    att[count].date,    16);
        json_get_str(obj, "status",  att[count].status,  MAX_STATUS_LEN);

        if (att[count].id > 0) count++;
    }
    printf("[ATTEND_DB] Loaded %d records\n", count);
    return count;
}

int save_attendance(const Attendance *att, int count) {
    char buf[BUF_SIZE];
    char ATT_FILE[512];
    int  offset = 0, i;

    data_path("attendance.json", ATT_FILE, sizeof(ATT_FILE));

    offset += snprintf(buf + offset, BUF_SIZE - offset, "[\n");
    for (i = 0; i < count; i++) {
        char esub[64], estat[MAX_STATUS_LEN];
        json_escape(att[i].subject, esub,  sizeof(esub));
        json_escape(att[i].status,  estat, sizeof(estat));
        offset += snprintf(buf + offset, BUF_SIZE - offset,
            "  {\"id\":%d,\"student_id\":%d,"
            "\"subject\":\"%s\",\"date\":\"%s\",\"status\":\"%s\"}%s\n",
            att[i].id, att[i].student_id,
            esub, att[i].date, estat,
            i < count - 1 ? "," : "");
    }
    offset += snprintf(buf + offset, BUF_SIZE - offset, "]\n");
    return fdb_write(ATT_FILE, buf, offset);
}

int get_next_att_id(const Attendance *att, int count) {
    int max = 0, i;
    for (i = 0; i < count; i++) if (att[i].id > max) max = att[i].id;
    return max + 1;
}
