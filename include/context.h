#ifndef MYRTOS_CONTEXT_H
#define MYRTOS_CONTEXT_H

#include "task.h"

#ifdef __cplusplus
extern "C" {
#endif

void context_init(task_tcb_t *task);

void context_switch(task_tcb_t *from, task_tcb_t *to); // actually jumps context

#ifdef __cplusplus
}
#endif

#endif
