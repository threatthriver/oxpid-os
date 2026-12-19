; OXPID OS - arch/x86/usermode.asm
; Safe Ring 0 -> Ring 3 transition and return via saved kernel frame.

[bits 32]

global usermode_call_ring3
global usermode_longjmp_back

section .bss
saved_esp: resd 1
saved_ebp: resd 1
saved_ebx: resd 1
saved_esi: resd 1
saved_edi: resd 1

section .text

; void usermode_call_ring3(uint32_t entry_eip, uint32_t user_esp)
usermode_call_ring3:
    mov eax, [esp + 4]      ; entry_eip
    mov edx, [esp + 8]      ; user_esp

    ; Save callee-saved kernel registers & stack frame
    mov [saved_esp], esp
    mov [saved_ebp], ebp
    mov [saved_ebx], ebx
    mov [saved_esi], esi
    mov [saved_edi], edi

    cli
    mov cx, 0x23            ; User data selector (RPL 3)
    mov ds, cx
    mov es, cx
    mov fs, cx
    mov gs, cx

    push dword 0x23         ; SS
    push edx                ; ESP
    pushf
    pop ecx
    or ecx, 0x200           ; IF = 1
    push ecx                ; EFLAGS
    push dword 0x1B         ; CS (RPL 3)
    push eax                ; EIP
    iret

; void usermode_longjmp_back(void)
usermode_longjmp_back:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    mov esp, [saved_esp]
    mov ebp, [saved_ebp]
    mov ebx, [saved_ebx]
    mov esi, [saved_esi]
    mov edi, [saved_edi]
    sti
    ret
