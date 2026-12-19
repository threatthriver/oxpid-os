#include <oxpid/console.h>
#include <oxpid/log.h>
#include <stdarg.h>

static void console_putc(char c) {
    vga_putc(c);
    serial_putc(c);
    klog_putc(c);
}

static void console_puts(const char *s) {
    if (s == NULL) {
        s = "(null)";
    }
    while (*s) {
        console_putc(*s++);
    }
}

static void print_uint(uint32_t value, uint32_t base, bool upper) {
    char buf[32];
    const char *digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    int i = 0;

    if (value == 0) {
        console_putc('0');
        return;
    }
    while (value > 0) {
        buf[i++] = digits[value % base];
        value /= base;
    }
    while (i > 0) {
        console_putc(buf[--i]);
    }
}

static void print_int(int32_t value) {
    if (value < 0) {
        console_putc('-');
        print_uint((uint32_t)(-value), 10, false);
    } else {
        print_uint((uint32_t)value, 10, false);
    }
}

void kprintf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);

    while (*fmt) {
        if (*fmt != '%') {
            console_putc(*fmt++);
            continue;
        }
        fmt++;
        switch (*fmt) {
            case 's':
                console_puts(va_arg(ap, const char *));
                break;
            case 'c':
                console_putc((char)va_arg(ap, int));
                break;
            case 'd':
            case 'i':
                print_int(va_arg(ap, int32_t));
                break;
            case 'u':
                print_uint(va_arg(ap, uint32_t), 10, false);
                break;
            case 'x':
                print_uint(va_arg(ap, uint32_t), 16, false);
                break;
            case 'X':
                print_uint(va_arg(ap, uint32_t), 16, true);
                break;
            case 'p':
                console_puts("0x");
                print_uint((uint32_t)(uintptr_t)va_arg(ap, void *), 16, false);
                break;
            case '%':
                console_putc('%');
                break;
            default:
                console_putc('%');
                if (*fmt) {
                    console_putc(*fmt);
                }
                break;
        }
        if (*fmt) {
            fmt++;
        }
    }

    va_end(ap);
}
