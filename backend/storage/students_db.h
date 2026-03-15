#ifndef STUDENTS_DB_H
#define STUDENTS_DB_H
#include "../models/student.h"

int load_students(Student *students, int max);
int save_students(const Student *students, int count);
int get_next_student_id(const Student *students, int count);
#endif
