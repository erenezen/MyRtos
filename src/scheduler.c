#define _GNU_SOURCE
#include "scheduler.h"
#include "context.h"
#include "timer.h"
#include "task.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <ucontext.h>

static ucontext_t   g_main_context;
static ucontext_t   g_idle_context;
static char         g_idle_stack[8192];  
static volatile int g_scheduler_lock;
static int          g_last_task_index;
static volatile int g_running;
static volatile int g_in_idle;

extern void task_set_current(task_tcb_t *task);

static void block_sigalrm(sigset_t *old)
{
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGALRM);
    sigprocmask(SIG_BLOCK, &mask, old);
}

static void restore_sigmask(const sigset_t *old)
{
    sigprocmask(SIG_SETMASK, old, NULL);
}

static void idle_task_func(void)
{
    while (g_running) {
        pause(); // chill until timer fires
    }
}

void scheduler_lock(void)
{
    sigset_t old;
    block_sigalrm(&old);
    g_scheduler_lock++;
    restore_sigmask(&old);
}

void scheduler_unlock(void)
{
    sigset_t old;
    block_sigalrm(&old);
    if (g_scheduler_lock > 0) {
        g_scheduler_lock--;
    }
    restore_sigmask(&old);
}

int scheduler_is_locked(void)
{
    return g_scheduler_lock > 0;
}

void scheduler_wake_sleeping_tasks(void)
{
    uint64_t now = timer_get_ticks();
    int count    = task_get_count();
    task_tcb_t *tasks = task_get_all();

    for (int i = 0; i < count; i++) {
        if (tasks[i].state == TASK_BLOCKED && tasks[i].wake_tick > 0) {
            if (now >= tasks[i].wake_tick) {
                tasks[i].state     = TASK_READY; // wake up!
                tasks[i].wake_tick = 0;
            }
        }
    }
}

task_tcb_t *scheduler_get_next(void)
{
    int count = task_get_count();
    if (count == 0) return NULL;

    task_tcb_t *tasks = task_get_all();

    int max_priority = -1;
    for (int i = 0; i < count; i++) {
        if (tasks[i].state == TASK_READY &&
            (int)tasks[i].priority > max_priority) {
            max_priority = (int)tasks[i].priority;
        }
    }

    if (max_priority < 0) {
        return NULL; 
    }

    int start = (g_last_task_index + 1) % count;
    for (int i = 0; i < count; i++) {
        int idx = (start + i) % count;
        if (tasks[idx].state == TASK_READY &&
            (int)tasks[idx].priority == max_priority) {
            
            g_last_task_index = idx; // save the spot for round-robin
            return &tasks[idx];
        }
    }

    return NULL;
}

void scheduler_run(void)
{
    if (g_scheduler_lock > 0) return; // locked, bail out

    sigset_t old;
    block_sigalrm(&old);

    scheduler_wake_sleeping_tasks();

    task_tcb_t *current = task_get_current();
    task_tcb_t *next    = scheduler_get_next();

    if (!next) {
        int count = task_get_count();
        task_tcb_t *tasks = task_get_all();
        int all_done = 1;
        
        for (int i = 0; i < count; i++) {
            if (tasks[i].state != TASK_TERMINATED) {
                all_done = 0;
                break;
            }
        }

        if (all_done) {
            g_running = 0;
            timer_stop();
            task_set_current(NULL);
            restore_sigmask(&old);
            if (current || g_in_idle) {
                g_in_idle = 0;
                setcontext(&g_main_context); 
            }
            return;
        }

        if (!g_in_idle) {
            task_set_current(NULL);
            g_in_idle = 1; // switch to idle thread

            if (current && current->state == TASK_RUNNING) {
                current->state = TASK_READY;
            }

            restore_sigmask(&old);

            if (current) {
                swapcontext(&current->context, &g_idle_context);
            }
            return;
        }

        restore_sigmask(&old);
        return; // we are already idling
    }

    if (current == next && !g_in_idle) {
        restore_sigmask(&old);
        return; // nothing changed
    }

    if (current && current->state == TASK_RUNNING) {
        current->state = TASK_READY;
    }
    next->state = TASK_RUNNING;
    task_set_current(next);

    int was_idle = g_in_idle;
    g_in_idle = 0;

    restore_sigmask(&old);

    if (was_idle) {
        swapcontext(&g_idle_context, &next->context);
    } else if (current) {
        context_switch(current, next);
    } else {
        swapcontext(&g_main_context, &next->context); // very first switch
    }
}

void scheduler_init(void)
{
    g_scheduler_lock  = 0;
    g_last_task_index = -1;
    g_running         = 0;
    g_in_idle         = 0;

    getcontext(&g_idle_context);
    g_idle_context.uc_stack.ss_sp   = g_idle_stack;
    g_idle_context.uc_stack.ss_size = sizeof(g_idle_stack);
    g_idle_context.uc_link          = &g_main_context;
    makecontext(&g_idle_context, idle_task_func, 0);
}

void scheduler_start(void)
{
    if (task_get_count() == 0) {
        fprintf(stderr, "[RTOS] Error: No tasks created.\n");
        return;
    }

    g_running = 1;

    printf("[RTOS] Scheduler starting with %d task(s).\n", task_get_count());

    scheduler_wake_sleeping_tasks();
    task_tcb_t *first = scheduler_get_next();

    if (!first) {
        fprintf(stderr, "[RTOS] Error: No READY tasks found.\n");
        return;
    }

    first->state = TASK_RUNNING;
    task_set_current(first);

    swapcontext(&g_main_context, &first->context);

    printf("[RTOS] Scheduler exiting.\n");
}
