#ifndef MYRTOS_SYNC_H
#define MYRTOS_SYNC_H

#include "task.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MUTEX_WAIT_QUEUE_SIZE  MAX_TASKS

typedef struct {
    volatile int    locked;
    task_tcb_t     *owner;
    task_tcb_t     *wait_queue[MUTEX_WAIT_QUEUE_SIZE];
    int             wait_count;
} mutex_t;

void mutex_init(mutex_t *m);

void mutex_lock(mutex_t *m);
void mutex_unlock(mutex_t *m);

int mutex_trylock(mutex_t *m);

#define SEM_WAIT_QUEUE_SIZE  MAX_TASKS

typedef struct {
    volatile int    count;
    task_tcb_t     *wait_queue[SEM_WAIT_QUEUE_SIZE];
    int             wait_count;
} semaphore_t;

void sem_init_rtos(semaphore_t *s, int initial);

void sem_wait(semaphore_t *s);
void sem_post(semaphore_t *s);

int sem_trywait(semaphore_t *s);

#ifdef __cplusplus
}
#endif

#endif
