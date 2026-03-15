#include "stats_route.h"
#include "../storage/tasks_db.h"
#include "../storage/marks_db.h"
#include "../storage/students_db.h"
#include "../storage/attendance_db.h"
#include "../models/task.h"
#include "../models/mark.h"
#include "../models/student.h"
#include "../models/attendance.h"
#include "../utils/response.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* Subject stats node */
typedef struct {
    char name[64];
    int  total, max_total, count;
} SubjStat;

static SubjStat g_subjects[100];
static int      g_subj_count = 0;

static SubjStat *find_or_add_subj(const char *name) {
    int i;
    for (i = 0; i < g_subj_count; i++)
        if (strcmp(g_subjects[i].name, name) == 0) return &g_subjects[i];
    if (g_subj_count >= 100) return NULL;
    strncpy(g_subjects[g_subj_count].name, name, 63);
    g_subjects[g_subj_count].total = 0;
    g_subjects[g_subj_count].max_total = 0;
    g_subjects[g_subj_count].count = 0;
    return &g_subjects[g_subj_count++];
}

void stats_route(int client_fd) {
    Task       tasks[MAX_TASKS];
    Mark       marks[MAX_MARKS];
    Student    students[MAX_STUDENTS];
    Attendance att[MAX_ATTENDANCE];

    int task_count, mark_count, student_count, att_count;
    int completed = 0, pending = 0;
    int completion_rate = 0;
    int total_present = 0, total_absent = 0, total_late = 0;
    int i;

    /* Per-grade counters */
    int grade_a = 0, grade_b = 0, grade_c = 0, grade_d = 0, grade_f = 0;

    /* Best / weakest subject */
    char weak_subject[64], best_subject[64];
    int  weak_pct = 101, best_pct = -1;

    char json[4096];
    int  offset = 0;

    printf("[ROUTE] GET /api/stats\n");

    task_count    = load_tasks(tasks,       MAX_TASKS);
    mark_count    = load_marks(marks,       MAX_MARKS);
    student_count = load_students(students, MAX_STUDENTS);
    att_count     = load_attendance(att,    MAX_ATTENDANCE);
    if (task_count    < 0) task_count    = 0;
    if (mark_count    < 0) mark_count    = 0;
    if (student_count < 0) student_count = 0;
    if (att_count     < 0) att_count     = 0;

    /* ── Task stats ── */
    for (i = 0; i < task_count; i++) {
        if (tasks[i].completed) completed++;
        else pending++;
    }
    if (task_count > 0)
        completion_rate = (completed * 100) / task_count;

    /* ── Mark stats ── */
    g_subj_count = 0;
    for (i = 0; i < mark_count; i++) {
        SubjStat *s = find_or_add_subj(marks[i].subject);
        if (s) {
            s->total     += marks[i].marks;
            s->max_total += marks[i].max_marks;
            s->count++;
        }
        int pct = marks[i].max_marks > 0
                  ? marks[i].marks * 100 / marks[i].max_marks : 0;
        char g = marks_grade(marks[i].marks, marks[i].max_marks);
        switch (g) {
            case 'A': grade_a++; break;
            case 'B': grade_b++; break;
            case 'C': grade_c++; break;
            case 'D': grade_d++; break;
            default:  grade_f++; break;
        }
        (void)pct;
    }

    weak_subject[0] = '\0';
    best_subject[0] = '\0';
    for (i = 0; i < g_subj_count; i++) {
        int avg = g_subjects[i].max_total > 0
                  ? g_subjects[i].total * 100 / g_subjects[i].max_total : 0;
        if (avg < weak_pct) {
            weak_pct = avg;
            snprintf(weak_subject, 64, "%s", g_subjects[i].name);
        }
        if (avg > best_pct) {
            best_pct = avg;
            snprintf(best_subject, 64, "%s", g_subjects[i].name);
        }
    }

    /* ── Attendance stats ── */
    for (i = 0; i < att_count; i++) {
        if      (strcmp(att[i].status, "present") == 0) total_present++;
        else if (strcmp(att[i].status, "absent")  == 0) total_absent++;
        else if (strcmp(att[i].status, "late")    == 0) total_late++;
    }
    int att_rate = att_count > 0
        ? (total_present + total_late) * 100 / att_count : 0;

    /* Overall average marks % */
    int total_marks_sum = 0, total_max_sum = 0;
    for (i = 0; i < mark_count; i++) {
        total_marks_sum += marks[i].marks;
        total_max_sum   += marks[i].max_marks;
    }
    int overall_avg = total_max_sum > 0
        ? total_marks_sum * 100 / total_max_sum : 0;

    /* Active students count */
    int active_students = 0;
    for (i = 0; i < student_count; i++)
        if (students[i].active) active_students++;

    /* ── Build subject breakdown JSON array ── */
    char subj_arr[2048];
    int  sa = 0;
    sa += snprintf(subj_arr + sa, sizeof(subj_arr) - sa, "[");
    for (i = 0; i < g_subj_count; i++) {
        int avg = g_subjects[i].max_total > 0
                  ? g_subjects[i].total * 100 / g_subjects[i].max_total : 0;
        sa += snprintf(subj_arr + sa, sizeof(subj_arr) - sa,
            "%s{\"subject\":\"%s\",\"avg\":%d,\"count\":%d}",
            i > 0 ? "," : "",
            g_subjects[i].name, avg, g_subjects[i].count);
    }
    sa += snprintf(subj_arr + sa, sizeof(subj_arr) - sa, "]");

    offset += snprintf(json + offset, sizeof(json) - offset,
        "{"
        "\"total_students\":%d,"
        "\"active_students\":%d,"
        "\"total_tasks\":%d,"
        "\"completed_tasks\":%d,"
        "\"pending_tasks\":%d,"
        "\"completion_rate\":%d,"
        "\"total_marks_entries\":%d,"
        "\"overall_avg_pct\":%d,"
        "\"weak_subject\":\"%s\","
        "\"weak_subject_avg\":%d,"
        "\"best_subject\":\"%s\","
        "\"best_subject_avg\":%d,"
        "\"grade_distribution\":{\"A\":%d,\"B\":%d,\"C\":%d,\"D\":%d,\"F\":%d},"
        "\"attendance_total\":%d,"
        "\"attendance_present\":%d,"
        "\"attendance_absent\":%d,"
        "\"attendance_late\":%d,"
        "\"attendance_rate\":%d,"
        "\"subject_breakdown\":%s"
        "}",
        student_count, active_students,
        task_count, completed, pending, completion_rate,
        mark_count, overall_avg,
        weak_subject[0] ? weak_subject : "N/A",
        weak_pct  < 101 ? weak_pct  : 0,
        best_subject[0] ? best_subject : "N/A",
        best_pct  >= 0  ? best_pct  : 0,
        grade_a, grade_b, grade_c, grade_d, grade_f,
        att_count, total_present, total_absent, total_late, att_rate,
        subj_arr);

    send_json_response(client_fd, json);
}
