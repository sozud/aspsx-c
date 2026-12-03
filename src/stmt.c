/* Statements (asm: asm_line). */
#include <string.h>

#include "aspsx.h"

/* asm: op_unknown */
static _Noreturn void op_unknown(struct aspsx* a) {
    asm_error(a, M_OP_CODE_NOT_RECOGNISED);
}

/* asm: asm_line from L0152A: "label = expression": a constant, or a
 * register name */
static void assign(struct aspsx* a, struct cursor* k) {
    skip_blanks(a, k);
    a->vs_ptr = 0;
    eval(a, k);
    if ((uint8_t)k->p[-1] != 0)
        asm_error(a, M_UNEXPECTED_CHARACTERS_AT);
    if (a->label_state == 0)
        asm_error(a, M_STATEMENT_MUST_HAVE_A);
    if (a->label_state != 1) {
        a->err_arg[0].sym = a->label_sym;
        asm_error(a, M_LABEL_N_MULTIPLY_DEFINED);
    }
    struct symbol* s = a->label_sym;
    const uint8_t* top = a->vs + a->di;
    if (top[-1] == 0xFF) {
        s->flags = SYM_REGISTER;
        s->value = (s->value & 0xFFFF0000) | (uint16_t)(top[-3] | top[-2] << 8);
        return;
    }
    if (top[-1] != 0)
        asm_error(a, M_EXPRESSION_MUST_EVALUATE);
    s->flags = (uint16_t)((s->flags & 0xEFC0) | 0x21);
    s->value = (uint32_t)(top[-5] | top[-4] << 8 | top[-3] << 16 |
                          (uint32_t)top[-2] << 24);
}

/* `p`: first character after the label (asm: L01615 (2.08)) */
void statement(struct aspsx* a, const char* p) {
    int c = (uint8_t)*p;

    a->sect_mark = a->sect_pc;
    if (c == 0)
        return;
    if (c >= 'a' && c <= 'z') {
        struct cursor k = {p + 1, c};
        op_dispatch(a, &k);
        return;
    }
    if (c == '.') {
        struct cursor k = {p + 1, c};
        dir_dispatch(a, &k);
        return;
    }
    if (c == '=') {
        struct cursor k = {p + 1, c};
        assign(a, &k);
        return;
    }
    op_unknown(a);
}

static void define_label(struct aspsx* a, struct symbol* s) {
    a->label_sym = s;
    if (s->flags & 0x103F) {
        a->label_state = 2;
    } else {
        a->label_state = 1;
        s->flags |= SYM_LABEL;
        s->gas_mark = a->gas.ntext;
        s->value = (uint32_t)a->cur_sect << 24 | (a->sect_pc & 0xFFFFFF);
    }
}

/* a local label n: is the symbol "$_n<count>" (2.56: "$_n_<count>") */
static struct symbol* local_label(struct aspsx* a, unsigned num) {
    char name[32];
    unsigned count = ++a->local_count[num];
    if (a->v->local_99)
        snprintf(name, sizeof name, "$_%u_%u:", num, count);
    else
        snprintf(name, sizeof name, "$_%u%u:", num, count);
    const char* q = name;
    return sym_find_add(a, &q);
}

/* asm: asm_line (2.08 1519, 2.21 1665): labels may be indented but need a
 * colon; 2.21 makes the keyword lower case in place (dots skipped) */
static void asm_line_2x(struct aspsx* a) {
    char *p = a->line_buf, *start;

    while (*p == ' ')
        p++;
    start = p;
    int c = (uint8_t)*p;
    if (is_sym_start(c) || is_digit(c)) {
        char* q = p + 1;
        while (is_sym_char((uint8_t)*q))
            q++;
        if (*q == ':') {
            struct symbol* s;
            if (is_digit(c)) {
                unsigned num = (unsigned)(c - '0');
                if (a->v->local_99 && is_digit((uint8_t)p[1]) && p[2] == ':')
                    num = num * 10 +
                          (unsigned)(*++p - '0'); /* 2.56: two digits */
                else if (p[1] != ':')
                    asm_error(a, M_ILLEGAL_LABEL);
                s = local_label(a, num);
                p++;
            } else {
                const char* r = p;
                if (c == '_')
                    a->underscore_code = a->code_ptr; /* asm: D_0A6B8 */
                s = sym_find_add(a, &r);
                p += r - p;
            }
            define_label(a, s);
            p++; /* the colon */
            if (*p == ' ')
                p++;
            start = p;
        }
    }
    /* bytes above 'z' are "lowered" (+20h) too */
    if (a->v->lower_keywords)
        for (uint8_t* q = (uint8_t*)start;
             *q == '.' || (*q >= 'A' && !(*q > 'Z' && *q < 'a')); q++)
            if (*q != '.' && !(*q >= 'a' && *q <= 'z'))
                *q = (uint8_t)(*q + 0x20);
    statement(a, start);
}

/* asm: asm_line (1.05 1428) */
void asm_line(struct aspsx* a) {
    const char* p = a->line_buf;
    int c;

    if (a->code_ptr >= a->v->spill_at || a->tmp_ptr >= a->v->spill_at)
        spill_buffers(a);
    a->label_state = 0;
    if (a->v->indented_labels) {
        asm_line_2x(a);
        return;
    }

    c = (uint8_t)*p;
    if (c != ' ') {
        struct symbol* s;
        if (is_sym_start(c)) {
            s = sym_find_add(a, &p);
        } else if (is_digit(c) && p[1] == ':') {
            s = local_label(a, (unsigned)(c - '0'));
            p++;
        } else {
            asm_error(a, M_ILLEGAL_LABEL);
        }
        define_label(a, s);
        c = (uint8_t)*p;
        if (c == ':') {
            p++;
            c = (uint8_t)*p;
        }
        if (c != ' ') {
            statement(a, p);
            return;
        }
    }
    statement(a, p + 1);
}
