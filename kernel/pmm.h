#ifndef BITLANG_PMM_H
#define BITLANG_PMM_H

#include "types.h"

#define PMM_FRAME_SIZE 4096

void     pmm_init(uint32_t total_mem_kb, uint32_t kernel_end_addr);
void    *pmm_alloc_frame(void);
void     pmm_free_frame(void *addr);
uint32_t pmm_get_total_frames(void);
uint32_t pmm_get_used_frames(void);

#endif /* BITLANG_PMM_H */
