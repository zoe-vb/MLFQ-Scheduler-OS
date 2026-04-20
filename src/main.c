#include <systick.h>
#include <sleep.h>
#include <uart.h>
#include <printf.h>
#include <malloc.h>

void tasking_test(void);
void scheduler_init(void);

int main(void) 
{
    uart_init();
    uart_puts("\r\n[boot] uart online\r\n");

    systick_init(1000);
    scheduler_init();

    printf("Booted.\r\n");

    tasking_test();
    unsigned int minutes = 0;
    unsigned int seconds = 0;
    while (1)
    {
        sleep_ms(1000);
        seconds += 1;
        if(seconds % 60 == 0)
        {
            minutes += 1;
            seconds = 0;
        }

        printf("Uptime: %02d:%02d\r", minutes, seconds);

    }
}

void hardfault_handler(void)
{
    uart_puts("Hardfault.\r\n");
    while(1);
}