#ifndef STUDENT_H
#define STUDENT_H

#define MAX_STUDENTS    200
#define MAX_NAME        128
#define MAX_EMAIL       128
#define MAX_COURSE      128
#define MAX_SUBJECTS     10
#define MAX_SUBJECT_LEN  64
#define MAX_PHONE        32
#define MAX_NOTES       256

typedef struct {
    int  id;
    char name[MAX_NAME];
    char email[MAX_EMAIL];
    char phone[MAX_PHONE];
    char course[MAX_COURSE];
    int  year;
    char semester[8];
    char subjects[MAX_SUBJECTS][MAX_SUBJECT_LEN];
    int  subject_count;
    char notes[MAX_NOTES];
    char enrolled_date[16];  /* YYYY-MM-DD */
    int  active;             /* 1 = active, 0 = inactive */
} Student;

#endif
