#include "heap.h"

/* Simple freestanding first-fit heap allocator with block splitting & coalescing */
struct heap_block {
    size_t size;              /* Usable payload size in bytes */
    bool   is_free;
    struct heap_block *next;
};

static struct heap_block *heap_head = NULL;
static size_t heap_total_bytes = 0;

static size_t align_up(size_t val, size_t align) {
    return (val + (align - 1)) & ~(align - 1);
}

void heap_init(uint32_t start_addr, size_t size_bytes) {
    if (size_bytes <= sizeof(struct heap_block)) {
        heap_head = NULL;
        heap_total_bytes = 0;
        return;
    }
    heap_head = (struct heap_block *)(uintptr_t)start_addr;
    heap_head->size = size_bytes - sizeof(struct heap_block);
    heap_head->is_free = true;
    heap_head->next = NULL;
    heap_total_bytes = heap_head->size;
}

void *kmalloc(size_t size) {
    struct heap_block *curr = heap_head;
    if (size == 0) {
        return NULL;
    }
    size = align_up(size, 8);

    while (curr != NULL) {
        if (curr->is_free && curr->size >= size) {
            /* Split block if remainder can hold a header + at least 8 bytes */
            if (curr->size >= size + sizeof(struct heap_block) + 8) {
                struct heap_block *next_blk = (struct heap_block *)((uint8_t *)(curr + 1) + size);
                next_blk->size = curr->size - size - sizeof(struct heap_block);
                next_blk->is_free = true;
                next_blk->next = curr->next;

                curr->size = size;
                curr->next = next_blk;
            }
            curr->is_free = false;
            return (void *)(curr + 1);
        }
        curr = curr->next;
    }
    return NULL;
}

void kfree(void *ptr) {
    struct heap_block *blk;
    struct heap_block *curr;

    if (ptr == NULL) {
        return;
    }
    blk = ((struct heap_block *)ptr) - 1;
    blk->is_free = true;

    /* Forward coalesce free adjacent blocks */
    curr = heap_head;
    while (curr != NULL && curr->next != NULL) {
        if (curr->is_free && curr->next->is_free) {
            curr->size += sizeof(struct heap_block) + curr->next->size;
            curr->next = curr->next->next;
        } else {
            curr = curr->next;
        }
    }
}

size_t heap_get_total(void) {
    return heap_total_bytes;
}

size_t heap_get_used(void) {
    size_t used = 0;
    struct heap_block *curr = heap_head;
    while (curr != NULL) {
        if (!curr->is_free) {
            used += curr->size;
        }
        curr = curr->next;
    }
    return used;
}
