#include <oxpid/syscall.h>
#include <oxpid/console.h>
#include <oxpid/sched.h>
#include <oxpid/timer.h>
#include <oxpid/string.h>
#include <oxpid/vfs.h>

extern void isr128(void);
extern bool usermode_handle_exit(int32_t code);

struct fd_entry {
    bool     used;
    uint32_t flags;
    char     path[64];
    size_t   offset;
    char     data[512];
    size_t   length;
};

static struct fd_entry g_fds[MAX_OPEN_FILES];

static int32_t fd_open(const char *path, uint32_t flags) {
    if (path == NULL || path[0] == '\0') {
        return -1;
    }
    int slot = -1;
    for (int i = 3; i < MAX_OPEN_FILES; i++) {
        if (!g_fds[i].used) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        return -1;
    }

    if (flags & O_WRONLY) {
        if (flags & O_CREAT) {
            vfs_create(path, "");
        }
        g_fds[slot].data[0] = '\0';
        g_fds[slot].length = 0;
        g_fds[slot].offset = 0;
    } else {
        int n = vfs_read(path, g_fds[slot].data, sizeof(g_fds[slot].data) - 1u);
        if (n < 0) {
            return -1;
        }
        g_fds[slot].data[n] = '\0';
        g_fds[slot].length = (size_t)n;
        g_fds[slot].offset = 0;
    }

    g_fds[slot].flags = flags;
    size_t plen = strlen(path);
    if (plen >= sizeof(g_fds[slot].path)) {
        plen = sizeof(g_fds[slot].path) - 1u;
    }
    memcpy(g_fds[slot].path, path, plen);
    g_fds[slot].path[plen] = '\0';
    g_fds[slot].used = true;
    return (int32_t)slot;
}

static int32_t fd_write(uint32_t fd, const char *buf, uint32_t len) {
    if (buf == NULL) {
        return -1;
    }
    if (fd == 1u || fd == 2u) {
        for (uint32_t i = 0; i < len; i++) {
            kprintf("%c", buf[i]);
        }
        return (int32_t)len;
    }
    if (fd < 3u || fd >= MAX_OPEN_FILES || !g_fds[fd].used) {
        return -1;
    }
    struct fd_entry *e = &g_fds[fd];
    if (!(e->flags & O_WRONLY)) {
        return -1;
    }
    size_t max_data = sizeof(e->data) - 1u;
    size_t to_copy = len;
    if (e->length + to_copy > max_data) {
        to_copy = max_data - e->length;
    }
    if (to_copy > 0) {
        memcpy(e->data + e->length, buf, to_copy);
        e->length += to_copy;
        e->data[e->length] = '\0';
    }
    if (!vfs_write(e->path, e->data)) {
        return -1;
    }
    return (int32_t)to_copy;
}

static int32_t fd_read(uint32_t fd, char *buf, uint32_t len) {
    if (buf == NULL || fd < 3u || fd >= MAX_OPEN_FILES || !g_fds[fd].used) {
        return -1;
    }
    struct fd_entry *e = &g_fds[fd];
    if (e->offset >= e->length) {
        return 0;
    }
    size_t avail = e->length - e->offset;
    size_t to_copy = (len < avail) ? len : avail;
    memcpy(buf, e->data + e->offset, to_copy);
    e->offset += to_copy;
    return (int32_t)to_copy;
}

static int32_t fd_close(uint32_t fd) {
    if (fd < 3u || fd >= MAX_OPEN_FILES || !g_fds[fd].used) {
        return -1;
    }
    g_fds[fd].used = false;
    g_fds[fd].flags = 0;
    g_fds[fd].offset = 0;
    g_fds[fd].length = 0;
    g_fds[fd].path[0] = '\0';
    return 0;
}

int32_t sys_call(uint32_t num, uint32_t a1, uint32_t a2, uint32_t a3) {
    int32_t ret;
    __asm__ volatile ("int $0x80"
                      : "=a"(ret)
                      : "a"(num), "b"(a1), "c"(a2), "d"(a3)
                      : "memory");
    return ret;
}

void syscall_dispatch(struct int_frame *frame) {
    uint32_t num = frame->eax;
    int32_t ret = -1;

    switch (num) {
        case SYS_exit:
            if (usermode_handle_exit((int32_t)frame->ebx)) {
                return;
            }
            kprintf("[syscall] exit(%d) from pid %u\n", (int32_t)frame->ebx, sched_current_pid());
            ret = 0;
            break;
        case SYS_open: {
            const char *path = (const char *)(uintptr_t)frame->ebx;
            uint32_t flags = frame->ecx;
            ret = fd_open(path, flags);
            break;
        }
        case SYS_read: {
            uint32_t fd = frame->ebx;
            char *buf = (char *)(uintptr_t)frame->ecx;
            uint32_t len = frame->edx;
            ret = fd_read(fd, buf, len);
            break;
        }
        case SYS_close:
            ret = fd_close(frame->ebx);
            break;
        case SYS_write: {
            uint32_t fd = frame->ebx;
            const char *buf = (const char *)(uintptr_t)frame->ecx;
            uint32_t len = frame->edx;
            ret = fd_write(fd, buf, len);
            break;
        }
        case SYS_getpid:
            ret = (int32_t)sched_current_pid();
            break;
        case SYS_uptime:
            ret = (int32_t)timer_seconds();
            break;
        case SYS_uname: {
            char *out = (char *)(uintptr_t)frame->ebx;
            if (out != NULL) {
                const char *u = "OXPID oxpid 1.0.0-i686 #1 PREEMPT i686 OXPID/OS";
                size_t len = strlen(u) + 1u;
                memcpy(out, u, len);
                ret = 0;
            }
            break;
        }
        case SYS_yield:
            sched_yield();
            ret = 0;
            break;
        default:
            ret = -38; /* -ENOSYS */
            break;
    }

    frame->eax = (uint32_t)ret;
}

void syscall_init(void) {
    memset(g_fds, 0, sizeof(g_fds));
    /* Gate 0x80 is installed with DPL=3 (0xEE) inside idt_init() */
}
