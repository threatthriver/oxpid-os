#ifndef BITLANG_PORTS_H
#define BITLANG_PORTS_H

#include "types.h"

static inline void outb(uint16_t port, uint8_t value) {
#if defined(__i386__) || defined(__x86_64__)
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
#else
    (void)port;
    (void)value;
#endif
}

static inline uint8_t inb(uint16_t port) {
#if defined(__i386__) || defined(__x86_64__)
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
#else
    (void)port;
    return 0;
#endif
}

static inline void outw(uint16_t port, uint16_t value) {
#if defined(__i386__) || defined(__x86_64__)
    __asm__ volatile ("outw %0, %1" : : "a"(value), "Nd"(port));
#else
    (void)port;
    (void)value;
#endif
}

static inline uint16_t inw(uint16_t port) {
#if defined(__i386__) || defined(__x86_64__)
    uint16_t ret;
    __asm__ volatile ("inw %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
#else
    (void)port;
    return 0;
#endif
}

static inline void io_wait(void) {
    outb(0x80, 0);
}

#endif /* BITLANG_PORTS_H */
