#include <systick.h>

void sleep_ms(unsigned int ms)
{
    unsigned int start_ticks = get_ticks();
    while(get_ticks() - start_ticks < ms);
}