#ifndef MYRTOS_TIMER_H
#define MYRTOS_TIMER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void timer_init(uint32_t tick_ms);

void timer_stop(void);

uint64_t timer_get_ticks(void);

uint32_t timer_get_tick_ms(void);

uint64_t timer_ms_to_ticks(uint32_t ms);

#ifdef __cplusplus
}
#endif

#endif
