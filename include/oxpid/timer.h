#ifndef OXPID_TIMER_H
#define OXPID_TIMER_H

#include <oxpid/types.h>

void     timer_init(uint32_t hz);
uint32_t timer_ticks(void);
uint32_t timer_seconds(void);

#endif /* OXPID_TIMER_H */
