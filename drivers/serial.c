#include <oxpid/console.h>
#include <oxpid/io.h>

#define COM1 0x3F8

void serial_init(void) {
    outb(COM1 + 1, 0x00); /* Disable interrupts */
    outb(COM1 + 3, 0x80); /* Enable DLAB (baud rate divisor) */
    outb(COM1 + 0, 0x03); /* 38400 baud (lo byte) */
    outb(COM1 + 1, 0x00); /* 38400 baud (hi byte) */
    outb(COM1 + 3, 0x03); /* 8 bits, no parity, 1 stop bit */
    outb(COM1 + 2, 0xC7); /* Enable FIFO, clear, 14-byte threshold */
    outb(COM1 + 4, 0x0B); /* IRQs enabled, RTS/DSR set */
}

static int serial_tx_ready(void) {
    return inb(COM1 + 5) & 0x20;
}

void serial_putc(char c) {
    if (c == '\n') {
        while (!serial_tx_ready()) {
        }
        outb(COM1, '\r');
    }
    while (!serial_tx_ready()) {
    }
    outb(COM1, (uint8_t)c);
}

void serial_write(const char *s) {
    while (*s) {
        serial_putc(*s++);
    }
}

bool serial_has_char(void) {
    return (inb(COM1 + 5) & 0x01u) != 0;
}

char serial_getc(void) {
    char c = (char)inb(COM1);
    if (c == '\r') {
        return '\n';
    }
    if (c == 0x7F) {
        return '\b';
    }
    return c;
}
