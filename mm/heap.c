#include <oxpid/mm.h>

struct block_hdr {
    size_t size;              /* Usable payload bytes */
    bool   free;
    struct block_hdr *next;
};

static struct block_hdr *g_head = NULL;
static size_t g_total = 0;

static inline size_t align8(size_t n) {
    return (n + 7u) & ~7u;
}

void heap_init(uint32_t start_addr, size_t size_bytes) {
    if (size_bytes <= sizeof(struct block_hdr)) {
        g_head = NULL;
        g_total = 0;
        return;
    }
    g_head = (struct block_hdr *)(uintptr_t)start_addr;
    g_head->size = size_bytes - sizeof(struct block_hdr);
    g_head->free = true;
    g_head->next = NULL;
    g_total = g_head->size;
}

void *kmalloc(size_t size) {
    struct block_hdr *cur = g_head;
    if (size == 0) {
        return NULL;
    }
    size = align8(size);

    while (cur != NULL) {
        if (cur->free && cur->size >= size) {
            if (cur->size >= size + sizeof(struct block_hdr) + 8u) {
                struct block_hdr *split = (struct block_hdr *)((uint8_t *)(cur + 1) + size);
                split->size = cur->size - size - sizeof(struct block_hdr);
                split->free = true;
                split->next = cur->next;
                cur->size = size;
                cur->next = split;
            }
            cur->free = false;
            return (void *)(cur + 1);
        }
        cur = cur->next;
    }
    return NULL;
}

void kfree(void *ptr) {
    struct block_hdr *blk;
    struct block_hdr *cur;

    if (ptr == NULL) {
        return;
    }
    blk = ((struct block_hdr *)ptr) - 1;
    blk->free = true;

    cur = g_head;
    while (cur != NULL && cur->next != NULL) {
        if (cur->free && cur->next->free) {
            cur->size += sizeof(struct block_hdr) + cur->next->size;
            cur->next = cur->next->next;
        } else {
            cur = cur->next;
        }
    }
}

size_t heap_total_bytes(void) {
    return g_total;
}

size_t heap_used_bytes(void) {
    size_t used = 0;
    struct block_hdr *cur = g_head;
    while (cur != NULL) {
        if (!cur->free) {
            used += cur->size;
        }
        cur = cur->next;
    }
    return used;
}
