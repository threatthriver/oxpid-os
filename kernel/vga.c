#include "vga.h"
#include "ports.h"
#include "string.h"

#define VGA_WIDTH  80
#define VGA_HEIGHT 25
#define VGA_MEMORY ((volatile uint16_t *)0xB8000)

static size_t  cursor_row = 0;
static size_t  cursor_col = 0;
static uint8_t current_color = 0x07;

static inline uint8_t make_color(enum vga_color fg, enum vga_color bg) {
    return (uint8_t)((bg << 4) | (fg & 0x0F));
}

static inline uint16_t make_entry(char c, uint8_t color) {
    return (uint16_t)(((uint16_t)color << 8) | (uint8_t)c);
}

static void update_hw_cursor(void) {
    uint16_t pos = (uint16_t)(cursor_row * VGA_WIDTH + cursor_col);
    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
}

static void scroll(void) {
    size_t row, col;
    for (row = 1; row < VGA_HEIGHT; row++) {
        for (col = 0; col < VGA_WIDTH; col++) {
            VGA_MEMORY[(row - 1) * VGA_WIDTH + col] = VGA_MEMORY[row * VGA_WIDTH + col];
        }
    }
    for (col = 0; col < VGA_WIDTH; col++) {
        VGA_MEMORY[(VGA_HEIGHT - 1) * VGA_WIDTH + col] = make_entry(' ', current_color);
    }
    cursor_row = VGA_HEIGHT - 1;
}

void vga_set_color(enum vga_color fg, enum vga_color bg) {
    current_color = make_color(fg, bg);
}

void vga_clear(void) {
    size_t i;
    for (i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        VGA_MEMORY[i] = make_entry(' ', current_color);
    }
    cursor_row = 0;
    cursor_col = 0;
    update_hw_cursor();
}

void vga_init(void) {
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
    vga_clear();
}

void vga_putchar(char c) {
    if (c == '\n') {
        cursor_col = 0;
        cursor_row++;
    } else if (c == '\r') {
        cursor_col = 0;
    } else if (c == '\b') {
        vga_backspace();
        return;
    } else if (c == '\t') {
        size_t spaces = 4 - (cursor_col % 4);
        while (spaces--) {
            vga_putchar(' ');
        }
        return;
    } else {
        VGA_MEMORY[cursor_row * VGA_WIDTH + cursor_col] = make_entry(c, current_color);
        cursor_col++;
        if (cursor_col >= VGA_WIDTH) {
            cursor_col = 0;
            cursor_row++;
        }
    }

    if (cursor_row >= VGA_HEIGHT) {
        scroll();
    }
    update_hw_cursor();
}

void vga_backspace(void) {
    if (cursor_col > 0) {
        cursor_col--;
    } else if (cursor_row > 0) {
        cursor_row--;
        cursor_col = VGA_WIDTH - 1;
    }
    VGA_MEMORY[cursor_row * VGA_WIDTH + cursor_col] = make_entry(' ', current_color);
    update_hw_cursor();
}

void vga_write(const char *str) {
    while (*str) {
        vga_putchar(*str++);
    }
}

void vga_writeln(const char *str) {
    vga_write(str);
    vga_putchar('\n');
}

void vga_write_uint(uint32_t value) {
    char buf[16];
    utoa(value, buf, 10);
    vga_write(buf);
}
