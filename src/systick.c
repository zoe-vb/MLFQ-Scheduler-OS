/* systick.c */
#include <scheduler.h>

#define SYSTICK_CTRL  (*(volatile unsigned int *)0xE000E010)
#define SYSTICK_LOAD  (*(volatile unsigned int *)0xE000E014)
#define SYSTICK_VAL   (*(volatile unsigned int *)0xE000E018)

#define SYSTICK_ENABLE    (1 << 0)
#define SYSTICK_TICKINT   (1 << 1)
#define SYSTICK_CLKSOURCE (1 << 2)

static volatile unsigned int ticks   = 0;
static volatile unsigned int tick_count   = 0;
static volatile unsigned int seconds = 0;
static unsigned int ticks_per_sec    = 0;

void systick_init(unsigned int ticks_per_second)
{
    /* 6MHz at reset — configure PLL later for 125MHz */
    ticks_per_sec = ticks_per_second;
    SYSTICK_LOAD  = 6000000 / ticks_per_second - 1;
    SYSTICK_VAL   = 0;
    SYSTICK_CTRL  = SYSTICK_ENABLE | SYSTICK_TICKINT | SYSTICK_CLKSOURCE;
}
void systick_handler(void)
{
    ticks++;
    tick_count++;
    if (tick_count >= ticks_per_sec)
    {
        seconds++;
        tick_count = 0;
    }

    /* trigger context switch only after scheduler bootstrap */
    if (scheduler_running)
        *(volatile unsigned int *)0xE000ED04 = (1u << 28);
}

unsigned int get_ticks(void)
{
    return ticks;
}

unsigned int get_uptime(void)
{
    return seconds;
}