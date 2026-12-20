; OXPID OS - Standalone Ring-3 ELF32 /bin/sysinfo
; Calls SYS_uname, SYS_uptime, SYS_yield, SYS_write, and SYS_exit via int 0x80.

[bits 32]

global _start

section .text
_start:
    ; SYS_write(1, hdr, hdr_len)
    mov eax, 4
    mov ebx, 1
    mov ecx, hdr
    mov edx, hdr_len
    int 0x80

    ; SYS_uname(uname_buf)
    mov eax, 122
    mov ebx, uname_buf
    int 0x80

    ; Compute strlen(uname_buf)
    mov esi, uname_buf
    xor edx, edx
.len_loop:
    cmp byte [esi + edx], 0
    je .len_done
    inc edx
    jmp .len_loop
.len_done:
    ; SYS_write(1, uname_buf, len)
    mov eax, 4
    mov ebx, 1
    mov ecx, uname_buf
    int 0x80

    ; Print newline
    mov eax, 4
    mov ebx, 1
    mov ecx, nl
    mov edx, 1
    int 0x80

    ; SYS_uptime()
    mov eax, 99
    int 0x80

    ; SYS_yield()
    mov eax, 158
    int 0x80

    ; SYS_write(1, ok_msg, ok_len)
    mov eax, 4
    mov ebx, 1
    mov ecx, ok_msg
    mov edx, ok_len
    int 0x80

    ; SYS_exit(0)
    mov eax, 1
    xor ebx, ebx
    int 0x80

.hang:
    jmp .hang

section .rodata
hdr:     db "[ELF32 sysinfo] ", 0
hdr_len: equ $ - hdr - 1
ok_msg:  db "[ELF32 sysinfo] SYS_uptime + SYS_yield OK", 10
ok_len:  equ $ - ok_msg
nl:      db 10

section .bss
uname_buf: resb 96
