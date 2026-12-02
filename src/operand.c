/* Operands and the instruction emitters. */
#include <string.h>

#include "aspsx.h"

static void next(struct cursor* k) { k->c = (uint8_t)*k->p++; }

/* asm: emit_long (1.05 39DB) */
void emit_long(struct aspsx* a, uint32_t w) {
    a->load_reg = 0;
    if (a->hilo_wait) /* 2.34: counts down the HI/LO window */
        a->hilo_wait--;
    if (a->cop2_wait) /* 2.56 */
        a->cop2_wait--;
    a->movable = false;
    for (int k = 0; k < 4; k++)
        a->code[a->code_ptr++] = (uint8_t)(w >> (8 * k));
    a->sect_pc += 4;
}

/* asm: emit_insn: in reorder mode a load (op-code 100xxx) records its
 * target for the load-delay check */
void emit_insn(struct aspsx* a, uint32_t w) {
    emit_long(a, w);
    if (a->opt_reorder && (w >> 16 & 0xE000) == 0x8000)
        a->load_reg = (uint8_t)(w >> 16 & 0x1F);
}

void emit_nop(struct aspsx* a) { emit_long(a, 0); }

/* asm: fill_delay: a nop in a branch delay slot in reorder mode; 2.34 in
 * noreorder mode marks the branch as one wait_hilo may move */
void fill_delay(struct aspsx* a) {
    if (a->opt_reorder) {
        emit_nop(a);
    } else if (a->v->hazards) {
        a->movable = true;
        a->move_rec = a->last_rec;
    }
}

/* asm: check_load_hazard (2.34): a nop if `reg` was loaded by the
 * previous instruction */
void load_hazard(struct aspsx* a, int reg) {
    if (a->v->hazards && (uint8_t)reg && (uint8_t)reg == a->load_reg)
        emit_nop(a);
}

/* asm: emit_hilo (2.34): mfhi / mflo open a two-instruction window in
 * which mult / div must not start */
void emit_hilo(struct aspsx* a, uint32_t w) {
    emit_long(a, w);
    if (a->v->hazards && a->cpu != 4650)
        a->hilo_wait = 2;
}

static void add32(uint8_t* p, uint32_t n) {
    uint32_t v =
        (uint32_t)(p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24) + n;
    for (int i = 0; i < 4; i++)
        p[i] = (uint8_t)(v >> (8 * i));
}

/* asm: wait_hilo (2.34): emit `w` (mult, div, mthi, mtlo) once the HI/LO
 * window has passed: nops, or, after a branch in noreorder mode, the
 * branch moves down a word with the nop before it (its record's code
 * offset and pc follow) */
void wait_hilo(struct aspsx* a, uint32_t w) {
    while (a->hilo_wait) {
        if (!a->movable) {
            emit_nop(a);
            continue;
        }
        memcpy(a->code + a->code_ptr, a->code + a->code_ptr - 4, 4);
        memset(a->code + a->code_ptr - 4, 0, 4);
        a->code_ptr += 4;
        a->sect_pc += 4;
        if (a->move_rec != NO_REC) {
            uint8_t* r = a->tmp + a->move_rec;
            uint16_t at = (uint16_t)(r[1] | r[2] << 8) + 4;
            r[1] = (uint8_t)at;
            r[2] = (uint8_t)(at >> 8);
            if (a->move_two && a->v->branch_record && r[3] == 0)
                add32(r + 4, (uint32_t)-1); /* 2.56: a folded displacement */
            else if (a->move_two) /* a branch: the pc in its tree too */
                add32(r + 15, 4);
        }
        a->hilo_wait--;
    }
    emit_long(a, w);
}

/* asm: check_reg: warn about $at while the assembler owns it; a nop when
 * the register was loaded by the previous instruction */
void check_reg(struct aspsx* a, unsigned reg) {
    if (a->nocheck) /* 2.21 / 2.34: a coprocessor register, lwl / lwr */
        return;
    if (a->v->cop_kinds && a->cop_kind[a->op_index & 3])
        return;
    if ((uint8_t)reg == 1 && a->at_avail)
        warn(a, M_USE_OF_AT_REGISTER, 0);
    if (a->v->hazards) /* 2.34: load_hazard in the handlers instead */
        return;
    if ((uint8_t)reg == a->load_reg && (uint8_t)reg != 0)
        emit_nop(a);
}

/* asm: align_long (the statement's label moves along) */
void align_long(struct aspsx* a) {
    unsigned n = (unsigned)-a->sect_pc & 3;

    if (n == 0)
        return;
    a->sect_pc += n;
    a->sect_mark = a->sect_pc;
    for (unsigned k = 0; k < n; k++)
        a->code[a->code_ptr++] = 0;
    if (a->label_state == 1)
        a->label_sym->value += n;
}

/* asm: skip_blanks */
void skip_blanks(struct aspsx* a, struct cursor* k) {
    next(k);
    if (k->c == 0)
        asm_error(a, M_UNEXPECTED_END_OF_LINE);
    if (k->c != ' ')
        asm_error(a, M_OP_CODE_NOT_RECOGNISED);
    do
        next(k);
    while (k->c == ' ');
}

/* asm: end_operand */
void end_operand(struct aspsx* a, struct cursor* k) {
    next(k);
    if (k->c != 0 && k->c != ' ')
        asm_error(a, M_OP_CODE_NOT_RECOGNISED);
}

/* asm: parse_reg */
static unsigned parse_reg(struct aspsx* a, struct cursor* k) {
    size_t save = a->vs_ptr;

    eval(a, k);
    if (a->vs[(ptrdiff_t)a->di - 1] != 0xFF)
        asm_error(a, M_ILLEGAL_REGISTER);
    a->vs_ptr = save;
    return (uint16_t)(a->vs[(ptrdiff_t)a->di - 3] |
                      a->vs[(ptrdiff_t)a->di - 2] << 8);
}

/* asm: parse_operand: register, (register), expression or
 * expression(register). *reg: the register or -1; returns the operand's
 * value-stack position (0: none). */
size_t parse_operand(struct aspsx* a, struct cursor* k, int* reg) {
    vs_new_slot(a);
    if (k->c == '(') {
        eval(a, k);
        if (a->vs[(ptrdiff_t)a->di - 1] == 0xFF) { /* (register) */
            *reg =
                a->vs[(ptrdiff_t)a->di - 3] | a->vs[(ptrdiff_t)a->di - 2] << 8;
            check_reg(a, (unsigned)*reg);
            a->di += 2;
            for (int i = 1; i <= 5; i++)
                a->vs[a->di - i] = 0; /* offset 0 */
            a->vs_ptr = a->di;
            return a->di;
        }
    } else {
        eval(a, k);
        if (a->vs[(ptrdiff_t)a->di - 1] == 0xFF) { /* register */
            *reg =
                a->vs[(ptrdiff_t)a->di - 3] | a->vs[(ptrdiff_t)a->di - 2] << 8;
            check_reg(a, (unsigned)*reg);
            return 0;
        }
    }
    if (k->c != '(') { /* expression */
        *reg = -1;
        return a->vs_ptr;
    }
    next(k); /* expression(register) */
    *reg = (int)parse_reg(a, k);
    check_reg(a, (unsigned)*reg);
    if (k->c != ')')
        asm_error(a, M_MISSING_OR_MISPLACED_IN);
    next(k);
    return a->vs_ptr;
}

/* asm: parse_operands. operands_N count the operands after the first. */

void parse_operands(struct aspsx* a, struct cursor* k) {
    next(k);
    if (k->c == 0)
        asm_error(a, M_UNEXPECTED_END_OF_LINE);
    if (k->c != ' ')
        asm_error(a, M_OP_CODE_NOT_RECOGNISED);
    next(k);
    for (int i = 0; i < 3; i++) {
        a->op_reg[i] = -1;
        a->op_expr[i] = 0;
    }
    if (!a->cop_kind_set) /* asm: parse_operands (2.56) */
        memset(a->cop_kind, 0, sizeof a->cop_kind);
    a->cop_kind_set = false;
    a->vs_ptr = 0;
    a->op_count = 1;
    a->op_index = 0;
    a->op_expr[0] = parse_operand(a, k, &a->op_reg[0]);
    a->nocheck = a->nocheck2;
    a->nocheck2 = false;
    if (k->c == ',') {
        next(k);
        a->op_count = 2;
        a->op_index = 1;
        a->op_expr[1] = parse_operand(a, k, &a->op_reg[1]);
        a->nocheck = false;
        if (k->c == ',') {
            next(k);
            a->op_count = 3;
            a->op_index = 2;
            a->op_expr[2] = parse_operand(a, k, &a->op_reg[2]);
        }
    }
    if ((uint8_t)k->p[-1] != 0)
        asm_error(a, M_UNEXPECTED_CHARACTERS_AT);
}

void operands_0(struct aspsx* a, struct cursor* k) {
    parse_operands(a, k);
    if (a->op_count > 1)
        asm_error(a, M_UNEXPECTED_CHARACTERS_AT);
}

void operands_1(struct aspsx* a, struct cursor* k) {
    parse_operands(a, k);
    if (a->op_count == 1)
        asm_error(a, M_UNEXPECTED_END_OF_LINE);
    if (a->op_count > 2)
        asm_error(a, M_UNEXPECTED_CHARACTERS_AT);
}

void operands_2up(struct aspsx* a, struct cursor* k) {
    parse_operands(a, k);
    if (a->op_count < 3)
        asm_error(a, M_UNEXPECTED_END_OF_LINE);
}

void operands_01(struct aspsx* a, struct cursor* k) {
    parse_operands(a, k);
    if (a->op_count > 2)
        asm_error(a, M_UNEXPECTED_CHARACTERS_AT);
}

void operands_1up(struct aspsx* a, struct cursor* k) {
    parse_operands(a, k);
    if (a->op_count == 1)
        asm_error(a, M_UNEXPECTED_END_OF_LINE);
}
