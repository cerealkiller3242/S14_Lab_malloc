#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* Simple allocator over a static buffer for demonstration. Implements:
 * - block header with size + allocated flag
 * - first-fit find_fit()
 * - split_block() and coalesce()
 * - my_malloc()/my_free() and fragmentation metrics
 */

#define HEAP_SIZE 4096
static unsigned char heap[HEAP_SIZE];

/* align to 8 bytes */
#define ALIGN8(x) (((x) + 7) & ~((size_t)7))

typedef struct block_header {
    size_t size;               /* payload size */
    int allocated;             /* 0 = free, 1 = allocated */
    struct block_header *next; /* next block in heap order (physically next) */
    size_t req_size;           /* original requested size (for fragmentation calc) */
} block_header;

/* start of our managed heap (points into `heap`) */
static block_header *heap_start = NULL;

static inline block_header *next_block(block_header *b) {
    return b ? b->next : NULL;
}

/* Initialize heap with a single large free block */
static void init_heap(void) {
    if (heap_start) return; /* already initialized */
    heap_start = (block_header*)heap;
    heap_start->size = HEAP_SIZE - sizeof(block_header);
    heap_start->allocated = 0;
    heap_start->next = NULL;
    heap_start->req_size = 0;
}

/* First-fit search */
block_header* find_fit(size_t size) {
    block_header* curr = heap_start;
    while (curr != NULL) {
        if (!curr->allocated && curr->size >= size) {
            return curr;
        }
        curr = next_block(curr);
    }
    return NULL;
}

/* Split block into allocated part of requested_size and a free remainder
 * if the remainder would be large enough to hold a header + 1 byte. */
void split_block(block_header* block, size_t requested_size) {
    if (!block) return;
    size_t needed = requested_size;
    if (block->size >= needed + sizeof(block_header) + 1) {
        /* compute address of new block's header */
        unsigned char *base = (unsigned char*)block;
        block_header *new_block = (block_header*)(base + sizeof(block_header) + needed);
        new_block->size = block->size - needed - sizeof(block_header);
        new_block->allocated = 0;
        new_block->next = block->next;
        new_block->req_size = 0;

        block->size = needed;
        block->next = new_block;
    }
}

/* Coalesce free block with its next neighbor if free. Returns pointer to
 * the (possibly merged) block. */
block_header* coalesce(block_header* block) {
    if (block == NULL) return NULL;
    block_header* nxt = next_block(block);
    if (nxt != NULL && !nxt->allocated) {
        block->size += sizeof(block_header) + nxt->size;
        block->next = nxt->next;
    }
    return block;
}

/* Allocate payload of given size, return pointer to payload or NULL. */
void *my_malloc(size_t size) {
    if (size == 0) return NULL;
    init_heap();
    size_t asize = ALIGN8(size);
    block_header *fit = find_fit(asize);
    if (!fit) return NULL;
    split_block(fit, asize);
    fit->allocated = 1;
    fit->req_size = size;
    /* return pointer to payload area */
    return (void*)((unsigned char*)fit + sizeof(block_header));
}

/* Free a previously allocated payload pointer */
void my_free(void *ptr) {
    if (!ptr) return;
    block_header *hdr = (block_header*)((unsigned char*)ptr - sizeof(block_header));
    hdr->allocated = 0;
    hdr->req_size = 0;
    /* try to coalesce with next */
    coalesce(hdr);
    /* try to coalesce with previous by scanning from heap_start */
    block_header *curr = heap_start;
    while (curr && curr->next) {
        if (curr->next == hdr) {
            if (!curr->allocated) {
                coalesce(curr);
            }
            break;
        }
        curr = curr->next;
    }
}

/* Metrics */
/* Internal fragmentation: sum over allocated blocks of (allocated payload - requested) */
size_t calc_internal_fragmentation(void) {
    size_t wasted = 0;
    block_header *cur = heap_start;
    while (cur) {
        if (cur->allocated) {
            /* allocated payload size is cur->size (already aligned) */
            if (cur->size > cur->req_size) wasted += (cur->size - cur->req_size);
        }
        cur = cur->next;
    }
    return wasted;
}

/* External fragmentation for a requested size: sum sizes of free blocks that are
 * smaller than requested (i.e., unusable for that request) */
size_t calc_external_fragmentation(size_t req) {
    size_t asize = ALIGN8(req);
    size_t ext = 0;
    block_header *cur = heap_start;
    while (cur) {
        if (!cur->allocated && cur->size < asize) {
            ext += cur->size;
        }
        cur = cur->next;
    }
    return ext;
}

/* Debug: print heap blocks */
void dump_heap(void) {
    printf("Heap dump:\n");
    block_header *cur = heap_start;
    int idx = 0;
    while (cur) {
        printf("[%d] hdr=%p size=%6zu req=%4zu %s next=%p\n",
               idx, (void*)cur, cur->size, cur->req_size,
               (cur->allocated ? "ALLOC" : "FREE "), (void*)cur->next);
        cur = cur->next;
        idx++;
    }
}

int main(void) {
    init_heap();
    printf("Initial heap:\n");
    dump_heap();

    /* Sequence: malloc(100), malloc(200), free(ptr1), malloc(50) */
    void *p1 = my_malloc(100);
    printf("After my_malloc(100): p1=%p\n", p1);
    dump_heap();

    void *p2 = my_malloc(200);
    printf("After my_malloc(200): p2=%p\n", p2);
    dump_heap();

    my_free(p1);
    printf("After my_free(p1):\n");
    dump_heap();

    void *p3 = my_malloc(50);
    printf("After my_malloc(50): p3=%p\n", p3);
    dump_heap();

    size_t internal = calc_internal_fragmentation();
    size_t external_after = calc_external_fragmentation(50);
    printf("Internal fragmentation (bytes wasted): %zu\n", internal);
    printf("External fragmentation for request 50 (sum free <50): %zu\n", external_after);

    return 0;
}
