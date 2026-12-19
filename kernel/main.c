/*
 * OXPID OS v1.0.0 - Kernel Entry Point
 * Initializes x86 CPU, memory, scheduler, VFS, ATA/OXPIDFS, and spawns /sbin/init.
 */

#include <oxpid/types.h>
#include <oxpid/console.h>
#include <oxpid/log.h>
#include <oxpid/arch.h>
#include <oxpid/syscall.h>
#include <oxpid/timer.h>
#include <oxpid/keyboard.h>
#include <oxpid/multiboot.h>
#include <oxpid/mm.h>
#include <oxpid/sched.h>
#include <oxpid/biz.h>
#include <oxpid/diskfs.h>

extern uint8_t _kernel_start;
extern uint8_t _kernel_end;

extern void rootfs_init(void);
extern void oxpid_sh_run(void);

static void kworker_task(void) {
    for (;;) {
        sched_sleep_ms(1000);
    }
}

void kernel_main(uint32_t multiboot_magic, uint32_t multiboot_info_addr) {
    const struct multiboot_info *mbi = (const struct multiboot_info *)(uintptr_t)multiboot_info_addr;

    klog_init();
    serial_init();
    vga_init();

    kprintf("Booting OXPID 1.0.0-i686...\n");

    if (multiboot_magic != MULTIBOOT_BOOTLOADER_MAGIC) {
        mbi = NULL;
    }

    gdt_init();
    idt_init();
    syscall_init();
    pmm_init(mbi, (uint32_t)(uintptr_t)&_kernel_end);
    paging_init();
    heap_init(0x00400000u, 1024u * 1024u);
    sched_init();
    task_create("kworker/0", kworker_task);
    timer_init(100);
    keyboard_init();
    rootfs_init();
    biz_init();

    if (diskfs_load_all()) {
        kprintf("[ OK ] Restored persistent data from ATA disk (OXPIDFS)\n");
    } else {
        kprintf("[ OK ] Mounted root filesystem (ramfs + /proc + /etc)\n");
    }

    __asm__ volatile ("sti");
    kprintf("[ OK ] Started /sbin/init (PID 1)\n");

    oxpid_sh_run();
}
