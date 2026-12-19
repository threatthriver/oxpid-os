#include <oxpid/mm.h>
#include <oxpid/console.h>
#include <oxpid/string.h>

/* Supports up to 128 MiB of physical RAM (32,768 x 4 KiB frames) */
#define PMM_MAX_FRAMES  32768u
#define PMM_BITMAP_LEN  (PMM_MAX_FRAMES / 32u)
#define MAX_REGIONS     16

struct mem_region {
    uint32_t base;
    uint32_t length;
    uint32_t type;
};

static uint32_t g_bitmap[PMM_BITMAP_LEN];
static uint32_t g_total_frames = 0;
static uint32_t g_used_frames  = 0;
static uint32_t g_total_kb     = 0;
static struct mem_region g_regions[MAX_REGIONS];
static size_t g_region_count = 0;

static inline void bm_set(uint32_t frame) {
    g_bitmap[frame / 32u] |= (1u << (frame % 32u));
}

static inline void bm_clear(uint32_t frame) {
    g_bitmap[frame / 32u] &= ~(1u << (frame % 32u));
}

static inline bool bm_test(uint32_t frame) {
    return (g_bitmap[frame / 32u] & (1u << (frame % 32u))) != 0;
}

static void mark_range_used(uint32_t start_addr, uint32_t end_addr) {
    uint32_t f_start = start_addr / PAGE_SIZE;
    uint32_t f_end   = (end_addr + PAGE_SIZE - 1u) / PAGE_SIZE;
    uint32_t f;
    if (f_end > PMM_MAX_FRAMES) {
        f_end = PMM_MAX_FRAMES;
    }
    for (f = f_start; f < f_end; f++) {
        if (!bm_test(f)) {
            bm_set(f);
            g_used_frames++;
        }
    }
}

static void mark_range_free(uint32_t start_addr, uint32_t end_addr) {
    uint32_t f_start = (start_addr + PAGE_SIZE - 1u) / PAGE_SIZE;
    uint32_t f_end   = end_addr / PAGE_SIZE;
    uint32_t f;
    if (f_end > PMM_MAX_FRAMES) {
        f_end = PMM_MAX_FRAMES;
    }
    for (f = f_start; f < f_end; f++) {
        if (bm_test(f)) {
            bm_clear(f);
            if (g_used_frames > 0) {
                g_used_frames--;
            }
        }
    }
}

void pmm_init(const struct multiboot_info *mbi, uint32_t kernel_end) {
    uint32_t max_phys = 0;

    /* Default: mark every frame as used (safe), then free only usable RAM regions */
    memset(g_bitmap, 0xFF, sizeof(g_bitmap));
    g_total_frames = PMM_MAX_FRAMES;
    g_used_frames  = PMM_MAX_FRAMES;
    g_region_count = 0;
    g_total_kb     = 0;

    if (mbi != NULL && (mbi->flags & MULTIBOOT_INFO_MMAP)) {
        uint32_t offset = 0;
        while (offset < mbi->mmap_length) {
            const struct multiboot_mmap_entry *e =
                (const struct multiboot_mmap_entry *)(uintptr_t)(mbi->mmap_addr + offset);
            uint32_t base = (uint32_t)(e->addr & 0xFFFFFFFFu);
            uint32_t len  = (uint32_t)(e->len & 0xFFFFFFFFu);

            if (e->addr < 0x100000000ULL && len > 0) {
                if (g_region_count < MAX_REGIONS) {
                    g_regions[g_region_count].base   = base;
                    g_regions[g_region_count].length = len;
                    g_regions[g_region_count].type   = e->type;
                    g_region_count++;
                }
                if (e->type == MULTIBOOT_MEMORY_AVAILABLE) {
                    uint32_t end = base + len;
                    if (end > base) {
                        mark_range_free(base, end);
                        if (end > max_phys) {
                            max_phys = end;
                        }
                    }
                    g_total_kb += len / 1024u;
                }
            }
            offset += e->size + sizeof(uint32_t);
        }
    } else if (mbi != NULL && (mbi->flags & MULTIBOOT_INFO_MEM_INFO)) {
        uint32_t upper_bytes = mbi->mem_upper * 1024u;
        mark_range_free(0x00100000u, 0x00100000u + upper_bytes);
        max_phys = 0x00100000u + upper_bytes;
        g_total_kb = mbi->mem_lower + mbi->mem_upper;
    }

    if (max_phys > 0) {
        uint32_t frames = max_phys / PAGE_SIZE;
        g_total_frames = (frames > PMM_MAX_FRAMES) ? PMM_MAX_FRAMES : frames;
        /* Recompute used count within actual g_total_frames */
        g_used_frames = 0;
        for (uint32_t f = 0; f < g_total_frames; f++) {
            if (bm_test(f)) {
                g_used_frames++;
            }
        }
    }

    /* Protect low memory (0..1 MiB) + kernel image + 64 KiB margin */
    mark_range_used(0x00000000u, 0x00100000u);
    mark_range_used(0x00100000u, kernel_end + 0x10000u);
}

void *pmm_alloc_frame(void) {
    for (uint32_t f = 256u; f < g_total_frames; f++) {
        if (!bm_test(f)) {
            bm_set(f);
            g_used_frames++;
            return (void *)(uintptr_t)(f * PAGE_SIZE);
        }
    }
    return NULL;
}

void pmm_free_frame(void *addr) {
    uint32_t f;
    if (addr == NULL) {
        return;
    }
    f = (uint32_t)(uintptr_t)addr / PAGE_SIZE;
    if (f >= 256u && f < g_total_frames && bm_test(f)) {
        bm_clear(f);
        g_used_frames--;
    }
}

uint32_t pmm_total_frames(void) { return g_total_frames; }
uint32_t pmm_used_frames(void)  { return g_used_frames; }
uint32_t pmm_total_kb(void)     { return g_total_kb; }

void pmm_dump_regions(void) {
    kprintf("BIOS/Multiboot Memory Map (%u regions):\n", (uint32_t)g_region_count);
    for (size_t i = 0; i < g_region_count; i++) {
        kprintf("  [0x%X - 0x%X] %u KiB (%s)\n",
                g_regions[i].base,
                g_regions[i].base + g_regions[i].length - 1u,
                g_regions[i].length / 1024u,
                (g_regions[i].type == MULTIBOOT_MEMORY_AVAILABLE) ? "usable" : "reserved");
    }
}
