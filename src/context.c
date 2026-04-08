#define _GNU_SOURCE
#include "context.h"

#include <stdio.h>
#include <stdlib.h>
#include <ucontext.h>

void context_init(task_tcb_t *task)
{
    (void)task;
}

void context_switch(task_tcb_t *from, task_tcb_t *to)
{
    if (!from || !to) return;

    if (from == to) {
        return; 
    }

    if (swapcontext(&from->context, &to->context) == -1) {
        fprintf(stderr, "[RTOS] Error: swapcontext failed.\n");
        abort(); // panic
    }
}
