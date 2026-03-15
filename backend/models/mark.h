#ifndef MARK_H
#define MARK_H

#define MAX_MARKS         1000
#define MAX_SUBJECT_NAME    64
#define MAX_EXAM_TYPE       32  /* e.g. "Midterm", "Final", "Quiz" */
#define MAX_DATE_LEN        16

typedef struct {
    int  id;
    int  student_id;
    char subject[MAX_SUBJECT_NAME];
    char exam_type[MAX_EXAM_TYPE];
    char date[MAX_DATE_LEN];
    int  marks;
    int  max_marks;
} Mark;

/* Computed grade from percentage */
static inline char marks_grade(int marks, int max_marks) {
    int pct = (max_marks > 0) ? (marks * 100 / max_marks) : 0;
    if (pct >= 90) return 'A';
    if (pct >= 75) return 'B';
    if (pct >= 60) return 'C';
    if (pct >= 40) return 'D';
    return 'F';
}

#endif
