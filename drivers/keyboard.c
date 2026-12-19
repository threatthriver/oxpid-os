#include <oxpid/keyboard.h>
#include <oxpid/arch.h>
#include <oxpid/io.h>
#include <oxpid/console.h>

#define KBD_BUF_SIZE 128

static volatile char   g_buf[KBD_BUF_SIZE];
static volatile size_t g_head = 0;
static volatile size_t g_tail = 0;
static bool            g_shift = false;

static const char sc_normal[128] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
    '*', 0, ' ', 0
};

static const char sc_shift[128] = {
    0,  27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
    0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
    '*', 0, ' ', 0
};

static void buf_push(char c) {
    size_t next = (g_head + 1) % KBD_BUF_SIZE;
    if (next != g_tail) {
        g_buf[g_head] = c;
        g_head = next;
    }
}

static void kbd_irq(struct int_frame *frame) {
    uint8_t sc = inb(0x60);
    (void)frame;

    if (sc & 0x80) {
        uint8_t rel = sc & 0x7F;
        if (rel == 0x2A || rel == 0x36) {
            g_shift = false;
        }
        return;
    }

    if (sc == 0x2A || sc == 0x36) {
        g_shift = true;
        return;
    }

    if (sc < 128) {
        char c = g_shift ? sc_shift[sc] : sc_normal[sc];
        if (c != 0) {
            buf_push(c);
        }
    }
}

void keyboard_init(void) {
    irq_install_handler(1, kbd_irq);
}

bool keyboard_try_getchar(char *out) {
    if (g_head != g_tail) {
        *out = g_buf[g_tail];
        g_tail = (g_tail + 1) % KBD_BUF_SIZE;
        return true;
    }
    if (serial_has_char()) {
        *out = serial_getc();
        return true;
    }
    return false;
}

char keyboard_getchar(void) {
    char c;
    for (;;) {
        if (keyboard_try_getchar(&c)) {
            return c;
        }
        __asm__ volatile ("hlt");
    }
}
