#ifndef OXPID_MM_H
#define OXPID_MM_H

#include <oxpid/types.h>
#include <oxpid/multiboot.h>

#define PAGE_SIZE 4096u

/* Physical Memory Manager (PMM) */
void     pmm_init(const struct multiboot_info *mbi, uint32_t kernel_end);
void    *pmm_alloc_frame(void);
void     pmm_free_frame(void *addr);
uint32_t pmm_total_frames(void);
uint32_t pmm_used_frames(void);
uint32_t pmm_total_kb(void);
void     pmm_dump_regions(void);

/* 32-bit x86 Virtual Memory (Paging) */
void     paging_init(void);
bool     paging_is_enabled(void);

/* Kernel Heap Allocator */
void     heap_init(uint32_t start_addr, size_t size_bytes);
void    *kmalloc(size_t size);
void     kfree(void *ptr);
size_t   heap_total_bytes(void);
size_t   heap_used_bytes(void);

#endif /* OXPID_MM_H */
