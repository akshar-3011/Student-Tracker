#ifndef TASK_H
#define TASK_H

#define MAX_TASKS    500
#define MAX_TITLE    128
#define MAX_SUBJECT   64
#define MAX_DEADLINE  16
#define MAX_PRIORITY  12  /* "low", "medium", "high" */

typedef struct {
    int  id;
    int  student_id;    /* 0 = global task, >0 = belongs to student */
    char title[MAX_TITLE];
    char subject[MAX_SUBJECT];
    char deadline[MAX_DEADLINE];
    char priority[MAX_PRIORITY]; /* low | medium | high */
    int  completed;
    char created_at[20];
} Task;

#endif
