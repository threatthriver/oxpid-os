; OXPID OS - arch/x86/switch.asm
; Low-level kernel thread context switch (callee-saved registers: ebp, ebx, esi, edi).
; Signature: void context_switch(uint32_t **old_esp, uint32_t *new_esp);

[bits 32]

global context_switch

context_switch:
    mov eax, [esp + 4]      ; eax = &old_task->esp
    mov edx, [esp + 8]      ; edx = new_task->esp

    push ebp
    push ebx
    push esi
    push edi

    mov [eax], esp          ; save current stack pointer
    mov esp, edx            ; switch to target task stack

    pop edi
    pop esi
    pop ebx
    pop ebp

    ret                     ; jump to target task's saved EIP
