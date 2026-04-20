#include <scheduler.h>
#include <task.h>
#include <systick.h>
#include <stddef.h>

#define BOOST_INTERVAL 1000

static const unsigned int quantums[MLFQ_LEVELS] = { 1, 2, 4, 8 };

volatile unsigned int scheduler_running = 0;

/* one ready queue per priority level */
static tcb_t *queues[MLFQ_LEVELS] = { NULL };

/* list of sleeping tasks — separate from ready queues */
static tcb_t *sleep_list = NULL;

static unsigned int last_boost = 0;

/* --- queue operations --- */

void scheduler_enqueue(tcb_t *t)
{
    t->next = NULL;
    if (queues[t->priority] == NULL)
    {
        queues[t->priority] = t;
        return;
    }
    tcb_t *cur = queues[t->priority];
    while (cur->next)
        cur = cur->next;
    cur->next = t;
}

static tcb_t *queue_pop(unsigned int level)
{
    if (queues[level] == NULL)
        return NULL;
    tcb_t *t      = queues[level];
    queues[level] = t->next;
    t->next       = NULL;
    return t;
}

static tcb_t *queue_pick(void)
{
    for (int i = 0; i < MLFQ_LEVELS; i++)
        if (queues[i] != NULL)
            return queue_pop(i);
    return NULL;
}

/* --- sleep list --- */

void wake_sleeping_tasks(unsigned int now)
{
    tcb_t **t = &sleep_list;
    while (*t)
    {
        if ((*t)->sleep_until <= now)
        {
            /* remove from sleep list */
            tcb_t *waking = *t;
            *t            = waking->next;

            /* waking tasks return to top priority — IO bound behaviour */
            waking->priority        = 0;
            waking->ticks_remaining = quantums[0];
            waking->state           = TASK_READY;
            waking->next            = NULL;
            scheduler_enqueue(waking);
        }
        else
        {
            t = &(*t)->next;
        }
    }
}

static void sleep_enqueue(tcb_t *t)
{
    t->next    = sleep_list;
    sleep_list = t;
}

/* --- main scheduler --- */

void scheduler_init(void)
{
    for (int i = 0; i < MLFQ_LEVELS; i++)
        queues[i] = NULL;
    sleep_list = NULL;
    last_boost = 0;
    scheduler_running = 0;
}

tcb_t *scheduler_next(void)
{
    unsigned int now = get_ticks();

    /* periodic priority boost — prevents starvation */
    if (now - last_boost >= BOOST_INTERVAL)
    {
        last_boost = now;
        for (int i = 1; i < MLFQ_LEVELS; i++)
        {
            tcb_t *t = queues[i];
            while (t)
            {
                tcb_t *next         = t->next;
                t->priority         = 0;
                t->ticks_remaining  = quantums[0];
                t->next             = NULL;
                scheduler_enqueue(t);
                t = next;
            }
            queues[i] = NULL;
        }
    }

    /* wake any sleeping tasks whose time has come */
    wake_sleeping_tasks(now);

    /* handle current task */
    if (current_task != NULL)
    {
        if (current_task->state == TASK_SLEEPING)
        {
            /* move to sleep list */
            sleep_enqueue(current_task);
        }
        else if (current_task->state == TASK_BLOCKED)
        {
            /* blocked tasks leave the queues entirely until unblocked */
        }
        else
        {
            /* task is still runnable — apply quantum accounting */
            if (current_task->ticks_remaining > 0)
                current_task->ticks_remaining--;

            if (current_task->ticks_remaining == 0)
            {
                /* used full quantum — demote one level */
                if (current_task->priority < MLFQ_LEVELS - 1)
                    current_task->priority++;
                current_task->ticks_remaining = quantums[current_task->priority];
            }

            current_task->state = TASK_READY;
            scheduler_enqueue(current_task);
        }
    }

    /* pick highest priority ready task */
    tcb_t *next = queue_pick();
    if (next == NULL)
        return current_task;    /* nothing ready — keep running current */

    next->state = TASK_RUNNING;
    return next;
}

void scheduler_start(void)
{
    /* set PendSV to lowest priority so it always runs last */
    *(volatile unsigned char *)0xE000ED22 = 0xFF;

    /* require at least one runnable task */
    tcb_t *first = queue_pick();
    if (first == NULL)
        return;
    scheduler_enqueue(first);

    current_task = NULL;

    /* switch thread mode to PSP but stay privileged */
    __asm volatile (
        "mrs r0, msp        \n"
        "msr psp, r0        \n"
        "mov r0, #2         \n"     /* CONTROL: bit1=PSP, bit0=privileged */
        "msr control, r0    \n"
        "isb                \n"
        ::: "r0", "memory"
    );

    scheduler_running = 1;

    /* trigger first context switch; this function never returns in normal operation */
    *(volatile unsigned int *)0xE000ED04 = (1u << 28);
    while (1)
        __asm volatile ("wfi");
}