/* The original's paragraph heap, modelled for its block addresses. */
#include <stdlib.h>
#include <string.h>

#include "aspsx.h"

/* Host memory: aborts when exhausted. */
void* xrealloc(void* p, size_t n) {
    p = realloc(p, n);
    if (!p)
        abort();
    return p;
}

void* xcalloc(size_t n) { return memset(xrealloc(NULL, n), 0, n); }

static void insert_at(struct heap* h, size_t k, uint16_t seg, uint16_t size) {
    memmove(h->free + k + 1, h->free + k, (h->nfree - k) * sizeof *h->free);
    h->free[k] = (struct heap_block){seg, size};
    h->nfree++;
}

static void remove_at(struct heap* h, size_t k) {
    memmove(h->free + k, h->free + k + 1, (h->nfree - k - 1) * sizeof *h->free);
    h->nfree--;
}

/* asm: heap_init. All free memory is one block (the reference environments
 * have neither EMS nor upper memory). */
void heap_init(struct heap* h, uint16_t base, uint16_t size) {
    memset(h, 0, sizeof *h);
    heap_free(h, base, size);
}

/* asm: mem_alloc: first fit; the block is cut from the start of the free
 * block. Returns 0 when nothing fits (the original then gives memory back
 * from the block pool, then reports "Out of memory"). */
uint16_t heap_alloc(struct heap* h, uint16_t paras) {
    for (size_t k = 0; k < h->nfree; k++) {
        struct heap_block* b = &h->free[k];
        if (paras > b->size)
            continue;
        uint16_t seg = b->seg;
        if (paras == b->size) {
            remove_at(h, k);
        } else {
            b->seg = (uint16_t)(b->seg + paras);
            b->size = (uint16_t)(b->size - paras);
        }
        return seg;
    }
    return 0;
}

/* asm: mem_alloc_bytes */
uint16_t heap_alloc_bytes(struct heap* h, uint16_t bytes) {
    return heap_alloc(h, (uint16_t)((bytes + 15u) >> 4));
}

/* asm: mem_free: insert in address order, merging with the neighbours */
void heap_free(struct heap* h, uint16_t seg, uint16_t paras) {
    size_t k = 0;

    while (k < h->nfree && h->free[k].seg < seg)
        k++;
    if (k > 0 && h->free[k - 1].seg + h->free[k - 1].size == seg) {
        struct heap_block* p = &h->free[k - 1];
        p->size = (uint16_t)(p->size + paras);
        if (k < h->nfree && p->seg + p->size == h->free[k].seg) {
            p->size = (uint16_t)(p->size + h->free[k].size);
            remove_at(h, k);
        }
        return;
    }
    if (k < h->nfree && seg + paras == h->free[k].seg) {
        h->free[k].seg = seg;
        h->free[k].size = (uint16_t)(h->free[k].size + paras);
        return;
    }
    insert_at(h, k, seg, paras);
}

/* asm: mem_largest (the size part) */

uint16_t heap_largest(struct heap* h) {
    uint16_t best = 0;

    for (size_t k = 0; k < h->nfree; k++)
        if (h->free[k].size > best)
            best = h->free[k].size;
    return best;
}
