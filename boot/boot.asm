; Bit Lang OS - Multiboot1 Bootloader Entry (32-bit x86, NASM)
; Expects GRUB or QEMU (-kernel) to load us in 32-bit protected mode.

MBALIGN     equ 1 << 0
MEMINFO     equ 1 << 1
FLAGS       equ MBALIGN | MEMINFO
MAGIC       equ 0x1BADB002
CHECKSUM    equ -(MAGIC + FLAGS)

section .multiboot
align 4
    dd MAGIC
    dd FLAGS
    dd CHECKSUM

section .bss
align 16
stack_bottom:
    resb 16384          ; 16 KiB kernel stack
stack_top:

section .text
global _start
extern kernel_main

_start:
    cli
    mov esp, stack_top

    ; Push Multiboot magic (eax) and info pointer (ebx) for kernel_main
    push ebx
    push eax

    call kernel_main

    ; If kernel_main returns, halt CPU forever
.hang:
    cli
    hlt
    jmp .hang
