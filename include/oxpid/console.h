#ifndef OXPID_CONSOLE_H
#define OXPID_CONSOLE_H

#include <oxpid/types.h>

/* Serial (COM1) debug + interactive console */
void serial_init(void);
void serial_putc(char c);
void serial_write(const char *s);
bool serial_has_char(void);
char serial_getc(void);

/* VGA 80x25 text console */
enum vga_color {
    VGA_BLACK         = 0,
    VGA_BLUE          = 1,
    VGA_GREEN         = 2,
    VGA_CYAN          = 3,
    VGA_RED           = 4,
    VGA_MAGENTA       = 5,
    VGA_BROWN         = 6,
    VGA_LIGHT_GREY    = 7,
    VGA_DARK_GREY     = 8,
    VGA_LIGHT_BLUE    = 9,
    VGA_LIGHT_GREEN   = 10,
    VGA_LIGHT_CYAN    = 11,
    VGA_LIGHT_RED     = 12,
    VGA_LIGHT_MAGENTA = 13,
    VGA_YELLOW        = 14,
    VGA_WHITE         = 15
};

void vga_init(void);
void vga_clear(void);
void vga_set_color(enum vga_color fg, enum vga_color bg);
void vga_putc(char c);
void vga_write(const char *s);

/* Formatted kernel logging (writes to both VGA and COM1 serial) */
void kprintf(const char *fmt, ...);

#endif /* OXPID_CONSOLE_H */
