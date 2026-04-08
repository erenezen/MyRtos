#ifndef MYRTOS_SCHEDULER_H
#define MYRTOS_SCHEDULER_H

#include "task.h"

#ifdef __cplusplus
extern "C" {
#endif

void scheduler_init(void);

void scheduler_start(void);

void scheduler_run(void);

task_tcb_t *scheduler_get_next(void);

void scheduler_wake_sleeping_tasks(void);

void scheduler_lock(void);
void scheduler_unlock(void);
int scheduler_is_locked(void);

#ifdef __cplusplus
}
#endif

#endif
