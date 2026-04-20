#ifndef SYSTICK_H
#define SYSTICK_H
void systick_init(unsigned int ticks_per_second);
unsigned int get_ticks(void);
unsigned int get_uptime(void);
#endif