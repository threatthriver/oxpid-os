#ifndef OXPID_ARCH_H
#define OXPID_ARCH_H

#include <oxpid/types.h>

struct int_frame {
    uint32_t ds;
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
    uint32_t int_no, err_code;
    uint32_t eip, cs, eflags, useresp, ss;
};

typedef void (*irq_handler_fn)(struct int_frame *frame);

void gdt_init(void);
void tss_set_kernel_stack(uint32_t stack_top);
void idt_init(void);
void irq_install_handler(uint8_t irq, irq_handler_fn handler);

#endif /* OXPID_ARCH_H */
