#include <oxpid/timer.h>
#include <oxpid/arch.h>
#include <oxpid/io.h>
#include <oxpid/sched.h>

static volatile uint32_t g_ticks = 0;
static uint32_t g_hz = 100;

static void timer_irq(struct int_frame *frame) {
    (void)frame;
    g_ticks++;
    sched_tick();
}

void timer_init(uint32_t hz) {
    uint32_t divisor;
    if (hz == 0) {
        hz = 100;
    }
    g_hz = hz;
    divisor = 1193180 / hz;

    irq_install_handler(0, timer_irq);
    outb(0x43, 0x36);
    outb(0x40, (uint8_t)(divisor & 0xFF));
    outb(0x40, (uint8_t)((divisor >> 8) & 0xFF));
}

uint32_t timer_ticks(void) {
    return g_ticks;
}

uint32_t timer_seconds(void) {
    return g_ticks / g_hz;
}
