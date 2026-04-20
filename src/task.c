#include <task.h>
#include <scheduler.h>
#include <malloc.h>
#include <systick.h>

#define TASK_STACK_SIZE 1024

tcb_t *current_task = NULL;

static const unsigned int quantums[MLFQ_LEVELS] = { 1, 2, 4, 8 };

void task_exit(void)
{
    current_task->state = TASK_BLOCKED;
    task_yield();

    /* never reached */
    while (1);
}

tcb_t *task_create(const char *name, void (*func)(void), unsigned int priority)
{
    if (priority >= MLFQ_LEVELS)
        priority = 0;

    tcb_t        *t     = malloc(sizeof(tcb_t));
    unsigned int *stack = malloc(TASK_STACK_SIZE);

    if (!t || !stack)
        return NULL;

    /* stack grows down — start at top */
    unsigned int *sp = stack + (TASK_STACK_SIZE / sizeof(unsigned int));

    /* hardware saved frame — exception return restores these */
    *(--sp) = 0x01000000;               /* xPSR — Thumb bit must be set    */
    *(--sp) = (unsigned int)func;       /* PC   — task entry point         */
    *(--sp) = (unsigned int)task_exit;  /* LR   — return here if task ends */
    *(--sp) = 0x12121212;               /* R12                             */
    *(--sp) = 0x03030303;               /* R3                              */
    *(--sp) = 0x02020202;               /* R2                              */
    *(--sp) = 0x01010101;               /* R1                              */
    *(--sp) = 0x00000000;               /* R0                              */

    /* software saved frame — PendSV saves/restores these */
    *(--sp) = 0x11111111;               /* R11 */
    *(--sp) = 0x10101010;               /* R10 */
    *(--sp) = 0x09090909;               /* R9  */
    *(--sp) = 0x08080808;               /* R8  */
    *(--sp) = 0x07070707;               /* R7  */
    *(--sp) = 0x06060606;               /* R6  */
    *(--sp) = 0x05050505;               /* R5  */
    *(--sp) = 0x04040404;               /* R4  */

    t->sp              = sp;
    t->state           = TASK_READY;
    t->priority        = priority;
    t->ticks_remaining = quantums[priority];
    t->sleep_until     = 0;
    t->stack_base      = stack;
    t->stack_size      = TASK_STACK_SIZE;
    t->next            = NULL;

    int i;
    for (i = 0; name[i] && i < 15; i++)
        t->name[i] = name[i];
    t->name[i] = 0;

    scheduler_enqueue(t);

    return t;
}

void task_yield(void)
{
    /* pend PendSV — fires as soon as no higher priority exceptions running */
    *(volatile unsigned int *)0xE000ED04 = (1 << 28);
}

void task_sleep(unsigned int ms)
{
    current_task->state        = TASK_SLEEPING;
    current_task->sleep_until  = get_ticks() + ms;
    task_yield();
}