/*
 * Bit Lang OS - Linker Script (32-bit x86 Multiboot1)
 * Places the kernel image at 1 MiB (0x00100000), standard for GRUB/QEMU.
 */

ENTRY(_start)

SECTIONS
{
    . = 1M;

    .text ALIGN(4K) :
    {
        *(.multiboot)
        *(.text)
    }

    .rodata ALIGN(4K) :
    {
        *(.rodata*)
    }

    .data ALIGN(4K) :
    {
        *(.data*)
    }

    .bss ALIGN(4K) :
    {
        *(COMMON)
        *(.bss*)
    }

    _kernel_end = .;
}
