#define _GNU_SOURCE
#include "task.h"
#include "scheduler.h"
#include "timer.h"
#include "context.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

static task_tcb_t   g_tasks[MAX_TASKS];
static int          g_task_count = 0;
static task_tcb_t  *g_current_task = NULL;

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

static void task_wrapper(void)
{
    task_tcb_t *self = g_current_task; // grab current task
    
    if (self && self->entry) {
        self->entry(self->arg);
    }

    if (self) {
        self->state = TASK_TERMINATED; // mark as done
    }

    while (1) {
        task_yield(); // wait forever
    }
}

int task_create(const char *name,
                task_func_t entry,
                void *arg,
                uint8_t priority,
                size_t stack_size)
{
    if (g_task_count >= MAX_TASKS) {
        fprintf(stderr, "[RTOS] Error: MAX_TASKS reached.\n");
        return -1;
    }

    if (!entry) {
        fprintf(stderr, "[RTOS] Error: Null task entry.\n");
        return -1;
    }

    if (stack_size == 0) {
        stack_size = DEFAULT_STACK_SIZE; // fallback to default
    }

    task_tcb_t *task = &g_tasks[g_task_count];
    memset(task, 0, sizeof(task_tcb_t));

    task->id        = (uint32_t)g_task_count;
    task->state     = TASK_READY;
    task->priority  = priority;
    task->entry     = entry;
    task->arg       = arg;
    task->wake_tick = 0;
    task->next      = NULL;

    if (name) {
        strncpy(task->name, name, TASK_NAME_MAX - 1);
        task->name[TASK_NAME_MAX - 1] = '\0';
    } else {
        snprintf(task->name, TASK_NAME_MAX, "task_%d", g_task_count);
    }

    task->stack_base = malloc(stack_size);
    if (!task->stack_base) {
        fprintf(stderr, "[RTOS] Error: Stack allocation failed.\n");
        return -1;
    }
    task->stack_size = stack_size;

    if (getcontext(&task->context) == -1) {
        fprintf(stderr, "[RTOS] Error: getcontext failed.\n");
        free(task->stack_base);
        return -1;
    }

    task->context.uc_stack.ss_sp   = task->stack_base;
    task->context.uc_stack.ss_size = task->stack_size;
    task->context.uc_link          = NULL;

    makecontext(&task->context, task_wrapper, 0);

    int id = g_task_count;
    g_task_count++;

    printf("[RTOS] Task created: id=%d name='%s' priority=%d stack=%zu\n",
           id, task->name, task->priority, task->stack_size);

    return id;
}

void task_yield(void)
{
    scheduler_run(); // hand cpu to someone else
}

void task_sleep(uint32_t ms)
{
    if (!g_current_task) return;

    uint64_t ticks_to_sleep = timer_ms_to_ticks(ms);
    if (ticks_to_sleep == 0) ticks_to_sleep = 1;

    sigset_t old;
    block_sigalrm(&old); // protect from timer interrupts

    g_current_task->wake_tick = timer_get_ticks() + ticks_to_sleep;
    g_current_task->state     = TASK_BLOCKED;

    restore_sigmask(&old);

    task_yield();
}

task_tcb_t *task_get_current(void)
{
    return g_current_task;
}

void task_set_current(task_tcb_t *task)
{
    g_current_task = task;
}

task_tcb_t *task_get_by_id(int id)
{
    if (id < 0 || id >= g_task_count) return NULL;
    return &g_tasks[id];
}

int task_get_count(void)
{
    return g_task_count;
}

task_tcb_t *task_get_all(void)
{
    return g_tasks;
}
