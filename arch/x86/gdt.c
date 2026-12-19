#include <oxpid/arch.h>
#include <oxpid/string.h>

struct gdt_entry {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t  base_mid;
    uint8_t  access;
    uint8_t  gran;
    uint8_t  base_high;
} __attribute__((packed));

struct gdt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

struct tss_entry {
    uint32_t prev_tss;
    uint32_t esp0;
    uint32_t ss0;
    uint32_t esp1;
    uint32_t ss1;
    uint32_t esp2;
    uint32_t ss2;
    uint32_t cr3;
    uint32_t eip;
    uint32_t eflags;
    uint32_t eax, ecx, edx, ebx;
    uint32_t esp, ebp, esi, edi;
    uint32_t es, cs, ss, ds, fs, gs;
    uint32_t ldt;
    uint16_t trap;
    uint16_t iomap_base;
} __attribute__((packed));

static struct gdt_entry gdt[6];
static struct gdt_ptr   gdtp;
static struct tss_entry tss;

extern void gdt_flush(uint32_t gdt_ptr_addr);
extern void tss_flush(void);

static void gdt_set_gate(int i, uint32_t base, uint32_t limit, uint8_t access, uint8_t gran) {
    gdt[i].base_low  = (uint16_t)(base & 0xFFFF);
    gdt[i].base_mid  = (uint8_t)((base >> 16) & 0xFF);
    gdt[i].base_high = (uint8_t)((base >> 24) & 0xFF);
    gdt[i].limit_low = (uint16_t)(limit & 0xFFFF);
    gdt[i].gran      = (uint8_t)(((limit >> 16) & 0x0F) | (gran & 0xF0));
    gdt[i].access    = access;
}

void gdt_init(void) {
    uint32_t tss_base = (uint32_t)(uintptr_t)&tss;
    uint32_t tss_limit = sizeof(tss);

    gdtp.limit = (uint16_t)(sizeof(gdt) - 1);
    gdtp.base  = (uint32_t)(uintptr_t)&gdt;

    memset(&tss, 0, sizeof(tss));
    tss.ss0 = 0x10;
    tss.esp0 = 0;
    tss.iomap_base = (uint16_t)sizeof(tss);

    gdt_set_gate(0, 0,        0,          0x00, 0x00); /* Null */
    gdt_set_gate(1, 0,        0xFFFFFFFF, 0x9A, 0xCF); /* Kernel CS (0x08) */
    gdt_set_gate(2, 0,        0xFFFFFFFF, 0x92, 0xCF); /* Kernel DS (0x10) */
    gdt_set_gate(3, 0,        0xFFFFFFFF, 0xFA, 0xCF); /* User CS   (0x18 / 0x1B) */
    gdt_set_gate(4, 0,        0xFFFFFFFF, 0xF2, 0xCF); /* User DS   (0x20 / 0x23) */
    gdt_set_gate(5, tss_base, tss_limit,  0xE9, 0x00); /* TSS       (0x28) */

    gdt_flush((uint32_t)(uintptr_t)&gdtp);
    tss_flush();
}

void tss_set_kernel_stack(uint32_t stack_top) {
    tss.esp0 = stack_top;
}
