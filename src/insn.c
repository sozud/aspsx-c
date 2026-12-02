/*
 * Op-codes (asm: op_* handlers). The original matches keywords with a
 * tree of character compares per first letter, and each handler checks the
 * characters after its keyword in its own way (some insist on a blank, some
 * read on); those checks are kept per handler.
 *
 * A handler sets only the encoder parameters its paths use; the rest keep
 * their values from earlier statements.
 */
#include "aspsx.h"

static void next(struct cursor* k) { k->c = (uint8_t)*k->p++; }

static _Noreturn void op_unknown(struct aspsx* a) {
    asm_error(a, M_OP_CODE_NOT_RECOGNISED);
}

static _Noreturn void err_addressing(struct aspsx* a) {
    asm_error(a, M_ILLEGAL_ADDRESSING_MODE);
}

/* asm: err_bad_value */
static _Noreturn void err_bad_value(struct aspsx* a) {
    a->err_arg[0].v = a->expr_value;
    asm_error(a, M_ILLEGAL_VALUE_L);
}

/* asm: warn_macro_disabled, warn_multi_word. nomacro: an error (2.56: a
 * warning); 2.56 also warns for an expansion in a delay slot. */
static void macro_check(struct aspsx* a) {
    if (!a->opt_macro) {
        if (!a->v->macro_warns)
            asm_error(a, M_MACRO_EXPANSION_IS_DISAB);
        warn(a, M_MACRO_EXPANSION_IS_DISAB, 0);
    }
    if (a->v->macro_warns && a->movable)
        warn(a, M_MULTI_WORD_INSTRUCTION, 0);
}

static void need_macro(struct aspsx* a) {
    if (!a->at_avail)
        asm_error(a, M_ASSEMBLER_DOES_NOT_HAVE);
    macro_check(a);
}

/* a branch or jump word (2.56, asm check_not_in_delay: not in a delay
 * slot) */
static void emit_branch(struct aspsx* a, uint32_t w) {
    if (a->v->delay_errors && a->movable)
        asm_error(a, M_INSTRUCTION_IS_NOT_ALLOW);
    emit_long(a, w);
}

/* the value-stack entry ending at `end` */
static uint8_t vtype(struct aspsx* a, size_t end) {
    return a->vs[(ptrdiff_t)end - 1];
}
static uint32_t vconst(struct aspsx* a, size_t end) {
    const uint8_t* b = a->vs + end - 5;
    return (uint32_t)(b[0] | b[1] << 8 | b[2] << 16 | (uint32_t)b[3] << 24);
}
static bool fits16s(uint32_t v) { return (uint32_t)(int32_t)(int16_t)v == v; }

static bool align_if_needed(struct aspsx* a) {
    if (!(a->sect_pc & 3))
        return false;
    align_long(a);
    return true;
}

/* asm: tmp_put_expr: a deferred expression record: line marker, patch
 * type, buffer offset, then the tokens of the expression ending at `end`
 * copied backwards (prefix order for pass 2) */
void tmp_put_expr(struct aspsx* a, uint8_t type, size_t end) {
    tmp_put_line(a);
    a->last_rec = a->tmp_ptr;
    a->tmp[a->tmp_ptr++] = type;
    a->tmp[a->tmp_ptr++] = (uint8_t)a->code_ptr;
    a->tmp[a->tmp_ptr++] = (uint8_t)(a->code_ptr >> 8);
    /* asm: tmp_copy_expr */
    const uint8_t* si = a->vs + end;
    unsigned todo = 1;
    while (todo--) {
        uint8_t t = *--si;
        a->tmp[a->tmp_ptr++] = t;
        if (t > 0x1E) {
            todo += 2; /* an operator: two operands follow */
        } else if (t == 0) {
            si -= 4;
            for (int i = 0; i < 4; i++)
                a->tmp[a->tmp_ptr++] = si[i];
        } else {
            si -= 2;
            a->tmp[a->tmp_ptr++] = si[0];
            a->tmp[a->tmp_ptr++] = si[1];
        }
    }
}

/* asm: emit_li: load the constant operand 2 into op_reg1 with the fewest
 * instructions */
void emit_li(struct aspsx* a) {
    size_t e = a->op_expr[1];
    unsigned r = (unsigned)a->op_reg[0];

    if (vtype(a, e) != 0)
        asm_error(a, M_EXPRESSION_MUST_EVALUATE);
    uint32_t v = vconst(a, e);
    uint16_t hi = (uint16_t)(v >> 16), lo = (uint16_t)v;
    if (a->v->li_signed_first) { /* 2.56 (emit_li 405F9A) */
        if (fits16s(v)) {
            emit_long(a, (uint32_t)(0x2400 | r) << 16 | lo); /* addiu r,$0,lo */
        } else if (hi == 0) {
            emit_long(a, (uint32_t)(0x3400 | r) << 16 | lo);
        } else if (lo == 0) {
            emit_long(a, (uint32_t)(0x3C00 | r) << 16 | hi);
        } else {
            if (!a->opt_macro)
                warn(a, M_MACRO_EXPANSION_IS_DISAB, 0);
            if (a->movable) /* right after a noreorder branch */
                warn(a, M_MULTI_WORD_INSTRUCTION, 0);
            emit_long(a, (uint32_t)(0x3C00 | r) << 16 | hi);
            emit_long(a, (uint32_t)(0x3400 | r << 5 | r) << 16 | lo);
        }
        return;
    }
    if (hi == 0) {
        emit_long(a, (uint32_t)(0x3400 | r) << 16 | lo); /* ori r,$0,lo */
    } else if (lo == 0) {
        emit_long(a, (uint32_t)(0x3C00 | r) << 16 | hi); /* lui r,hi */
    } else if (hi == 0xFFFF && (lo & 0x8000)) {
        emit_long(a, (uint32_t)(0x2400 | r) << 16 | lo); /* addiu r,$0,lo */
    } else {
        emit_long(a, (uint32_t)(0x3C00 | r) << 16 | hi);
        emit_long(
            a, (uint32_t)(0x3400 | r << 5 | r) << 16 | lo); /* ori r,r,lo */
    }
}

/* R-type: rd = op_reg1, rs = op_reg2, rt = op_reg3 */
static void emit_rtype(struct aspsx* a, uint16_t funct) {
    load_hazard(a, a->op_reg[1]);
    load_hazard(a, a->op_reg[2]);
    emit_long(a, (uint32_t)(a->op_reg[1] << 5 | a->op_reg[2]) << 16 |
                     (uint32_t)(a->op_reg[0] << 11 | funct));
}

/* asm: emit_imm16: I-type with a 16-bit immediate from the expression
 * ending at `e`; a constant that does not fit expands through $at */
static void emit_imm16(struct aspsx* a, size_t e) {
    load_hazard(a, a->op_reg[1]);
    if (vtype(a, e) != 0) {
        tmp_put_expr(a, a->imm_unsigned ? 0x1C : 0x1E, e);
        emit_long(
            a, (uint32_t)(a->op_reg[1] << 5 | a->op_reg[0] | a->alu_iop) << 16);
        return;
    }
    uint32_t v = vconst(a, e);
    if (a->imm_unsigned ? (v >> 16) == 0 : fits16s(v)) {
        if (a->imm_neg_late) /* 2.34 sub: negated after the range check */
            v = -v;
        emit_long(
            a, (uint32_t)(a->op_reg[1] << 5 | a->op_reg[0] | a->alu_iop) << 16 |
                   (uint16_t)v);
        return;
    }
    need_macro(a);
    int r1 = a->op_reg[0], r2 = a->op_reg[1];
    a->op_reg[0] = 1;
    a->op_reg[1] = -1;
    a->op_expr[1] = e;
    emit_li(a);
    a->op_reg[0] = r1;
    a->op_reg[1] = r2;
    a->op_reg[2] = 1;
    emit_rtype(a, a->alu_funct);
}

/* asm: L02689: the three-operand ALU op-codes (rd, rs, rt or immediate);
 * two operands mean rd = rs */
static void alu3(struct aspsx* a, struct cursor* k) {
    operands_1up(a, k);
    bool padded = align_if_needed(a);
    if (a->op_expr[0])
        asm_error(a, M_DESTINATION_MUST_BE_A);
    if (a->op_count == 2) {
        a->op_reg[2] = a->op_reg[1];
        a->op_expr[2] = a->op_expr[1];
        a->op_reg[1] = a->op_reg[0];
        a->op_expr[1] = a->op_expr[0];
    }
    if (a->op_expr[1])
        asm_error(a, M_SOURCE_MUST_BE_A);
    if (a->op_expr[2] == 0) {
        if (a->imm_mode == IMM_REQUIRED)
            asm_error(a, M_SOURCE_OPERAND_MUST_BE);
        emit_rtype(a, a->alu_funct);
        return;
    }
    if (a->imm_mode == IMM_FORBIDDEN)
        asm_error(a, M_SOURCE_MUST_NOT_BE);
    size_t e = a->op_expr[2];
    if (padded && a->v->imm_after_align_bug) {
        /* 2.34 (asm L02FDC): the immediate is read through EDI, which
         * align_long left at the end of the code buffer: the four bytes
         * before the last padding byte (a zero: "constant") */
        uint8_t* slot = a->vs + a->di;
        for (int i = 0; i < 5; i++)
            slot[i] = a->code_ptr >= (size_t)(5 - i)
                          ? a->code[a->code_ptr - 5 + (size_t)i]
                          : 0;
        e = a->op_expr[2] = a->di = a->di + 5;
    }
    if (a->imm_negate && a->v->imm_neg_late && vtype(a, e) == 0) {
        a->imm_neg_late = true; /* 2.34: emit_imm16 negates a constant */
        emit_imm16(a, e);
        a->imm_neg_late = false;
        return;
    }
    if (a->imm_negate) { /* "x - imm" as "x + (0 - imm)" */
        a->di = e;
        vs_binop(a, 0x2E);
        e = a->op_expr[2] = a->di;
    }
    emit_imm16(a, e);
}

static void set_alu(struct aspsx* a, uint16_t funct, uint16_t iop, bool unsig,
                    bool negate, int mode) {
    a->alu_funct = funct;
    a->alu_iop = iop;
    a->imm_unsigned = unsig;
    a->imm_negate = negate;
    a->imm_mode = mode;
}

/* asm: L03759: shifts: rd, rt, sa (or rs for the ...v forms) */
static void shift3(struct aspsx* a, struct cursor* k) {
    operands_1up(a, k);
    align_if_needed(a);
    if (a->op_expr[0])
        err_addressing(a);
    if (a->op_count == 2) {
        a->op_reg[2] = a->op_reg[1];
        a->op_expr[2] = a->op_expr[1];
        a->op_reg[1] = a->op_reg[0];
    } else if (a->op_expr[1]) {
        err_addressing(a);
    }
    if (a->op_expr[2] == 0) {
        load_hazard(a, a->op_reg[1]);
        load_hazard(a, a->op_reg[2]);
        emit_long(a, (uint32_t)(a->op_reg[2] << 5 | a->op_reg[1]) << 16 |
                         (uint32_t)(a->op_reg[0] << 11 | a->alu_funct));
        return;
    }
    if (a->imm_mode == 0)
        err_addressing(a);
    load_hazard(a, a->op_reg[1]);
    size_t e = a->op_expr[2];
    uint16_t sa = 0;
    if (vtype(a, e) != 0) {
        tmp_put_expr(a, 0x4C, e);
    } else {
        uint32_t v = vconst(a, e);
        if (v > 0x1F)
            err_bad_value(a);
        sa = (uint16_t)(v << 6);
    }
    emit_long(a, (uint32_t)a->op_reg[1] << 16 |
                     (uint16_t)(sa | a->op_reg[0] << 11 | a->alu_iop));
}

/* asm: emit_li via op_li */

static void op_li(struct aspsx* a, struct cursor* k) {
    operands_1(a, k);
    align_if_needed(a);
    if (a->op_expr[0] || a->op_reg[1] != -1)
        err_addressing(a);
    emit_li(a);
}

/* asm: op_la */
static void op_la(struct aspsx* a, struct cursor* k) {
    operands_1(a, k);
    align_if_needed(a);
    if (a->op_expr[0])
        err_addressing(a);
    size_t e = a->op_expr[1];
    if (a->op_reg[1] != -1) { /* la r, offset(base) */
        if (!e)
            err_addressing(a);
        a->alu_iop = 0x2400;
        a->imm_unsigned = false;
        emit_imm16(a, e);
        return;
    }
    if (vtype(a, e) == 0) {
        emit_li(a);
        return;
    }
    if (a->v->macro_warns) /* 2.56 */
        macro_check(a);
    unsigned r = (unsigned)a->op_reg[0];
    tmp_put_expr(a, 0x52, e);
    emit_long(a, (uint32_t)(0x3C00 | r) << 16);
    tmp_put_expr(a, 0x54, e);
    emit_long(a, (uint32_t)(0x2400 | r << 5 | r) << 16);
}

/* asm: L030CF: loads and stores: rt, offset(base) or rt, address */
static void mem_body(struct aspsx* a);

static void mem_op(struct aspsx* a, struct cursor* k) {
    operands_1(a, k);
    align_if_needed(a);
    mem_body(a);
}

/* 2.x (asm L04135): an access to a symbol in .sdata / .sbss (a .comm
 * no larger than -G, or a label / .lcomm placed there) goes through $gp:
 * op rt, (address - .sdata)($gp), with a 1Eh patch. -G0 turns it off. */
static bool gp_access(struct aspsx* a, size_t e, unsigned rt, uint16_t op) {
    if (!a->v->gp_rel || a->gp_size == 0)
        return false;
    const uint8_t* v = a->vs;
    const struct symbol* sect = NULL;
    if (vtype(a, e) == 2) { /* a symbol */
        const struct symbol* s =
            sym_by_seg(a, (uint16_t)(v[e - 3] | v[e - 2] << 8));
        if (!(s->flags & (SYM_LABEL | SYM_COMM | SYM_XREF)))
            return false;
        sect =
            s->flags & SYM_LABEL ? a->sect_sym[s->value >> 24] : s->data_sect;
    } else if (v[e - 1] == 0x2C && v[e - 2] == 4 &&
               v[e - 5] == 0) { /* offset + section */
        sect = a->sect_sym[v[e - 4] | v[e - 3] << 8];
    } else {
        return false;
    }
    if (sect != a->sect_sdata && sect != a->sect_sbss)
        return false;
    uint8_t* t = a->vs + e; /* - $gp base (token 0Ch: a section base) */
    t[0] = (uint8_t)a->gp_base->value; /* 2.34 -s: the unprefixed .sdata */
    t[1] = (uint8_t)(a->gp_base->value >> 8);
    t[2] = 0x0C;
    t[3] = 0x2E;
    if (op & 0x2000) /* 2.34: a store reads rt */
        load_hazard(a, (int)rt);
    load_hazard(a, 28);
    tmp_put_expr(a, 0x1E, e + 4);
    emit_insn(a, (uint32_t)(0x380 | rt | op) << 16);
    return true;
}

/* asm: L03FD6: the access, operands parsed */
static void mem_body(struct aspsx* a) {
    if (a->op_expr[0] || !a->op_expr[1])
        err_addressing(a);
    size_t e = a->op_expr[1];
    uint16_t op = a->mem_op;
    unsigned rt = (unsigned)a->op_reg[0];

    if (a->op_reg[1] != -1) { /* offset(base) */
        unsigned base = (unsigned)a->op_reg[1];
        if (vtype(a, e) != 0) {
            need_macro(a);
            tmp_put_expr(a, 0x52, e);
            emit_long(a, 0x3C010000);   /* lui $at,hi */
            if (a->v->mem_lo_in_insn) { /* 2.34: lo goes in the access */
                emit_long(a, (uint32_t)(base | 0x20) << 16 | 0x0821);
                tmp_put_expr(a, 0x54, e);
                emit_insn(a, (uint32_t)(0x20 | rt | op) << 16);
                return;
            }
            tmp_put_expr(a, 0x54, e);
            emit_long(a, 0x24210000); /* addiu $at,$at,lo */
            emit_long(a, (uint32_t)(base | 0x20) << 16 |
                             0x0821); /* addu $at,base,$at */
            emit_insn(a, (uint32_t)(0x20 | rt | op) << 16);
            return;
        }
        uint32_t v = vconst(a, e);
        if (!fits16s(v)) {
            need_macro(a);
            emit_long(a, 0x3C010000 |
                             (uint16_t)((v + 0x8000) >> 16)); /* lui $at,hi */
            emit_long(a, (uint32_t)(1 | base << 5) << 16 | 0x0821);
            a->op_reg[1] = 1;
            base = 1;
        }
        if (op & 0x2000) /* 2.34: a store reads rt, any access the base */
            load_hazard(a, (int)rt);
        load_hazard(a, (int)base);
        emit_insn(a, (uint32_t)(base << 5 | rt | op) << 16 | (uint16_t)v);
        return;
    }
    if (vtype(a, e) == 0 && fits16s(vconst(a, e))) { /* absolute, short */
        if (op & 0x2000)
            load_hazard(a, (int)rt);
        emit_insn(a, (uint32_t)(rt | op) << 16 | (uint16_t)vconst(a, e));
        return;
    }
    if (gp_access(a, e, rt, op))
        return;
    macro_check(a);
    /* a load goes through its own register (2.34: not lwl / lwr) */
    if (!(op >> 8 & 0x60) && !(a->v->hazards && (op >> 8 & 0x0C) == 8)) {
        tmp_put_expr(a, 0x52, e);
        emit_long(a, (uint32_t)(rt | 0x3C00) << 16);
        tmp_put_expr(a, 0x54, a->vs_ptr);
        emit_insn(a, (uint32_t)(rt << 5 | rt | op) << 16);
        return;
    }
    if (!a->at_avail) /* a store: through $at */
        asm_error(a, M_ASSEMBLER_DOES_NOT_HAVE);
    tmp_put_expr(a, 0x52, a->vs_ptr);
    emit_long(a, 0x3C010000);
    tmp_put_expr(a, 0x54, a->vs_ptr);
    emit_insn(a, (uint32_t)(0x20 | rt | op) << 16);
}

static void mem(struct aspsx* a, struct cursor* k, uint16_t op) {
    a->mem_op = op;
    mem_op(a, k);
}

/* The original reads the two characters after the first letter (lodsw);
 * `two(k)` is that word, little-endian, and the handler then backs up as
 * the original does. */
static uint16_t two(const struct cursor* k) {
    return (uint16_t)((uint8_t)k->p[0] | (uint8_t)k->p[1] << 8);
}
#define W(s) ((uint16_t)((s)[0] | (s)[1] << 8))

/* branches */

static void push_const_at(struct aspsx* a, uint32_t v) {
    uint8_t* b = a->vs + a->di;
    b[0] = (uint8_t)v;
    b[1] = (uint8_t)(v >> 8);
    b[2] = (uint8_t)(v >> 16);
    b[3] = (uint8_t)(v >> 24);
    b[4] = 0;
    a->di += 5;
}

/* asm: branch_target: displacement (target - (pc + 4)) / 4 of op_expr3,
 * rs = op_reg1, rt = op_reg2, op-code in mem_op; a nop follows in reorder
 * mode */
static void branch_target(struct aspsx* a) {
    load_hazard(a, a->op_reg[0]);
    load_hazard(a, a->op_reg[1]);
    a->di = a->op_expr[2];
    /* asm: push_branch_base */
    push_const_at(a, a->sect_pc + 4);
    a->vs[a->di] = (uint8_t)a->cur_sect;
    a->vs[a->di + 1] = (uint8_t)(a->cur_sect >> 8);
    a->vs[a->di + 2] = 4;
    a->vs[a->di + 3] = 0x2C;
    a->di += 4;
    vs_binop(a, 0x2E);
    push_const_at(a, 4);
    vs_binop(a, 0x32);
    size_t e = a->op_expr[2] = a->di;
    a->mem_op |= (uint16_t)(a->op_reg[0] << 5 | a->op_reg[1]);
    if (a->v->hazards && a->code_ptr >= 0x7C00) /* asm: branch_far_mark */
        spill_buffers_at(a, 0x7C00);
    uint16_t imm = 0;
    if (vtype(a, e) != 0 || a->v->branch_record) { /* 2.56: checked in pass 2 */
        tmp_put_expr(a, a->v->counter_ids ? 0x1E : 0x1A, e); /* 2.x: signed */
    } else {
        uint32_t v = vconst(a, e);
        if (!fits16s(v))
            err_bad_value(a);
        imm = (uint16_t)v;
        a->last_rec = NO_REC;
    }
    emit_branch(a, (uint32_t)a->mem_op << 16 | imm);
    a->move_two = true;
    fill_delay(a);
}

/* asm: L0283E: b, bal, bcNf / bcNt: one operand, the target */
static void branch_always(struct aspsx* a, struct cursor* k) {
    operands_0(a, k);
    align_if_needed(a);
    if (a->op_reg[0] != -1)
        err_addressing(a);
    a->op_expr[2] = a->op_expr[0];
    a->op_reg[0] = a->op_reg[1] = 0;
    branch_target(a);
}

/* asm: L02A40: beqz, bnez, bgtz, blez, bgez(al), bltz(al): rs, target */
static void branch_zero(struct aspsx* a, struct cursor* k) {
    operands_1(a, k);
    align_if_needed(a);
    if (a->op_expr[0] || a->op_reg[1] != -1)
        err_addressing(a);
    a->op_expr[2] = a->op_expr[1];
    a->op_reg[1] = 0;
    branch_target(a);
}

/* asm: L028F2: beq, bne: rs, rt or immediate, target */
static void branch_eq(struct aspsx* a, struct cursor* k) {
    operands_2up(a, k);
    align_if_needed(a);
    if (a->op_expr[0] || a->op_reg[2] != -1)
        err_addressing(a);
    if (a->op_expr[1]) { /* compare with a constant via $at */
        if (a->op_reg[1] != -1)
            err_addressing(a);
        need_macro(a);
        int r = a->op_reg[0];
        a->op_reg[0] = 1;
        emit_li(a);
        a->op_reg[0] = r;
        a->op_reg[1] = 1;
    }
    branch_target(a);
}

/* asm: L02984: bgt, bge, blt, ble (and ...u): slt(i)(u) $at, then
 * beq / bne $at, $0. `swap` exchanges the operands (rs > rt as rt < rs). */
static void branch_cmp(struct aspsx* a, struct cursor* k) {
    operands_2up(a, k);
    align_if_needed(a);
    need_macro(a);
    if (a->op_expr[0] || a->op_reg[2] != -1)
        err_addressing(a);
    if (a->op_expr[1] == 0) {
        if (a->branch_swap) {
            int t = a->op_reg[0];
            a->op_reg[0] = a->op_reg[1];
            a->op_reg[1] = t;
        }
        load_hazard(a, a->op_reg[0]);
        load_hazard(a, a->op_reg[1]);
        emit_long(a, (uint32_t)(a->op_reg[0] << 5 | a->op_reg[1]) << 16 |
                         (uint16_t)(a->alu_funct | 0x800));
    } else {
        if (a->op_reg[1] != -1)
            err_addressing(a);
        a->di = a->op_expr[1];
        if (a->branch_swap) { /* rs > imm as !(rs < imm + 1) */
            a->mem_op ^= 0x400;
            push_const_at(a, 1);
            vs_binop(a, 0x2C);
        }
        a->op_reg[1] = a->op_reg[0];
        a->op_reg[0] = 1;
        emit_imm16(a, a->di);
    }
    a->op_reg[0] = 1;
    a->op_reg[1] = 0;
    branch_target(a);
}

static void set_cmp(struct aspsx* a, bool unsig, uint16_t op, bool swap) {
    a->alu_funct = unsig ? 0x2B : 0x2A;
    a->alu_iop = unsig ? 0x2C00 : 0x2800;
    a->mem_op = op;
    a->branch_swap = swap;
    a->imm_unsigned = unsig;
}

/* asm: L02BC7: break, syscall: code field (expr & FFFFFh) << 6 | function.
 * A symbolic code is recorded without those operations, as the original
 * copies the operand from before them (reproduced). */
static void op_trap(struct aspsx* a, struct cursor* k, uint16_t funct) {
    operands_0(a, k);
    align_if_needed(a);
    if (a->op_reg[0] != -1)
        err_addressing(a);
    a->di = a->op_expr[0];
    push_const_at(a, 0x000FFFFF);
    vs_binop(a, 0x34);
    push_const_at(a, 6);
    vs_binop(a, 0x3A);
    push_const_at(a, funct);
    vs_binop(a, 0x36);
    uint32_t w = 0;
    if (vtype(a, a->di) != 0)
        tmp_put_expr(a, 0x10, a->vs_ptr);
    else
        w = vconst(a, a->di);
    emit_long(a, w);
}

static void op_b(struct aspsx* a, struct cursor* k) {
    uint16_t w = two(k);
    k->p += 2;
    if (w == W("eq") || w == W("ne")) {
        a->mem_op = w == W("eq") ? 0x1000 : 0x1400;
        next(k);
        if (k->c == 'z') {
            branch_zero(a, k);
        } else {
            k->p--;
            branch_eq(a, k);
        }
    } else if (w == W("ge") || w == W("gt") || w == W("le") || w == W("lt")) {
        next(k);
        if (k->c == 'z') {
            if (w == W("ge") || w == W("lt")) { /* bgez(al), bltz(al) */
                bool ge = w == W("ge");
                a->mem_op = ge ? 0x0401 : 0x0400;
                if (k->p[0] == 'a' && k->p[1] == 'l') {
                    k->p += 2;
                    a->mem_op = ge ? 0x0411 : 0x0410;
                }
            } else {
                a->mem_op = w == W("gt") ? 0x1C00 : 0x1800;
            }
            branch_zero(a, k);
            return;
        }
        bool unsig = k->c == 'u';
        if (!unsig)
            k->p--;
        if (w == W("gt"))
            set_cmp(a, unsig, 0x1400, true);
        else if (w == W("ge"))
            set_cmp(a, unsig, 0x1000, false);
        else if (w == W("le"))
            set_cmp(a, unsig, 0x1000, true);
        else
            set_cmp(a, unsig, 0x1400, false);
        branch_cmp(a, k);
    } else if (w == W("al")) {
        a->mem_op = 0x0411;
        branch_always(a, k);
    } else if (w == W("re")) {
        if (k->p[0] == 'a' && k->p[1] == 'k') {
            k->p += 2;
            op_trap(a, k, 0x0D);
        } else {
            k->p += 2;
            op_unknown(a);
        }
    } else if ((w & 0xFF) == 'c') { /* bcNf, bcNt */
        unsigned n = (unsigned)(w >> 8) - '0';
        if (n > 3)
            op_unknown(a);
        a->mem_op = (uint16_t)(0x4100 | n << 10);
        next(k);
        if (k->c != 'f') {
            a->mem_op |= 1;
            if (k->c != 't')
                op_unknown(a);
        }
        branch_always(a, k);
    } else {
        k->p -= 2; /* b */
        a->mem_op = 0x0401;
        branch_always(a, k);
    }
}

/* jumps */

/* asm: L02F4E: jr rs */
static void emit_jr(struct aspsx* a) {
    load_hazard(a, a->op_reg[0]);
    emit_branch(a, (uint32_t)(a->op_reg[0] << 5) << 16 | 8);
    a->move_two = false;
    fill_delay(a);
}

/* asm: L02E82: j / jal to the expression operand 1 */
static void jump_target(struct aspsx* a) {
    size_t e = a->op_expr[0];
    uint32_t w = (uint32_t)a->mem_op << 16;

    if (vtype(a, e) != 0 ||
        a->v->counter_ids) /* 2.x: a record even for a constant */
        tmp_put_expr(a, 0x4A, e);
    else
        w |= (vconst(a, e) & 0x0FFFFFFF) >> 2;
    emit_branch(a, w);
    a->move_two = false;
    fill_delay(a);
}

/* asm: L02EF8: jalr [rd,] rs */
static void op_jalr_body(struct aspsx* a) {
    if (a->op_expr[0])
        err_addressing(a);
    if (a->op_count == 1) {
        load_hazard(a, a->op_reg[0]);
        emit_branch(a, (uint32_t)(a->op_reg[0] << 5) << 16 | 0xF809);
    } else {
        if (a->op_expr[1])
            err_addressing(a);
        load_hazard(a, a->op_reg[1]);
        emit_branch(a, (uint32_t)(a->op_reg[1] << 5) << 16 |
                           (uint16_t)(a->op_reg[0] << 11 | 9));
    }
    a->move_two = false;
    fill_delay(a);
}

static void op_j(struct aspsx* a, struct cursor* k) {
    uint16_t w = two(k);
    k->p += 2;
    if (w == W("al")) {
        next(k);
        if (k->c == 'r') {
            operands_01(a, k);
            align_if_needed(a);
            op_jalr_body(a);
            return;
        }
        k->p--;
        a->mem_op = 0x0C00;
        operands_01(a, k);
        align_if_needed(a);
        if (a->op_count == 2 || a->op_expr[0] == 0) {
            op_jalr_body(a);
            return;
        }
        if (a->op_reg[0] != -1)
            err_addressing(a);
        jump_target(a);
    } else if ((w & 0xFF) == 'r') {
        k->p--;
        operands_0(a, k);
        align_if_needed(a);
        if (a->op_expr[0])
            err_addressing(a);
        emit_jr(a);
    } else {
        a->mem_op = 0x0800;
        k->p -= 2;
        operands_0(a, k);
        align_if_needed(a);
        if (a->op_expr[0] == 0) { /* j register: jr */
            emit_jr(a);
            return;
        }
        if (a->op_reg[0] != -1)
            err_addressing(a);
        jump_target(a);
    }
}

/* multiply, divide, moves */

/* asm: emit_rtype: rs = op_reg1, rt = op_reg2, function in mem_op */
static void emit_rtype2(struct aspsx* a) {
    load_hazard(a, a->op_reg[0]);
    load_hazard(a, a->op_reg[1]);
    wait_hilo(
        a, (uint32_t)(a->op_reg[0] << 5 | a->op_reg[1]) << 16 | a->mem_op);
}

/* asm: L03452: mul, mulo, mulou: mult(u) rs, rt; mflo rd (and the
 * overflow checks). No alignment, as in the original. */
static void op_mul_macro(struct aspsx* a, struct cursor* k) {
    operands_2up(a, k);
    if (a->op_expr[0] || a->op_expr[1] || a->op_expr[2])
        err_addressing(a);
    macro_check(a);
    unsigned rd = (unsigned)a->op_reg[0];
    load_hazard(a, a->op_reg[1]);
    load_hazard(a, a->op_reg[2]);
    wait_hilo(
        a, (uint32_t)(a->op_reg[1] << 5 | a->op_reg[2]) << 16 | a->mem_op);
    emit_hilo(a, rd << 11 | 0x12); /* mflo rd */
    if (!a->mul_check)
        return;
    if (!a->at_avail)
        asm_error(a, M_ASSEMBLER_DOES_NOT_HAVE);
    emit_hilo(a, 0x00200011); /* mthi $at */
    if (a->imm_unsigned) {
        emit_long(
            a, rd << 16 | (uint16_t)(rd << 11 | 0x07C3)); /* sra rd,rd,31 */
        emit_long(
            a, (uint32_t)(rd << 5 | 0x1001) << 16 | 2); /* beq rd,$at,+2 */
        emit_nop(a);
        emit_long(a, 0x0006000D);      /* break 6 */
        emit_hilo(a, rd << 11 | 0x12); /* mflo rd */
    } else {
        emit_long(a, 0x10200002); /* beq $at,$0,+2 */
        emit_nop(a);
        emit_long(a, 0x0006000D);
    }
}

static void raw32(struct aspsx* a, uint32_t w) {
    for (int k = 0; k < 4; k++)
        a->code[a->code_ptr++] = (uint8_t)(w >> (8 * k));
}

/* asm: need_at (from L02D9E): div / rem with three operands: the divide,
 * the zero (and signed overflow) checks, then mflo / mfhi. The checks are
 * written straight into the buffer, without emit_long. */
static void div_macro(struct aspsx* a) {
    if (!a->at_avail)
        asm_error(a, M_ASSEMBLER_DOES_NOT_HAVE);
    unsigned rs = (unsigned)a->op_reg[1], rt = (unsigned)a->op_reg[2];
    load_hazard(a, a->op_reg[1]);
    load_hazard(a, a->op_reg[2]);
    wait_hilo(a, (uint32_t)(rs << 5 | rt) << 16 | a->mem_op);
    if (a->no_div_check) /* 2.34 -0: no zero / overflow checks */
        goto result;
    raw32(a, (uint32_t)(rt << 5 | 0x1400) << 16 | 2); /* bne rt,$0,+2 */
    raw32(a, 0);
    raw32(a, 0x0007000D); /* break 7 */
    a->sect_pc += 12;
    if (!a->imm_unsigned) {
        raw32(a, 0x2401FFFF);                             /* addiu $at,$0,-1 */
        raw32(a, (uint32_t)(rt << 5 | 0x1401) << 16 | 4); /* bne rt,$at,+4 */
        raw32(a, 0x3C018000);                             /* lui $at,8000h */
        raw32(a, (uint32_t)(rs << 5 | 0x1401) << 16 | 2); /* bne rs,$at,+2 */
        raw32(a, 0);
        raw32(a, 0x0006000D); /* break 6 */
        a->sect_pc += 0x18;
    }
result:
    raw32(a, (uint32_t)a->op_reg[0] << 11 | 0x10 | (a->div_quotient ? 2 : 0));
    a->sect_pc += 4;
    if (a->v->hazards) /* 2.34: emit_hilo for the mflo / mfhi */
        a->hilo_wait = 2;
    a->load_reg = (uint8_t)a->op_reg[0];
}

static void op_div(struct aspsx* a, struct cursor* k, bool quotient) {
    a->imm_unsigned = false;
    a->div_quotient = quotient;
    a->mem_op = 0x1A;
    if (*k->p == 'u') {
        k->p++;
        a->mem_op = 0x1B;
        a->imm_unsigned = true;
    }
    if (!quotient) /* rem: checked before the operands */
        macro_check(a);
    if (quotient)
        operands_1up(a, k);
    else
        operands_2up(a, k);
    align_if_needed(a);
    if (a->op_expr[0] || a->op_expr[1])
        err_addressing(a);
    if (quotient && a->op_count == 2) {
        emit_rtype2(a);
        return;
    }
    if (a->op_expr[2])
        err_addressing(a);
    if (quotient)
        macro_check(a);
    div_macro(a);
}

/* coprocessor unit digit: lo..hi; ORs unit << 10 into mem_op */
static void cop_unit(struct aspsx* a, struct cursor* k, int lo) {
    next(k);
    int n = k->c - '0';
    if (n < lo || n > 3)
        op_unknown(a);
    a->cop_unit = (uint8_t)n;
    a->mem_op |= (uint16_t)(n << 10);
}

/* 2.56: lwcN / swcN take a coprocessor register first (asm: opnds_fm) */
static void cop_mem_kinds(struct aspsx* a) {
    if (a->v->cop_kinds) {
        a->cop_kind[0] = 1;
        a->cop_kind[1] = 0;
        a->cop_kind_set = true;
    }
}

static void cop_move_body(struct aspsx* a, int lo);

/* asm: L03346 / L02C41: mfcN / mtcN / cfcN / ctcN rt, rd */
static void op_cop_move(
    struct aspsx* a, struct cursor* k, uint16_t op, int lo) {
    a->mem_op = op;
    cop_unit(a, k, lo);
    a->nocheck2 = a->v->cop_operands;
    if (a->v->cop_kinds) { /* asm: opnds_rf */
        a->cop_kind[0] = 0;
        a->cop_kind[1] = 1;
        a->cop_kind_set = true;
    }
    operands_1(a, k);
    align_if_needed(a);
    cop_move_body(a, lo);
}

/* asm: L04404: mfc / mtc / cfc / ctc, operands parsed */
static void cop_move_body(struct aspsx* a, int lo) {
    if (a->op_expr[0] || a->op_expr[1])
        err_addressing(a);
    if (a->mem_op & 0x80) /* mtc / ctc read the general register */
        load_hazard(a, a->op_reg[0]);
    emit_long(a, (uint32_t)(a->op_reg[0] | a->mem_op) << 16 |
                     (uint16_t)(a->op_reg[1] << 11));
    if (a->v->cop2_window && a->cop_unit == 2 && (a->mem_op & 0x80))
        a->cop2_wait = 2; /* 2.56: mtc2 / ctc2 */
    /* mfcN: the target counts as loaded (reorder mode) */
    if (lo == 0 && a->opt_reorder && !(a->mem_op & 0x80))
        a->load_reg = (uint8_t)a->op_reg[0];
}

/* 2.56 (asm wait_cop): a cop2 instruction waits out the window an mtc2,
 * ctc2 or lwc2 opened, with nops (and a warning in a delay slot) */
static void cop_emit(struct aspsx* a, uint32_t w) {
    if (a->v->cop2_window && a->cop_unit == 2) {
        while (a->cop2_wait) {
            if (a->movable)
                warn(a, M_MULTI_WORD_INSTRUCTION, 0);
            emit_nop(a);
        }
    }
    emit_long(a, w);
}

/* asm: op_cop: copN function */
static void op_cop(struct aspsx* a, struct cursor* k) {
    a->mem_op = 0x4200;
    cop_unit(a, k, 0);
    next(k);
    if (k->c != ' ')
        op_unknown(a);
    align_if_needed(a);
    next(k);
    a->vs_ptr = 0;
    eval_expr(a, k);
    if ((uint8_t)k->p[-1] != 0)
        asm_error(a, M_UNEXPECTED_CHARACTERS_AT);
    if (a->expr_known) {
        if (a->expr_value & 0xFE000000)
            err_bad_value(a);
        cop_emit(a, a->expr_value | (uint32_t)a->mem_op << 16);
        return;
    }
    a->di = a->vs_ptr;
    push_const_at(a, 0x01FFFFFF);
    vs_binop(a, 0x34);
    push_const_at(a, (uint32_t)a->mem_op << 16);
    vs_binop(a, 0x2C);
    tmp_put_expr(a, 0x10, a->di);
    if (a->v->cop2_window && a->cop_unit == 2) {
        cop_emit(a, 0); /* 2.56: after the record (it then points at a nop) */
        return;
    }
    a->code_ptr += 4; /* the word is left as it was */
    a->sect_pc += 4;
}

/* asm: op_lui (L0327C) */
static void op_lui(struct aspsx* a, struct cursor* k) {
    operands_1(a, k);
    align_if_needed(a);
    if (a->op_expr[0] || a->op_reg[1] != -1)
        err_addressing(a);
    size_t e = a->op_expr[1];
    uint16_t imm = 0;
    if (vtype(a, e) != 0) {
        tmp_put_expr(a, 0x1A, e);
    } else {
        uint32_t v = vconst(a, e);
        if ((v >> 16) != 0 && !fits16s(v))
            err_bad_value(a);
        imm = (uint16_t)v;
    }
    emit_long(a, (uint32_t)(a->op_reg[0] | 0x3C00) << 16 | imm);
}

static void op_m(struct aspsx* a, struct cursor* k) {
    uint16_t w = two(k);
    k->p += 2;
    if (w == W("fc")) {
        op_cop_move(a, k, 0x4000, 0);
    } else if (w == W("tc")) {
        op_cop_move(a, k, 0x4080, 0);
    } else if (w == W("fh") || w == W("fl")) {
        next(k);
        if (k->c != (w == W("fh") ? 'i' : 'o'))
            op_unknown(a);
        a->mem_op = w == W("fh") ? 0x10 : 0x12;
        operands_0(a, k);
        align_if_needed(a);
        if (a->op_expr[0])
            err_addressing(a);
        emit_hilo(a, (uint32_t)(a->op_reg[0] << 11 | a->mem_op));
    } else if (w == W("th") || w == W("tl")) {
        next(k);
        if (k->c != (w == W("th") ? 'i' : 'o'))
            op_unknown(a);
        a->mem_op = w == W("th") ? 0x11 : 0x13;
        operands_0(a, k);
        align_if_needed(a);
        if (a->op_expr[0])
            err_addressing(a);
        load_hazard(a, a->op_reg[0]);
        wait_hilo(a, (uint32_t)(a->op_reg[0] << 5) << 16 | a->mem_op);
    } else if (w == W("ul")) {
        next(k);
        if (k->c == 't') { /* mult, multu */
            a->mem_op = 0x18;
            if (*k->p == 'u') {
                k->p++;
                a->mem_op = 0x19;
            }
            operands_1(a, k);
            align_if_needed(a);
            if (a->op_expr[0] || a->op_expr[1])
                err_addressing(a);
            emit_rtype2(a);
        } else if (k->c == 'o') { /* mulo, mulou */
            a->mul_check = true;
            next(k);
            if (k->c == 'u') {
                a->mem_op = 0x19;
                a->imm_unsigned = true;
            } else {
                k->p--;
                a->mem_op = 0x18;
                a->imm_unsigned = false;
            }
            op_mul_macro(a, k);
        } else { /* mul */
            k->p--;
            a->mem_op = 0x19;
            a->mul_check = false;
            op_mul_macro(a, k);
        }
    } else if (w == W("ov")) {
        next(k);
        if (k->c != 'e')
            op_unknown(a);
        operands_1(a, k);
        align_if_needed(a);
        if (a->op_expr[0] || a->op_expr[1])
            err_addressing(a);
        load_hazard(a, a->op_reg[1]);
        emit_long(a, (uint32_t)(a->op_reg[1] << 5) << 16 |
                         (uint16_t)(a->op_reg[0] << 11 | 0x21));
    } else {
        op_unknown(a);
    }
}

static void op_c(struct aspsx* a, struct cursor* k) {
    uint16_t w = two(k);
    k->p += 2;
    if (w == W("fc"))
        op_cop_move(a, k, 0x4040, 1);
    else if (w == W("tc"))
        op_cop_move(a, k, 0x40C0, 1);
    else if (w == W("op"))
        op_cop(a, k);
    else
        op_unknown(a);
}

static void op_d(struct aspsx* a, struct cursor* k) {
    uint16_t w = two(k);
    k->p += 2;
    if (w != W("iv"))
        op_unknown(a);
    op_div(a, k, true);
}

static void op_rotate(struct aspsx* a, struct cursor* k, uint16_t dir);

static void op_r(struct aspsx* a, struct cursor* k) {
    uint16_t w = two(k);
    k->p += 2;
    if (w == W("fe")) {
        next(k);
        if (k->c != ' ' && k->c != 0)
            op_unknown(a);
        align_if_needed(a);
        raw32(a, 0x42000010);
        a->sect_pc += 4;
    } else if (w == W("em")) {
        op_div(a, k, false);
    } else if (a->v->ops_2x && (w == W("ol") || w == W("or"))) {
        op_rotate(a, k, w == W("ol") ? 0 : 2);
    } else {
        op_unknown(a);
    }
}

/* 2.x macros (new in 2.21) */

/* the value-stack expression ending at `e`, plus or minus `n` */
static size_t vs_offset(struct aspsx* a, size_t e, uint32_t n, uint8_t op) {
    a->di = e;
    push_const_at(a, n);
    vs_binop(a, op);
    return a->di;
}

/* rd, rs (2.56, asm opnds_f12: or just rd, which is used twice) */
static void unary_operands(struct aspsx* a, struct cursor* k) {
    if (!a->v->unary_one_operand) {
        operands_1(a, k);
        return;
    }
    operands_01(a, k);
    if (a->op_count == 1) {
        a->op_reg[1] = a->op_reg[0];
        a->op_expr[1] = a->op_expr[0];
        a->op_count = 2;
    }
}

/* asm: op_abs (2.21 3141): bgez rs,+2; move rd,rs (in its slot);
 * sub rd,$0,rs */
static void op_abs(struct aspsx* a, struct cursor* k) {
    unary_operands(a, k);
    align_if_needed(a);
    if (a->op_expr[0] || a->op_expr[1])
        err_addressing(a);
    need_macro(a);
    uint32_t rd = (uint32_t)a->op_reg[0], rs = (uint32_t)a->op_reg[1];
    load_hazard(a, (int)rs);
    emit_long(a, (rs << 5 | 0x0401) << 16 | 2);
    emit_long(a, rs << 21 | rd << 11 | 0x21);
    emit_long(a, rs << 16 | rd << 11 | 0x22);
}

/* asm: op_neg: neg(u) rd,rs is sub(u) rd,$0,rs */
static void op_neg(struct aspsx* a, struct cursor* k) {
    a->alu_funct = 0x22;
    if (*k->p == 'u') {
        a->alu_funct = 0x23;
        k->p++;
    }
    unary_operands(a, k);
    align_if_needed(a);
    if (a->op_expr[0] || a->op_expr[1])
        err_addressing(a);
    load_hazard(a, a->op_reg[1]);
    emit_long(a, (uint32_t)a->op_reg[1] << 16 | (uint32_t)a->op_reg[0] << 11 |
                     a->alu_funct);
}

/* asm: op_not: nor rd,rs,$0 */
static void op_not(struct aspsx* a, struct cursor* k) {
    unary_operands(a, k);
    align_if_needed(a);
    if (a->op_expr[0] || a->op_expr[1])
        err_addressing(a);
    load_hazard(a, a->op_reg[1]);
    emit_long(
        a, (uint32_t)a->op_reg[1] << 21 | (uint32_t)a->op_reg[0] << 11 | 0x27);
}

/* a shift amount: 4Ch patch for an expression, else 0-31 in place */
static uint32_t shift_amount(struct aspsx* a, size_t e) {
    if (vtype(a, e) != 0) {
        tmp_put_expr(a, 0x4C, e);
        return 0;
    }
    uint32_t v = vconst(a, e);
    if (v > 0x1F)
        err_bad_value(a);
    return v << 6;
}

/* asm: op_rol / op_ror (2.21 4994): rotate through $at. alu_iop is 0
 * (rol) or 2 (ror), which turns each sll into srl and back. */
static void op_rotate(struct aspsx* a, struct cursor* k, uint16_t dir) {
    a->alu_iop = dir;
    operands_1up(a, k);
    align_if_needed(a);
    need_macro(a);
    if (a->op_expr[0])
        err_addressing(a);
    if (a->op_count == 2) {
        a->op_reg[2] = a->op_reg[1];
        a->op_expr[2] = a->op_expr[1];
        a->op_reg[1] = a->op_reg[0];
    } else if (a->op_expr[1]) {
        err_addressing(a);
    }
    uint32_t rd = (uint32_t)a->op_reg[0], rs = (uint32_t)a->op_reg[1];
    if (a->op_expr[2] == 0) { /* by a register */
        uint32_t rt = (uint32_t)a->op_reg[2];
        load_hazard(a, (int)rt);
        emit_long(a, rt << 16 | 0x0823);                   /* subu $at,$0,rt */
        emit_long(a, (0x20 | rs) << 16 | (0x0806u ^ dir)); /* srlv $at,rs,$at */
        emit_long(a, (rt << 5 | rs) << 16 |
                         ((rd << 11 | 4) ^ dir)); /* sllv rd,rs,rt */
    } else {
        load_hazard(a, (int)rs);
        uint32_t sa = shift_amount(a, a->op_expr[2]);
        emit_long(a, rs << 16 | ((sa | 0x0800) ^ dir)); /* sll $at,rs,sa */
        a->di = a->op_expr[2];                          /* 32 - sa */
        vs_binop(a, 0x2E);
        push_const_at(a, 0x20);
        vs_binop(a, 0x2C);
        a->op_expr[2] = a->di;
        sa = shift_amount(a, a->op_expr[2]);
        emit_long(
            a, rs << 16 | ((sa | rd << 11 | 2) ^ dir)); /* srl rd,rs,32-sa */
    }
    emit_long(a, (rd << 5 | 1) << 16 | rd << 11 | 0x25); /* or rd,rd,$at */
}

/* asm: emit_la: `op` with the 16-bit value of operand 2 (1Eh patch for
 * an expression) */
static void emit_la(struct aspsx* a, uint32_t op) {
    size_t e = a->op_expr[1];
    uint16_t lo = 0;
    if (vtype(a, e) != 0) {
        tmp_put_expr(a, 0x1E, e);
    } else {
        uint32_t v = vconst(a, e);
        if (!fits16s(v))
            err_bad_value(a);
        lo = (uint16_t)v;
    }
    emit_insn(a, op << 16 | lo);
}

/* asm: emit_mem_ref: lui $at,%hi; addiu $at,$at,%lo of operand 2 */
static void emit_mem_ref(struct aspsx* a) {
    tmp_put_expr(a, 0x52, a->op_expr[1]);
    emit_long(a, 0x3C010000);
    tmp_put_expr(a, 0x54, a->op_expr[1]);
    emit_long(a, 0x24210000);
}

/* asm: op_ulh / op_ulw / op_ush / op_usw (2.21 52A0 ...): unaligned
 * accesses, by bytes (halfwords) or lwl / lwr pairs (words). `kind` is
 * the letter after "ul" / "us", `store` tells which. */
static void op_unaligned(
    struct aspsx* a, struct cursor* k, bool store, char kind) {
    if (!store && kind == 'h') {
        a->imm_unsigned = *k->p == 'u'; /* ulhu */
        if (a->imm_unsigned)
            k->p++;
    }
    operands_1(a, k);
    align_if_needed(a);
    if (a->op_expr[0] || !a->op_expr[1])
        err_addressing(a);
    need_macro(a);
    uint32_t rt = (uint32_t)a->op_reg[0];
    uint32_t or_at = (rt << 5 | 1) << 16 | rt << 11 | 0x25; /* or rt,rt,$at */
    uint32_t lb = a->imm_unsigned ? 0x9000 : 0x8000;
    if (a->op_reg[1] != -1) { /* offset(base) */
        uint32_t base = (uint32_t)a->op_reg[1] << 5;
        if (!store && kind == 'h') {
            a->op_expr[1] = vs_offset(a, a->op_expr[1], 1, 0x2C);
            load_hazard(a, a->op_reg[1]);
            emit_la(a, base | lb | 1); /* lb(u) $at,off+1(base) */
            a->op_expr[1] = vs_offset(a, a->op_expr[1], 1, 0x2E);
            load_hazard(a, a->op_reg[1]);
            emit_la(a, base | rt | 0x9000); /* lbu rt,off(base) */
            emit_long(a, 0x00010A00);       /* sll $at,$at,8 */
            emit_long(a, or_at);
        } else if (store && kind == 'h') {
            load_hazard(a, a->op_reg[1]);
            emit_la(a, base | rt | 0xA000);  /* sb rt,off(base) */
            emit_long(a, rt << 16 | 0x0A02); /* srl $at,rt,8 */
            a->op_expr[1] = vs_offset(a, a->op_expr[1], 1, 0x2C);
            load_hazard(a, a->op_reg[1]);
            emit_la(a, base | 0xA001); /* sb $at,off+1(base) */
        } else {
            load_hazard(a, a->op_reg[1]);
            emit_la(a, base | rt |
                           (store ? 0xB800 : 0x9800)); /* swr / lwr rt,off */
            a->op_expr[1] = vs_offset(a, a->op_expr[1], 3, 0x2C);
            load_hazard(a, a->op_reg[1]);
            emit_la(a, base | rt |
                           (store ? 0xA800 : 0x8800)); /* swl / lwl rt,off+3 */
        }
        return;
    }
    emit_mem_ref(a); /* an address: through $at */
    if (!store && kind == 'h') {
        emit_long(
            a, (rt | 0x8020 | (lb & 0x1000)) << 16 | 1); /* lb(u) rt,1($at) */
        emit_long(a, 0x90210000);                        /* lbu $at,0($at) */
        emit_long(a, rt << 16 | rt << 11 | 0x200);       /* sll rt,rt,8 */
        emit_long(a, or_at);
    } else if (store && kind == 'h') {
        emit_long(a, (rt | 0xA020) << 16);         /* sb rt,0($at) */
        emit_long(a, rt << 16 | rt << 11 | 0x202); /* srl rt,rt,8 */
        emit_long(a, (rt | 0xA020) << 16 | 1);     /* sb rt,1($at) */
        emit_long(a, 0x90210000);                  /* and rt back */
        emit_long(a, rt << 16 | rt << 11 | 0x200);
        emit_long(a, or_at);
    } else {
        emit_long(a, (rt | (store ? 0xB820 : 0x9820)) << 16);
        uint32_t w = (rt | (store ? 0xA820 : 0x8820)) << 16 | 3;
        if (!store && a->v->hazards) /* 2.34: the lwl as a load */
            emit_insn(a, w);
        else
            emit_long(a, w);
    }
}

/* asm: op_lco / op_sco: lcopN / scopN rt,operand: an address makes it
 * lwcN / swcN, a register mtcN / mfcN (operands swapped) */
static void op_cop_ls(struct aspsx* a, struct cursor* k, bool store) {
    next(k);
    if (k->c != 'p')
        op_unknown(a);
    a->mem_op = 0;
    cop_unit(a, k, 1);
    a->nocheck = a->v->cop_operands;
    operands_1(a, k);
    align_if_needed(a);
    if (a->op_expr[1]) {
        a->mem_op |= store ? 0xE000 : 0xC000;
        mem_body(a);
        return;
    }
    a->mem_op |= store ? 0x4000 : 0x4080;
    int r = a->op_reg[0];
    a->op_reg[0] = a->op_reg[1];
    a->op_reg[1] = r;
    cop_move_body(a, 0);
}

enum {
    SET_LT = 1,
    SET_GT = 2,
    SET_LE = 4,
    SET_GE = 8,
    SET_EQ = 0x10,
    SET_NE = 0x20
};

/* asm: L04DB8 (2.21): slt and the set macros sgt / sle / sge / seq / sne,
 * each with i (immediate only) and u forms; seq and sne always compare
 * unsigned. Exactly three operands. */
static void set_op(struct aspsx* a, struct cursor* k, int kind) {
    set_alu(a, 0x2A, 0x2800, false, false, IMM_ANY);
    if (*k->p == 'i') {
        a->imm_mode = IMM_REQUIRED;
        k->p++;
    }
    bool u = *k->p == 'u';
    if (u || (kind & (SET_EQ | SET_NE))) {
        a->imm_unsigned = true;
        a->alu_funct = 0x2B;
        a->alu_iop = 0x2C00;
        if (u)
            k->p++;
    }
    operands_2up(a, k);
    align_if_needed(a);
    if (kind != SET_LT)
        macro_check(a);
    if (a->op_expr[0])
        asm_error(a, M_DESTINATION_MUST_BE_A);
    if (a->op_expr[1])
        asm_error(a, M_SOURCE_MUST_BE_A);
    uint32_t rd = (uint32_t)a->op_reg[0];
    uint32_t flip = (rd << 5 | rd | 0x3800) << 16 | 1; /* xori rd,rd,1 */
    if (a->op_expr[2] == 0) {
        if (a->imm_mode == IMM_REQUIRED)
            asm_error(a, M_SOURCE_OPERAND_MUST_BE);
        if (kind & (SET_GT | SET_LE)) {
            int r = a->op_reg[1];
            a->op_reg[1] = a->op_reg[2];
            a->op_reg[2] = r;
        }
        if (kind & (SET_EQ | SET_NE)) {
            emit_rtype(a, 0x26); /* xor rd,rs,rt */
            goto zero_test;
        }
        emit_rtype(a, a->alu_funct);
        if (kind & (SET_LE | SET_GE))
            emit_long(a, flip);
        return;
    }
    size_t e = a->op_expr[2];
    switch (kind) {
    case SET_GE:
        emit_imm16(a, e);
        emit_long(a, flip);
        return;
    case SET_GT: /* the immediate into $at, then slt */
        if (vtype(a, e) == 0) {
            if (!a->at_avail)
                asm_error(a, M_ASSEMBLER_DOES_NOT_HAVE);
            int r0 = a->op_reg[0], r1 = a->op_reg[1];
            a->op_reg[0] = 1;
            a->op_reg[1] = -1;
            a->op_expr[1] = e;
            emit_li(a);
            a->op_reg[0] = r0;
            a->op_reg[1] = r1;
            a->op_reg[2] = 1;
        } else {
            /* the low half reads operand 2's expression, which is a
             * register here: reproduced as the original does */
            tmp_put_expr(a, 0x52, e);
            emit_long(a, 0x3C010000);
            tmp_put_expr(a, 0x54, a->op_expr[1]);
            emit_long(a, 0x24210000);
        }
        a->op_reg[2] = a->op_reg[1];
        a->op_expr[2] = 0;
        a->op_reg[1] = 1;
        emit_rtype(a, a->alu_funct);
        return;
    case SET_LE:
        e = a->op_expr[2] = vs_offset(a, e, 1, 0x2C);
        emit_imm16(a, e);
        return;
    case SET_LT:
        emit_imm16(a, e);
        return;
    default: { /* seq / sne: xori rd,rs,imm */
        uint16_t f = a->alu_funct, i = a->alu_iop;
        a->alu_funct = 0x26;
        a->alu_iop = 0x3800;
        emit_imm16(a, e);
        a->op_expr[2] = 0;
        a->alu_iop = i;
        a->alu_funct = f;
    }
    }
zero_test:
    if (kind & SET_EQ) {
        load_hazard(a, (int)rd);
        emit_long(a, (rd << 5 | rd | 0x2C00) << 16 | 1); /* sltiu rd,rd,1 */
        return;
    }
    a->op_reg[2] = (int)rd; /* sltu rd,$0,rd */
    a->op_reg[1] = 0;
    emit_rtype(a, a->alu_funct);
}

/* the letter handlers */

static void op_a(struct aspsx* a, struct cursor* k) {
    uint16_t w = two(k);
    k->p += 2;
    if (w == W("dd")) { /* add, addu, addi, addiu */
        set_alu(a, 0x20, 0x2000, false, false, IMM_ANY);
        next(k);
        if (k->c == 'i') {
            a->imm_mode = IMM_REQUIRED;
            next(k);
            if (k->c == 'u')
                a->alu_iop = 0x2400;
            else
                k->p--;
        } else if (k->c == 'u') {
            a->alu_funct = 0x21;
            a->alu_iop = 0x2400;
        } else {
            k->p--;
        }
        alu3(a, k);
    } else if (w == W("nd")) { /* and, andi */
        set_alu(a, 0x24, 0x3000, true, false, IMM_ANY);
        next(k);
        if (k->c == 'i')
            a->imm_mode = IMM_REQUIRED;
        else
            k->p--;
        alu3(a, k);
    } else if (a->v->ops_2x && w == W("bs")) {
        op_abs(a, k);
    } else {
        op_unknown(a);
    }
}

static void op_o(struct aspsx* a, struct cursor* k) {
    uint16_t w = two(k);
    k->p += 2;
    if (w == W("ri")) {
        a->alu_iop = 0x3400;
        a->imm_unsigned = true;
        a->imm_negate = false;
        a->imm_mode = IMM_REQUIRED;
    } else if ((w & 0xFF) == 'r') {
        k->p--;
        set_alu(a, 0x25, 0x3400, true, false, IMM_ANY);
    } else {
        op_unknown(a);
    }
    alu3(a, k);
}

static void op_x(struct aspsx* a, struct cursor* k) {
    uint16_t w = two(k);
    k->p += 2;
    if (w != W("or"))
        op_unknown(a);
    set_alu(a, 0x26, 0x3800, true, false, IMM_ANY);
    next(k);
    if (k->c == 'i')
        a->imm_mode = IMM_REQUIRED;
    else
        k->p--;
    alu3(a, k);
}

static void op_n(struct aspsx* a, struct cursor* k) {
    uint16_t w = two(k);
    k->p += 2;
    if (w == W("or")) {
        a->alu_funct = 0x27; /* the immediate op-code is not set */
        a->imm_unsigned = true;
        a->imm_negate = false;
        a->imm_mode = IMM_FORBIDDEN;
        alu3(a, k);
    } else if (w == W("op")) {
        end_operand(a, k);
        align_if_needed(a);
        emit_nop(a);
    } else if (a->v->ops_2x && w == W("eg")) {
        op_neg(a, k);
    } else if (a->v->ops_2x && w == W("ot")) {
        op_not(a, k);
    } else {
        op_unknown(a);
    }
}

static void op_s(struct aspsx* a, struct cursor* k) {
    uint16_t w = two(k);
    k->p += 2;
    if (w == W("ll") || w == W("ra") || w == W("rl")) {
        a->alu_iop = w == W("ll") ? 0 : w == W("ra") ? 3 : 2;
        a->alu_funct = w == W("ll") ? 4 : w == W("ra") ? 7 : 6;
        next(k);
        if (k->c == 'v') {
            a->imm_mode = 0;
        } else {
            k->p--;
            a->imm_mode = IMM_REQUIRED;
        }
        shift3(a, k);
    } else if (a->v->ops_2x && (w == W("lt") || w == W("le") || w == W("gt") ||
                                w == W("ge") || w == W("eq") || w == W("ne"))) {
        set_op(a, k,
               w == W("lt")   ? SET_LT
               : w == W("le") ? SET_LE
               : w == W("gt") ? SET_GT
               : w == W("ge") ? SET_GE
               : w == W("eq") ? SET_EQ
                              : SET_NE);
    } else if (
        a->v->ops_2x && !a->v->macro_warns && w == W("co")) { /* not 2.56 */
        op_cop_ls(a, k, true);
    } else if (w == W("lt")) { /* slt, sltu, slti, sltiu */
        set_alu(a, 0x2A, 0x2800, false, false, IMM_ANY);
        next(k);
        if (k->c == 'i') {
            a->imm_mode = IMM_REQUIRED;
            next(k);
            if (k->c == 'u') {
                a->imm_unsigned = true;
                a->alu_iop = 0x2C00;
            } else {
                k->p--;
                a->alu_iop = 0x2800;
            }
        } else if (k->c == 'u') {
            a->imm_unsigned = true;
            a->alu_funct = 0x2B;
            a->alu_iop = 0x2C00;
        } else {
            k->p--;
        }
        alu3(a, k);
    } else if (w == W("ub")) { /* sub, subu, subi, subiu */
        set_alu(a, 0x22, 0x2000, false, true, IMM_ANY);
        next(k);
        if (k->c == 'i') {
            a->imm_mode = IMM_REQUIRED;
            next(k);
            if (k->c == 'u') {
                a->alu_iop = 0x2400;
            } else {
                k->p--;
                a->alu_iop = 0x2000;
            }
        } else if (k->c == 'u') {
            a->alu_funct = 0x23;
            a->alu_iop = 0x2400;
        } else {
            k->p--;
        }
        alu3(a, k);
    } else if (w == W("wc")) {
        a->mem_op = 0xE000;
        cop_unit(a, k, a->v->fp_regs ? 0 : 1); /* 2.56: lwc0 / swc0 too */
        a->nocheck = a->v->cop_operands;
        cop_mem_kinds(a);
        mem_op(a, k);
    } else if (w == W("wl")) {
        mem(a, k, 0xA800);
    } else if (w == W("wr")) {
        mem(a, k, 0xB800);
    } else if (w == W("ys")) {
        if (k->p[0] == 'c' && k->p[1] == 'a' && k->p[2] == 'l' &&
            k->p[3] == 'l') {
            k->p += 4;
            op_trap(a, k, 0x0C);
        } else {
            k->p += 2;
            if (k->p[-2] == 'c' && k->p[-1] == 'a')
                k->p += 2;
            op_unknown(a);
        }
    } else if ((w & 0xFF) == 'b') {
        k->p--;
        mem(a, k, 0xA000);
    } else if ((w & 0xFF) == 'h') {
        k->p--;
        mem(a, k, 0xA400);
    } else if ((w & 0xFF) == 'w') {
        k->p--;
        mem(a, k, 0xAC00);
    } else {
        op_unknown(a);
    }
}

/* asm: K02FD8 (1.07): li.s / li.d reg,literal: a single or double
 * precision literal loaded with li (a double into reg and reg+1, low word
 * first). No alignment, as in the original. */
static void op_li_float(struct aspsx* a, struct cursor* k) {
    next(k);
    if (k->c != 's' && k->c != 'd')
        op_unknown(a);
    a->li_kind = (uint8_t)k->c;
    next(k);
    if (k->c == 0)
        asm_error(a, M_UNEXPECTED_END_OF_LINE);
    if (k->c != ' ')
        op_unknown(a);
    next(k);
    for (int i = 0; i < 3; i++) {
        a->op_reg[i] = -1;
        a->op_expr[i] = 0;
    }
    a->vs_ptr = 0;
    a->op_expr[0] = parse_operand(a, k, &a->op_reg[0]);
    if (k->c != ',') {
        if (a->v->fp_regs) /* 2.56 (asm op_li_s) */
            asm_error(a, M_EXPECTED_COMMA_AFTER_OPE);
        err_addressing(a);
    }
    next(k);
    a->op_count = 2;
    uint64_t bits;
    bool ok;
    if (a->v->libc_floats) {
        libc_float(k->c, &k->p, a->li_kind == 'd', a->v->strtod_234, &bits);
        ok = true;
    } else if (a->li_kind == 'd') {
        ok = dbl_parse(k->c, &k->p, &a->flt, &bits);
    } else {
        uint32_t b;
        ok = flt_parse(k->c, &k->p, &a->flt, &b);
        bits = b;
    }
    if (!ok)
        asm_error(a, M_ERROR_IN_FLOATING_POINT);
    if (k->p[-1] != 0)
        asm_error(a, M_UNEXPECTED_CHARACTERS_AT);
    for (int half = 0; half < (a->li_kind == 'd' ? 2 : 1); half++) {
        size_t e = a->vs_ptr;
        uint32_t v = (uint32_t)(bits >> (32 * half));
        for (int i = 0; i < 4; i++)
            a->vs[e + i] = (uint8_t)(v >> (8 * i));
        a->vs[e + 4] = 0;
        a->op_expr[1] = e + 5;
        a->op_reg[1] = -1;
        if (half)
            a->op_reg[0]++;
        emit_li(a);
    }
}

static void op_l(struct aspsx* a, struct cursor* k) {
    uint16_t w = two(k);
    k->p += 2;
    /* the original tests all two-character forms first */
    if (w == W("bu"))
        mem(a, k, 0x9000);
    else if (w == W("hu"))
        mem(a, k, 0x9400);
    else if (w == W("ui"))
        op_lui(a, k);
    else if (w == W("wc")) {
        a->mem_op = 0xC000;
        cop_unit(a, k, a->v->fp_regs ? 0 : 1); /* 2.56: lwc0 / swc0 too */
        a->nocheck = a->v->cop_operands;
        cop_mem_kinds(a);
        mem_op(a, k);
        if (a->v->cop2_window && a->cop_unit == 2)
            a->cop2_wait = 2; /* 2.56: a load into cop2 */
    } else if (w == W("wl")) {
        a->nocheck = a->v->cop_operands;
        mem(a, k, 0x8800);
    } else if (w == W("wr")) {
        a->nocheck = a->v->cop_operands;
        mem(a, k, 0x9800);
    } else if (w == W("i.") && a->v->li_float)
        op_li_float(a, k);
    else if (w == W("co") && a->v->ops_2x && !a->v->macro_warns) /* not 2.56 */
        op_cop_ls(a, k, false);
    else if ((w & 0xFF) == 'a') {
        k->p--;
        op_la(a, k);
    } else if ((w & 0xFF) == 'b') {
        k->p--;
        mem(a, k, 0x8000);
    } else if ((w & 0xFF) == 'h') {
        k->p--;
        mem(a, k, 0x8400);
    } else if ((w & 0xFF) == 'i') {
        k->p--;
        op_li(a, k);
    } else if ((w & 0xFF) == 'w') {
        k->p--;
        mem(a, k, 0x8C00);
    } else {
        op_unknown(a);
    }
}

/* asm: op_u_ (2.21): ulh(u), ulw, ush, usw */
static void op_u(struct aspsx* a, struct cursor* k) {
    if (!a->v->ops_2x)
        op_unknown(a);
    uint16_t w = two(k);
    k->p += 2;
    if (w == W("lh") || w == W("lw") || w == W("sh") || w == W("sw"))
        op_unaligned(a, k, (w & 0xFF) == 's', (char)(w >> 8));
    else
        op_unknown(a);
}

/* asm: asm_line's optab dispatch: `k->c` is the first letter */
/* asm: op_t_, op_tlb (2.56): the MIPS I TLB op-codes; anything after a
 * blank is ignored (the MIPS II traps and trunc are not implemented) */
static void op_t(struct aspsx* a, struct cursor* k) {
    if (!a->v->tlb_ops || !(a->isa & 0x0D) || two(k) != W("lb"))
        op_unknown(a);
    k->p += 2;
    uint32_t w = 0x42000000;
    next(k);
    if (k->c == 'p') {
        w |= 8;
    } else if (k->c == 'r') {
        w |= 1;
    } else if (k->c == 'w') {
        next(k);
        if (k->c == 'i')
            w |= 2;
        else if (k->c == 'r')
            w |= 6;
        else
            op_unknown(a);
    } else {
        op_unknown(a);
    }
    next(k);
    if (k->c != ' ' && k->c != 0)
        op_unknown(a);
    align_if_needed(a);
    emit_long(a, w);
}

void op_dispatch(struct aspsx* a, struct cursor* k) {
    switch (k->c) {
    case 'a':
        op_a(a, k);
        break;
    case 'b':
        op_b(a, k);
        break;
    case 'c':
        op_c(a, k);
        break;
    case 'd':
        op_d(a, k);
        break;
    case 'j':
        op_j(a, k);
        break;
    case 'm':
        op_m(a, k);
        break;
    case 'r':
        op_r(a, k);
        break;
    case 'l':
        op_l(a, k);
        break;
    case 'n':
        op_n(a, k);
        break;
    case 'o':
        op_o(a, k);
        break;
    case 's':
        op_s(a, k);
        break;
    case 'x':
        op_x(a, k);
        break;
    case 'u':
        op_u(a, k);
        break;
    case 't':
        op_t(a, k);
        break;
    default:
        op_unknown(a);
    }
}
