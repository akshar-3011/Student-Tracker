#ifndef MARKS_DB_H
#define MARKS_DB_H
#include "../models/mark.h"
int load_marks(Mark *marks, int max);
int save_marks(const Mark *marks, int count);
int get_next_mark_id(const Mark *marks, int count);
#endif
