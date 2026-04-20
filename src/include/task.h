#ifndef TASK_H
#define TASK_H

#define TASK_READY    0
#define TASK_RUNNING  1
#define TASK_BLOCKED  2
#define TASK_SLEEPING 3

#define MLFQ_LEVELS   4

typedef struct tcb
{
    unsigned int  *sp;
    unsigned int   state;
    unsigned int   priority;
    unsigned int   ticks_remaining;
    unsigned int   sleep_until;
    char           name[16];
    unsigned int  *stack_base;
    unsigned int   stack_size;
    struct tcb    *next;
} tcb_t;

extern tcb_t *current_task;

tcb_t *task_create(const char *name, void (*func)(void), unsigned int priority);
void   task_yield(void);
void   task_sleep(unsigned int ms);
void   task_exit(void);

#endif