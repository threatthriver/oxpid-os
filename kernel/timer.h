#ifndef BITLANG_TIMER_H
#define BITLANG_TIMER_H

#include "types.h"

void     timer_init(uint32_t frequency_hz);
uint32_t timer_get_ticks(void);
uint32_t timer_get_seconds(void);

#endif /* BITLANG_TIMER_H */
