#define _GNU_SOURCE
#include "myrtos.h"

#include <stdio.h>
#include <stdarg.h>

void myrtos_init(void)
{
    scheduler_init(); // setup scheduler structures

    printf("========================================\n");
    printf("  MyRTOS v1.0\n");
    printf("  Author: Eren Ezen\n");
    printf("========================================\n");
}

void myrtos_start(uint32_t tick_ms)
{
    printf("[RTOS] Starting kernel with %u ms tick period.\n", tick_ms);

    timer_init(tick_ms); // start the system timer
    scheduler_start();
}

void rtos_log(const char *fmt, ...)
{
    task_tcb_t *current = task_get_current();
    uint64_t ticks = timer_get_ticks();

    printf("[%06lu]", (unsigned long)ticks);
    if (current) {
        printf("[%-16s] ", current->name);
    } else {
        printf("[%-16s] ", "kernel");
    }

    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);

    fflush(stdout);
}
