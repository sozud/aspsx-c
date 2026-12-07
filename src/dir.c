/*
 * Directives (asm: the dirtab dispatch from asm_line, dir_*).
 *
 * The original recognises a directive with a tree of character compares,
 * one or two characters at a time; a directive that is a prefix of a longer
 * word is caught later by skip_blanks / end_operand ("Op-code not
 * recognised"). The compares are kept in the same order, since where the
 * walk stops decides which error a misspelling gets.
 *
 * Debug directives (.ent, .def, .begin, ...) build blocks in the original's
 * heap layout (struct dbg).
 */
#include <stdlib.h>
#include <string.h>

#include "aspsx.h"

static void next(struct cursor* k) { k->c = (uint8_t)*k->p++; }

static _Noreturn void op_unknown(struct aspsx* a) {
    asm_error(a, M_OP_CODE_NOT_RECOGNISED);
}

static _Noreturn void err_trailing(struct aspsx* a) {
    asm_error(a, M_UNEXPECTED_CHARACTERS_AT);
}

static void end_statement(struct aspsx* a, const struct cursor* k) {
    if (k->p[-1] != 0)
        err_trailing(a);
}

static _Noreturn void err_bad_value(struct aspsx* a) {
    a->err_arg[0].v = a->expr_value;
    asm_error(a, M_ILLEGAL_VALUE_L);
}

/* the next character must be `c` (the original's lodsb / cmp) */
static bool take(struct cursor* k, int c) {
    next(k);
    return k->c == c;
}

/* the next two characters (asm: lodsw / cmp ax, "xy") */
static bool take2(struct cursor* k, const char* s) {
    bool ok = k->p[0] == s[0] && k->p[1] == s[1];
    k->p += 2;
    return ok;
}

/* asm: eval_const */
static uint32_t eval_const(struct aspsx* a, struct cursor* k) {
    a->vs_ptr = 0;
    eval_expr(a, k);
    if (!a->expr_known)
        asm_error(a, M_EXPRESSION_MUST_EVALUATE);
    return a->expr_value;
}

/* asm: parse_reg */
static uint16_t reg_operand(struct aspsx* a, struct cursor* k) {
    size_t save = a->vs_ptr;

    eval(a, k);
    if (a->vs[(ptrdiff_t)a->di - 1] != 0xFF)
        asm_error(a, M_ILLEGAL_REGISTER);
    a->vs_ptr = save;
    return (uint16_t)(a->vs[(ptrdiff_t)a->di - 3] |
                      a->vs[(ptrdiff_t)a->di - 2] << 8);
}

/* a symbol name operand; the cursor ends on the character after it */
static struct symbol* sym_operand(struct aspsx* a, struct cursor* k) {
    const char* q = k->p - 1;
    struct symbol* s = sym_find_add(a, &q);

    k->p = q;
    next(k);
    return s;
}

/* data */

static void advance(struct aspsx* a, uint8_t* end) {
    size_t n = (size_t)(end - (a->code + a->code_ptr));
    a->code_ptr += n;
    a->sect_pc += (uint32_t)n;
}

/* asm: dir_byte, dir_half, dir_word: values of 1, 2 or 4 bytes; unknown
 * ones are left to pass 2 (patch types 02h, 1Ah, 10h) */
static void dir_data(struct aspsx* a, struct cursor* k, unsigned size) {
    static const uint8_t patch[5] = {0, 0x02, 0x1A, 0, 0x10};

    skip_blanks(a, k);
    for (;;) {
        a->vs_ptr = 0;
        eval_expr(a, k);
        if (a->expr_known) {
            uint32_t v = a->expr_value;
            uint16_t lo = (uint16_t)v, hi = (uint16_t)(v >> 16);
            bool sext = (uint16_t)((int16_t)lo >> 15) == hi;
            if (size == 1 &&
                (!sext || (int16_t)lo < -0x80 || (int16_t)lo > 0xFF))
                err_bad_value(a);
            if (size == 2 && !sext && hi != 0)
                err_bad_value(a);
            for (unsigned i = 0; i < size; i++)
                a->code[a->code_ptr + i] = (uint8_t)(v >> (8 * i));
        } else {
            tmp_put_expr(a, patch[size], a->vs_ptr);
        }
        a->code_ptr += size;
        a->sect_pc += size;
        if (k->p[-1] != ',')
            break;
        next(k);
    }
    end_statement(a, k);
}

/* asm: dir_dword (2.81): 8 bytes, little-endian, the high word the low
 * word's sign; an unknown value: patch type 10h, high word 0. Not aligned. */
static void dir_dword(struct aspsx* a, struct cursor* k) {
    skip_blanks(a, k);
    for (;;) {
        a->vs_ptr = 0;
        eval_expr(a, k);
        uint8_t* out = a->code + a->code_ptr;
        if (a->expr_known) {
            uint64_t v = (uint64_t)(int64_t)(int32_t)a->expr_value;
            for (int i = 0; i < 8; i++)
                out[i] = (uint8_t)(v >> (8 * i));
        } else {
            tmp_put_expr(a, 0x10, a->vs_ptr);
            memset(out + 4, 0, 4);
        }
        a->code_ptr += 8;
        a->sect_pc += 8;
        if (k->p[-1] != ',')
            break;
        next(k);
    }
    end_statement(a, k);
}

/* asm: dir_asciz / dir_ascii: "strings", with escapes */
static void dir_ascii(struct aspsx* a, struct cursor* k, bool zero) {
    skip_blanks(a, k);
    uint8_t* out = a->code + a->code_ptr;
    for (;;) {
        if (k->c != '"')
            asm_error(a, M_MISSING_STRING_OPERNAD_I);
        for (;;) {
            next(k);
            if (k->c == '"')
                break;
            if (k->c == '\\') {
                next(k);
                *out++ = escape_char(k->c, &k->p, a->v->octal3);
            } else {
                *out++ = (uint8_t)k->c;
            }
        }
        if (zero)
            *out++ = 0;
        next(k);
        if (k->c != ',')
            break;
        next(k);
    }
    end_statement(a, k);
    advance(a, out);
}

/* asm: dir_floble / dir_double */
static void dir_float(struct aspsx* a, struct cursor* k, bool dbl) {
    skip_blanks(a, k);
    for (;;) {
        uint64_t bits;
        unsigned size = dbl ? 8 : 4;
        bool ok;
        if (a->v->libc_floats) {
            libc_float(k->c, &k->p, dbl, a->v->strtod_234, &bits);
            ok = true;
        } else if (dbl) {
            ok = dbl_parse(k->c, &k->p, &a->flt, &bits);
        } else {
            uint32_t b;
            ok = flt_parse(k->c, &k->p, &a->flt, &b);
            bits = b;
        }
        if (!ok)
            asm_error(a, M_ERROR_IN_FLOATING_POINT);
        for (unsigned i = 0; i < size; i++)
            /* 1.x: big-endian; 2.x: little-endian */
            a->code[a->code_ptr + i] =
                (uint8_t)(bits >> (8 * (a->v->libc_floats ? i : size - 1 - i)));
        a->code_ptr += size;
        a->sect_pc += size;
        if (k->p[-1] != ',')
            break;
        next(k);
    }
    end_statement(a, k);
}

/* asm: dir_align: .align n[,fill]. Up to 16 padding bytes go in the
 * buffer; more become an object record (3Eh) with the fill value. */
static void dir_align(struct aspsx* a, struct cursor* k) {
    bool fill_expr = a->v->align_fill;
    skip_blanks(a, k);
    uint32_t n = eval_const(a, k);
    /* 1.x / 2.21 compare the value's low byte with ',', not the character */
    if (fill_expr ? k->c == ',' : (uint8_t)n == ',') {
        next(k);
        if (fill_expr) {
            a->vs_ptr = 0;
            eval_expr(a, k);
        } else {
            eval_const(a, k);
        }
    } else {
        memset(a->vs, 0, 5); /* fill: the constant 0 */
        a->vs_ptr = 5;
    }
    end_statement(a, k);
    uint32_t step = 1u << (n & 31);
    if (!a->v->counter_ids) /* 1.x: 16-bit */
        step = (uint16_t)step;
    uint32_t off = a->sect_pc & (step - 1);
    gas_align(a, step, off ? step - off : 0);
    if (off == 0)
        return;
    uint32_t pad = step - off;
    /* 2.34: a constant fill's low byte; 1.x / 2.21: zeros */
    bool known = !fill_expr || a->vs[a->vs_ptr - 1] == 0;
    if (pad <= 16 && known) {
        memset(
            a->code + a->code_ptr, fill_expr ? a->vs[a->vs_ptr - 5] : 0, pad);
        a->code_ptr += pad;
        a->sect_pc += pad;
        return;
    }
    tmp_put_expr(a, 0xE8, a->vs_ptr);
    for (int i = 0; i < 4; i++)
        a->tmp[a->tmp_ptr++] = (uint8_t)(pad >> 8 * i);
    a->sect_pc += pad;
}

/* asm: dir_even */
static void dir_even(struct aspsx* a, struct cursor* k) {
    end_operand(a, k);
    if (a->sect_pc & 1) {
        a->code[a->code_ptr++] = 0;
        a->sect_pc++;
    }
}

/* asm: dir_space */

static void dir_space(struct aspsx* a, struct cursor* k) {
    skip_blanks(a, k);
    uint32_t n = eval_const(a, k);
    end_statement(a, k);
    tmp_space(a, n);
}

/* symbols */

/* asm: dir_globl */
static void dir_globl(struct aspsx* a, struct cursor* k) {
    skip_blanks(a, k);
    for (;;) {
        struct symbol* s = sym_operand(a, k);
        s->flags |= SYM_GLOBL;
        new_id(a, s); /* 2.x: at every .globl */
        if (k->c != ',')
            break;
        next(k);
    }
    a->globl_code = (uint16_t)a->code_ptr;
    end_statement(a, k);
}

/* asm: dir_extern / dir_ext: 1.x ignores the operands; 2.x: .extern
 * name,size makes name an external (XREF) with an id */
static void dir_extern(struct aspsx* a, struct cursor* k) {
    skip_blanks(a, k);
    if (!a->v->extern_size)
        return;
    struct symbol* s = sym_operand(a, k);
    if (k->c != ',')
        asm_error(a, M_EXPECTED_COMMA_AFTER_OPE);
    next(k);
    uint32_t size = eval_const(a, k);
    end_statement(a, k);
    s->flags |= SYM_XREF;
    /* $gp-relative only with 2.77's -x */
    s->data_sect = a->opt_x && !(s->flags & SYM_NOGP) && size <= a->gp_size
                       ? a->sect_sbss
                       : a->sect_bss;
    new_id(a, s);
}

/* asm: dir_comm: .comm name,size */
static void dir_comm(struct aspsx* a, struct cursor* k) {
    skip_blanks(a, k);
    struct symbol* s = sym_operand(a, k);
    if (k->c != ',')
        asm_error(a, M_EXPECTED_COMMA_AFTER_OPE);
    next(k);
    uint32_t n = eval_const(a, k);
    end_statement(a, k);
    s->flags |= SYM_COMM;
    s->value = n;
    s->data_sect = n <= a->gp_size ? a->sect_sbss : a->sect_bss; /* 2.x */
    new_id(a, s);
    if (a->gas.bss_commons)
        gas_comm(a, s);
}

/* asm: dir_lcomm: .lcomm name,size: space in .sbss (up to the -G size) or
 * .bss, reserved at the end of pass 1. Any character may stand for the
 * comma. */
static void dir_lcomm(struct aspsx* a, struct cursor* k) {
    skip_blanks(a, k);
    struct symbol* s = sym_operand(a, k);
    next(k);
    uint32_t n = eval_const(a, k);
    end_statement(a, k);
    s->flags |= SYM_LCOMM | SYM_LABEL;
    uint32_t* size;
    unsigned sect;
    if ((n >> 16) == 0 && (uint16_t)n <= a->gp_size) {
        size = &a->common_size;
        sect = 4;
    } else {
        size = &a->lcommon_size;
        sect = 5;
    }
    if (a->v->lcomm_pow2) { /* asm: lcomm_align_tab */
        static const uint8_t align[17] = {
            1, 1, 2, 4, 4, 8, 8, 8, 8, 16, 16, 16, 16, 16, 16, 16, 16};
        uint32_t m = align[n < 16 ? n : 16] - 1u;
        *size = (*size + m) & ~m;
    }
    s->value = (*size & 0x00FFFFFF) | (uint32_t)sect << 24;
    if (a->v->lcomm_align4) /* 2.x: sizes rounded up to 4 */
        n = (n + 3) & ~(uint32_t)3;
    *size += n;
}

/* debug information */

/* the block at heap address `seg`, NULL for 0 (the original then writes to
 * segment 0 or a symbol's block: not reproduced) */
static struct dbg* dbg_at(struct aspsx* a, uint16_t seg) {
    return a->dbg_by_seg[seg];
}

static struct dbg* dbg_new(struct aspsx* a, uint16_t bytes) {
    struct dbg* d = xcalloc(sizeof *d);
    d->seg = mem_alloc_bytes(a, bytes);
    a->dbg_by_seg[d->seg] = d;
    return d;
}

static void put32(uint16_t* w, uint32_t v) {
    w[0] = (uint16_t)v;
    w[1] = (uint16_t)(v >> 16);
}

/* lists are linked through word 0 */

static void list_append(struct aspsx* a, uint16_t* head, uint16_t seg) {
    if (*head == 0) {
        *head = seg;
        return;
    }
    struct dbg* d = dbg_at(a, *head);
    while (d && d->w[F_NEXT])
        d = dbg_at(a, d->w[F_NEXT]);
    if (d)
        d->w[F_NEXT] = seg;
}

/* asm: func_begin: a function block for `s` (.ent, .def .bf) */
static void func_begin(struct aspsx* a, struct symbol* s) {
    if (s)
        s->flags |= SYM_FUNC;
    struct dbg* d = dbg_new(a, 0x2C);
    if (a->func_first) {
        struct dbg* last = dbg_at(a, a->func_last);
        last->w[F_NEXT] = d->seg;
    } else {
        a->func_first = d->seg;
    }
    a->func_last = a->func_cur = d->seg;
    d->w[FN_SYM] = s ? s->seg : 0;
    d->w[FN_SECT] = lnk_id(a, a->sect_sym[a->cur_sect]);
    put32(&d->w[FN_START], a->sect_pc);
    d->w[FN_FILE] = a->dbg_file;
    put32(&d->w[FN_LINE], a->dbg_line);
    a->shrink_frame = false;
    a->frame_alloc.set = a->frame_free.set = false;
}

/* 2.86 -c: `w` (addiu $sp,$sp,n) is about to be emitted; the first of each
 * sign is remembered, a second disarms the shrink */
void frame_addiu(struct aspsx* a, uint32_t w) {
    struct frame_word* f = w & 0x8000 ? &a->frame_alloc : &a->frame_free;
    if (f->set) {
        a->shrink_frame = false;
        return;
    }
    *f = (struct frame_word){true, a->pool_count, a->code_ptr};
}

static void frame_adjust(struct aspsx* a, const struct frame_word* f, int d) {
    uint8_t* p =
        (f->block == a->pool_count ? a->code : a->pool[f->block]->data) + f->at;
    uint16_t v = (uint16_t)(p[0] | p[1] << 8);
    v = (uint16_t)(v + d);
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

/* asm: func_end (.end, .def .ef) */
static void func_end(struct aspsx* a) {
    struct dbg* d = dbg_at(a, a->func_cur);
    if (d) {
        put32(&d->w[FN_END], a->sect_pc);
        put32(&d->w[FN_END_LINE], a->dbg_line);
    }
    a->func_cur = 0;
    if (a->shrink_frame && a->frame_alloc.set && a->frame_free.set) {
        frame_adjust(a, &a->frame_alloc, 16);
        frame_adjust(a, &a->frame_free, -16);
    }
}

/* asm: block_begin: a lexical block inside the current function or block */
static void block_begin(struct aspsx* a, const uint16_t where[3]) {
    struct dbg *d = dbg_new(a, 0x1C), *up = dbg_at(a, a->func_cur);
    if (up)
        list_append(a, &up->w[F_CHILD], d->seg);
    d->w[BL_UP] = a->func_cur;
    a->func_cur = d->seg;
    memcpy(&d->w[BL_START], where, 3 * sizeof *where);
    put32(&d->w[BL_LINE], a->expr_value);
}

/* asm: block_end */
static void block_end(struct aspsx* a, const uint16_t where[3]) {
    struct dbg* d = dbg_at(a, a->func_cur);
    if (!d)
        return;
    memcpy(&d->w[BL_END], where, 3 * sizeof *where);
    put32(&d->w[BL_END_LINE], a->expr_value);
    a->func_cur = d->w[BL_UP];
}

/* the address operand of .begin / .bend / .val: section id and offset, or
 * FFFFh and a symbol id; anything else is too complex */
static bool location(struct aspsx* a, uint16_t where[3]) {
    const uint8_t* top = a->vs + a->di;
    if (top[-1] == 0) {
        where[0] = 0;
        where[1] = (uint16_t)(top[-5] | top[-4] << 8);
        where[2] = (uint16_t)(top[-3] | top[-2] << 8);
    } else if (top[-1] == 2) {
        where[0] = 0xFFFF;
        where[1] = (uint16_t)(top[-3] | top[-2] << 8);
        where[2] = 0;
    } else if (top[-1] == 0x2C && top[-2] == 4 && top[-5] == 0) {
        where[0] = lnk_id(a, a->sect_sym[top[-4] | top[-3] << 8]);
        where[1] = (uint16_t)(top[-9] | top[-8] << 8);
        where[2] = (uint16_t)(top[-7] | top[-6] << 8);
    } else {
        return false;
    }
    return true;
}

/* asm: dir_begin, dir_bend: .begin address,line */
static void dir_block(struct aspsx* a, struct cursor* k, bool begin) {
    uint16_t where[3];

    skip_blanks(a, k);
    a->vs_ptr = 0;
    eval_expr(a, k);
    if (!location(a, where))
        asm_error(a, M_EXPRESSION_TOO_COMPLEX);
    /* the line is read from the separator on (asm: mov al, [si-1]) */
    k->c = (uint8_t)k->p[-1];
    eval_const(a, k);
    end_statement(a, k);
    if (begin)
        block_begin(a, where);
    else
        block_end(a, where);
}

/* asm: dir_def: .def name, or one of .bb .eb .bf .ef (a marker block) */
static void dir_def(struct aspsx* a, struct cursor* k) {
    skip_blanks(a, k);
    if (k->c == '.' && k->p[2] == 0) {
        uint16_t code = (uint16_t)((uint8_t)k->p[0] | (uint8_t)k->p[1] << 8);
        if (code == DEF_BB || code == DEF_EB || code == DEF_BF ||
            code == DEF_EF) {
            struct dbg* d = dbg_new(a, 0x3A);
            d->w[F_NEXT] = 0xFFFF;
            d->w[DF_SYM] = code;
            a->def_cur = d->seg;
            return;
        }
    }
    struct symbol* s = sym_operand(a, k);
    end_statement(a, k);
    s->flags |= 0x200;
    struct dbg* d = dbg_new(a, 0x3A);
    if (a->func_cur == 0) {
        if (a->defs_first)
            dbg_at(a, a->defs_last)->w[F_NEXT] = d->seg;
        else
            a->defs_first = d->seg;
        a->defs_last = d->seg;
    } else {
        struct dbg* f = dbg_at(a, a->func_cur);
        if (f)
            list_append(a, &f->w[F_DEFS], d->seg);
    }
    d->w[DF_SYM] = s->seg;
    a->def_cur = d->seg;
}

/* asm: dir_endef: a marker block takes effect and is freed */
static void dir_endef(struct aspsx* a, struct cursor* k) {
    end_operand(a, k);
    struct dbg* d = dbg_at(a, a->def_cur);
    if (!d || d->w[F_NEXT] != 0xFFFF)
        return;
    switch (d->w[DF_SYM]) {
    case DEF_BB:
        block_begin(a, &d->w[DF_VAL]);
        break;
    case DEF_EB:
        block_end(a, &d->w[DF_VAL]);
        break;
    case DEF_BF: {
        a->dbg_line = d->w[DF_LINE] | (uint32_t)d->w[DF_LINE + 1] << 16;
        /* the function starts at the statement's label */
        uint32_t pc = a->sect_pc;
        const struct symbol* l = a->label_sym;
        a->sect_pc = l ? (l->value & 0xFFFFFF) : 0;
        func_begin(a, a->label_sym);
        a->sect_pc = pc;
        if (!a->v->bf_keep_frame)
            dbg_at(a, a->func_cur)->w[FN_FRAME_REG] = 0x0E;
        break;
    }
    default:
        func_end(a);
    }
    d->w[F_NEXT] = 4; /* asm: def_done: size for mem_free */
    heap_free(&a->heap, d->seg, 4);
    a->dbg_by_seg[d->seg] = NULL;
    /* def_cur keeps the address, as in the original; the block stays
     * allocated in C so that later writes through it go nowhere */
    a->def_stale = d;
}

static struct dbg* cur_def(struct aspsx* a) {
    struct dbg* d = dbg_at(a, a->def_cur);
    return d ? d : a->def_stale;
}

/* asm: dir_dim: .dim n,n,... (the original has room for 8) */
static void dir_dim(struct aspsx* a, struct cursor* k) {
    unsigned n = 0;

    skip_blanks(a, k);
    for (;;) {
        uint32_t v = eval_const(a, k);
        struct dbg* d = cur_def(a);
        if (d && n < DIM_MAX)
            put32(&d->w[DF_DIMS + 2 * n], v);
        n++;
        if (k->p[-1] != ',')
            break;
        next(k);
    }
    end_statement(a, k);
    struct dbg* d = cur_def(a);
    if (d)
        d->w[DF_NDIMS] = (uint16_t)n;
}

/* asm: dir_scl, dir_type, dir_size, dir_line: a constant into the
 * current .def block */
static uint32_t def_const(
    struct aspsx* a, struct cursor* k, unsigned field, unsigned words) {
    skip_blanks(a, k);
    uint32_t v = eval_const(a, k);
    end_statement(a, k);
    struct dbg* d = cur_def(a);
    if (d) {
        d->w[field] = (uint16_t)v;
        if (words == 2)
            d->w[field + 1] = (uint16_t)(v >> 16);
    }
    return v;
}

/* a D8h record: source position for the debug line table */
static void tmp_dbg_line(
    struct aspsx* a, uint16_t at, uint16_t file, uint32_t line) {
    if (a->v->counter_ids) /* 2.x: the last .file's entry (asm D_0A708) */
        file = a->dbg_file;
    tmp_rec_word(a, 0xD8, at);
    a->tmp[a->tmp_ptr++] = (uint8_t)file;
    a->tmp[a->tmp_ptr++] = (uint8_t)(file >> 8);
    for (int i = 0; i < 4; i++)
        a->tmp[a->tmp_ptr++] = (uint8_t)(line >> (8 * i));
    a->dbg_file = file;
    a->dbg_line = line;
}

/* asm: dir_line: .line n (in a .def .bf block: the function's first line) */
static void dir_line(struct aspsx* a, struct cursor* k) {
    uint32_t v = def_const(a, k, DF_LINE, 2);
    struct dbg* d = cur_def(a);
    if (a->debug && d && d->w[F_NEXT] == 0xFFFF && d->w[DF_SYM] == DEF_BF)
        tmp_dbg_line(a,
                     a->v->underscore_line ? (uint16_t)a->underscore_code
                                           : a->globl_code,
                     1, v);
}

/* asm: dir_ln: .ln n, relative to the last function's first line */
static void dir_ln(struct aspsx* a, struct cursor* k) {
    k->p--;
    skip_blanks(a, k);
    uint32_t v = eval_const(a, k);
    end_statement(a, k);
    struct dbg* f = dbg_at(a, a->func_last);
    if (!f && a->v->debug_always) /* 2.81: only after a function */
        return;
    if (f)
        v += f->w[FN_LINE] | (uint32_t)f->w[FN_LINE + 1] << 16;
    a->expr_value = v - 1;
    if (a->debug)
        tmp_dbg_line(a, (uint16_t)a->code_ptr, 1, a->expr_value);
}

/* asm: dir_loc: .loc file line */
static void dir_loc(struct aspsx* a, struct cursor* k) {
    skip_blanks(a, k);
    uint32_t file = parse_decimal((uint8_t)(k->c - '0'), &k->p);
    k->p--;
    if (a->v->file_numbers) { /* 2.67: the latest .file with the number */
        const struct file_rec* f = a->file_list;
        while (f && f->num != file)
            f = f->next;
        if (!f)
            asm_error(a, M_ILLEGAL_FILE_NUMBER);
        a->dbg_file = f->id;
    } else if (a->v->counter_ids && a->gas.on) {
        /* --gas (not in the original): any number a .file declared, as in
         * 2.67; the line records name that file */
        const struct file_rec* f = a->file_list;
        while (f && f->num != file)
            f = f->next;
        if (!f)
            asm_error(a, M_ILLEGAL_FILE_NUMBER);
        file = f->id;
    } else if (a->v->counter_ids && file != 1) { /* 2.x: one file only */
        asm_error(a, M_ILLEGAL_FILE_NUMBER);
    }
    do
        next(k);
    while (k->c == ' ');
    uint32_t line = parse_decimal((uint8_t)(k->c - '0'), &k->p);
    end_statement(a, k);
    if (a->debug)
        tmp_dbg_line(a, (uint16_t)a->code_ptr, (uint16_t)file, line);
}

/* asm: dir_val: .val address */
static void dir_val(struct aspsx* a, struct cursor* k) {
    uint16_t where[3];

    skip_blanks(a, k);
    a->vs_ptr = 0;
    eval_expr(a, k);
    end_statement(a, k);
    struct dbg* d = cur_def(a);
    if (a->expr_known) {
        where[0] = 0;
        where[1] = (uint16_t)a->expr_value;
        where[2] = (uint16_t)(a->expr_value >> 16);
    } else if (!location(a, where)) {
        asm_error(a, M_EXPRESSION_TOO_COMPLEX);
    }
    if (!d)
        return;
    d->w[DF_VAL] = where[0];
    d->w[DF_VAL + 1] = where[1];
    if (where[0] != 0xFFFF) /* a symbol leaves the high word */
        d->w[DF_VAL + 2] = where[2];
}

/* asm: dir_tag */
static void dir_tag(struct aspsx* a, struct cursor* k) {
    skip_blanks(a, k);
    struct symbol* s = sym_operand(a, k);
    end_statement(a, k);
    struct dbg* d = cur_def(a);
    if (d)
        d->w[DF_TAG] = s->seg;
}

/* asm: dir_ent, dir_end: .ent name / .end name */
static void dir_ent(struct aspsx* a, struct cursor* k, bool begin) {
    skip_blanks(a, k);
    struct symbol* s = sym_operand(a, k);
    end_statement(a, k);
    if (begin)
        func_begin(a, s);
    else
        func_end(a);
}

/* asm: dir_frame: .frame reg,size,reg */
static void dir_frame(struct aspsx* a, struct cursor* k) {
    skip_blanks(a, k);
    uint16_t r = reg_operand(a, k);
    struct dbg* f = dbg_at(a, a->func_cur);
    if (f)
        f->w[FN_FRAME_REG] = r;
    if (r == 29 && a->opt_compact)
        a->shrink_frame = true;
    if (k->c != ',')
        asm_error(a, M_EXPECTED_COMMA_AFTER_OPE);
    next(k);
    uint32_t size = eval_const(a, k);
    if ((f = dbg_at(a, a->func_cur)))
        put32(&f->w[FN_FRAME_SIZE], size);
    a->frame_size = (int32_t)size;
    if (a->frame_size < 16 || a->frame_size > 0x7FBC)
        a->shrink_frame = false;
    if (k->c != ',')
        asm_error(a, M_EXPECTED_COMMA_AFTER_OPE);
    next(k);
    r = reg_operand(a, k);
    end_statement(a, k);
    if ((f = dbg_at(a, a->func_cur)))
        f->w[FN_RET_REG] = r;
}

/* asm: dir_mask, dir_fmask (2.56): .mask / .fmask mask,offset (`at`: the
 * function block word) */
static void dir_mask(struct aspsx* a, struct cursor* k, unsigned at) {
    skip_blanks(a, k);
    uint32_t v = eval_const(a, k);
    struct dbg* f = dbg_at(a, a->func_cur);
    if (f)
        put32(&f->w[at], v);
    if (k->c != ',')
        asm_error(a, M_EXPECTED_COMMA_AFTER_OPE);
    next(k);
    v = eval_const(a, k);
    end_statement(a, k);
    if ((f = dbg_at(a, a->func_cur)))
        put32(&f->w[at + 2], v);
}

/* the original's path_char: '/' becomes '\', letters upper case (2.56, a
 * Win32 program, keeps the case: its paths come from the system) */
static char path_char(const char** p, bool keep_case) {
    char c = *(*p)++;
    if (c == '/')
        c = '\\';
    if (c >= 'a' && c <= 'z' && !keep_case)
        c = (char)(c - 0x20);
    return c;
}

/*
 * asm: full_path: the name made absolute with the current drive and
 * directory (ASPSX_CWD, e.g. "C:\WORK"; default C: and the root, as in
 * the emulator), "." and ".." removed.
 */
void full_path(const char* in, char* out, const struct aspsx_version* v) {
    bool keep_case = v->path_case;
    bool sl = v->path_net_slash;
    const char* cwd = getenv("ASPSX_CWD");
    char drive = 'C';
    const char* dir = "";
    char *o = out, c;

    if (cwd && cwd[0] && cwd[1] == ':') {
        drive = cwd[0];
        dir = cwd[2] == '\\' ? cwd + 3 : cwd + 2;
    }
    if ((in[0] == '\\' || (sl && in[0] == '/')) &&
        (in[1] == '\\' || (sl && in[1] == '/'))) {
        /* a network name: as it is */
    } else if (in[1] == ':') {
        *o++ = path_char(&in, false);
        *o++ = *in++;
    } else {
        *o++ = drive;
        *o++ = ':';
    }
    c = path_char(&in, false);
    *o++ = c;
    if (c != '\\') {
        o[-1] = '\\';
        in--;
        for (const char* d = dir; *d;) {
            *o++ = path_char(&d, keep_case);
            if (!*d)
                *o++ = '\\';
        }
    }
    for (;;) {
        c = path_char(&in, false);
        *o++ = c;
        if (c == '\\')
            continue;
        if (c == '.') {
            c = path_char(&in, false);
            *o++ = c;
            if (c == '.') {
                c = path_char(&in, false);
                *o++ = c;
                if (c == '\\') { /* "..\": up one level */
                    o -= 4;
                    if (o[-1] != ':')
                        while (*--o != '\\')
                            ;
                    o++;
                    continue;
                }
            } else if (c == '\\') { /* ".\" */
                o -= 2;
                continue;
            }
        }
        /* asm: cmd_path_copy: the rest of the name, up to a '\' */
        while (c != 0 && c != '\\') {
            c = path_char(&in, false);
            *o++ = c;
        }
        if (c == 0)
            return;
    }
}

/* asm: dir_file (1.05): .file n "name" */
static void dir_file(struct aspsx* a, struct cursor* k) {
    char name[LINE_MAX + 64];

    skip_blanks(a, k);
    uint32_t num = parse_decimal((uint8_t)(k->c - '0'), &k->p);
    if (a->v->file_numbers) {
        a->expr_value = num;
    } else { /* only the low word is stored (asm: mov expr_value, cx) */
        num = (uint16_t)num;
        a->expr_value = (a->expr_value & 0xFFFF0000) | num;
    }
    k->p--;
    do
        next(k);
    while (k->c == ' ');
    if (a->v->file_escapes) {
        /* 1.07: copied with \ escapes, up to the closing quote or the end */
        int end = k->c == '"' ? '"' : 0;
        char* d = name;
        if (!end)
            k->p--;
        for (;;) {
            next(k);
            if (k->c == end)
                break;
            if (k->c == '\\') {
                next(k);
                *d++ = (char)escape_char(k->c, &k->p, a->v->octal3);
            } else {
                *d++ = (char)k->c;
            }
        }
        *d = 0;
    } else {
        const char* s = k->p - 1;
        size_t n;
        if (k->c == '"') {
            s = k->p;
            n = strcspn(s, "\"");
        } else {
            n = strlen(s);
        }
        memcpy(name, s, n);
        name[n] = 0;
    }

    struct file_rec* f = xcalloc(sizeof *f);
    f->seg = mem_alloc_bytes(a, a->v->file_numbers ? 0x0B + 0x400 : 5 + 0x60);
    if (a->v->counter_ids)
        f->id = next_lnk_id(a);
    f->next = a->file_list;
    a->file_list = f;
    if (!a->v->file_numbers) /* 2.67: .loc chooses the entry */
        a->dbg_file = a->v->counter_ids ? f->id : num; /* 2.x: the entry */
    f->num = num;
    if (a->file_prefix[0]) { /* 2.67 -P: the prefix and the base name */
        const char* base = name;
        for (const char* s = name; *s; s++)
            if (*s == '/' || *s == '\\')
                base = s + 1;
        snprintf(f->path, sizeof f->path, "%s%s", a->file_prefix, base);
    } else {
        full_path(name, f->path, a->v);
    }
    f->len = (uint8_t)strlen(f->path);
    f->given = xrealloc(NULL, strlen(name) + 1);
    strcpy(f->given, name);
}

/* .set */

static _Noreturn void bad_set(struct aspsx* a) {
    asm_error(a, M_UNRECOGNISED_SET_OPTION);
}

/* asm: dir_set: .set [no]at / [no]macro / [no]reorder / [no]volatile */
static void dir_set(struct aspsx* a, struct cursor* k) {
    skip_blanks(a, k);
    bool on = true;
    int c = k->c;
    if (c == 'n') {
        on = false;
        if (k->p[0] != 'o')
            bad_set(a);
        c = k->p[1];
        k->p += 2;
    }
    if (c == 'a') {
        if (!take(k, 't'))
            bad_set(a);
        a->at_avail = on;
    } else if (
        c == 'm' && on && a->v->dirs_256 && k->p[0] == 'i' && k->p[1] == 'p') {
        k->p += 2; /* 2.56: .set mips0-4 (asm dir_setmip) */
        if (!take(k, 's'))
            bad_set(a);
        next(k);
        if (k->c < '0' || k->c > '4')
            bad_set(a);
        a->isa = k->c == '0' ? a->isa_default : (uint8_t)(1u << (k->c - '1'));
    } else if (c == 'm') {
        if (!take2(k, "ac") || !take2(k, "ro"))
            bad_set(a);
        a->opt_macro = on;
    } else if (c == 'r') {
        if (!take2(k, "eo") || !take2(k, "rd") || !take2(k, "er"))
            bad_set(a);
        a->opt_reorder = on;
    } else if (c == 'v') {
        if (!take2(k, "ol") || !take2(k, "at") || !take2(k, "il") ||
            !take(k, 'e'))
            bad_set(a);
        a->opt_volatile = on;
    } else {
        bad_set(a);
    }
    next(k);
    end_statement(a, k);
}

/* 2.x: conditional assembly, .equ, .fill, .section */

enum { COND_IF = 1, COND_ELSE = 2, COND_ENDIF = 4 };

static bool is_ch(int c, char lower) { return c == lower || c == lower - 0x20; }

/* asm: L01242: the input ended inside a skipped block: back to the
 * statement that started it, and stop */
static _Noreturn void cond_eof(struct aspsx* a) {
    a->file_no = a->cond_file;
    a->line_no = a->cond_line;
    a->err_arg[0].s = "if";
    asm_fatal(a, M_END_OF_FILE_REACHED);
}

/* asm: next_statement (2.21 F5C): read lines until one holds .if, .else or
 * .endif (any case), after an optional label and one blank or colon, and
 * followed by a blank or the end of the line */
static int next_cond(struct aspsx* a) {
    for (;;) {
        if (!read_line(a))
            cond_eof(a);
        const uint8_t* p = (const uint8_t*)a->line_buf;
        int c = *p++, code;
        if (c == 0)
            continue;
        if (c != ' ' && c != '.') { /* a label */
            do
                c = *p++;
            while (c != 0 && c != ':' && c != ' ');
            if (c == 0)
                continue;
        }
        if (c != '.' && *p++ != '.')
            continue;
        c = *p++;
        if (is_ch(c, 'e')) {
            c = *p++;
            if (is_ch(c, 'n')) {
                if (!is_ch(*p++, 'd') || !is_ch(*p++, 'i') || !is_ch(*p++, 'f'))
                    continue;
                code = COND_ENDIF;
            } else if (is_ch(c, 'l')) {
                bool se = is_ch(p[0], 's') && is_ch(p[1], 'e');
                p += 2;
                if (!se)
                    continue;
                code = COND_ELSE;
            } else {
                continue;
            }
        } else if (is_ch(c, 'i')) {
            if (!is_ch(*p++, 'f'))
                continue;
            code = COND_IF;
        } else {
            continue;
        }
        c = *p++;
        if (c == ' ' || c == 0)
            return code;
    }
}

/* asm: skip_nested: to the matching .endif */
static void skip_nested(struct aspsx* a) {
    for (int code; (code = next_cond(a)) != COND_ENDIF;)
        if (code == COND_IF)
            skip_nested(a);
}

/* asm: dir_if: .if expression (false: skip to .else or .endif) */
static void dir_if(struct aspsx* a, struct cursor* k) {
    k->p--;
    skip_blanks(a, k);
    a->cond_depth++;
    a->cond_file = a->file_no;
    a->cond_line = a->line_no;
    uint32_t v = eval_const(a, k);
    end_statement(a, k);
    if (v)
        return;
    a->cond_file = a->file_no; /* asm: skip_block */
    a->cond_line = a->line_no;
    int code;
    while ((code = next_cond(a)) == COND_IF)
        skip_nested(a);
    if (code == COND_ENDIF)
        a->cond_depth--;
}

/* asm: dir_els / dir_endi: .else (skip to .endif) and .endif */
static void dir_else_endif(struct aspsx* a, struct cursor* k, bool is_else) {
    end_operand(a, k);
    if (a->cond_depth == 0)
        asm_error(a, M_NO_CORRESPONDING_IF);
    if (is_else)
        skip_nested(a);
    a->cond_depth--;
}

/* asm: dir_equ: .equ name, constant */
static void dir_equ(struct aspsx* a, struct cursor* k) {
    skip_blanks(a, k);
    struct symbol* s = sym_operand(a, k);
    if (s->flags & 0x103F) {
        a->err_arg[0].sym = s;
        asm_error(a, M_LABEL_N_MULTIPLY_DEFINED);
    }
    if (k->c != ',')
        asm_error(a, M_EXPECTED_COMMA_AFTER_OPE);
    next(k);
    uint32_t v = eval_const(a, k);
    end_statement(a, k);
    s->value = v;
    s->flags |= 0x21;
}

/* asm: dir_fill: .fill n: n zero bytes (over 256: an E8h fill record) */
static void dir_fill(struct aspsx* a, struct cursor* k) {
    skip_blanks(a, k);
    uint32_t n = eval_const(a, k);
    end_statement(a, k);
    a->sect_pc += n;
    if (n <= 0x100) {
        memset(a->code + a->code_ptr, 0, n);
        a->code_ptr += n;
        return;
    }
    memset(a->vs + a->vs_ptr, 0, 5); /* the fill value: constant 0 */
    tmp_put_expr(a, 0xE8, a->vs_ptr + 5);
    for (int i = 0; i < 4; i++)
        a->tmp[a->tmp_ptr++] = (uint8_t)(n >> (8 * i));
}

/* asm: dir_sta (2.21), dir_stabs (2.34): only the g++ constructor tables:
 * .stabs "___CTOR_LIST__",n,n,n,expr (or ___DTOR_LIST__) adds a word to
 * .ctors (.dtors); anything else is not recognised */
static void dir_stabs(struct aspsx* a, struct cursor* k) {
    skip_blanks(a, k);
    if (k->c != '"' || !take2(k, "__") || !take(k, '_'))
        op_unknown(a);
    struct symbol* back = a->sect_sym[a->cur_sect];
    next(k);
    if (k->c == 'C')
        set_section(a, a->sect_ctors);
    else if (k->c == 'D')
        set_section(a, a->sect_dtors);
    else
        op_unknown(a);
    if (strncmp(k->p, "TOR_LIST__\"", 11) != 0)
        op_unknown(a);
    k->p += 11;
    for (int commas = 0; commas < 4;) {
        next(k);
        if (k->c == 0)
            op_unknown(a);
        if (k->c == ',')
            commas++;
    }
    next(k);
    a->vs_ptr = 0;
    eval_expr(a, k);
    end_statement(a, k);
    tmp_put_expr(a, 0x10, a->vs_ptr);
    a->code_ptr += 4;
    a->sect_pc += 4;
    set_section(a, back);
}

/* asm: dir_org (2.56): .org address[, fill]: pad up to the address with
 * the fill byte (over 256 bytes: an E8h fill record); never backwards */
static void dir_org(struct aspsx* a, struct cursor* k) {
    skip_blanks(a, k);
    uint32_t target = eval_const(a, k);
    uint32_t fill = 0;
    a->expr_value = 0;
    if (k->c == ',') {
        next(k);
        fill = eval_const(a, k);
    }
    end_statement(a, k);
    int32_t n = (int32_t)(target - a->sect_pc);
    if (n <= 0)
        return;
    a->sect_pc += (uint32_t)n;
    if (n <= 0x100) {
        memset(a->code + a->code_ptr, (uint8_t)fill, (size_t)n);
        a->code_ptr += (size_t)n;
        return;
    }
    size_t e = a->vs_ptr; /* the fill value as a constant */
    for (int i = 0; i < 4; i++)
        a->vs[e + i] = (uint8_t)(fill >> (8 * i));
    a->vs[e + 4] = 0;
    tmp_put_expr(a, 0xE8, e + 5);
    for (int i = 0; i < 4; i++)
        a->tmp[a->tmp_ptr++] = (uint8_t)((uint32_t)n >> (8 * i));
}

/* asm: dir_sec: .section name (a new name makes a new section; nothing
 * after the name is checked) */
static void dir_section(struct aspsx* a, struct cursor* k) {
    if (!take2(k, "ti") || !take2(k, "on"))
        op_unknown(a);
    if (!a->v->cond_asm) { /* 2.08: jumps into asm_line's dispatch */
        statement(a, k->p);
        return;
    }
    skip_blanks(a, k);
    struct symbol* s = sym_operand(a, k);
    if (!(s->flags & SYM_SECTION)) {
        if (s->flags & 0x103F) {
            a->err_arg[0].sym = s;
            asm_error(a, M_LABEL_N_MULTIPLY_DEFINED);
        }
        if (a->sect_count >= MAX_SECTIONS)
            asm_fatal(a, M_ASSEMBLER_INTERNAL_ERROR2);
        a->sect_sym[a->sect_count] = s;
        s->value = a->sect_count;
        s->flags = SYM_SECTION;
        new_id(a, s);
        a->sect_count++;
    }
    set_section(a, s);
}

/* dispatch */

/* after ".cto" / ".dto": "rs" (2.21 - 2.79: "t", sic) */
static bool ctors_tail(const struct aspsx* a, struct cursor* k) {
    return a->v->ctors_rs ? take2(k, "rs") : take(k, 't');
}

static void section(struct aspsx* a, struct cursor* k, struct symbol* s) {
    end_operand(a, k);
    set_section(a, s);
}

/* asm: L015CC and dirtab: `k` is on the '.' */
void dir_dispatch(struct aspsx* a, struct cursor* k) {
    next(k);
    int first = k->c;
    if (first < 'a' || first > 'z')
        op_unknown(a);
    const char* w = k->p; /* the next two characters */
    k->p += 2;
#define IS(s) (w[0] == (s)[0] && w[1] == (s)[1])
    switch (first) {
    case 'a':
        if (IS("li")) {
            if (take2(k, "gn")) {
                dir_align(a, k);
                return;
            }
        } else if (IS("sc")) {
            if (take(k, 'i')) {
                next(k);
                if (k->c == 'z') {
                    dir_ascii(a, k, true);
                    return;
                }
                if (k->c == 'i') {
                    dir_ascii(a, k, false);
                    return;
                }
            }
        }
        break;
    case 'b':
        if (IS("eg")) {
            if (take2(k, "in")) {
                dir_block(a, k, true);
                return;
            }
        } else if (IS("en")) {
            if (take(k, 'd')) {
                dir_block(a, k, false);
                return;
            }
        } else if (IS("yt")) {
            if (take(k, 'e')) {
                dir_data(a, k, 1);
                return;
            }
        } else if (a->v->dirs_256 && IS("ss")) {
            {
                section(a, k, a->sect_bss);
                return;
            }
        }
        break;
    case 'c':
        if (IS("om") && take(k, 'm')) {
            dir_comm(a, k);
            return;
        }
        if (a->v->ctors && IS("to") && ctors_tail(a, k)) {
            section(a, k, a->sect_ctors);
            return;
        }
        break;
    case 'd':
        if (a->v->ctors && IS("to")) {
            if (ctors_tail(a, k)) {
                section(a, k, a->sect_dtors);
                return;
            }
        } else if (a->v->dword && IS("wo")) {
            if (take2(k, "rd")) {
                dir_dword(a, k);
                return;
            }
        } else if (IS("at")) {
            if (take(k, 'a')) {
                section(a, k, a->sect_data);
                return;
            }
        } else if (IS("ef")) {
            {
                dir_def(a, k);
                return;
            }
        } else if (IS("im")) {
            {
                dir_dim(a, k);
                return;
            }
        } else if (IS("ou")) {
            if (take2(k, "bl") && take(k, 'e')) {
                dir_float(a, k, true);
                return;
            }
        }
        break;
    case 'e':
        if (IS("nd")) {
            next(k);
            if (k->c == 'e') {
                if (take(k, 'f')) {
                    dir_endef(a, k);
                    return;
                }
                break;
            }
            if (a->v->cond_asm && k->c == 'i') { /* .endif */
                if (take(k, 'f')) {
                    dir_else_endif(a, k, false);
                    return;
                }
                break;
            }
            if (a->v->cond_asm && k->c == 0) /* .end alone: nothing */
                return;
            k->p--;
            {
                dir_ent(a, k, false);
                return;
            }
        } else if (a->v->cond_asm && IS("qu")) {
            {
                dir_equ(a, k);
                return;
            }
        } else if (a->v->cond_asm && IS("ls")) {
            if (take(k, 'e')) {
                dir_else_endif(a, k, true);
                return;
            }
        } else if (IS("nt")) {
            {
                dir_ent(a, k, true);
                return;
            }
        } else if (IS("xt")) {
            if (take2(k, "er") && take(k, 'n')) {
                dir_extern(a, k);
                return;
            }
        } else if (IS("ve")) {
            if (take(k, 'n')) {
                dir_even(a, k);
                return;
            }
        }
        break;
    case 'f':
        if (IS("il")) {
            next(k);
            if (k->c == 'l' && a->v->cond_asm) {
                dir_fill(a, k);
                return;
            }
            if (k->c == 'e') {
                dir_file(a, k);
                return;
            }
        } else if (IS("lo")) { /* 1.x .floble, 2.x .float */
            if (a->v->libc_floats ? take2(k, "at")
                                  : take2(k, "bl") && take(k, 'e')) {
                dir_float(a, k, false);
                return;
            }
        } else if (IS("ma")) {
            if (take2(k, "sk")) {
                if (a->v->fmask) {
                    dir_mask(a, k, FN_FMASK);
                    return;
                }
                skip_blanks(a, k); /* 2.21 / 2.34: ignored */
                return;
            }
        } else if (IS("ra")) {
            if (take2(k, "me")) {
                dir_frame(a, k);
                return;
            }
        }
        break;
    case 'g':
        if (IS("lo") && take(k, 'b')) {
            next(k);
            if (k->c == 'l' || (k->c == 'a' && take(k, 'l'))) {
                dir_globl(a, k);
                return;
            }
        }
        break;
    case 'h':
        if (IS("al")) {
            if (take(k, 'f')) {
                dir_data(a, k, 2);
                return;
            }
        } else if (IS("wo")) {
            if (take2(k, "rd")) {
                dir_data(a, k, 2);
                return;
            }
        }
        break;
    case 'i':
        if (IS("nc")) {
            if (take2(k, "lu") && take2(k, "de")) {
                dir_include(a, k);
                return;
            }
        } else if (a->v->cond_asm && w[0] == 'f') {
            {
                dir_if(a, k);
                return;
            }
        }
        break;
    case 'l':
        if (IS("co")) {
            if (take2(k, "mm")) {
                dir_lcomm(a, k);
                return;
            }
        } else if (IS("oc")) {
            {
                dir_loc(a, k);
                return;
            }
        } else if (IS("on")) {
            if (take(k, 'g')) {
                dir_data(a, k, 4);
                return;
            }
        } else if (IS("in")) {
            if (take(k, 'e')) {
                dir_line(a, k);
                return;
            }
        } else if (w[0] == 'n') {
            {
                dir_ln(a, k);
                return;
            }
        }
        break;
    case 'm':
        if (IS("as") && take(k, 'k')) {
            dir_mask(a, k, FN_MASK);
            return;
        }
        break;
    case 'o':
        if (a->v->dirs_256 && IS("rg")) {
            dir_org(a, k);
            return;
        }
        break;
    case 'r':
        if (IS("da") && take2(k, "ta")) {
            section(a, k, a->sect_rdata);
            return;
        }
        break;
    case 's':
        if (IS("et")) {
            {
                dir_set(a, k);
                return;
            }
        } else if (IS("da")) {
            if (take2(k, "ta")) {
                section(a, k, a->sect_sdata);
                return;
            }
        } else if (IS("cl")) {
            def_const(a, k, DF_SCL, 1);
            return;
        } else if (IS("iz")) {
            if (take(k, 'e')) {
                def_const(a, k, DF_SIZE, 2);
                return;
            }
        } else if (IS("pa")) {
            if (take2(k, "ce")) {
                dir_space(a, k);
                return;
            }
        } else if (IS("ho")) {
            if (take2(k, "rt")) {
                dir_data(a, k, 2);
                return;
            }
        } else if (a->v->ctors && IS("ta")) {
            if (take2(k, "bs")) {
                dir_stabs(a, k);
                return;
            } /* 2.34: .stabn / .stabd not recognised */
        } else if (a->v->dirs_2x && IS("ec")) {
            {
                dir_section(a, k);
                return;
            }
        } else if (a->v->dirs_2x && IS("ki")) {
            if (take(k, 'p')) {
                dir_space(a, k);
                return;
            } /* .skip: as .space */
        }
        break;
    case 't':
        if (IS("ex")) {
            if (take(k, 't')) {
                section(a, k, a->sect_text);
                return;
            }
        } else if (IS("ag")) {
            {
                dir_tag(a, k);
                return;
            }
        } else if (IS("yp")) {
            if (take(k, 'e')) {
                def_const(a, k, DF_TYPE, 1);
                return;
            }
        } else if (a->v->dirs_2x && IS("it")) {
            if (take2(k, "le"))
                return; /* .title: the rest is ignored */
        }
        break;
    case 'v':
        if (IS("al")) {
            dir_val(a, k);
            return;
        }
        break;
    case 'w':
        if (IS("or") && take(k, 'd')) {
            dir_data(a, k, 4);
            return;
        }
        break;
    }
#undef IS
    op_unknown(a);
}
