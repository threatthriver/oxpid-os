#include <oxpid/console.h>
#include <oxpid/io.h>

#define VGA_WIDTH  80
#define VGA_HEIGHT 25
#define VGA_MEM    ((volatile uint16_t *)0xB8000)

static size_t  vga_row = 0;
static size_t  vga_col = 0;
static uint8_t vga_attr = 0x07;

static inline uint16_t vga_entry(char c, uint8_t attr) {
    return (uint16_t)(((uint16_t)attr << 8) | (uint8_t)c);
}

static void vga_sync_cursor(void) {
    uint16_t pos = (uint16_t)(vga_row * VGA_WIDTH + vga_col);
    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
}

static void vga_scroll(void) {
    size_t r, c;
    for (r = 1; r < VGA_HEIGHT; r++) {
        for (c = 0; c < VGA_WIDTH; c++) {
            VGA_MEM[(r - 1) * VGA_WIDTH + c] = VGA_MEM[r * VGA_WIDTH + c];
        }
    }
    for (c = 0; c < VGA_WIDTH; c++) {
        VGA_MEM[(VGA_HEIGHT - 1) * VGA_WIDTH + c] = vga_entry(' ', vga_attr);
    }
    vga_row = VGA_HEIGHT - 1;
}

void vga_set_color(enum vga_color fg, enum vga_color bg) {
    vga_attr = (uint8_t)((bg << 4) | (fg & 0x0F));
}

void vga_clear(void) {
    size_t i;
    for (i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        VGA_MEM[i] = vga_entry(' ', vga_attr);
    }
    vga_row = 0;
    vga_col = 0;
    vga_sync_cursor();
}

void vga_init(void) {
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
    vga_clear();
}

void vga_putc(char c) {
    if (c == '\n') {
        vga_col = 0;
        vga_row++;
    } else if (c == '\r') {
        vga_col = 0;
    } else if (c == '\b') {
        if (vga_col > 0) {
            vga_col--;
        } else if (vga_row > 0) {
            vga_row--;
            vga_col = VGA_WIDTH - 1;
        }
        VGA_MEM[vga_row * VGA_WIDTH + vga_col] = vga_entry(' ', vga_attr);
    } else if (c == '\t') {
        size_t n = 4 - (vga_col % 4);
        while (n--) {
            vga_putc(' ');
        }
        return;
    } else {
        VGA_MEM[vga_row * VGA_WIDTH + vga_col] = vga_entry(c, vga_attr);
        vga_col++;
        if (vga_col >= VGA_WIDTH) {
            vga_col = 0;
            vga_row++;
        }
    }

    if (vga_row >= VGA_HEIGHT) {
        vga_scroll();
    }
    vga_sync_cursor();
}

void vga_write(const char *s) {
    while (*s) {
        vga_putc(*s++);
    }
}
