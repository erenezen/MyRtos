#ifndef MYRTOS_H
#define MYRTOS_H

#include "task.h"
#include "context.h"
#include "scheduler.h"
#include "sync.h"
#include "timer.h"

#ifdef __cplusplus
extern "C" {
#endif

void myrtos_init(void);

void myrtos_start(uint32_t tick_ms); // starts the kernel and blocks

void rtos_log(const char *fmt, ...);

#ifdef __cplusplus
}
#endif

#endif
