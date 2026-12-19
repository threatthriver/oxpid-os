#ifndef BITLANG_IDT_H
#define BITLANG_IDT_H

#include "types.h"

struct registers {
    uint32_t ds;
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
    uint32_t int_no, err_code;
    uint32_t eip, cs, eflags, useresp, ss;
};

typedef void (*isr_callback_t)(struct registers *regs);

void idt_init(void);
void irq_register_handler(uint8_t irq, isr_callback_t handler);

#endif /* BITLANG_IDT_H */
