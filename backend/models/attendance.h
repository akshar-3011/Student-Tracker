#ifndef ATTENDANCE_H
#define ATTENDANCE_H

#define MAX_ATTENDANCE  2000
#define MAX_STATUS_LEN    12   /* "present", "absent", "late" */

typedef struct {
    int  id;
    int  student_id;
    char subject[64];
    char date[16];          /* YYYY-MM-DD */
    char status[MAX_STATUS_LEN]; /* present | absent | late */
} Attendance;

#endif
