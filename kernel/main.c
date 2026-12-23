/*
 * OXPID OS v1.0.0 - Kernel Entry Point
 * Clean, general-purpose 32-bit x86 base OS kernel.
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
#include <oxpid/diskfs.h>
#include <oxpid/gui.h>
#include <oxpid/net.h>

extern uint8_t _kernel_start;
extern uint8_t _kernel_end;

extern void rootfs_init(void);
extern void oxpid_sh_run(void);

static void parse_cmdline_res(const char *cmdline) {
    if (!cmdline) return;
    while (*cmdline) {
        if (cmdline[0] == 'r' && cmdline[1] == 'e' && cmdline[2] == 's' && cmdline[3] == '=') {
            const char *p = cmdline + 4;
            uint32_t w = 0, h = 0;
            while (*p >= '0' && *p <= '9') { w = w * 10u + (uint32_t)(*p - '0'); p++; }
            if (*p == 'x' || *p == 'X') {
                p++;
                while (*p >= '0' && *p <= '9') { h = h * 10u + (uint32_t)(*p - '0'); p++; }
                if (w > 0 && h > 0) {
                    gui_set_resolution(w, h);
                }
            }
            return;
        }
        cmdline++;
    }
}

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
    } else if ((mbi->flags & MULTIBOOT_INFO_CMDLINE) && mbi->cmdline != 0) {
        parse_cmdline_res((const char *)(uintptr_t)mbi->cmdline);
    }

    gdt_init();
    idt_init();
    syscall_init();
    pmm_init(mbi, (uint32_t)(uintptr_t)&_kernel_end);
    paging_init();
    heap_init(0x01800000u, 1024u * 1024u); /* 1 MiB heap @ 24 MiB (above kernel + max 1920x1200 GUI buffers) */
    kprintf("[ OK ] Auto display resolution: %ux%ux32\n", g_fb_width, g_fb_height);
    sched_init();
    task_create("kworker/0", kworker_task);
    timer_init(100);
    keyboard_init();
    rootfs_init();

    if (diskfs_load_all()) {
        kprintf("[ OK ] Restored persistent VFS from ATA disk (OXPIDFS)\n");
    } else {
        kprintf("[ OK ] Mounted root filesystem (ramfs + /proc + /etc)\n");
    }

    __asm__ volatile ("sti");
    net_init();
    kprintf("[ OK ] Started /sbin/init (PID 1)\n");

    oxpid_desktop_run();
    vga_init();
    oxpid_sh_run();
}
