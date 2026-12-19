#include "timer.h"
#include "idt.h"
#include "ports.h"

static volatile uint32_t tick_count = 0;
static uint32_t timer_hz = 100;

static void timer_callback(struct registers *regs) {
    (void)regs;
    tick_count++;
}

void timer_init(uint32_t frequency_hz) {
    uint32_t divisor;
    if (frequency_hz == 0) {
        frequency_hz = 100;
    }
    timer_hz = frequency_hz;
    divisor = 1193180 / frequency_hz;

    irq_register_handler(0, timer_callback);

    outb(0x43, 0x36); /* Channel 0, lobyte/hibyte, mode 3 square wave */
    outb(0x40, (uint8_t)(divisor & 0xFF));
    outb(0x40, (uint8_t)((divisor >> 8) & 0xFF));
}

uint32_t timer_get_ticks(void) {
    return tick_count;
}

uint32_t timer_get_seconds(void) {
    return tick_count / timer_hz;
}
