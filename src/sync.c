#define _GNU_SOURCE
#include "sync.h"
#include "scheduler.h"
#include "task.h"

#include <stdio.h>
#include <string.h>
#include <signal.h>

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

static task_tcb_t *dequeue_highest_priority(task_tcb_t **queue, int *count)
{
    if (*count == 0) return NULL;

    int best_idx = 0;
    for (int i = 1; i < *count; i++) {
        if (queue[i]->priority > queue[best_idx]->priority) {
            best_idx = i;
        }
    }

    task_tcb_t *best = queue[best_idx];

    // shift elements left to fill the gap
    for (int i = best_idx; i < *count - 1; i++) {
        queue[i] = queue[i + 1];
    }
    (*count)--;

    return best;
}

void mutex_init(mutex_t *m)
{
    if (!m) return;
    
    m->locked     = 0;
    m->owner      = NULL;
    m->wait_count = 0;
    memset(m->wait_queue, 0, sizeof(m->wait_queue));
}

void mutex_lock(mutex_t *m)
{
    if (!m) return;

    task_tcb_t *current = task_get_current();
    if (!current) return;

    sigset_t old;
    block_sigalrm(&old);

    if (!m->locked) {
        m->locked = 1;
        m->owner  = current;
        restore_sigmask(&old);
        return;
    }

    if (m->owner == current) {
        fprintf(stderr, "[RTOS] Warning: ignoring relock attempt.\n");
        restore_sigmask(&old);
        return; // don't deadlock yourself
    }

    if (m->wait_count < MUTEX_WAIT_QUEUE_SIZE) {
        m->wait_queue[m->wait_count++] = current; // put in waitlist
    }

    current->state = TASK_BLOCKED;
    current->wake_tick = 0;

    restore_sigmask(&old);
    
    task_yield(); // wait for our turn
}

void mutex_unlock(mutex_t *m)
{
    if (!m) return;

    task_tcb_t *current = task_get_current();

    sigset_t old;
    block_sigalrm(&old);

    if (!m->locked || m->owner != current) {
        restore_sigmask(&old);
        return;
    }

    if (m->wait_count > 0) {
        task_tcb_t *waiter = dequeue_highest_priority(
            m->wait_queue, &m->wait_count);
            
        if (waiter) {
            waiter->state = TASK_READY;
            m->owner      = waiter;
        }
    } else {
        m->locked = 0; // release completely
        m->owner  = NULL;
    }

    restore_sigmask(&old);
}

int mutex_trylock(mutex_t *m)
{
    if (!m) return -1;

    task_tcb_t *current = task_get_current();
    if (!current) return -1;

    sigset_t old;
    block_sigalrm(&old);

    if (!m->locked) {
        m->locked = 1;
        m->owner  = current;
        restore_sigmask(&old);
        return 0; // got it
    }

    restore_sigmask(&old);
    return -1;
}

void sem_init_rtos(semaphore_t *s, int initial)
{
    if (!s) return;
    s->count      = initial;
    s->wait_count = 0;
    memset(s->wait_queue, 0, sizeof(s->wait_queue));
}

void sem_wait(semaphore_t *s)
{
    if (!s) return;

    task_tcb_t *current = task_get_current();
    if (!current) return;

    sigset_t old;
    block_sigalrm(&old);

    if (s->count > 0) {
        s->count--;
        restore_sigmask(&old);
        return;
    }

    if (s->wait_count < SEM_WAIT_QUEUE_SIZE) {
        s->wait_queue[s->wait_count++] = current;
    }

    current->state     = TASK_BLOCKED;
    current->wake_tick = 0;

    restore_sigmask(&old);
    task_yield();
}

void sem_post(semaphore_t *s)
{
    if (!s) return;

    sigset_t old;
    block_sigalrm(&old);

    if (s->wait_count > 0) {
        task_tcb_t *waiter = dequeue_highest_priority(
            s->wait_queue, &s->wait_count);
        if (waiter) {
            waiter->state = TASK_READY;
        }
    } else {
        s->count++; // no one is waiting
    }

    restore_sigmask(&old);
}

int sem_trywait(semaphore_t *s)
{
    if (!s) return -1;

    sigset_t old;
    block_sigalrm(&old);

    if (s->count > 0) {
        s->count--;
        restore_sigmask(&old);
        return 0;
    }

    restore_sigmask(&old);
    return -1;
}
