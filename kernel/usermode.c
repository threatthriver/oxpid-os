#include <oxpid/types.h>
#include <oxpid/arch.h>
#include <oxpid/console.h>
#include <oxpid/syscall.h>

extern void usermode_call_ring3(uint32_t entry_eip, uint32_t user_esp);
extern void usermode_longjmp_back(void);
extern void paging_allow_user_range(uint32_t start_addr, uint32_t size_bytes);
extern uint8_t _kernel_end;

static uint8_t g_ring3_kstack[4096] __attribute__((aligned(16)));
static uint8_t g_ring3_ustack[4096] __attribute__((aligned(16)));
static bool    g_in_ring3_demo = false;

static inline int32_t ring3_syscall(uint32_t num, uint32_t a1, uint32_t a2, uint32_t a3) {
    int32_t ret;
    __asm__ volatile ("int $0x80"
                      : "=a"(ret)
                      : "a"(num), "b"(a1), "c"(a2), "d"(a3)
                      : "memory");
    return ret;
}

static void user_program_main(void) {
    const char msg[] = "[Ring 3] Hello from unprivileged user mode via int 0x80!\n";
    const char path[] = "/etc/os-release";
    char buf[128];
    int32_t pid = 0;
    int32_t fd = -1;
    int32_t nread = 0;
    int32_t exit_code = 0;

    ring3_syscall(SYS_write, 1u, (uint32_t)(uintptr_t)msg, (uint32_t)(sizeof(msg) - 1u));
    pid = ring3_syscall(SYS_getpid, 0u, 0u, 0u);
    (void)pid;

    fd = ring3_syscall(SYS_open, (uint32_t)(uintptr_t)path, O_RDONLY, 0u);
    if (fd >= 3) {
        nread = ring3_syscall(SYS_read, (uint32_t)fd, (uint32_t)(uintptr_t)buf, (uint32_t)(sizeof(buf) - 1u));
        if (nread > 0) {
            const char hdr[] = "[Ring 3] Read /etc/os-release via SYS_open/SYS_read:\n";
            ring3_syscall(SYS_write, 1u, (uint32_t)(uintptr_t)hdr, (uint32_t)(sizeof(hdr) - 1u));
            ring3_syscall(SYS_write, 1u, (uint32_t)(uintptr_t)buf, (uint32_t)nread);
        } else {
            exit_code = 2;
        }
        ring3_syscall(SYS_close, (uint32_t)fd, 0u, 0u);
    } else {
        exit_code = 1;
    }

    const char wpath[] = "/tmp/ring3.txt";
    const char wdata[] = "written from ring3 via int 0x80\n";
    int32_t wfd = ring3_syscall(SYS_open, (uint32_t)(uintptr_t)wpath, O_WRONLY | O_CREAT, 0u);
    if (wfd >= 3) {
        int32_t nw = ring3_syscall(SYS_write, (uint32_t)wfd, (uint32_t)(uintptr_t)wdata, (uint32_t)(sizeof(wdata) - 1u));
        ring3_syscall(SYS_close, (uint32_t)wfd, 0u, 0u);
        if (nw <= 0) {
            exit_code = 3;
        }
    } else {
        exit_code = 4;
    }

    ring3_syscall(SYS_exit, (uint32_t)exit_code, 0u, 0u);

    for (;;) {
    }
}

void usermode_enter_ring3(uint32_t entry_eip, uint32_t user_esp) {
    uint32_t kstack_top = (uint32_t)(uintptr_t)(g_ring3_kstack + sizeof(g_ring3_kstack));
    tss_set_kernel_stack(kstack_top);

    g_in_ring3_demo = true;
    usermode_call_ring3(entry_eip, user_esp);
}

void usermode_run_demo(void) {
    uint32_t ustack_top = (uint32_t)(uintptr_t)(g_ring3_ustack + sizeof(g_ring3_ustack));

    uint32_t user_end = (uint32_t)(uintptr_t)&_kernel_end;
    paging_allow_user_range(0x00100000u, user_end - 0x00100000u + 0x1000u);

    usermode_enter_ring3((uint32_t)(uintptr_t)user_program_main, ustack_top);
}

bool usermode_handle_exit(int32_t code) {
    if (!g_in_ring3_demo) {
        return false;
    }
    g_in_ring3_demo = false;
    kprintf("[Ring 0] Returned cleanly from Ring 3 (exit=%d)\n", code);
    usermode_longjmp_back();
    return true;
}
