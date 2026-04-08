#ifndef MYRTOS_TASK_H
#define MYRTOS_TASK_H

#include <stdint.h>
#include <stddef.h>
#include <ucontext.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TASK_READY,
    TASK_RUNNING,
    TASK_BLOCKED,
    TASK_SUSPENDED,
    TASK_TERMINATED
} task_state_t;

typedef void (*task_func_t)(void *arg);

#define MAX_TASKS           16
#define DEFAULT_STACK_SIZE  (64 * 1024)
#define TASK_NAME_MAX       32

typedef struct task_tcb {
    uint32_t        id;
    char            name[TASK_NAME_MAX];
    task_state_t    state;
    uint8_t         priority;

    void           *stack_base;
    size_t          stack_size;
    ucontext_t      context; // POSIX context used for switching

    uint64_t        wake_tick;
    struct task_tcb *next;

    void           *arg;
    task_func_t     entry;
} task_tcb_t;

int task_create(const char *name, task_func_t entry, void *arg,
                uint8_t priority, size_t stack_size);

void task_yield(void);

void task_sleep(uint32_t ms);

task_tcb_t *task_get_current(void);
task_tcb_t *task_get_by_id(int id);
int task_get_count(void);
task_tcb_t *task_get_all(void);

#ifdef __cplusplus
}
#endif

#endif
