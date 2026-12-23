#ifndef OXPID_LIBC_H
#define OXPID_LIBC_H

#include <oxpid/syscall.h>

/*
 * Minimal freestanding user-space C runtime wrappers (liboxpid)
 * invoking OXPID OS kernel syscalls via `int $0x80`.
 */

static inline size_t ox_strlen(const char *s) {
    size_t n = 0;
    while (s && s[n] != '\0') n++;
    return n;
}

static inline int32_t ox_exit(int32_t code) {
    return sys_call(SYS_exit, (uint32_t)code, 0, 0);
}

static inline int32_t ox_open(const char *path, uint32_t flags) {
    return sys_call(SYS_open, (uint32_t)(uintptr_t)path, flags, 0);
}

static inline int32_t ox_read(int32_t fd, void *buf, uint32_t len) {
    return sys_call(SYS_read, (uint32_t)fd, (uint32_t)(uintptr_t)buf, len);
}

static inline int32_t ox_write(int32_t fd, const void *buf, uint32_t len) {
    return sys_call(SYS_write, (uint32_t)fd, (uint32_t)(uintptr_t)buf, len);
}

static inline int32_t ox_close(int32_t fd) {
    return sys_call(SYS_close, (uint32_t)fd, 0, 0);
}

static inline int32_t ox_getpid(void) {
    return sys_call(SYS_getpid, 0, 0, 0);
}

static inline int32_t ox_uptime(void) {
    return sys_call(SYS_uptime, 0, 0, 0);
}

static inline int32_t ox_uname(char *out) {
    return sys_call(SYS_uname, (uint32_t)(uintptr_t)out, 0, 0);
}

static inline int32_t ox_yield(void) {
    return sys_call(SYS_yield, 0, 0, 0);
}

static inline int32_t ox_puts(const char *s) {
    return ox_write(1, s, (uint32_t)ox_strlen(s));
}

#endif /* OXPID_LIBC_H */
