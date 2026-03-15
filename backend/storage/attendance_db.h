#ifndef ATTENDANCE_DB_H
#define ATTENDANCE_DB_H
#include "../models/attendance.h"
int load_attendance(Attendance *att, int max);
int save_attendance(const Attendance *att, int count);
int get_next_att_id(const Attendance *att, int count);
#endif
