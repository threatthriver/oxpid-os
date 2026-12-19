#include "pmm.h"
#include "string.h"

/* Supports up to 128 MiB of physical RAM using a static 4 KiB bitmap */
#define PMM_MAX_FRAMES  (32768)
#define PMM_BITMAP_SIZE (PMM_MAX_FRAMES / 32)

static uint32_t frame_bitmap[PMM_BITMAP_SIZE];
static uint32_t total_frames = 0;
static uint32_t used_frames  = 0;

static inline void bitmap_set(uint32_t frame) {
    frame_bitmap[frame / 32] |= (1u << (frame % 32));
}

static inline void bitmap_clear(uint32_t frame) {
    frame_bitmap[frame / 32] &= ~(1u << (frame % 32));
}

static inline bool bitmap_test(uint32_t frame) {
    return (frame_bitmap[frame / 32] & (1u << (frame % 32))) != 0;
}

void pmm_init(uint32_t total_mem_kb, uint32_t kernel_end_addr) {
    uint32_t frames;
    uint32_t reserved_end;
    uint32_t i;

    if (total_mem_kb == 0) {
        total_mem_kb = 64 * 1024; /* Default assumption: 64 MiB */
    }
    frames = (total_mem_kb * 1024u) / PMM_FRAME_SIZE;
    if (frames > PMM_MAX_FRAMES) {
        frames = PMM_MAX_FRAMES;
    }
    total_frames = frames;
    used_frames  = 0;

    /* Mark all frames free first */
    memset(frame_bitmap, 0, sizeof(frame_bitmap));

    /* Reserve low memory (0..1 MiB) + kernel image + safety margin */
    reserved_end = (kernel_end_addr + PMM_FRAME_SIZE - 1) / PMM_FRAME_SIZE;
    if (reserved_end < 256) {
        reserved_end = 256;
    }
    if (reserved_end > total_frames) {
        reserved_end = total_frames;
    }
    for (i = 0; i < reserved_end; i++) {
        bitmap_set(i);
        used_frames++;
    }
}

void *pmm_alloc_frame(void) {
    uint32_t i;
    for (i = 0; i < total_frames; i++) {
        if (!bitmap_test(i)) {
            bitmap_set(i);
            used_frames++;
            return (void *)(uintptr_t)(i * PMM_FRAME_SIZE);
        }
    }
    return NULL;
}

void pmm_free_frame(void *addr) {
    uint32_t frame;
    if (addr == NULL) {
        return;
    }
    frame = (uint32_t)(uintptr_t)addr / PMM_FRAME_SIZE;
    if (frame < total_frames && bitmap_test(frame)) {
        bitmap_clear(frame);
        used_frames--;
    }
}

uint32_t pmm_get_total_frames(void) {
    return total_frames;
}

uint32_t pmm_get_used_frames(void) {
    return used_frames;
}
