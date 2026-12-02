/* Pass 1 output: the code buffer and the temporary record stream. */
#include <stdlib.h>
#include <string.h>

#include "aspsx.h"

static void put8(struct aspsx* a, uint8_t v) { a->tmp[a->tmp_ptr++] = v; }

static void put16(struct aspsx* a, uint16_t v) {
    put8(a, (uint8_t)v);
    put8(a, (uint8_t)(v >> 8));
}

/* asm: tmp_put_line: a line marker when the source position changed:
 * F4 file line (new file), a byte 80h+n for a step of 1..81, F0 step for a
 * longer one, F2 line when the high words differ. */
void tmp_put_line(struct aspsx* a) {
    if (a->file_no != a->tmp_file) {
        put8(a, 0xF4);
        put16(a, (uint16_t)a->file_no);
        a->tmp_file = a->file_no;
        a->tmp_line = a->line_no;
        put16(a, (uint16_t)a->line_no);
        put16(a, (uint16_t)(a->line_no >> 16));
        return;
    }
    uint32_t d = a->line_no - a->tmp_line;
    if (d >> 16) {
        put8(a, 0xF2);
        put16(a, (uint16_t)a->line_no);
        put16(a, (uint16_t)(a->line_no >> 16));
    } else if (d == 0) {
        return;
    } else if (d <= 0x51) {
        put8(a, (uint8_t)(d - 0x81));
    } else {
        put8(a, 0xF0);
        put16(a, (uint16_t)d);
    }
    a->tmp_line = a->line_no;
}

/* A record: type, then the code buffer offset it belongs to. */
void tmp_rec_word(struct aspsx* a, uint8_t type, uint16_t v) {
    put8(a, type);
    put16(a, v);
}

static void section_record(struct aspsx* a) {
    tmp_put_line(a);
    put8(a, 0xE6);
    put16(a, (uint16_t)a->code_ptr);
    put16(a, (uint16_t)a->cur_sect);
    put16(a, (uint16_t)a->sect_pc);
    put16(a, (uint16_t)(a->sect_pc >> 16));
}

/* asm: begin_text */
void begin_text(struct aspsx* a) {
    a->cur_sect = a->sect_text->value;
    a->sect_pc = 0;
    section_record(a);
}

/* asm: set_section */
void set_section(struct aspsx* a, struct symbol* sect) {
    a->sect_pc_tab[a->cur_sect] = a->sect_pc;
    a->cur_sect = sect->value;
    a->sect_pc = a->sect_pc_tab[a->cur_sect];
    section_record(a);
}

/* asm: dir_space's record: FC, buffer offset, size */
void tmp_space(struct aspsx* a, uint32_t size) {
    tmp_put_line(a);
    put8(a, 0xFC);
    put16(a, (uint16_t)a->code_ptr);
    put16(a, (uint16_t)size);
    put16(a, (uint16_t)(size >> 16));
    a->sect_pc += size;
}

static void space_record(struct aspsx* a, struct symbol* sect, uint32_t size) {
    set_section(a, sect);
    tmp_space(a, size);
}

/* asm: end_pass1 */
void end_pass1(struct aspsx* a) {
    if (a->common_size)
        space_record(a, a->sect_sbss, a->common_size);
    if (a->lcommon_size)
        space_record(a, a->sect_bss, a->lcommon_size);
}

static void pool_store(
    struct aspsx* a, const uint8_t* code, const uint8_t* tmp);
static bool pool_release(struct aspsx* a);

/* asm: mem_alloc: a heap block; when the heap is full, pool blocks move to
 * the temporary file to make room */
uint16_t mem_alloc(struct aspsx* a, uint16_t paras) {
    uint16_t seg;

    while (!(seg = heap_alloc(&a->heap, paras)))
        if (!pool_release(a))
            asm_fatal(a, M_OUT_OF_MEMORY);
    return seg;
}

/* asm: mem_alloc_bytes */
uint16_t mem_alloc_bytes(struct aspsx* a, uint16_t bytes) {
    return mem_alloc(a, (uint16_t)((bytes + 15u) >> 4));
}

/* asm: pool_release: the first heap-resident block goes to the temporary
 * file */
static bool pool_release(struct aspsx* a) {
    for (unsigned i = 0; i < a->pool_count; i++) {
        struct pool_block* b = a->pool[i];
        if (!b->in_heap)
            continue;
        a->pool_in_heap = false;
        pool_store(a, b->data, b->data + a->v->buf_size); /* to the file */
        a->pool[i] = a->pool[--a->pool_count];
        heap_free(&a->heap, b->seg, 0x400);
        free(b);
        return true;
    }
    return false;
}

/* asm: mem_largest: allocate a block as large as possible (up to 64 KB,
 * leaving 8 KB over 16 KB), first releasing a pool block if less than
 * 8 KB is free; returns its size in paragraphs */
static uint16_t mem_largest(struct aspsx* a, uint16_t* seg) {
    bool released = false;
    uint16_t n;

    for (;;) {
        n = heap_largest(&a->heap);
        if (n >= 0x200 || released)
            break;
        pool_release(a);
        released = true;
    }
    if (n == 0)
        asm_fatal(a, M_OUT_OF_MEMORY);
    if (n > 0x1000)
        n = 0x1000;
    else if (n > 0x400)
        n -= 0x200;
    *seg = mem_alloc(a, n);
    return n;
}

/* asm: pool_store: a 16 KB heap block while there is room, else the
 * temporary file (no EMS / XMS in the reference environments) */

static void pool_store(
    struct aspsx* a, const uint8_t* code, const uint8_t* tmp) {
    if (a->pool_count == POOL_MAX)
        asm_fatal(a, M_TOO_MUCH_TEMPORARY_DATA);
    struct pool_block* b = xrealloc(NULL, sizeof *b);
    b->in_heap = false;
    if (a->pool_in_heap) {
        uint16_t seg, n = mem_largest(a, &seg);
        if (n >= 0x400) { /* asm: mem_shrink to 16 KB */
            if (n > 0x400)
                heap_free(
                    &a->heap, (uint16_t)(seg + 0x400), (uint16_t)(n - 0x400));
            b->in_heap = true;
            b->seg = seg;
        } else {
            heap_free(&a->heap, seg, n);
            a->pool_in_heap = false;
        }
    }
    if (!b->in_heap)
        a->tmp_size += 2 * a->v->buf_size;
    memcpy(b->data, code, a->v->buf_size);
    memcpy(b->data + a->v->buf_size, tmp, a->v->buf_size);
    a->pool[a->pool_count++] = b;
}

/* asm: spill_buffers (2.21 15E8): a full code buffer ends with an F6
 * record and pass 1 goes on in a new one; the record stream goes on in
 * memory (F8 records, which change no output) */
void spill_buffers_at(struct aspsx* a, size_t limit) {
    if (a->code_ptr < limit)
        return;
    if (a->pool_count == POOL_MAX)
        asm_fatal(a, M_OUT_OF_MEMORY);
    tmp_rec_word(a, 0xF6, (uint16_t)a->code_ptr);
    struct pool_block* b = xrealloc(NULL, sizeof *b);
    b->in_heap = true;
    memcpy(b->data, a->code, a->v->buf_size);
    a->pool[a->pool_count++] = b;
    a->code_ptr = 0;
    /* a fresh heap block: zeros (.word and others leave their slots) */
    memset(a->code, 0, CODE_BUF);
}

/* asm: spill_buffers: end the block with an F6 record and keep it (after
 * errors the buffers are just dropped: there is no pass 2) */
void spill_buffers(struct aspsx* a) {
    if (a->v->code_chain) {
        spill_buffers_at(a, a->v->spill_at);
        return;
    }
    if (a->error_count == 0) {
        tmp_rec_word(a, 0xF6, (uint16_t)a->code_ptr);
        pool_store(a, a->code, a->tmp);
    }
    a->tmp_ptr = 0;
    a->code_ptr = 0;
}

/* asm: pool_replay: the next block back into the buffers (2.x: the code
 * buffer only) */
void pool_replay(struct aspsx* a) {
    const struct pool_block* b = a->pool[a->pool_next++];
    memcpy(a->code, b->data, a->v->buf_size);
    if (!a->v->code_chain)
        memcpy(a->tmp, b->data + a->v->buf_size, a->v->buf_size);
}

/* 2.x pass 2 starts in the first code buffer; the last one is the current */
void code_chain_begin(struct aspsx* a) {
    struct pool_block* b = xrealloc(NULL, sizeof *b);
    memcpy(b->data, a->code, a->v->buf_size);
    a->pool[a->pool_count++] = b;
    a->pool_next = 0;
    pool_replay(a);
}
