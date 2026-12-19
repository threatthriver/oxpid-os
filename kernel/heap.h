#ifndef BITLANG_HEAP_H
#define BITLANG_HEAP_H

#include "types.h"

void     heap_init(uint32_t start_addr, size_t size_bytes);
void    *kmalloc(size_t size);
void     kfree(void *ptr);
size_t   heap_get_total(void);
size_t   heap_get_used(void);

#endif /* BITLANG_HEAP_H */
