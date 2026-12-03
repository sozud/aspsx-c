/*
 * Expressions in pass 1 (asm: eval ... eval_atom, vs_binop).
 *
 * The value stack is a byte stream of tokens, kept exactly as the original
 * lays it out, because its folding rules look at raw bytes at fixed offsets
 * from the top (and can see bytes of unrelated earlier tokens, or stale bytes
 * of earlier statements: the buffer is never cleared):
 *
 *   constant   value32 0          (5 bytes)
 *   symbol     id16 2             (3 bytes, id = heap address)
 *   section    number16 4         (3 bytes)
 *   register   number16 FFh       (3 bytes)
 *   operator   code               (1 byte: 2Ch + ... 3Eh, 4Ah)
 *   %hi / %lo  1Ah / 1Ch          (1 byte after its operand; 2.67)
 *
 * A label of a known section is "offset, section, +". The last byte of the
 * stream is the type of the top entry.
 */
#include <string.h>

#include "aspsx.h"

enum {
    OP_ADD = 0x2C,
    OP_SUB = 0x2E,
    OP_MUL = 0x30,
    OP_DIV = 0x32,
    OP_AND = 0x34,
    OP_OR = 0x36,
    OP_XOR = 0x38,
    OP_SHL = 0x3A,
    OP_SHR = 0x3C,
    OP_MOD = 0x3E,
    OP_SCALE = 0x4A,
    OP_HI = 0x1A, /* 2.67: %hi / %lo markers */
    OP_LO = 0x1C,
    T_CONST = 0,
    T_SYMBOL = 2,
    T_SECTION = 4,
    T_REG = 0xFF,
};

static uint16_t rd16(const uint8_t* b) { return (uint16_t)(b[0] | b[1] << 8); }
static uint32_t rd32(const uint8_t* b) {
    return rd16(b) | (uint32_t)rd16(b + 2) << 16;
}
static void wr16(uint8_t* b, uint16_t v) {
    b[0] = (uint8_t)v;
    b[1] = (uint8_t)(v >> 8);
}
static void wr32(uint8_t* b, uint32_t v) {
    wr16(b, (uint16_t)v);
    wr16(b + 2, (uint16_t)(v >> 16));
}

static void next(struct cursor* k) { k->c = (uint8_t)*k->p++; }

/* asm: vs_push_const */
static void push_const(struct aspsx* a, uint32_t v) {
    wr32(a->vs + a->di, v);
    a->vs[a->di + 4] = T_CONST;
    a->di += 5;
}

static void push3(struct aspsx* a, uint16_t v, uint8_t type) {
    wr16(a->vs + a->di, v);
    a->vs[a->di + 2] = type;
    a->di += 3;
}

/* "offset, section, +": a label (or the location counter) */
static void push_location(struct aspsx* a, uint32_t offset, unsigned sect) {
    push_const(a, offset);
    push3(a, (uint16_t)sect, T_SECTION);
    a->vs[a->di++] = OP_ADD;
}

/* asm: sdiv32 (2.x): idiv. 80000000h / -1 faults the original (no result
 * to match). */
static uint32_t idiv32(uint32_t n, uint32_t d, uint32_t* rem) {
    if (n == 0x80000000u && d == 0xFFFFFFFFu) {
        *rem = 0;
        return n;
    }
    *rem = (uint32_t)((int32_t)n % (int32_t)d);
    return (uint32_t)((int32_t)n / (int32_t)d);
}

/* asm: arith_op for constants: left in arg, right in acc */
uint32_t arith(struct aspsx* a, uint8_t op, uint32_t left, uint32_t right) {
    uint32_t r;

    switch (op) {
    case OP_ADD:
        return left + right;
    case OP_SUB:
        return left - right;
    case OP_MUL:
        return left * right;
    case OP_DIV:
        if (right == 0) {
            report_error(a, M_DIVISION_BY_ZERO);
            return 0;
        }
        return (a->v->idiv ? idiv32 : sdiv32)(left, right, &r);
    case OP_MOD:
        if (right == 0) {
            report_error(a, M_REMAINDER_BY_ZERO);
            return 0;
        }
        (a->v->idiv ? idiv32 : sdiv32)(left, right, &r);
        return r;
    case OP_AND:
        return left & right;
    case OP_OR:
        return left | right;
    case OP_XOR:
        return left ^ right;
    case OP_SHL:
        return (right & 0xFFFF) >= 32 ? 0 : left << (right & 0xFFFF);
    case OP_SHR:
        return (right & 0xFFFF) >= 32 ? 0 : left >> (right & 0xFFFF);
    case OP_SCALE: { /* exact arithmetic shift right */
        unsigned n = right & 0xFFFF;
        for (unsigned k = 0; k < n; k++) {
            if (left & 1) {
                report_error(a, M_OPERAND_DESTINATION_NOT_);
                return 0;
            }
            left = (uint32_t)((int32_t)left >> 1);
        }
        return left;
    }
    }
    asm_fatal(a, M_ASSEMBLER_INTERNAL_ERROR); /* asm: err_internal */
}

/* asm: vs_check_reg: the byte below the top is tested for a register (it is
 * the operator just stored, so this never fires as the original uses it) */
static void check_reg_operand(struct aspsx* a) {
    if (a->vs[(ptrdiff_t)a->di - 1] == T_REG)
        asm_error(a, M_ILLEGAL_USE_OF_REGISTER);
}

/* asm: vs_binop: fold two constants, or keep the operator for pass 2; a
 * few patterns of label arithmetic fold too. */
void vs_binop(struct aspsx* a, uint8_t op) {
    uint8_t* v = a->vs;
    size_t di = a->di;

    if (a->v->counter_ids &&
        v[di - 1] == T_REG) /* 2.x: a register on the right */
        asm_error(a, M_ILLEGAL_USE_OF_REGISTER);

    if (v[di - 1] == T_CONST && v[di - 6] == T_CONST) {
        di -= 5;
        wr32(v + di - 5, arith(a, op, rd32(v + di - 5), rd32(v + di)));
        a->di = di;
        return;
    }
    v[di++] = op;
    a->di = di;
    if (op == OP_SUB) {
        if (v[di - 2] == OP_ADD) {
            /* label - label in the same section: their offsets */
            if (v[di - 3] == T_SECTION && v[di - 6] == T_CONST &&
                v[di - 0xB] == OP_ADD && v[di - 0xC] == T_SECTION &&
                v[di - 0xF] == T_CONST &&
                rd16(v + di - 5) == rd16(v + di - 0xE)) {
                wr32(v + di - 0x13, rd32(v + di - 0x13) - rd32(v + di - 0xA));
                a->di = di - 0xE;
                return;
            }
        } else if (v[di - 2] == T_CONST && v[di - 7] == OP_ADD &&
                   v[di - 8] == T_SECTION && v[di - 0xB] == T_CONST) {
            /* label - constant */
            wr32(v + di - 0xF, rd32(v + di - 0xF) - rd32(v + di - 6));
            a->di = di - 6;
            return;
        }
    } else if (op == OP_ADD && v[di - 2] == T_CONST && v[di - 7] == OP_ADD &&
               v[di - 8] == T_SECTION && v[di - 0xB] == T_CONST) {
        /* label + constant */
        wr32(v + di - 0xF, rd32(v + di - 0xF) + rd32(v + di - 6));
        a->di = di - 6;
        return;
    }
    check_reg_operand(a);
}

/* asm: eval_atom from L04997 */
static void push_symbol(struct aspsx* a, struct symbol* s) {
    uint16_t f = s->flags;

    if (f & SYM_REGISTER)
        push3(a, (uint16_t)s->value, T_REG);
    else if (!(f & 0x103F))
        push3(a, s->seg, T_SYMBOL);
    else if (f & 0x0005)
        push_const(a, s->value);
    else if ((f & SYM_LABEL) && !(f & SYM_XREF))
        push_location(a, s->value & 0xFFFFFF, s->value >> 24);
    else
        push3(a, s->seg, T_SYMBOL);
}

static void eval_sum(struct aspsx* a, struct cursor* k);

/* The carry vs_binop leaves after ~ / - (left: a constant): the borrow of
 * a folded 0 - x; unfolded, 1.x always (vs_check_reg's cmp), 2.x from the
 * last label-arithmetic test that failed. */
static bool unary_carry(struct aspsx* a, uint8_t op) {
    const uint8_t* v = a->vs;
    size_t di = a->di;

    if (v[di - 1] == T_CONST)
        return op == OP_SUB && rd32(v + di - 5) != 0;
    if (!a->v->counter_ids)
        return true;
    if (op != OP_SUB || v[di - 1] != OP_ADD)
        return false;
    if (v[di - 2] != T_SECTION)
        return v[di - 2] < T_SECTION;
    return v[di - 5] == T_CONST && v[di - 0xA] < OP_ADD;
}

/* asm: eval_paren */
static void eval_paren(struct aspsx* a, struct cursor* k) {
    next(k);
    eval_sum(a, k);
    if (k->c != ')')
        asm_error(a, M_MISSING_CLOSING_BRACKET_);
    next(k);
}

/* asm: eval_hilo: %hi(expr) / %lo(expr): the expression, then the marker
 * OP_HI / OP_LO on top */
static bool eval_hilo(struct aspsx* a, struct cursor* k) {
    uint8_t op;
    if (k->p[0] == 'h' && k->p[1] == 'i')
        op = OP_HI;
    else if (k->p[0] == 'l' && k->p[1] == 'o')
        op = OP_LO;
    else
        asm_error(a, M_SYNTAX_ERROR_IN_EXPRESSI);
    k->p += 2;
    do
        next(k);
    while (k->c == ' ');
    if (k->c != '(')
        asm_error(a, M_SYNTAX_ERROR_IN_EXPRESSI);
    eval_paren(a, k);
    a->vs[a->di++] = op;
    return false;
}

/* asm: eval_atom (1.05 4935). Returns the carry flag (see eval_factor). */
static bool eval_atom(struct aspsx* a, struct cursor* k) {
    if (a->vs[(ptrdiff_t)a->di - 1] == T_REG && a->di != a->vs_ptr)
        asm_error(a, M_ILLEGAL_USE_OF_REGISTER);
    bool cf;

    for (;;) {
        int c = k->c;

        if (is_sym_start(c)) {
            if (c == '.' && !is_sym_char(*k->p)) { /* the location counter */
                k->p++;
                push_location(a, a->sect_mark, a->cur_sect);
                k->c = (uint8_t)k->p[-1];
                return false;
            }
            const char* q = k->p - 1;
            struct symbol* s = sym_find_add(a, &q);
            k->p = q;
            next(k);
            push_symbol(a, s);
            return false;
        }
        if (is_digit(c)) {
            if (!a->v->local_99 &&
                (*k->p == 'f' || *k->p == 'b')) { /* local label 1f / 1b */
                char name[16];
                unsigned n = a->local_count[c - '0'] + (*k->p == 'f');
                k->p++;
                snprintf(name, sizeof name, "$_%c%u", c, n);
                const char* q = name;
                struct symbol* s = sym_find_add(a, &q);
                next(k);
                push_symbol(a, s);
                return false;
            }
            uint32_t v = 0;
            if (c != '0') {
                v = parse_decimal(c - '0', &k->p);
            } else if (*k->p == 'b' || *k->p == 'B') {
                k->p++;
                for (unsigned d; (d = (uint8_t)*k->p++ - '0') <= 1;)
                    v = v << 1 | d;
            } else if (*k->p == 'x' || *k->p == 'X') {
                k->p++;
                for (int d;;) {
                    int ch = (uint8_t)*k->p++;
                    if (ch >= '0' && ch <= '9')
                        d = ch - '0';
                    else if (ch >= 'A' && ch <= 'F')
                        d = ch - 'A' + 10;
                    else if (ch >= 'a' && ch <= 'f')
                        d = ch - 'a' + 10;
                    else
                        break;
                    v = v << 4 | (uint32_t)d;
                }
            } else {
                for (unsigned d; (d = (uint8_t)*k->p++ - '0') <= 7;)
                    v = v << 3 | d;
            }
            k->c = (uint8_t)k->p[-1];
            /* 2.56: the number is read first; up to 99 followed by f / b
             * names a local label (so 0b1 is binary, and 0b1f is 1f) */
            if (a->v->local_99 && v <= 99 && (k->c == 'f' || k->c == 'b')) {
                char name[32];
                snprintf(name, sizeof name, "$_%u_%u", (unsigned)v,
                         a->local_count[v] + (k->c == 'f'));
                const char* q = name;
                struct symbol* s = sym_find_add(a, &q);
                next(k);
                push_symbol(a, s);
                return false;
            }
            push_const(a, v);
            return false;
        }
        switch (c) {
        case '~':
            push_const(a, 0xFFFFFFFF);
            next(k);
            eval_atom(a, k);
            cf = unary_carry(a, OP_XOR);
            vs_binop(a, OP_XOR);
            return cf;
        case '-':
            push_const(a, 0);
            next(k);
            eval_atom(a, k);
            cf = unary_carry(a, OP_SUB);
            vs_binop(a, OP_SUB);
            return cf;
        case '(':
            eval_paren(a, k);
            return false;
        case '%': /* asm: eval_hilo */
            if (!a->v->hilo)
                asm_error(a, M_SYNTAX_ERROR_IN_EXPRESSI);
            return eval_hilo(a, k);
        case '\'': { /* 'c, with escapes; no closing quote */
            next(k);
            if (k->c == 0)
                asm_error(a, M_UNEXPECTED_END_OF_LINE);
            int v = k->c;
            if (v == '\\') {
                next(k);
                v = escape_char(k->c, &k->p, a->v->octal3);
            }
            push_const(a, (uint8_t)v);
            next(k);
            return false;
        }
        case ' ':
            next(k);
            continue;
        default:
            asm_error(a, M_SYNTAX_ERROR_IN_EXPRESSI);
        }
    }
}

/* asm: eval_factor: blanks after the atom are skipped only with the carry
 * clear */
static void eval_factor(struct aspsx* a, struct cursor* k) {
    if (eval_atom(a, k))
        return;
    while (k->c == ' ')
        next(k);
}

/* asm: eval_product: * / % << >> (a single < or > shifts too) */
static void eval_product(struct aspsx* a, struct cursor* k) {
    eval_factor(a, k);
    if (a->vs[(ptrdiff_t)a->di - 1] == T_REG)
        return;
    for (;;) {
        uint8_t op;
        switch (k->c) {
        case '*':
            op = OP_MUL;
            break;
        case '/':
            op = OP_DIV;
            break;
        case '%':
            op = OP_MOD;
            break;
        case '<':
            if (*k->p == '<')
                k->p++;
            op = OP_SHL;
            break;
        case '>':
            if (*k->p == '>')
                k->p++;
            op = OP_SHR;
            break;
        default:
            return;
        }
        next(k);
        eval_factor(a, k);
        vs_binop(a, op);
    }
}

/* asm: eval_bits: & | ^ ("!" is rejected) */
static void eval_bits(struct aspsx* a, struct cursor* k) {
    eval_product(a, k);
    if (a->vs[(ptrdiff_t)a->di - 1] == T_REG)
        return;
    for (;;) {
        uint8_t op;
        switch (k->c) {
        case '&':
            op = OP_AND;
            break;
        case '!':
            asm_error(a, M_OPERATOR_NOT_IMPLEMENTED);
        case '|':
            op = OP_OR;
            break;
        case '^':
            op = OP_XOR;
            break;
        default:
            return;
        }
        next(k);
        eval_product(a, k);
        vs_binop(a, op);
    }
}

/* asm: eval_sum */
static void eval_sum(struct aspsx* a, struct cursor* k) {
    eval_bits(a, k);
    if (a->vs[(ptrdiff_t)a->di - 1] == T_REG)
        return;
    for (;;) {
        uint8_t op;
        if (k->c == '+')
            op = OP_ADD;
        else if (k->c == '-')
            op = OP_SUB;
        else
            return;
        next(k);
        eval_bits(a, k);
        vs_binop(a, op);
    }
}

/* asm: eval. Sets expr_known / expr_value for a constant. */
void eval(struct aspsx* a, struct cursor* k) {
    a->di = a->vs_ptr;
    eval_sum(a, k);
    a->vs_ptr = a->di;
    if (a->vs[(ptrdiff_t)a->di - 1] == T_CONST) {
        a->expr_known = true;
        a->expr_value = rd32(a->vs + a->di - 5);
    } else {
        a->expr_known = false;
        a->expr_value = 0;
    }
}

/* asm: eval_expr */
void eval_expr(struct aspsx* a, struct cursor* k) {
    eval(a, k);
    if (a->vs[(ptrdiff_t)a->di - 1] == T_REG)
        asm_error(a, M_ILLEGAL_USE_OF_REGISTER);
}

/* asm: vs_new_slot */

void vs_new_slot(struct aspsx* a) {
    a->di = a->vs_ptr + 10;
    memset(a->vs + a->di, 0, 5);
    a->di += 5;
    a->vs_ptr = a->di;
}
