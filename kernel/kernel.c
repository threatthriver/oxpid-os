/*
 * OXPID OS - Bare-metal x86 Kernel Entry
 * Designed from scratch for lightweight Indian SMB computing.
 */

#include "types.h"
#include "vga.h"
#include "gdt.h"
#include "idt.h"
#include "timer.h"
#include "keyboard.h"
#include "pmm.h"
#include "heap.h"
#include "biz_store.h"
#include "shell.h"

#define MULTIBOOT_MAGIC 0x2BADB002
extern uint8_t _kernel_end;

void kernel_main(uint32_t multiboot_magic, uint32_t multiboot_info_addr) {
    (void)multiboot_info_addr;

    vga_init();

    /* Boot Banner */
    vga_set_color(VGA_YELLOW, VGA_BLACK);
    vga_writeln("==============================================================");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_writeln("             OXPID OS  v0.2  (x86 Bare-Metal)");
    vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
    vga_writeln("       Everything From Scratch for Indian Small Businesses");
    vga_set_color(VGA_YELLOW, VGA_BLACK);
    vga_writeln("==============================================================");
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);

    if (multiboot_magic == MULTIBOOT_MAGIC) {
        vga_writeln("[OK] Multiboot1 verified");
    } else {
        vga_writeln("[WARN] Booted without standard Multiboot1 magic");
    }

    gdt_init();
    vga_writeln("[OK] GDT initialized (flat 4 GiB)");

    idt_init();
    vga_writeln("[OK] IDT & PIC initialized");

    pmm_init(64 * 1024, (uint32_t)(uintptr_t)&_kernel_end);
    vga_writeln("[OK] PMM frame allocator initialized (64 MiB)");

    heap_init(0x00400000, 1024 * 1024); /* 1 MiB kernel heap at 4 MiB */
    vga_writeln("[OK] Kernel heap allocator initialized (1 MiB)");

    timer_init(100);
    vga_writeln("[OK] PIT timer started (100 Hz)");

    keyboard_init();
    vga_writeln("[OK] PS/2 keyboard driver ready");

    biz_store_init();
    vga_writeln("[OK] SMB inventory & GST ledger ready (BitFS save/load)");

    /* Enable hardware interrupts */
#if defined(__i386__) || defined(__x86_64__)
    __asm__ volatile ("sti");
#endif
    vga_writeln("[OK] Interrupts enabled\n");
    vga_writeln("Type 'help' (gst, inv, bill, bills, mem, time, save, load).\n");

    shell_run();
}
