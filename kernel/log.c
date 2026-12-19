#include <oxpid/log.h>
#include <oxpid/console.h>

#define KLOG_SIZE 8192u

static char   g_klog[KLOG_SIZE];
static size_t g_head = 0;
static size_t g_count = 0;

void klog_init(void) {
    g_head = 0;
    g_count = 0;
}

void klog_putc(char c) {
    g_klog[g_head] = c;
    g_head = (g_head + 1u) % KLOG_SIZE;
    if (g_count < KLOG_SIZE) {
        g_count++;
    }
}

void klog_write(const char *s) {
    while (*s) {
        klog_putc(*s++);
    }
}

size_t klog_read(char *out, size_t max_len) {
    if (max_len == 0) {
        return 0;
    }
    size_t n = (g_count < max_len - 1u) ? g_count : (max_len - 1u);
    size_t start = (g_head + KLOG_SIZE - n) % KLOG_SIZE;
    for (size_t i = 0; i < n; i++) {
        out[i] = g_klog[(start + i) % KLOG_SIZE];
    }
    out[n] = '\0';
    return n;
}

void klog_dump(void) {
    size_t start = (g_head + KLOG_SIZE - g_count) % KLOG_SIZE;
    for (size_t i = 0; i < g_count; i++) {
        char c = g_klog[(start + i) % KLOG_SIZE];
        vga_putc(c);
        serial_putc(c);
    }
}
