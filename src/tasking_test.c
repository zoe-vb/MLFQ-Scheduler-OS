#include <task.h>
#include <scheduler.h>
#include <systick.h>
#include <uart.h>
#include <printf.h>

/* --- test tasks --- */

static void task_counter(void)
{
    unsigned int count = 0;
    while (1)
    {
        printf("[counter] tick %u\r\n", count++);
        task_sleep(500);
    }
}

static void task_heartbeat(void)
{
    while (1)
    {
        printf("[heartbeat] alive\r\n");
        task_sleep(1000);
    }
}

static void task_fast(void)
{
    unsigned int count = 0;
    while (1)
    {
        printf("[fast] %u\r\n", count++);
        task_sleep(200);
    }
}

static void task_cpu_bound(void)
{
    /* deliberately never sleeps — should sink to lowest MLFQ priority */
    volatile unsigned int work = 0;
    unsigned int reports = 0;
    unsigned int last_print = get_ticks();
    while (1)
    {
        work++;

        /* Report once per second in RTOS time, not by raw loop count. */
        unsigned int now = get_ticks();
        if ((now - last_print) >= 1000)
        {
            printf("[cpu_bound] report %u, prio=%u, work=%u/sec\r\n",
                   reports++,
                   current_task ? current_task->priority : 0,
                   work);
            work = 0;
            last_print = now;
        }
    }
}

static void task_oneshot(void)
{
    printf("[oneshot] started\r\n");
    task_sleep(2000);
    printf("[oneshot] woke after 2 seconds\r\n");
    task_sleep(3000);
    printf("[oneshot] woke after 3 more seconds, now exiting\r\n");
    /* falls off the end — task_exit handles it */
}

/* --- test entry point --- */

void tasking_test(void)
{
    printf("--- tasking test ---\r\n");
    printf("creating tasks...\r\n");

    task_create("counter",   task_counter,   0);
    task_create("heartbeat", task_heartbeat, 0);
    task_create("fast",      task_fast,      0);
    task_create("cpu_bound", task_cpu_bound, 0);
    task_create("oneshot",   task_oneshot,   0);

    printf("starting scheduler\r\n");
    printf("expected behaviour:\r\n");
    printf("  [fast]      prints every ~200ms\r\n");
    printf("  [counter]   prints every ~500ms\r\n");
    printf("  [heartbeat] prints every ~1000ms\r\n");
    printf("  [cpu_bound] prints every ~1000ms with prio/work stats\r\n");
    printf("  [oneshot]   prints at 0s, 2s, 5s then exits cleanly\r\n");
    printf("--------------------\r\n");

    scheduler_start();

    /* never reached */
}