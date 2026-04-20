#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <task.h>

void   scheduler_init(void);
void   scheduler_start(void);
void   scheduler_enqueue(tcb_t *t);
tcb_t *scheduler_next(void);
void   wake_sleeping_tasks(unsigned int now);

extern volatile unsigned int scheduler_running;

#endif