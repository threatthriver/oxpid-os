#include <oxpid/mm.h>
#include <oxpid/string.h>

/* Page Directory / Page Table flags */
#define PDE_PRESENT  (1u << 0)
#define PDE_WRITABLE (1u << 1)
#define PDE_USER     (1u << 2)
#define PTE_PRESENT  (1u << 0)
#define PTE_WRITABLE (1u << 1)
#define PTE_USER     (1u << 2)

/*
 * Identity-map the first 32 MiB (8 page tables x 1024 pages x 4 KiB).
 * Covers BIOS/VGA (0xB8000), kernel (1 MiB), max 1920x1200 GUI buffers, and heap.
 */
#define IDENTITY_TABLES 8u

static uint32_t g_page_dir[1024]                     __attribute__((aligned(4096)));
static uint32_t g_page_tables[IDENTITY_TABLES][1024] __attribute__((aligned(4096)));
static uint32_t g_mmio_tables[4][1024]               __attribute__((aligned(4096)));
static uint32_t g_mmio_used = 0;
static bool     g_paging_enabled = false;

void paging_map_mmio(uint32_t phys_addr, uint32_t size_bytes) {
    uint32_t aligned_start = phys_addr & ~0x3FFFFFu; /* 4 MiB align */
    uint32_t end_addr = phys_addr + size_bytes;

    for (uint32_t addr = aligned_start; addr < end_addr && g_mmio_used < 4u; addr += 0x400000u) {
        uint32_t pde_idx = addr >> 22;
        if (g_page_dir[pde_idx] & PDE_PRESENT) {
            continue;
        }
        uint32_t *pt = g_mmio_tables[g_mmio_used++];
        for (uint32_t p = 0; p < 1024u; p++) {
            uint32_t paddr = addr + (p * PAGE_SIZE);
            pt[p] = paddr | PTE_PRESENT | PTE_WRITABLE;
        }
        g_page_dir[pde_idx] = (uint32_t)(uintptr_t)pt | PDE_PRESENT | PDE_WRITABLE;
    }

    /* Flush TLB */
    __asm__ volatile ("mov %%cr3, %%eax; mov %%eax, %%cr3" : : : "eax", "memory");
}

void paging_allow_user_range(uint32_t start_addr, uint32_t size_bytes) {
    uint32_t end_addr = start_addr + size_bytes;
    for (uint32_t addr = start_addr & ~0xFFFu; addr < end_addr; addr += PAGE_SIZE) {
        uint32_t pde_idx = addr >> 22;
        uint32_t pte_idx = (addr >> 12) & 0x3FFu;
        if (pde_idx < IDENTITY_TABLES) {
            g_page_dir[pde_idx] |= PDE_USER;
            g_page_tables[pde_idx][pte_idx] |= PTE_USER;
        }
    }
    __asm__ volatile ("mov %%cr3, %%eax; mov %%eax, %%cr3" : : : "eax", "memory");
}

void paging_init(void) {
    memset(g_page_dir, 0, sizeof(g_page_dir));

    for (uint32_t t = 0; t < IDENTITY_TABLES; t++) {
        for (uint32_t p = 0; p < 1024u; p++) {
            uint32_t phys = (t * 1024u + p) * PAGE_SIZE;
            g_page_tables[t][p] = phys | PTE_PRESENT | PTE_WRITABLE;
        }
        g_page_dir[t] = (uint32_t)(uintptr_t)&g_page_tables[t] | PDE_PRESENT | PDE_WRITABLE;
    }

    /* Load page directory into CR3 and enable PG bit (bit 31) in CR0 */
    __asm__ volatile ("mov %0, %%cr3" : : "r"((uint32_t)(uintptr_t)g_page_dir) : "memory");
    uint32_t cr0;
    __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000u;
    __asm__ volatile ("mov %0, %%cr0" : : "r"(cr0) : "memory");

    g_paging_enabled = true;
}

bool paging_is_enabled(void) {
    return g_paging_enabled;
}
