/* Pass 2: replay the temporary records, write the LNK object. */
#include <stdlib.h>
#include <string.h>

#include "aspsx.h"

static void out8(struct aspsx* a, uint8_t v) { fputc(v, a->obj); }

static void out16(struct aspsx* a, uint16_t v) {
    out8(a, (uint8_t)v);
    out8(a, (uint8_t)(v >> 8));
}

/* asm: tmp_write_data: a code record (2, length, bytes) */
static void write_code(struct aspsx* a, const uint8_t* p, uint16_t n) {
    if (a->error_count)
        return;
    out8(a, 2);
    out16(a, n);
    fwrite(p, 1, n, a->obj);
}

/* asm: flush_output: the code up to buffer offset `to`, then the buffered
 * object records */
static void flush_output(struct aspsx* a, uint16_t to) {
    if (a->error_count) {
        a->sect_pc += (uint16_t)(to - a->code_done);
        a->code_done = to;
        a->objlen = 0;
        return;
    }
    if (to != a->code_done) {
        uint16_t n = (uint16_t)(to - a->code_done);
        write_code(a, a->code + a->code_done, n);
        a->sect_pc += n;
        a->code_done = to;
    }
    if (a->objlen) {
        fwrite(a->objbuf, 1, a->objlen, a->obj);
        a->objlen = 0;
    }
}

/* asm: lnk_sections: SEC (16): id, group 0, alignment 8, name */
static void lnk_sections(struct aspsx* a) {
    for (unsigned k = 0; k < a->sect_count; k++) {
        struct symbol* s = a->sect_sym[k];
        out8(a, 0x10);
        out16(a, lnk_id(a, s));
        /* 2.x -s: the group (2.21: for every section; 2.34: the section's own)
         */
        const struct symbol* g =
            a->v->group_gp_section ? s->data_sect : a->group;
        out16(a, g ? g->id : 0);
        out8(a, 8);
        out8(a, s->len8);
        fwrite(s->name, 1, s->len8, a->obj);
    }
}

/* asm: lnk_files: FILE (1Ch): id, name, for every .file (latest first) */
static void lnk_files(struct aspsx* a) {
    for (const struct file_rec* f = a->file_list; f; f = f->next) {
        out8(a, 0x1C);
        out16(a, a->v->counter_ids ? f->id : f->seg);
        out8(a, f->len);
        fwrite(f->path, 1, f->len, a->obj);
    }
}

static uint16_t get16(const uint8_t* p) { return (uint16_t)(p[0] | p[1] << 8); }

static uint32_t get32(const uint8_t* p) {
    return get16(p) | (uint32_t)get16(p + 2) << 16;
}

enum { EV_CONST = 0, EV_UNRESOLVED = 0xFFFF }; /* else 100h + section */

/* asm: tree_value (1.05 4D23): what a tree is: constant, relative to a
 * section, or unresolved. Trees are prefix with the operands reversed
 * (tmp_put_expr copies the postfix stream backwards): operator, right,
 * left. */
static uint16_t tree_value(struct aspsx* a, const uint8_t** pp) {
    int8_t t = (int8_t) * (*pp)++;

    if (t > 0x1E) {
        uint16_t right = tree_value(a, pp), left = tree_value(a, pp);
        switch ((uint8_t)t) {
        case 0x2C: /* asm: tree_add */
            if (right == 0)
                return left;
            return left == 0 ? right : EV_UNRESOLVED;
        case 0x2E: /* asm: tree_sub */
            if (right == 0)
                return left;
            if (right & 0x8000)
                return right;
            return (uint16_t)(left - right) == 0 ? EV_CONST : EV_UNRESOLVED;
        default: /* asm: tree_any */
            return (left | right) ? EV_UNRESOLVED : EV_CONST;
        }
    }
    switch (t) {
    case 0:
        *pp += 4;
        return EV_CONST;
    case 2: { /* asm: tree_symbol */
        const struct symbol* s = sym_by_seg(a, get16(*pp));
        *pp += 2;
        if (!(s->flags & 0x3F) || (s->flags & SYM_COMM))
            return EV_UNRESOLVED;
        if (s->flags & SYM_LABEL)
            return (uint16_t)(0x100 | (s->value >> 24));
        return EV_CONST;
    }
    case 0x0C: /* asm: tree_unresolved */
        *pp += 2;
        return EV_UNRESOLVED;
    case 4: { /* asm: tree_section */
        uint16_t sect = get16(*pp);
        *pp += 2;
        return (uint16_t)(0x100 | (uint8_t)sect);
    }
    }
    asm_fatal(a, M_ASSEMBLER_INTERNAL_ERROR);
}

/* asm: tree_const with arith_tab: the value of a constant tree */
static uint32_t tree_const(struct aspsx* a, const uint8_t** pp) {
    int8_t t = (int8_t) * (*pp)++;

    if (t > 0x1E) {
        uint32_t right = tree_const(a, pp), left = tree_const(a, pp);
        return arith(a, (uint8_t)t, left, right);
    }
    switch (t) {
    case 0: { /* asm: arith_const */
        uint32_t v = get32(*pp);
        *pp += 4;
        return v;
    }
    case 2: { /* asm: arith_symbol */
        struct symbol* s = sym_by_seg(a, get16(*pp));
        *pp += 2;
        if (!(s->flags & 0x3F)) {
            s->flags |= SYM_XREF;
            if (a->v->counter_ids)
                s->id |= next_lnk_id(a); /* (2.x ORs it in) */
        }
        if (s->flags & SYM_LABEL)
            return s->value & 0xFFFFFF;
        if (s->flags & 4)
            warn(a, M_FORWARD_REFERENCE_TO_RED, (uint16_t)s->value);
        return s->value;
    }
    case 4: /* asm: arith_section */
        *pp += 2;
        return 0;
    }
    asm_fatal(a, M_ASSEMBLER_INTERNAL_ERROR);
}

static void obj8(struct aspsx* a, uint8_t v) { a->objbuf[a->objlen++] = v; }
static void obj16(struct aspsx* a, uint16_t v) {
    obj8(a, (uint8_t)v);
    obj8(a, (uint8_t)(v >> 8));
}

/* asm: copy_tree: the tree into an object record; symbols become their
 * value (constants), "+ section offset" (labels) or their id (externals) */
static void copy_tree(struct aspsx* a, const uint8_t** pp) {
    uint8_t t = *(*pp)++;

    obj8(a, t);
    if ((int8_t)t > 0x1E) {
        copy_tree(a, pp);
        copy_tree(a, pp);
        return;
    }
    switch (t) {
    case 0: /* asm: copy_const */
        for (int i = 0; i < 4; i++)
            obj8(a, *(*pp)++);
        return;
    case 2: { /* asm: copy_symbol */
        uint16_t id = get16(*pp);
        struct symbol* s = sym_by_seg(a, id);
        *pp += 2;
        if (s->flags & SYM_CONST) {
            a->objbuf[a->objlen - 1] = 0;
            obj16(a, (uint16_t)s->value);
            obj16(a, (uint16_t)(s->value >> 16));
        } else if (s->flags & (SYM_COMM | SYM_XREF)) {
            obj16(a, lnk_id(a, s));
        } else if (s->flags & SYM_LABEL) {
            a->objbuf[a->objlen - 1] = 0x2C;
            obj8(a, 4);
            obj16(a, lnk_id(a, a->sect_sym[s->value >> 24]));
            obj8(a, 0);
            obj16(a, (uint16_t)s->value);
            obj16(a, (uint8_t)(s->value >> 16));
        } else {
            s->flags |= SYM_XREF;
            new_id(a, s);
            obj16(a, lnk_id(a, s));
        }
        return;
    }
    case 4:    /* asm: copy_section */
    case 0x0C: /* 2.x: a section's base ($gp) */
        obj16(a, lnk_id(a, a->sect_sym[get16(*pp)]));
        *pp += 2;
        return;
    case 0x1A: /* asm: copy_hilo: the marker is left out */
    case 0x1C:
        if (!a->v->hilo)
            break;
        a->objlen--;
        copy_tree(a, pp);
        return;
    }
    asm_fatal(a, M_ASSEMBLER_INTERNAL_ERROR);
}

/* asm: obj_patch / obj_patch_body (via obj_emit): PATCH (0Ah): patch type,
 * offset from the next code record, expression */
static void obj_patch(
    struct aspsx* a, uint8_t type, uint16_t at, const uint8_t** pp) {
    if (a->objlen >= a->v->obj_flush)
        flush_output(a, at);
    obj8(a, 0x0A);
    obj8(a, type);
    obj16(a, (uint16_t)(at - a->code_done));
    copy_tree(a, pp);
}

static void patch16(struct aspsx* a, uint16_t at, uint16_t v) {
    a->code[at] = (uint8_t)v;
    a->code[at + 1] = (uint8_t)(v >> 8);
}

static _Noreturn void bad_value(struct aspsx* a) {
    a->err_arg[0].v = a->expr_value;
    asm_error(a, M_ILLEGAL_VALUE_L);
}

/* asm: the patch-type handlers p2_* (pass2_tab, positive types) */
static void apply_patch(struct aspsx* a, uint8_t type, uint16_t at) {
    uint32_t v = a->expr_value;
    uint16_t lo = (uint16_t)v, hi = (uint16_t)(v >> 16);
    bool fits_s = (uint16_t)((int16_t)lo >> 15) == hi;

    switch (type) {
    case 0x02: /* p2_byte: -128..255 */
        if (!fits_s || (int16_t)lo < -0x80 || (int16_t)lo > 0xFF)
            bad_value(a);
        a->code[at] = (uint8_t)lo;
        break;
    case 0x1A: /* p2_word: any 16-bit value */
        if (!fits_s && hi != 0)
            bad_value(a);
        patch16(a, at, lo);
        break;
    case 0x1C: /* p2_uword */
        if (hi != 0)
            bad_value(a);
        patch16(a, at, lo);
        break;
    case 0x1E: /* p2_sword */
        if (!fits_s)
            bad_value(a);
        patch16(a, at, lo);
        break;
    case 0x10: /* p2_long */
        patch16(a, at, lo);
        patch16(a, (uint16_t)(at + 2), hi);
        break;
    case 0x4A: { /* p2_jump26 */
        uint32_t t = (v & 0x0FFFFFFF) >> 2;
        patch16(a, at, (uint16_t)(get16(a->code + at) | (uint16_t)t));
        patch16(a, (uint16_t)(at + 2),
                (uint16_t)(get16(a->code + at + 2) | (uint16_t)(t >> 16)));
        break;
    }
    case 0x4C: /* p2_shift5 */
        if (hi != 0 || lo > 0x1F)
            bad_value(a);
        patch16(a, at, (uint16_t)(get16(a->code + at) | lo << 6));
        break;
    case 0x52: /* p2_hi16 */
        patch16(a, at, (uint16_t)((v + 0x8000) >> 16));
        break;
    case 0x54: /* p2_lo16 */
        patch16(a, at, lo);
        break;
    case 0x64: /* asm: p2_gp_patch, p2_gp_patch66 (2.81) */
    case 0x66:
        if (a->v->gp_patch_error)
            asm_fatal(a, M_INTERNAL_ERROR_GP);
        /* fall through */
    default:
        a->err_arg[0].v = type / 2u;
        asm_fatal(a, M_INTERNAL_ERROR_PATCH_D); /* p2_bad_patch / not ported */
    }
}

/* asm: lnk_flush */
static void lnk_flush(struct aspsx* a) {
    fwrite(a->objbuf, 1, a->objlen, a->obj);
    a->objlen = 0;
}

static void sym_name(struct aspsx* a, const struct symbol* s) {
    obj8(a, s->len8);
    for (unsigned k = 0; k < s->len8; k++)
        obj8(a, (uint8_t)s->name[k]);
    if (a->objlen >= 0x3E00)
        lnk_flush(a);
}

/* section id, offset (low word, then the third byte as a word) */
static void sym_location(struct aspsx* a, const struct symbol* s) {
    obj16(a, lnk_id(a, a->sect_sym[s->value >> 24]));
    obj16(a, (uint16_t)s->value);
    obj16(a, (uint8_t)(s->value >> 16));
}

/* asm: lnk_sym_def: a word, then the value */
static void sym_def(struct aspsx* a, uint16_t w, const struct symbol* s) {
    obj16(a, w);
    obj16(a, (uint16_t)s->value);
    obj16(a, (uint16_t)(s->value >> 16));
}

/* asm: lnk_symbols (1.05 437A): XREF (0Eh), XDEF (0Ch), XBSS (30h) and
 * LOCAL (12h) records, in hash table order */
static void lnk_symbols(struct aspsx* a) {
    for (int h = 0; h < 256; h++) {
        for (struct symbol* s = a->hash[h]; s; s = s->next) {
            uint16_t f = s->flags;
            if (f & SYM_XREF) {
                obj8(a, 0x0E);
                obj16(a, lnk_id(a, s));
            } else if (f & SYM_GLOBL) {
                if (!(f & 0x3F))
                    continue;
                obj8(a, 0x0C);
                obj16(a, lnk_id(a, s));
                if (f & SYM_CONST)
                    sym_def(a, 0, s);
                else
                    sym_location(a, s);
            } else if (f & SYM_COMM) {
                obj8(a, 0x30);
                obj16(a, lnk_id(a, s));
                /* 2.x: the section .comm chose (.sbss up to -G) */
                sym_def(a,
                        lnk_id(a, a->v->gp_rel && s->data_sect ? s->data_sect
                                                               : a->sect_bss),
                        s);
            } else if (f & 0x0310) {
                if (f & SYM_CONST) {
                    obj8(a, 0x12);
                    sym_def(a, 0, s);
                } else if (f & SYM_LABEL) {
                    obj8(a, 0x12);
                    sym_location(a, s);
                } else {
                    continue;
                }
            } else {
                continue;
            }
            sym_name(a, s);
        }
    }
}

static struct dbg* dbg_get(struct aspsx* a, uint16_t seg) {
    return a->dbg_by_seg[seg];
}

static void obj_words(struct aspsx* a, const uint16_t* w, unsigned n) {
    for (unsigned i = 0; i < n; i++)
        obj16(a, w[i]);
}

static void obj_name(struct aspsx* a, uint16_t seg) {
    const struct symbol* s = sym_by_seg(a, seg);
    if (!s) {
        obj8(a, 0);
        return;
    }
    obj8(a, s->len8);
    for (unsigned k = 0; k < s->len8; k++)
        obj8(a, (uint8_t)s->name[k]);
}

static void check_flush(struct aspsx* a) {
    if (a->objlen >= 0x3E00)
        lnk_flush(a);
}

/* asm: lnk_defs: DEF (52h) or DEF2 (54h, with size, dimensions and tag)
 * for each .def of a list; symbol values are resolved now */
static void lnk_defs(struct aspsx* a, uint16_t seg) {
    for (struct dbg* d; (d = dbg_get(a, seg)); seg = d->w[F_NEXT]) {
        uint16_t* w = d->w;
        const struct symbol* s;
        if (w[DF_VAL] == 0xFFFF && (s = sym_by_seg(a, w[DF_VAL + 1])) &&
            !(s->flags & 0x48)) {
            w[DF_VAL + 1] = (uint16_t)s->value;
            w[DF_VAL + 2] = (uint16_t)(s->value >> 16);
            if (s->flags & SYM_LABEL) {
                w[DF_VAL] = lnk_id(a, a->sect_sym[w[DF_VAL + 2] >> 8]);
                w[DF_VAL + 2] &= 0xFF;
            } else {
                w[DF_VAL] = 0;
            }
        } else if (w[DF_VAL] == 0xFFFF && a->v->counter_ids &&
                   (s = sym_by_seg(a, w[DF_VAL + 1]))) {
            w[DF_VAL + 1] =
                lnk_id(a, s); /* 2.x: an extern / common by its id */
        }
        uint16_t size = a->v->def_size_short ? 0 : w[DF_SIZE] | w[DF_SIZE + 1];
        if (!(size | w[DF_TAG] | w[DF_NDIMS])) {
            obj8(a, 0x52);
            obj_words(a, &w[DF_VAL], 7);
        } else {
            obj8(a, 0x54);
            obj_words(a, &w[DF_VAL], 8);
            for (unsigned i = 0; i < 2u * w[DF_NDIMS]; i++)
                obj16(a, DF_DIMS + i < 32 ? w[DF_DIMS + i] : 0);
            if (w[DF_TAG])
                obj_name(a, w[DF_TAG]);
            else
                obj8(a, 0);
        }
        obj_name(a, w[DF_SYM]);
        check_flush(a);
    }
}

/* a block's start or end: section and offset, or those of a symbol */
static void block_location(struct aspsx* a, const uint16_t* w, bool start) {
    const struct symbol* s = w[0] == 0xFFFF ? sym_by_seg(a, w[1]) : NULL;
    if (!a->v->counter_ids) {
        if (s) {
            obj16(a, lnk_id(a, a->sect_sym[s->value >> 24]));
            obj16(a, (uint16_t)s->value);
            obj16(a, (uint8_t)(s->value >> 16));
        } else {
            obj_words(a, w, 3);
        }
        return;
    }
    /* 2.x: a start takes the symbol's section, an end the symbol's own id;
     * no section reads the word at address 10h (2.56 crashes) */
    if (s) {
        const struct symbol* sect =
            s->flags & SYM_LABEL ? a->sect_sym[s->value >> 24] : s->data_sect;
        obj16(a, !start ? lnk_id(a, s)
                 : sect ? lnk_id(a, sect)
                        : a->v->word_at_10h);
        uint32_t v = s->flags & SYM_LABEL ? s->value & 0xFFFFFF : s->value;
        obj16(a, (uint16_t)v);
        obj16(a, (uint16_t)(v >> 16));
    } else if (start && w[0] == 0) {
        obj16(a, a->v->word_at_10h);
        obj_words(a, w + 1, 2);
    } else {
        obj_words(a, w, 3);
    }
}

/* asm: lnk_blocks: BLOCK start (4Eh) / end (50h), nested */
static void lnk_blocks(struct aspsx* a, uint16_t seg) {
    for (struct dbg* d; (d = dbg_get(a, seg)); seg = d->w[F_NEXT]) {
        obj8(a, 0x4E);
        block_location(a, &d->w[BL_START], true);
        obj_words(a, &d->w[BL_LINE], 2);
        lnk_defs(a, d->w[F_DEFS]);
        lnk_blocks(a, d->w[F_CHILD]);
        obj8(a, 0x50);
        block_location(a, &d->w[BL_END], false);
        obj_words(a, &d->w[BL_END_LINE], 2);
        check_flush(a);
    }
}

/* 1.x debug records hold the file number (resolved to the first .file with
 * it), 2.x records the LNK id itself */

static uint16_t file_ref(struct aspsx* a, uint16_t file) {
    if (a->v->counter_ids)
        return file;
    const struct file_rec* f = a->file_list;
    while (f && f->num != file)
        f = f->next;
    if (!f)
        asm_fatal(a, M_ASSEMBLER_INTERNAL_ERROR2);
    return f->seg;
}

/* asm: lnk_functions: FUNCTION start (4Ah) / end (4Ch) per .ent (1.05:
 * also without -g). 1.07 tests -g at the top of the loop, but from the
 * second function on DS is the previous function's block, so it reads heap
 * memory 16B9h bytes into it; taken as zero (unused memory), so only the
 * first function is written (docs/known-differences.md). */
static void lnk_functions(struct aspsx* a) {
    struct dbg* d;
    for (uint16_t seg = a->func_first; (d = dbg_get(a, seg));
         seg = d->w[F_NEXT]) {
        if (a->v->fn_first_only && seg != a->func_first)
            break;
        const uint16_t* w = d->w;
        bool fmask = w[FN_FMASK] | w[FN_FMASK + 1] | w[FN_FMASK_OFFSET] |
                     w[FN_FMASK_OFFSET + 1]; /* 2.56 */
        obj8(a, fmask ? 0x56 : 0x4A);
        obj_words(a, &w[FN_SECT], 3);
        obj16(a, file_ref(a, w[FN_FILE]));
        obj_words(a, &w[FN_LINE], 2);
        obj_words(a, &w[FN_FRAME_REG], 8);
        if (fmask)
            obj_words(a, &w[FN_FMASK], 4);
        obj_name(a, w[FN_SYM]);
        lnk_defs(a, w[F_DEFS]);
        lnk_blocks(a, w[F_CHILD]);
        obj8(a, 0x4C);
        obj16(a, w[FN_SECT]);
        obj_words(a, &w[FN_END], 2);
        obj_words(a, &w[FN_END_LINE], 2);
        check_flush(a);
    }
}

/* asm: lnk_line and p2_dbg_d8: a line number record for the code at
 * buffer offset `at`: 32h next line, 34h +byte, 36h +word, 38h line,
 * 3Ah line and file */
static void lnk_line(struct aspsx* a, uint16_t at) {
    uint8_t type;
    uint32_t d = a->dbg_line - a->line_last;
    uint16_t file_seg = 0;

    if (a->dbg_file != a->line_file) {
        file_seg = file_ref(a, a->dbg_file);
        type = 0x3A;
    } else if (d >> 16) {
        type = 0x38;
    } else if (d >> 8) {
        type = 0x36;
    } else {
        type = d == 1 ? 0x32 : 0x34;
    }
    /* 2.x (asm p2_dbg_d8): the offset is taken before the flush, so it
     * stays relative to the code before it (2.77: 0 after a flush) */
    uint16_t off = (uint16_t)(at - a->code_done);
    if (a->objlen >= a->v->obj_flush)
        flush_output(a, at);
    if (!a->v->counter_ids || a->v->line_flush_0)
        off = (uint16_t)(at - a->code_done);
    obj8(a, type);
    obj16(a, off);
    switch (type) {
    case 0x34:
        obj8(a, (uint8_t)d);
        break;
    case 0x36:
        obj16(a, (uint16_t)d);
        break;
    case 0x38:
    case 0x3A:
        obj16(a, (uint16_t)a->dbg_line);
        obj16(a, (uint16_t)(a->dbg_line >> 16));
        if (type == 0x3A)
            obj16(a, file_seg);
        break;
    }
    a->line_last = a->dbg_line;
    a->line_file = a->dbg_file;
}

/* asm: pass2, p2_loop and the record handlers (1.05 3C47 ...) */
void pass2(struct aspsx* a) {
    const uint8_t* p;

    lnk_sections(a);
    lnk_files(a);
    if (a->pool_count && a->v->code_chain) {
        code_chain_begin(a);
    } else if (a->pool_count) { /* asm: pass2_begin */
        spill_buffers(a);
        a->pool_next = 0;
        pool_replay(a);
    }
    a->p2_pos = 0;
    a->line_no = 1;
    a->file_no = 0;
    a->sect_pc = 0;
    a->code_done = 0;
    a->line_file = 0xFFFF;
    setjmp(a->err_resume); /* errors resume with the next record */
    p = a->tmp + a->p2_pos;
    for (;;) {
        int8_t type = (int8_t)*p++;

        if (type <= (int8_t)0xD0) { /* a line step of 0..80 */
            a->line_no += (uint32_t)(type + 0x81);
            type = (int8_t)*p++;
        }
        if (type >= 0) { /* a deferred expression */
            uint16_t at = get16(p);
            const uint8_t *tree = p + 2, *q = tree;
            unsigned errors = a->error_count;
            /* asm: tmp_eval (2.67): a jump, or a tree that starts with
             * %hi / %lo (now a HI16 / LO16 patch), goes to the linker
             * before the tree is looked at */
            if (a->v->hilo &&
                ((uint8_t)type == 0x4A || *tree == 0x1A || *tree == 0x1C)) {
                if ((uint8_t)type != 0x4A)
                    type = *tree == 0x1A ? 0x52 : 0x54;
                obj_patch(a, (uint8_t)type, at, &q);
                a->p2_pos = (size_t)(q - a->tmp);
                p = a->tmp + a->p2_pos;
                continue;
            }
            uint16_t kind = tree_value(a, &q);
            /* the record ends after the tree */
            a->p2_pos = (size_t)(q - a->tmp);
            if (kind != EV_CONST ||
                (a->v->jump_record && (uint8_t)type == 0x4A)) {
                /* 2.21 (asm tmp_eval): a jump target is always left to the
                 * linker (its top address bits) */
                q = tree;
                obj_patch(a, (uint8_t)type, at, &q);
            } else {
                q = tree;
                uint32_t v = tree_const(a, &q);
                if (a->error_count == errors) {
                    a->expr_value = v;
                    apply_patch(a, (uint8_t)type, at);
                }
            }
            p = a->tmp + a->p2_pos;
            continue;
        }
        a->p2_pos = (size_t)(p - a->tmp);
        switch ((uint8_t)type) {
        case 0xE6: { /* section */
            uint16_t at = get16(p), sect = get16(p + 2);
            uint32_t pc = get16(p + 4) | (uint32_t)get16(p + 6) << 16;
            p += 8;
            flush_output(a, at);
            out8(a, 6);
            out16(a, lnk_id(a, a->sect_sym[sect]));
            a->sect_pc = pc + a->sect_pc_tab[sect];
            break;
        }
        case 0xE8: { /* asm: p2_rec3e: alignment fill */
            uint16_t at = get16(p);
            if (a->objlen >= a->v->obj_flush)
                flush_output(a, at);
            obj8(a, 0x3E);
            p += 2;
            copy_tree(a, &p);
            for (int i = 0; i < 4; i++) /* size: two words */
                obj8(a, *p++);
            flush_output(a, at);
            break;
        }
        case 0xFC: { /* asm: p2_space, tmp_write_space */
            uint32_t n = get32(p + 2);
            flush_output(a, get16(p));
            p += 6;
            a->sect_pc += n;
            out8(a, 8);
            out16(a, (uint16_t)n);
            out16(a, (uint16_t)(n >> 16));
            break;
        }
        case 0xD6: { /* asm: p2_dbg_d6: end of the code */
            uint16_t at = get16(p);
            p += 2;
            if (a->error_count == 0) {
                if (a->objlen >= a->v->obj_flush)
                    flush_output(a, at);
                obj8(a, 0x3C);
                obj16(a, (uint16_t)(at - a->code_done));
            }
            a->line_file = 0xFFFF;
            break;
        }
        case 0xD8: { /* asm: p2_dbg_d8: a source line */
            uint16_t at = get16(p), file = get16(p + 2);
            uint32_t line = get32(p + 4);
            p += 8;
            if (a->error_count == 0) {
                a->dbg_file = file;
                a->dbg_line = line;
                lnk_line(a, at);
            }
            break;
        }
        case 0xF6: /* asm: p2_next_block */
            flush_output(a, get16(p));
            pool_replay(a);
            if (a->v->code_chain)
                p += 2; /* 2.x: the records go on */
            else
                p = a->tmp;
            a->code_done = 0;
            break;
        case GAS_TMP_TEXT: { /* --gas: pass-through text */
            uint16_t at = get16(p);
            uint32_t n = get32(p + 2);
            p += 6;
            flush_output(a, at);
            if (a->error_count == 0) {
                out8(a, GAS_LNK_TEXT);
                out16(a, (uint16_t)n);
                out16(a, (uint16_t)(n >> 16));
            }
            break;
        }
        case 0xF0:
            a->line_no += get16(p);
            p += 2;
            break;
        case 0xF2:
            a->line_no = get16(p) | (uint32_t)get16(p + 2) << 16;
            p += 4;
            break;
        case 0xF4:
            a->file_no = get16(p);
            a->line_no = get16(p + 2) | (uint32_t)get16(p + 4) << 16;
            p += 6;
            break;
        case 0xFE: /* asm: p2_end */
            flush_output(a, get16(p));
            lnk_symbols(a);
            lnk_defs(a, a->defs_first);
            if (a->debug || !a->v->fn_records_need_g)
                lnk_functions(a);
            lnk_flush(a);
            out8(a, 0); /* asm: pass1_end_files */
            return;
        default:
            asm_fatal(a, "internal: pass 2 record not ported yet");
        }
        a->p2_pos = (size_t)(p - a->tmp);
    }
}
