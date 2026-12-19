#include "string.h"

size_t strlen(const char *s) {
    size_t len = 0;
    while (s[len] != '\0') {
        len++;
    }
    return len;
}

int strcmp(const char *a, const char *b) {
    while (*a && (*a == *b)) {
        a++;
        b++;
    }
    return (int)(unsigned char)(*a) - (int)(unsigned char)(*b);
}

int strncmp(const char *a, const char *b, size_t n) {
    size_t i = 0;
    while (i < n && a[i] && (a[i] == b[i])) {
        i++;
    }
    if (i == n) {
        return 0;
    }
    return (int)(unsigned char)a[i] - (int)(unsigned char)b[i];
}

char *strncpy_safe(char *dst, const char *src, size_t dst_size) {
    size_t i = 0;
    if (dst_size == 0) {
        return dst;
    }
    while (i + 1 < dst_size && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
    return dst;
}

void *memset(void *dst, int val, size_t n) {
    uint8_t *p = (uint8_t *)dst;
    size_t i;
    for (i = 0; i < n; i++) {
        p[i] = (uint8_t)val;
    }
    return dst;
}

void utoa(uint32_t value, char *buf, uint32_t base) {
    char tmp[32];
    int i = 0;
    int j = 0;
    const char *digits = "0123456789ABCDEF";

    if (base < 2 || base > 16) {
        buf[0] = '\0';
        return;
    }
    if (value == 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }
    while (value > 0) {
        tmp[i++] = digits[value % base];
        value /= base;
    }
    while (i > 0) {
        buf[j++] = tmp[--i];
    }
    buf[j] = '\0';
}

uint32_t atoi_u32(const char *s) {
    uint32_t res = 0;
    while (*s >= '0' && *s <= '9') {
        res = res * 10 + (uint32_t)(*s - '0');
        s++;
    }
    return res;
}

bool is_space(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}
