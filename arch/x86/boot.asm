; OXPID OS - arch/x86/boot.asm
; Multiboot1 entry point. Sets up a 16 KiB stack, clears EFLAGS,
; and passes Multiboot magic + info struct pointer to kernel_main().

[bits 32]

MB_ALIGN    equ 1 << 0
MB_MEMINFO  equ 1 << 1
MB_FLAGS    equ MB_ALIGN | MB_MEMINFO
MB_MAGIC    equ 0x1BADB002
MB_CHECKSUM equ -(MB_MAGIC + MB_FLAGS)

section .multiboot
align 4
    dd MB_MAGIC
    dd MB_FLAGS
    dd MB_CHECKSUM

section .bss
align 16
stack_bottom:
    resb 16384                  ; 16 KiB bootstrap kernel stack
stack_top:

section .text
global _start
extern kernel_main

_start:
    cli
    mov esp, stack_top
    xor ebp, ebp                ; Terminate stack trace

    push ebx                    ; arg2: multiboot_info_t *
    push eax                    ; arg1: multiboot_magic
    call kernel_main

.halt_loop:
    cli
    hlt
    jmp .halt_loop
