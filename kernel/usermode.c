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

static void user_program_main(void) {
    const char msg[] = "[Ring 3] Hello from unprivileged user mode via int 0x80!\n";
    int32_t pid = 0;

    __asm__ volatile ("int $0x80"
                      :
                      : "a"(SYS_write), "b"(1), "c"(msg), "d"(sizeof(msg) - 1u)
                      : "memory");
    __asm__ volatile ("int $0x80"
                      : "=a"(pid)
                      : "a"(SYS_getpid)
                      : "memory");
    (void)pid;
    __asm__ volatile ("int $0x80"
                      :
                      : "a"(SYS_exit), "b"(0)
                      : "memory");

    for (;;) {
    }
}

void usermode_run_demo(void) {
    uint32_t kstack_top = (uint32_t)(uintptr_t)(g_ring3_kstack + sizeof(g_ring3_kstack));
    uint32_t ustack_top = (uint32_t)(uintptr_t)(g_ring3_ustack + sizeof(g_ring3_ustack));

    uint32_t user_end = (uint32_t)(uintptr_t)&_kernel_end;
    paging_allow_user_range(0x00100000u, user_end - 0x00100000u + 0x1000u);
    tss_set_kernel_stack(kstack_top);

    g_in_ring3_demo = true;
    usermode_call_ring3((uint32_t)(uintptr_t)user_program_main, ustack_top);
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
