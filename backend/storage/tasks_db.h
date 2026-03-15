#ifndef TASKS_DB_H
#define TASKS_DB_H
#include "../models/task.h"
int load_tasks(Task *tasks, int max);
int save_tasks(const Task *tasks, int count);
int get_next_id(const Task *tasks, int count);
#endif
