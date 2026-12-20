; OXPID OS - Standalone Ring-3 ELF32 User Program
; Linked at 0x00C00000 (isolated above kernel and heap).
; Exercises int 0x80 (SYS_write, SYS_getpid, SYS_exit) directly from ELF32.

[bits 32]

global _start

section .text
_start:
    ; SYS_write(1, msg, msg_len)
    mov eax, 4
    mov ebx, 1
    mov ecx, msg
    mov edx, msg_len
    int 0x80

    ; SYS_getpid()
    mov eax, 20
    int 0x80

    ; SYS_exit(42)
    mov eax, 1
    mov ebx, 42
    int 0x80

.hang:
    jmp .hang

section .rodata
msg:     db "[ELF32 Ring 3] Hello from standalone /bin/hello!", 10
msg_len: equ $ - msg
