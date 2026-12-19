/*
 * OXPID OS - x86 Linker Script (32-bit Multiboot1)
 * Kernel is loaded at 1 MiB (0x00100000).
 */

ENTRY(_start)

SECTIONS
{
    . = 0x00100000;

    _kernel_start = .;

    .text ALIGN(4K) :
    {
        *(.multiboot)
        *(.text*)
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
