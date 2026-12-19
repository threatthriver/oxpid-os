#include <oxpid/syscall.h>
#include <oxpid/console.h>
#include <oxpid/sched.h>
#include <oxpid/timer.h>
#include <oxpid/string.h>

extern void isr128(void);
extern bool usermode_handle_exit(int32_t code);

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
        case SYS_write: {
            /* write(fd, buf, len) — fd 1 (stdout) or 2 (stderr) */
            uint32_t fd = frame->ebx;
            const char *buf = (const char *)(uintptr_t)frame->ecx;
            uint32_t len = frame->edx;
            if ((fd == 1 || fd == 2) && buf != NULL) {
                for (uint32_t i = 0; i < len; i++) {
                    kprintf("%c", buf[i]);
                }
                ret = (int32_t)len;
            }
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
        default:
            ret = -38; /* -ENOSYS */
            break;
    }

    frame->eax = (uint32_t)ret;
}

void syscall_init(void) {
    /* Gate 0x80 is installed with DPL=3 (0xEE) inside idt_init() */
}
