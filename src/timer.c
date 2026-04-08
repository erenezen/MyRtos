#define _GNU_SOURCE
#include "timer.h"
#include "scheduler.h"

#include <stdio.h>
#include <signal.h>
#include <sys/time.h>

static volatile uint64_t g_tick_count = 0;
static uint32_t          g_tick_ms    = 10;

static void timer_signal_handler(int signum)
{
    (void)signum;

    g_tick_count++;

    if (scheduler_is_locked()) {
        return;
    }

    scheduler_run(); // tell scheduler to do its job
}

void timer_init(uint32_t tick_ms)
{
    g_tick_ms    = tick_ms;
    g_tick_count = 0;

    struct sigaction sa;
    sa.sa_handler = timer_signal_handler;
    sa.sa_flags   = SA_RESTART;
    sigemptyset(&sa.sa_mask);

    if (sigaction(SIGALRM, &sa, NULL) == -1) {
        perror("[RTOS] Error: sigaction");
        return;
    }

    struct itimerval timer;
    timer.it_value.tv_sec     = 0;
    timer.it_value.tv_usec    = (long)tick_ms * 1000;
    timer.it_interval.tv_sec  = 0;
    timer.it_interval.tv_usec = (long)tick_ms * 1000;

    if (setitimer(ITIMER_REAL, &timer, NULL) == -1) {
        perror("[RTOS] Error: setitimer");
        return;
    }

    printf("[RTOS] Timer initialized: tick = %u ms\n", tick_ms);
}

void timer_stop(void)
{
    struct itimerval timer;
    timer.it_value.tv_sec     = 0;
    timer.it_value.tv_usec    = 0;
    timer.it_interval.tv_sec  = 0;
    timer.it_interval.tv_usec = 0;

    setitimer(ITIMER_REAL, &timer, NULL);
    
    signal(SIGALRM, SIG_DFL); // reset signal
}

uint64_t timer_get_ticks(void)
{
    return g_tick_count;
}

uint32_t timer_get_tick_ms(void)
{
    return g_tick_ms;
}

uint64_t timer_ms_to_ticks(uint32_t ms)
{
    if (g_tick_ms == 0) return 0;
    return (uint64_t)(ms + g_tick_ms - 1) / g_tick_ms;
}
