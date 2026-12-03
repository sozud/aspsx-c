/*
 * 2.56 op-codes (asm: op_a_ ... op_x_ of 2.56). 2.56 reworked the MIPS I
 * handlers and added the FPU, the MIPS II-IV op-codes (each gated by the
 * MIPS level of -mipsN / -mcpu / .set mipsN) and the R4650's mul / mad.
 * Operand lists take up to four operands, each position allowing a
 * general register, an FP register, or either (asm: D_0A41C ...).
 */
#include <string.h>

#include "aspsx.h"

enum { ISA_I = 1, ISA_II = 2, ISA_III = 4, ISA_IV = 8 };
enum { MIPS2 = ISA_II | ISA_III | ISA_IV, MIPS3 = ISA_III | ISA_IV };
enum { K_GPR = 0, K_FPR = 1, K_ANY = 0xFF }; /* operand kinds */
enum { CPU_4650 = 4650 };
enum { FMT_S = 1, FMT_D = 2, FMT_W = 4, FMT_L = 8 };

#define R0 a->op_reg[0]
#define R1 a->op_reg[1]
#define R2 a->op_reg[2]
#define R3 a->op_reg[3]
#define E0 a->op_expr[0]
#define E1 a->op_expr[1]
#define E2 a->op_expr[2]
#define E3 a->op_expr[3]

static void next(struct cursor* k) { k->c = (uint8_t)*k->p++; }

static uint16_t two(const struct cursor* k) {
    return (uint16_t)((uint8_t)k->p[0] | (uint8_t)k->p[1] << 8);
}
#define W(s) ((uint16_t)((s)[0] | (s)[1] << 8))

/* a register field; -1 (none) is shifted in as the original does */
static uint32_t f(int reg, int shift) { return (uint32_t)reg << shift; }

static bool isa(const struct aspsx* a, unsigned levels) {
    return a->isa & levels;
}

static _Noreturn void unknown(struct aspsx* a) {
    asm_error(a, M_OP_CODE_NOT_RECOGNISED);
}

/* asm: L05A48 */
static _Noreturn void bad_mode(struct aspsx* a) {
    asm_error(a, M_ILLEGAL_ADDRESSING_MODE);
}

/* asm: L0129D: shows the last expression's value, not the one tested */
static _Noreturn void bad_value(struct aspsx* a) {
    a->err_arg[0].v = a->expr_value;
    asm_error(a, M_ILLEGAL_VALUE_L);
}

static void need_at(struct aspsx* a) {
    if (!a->at_avail)
        asm_error(a, M_ASSEMBLER_DOES_NOT_HAVE);
}

/* asm: warn_macro_disabled, warn_multi_word */
static void macro_warns(struct aspsx* a) {
    if (!a->opt_macro)
        warn(a, M_MACRO_EXPANSION_IS_DISAB, 0);
    if (a->movable)
        warn(a, M_MULTI_WORD_INSTRUCTION, 0);
}

static void align(struct aspsx* a) {
    if (a->sect_pc & 3)
        align_long(a);
}

/* asm: check_load_hazard (no load delay from MIPS II on) */
static void hazard(struct aspsx* a, int reg) {
    uint8_t r = (uint8_t)reg;
    if (r && r == a->load_reg && !isa(a, MIPS2))
        emit_nop(a);
}

/* asm: check_fp_load_hazard: FP loads leave their register | 20h */
static void fp_hazard(struct aspsx* a, int reg) {
    if (((uint8_t)reg | 0x20) == a->load_reg && !isa(a, MIPS2))
        emit_nop(a);
}

/* asm: wait_fp_hazard, wait_cop */
static void wait_window(struct aspsx* a, const uint8_t* window) {
    while (*window) {
        if (a->movable)
            warn(a, M_MULTI_WORD_INSTRUCTION, 0);
        emit_nop(a);
    }
}

/* asm: check_not_in_delay */
static void branch_word(struct aspsx* a, uint32_t w) {
    if (a->movable)
        asm_error(a, M_INSTRUCTION_IS_NOT_ALLOW);
    emit_long(a, w);
}

/* asm: emit_insn (2.56): in reorder mode a load (op-code 1x0xxx) records
 * its target; an FPU load as register | 20h, other coprocessors none */
static void emit_insn256(struct aspsx* a, uint32_t w) {
    emit_long(a, w);
    if (!a->opt_reorder || (w & 0xA0000000) != 0x80000000)
        return;
    uint8_t r = w >> 16 & 0x1F;
    if (!a->cop_kind[0])
        a->load_reg = r;
    else if (a->cop_unit == 1)
        a->load_reg = r | 0x20;
}

/* operands */

/* asm: check_reg (2.56) */
static void check_at(struct aspsx* a, unsigned reg) {
    if ((uint8_t)reg == 1 && a->at_avail && !a->cop_kind[a->op_index])
        warn(a, M_USE_OF_AT_REGISTER, 0);
}

static unsigned top_reg(const struct aspsx* a) {
    return a->vs[(ptrdiff_t)a->di - 3] | a->vs[(ptrdiff_t)a->di - 2] << 8;
}

/* asm: parse_operand (2.56): register, (register), expression or
 * expression(register); *reg: the register or -1 */
static size_t operand(struct aspsx* a, struct cursor* k, int* reg) {
    uint8_t* kind = &a->cop_kind[a->op_index];
    vs_new_slot(a);
    bool paren = k->c == '(';
    eval(a, k);
    if (vtype(a, a->di) == 0xFF) {
        unsigned r = top_reg(a);
        if (paren) { /* (register): offset 0 */
            if (r & 0x20)
                asm_error(a, M_ILLEGAL_USE_OF_FLOATING);
            check_at(a, r);
            a->di += 2;
            memset(a->vs + a->di - 5, 0, 5);
            a->vs_ptr = a->di;
            *reg = (int)r;
            return a->di;
        }
        check_at(a, r);
        if (r & 0x20) {
            if (a->cop_unit != 1)
                asm_error(a, M_ILLEGAL_USE_OF_FLOATING);
            if (*kind == K_ANY)
                *kind = K_FPR;
            if (*kind == K_GPR)
                asm_error(a, M_ILLEGAL_USE_OF_FLOATING);
            r &= 0x1F;
        } else {
            if (*kind == K_ANY)
                *kind = K_GPR;
            if (*kind != K_GPR && a->cop_unit == 1)
                asm_error(a, M_OPERAND_MUST_BE_A);
        }
        *reg = (int)r;
        return 0;
    }
    if (k->c != '(') {
        *reg = -1;
        return a->vs_ptr;
    }
    next(k);
    unsigned r = parse_reg(a, k);
    /* 2.86 -c: n($sp) with n unknown or in the caller's frame */
    if (r == 29 && (vtype(a, a->vs_ptr) != 0 ||
                    (int32_t)vconst(a, a->vs_ptr) >= a->frame_size))
        a->shrink_frame = false;
    if (r & 0x20)
        asm_error(a, M_ILLEGAL_USE_OF_FLOATING);
    check_at(a, r);
    if (k->c != ')')
        asm_error(a, M_MISSING_OR_MISPLACED_IN);
    next(k);
    *reg = (int)r;
    return a->vs_ptr;
}

static void clear_operands(struct aspsx* a) {
    for (int i = 0; i < 4; i++) {
        a->op_reg[i] = -1;
        a->op_expr[i] = 0;
    }
    a->vs_ptr = 0;
    a->op_count = 0;
    a->op_index = 0;
}

/* the blank after the op-code */
static void blank(struct aspsx* a, struct cursor* k) {
    next(k);
    if (k->c == 0)
        asm_error(a, M_UNEXPECTED_END_OF_LINE);
    if (k->c != ' ')
        unknown(a);
    next(k);
}

static void end_of_line(struct aspsx* a, const struct cursor* k) {
    if ((uint8_t)k->p[-1] != 0)
        asm_error(a, M_UNEXPECTED_CHARACTERS_AT);
}

/* asm: parse_operands / parse_fp_operands, then the count check of
 * operands_N / opnds_*. `kinds`: four K_* characters. */
static void operands(
    struct aspsx* a, struct cursor* k, int min, int max, const char kinds[4]) {
    for (int i = 0; i < 4; i++)
        a->cop_kind[i] = kinds[i] == 'f'   ? K_FPR
                         : kinds[i] == '?' ? K_ANY
                                           : K_GPR;
    blank(a, k);
    clear_operands(a);
    for (;;) {
        a->op_index = a->op_count;
        a->op_expr[a->op_count] = operand(a, k, &a->op_reg[a->op_count]);
        a->op_count++;
        if (k->c != ',')
            break;
        next(k);
        if (a->op_count >= 4)
            asm_error(a, M_UNEXPECTED_CHARACTERS_AT);
    }
    end_of_line(a, k);
    if (a->op_count < min)
        asm_error(a, M_UNEXPECTED_END_OF_LINE);
    if (a->op_count > max)
        asm_error(a, M_UNEXPECTED_CHARACTERS_AT);
}

/* two operands: the first used twice (asm: opnds_shift, opnds_f23) */
static void repeat_first(struct aspsx* a) {
    if (a->op_count != 2)
        return;
    R2 = R1;
    E2 = E1;
    R1 = R0;
    E1 = E0;
    a->op_count = 3;
}

/* one operand: used twice (asm: opnds_f12, opnds_f1) */
static void repeat_one(struct aspsx* a) {
    if (a->op_count != 1)
        return;
    R1 = R0;
    E1 = E0;
    a->op_count = 2;
}

/* asm: parse_mem_operand: fd, index(base) */
static void mem_operand(struct aspsx* a, struct cursor* k, char kind0) {
    a->cop_kind[0] = kind0 == 'f' ? K_FPR : K_GPR;
    memset(a->cop_kind + 1, K_GPR, 3);
    blank(a, k);
    clear_operands(a);
    E0 = operand(a, k, &R0);
    if (k->c != ',')
        asm_error(a, M_EXPECTED_COMMA_AFTER_OPE);
    for (int n = 1; n <= 2; n++) {
        next(k);
        a->op_index = a->op_count = n;
        eval(a, k);
        if (vtype(a, a->di) != 0xFF)
            bad_mode(a);
        unsigned r = top_reg(a);
        if (r & 0x20)
            asm_error(a, M_ILLEGAL_USE_OF_FLOATING);
        check_at(a, r);
        a->op_reg[n] = (int)r;
        if (k->c != (n == 1 ? '(' : ')'))
            bad_mode(a);
    }
    next(k);
    a->op_count = 3;
    end_of_line(a, k);
}

/* encoders */

/* asm: emit_rtype: rd = R0, rs = R1, rt = R2 */
static void rtype(struct aspsx* a, uint32_t funct) {
    hazard(a, R1);
    hazard(a, R2);
    emit_long(a, funct | f(R0, 11) | f(R1, 21) | f(R2, 16));
}

/* asm: M03263: rt = R0, rs = R1, a 16-bit immediate from `e` (alu_iop);
 * a constant that does not fit goes through $at */
static void imm16(struct aspsx* a, size_t e) {
    hazard(a, R1);
    uint32_t op = (f(R1, 5) | (uint32_t)R0 | a->alu_iop) << 16;
    if (vtype(a, e) != 0) {
        if (a->imm_negate) {
            a->di = e;
            vs_binop(a, 0x2E);
            e = E2 = a->di;
        }
        tmp_put_expr(a, a->imm_unsigned ? 0x1C : 0x1E, e);
        emit_long(a, op);
        return;
    }
    uint32_t v = vconst(a, e);
    uint32_t x = a->imm_unsigned ? (uint16_t)v : (uint32_t)(int32_t)(int16_t)v;
    if (x == v) {
        if (a->imm_negate) /* after the range check */
            x = -x;
        uint32_t w = op | (uint16_t)x;
        if (a->shrink_frame && w >> 16 == 0x27BD) /* addiu $sp,$sp,n */
            frame_addiu(a, w);
        emit_long(a, w);
        return;
    }
    need_at(a);
    macro_warns(a);
    int r0 = R0, r1 = R1;
    R0 = 1;
    R1 = -1;
    E1 = e;
    emit_li(a);
    R0 = r0;
    R1 = r1;
    R2 = 1;
    rtype(a, a->alu_funct);
}

/* asm: emit_imm16 */
static void imm16_plain(struct aspsx* a, size_t e) {
    a->imm_negate = false;
    imm16(a, e);
}

static void set_alu(struct aspsx* a, uint32_t funct, uint32_t iop, bool unsig,
                    bool negate, uint8_t mode) {
    a->alu_funct = funct;
    a->alu_iop = (uint16_t)iop;
    a->imm_unsigned = unsig;
    a->imm_negate = negate;
    a->imm_mode = mode;
}

/* asm: L02F3C: rd, rs, rt or immediate (two operands: rd = rs) */
static void alu3(struct aspsx* a, struct cursor* k) {
    operands(a, k, 2, 3, "rrrr");
    repeat_first(a);
    align(a);
    if (E0)
        asm_error(a, M_DESTINATION_MUST_BE_A);
    if (E1)
        asm_error(a, M_SOURCE_MUST_BE_A);
    if (!E2) {
        if (a->imm_mode == IMM_REQUIRED)
            asm_error(a, M_SOURCE_OPERAND_MUST_BE);
        rtype(a, a->alu_funct);
        return;
    }
    if (a->imm_mode == IMM_FORBIDDEN)
        asm_error(a, M_SOURCE_MUST_NOT_BE);
    imm16(a, E2);
}

/* `add` / `addi` / `addiu` / `addu` and the d... forms */
static void alu_add(struct aspsx* a, struct cursor* k, uint32_t funct,
                    uint32_t iop, bool negate) {
    set_alu(a, funct, iop, false, negate, IMM_ANY);
    next(k);
    if (k->c == 'i') {
        a->imm_mode = IMM_REQUIRED;
        next(k);
        if (k->c == 'u') {
            a->alu_iop = (uint16_t)(iop | 0x0400);
            if (a->v->imm_reg_op) /* a large immediate: addu, not add */
                a->alu_funct = funct + 1;
        } else {
            k->p--;
            a->alu_iop = (uint16_t)iop;
        }
    } else if (k->c == 'u') {
        a->alu_funct = funct + 1;
        a->alu_iop = (uint16_t)(iop | 0x0400);
    } else {
        k->p--;
    }
    alu3(a, k);
}

/* a shift amount: 4Ch patch for an expression, else 0-31 in place */
static uint32_t shift_amount(struct aspsx* a, size_t e) {
    if (vtype(a, e) != 0) {
        tmp_put_expr(a, 0x4C, e);
        return 0;
    }
    uint32_t v = vconst(a, e);
    if (v > 0x1F)
        bad_value(a);
    return v << 6;
}

/* asm: L04CC7: sll / srl / sra (and ...v, the d... forms): rd, rt, sa or
 * rs; alu_iop: the immediate form's function */
static void shift(struct aspsx* a, struct cursor* k) {
    operands(a, k, 2, 3, "rrrr");
    repeat_first(a);
    align(a);
    if (E0 || E1)
        bad_mode(a);
    if (!E2) {
        hazard(a, R1);
        hazard(a, R2);
        emit_long(a, f(R0, 11) | a->alu_funct | f(R2, 21) | f(R1, 16));
        return;
    }
    if (a->imm_mode == 0)
        bad_mode(a);
    hazard(a, R1);
    uint32_t sa = shift_amount(a, E2);
    emit_long(a, sa | f(R0, 11) | a->alu_iop | f(R1, 16));
}

/* asm: N4053E3: dsll32 / dsrl32 / dsra32 */
static void shift32(struct aspsx* a, struct cursor* k, uint32_t funct) {
    a->alu_iop = (uint16_t)funct;
    operands(a, k, 2, 3, "rrrr");
    repeat_first(a);
    align(a);
    if (E0 || E1 || R2 != -1)
        bad_mode(a);
    hazard(a, R1);
    uint32_t sa = shift_amount(a, E2);
    emit_long(a, sa | f(R0, 11) | a->alu_iop | f(R1, 16));
}

/* asm: dshift_emit (2.67): dsll / dsrl / dsra; a constant 32..63 makes
 * the *32 form */
static void dshift(struct aspsx* a, struct cursor* k, uint32_t funct32) {
    operands(a, k, 2, 3, "rrrr");
    repeat_first(a);
    align(a);
    if (E0 || E1)
        bad_mode(a);
    if (!E2) {
        hazard(a, R1);
        hazard(a, R2);
        emit_long(a, f(R0, 11) | a->alu_funct | f(R2, 21) | f(R1, 16));
        return;
    }
    if (R2 != -1)
        bad_mode(a);
    hazard(a, R1);
    uint32_t sa = 0;
    if (vtype(a, E2) != 0) {
        tmp_put_expr(a, 0x4C, E2);
    } else {
        uint32_t v = vconst(a, E2);
        if (v > 0x3F)
            bad_value(a);
        if (v > 0x1F) {
            a->alu_iop = (uint16_t)funct32;
            v -= 32;
        }
        sa = v << 6;
    }
    emit_long(a, sa | f(R0, 11) | a->alu_iop | f(R1, 16));
}

/* `sll` / `srl` / `sra` + v; the d... forms (`dsll32` ...) */
static void shift_op(struct aspsx* a, struct cursor* k, uint32_t iop,
                     uint32_t funct, uint32_t funct32) {
    a->alu_iop = (uint16_t)iop;
    a->alu_funct = funct;
    next(k);
    if (k->c == 'v') {
        a->imm_mode = 0;
    } else if (funct32 && k->c == '3') {
        next(k);
        if (k->c != '2')
            unknown(a);
        shift32(a, k, funct32);
        return;
    } else if (funct32 && a->v->dshift32) {
        k->p--;
        dshift(a, k, funct32);
        return;
    } else {
        k->p--;
        a->imm_mode = IMM_REQUIRED;
    }
    shift(a, k);
}

/* branches */

/* asm: L032BE: rs = R0, rt = R1, target E2, op-code in mem_op */
static void branch(struct aspsx* a) {
    hazard(a, R0);
    hazard(a, R1);
    a->di = E2;
    push_branch_base(a);
    vs_push(a, 4);
    vs_binop(a, 0x32);
    E2 = a->di;
    a->mem_op |= f(R0, 5) | (uint32_t)R1;
    spill_buffers_at(a, 0x7C00); /* asm: branch_far_mark */
    tmp_put_expr(a, 0x1E, a->di);
    branch_word(a, a->mem_op << 16);
    a->move_two = true;
    fill_delay(a);
}

/* asm: N4042DD: b, bal */
static void branch_always(struct aspsx* a, struct cursor* k, uint32_t op) {
    a->mem_op = op;
    operands(a, k, 1, 1, "rrrr");
    align(a);
    if (R0 != -1)
        bad_mode(a);
    E2 = E0;
    R0 = R1 = 0;
    branch(a);
}

/* asm: L03527: rs, target */
static void branch_zero(struct aspsx* a, struct cursor* k) {
    operands(a, k, 2, 2, "rrrr");
    align(a);
    if (E0 || R1 != -1)
        bad_mode(a);
    E2 = E1;
    R1 = 0;
    branch(a);
}

static bool is_const(const struct aspsx* a, size_t e, uint32_t v) {
    return vtype(a, e) == 0 && vconst(a, e) == v;
}

/* asm: L03341: beq / bne (and ...l): rs, rt or a constant, target */
static void branch_eq(struct aspsx* a, struct cursor* k) {
    operands(a, k, 3, 3, "rrrr");
    align(a);
    if (E0 || R2 != -1)
        bad_mode(a);
    if (E1) {
        if (R1 != -1)
            bad_mode(a);
        if (is_const(a, E1, 0)) {
            R1 = 0;
            E1 = 0;
        } else {
            need_at(a);
            macro_warns(a);
            int r0 = R0;
            R0 = 1;
            emit_li(a);
            R0 = r0;
            R1 = 1;
        }
    }
    branch(a);
}

/* asm: L0340F: bgt / bge / ble / blt (u): against 0 the zero form, else
 * slt(i)(u) $at then beq / bne $at,$0 */
static void branch_cmp(struct aspsx* a, struct cursor* k, uint32_t funct,
                       uint32_t op, uint32_t zero_op, bool swap) {
    bool unsig = funct == 0x2B;
    a->alu_funct = funct;
    a->alu_iop = unsig ? 0x2C00 : 0x2800;
    a->mem_op = op;
    a->zero_op = zero_op;
    a->branch_swap = swap;
    a->imm_unsigned = unsig;
    operands(a, k, 3, 3, "rrrr");
    align(a);
    if (a->zero_op != 0xFFFFFFFF &&
        (R1 == -1 ? is_const(a, E1, 0) : !E1 && R1 == 0)) {
        a->mem_op = a->zero_op;
        E1 = 0;
        R1 = 0;
        branch(a);
        return;
    }
    need_at(a);
    macro_warns(a);
    if (E0 || R2 != -1)
        bad_mode(a);
    if (!E1) {
        if (a->branch_swap) {
            int t = R0;
            R0 = R1;
            R1 = t;
        }
        hazard(a, R0);
        hazard(a, R1);
        emit_long(a, (a->alu_funct | 0x800) | (f(R0, 5) | (uint32_t)R1) << 16);
    } else {
        if (R1 != -1)
            bad_mode(a);
        a->di = E1;
        if (a->branch_swap) { /* rs > imm as !(rs < imm + 1) */
            a->mem_op ^= 0x400;
            vs_push(a, 1);
            vs_binop(a, 0x2C);
        }
        R1 = R0;
        R0 = 1;
        if (a->v->set_imm_sign) /* even for the signed forms */
            a->imm_unsigned = true;
        imm16_plain(a, a->di);
    }
    R0 = 1;
    R1 = 0;
    branch(a);
}

/* `bgez` / `bltz` (+l, al, all): `op` is the bgez / bltz form */
static void branch_gez(struct aspsx* a, struct cursor* k, uint32_t op) {
    if (isa(a, MIPS2) && *k->p == 'l') {
        k->p++;
        a->mem_op = op | 2;
    } else {
        a->mem_op = op;
        if (k->p[0] == 'a' && k->p[1] == 'l') {
            k->p += 2;
            if (isa(a, MIPS2) && *k->p == 'l') {
                k->p++;
                a->mem_op = op | 0x12;
            } else {
                a->mem_op = op | 0x10;
            }
        }
    }
    branch_zero(a, k);
}

/* `bgtz` / `blez` (+l) */
static void branch_gtz(struct aspsx* a, struct cursor* k, uint32_t op) {
    a->mem_op = op;
    if (isa(a, MIPS2) && *k->p == 'l') {
        k->p++;
        a->mem_op = op | 0x4000;
    }
    branch_zero(a, k);
}

/* asm: L0376F: break, syscall: (expr & FFFFFh) << 6 | function. A
 * symbolic code is recorded from before those operations (reproduced). */
static void trap(struct aspsx* a, struct cursor* k, uint32_t funct) {
    a->mem_op = funct;
    operands(a, k, 1, 1, "rrrr");
    align(a);
    if (R0 != -1)
        bad_mode(a);
    a->di = E0;
    vs_push(a, 0x000FFFFF);
    vs_binop(a, 0x34);
    vs_push(a, 6);
    vs_binop(a, 0x3A);
    vs_push(a, a->mem_op);
    vs_binop(a, 0x36);
    uint32_t w = 0;
    if (vtype(a, a->di) != 0)
        tmp_put_expr(a, 0x10, a->vs_ptr);
    else
        w = vconst(a, a->di);
    emit_long(a, w);
}

/* asm: op_bc, op_bcf: bcNf / bcNt (+l; MIPS IV: [cc,] target) */
static void branch_cop(struct aspsx* a, struct cursor* k, uint16_t w) {
    unsigned n = (unsigned)(w >> 8) - '0';
    a->mem_op = 0x41000000;
    if (n > 3)
        unknown(a);
    a->cop_unit = (uint8_t)n;
    a->mem_op |= n << 26;
    next(k);
    if (k->c == 't')
        a->mem_op |= 0x10000;
    else if (k->c != 'f')
        unknown(a);
    if (isa(a, MIPS2) && *k->p == 'l') {
        k->p++;
        a->mem_op |= 0x20000;
    }
    if (isa(a, ISA_IV)) {
        operands(a, k, 1, 2, "rrrr");
        align(a);
        if (a->op_count == 2) {
            if (R0 != -1 || vtype(a, E0) != 0)
                bad_mode(a);
            uint32_t cc = vconst(a, E0);
            if (cc > 7)
                bad_value(a);
            a->mem_op |= cc << 18;
            R0 = R1;
            R1 = -1;
            E0 = E1;
            E1 = 0;
        }
    } else {
        operands(a, k, 1, 1, "rrrr");
        align(a);
    }
    if (R0 != -1)
        bad_mode(a);
    if (a->cop_unit == 1)
        wait_window(a, &a->fp_wait);
    a->di = E0;
    push_branch_base(a);
    vs_push(a, 4);
    vs_binop(a, 0x32);
    E0 = a->di;
    spill_buffers_at(a, 0x7C00); /* asm: branch_far_mark */
    tmp_put_expr(a, 0x1E, a->di);
    branch_word(a, a->mem_op);
    a->move_two = true;
    fill_delay(a);
}

static void op_b(struct aspsx* a, struct cursor* k, uint16_t w) {
    if (w == W("eq") || w == W("ne")) {
        bool eq = w == W("eq");
        a->mem_op = eq ? 0x1000 : 0x1400;
        next(k);
        if (k->c == 'z') {
            if (eq) { /* beqzl: in any MIPS mode */
                next(k);
                if (k->c == 'l')
                    a->mem_op = 0x5000;
                else
                    k->p--;
            }
            branch_zero(a, k);
            return;
        }
        if (isa(a, MIPS2) && k->c == 'l')
            a->mem_op |= 0x4000;
        else
            k->p--;
        branch_eq(a, k);
    } else if (w == W("gt") || w == W("ge") || w == W("le") || w == W("lt")) {
        bool gt = w == W("gt"), ge = w == W("ge"), le = w == W("le");
        next(k);
        if (k->c == 'z') {
            if (ge || w == W("lt"))
                branch_gez(a, k, ge ? 0x401 : 0x400);
            else
                branch_gtz(a, k, gt ? 0x1C00 : 0x1800);
            return;
        }
        uint32_t op = gt || w == W("lt") ? 0x1400 : 0x1000;
        bool swap = gt || le;
        if (k->c == 'u') {
            branch_cmp(a, k, 0x2B, op, 0xFFFFFFFF, swap);
            return;
        }
        k->p--;
        branch_cmp(a, k, 0x2A, op,
                   gt   ? 0x1C00
                   : ge ? 0x401
                   : le ? 0x1800
                        : 0x400,
                   swap);
    } else if (w == W("al")) {
        branch_always(a, k, 0x411);
    } else if (w == W("re")) {
        uint16_t w2 = two(k);
        k->p += 2;
        if (w2 != W("ak"))
            unknown(a);
        trap(a, k, 0x0D);
    } else if ((w & 0xFF) == 'c') {
        branch_cop(a, k, w);
    } else {
        k->p -= 2;
        branch_always(a, k, 0x401);
    }
}

/* jumps */

/* 2.77: jr / jalr forget the last record (2.67: wait_hilo moved it) */
static void jump_no_rec(struct aspsx* a) {
    if (a->v->jr_no_rec)
        a->move_rec = NO_REC;
}

/* asm: L03BDE: jr rs */
static void jump_reg(struct aspsx* a) {
    hazard(a, R0);
    branch_word(a, f(R0, 21) | 8);
    a->move_two = false;
    fill_delay(a);
    jump_no_rec(a);
}

/* asm: L03AEE: j / jal to E0 */
static void jump_target(struct aspsx* a) {
    tmp_put_expr(a, 0x4A, E0);
    branch_word(a, a->mem_op << 16);
    a->move_two = false;
    fill_delay(a);
}

/* asm: L03B67: jalr [rd,] rs */
static void jalr_body(struct aspsx* a) {
    uint32_t w;
    if (E0)
        bad_mode(a);
    if (a->op_count == 1) {
        hazard(a, R0);
        if (R0 == 31)
            asm_error(a, M_REGISTER_OPERANDS_MUST_D);
        w = f(R0, 21) | 0xF809;
    } else {
        if (E1)
            bad_mode(a);
        hazard(a, R1);
        if (R0 == R1)
            asm_error(a, M_REGISTER_OPERANDS_MUST_D);
        w = f(R0, 11) | 9 | f(R1, 21);
    }
    branch_word(a, w);
    a->move_two = false;
    fill_delay(a);
    jump_no_rec(a);
}

static void op_j(struct aspsx* a, struct cursor* k, uint16_t w) {
    if (w == W("al")) {
        next(k);
        if (k->c == 'r') {
            operands(a, k, 1, 2, "rrrr");
            align(a);
            jalr_body(a);
            return;
        }
        k->p--;
        a->mem_op = 0x0C00;
        operands(a, k, 1, 2, "rrrr");
        align(a);
        if (a->op_count == 2 || !E0) {
            jalr_body(a);
            return;
        }
        if (R0 != -1)
            bad_mode(a);
        jump_target(a);
    } else if ((w & 0xFF) == 'r') {
        k->p--;
        operands(a, k, 1, 1, "rrrr");
        align(a);
        if (E0)
            bad_mode(a);
        jump_reg(a);
    } else {
        a->mem_op = 0x0800;
        k->p -= 2;
        operands(a, k, 1, 1, "rrrr");
        align(a);
        if (!E0) {
            jump_reg(a);
            return;
        }
        if (R0 != -1)
            bad_mode(a);
        jump_target(a);
    }
}

/* FPU */

/* asm: parse_fmt_sd: ".s" / ".d" / ".w" / ".l" (MIPS III) as allowed by
 * `fmts` */
static void fmt(struct aspsx* a, struct cursor* k, unsigned fmts) {
    next(k);
    if (k->c != '.')
        unknown(a);
    next(k);
    unsigned bit =
        k->c == 's'                    ? FMT_S
        : k->c == 'd'                  ? FMT_D
        : k->c == 'w'                  ? FMT_W
        : k->c == 'l' && isa(a, MIPS3) ? FMT_L
                                       : 0;
    if (!(bit & fmts))
        unknown(a);
    static const uint32_t field[] = {
        0, 0x2000000, 0x2200000, 0, 0x2800000, 0, 0, 0, 0x2A00000};
    a->mem_op |= field[bit];
}

/* asm: N404185: op.fmt fd, fs (one operand: fd = fs) */
static void fp2_body(struct aspsx* a) {
    align(a);
    if (E0 || E1)
        bad_mode(a);
    fp_hazard(a, R1);
    emit_long(a, a->mem_op | f(R0, 6) | f(R1, 11));
}

static void fp2(struct aspsx* a, struct cursor* k, uint32_t op, unsigned fmts) {
    a->mem_op = op;
    fmt(a, k, fmts);
    a->cop_unit = 1;
    operands(a, k, 1, 2, "ffrr");
    repeat_one(a);
    fp2_body(a);
}

/* asm: N4041F6: op.fmt fd, fs, ft (two operands: fd = fs) */
static void fp3(struct aspsx* a, struct cursor* k, uint32_t op) {
    a->mem_op = op;
    fmt(a, k, FMT_S | FMT_D);
    a->cop_unit = 1;
    operands(a, k, 2, 3, "fffr");
    repeat_first(a);
    align(a);
    if (E0 || E1 || E2)
        bad_mode(a);
    fp_hazard(a, R1);
    fp_hazard(a, R2);
    emit_long(a, a->mem_op | f(R0, 6) | f(R1, 11) | f(R2, 16));
}

/* asm: fp_rtype2: fs, ft */
static void fp_rtype2(struct aspsx* a) {
    if (E0 || E1)
        bad_mode(a);
    fp_hazard(a, R0);
    fp_hazard(a, R1);
    emit_long(a, a->mem_op | f(R0, 11) | f(R1, 16));
}

/* asm: parse_fp_cond */
static uint32_t fp_cond(struct aspsx* a, struct cursor* k) {
    next(k);
    switch (k->c) {
    case 'e':
        next(k);
        if (k->c == 'q')
            return 2;
        break;
    case 'f':
        return 0;
    case 'l':
        next(k);
        if (k->c == 'e')
            return 0x0E;
        if (k->c == 't')
            return 0x0C;
        break;
    case 'n':
        next(k);
        if (k->c != 'g')
            break;
        next(k);
        if (k->c == 'e')
            return 0x0D;
        if (k->c == 't')
            return 0x0F;
        if (k->c == 'l') {
            next(k);
            if (k->c == 'e')
                return 9;
            k->p--;
            return 0x0B;
        }
        break;
    case 'o':
        next(k);
        if (k->c != 'l')
            break;
        next(k);
        if (k->c == 'e')
            return 6;
        if (k->c == 't')
            return 4;
        break;
    case 's':
        next(k);
        if (k->c == 'e') {
            next(k);
            if (k->c == 'q')
                return 0x0A;
        } else if (k->c == 'f') {
            return 8;
        }
        break;
    case 'u':
        next(k);
        if (k->c == 'e') {
            next(k);
            if (k->c == 'q')
                return 3;
        } else if (k->c == 'l') {
            next(k);
            if (k->c == 'e')
                return 7;
            if (k->c == 't')
                return 5;
        } else if (k->c == 'n') {
            return 1;
        }
        break;
    }
    unknown(a);
}

/* asm: N404F60: c.cond.fmt fs, ft (MIPS IV: [cc,] fs, ft); opens the FP
 * condition window */
static void fp_compare(struct aspsx* a, struct cursor* k) {
    k->p--;
    a->mem_op = 0x44000030;
    a->mem_op |= fp_cond(a, k);
    fmt(a, k, FMT_S | FMT_D);
    a->cop_unit = 1;
    if (isa(a, ISA_IV)) {
        operands(a, k, 2, 3, "fffr");
        align(a);
        if (a->op_count == 3) {
            if (R0 != -1 || vtype(a, E0) != 0)
                bad_mode(a);
            uint32_t cc = vconst(a, E0);
            if (cc > 7)
                bad_value(a);
            a->mem_op |= cc << 8;
            R0 = R1;
            E0 = E1;
            R1 = R2;
            E1 = E2;
            R2 = -1;
            E2 = 0;
            fp_rtype2(a);
            return;
        }
    } else {
        operands(a, k, 2, 2, "ffrr");
        align(a);
    }
    fp_rtype2(a);
    if (!isa(a, ISA_IV))
        a->fp_wait = 1;
}

/* asm: N408337: trunc / round / ceil / floor .w / .l. MIPS III does it in
 * one instruction; MIPS I / II (and the u forms) through the FCSR rounding
 * mode: fd, fs, rt (two operands: fd = fs) with `mode_or` / `mode_xor` */
static void fp_round(struct aspsx* a, struct cursor* k, uint32_t op,
                     uint32_t cvt, uint16_t mode_or, uint16_t mode_xor) {
    a->mem_op = op;
    a->alu_funct = cvt;
    fmt(a, k, FMT_S | FMT_D);
    a->alu_funct |= a->mem_op & 0x3E00000;
    a->cop_unit = 1;
    operands(a, k, 1, 3, "f?rr");
    align(a);
    if (isa(a, MIPS3) && !a->imm_unsigned) {
        repeat_one(a);
        a->op_count = 2;
        if (E0 || E1)
            bad_mode(a);
        fp_hazard(a, R1);
        emit_long(a, a->mem_op | f(R0, 6) | f(R1, 11));
        return;
    }
    if (a->op_count == 1)
        bad_mode(a);
    if (a->op_count != 3) {
        if (a->cop_kind[1] != K_GPR)
            bad_mode(a);
        R2 = R1;
        E2 = E1;
        R1 = R0;
        E1 = E0;
    }
    need_at(a);
    macro_warns(a);
    emit_long(a, f(R2, 16) | 0x4440F800); /* cfc1 rt,$31 */
    if (mode_or == 0) {
        if (a->imm_unsigned)
            mode_xor ^= 0x0F80;
        emit_long(a, 0x20010000 | mode_xor); /* addi $at,$0,x */
        emit_long(a, f(R2, 16) | 0x200824);  /* and $at,$at,rt */
    } else {
        if (a->imm_unsigned) {
            mode_or |= 0x0F80;
            mode_xor |= 0x0F80;
        }
        emit_nop(a);
        emit_long(a, f(R2, 21) | 0x34010000 | mode_or); /* ori $at,rt,x */
        if (mode_xor)
            emit_long(a, 0x38210000 | mode_xor); /* xori $at,$at,x */
    }
    emit_long(a, 0x44C1F800); /* ctc1 $at,$31 */
    emit_nop(a);
    emit_long(a, (f(R1, 5) | (uint32_t)R0) << 6 | a->alu_funct);
    emit_long(a, f(R2, 16) | 0x44C0F800); /* ctc1 rt,$31 */
    if (!isa(a, ISA_IV))
        a->fp_wait = 2;
}

/* "trunc" ... after their names: [u] then .w / .l (MIPS III) */
static void fp_round_op(struct aspsx* a, struct cursor* k, uint32_t op_w,
                        uint32_t op_l, uint16_t mode_or, uint16_t mode_xor) {
    if (*k->p == 'u') {
        a->imm_unsigned = true;
        k->p++;
    }
    uint16_t w = two(k);
    k->p += 2;
    if (isa(a, MIPS3) && w == W(".l"))
        fp_round(a, k, op_l, 0x44000025, mode_or, mode_xor);
    else if (w == W(".w"))
        fp_round(a, k, op_w, 0x44000024, mode_or, mode_xor);
    else
        unknown(a);
}

/* asm: op_madd: madd / msub / nmadd / nmsub .s / .d fd, fr, fs, ft (three
 * operands: fr = fd) */
static void fp_madd(struct aspsx* a, struct cursor* k, uint32_t op) {
    a->mem_op = op;
    uint16_t w = two(k);
    k->p += 2;
    if (w == W(".d"))
        a->mem_op |= 1;
    else if (w != W(".s"))
        unknown(a);
    a->cop_unit = 1;
    operands(a, k, 3, 4, "ffff");
    if (a->op_count == 3) {
        R3 = R2;
        E3 = E2;
        R2 = R1;
        E2 = E1;
        R1 = R0;
        E1 = E0;
        a->op_count = 4;
    }
    align(a);
    if (E0 || E1 || E2 || E3)
        bad_mode(a);
    fp_hazard(a, R1);
    fp_hazard(a, R2);
    fp_hazard(a, R3);
    emit_long(a, a->mem_op | f(R0, 6) | f(R1, 21) | f(R2, 11) | f(R3, 16));
}

/* coprocessor moves and memory */

/* the unit digit of a coprocessor op-code: ORs unit << 10 into mem_op */
static unsigned cop_unit(struct aspsx* a, struct cursor* k) {
    next(k);
    unsigned n = (unsigned)(k->c - '0');
    if (n > 3)
        unknown(a);
    a->cop_unit = (uint8_t)n;
    a->mem_op |= n << 10;
    return n;
}

/* asm: op_mfc / op_mtc: rt, fs (the target counts as loaded in reorder
 * mode); mtc2 opens the cop2 window */
static void cop_move(struct aspsx* a, struct cursor* k, uint32_t op) {
    a->mem_op = op;
    unsigned unit = cop_unit(a, k);
    bool to = op & 0x80;
    operands(a, k, 2, 2, "rfrr");
    align(a);
    if (E0 || E1)
        bad_mode(a);
    if (to)
        hazard(a, R0);
    else if (unit == 1)
        fp_hazard(a, R1);
    emit_long(a, ((uint32_t)R0 | a->mem_op) << 16 | f(R1, 11));
    if (!isa(a, ISA_IV) && a->opt_reorder) {
        if (!to)
            a->load_reg = (uint8_t)R0;
        else if (unit == 1)
            a->load_reg = (uint8_t)R1 | 0x20;
    }
    if (unit == 2 && to)
        a->cop2_wait = 2;
}

/* asm: op_cfc / op_ctc (L03811): rt, rd (no FP register: the unit is
 * FFh); ctc1 to $31 opens the FP window, ctc2 the cop2 one */
static void cop_control(struct aspsx* a, struct cursor* k, uint32_t op) {
    a->mem_op = op;
    cop_unit(a, k);
    a->cop_unit = 0xFF;
    operands(a, k, 2, 2, "rfrr");
    align(a);
    if (E0 || E1)
        bad_mode(a);
    bool to = a->mem_op & 0x80;
    if (to)
        hazard(a, R0);
    emit_long(a, ((uint32_t)R0 | a->mem_op) << 16 | f(R1, 11));
    if (!to)
        a->load_reg = (uint8_t)R0;
    else if ((a->mem_op & 0xFFE0) == 0x44C0 && R1 == 31 && !isa(a, ISA_IV))
        a->fp_wait = 2;
    if ((a->mem_op & 0xFFE0) == 0x48C0)
        a->cop2_wait = 2;
}

/* asm: op_dmf / op_dmt: dmfc1 / dmtc1 rt, fs */
static void cop_dmove(struct aspsx* a, struct cursor* k, uint32_t op) {
    uint16_t w = two(k);
    k->p += 2;
    if (w != W("c1"))
        unknown(a);
    a->cop_unit = 1;
    operands(a, k, 2, 2, "rfrr");
    align(a);
    if (E0 || E1)
        bad_mode(a);
    if (op & 0x800000)
        hazard(a, R0);
    fp_hazard(a, R1);
    emit_long(a, op | f(R0, 16) | f(R1, 11));
}

/* asm: op_cop: copN function (or cN) */
static void op_cop(struct aspsx* a, struct cursor* k) {
    a->mem_op = 0x4200;
    cop_unit(a, k);
    next(k);
    if (k->c != ' ')
        unknown(a);
    align(a);
    next(k);
    a->vs_ptr = 0;
    eval_expr(a, k);
    end_of_line(a, k);
    uint32_t w = 0;
    if (a->expr_known) {
        if (a->expr_value & 0xFE000000)
            bad_value(a);
        w = a->expr_value | a->mem_op << 16;
    } else {
        a->di = a->vs_ptr;
        vs_push(a, 0x01FFFFFF);
        vs_binop(a, 0x34);
        vs_push(a, a->mem_op << 16);
        vs_binop(a, 0x2C);
        tmp_put_expr(a, 0x10, a->di);
    }
    if (a->cop_unit == 2)
        wait_window(a, &a->cop2_wait);
    emit_long(a, w);
}

/* a store reads rt (an FP register only for unit 1) */
static void store_hazard(struct aspsx* a) {
    if (!(a->mem_op & 0x2000))
        return;
    if (!a->cop_kind[0])
        hazard(a, R0);
    else if (a->cop_unit == 1)
        fp_hazard(a, R0);
}

/* asm: cop_load_store: rt, offset(base) or rt, address */
static void load_store(struct aspsx* a) {
    if (E0 || !E1)
        bad_mode(a);
    size_t e = E1;
    uint32_t rt = (uint32_t)R0, op = a->mem_op;
    if (R1 != -1) {
        if (a->v->hilo && vtype(a, e) == 0x1C) { /* %lo(x)(base) */
            store_hazard(a);
            hazard(a, R1);
            tmp_put_expr(a, 0x54, e - 1);
            emit_insn256(a, (f(R1, 5) | rt | op) << 16);
            return;
        }
        if (vtype(a, e) != 0) {
            need_at(a);
            macro_warns(a);
            tmp_put_expr(a, 0x52, e);
            emit_long(a, 0x3C010000);
            emit_long(a, f(R1 | 0x20, 16) | 0x0821); /* addu $at,base,$at */
            tmp_put_expr(a, 0x54, e);
            emit_insn256(a, (0x20 | rt | op) << 16);
            return;
        }
        uint32_t v = vconst(a, e);
        if (!fits16s(v)) {
            need_at(a);
            macro_warns(a);
            emit_long(a, 0x3C010000 | (uint16_t)((v + 0x8000) >> 16));
            emit_long(a, 0x10821 | f(R1, 21));
            R1 = 1;
        }
        store_hazard(a);
        hazard(a, R1);
        emit_insn256(a, (f(R1, 5) | rt | op) << 16 | (uint16_t)v);
        return;
    }
    if (vtype(a, e) == 0 && fits16s(vconst(a, e))) {
        store_hazard(a);
        emit_insn256(a, (rt | op) << 16 | (uint16_t)vconst(a, e));
        return;
    }
    if (gp_relative(a, e)) {
        store_hazard(a);
        hazard(a, 28);
        if (a->v->gprel) { /* 2.77: GPREL16 of the address */
            tmp_put_expr(a, 0x64, e);
        } else {
            gp_offset(a, e);
            tmp_put_expr(a, 0x1E, e + 4);
        }
        emit_insn256(a, (0x380 | rt | op) << 16);
        return;
    }
    macro_warns(a);
    if ((op >> 8 & 0x60) || (op >> 8 & 0x0C) == 8) { /* through $at */
        need_at(a);
        tmp_put_expr(a, 0x52, e);
        emit_long(a, 0x3C010000);
        tmp_put_expr(a, 0x54, e);
        emit_insn256(a, (0x20 | rt | op) << 16);
        return;
    }
    tmp_put_expr(a, 0x52, e); /* a load through its own register */
    emit_long(a, (rt | 0x3C00) << 16);
    tmp_put_expr(a, 0x54, e);
    emit_insn256(a, (rt << 5 | rt | op) << 16);
}

/* asm: L03FC3: lb ... sd */
static void mem(struct aspsx* a, struct cursor* k, uint32_t op) {
    a->mem_op = op;
    operands(a, k, 2, 2, "rrrr");
    align(a);
    load_store(a);
}

/* asm: L042E5: lwcN / swcN / ldcN / sdcN; lwc2 opens the cop2 window */
static void cop_mem(struct aspsx* a, struct cursor* k, uint32_t op) {
    a->mem_op = op;
    unsigned unit = cop_unit(a, k);
    operands(a, k, 2, 2, "frrr");
    align(a);
    load_store(a);
    if (unit == 2 && !(a->mem_op & 0x2000))
        a->cop2_wait = 2;
}

/* asm: cop_mem_op */
static void cop_mem_op(struct aspsx* a, uint8_t type) {
    if (a->mem_op & 0x2000)
        fp_hazard(a, R0);
    hazard(a, R1);
    uint16_t imm = 0;
    if (vtype(a, E1) != 0)
        tmp_put_expr(a, type, E1);
    else
        imm = (uint16_t)vconst(a, E1);
    emit_insn256(a, (f(R1, 5) | (uint32_t)R0 | a->mem_op) << 16 | imm);
}

/* asm: L03CB6: l.d / s.d: ldc1 / sdc1, or with -mfp32 a pair of lwc1 /
 * swc1 (the second at offset + 4). Offsets up to 7FFBh stay in one
 * instruction. */
static void fp_double_mem(struct aspsx* a) {
    if (E0 || !E1)
        bad_mode(a);
    size_t e = E1;
    uint8_t type = 0x54;
    if (R1 != -1) {
        if (vtype(a, e) != 0) {
            type = 0x1E;
            if (a->opt_macro) {
                need_at(a);
                macro_warns(a);
                tmp_put_expr(a, 0x52, e);
                emit_long(a, 0x3C010000);
                emit_long(a, f(R1 | 0x20, 16) | 0x0821);
                R1 = 1;
                type = 0x54;
            }
        } else {
            int32_t v = (int32_t)vconst(a, e);
            if (v < -0x8000 || v > 0x7FFB) {
                need_at(a);
                macro_warns(a);
                emit_long(
                    a, 0x3C010000 | (uint16_t)(((uint32_t)v + 0x8000) >> 16));
                emit_long(a, 0x10821 | f(R1, 21));
                R1 = 1;
            }
        }
    } else if (vtype(a, e) == 0 && (int32_t)vconst(a, e) >= -0x8000 &&
               (int32_t)vconst(a, e) <= 0x7FFB) {
        R1 = 0;
    } else if (gp_relative(a, e)) {
        R1 = 28;
        a->di = e;
        a->vs[a->di] = (uint8_t)a->gp_base->value;
        a->vs[a->di + 1] = (uint8_t)(a->gp_base->value >> 8);
        a->vs[a->di + 2] = 0x0C;
        a->di += 3;
        vs_binop(a, 0x2E);
        E1 = a->di;
        type = 0x1E;
    } else {
        macro_warns(a);
        need_at(a);
        tmp_put_expr(a, 0x52, e);
        emit_long(a, 0x3C010000);
        R1 = 1;
    }
    if (a->fp_bits != 32) {
        a->mem_op |= 0x1000;
        cop_mem_op(a, type);
        return;
    }
    cop_mem_op(a, type);
    R0++;
    a->di = E1;
    vs_push(a, 4);
    vs_binop(a, 0x2C);
    E1 = a->di;
    cop_mem_op(a, type);
}

/* l.s / s.s, l.d / s.d */
static void fp_mem(struct aspsx* a, struct cursor* k, uint32_t op, bool dbl) {
    a->mem_op = op;
    a->cop_unit = 1;
    operands(a, k, 2, 2, "frrr");
    align(a);
    if (dbl && a->v->ldc1_double) { /* asm: op_lco, op_sco */
        a->mem_op = op | 0x1000;
        load_store(a);
    } else if (dbl) {
        fp_double_mem(a);
    } else {
        load_store(a);
    }
}

/* asm: op_ldx ...: ldxc1 / lwxc1 / sdxc1 / swxc1 fd, index(base) */
static void fp_indexed(struct aspsx* a, struct cursor* k, uint32_t op) {
    uint16_t w = two(k);
    k->p += 2;
    if (w != W("c1"))
        unknown(a);
    a->mem_op = op;
    mem_operand(a, k, 'f');
    align(a);
    if (E0)
        bad_mode(a);
    bool store = op & 8;
    if (store)
        fp_hazard(a, R0);
    hazard(a, R1);
    hazard(a, R2);
    emit_long(a, op | f(R0, store ? 11 : 6) | f(R1, 16) | f(R2, 21));
}

/* asm: op_li_s: li.s / li.d reg, literal: into a general register (a
 * double into reg, reg + 1) with li; into an FP register as a literal in
 * .rdata, loaded with lwc1 (l.d) */
static void op_li_float(struct aspsx* a, struct cursor* k) {
    next(k);
    if (k->c != 's' && k->c != 'd')
        unknown(a);
    bool dbl = k->c == 'd';
    a->li_kind = (uint8_t)k->c;
    next(k);
    if (k->c == 0)
        asm_error(a, M_UNEXPECTED_END_OF_LINE);
    if (k->c != ' ')
        unknown(a);
    align(a);
    next(k);
    unsigned reg = parse_reg(a, k);
    R0 = (int)reg;
    if (k->c != ',')
        asm_error(a, M_EXPECTED_COMMA_AFTER_OPE);
    next(k);
    uint64_t bits;
    if (!(reg & 0x20)) {
        libc_float(k->c, &k->p, dbl, a->v->strtod_234, &bits);
        end_of_line(a, k);
        for (int half = 0; half < (dbl ? 2 : 1); half++) {
            uint32_t v = (uint32_t)(bits >> (32 * half));
            size_t e = a->vs_ptr;
            for (int i = 0; i < 4; i++)
                a->vs[e + i] = (uint8_t)(v >> (8 * i));
            a->vs[e + 4] = 0;
            E1 = e + 5;
            R1 = -1;
            if (half)
                R0++;
            emit_li(a);
        }
        return;
    }
    struct symbol* home = a->sect_sym[a->cur_sect];
    set_section(a, a->sect_rdata);
    while (a->sect_pc & (dbl && a->v->ldc1_double ? 7 : 3)) {
        a->code[a->code_ptr++] = 0;
        a->sect_pc++;
    }
    uint32_t at = a->sect_pc;
    libc_float(k->c, &k->p, dbl, a->v->strtod_234, &bits);
    for (int i = 0; i < (dbl ? 8 : 4); i++)
        a->code[a->code_ptr++] = (uint8_t)(bits >> (8 * i));
    a->sect_pc += dbl ? 8 : 4;
    end_of_line(a, k);
    a->di = 0; /* .rdata + at */
    vs_push(a, at);
    a->vs[a->di] = (uint8_t)a->sect_rdata->value;
    a->vs[a->di + 1] = (uint8_t)(a->sect_rdata->value >> 8);
    a->vs[a->di + 2] = 4;
    a->vs[a->di + 3] = 0x2C;
    a->di += 4;
    E1 = a->di;
    R1 = -1;
    E0 = 0;
    R0 &= 0x1F;
    set_section(a, home);
    /* the operand kinds and unit are left from the last statement */
    a->mem_op = 0xC400;
    if (dbl && a->v->ldc1_double) {
        a->mem_op = 0xD400;
        load_store(a);
    } else if (dbl) {
        fp_double_mem(a);
    } else {
        load_store(a);
    }
}

/* asm: op_lui */
static void op_lui(struct aspsx* a, struct cursor* k) {
    operands(a, k, 2, 2, "rrrr");
    align(a);
    if (E0 || R1 != -1)
        bad_mode(a);
    uint16_t imm = 0;
    if (vtype(a, E1) != 0) {
        tmp_put_expr(a, 0x1A, E1);
    } else {
        uint32_t v = vconst(a, E1);
        if ((v >> 16) != 0 && !fits16s(v))
            bad_value(a);
        imm = (uint16_t)v;
    }
    emit_long(a, ((uint32_t)R0 | 0x3C00) << 16 | imm);
}

/* asm: op_la */
static void op_la(struct aspsx* a, struct cursor* k) {
    operands(a, k, 2, 2, "rrrr");
    align(a);
    if (E0)
        bad_mode(a);
    if (R1 != -1) { /* la r, offset(base) */
        if (!E1)
            bad_mode(a);
        if (a->v->imm_reg_op)
            a->alu_funct = 0x21;
        a->alu_iop = 0x2400;
        a->imm_unsigned = false;
        imm16_plain(a, E1);
        return;
    }
    if (a->v->la_gp && gp_relative(a, E1)) { /* addiu rt,$gp,sym */
        hazard(a, 28);
        tmp_put_expr(a, 0x64, E1);
        emit_long(a, (0x2780 | (uint32_t)R0) << 16);
        return;
    }
    if (vtype(a, E1) == 0) {
        emit_li(a);
        return;
    }
    macro_warns(a);
    uint32_t r = (uint32_t)R0;
    tmp_put_expr(a, 0x52, E1);
    emit_long(a, (0x3C00 | r) << 16);
    tmp_put_expr(a, 0x54, E1);
    emit_long(a, (0x2400 | r << 5 | r) << 16);
}

/* asm: op_li */
static void op_li(struct aspsx* a, struct cursor* k) {
    operands(a, k, 2, 2, "rrrr");
    align(a);
    if (E0 || R1 != -1)
        bad_mode(a);
    emit_li(a);
}

/* asm: dli_li32: li rt,v */
static void dli_li32(struct aspsx* a, uint32_t v) {
    for (int i = 0; i < 4; i++)
        a->vs[i] = (uint8_t)(v >> (8 * i));
    a->vs[4] = 0;
    E1 = 5;
    R1 = -1;
    emit_li(a);
}

static int hex_digit(int c) {
    return c >= '0' && c <= '9'   ? c - '0'
           : c >= 'a' && c <= 'f' ? c - 'a' + 10
           : c >= 'A' && c <= 'F' ? c - 'A' + 10
                                  : -1;
}

/* asm: op_dli, dli_u32 (2.86): dli rt,0x... alone on the line is a 64-bit
 * value; anything else is li. Not aligned, no load-delay checks. */
static void op_dli(struct aspsx* a, struct cursor* k) {
    struct cursor back = *k;
    blank(a, k);
    a->vs_ptr = 0;
    R0 = (int)parse_reg(a, k);
    E0 = 0;
    if (k->c != ',')
        asm_error(a, M_EXPECTED_COMMA_AFTER_OPE);
    next(k);
    const char* q = k->p;
    if (k->c != '0' || *q++ != 'x' || hex_digit((uint8_t)*q) < 0) {
        *k = back;
        op_li(a, k);
        return;
    }
    uint64_t v = 0;
    for (int d; (d = hex_digit((uint8_t)*q)) >= 0; q++)
        v = v << 4 | (unsigned)d;
    if (*q != 0) {
        *k = back;
        op_li(a, k);
        return;
    }
    uint32_t lo = (uint32_t)v, hi = (uint32_t)(v >> 32);
    if (hi == (uint32_t)((int32_t)lo >> 31)) {
        dli_li32(a, lo);
        return;
    }
    uint32_t r = (uint32_t)R0;
    if (hi == 0) { /* ori rt,$0,lo >> 16; dsll rt,rt,16; ori rt,rt,lo */
        emit_long(a, (r | 0x3400) << 16 | lo >> 16);
        emit_long(a, (r << 5 | r) << 11 | 0x438);
        emit_long(a, (r << 5 | r | 0x3400) << 16 | (lo & 0xFFFF));
        return;
    }
    dli_li32(a, hi); /* then dsll / ori, twice */
    R0 |= R0 << 5;
    r = (uint32_t)R0;
    emit_long(a, r << 11 | 0x438);
    emit_long(a, lo >> 16 | r << 16 | 0x34000000);
    emit_long(a, r << 11 | 0x438);
    emit_long(a, (lo & 0xFFFF) | r << 16 | 0x34000000);
}

/* asm: op_cac: cache op, offset(base) (MIPS III) */
static void op_cache(struct aspsx* a, struct cursor* k) {
    uint16_t w = two(k);
    k->p += 2;
    if (w != W("he"))
        unknown(a);
    operands(a, k, 2, 2, "rrrr");
    align(a);
    if (R0 != -1 || R1 == -1 || !E1 || vtype(a, E0) != 0 || vtype(a, E1) != 0)
        bad_mode(a);
    emit_long(a, 0xBC000000 | f(R1, 21) | (vconst(a, E0) & 0x1F) << 16 |
                     (uint16_t)vconst(a, E1));
}

/* asm: op_pre: pref hint, offset(base); prefx hint, index(base) (MIPS IV) */
static void op_pref(struct aspsx* a, struct cursor* k) {
    next(k);
    if (k->c != 'f')
        unknown(a);
    next(k);
    if (k->c == 'x') {
        a->mem_op = 0x4C00000F;
        mem_operand(a, k, 'r');
        align(a);
        if (R0 != -1)
            bad_mode(a);
        hazard(a, R1);
        hazard(a, R2);
        if (vtype(a, E0) != 0)
            bad_mode(a);
        uint32_t hint = vconst(a, E0);
        if (hint > 0x1F)
            bad_value(a);
        emit_long(a, hint << 11 | a->mem_op | f(R1, 16) | f(R2, 21));
        return;
    }
    k->p--;
    operands(a, k, 2, 2, "rrrr");
    if (R0 != -1 || R1 == -1 || !E1)
        bad_mode(a);
    if (vtype(a, E1) != 0) { /* the original returns without a word */
        hazard(a, R1);
        return;
    }
    uint32_t v = vconst(a, E1);
    if (!fits16s(v))
        bad_value(a);
    hazard(a, R1);
    if (vtype(a, E0) != 0)
        bad_mode(a);
    uint32_t hint = vconst(a, E0);
    if (hint > 0x1F)
        bad_value(a);
    emit_long(a, (f(R1, 5) | hint | 0xCC00) << 16 | (uint16_t)v);
}

/* multiply, divide, moves */

/* asm: L046C6: mult / div rs, rt */
static void hilo_op(struct aspsx* a) {
    hazard(a, R0);
    hazard(a, R1);
    wait_hilo(a, (f(R0, 5) | (uint32_t)R1) << 16 | a->mem_op);
}

/* asm: L04699: mult(u), dmult(u) */
static void op_mult(struct aspsx* a, struct cursor* k) {
    operands(a, k, 2, 2, "rrrr");
    align(a);
    if (E0 || E1)
        bad_mode(a);
    hilo_op(a);
}

/* asm: L039E6: the divide macro: div(u) rs, rt, the zero (and signed
 * overflow) checks, then mflo / mfhi rd */
static void div_macro(struct aspsx* a) {
    need_at(a);
    hazard(a, R1);
    hazard(a, R2);
    wait_hilo(a, (f(R1, 5) | (uint32_t)R2) << 16 | a->mem_op);
    if (!a->no_div_check && !(a->v->div_imm && R2 == 1)) {
        emit_long(a, f(R2, 21) | 0x14000002); /* bne rt,$0,+2 */
        emit_nop(a);
        emit_long(a, 0x0007000D); /* break 7 */
        if (!a->imm_unsigned) {
            emit_long(a, 0x2401FFFF);
            emit_long(a, f(R2, 21) | 0x14010004);
            /* dsll32 $at,$at,31 / lui $at,0x8000 */
            emit_long(a, a->v->div_imm && a->div64 ? 0x00010FFC : 0x3C018000);
            emit_long(a, f(R1, 21) | 0x14010002);
            emit_nop(a);
            emit_long(a, 0x0006000D);
        }
    }
    emit_hilo(a, f(R0, 11) | 0x10 | (a->div_quotient ? 2 : 0));
    a->load_reg = (uint8_t)R0;
}

/* asm: L03992: div(u) / ddiv(u): two operands the instruction, three the
 * macro (2.86: div $0,rs,rt the instruction; an immediate through $at) */
static void op_div(struct aspsx* a, struct cursor* k, uint32_t op) {
    a->imm_unsigned = false;
    a->div_quotient = true;
    a->div64 = op == 0x1E;
    a->mem_op = op;
    if (*k->p == 'u') {
        k->p++;
        a->mem_op = op + 1;
        a->imm_unsigned = true;
    }
    operands(a, k, 2, 3, "rrrr");
    align(a);
    if (E0 || E1)
        bad_mode(a);
    if (a->op_count == 2) {
        hilo_op(a);
        return;
    }
    if (a->v->div_imm && R0 == 0) {
        if (E2)
            bad_mode(a);
        R0 = R1;
        R1 = R2;
        hilo_op(a);
        return;
    }
    if (E2) {
        if (!a->v->div_imm || R2 != -1)
            bad_mode(a);
        need_at(a);
        macro_warns(a);
        int r0 = R0, r1 = R1;
        R0 = 1;
        R1 = -1;
        E1 = E2;
        emit_li(a);
        R0 = r0;
        R1 = r1;
        R2 = 1;
        E2 = 0;
    }
    macro_warns(a);
    div_macro(a);
}

/* asm: op_rem, op_drem (2.81): `op` the signed divide */
static void op_rem(struct aspsx* a, struct cursor* k, uint32_t op) {
    a->imm_unsigned = false;
    a->div_quotient = false;
    a->div64 = op == 0x1E;
    a->mem_op = op;
    if (*k->p == 'u') {
        k->p++;
        a->mem_op = op + 1;
        a->imm_unsigned = true;
    }
    bool slot = a->movable;
    macro_warns(a);
    if (slot) /* warn_multi_word left ESI at its message: "M..." */
        unknown(a);
    operands(a, k, 3, 3, "rrrr");
    align(a);
    if (E0 || E1 || E2)
        bad_mode(a);
    div_macro(a);
}

/* asm: L04548: mul, mulo, mulou: mult(u) rs, rt; mflo rd (and the
 * overflow checks). No alignment, as in the original. R4650: mul is an
 * instruction. */
static void op_mul_macro(struct aspsx* a, struct cursor* k) {
    operands(a, k, 3, 3, "rrrr");
    if (E0 || E1 || E2)
        bad_mode(a);
    macro_warns(a);
    uint32_t rd = (uint32_t)R0;
    hazard(a, R1);
    hazard(a, R2);
    wait_hilo(a, (f(R1, 5) | (uint32_t)R2) << 16 | a->mem_op);
    emit_hilo(a, rd << 11 | 0x12);
    if (!a->mul_check)
        return;
    need_at(a);
    emit_hilo(a, 0x00200011); /* mthi $at */
    if (a->imm_unsigned) {
        emit_long(a, rd << 11 | 0x07C3 | rd << 16); /* sra rd,rd,31 */
        emit_long(a, rd << 21 | 0x10010002);        /* beq rd,$at,+2 */
        emit_nop(a);
        emit_long(a, 0x0006000D);
        emit_hilo(a, rd << 11 | 0x12);
    } else {
        emit_long(a, 0x10200002);
        emit_nop(a);
        emit_long(a, 0x0006000D);
    }
}

/* asm: op_mad (R4650): mad / madu rs, rt */
static void op_mad(struct aspsx* a, struct cursor* k, uint32_t op) {
    operands(a, k, 2, 2, "rrrr");
    if (E0 || E1)
        bad_mode(a);
    emit_long(a, (f(R0, 5) | (uint32_t)R1) << 16 | op);
}

/* asm: N406C79: movn / movz rd, rs, rt */
static void op_movc(struct aspsx* a, struct cursor* k, uint32_t funct) {
    operands(a, k, 3, 3, "rrrr");
    align(a);
    if (E0 || E1 || E2)
        bad_mode(a);
    hazard(a, R1);
    hazard(a, R2);
    emit_long(a, (f(R1, 5) | (uint32_t)R2) << 16 | f(R0, 11) | funct);
}

/* asm: N406CFB: movn.fmt / movz.fmt fd, fs, rt */
static void op_movc_fmt(struct aspsx* a, struct cursor* k, uint32_t op) {
    a->mem_op = op;
    fmt(a, k, FMT_S | FMT_D);
    a->cop_unit = 1;
    operands(a, k, 3, 3, "ffrr");
    align(a);
    if (E0 || E1 || E2)
        bad_mode(a);
    fp_hazard(a, R1);
    hazard(a, R2);
    emit_long(a, f(R0, 6) | a->mem_op | f(R1, 11) | f(R2, 16));
}

/* the condition code operand of movf / movt */
static void cc_operand(struct aspsx* a) {
    if (vtype(a, E2) != 0)
        bad_mode(a);
    uint32_t cc = vconst(a, E2);
    if (cc > 7)
        bad_value(a);
    a->mem_op |= cc << 18;
}

/* asm: N406DB9 / N406E4C: movf / movt [.fmt] rd, rs, cc */
static void op_movcc(struct aspsx* a, struct cursor* k, bool t) {
    if (*k->p == '.') {
        a->mem_op = t ? 0x44010011 : 0x44000011;
        fmt(a, k, FMT_S | FMT_D);
        a->cop_unit = 1;
        operands(a, k, 3, 3, "ffrr");
        align(a);
        if (E0 || E1 || R2 != -1)
            bad_mode(a);
        fp_hazard(a, R1);
        cc_operand(a);
        emit_long(a, f(R0, 6) | a->mem_op | f(R1, 11));
        return;
    }
    a->mem_op = t ? 0x10001 : 1;
    operands(a, k, 3, 3, "rrrr");
    align(a);
    hazard(a, R1);
    if (E0 || E1 || R2 != -1)
        bad_mode(a);
    cc_operand(a);
    emit_long(a, f(R0, 11) | a->mem_op | f(R1, 21));
}

/* asm: op_mov: move, mov.fmt; MIPS IV movn / movz / movf / movt */
static void op_mov(struct aspsx* a, struct cursor* k) {
    next(k);
    if (isa(a, ISA_IV)) {
        if (k->c == 'n' || k->c == 'z') {
            bool n = k->c == 'n';
            if (*k->p == '.')
                op_movc_fmt(a, k, n ? 0x44000013 : 0x44000012);
            else
                op_movc(a, k, n ? 0x0B : 0x0A);
            return;
        }
        if (k->c == 'f' || k->c == 't') {
            op_movcc(a, k, k->c == 't');
            return;
        }
    }
    if (k->c == '.') {
        k->p--;
        fp2(a, k, 0x44000006, FMT_S | FMT_D);
        return;
    }
    if (k->c != 'e')
        unknown(a);
    operands(a, k, 2, 2, "rrrr");
    align(a);
    if (E0 || E1)
        bad_mode(a);
    hazard(a, R1);
    emit_long(a, f(R1, 21) | f(R0, 11) | 0x21);
}

/* 2.x macros */

/* rd, rs or just rd (asm: opnds_f12) */
static void unary_operands(struct aspsx* a, struct cursor* k) {
    operands(a, k, 1, 2, "rrrr");
    repeat_one(a);
    align(a);
    if (E0 || E1)
        bad_mode(a);
}

/* asm: op_abs: bgez rs,+2; move rd,rs; sub rd,$0,rs */
static void op_abs(struct aspsx* a, struct cursor* k) {
    if (*k->p == '.') {
        fp2(a, k, 0x44000005, FMT_S | FMT_D);
        return;
    }
    unary_operands(a, k);
    if (!a->v->abs_no_at)
        need_at(a);
    macro_warns(a);
    hazard(a, R1);
    emit_long(a, (f(R1, 5) | 0x0401) << 16 | 2);
    emit_long(a, f(R1, 21) | f(R0, 11) | 0x21);
    emit_long(a, f(R0, 11) | 0x22 | f(R1, 16));
}

/* asm: op_dabs (2.81): bgez rs,+2; daddu rd,rs,$0; dsub rd,$0,rs */
static void op_dabs(struct aspsx* a, struct cursor* k) {
    next(k);
    if (k->c != 's')
        unknown(a);
    unary_operands(a, k);
    macro_warns(a);
    hazard(a, R1);
    emit_long(a, (f(R1, 5) | 0x0401) << 16 | 2);
    emit_long(a, f(R1, 21) | f(R0, 11) | 0x2D);
    emit_long(a, f(R0, 11) | 0x2E | f(R1, 16));
}

/* asm: op_neg: neg(u) rd,rs is sub(u) rd,$0,rs */
static void op_neg(struct aspsx* a, struct cursor* k) {
    if (*k->p == '.') {
        fp2(a, k, 0x44000007, FMT_S | FMT_D);
        return;
    }
    a->alu_funct = 0x22;
    if (*k->p == 'u') {
        a->alu_funct = 0x23;
        k->p++;
    }
    unary_operands(a, k);
    hazard(a, R1);
    emit_long(a, f(R0, 11) | a->alu_funct | f(R1, 16));
}

/* asm: N4071F9: not rd,rs is nor rd,rs,$0 */
static void op_not(struct aspsx* a, struct cursor* k) {
    unary_operands(a, k);
    hazard(a, R1);
    emit_long(a, f(R0, 11) | 0x27 | f(R1, 21));
}

/* asm: op_rol / op_ror: rotate through $at; alu_iop 0 (rol) or 2 (ror)
 * turns each sll into srl and back */
static void op_rotate(struct aspsx* a, struct cursor* k, uint32_t dir) {
    a->alu_iop = (uint16_t)dir;
    operands(a, k, 2, 3, "rrrr");
    repeat_first(a);
    align(a);
    need_at(a);
    macro_warns(a);
    if (E0 || E1)
        bad_mode(a);
    uint32_t rd = (uint32_t)R0, rs = (uint32_t)R1;
    if (!E2) {
        uint32_t rt = (uint32_t)R2;
        hazard(a, R2);
        emit_long(a, 0x0823 | rt << 16);
        emit_long(a, (0x0806u ^ dir) | (0x20 | rs) << 16);
        emit_long(a, ((rd << 11 | 4) ^ dir) | (rt << 5 | rs) << 16);
    } else {
        hazard(a, R1);
        uint32_t sa = shift_amount(a, E2);
        emit_long(a, ((sa | 0x0800) ^ dir) | rs << 16);
        a->di = E2; /* 32 - sa */
        vs_binop(a, 0x2E);
        vs_push(a, 0x20);
        vs_binop(a, 0x2C);
        E2 = a->di;
        sa = shift_amount(a, E2);
        emit_long(a, ((sa | rd << 11 | 2) ^ dir) | rs << 16);
    }
    emit_long(a, rd << 11 | 0x25 | (rd << 5 | 1) << 16); /* or rd,rd,$at */
}

enum {
    SET_LT = 1,
    SET_GT = 2,
    SET_LE = 4,
    SET_GE = 8,
    SET_EQ = 0x10,
    SET_NE = 0x20
};

/* asm: L04DB8: slt and the set macros sgt / sle / sge / seq / sne, each
 * with i (immediate only) and u forms; seq and sne compare unsigned */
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
    operands(a, k, 3, 3, "rrrr");
    align(a);
    if (kind != SET_LT)
        macro_warns(a);
    if (E0)
        asm_error(a, M_DESTINATION_MUST_BE_A);
    if (E1)
        asm_error(a, M_SOURCE_MUST_BE_A);
    uint32_t rd = (uint32_t)R0;
    uint32_t flip = (rd << 5 | rd | 0x3800) << 16 | 1; /* xori rd,rd,1 */
    if (!E2) {
        if (a->imm_mode == IMM_REQUIRED)
            asm_error(a, M_SOURCE_OPERAND_MUST_BE);
        if (kind & (SET_GT | SET_LE)) {
            int r = R1;
            R1 = R2;
            R2 = r;
        }
        if (kind & (SET_EQ | SET_NE)) {
            rtype(a, 0x26); /* xor rd,rs,rt */
            goto zero_test;
        }
        rtype(a, a->alu_funct);
        if (kind & (SET_LE | SET_GE))
            emit_long(a, flip);
        return;
    }
    size_t e = E2;
    switch (kind) {
    case SET_GE:
        if (a->v->set_imm_sign)
            a->imm_unsigned = false;
        imm16_plain(a, e);
        emit_long(a, flip);
        return;
    case SET_GT: /* the immediate into $at, then slt */
        if (vtype(a, e) == 0) {
            need_at(a);
            int r0 = R0, r1 = R1;
            R0 = 1;
            R1 = -1;
            E1 = e;
            emit_li(a);
            R0 = r0;
            R1 = r1;
            R2 = 1;
        } else {
            /* the low half reads operand 2's expression, which is a
             * register here: reproduced as the original does */
            tmp_put_expr(a, 0x52, e);
            emit_long(a, 0x3C010000);
            tmp_put_expr(a, 0x54, E1);
            emit_long(a, 0x24210000);
        }
        R2 = R1;
        E2 = 0;
        R1 = 1;
        rtype(a, a->alu_funct);
        return;
    case SET_LE:
        a->di = e;
        vs_push(a, 1);
        vs_binop(a, 0x2C);
        e = E2 = a->di;
        if (a->v->set_imm_sign)
            a->imm_unsigned = false;
        imm16_plain(a, e);
        return;
    case SET_LT:
        if (a->v->set_imm_sign) /* sltiu too */
            a->imm_unsigned = false;
        imm16_plain(a, e);
        return;
    default: { /* seq / sne: xori rd,rs,imm */
        uint32_t fn = a->alu_funct;
        uint16_t iop = a->alu_iop;
        a->alu_funct = 0x26;
        a->alu_iop = 0x3800;
        if (a->v->set_imm_sign)
            a->imm_unsigned = true;
        imm16_plain(a, e);
        E2 = 0;
        a->alu_iop = iop;
        a->alu_funct = fn;
    }
    }
zero_test:
    if (kind & SET_EQ) {
        hazard(a, R0);
        emit_long(a, (rd << 5 | rd | 0x2C00) << 16 | 1); /* sltiu rd,rd,1 */
        return;
    }
    R2 = (int)rd; /* sltu rd,$0,rd */
    R1 = 0;
    rtype(a, a->alu_funct);
}

/* asm: N4080C9: teq / tne / tlt / tge (i)(u) rs, rt or immediate (MIPS
 * II); `iop`: the REGIMM form */
static void op_trap_cond(struct aspsx* a, struct cursor* k, uint32_t funct,
                         uint32_t iop, bool has_u) {
    a->imm_unsigned = false;
    a->imm_mode = 0;
    a->mem_op = funct;
    a->alu_iop = (uint16_t)iop;
    if (*k->p == 'i') {
        k->p++;
        a->imm_mode = IMM_FORBIDDEN;
    }
    if (has_u && *k->p == 'u') {
        k->p++;
        a->mem_op = funct + 1;
        a->alu_iop = (uint16_t)(iop + 1);
        a->imm_unsigned = true;
    }
    operands(a, k, 2, 2, "rrrr");
    align(a);
    if (E0)
        bad_mode(a);
    if (a->imm_mode == 0 && !E1) {
        hazard(a, R0);
        hazard(a, R1);
        emit_long(a, (f(R0, 5) | (uint32_t)R1) << 16 | a->mem_op);
        return;
    }
    if (R1 != -1)
        bad_mode(a);
    uint32_t imm = 0;
    if (vtype(a, E1) != 0) {
        tmp_put_expr(a, a->imm_unsigned ? 0x1C : 0x1E, E1);
    } else {
        uint32_t v = vconst(a, E1);
        imm = a->imm_unsigned ? (uint16_t)v : (uint32_t)(int32_t)(int16_t)v;
        if (imm != v) {
            need_at(a);
            macro_warns(a);
            int r0 = R0;
            R0 = 1;
            emit_li(a);
            R0 = r0;
            R1 = 1;
            hazard(a, R0);
            hazard(a, R1);
            emit_long(a, (f(R0, 5) | (uint32_t)R1) << 16 | a->mem_op);
            return;
        }
    }
    hazard(a, R0);
    /* a negative constant ORs its sign bits over the word (reproduced) */
    emit_long(a, (f(R0, 5) | a->alu_iop) << 16 | imm);
}

/* asm: op_ulh ... op_usd: unaligned accesses */

/* asm: emit_la: `op` with the 16-bit value of E1 (1Eh patch; 2.67: 54h
 * for a %lo offset) */
static void emit_la(struct aspsx* a, uint32_t op) {
    uint16_t lo = 0;
    if (vtype(a, E1) != 0) {
        tmp_put_expr(a, a->la_lo ? 0x54 : 0x1E, E1);
    } else {
        uint32_t v = vconst(a, E1);
        if (!fits16s(v))
            bad_value(a);
        lo = (uint16_t)v;
    }
    emit_insn256(a, op << 16 | lo);
}

/* asm: emit_mem_ref: lui $at,%hi; addiu $at,$at,%lo of E1 */
static void emit_mem_ref(struct aspsx* a) {
    tmp_put_expr(a, 0x52, E1);
    emit_long(a, 0x3C010000);
    tmp_put_expr(a, 0x54, E1);
    emit_long(a, 0x24210000);
}

static void offset_by(struct aspsx* a, uint32_t n, uint8_t op) {
    a->di = E1;
    vs_push(a, n);
    vs_binop(a, op);
    E1 = a->di;
}

/* asm: emit_at_addr (2.67): the address base + E1 into $at */
static void emit_at_addr(struct aspsx* a) {
    if (R1 == 0) {
        emit_mem_ref(a);
        return;
    }
    if (vtype(a, E1) == 0 && fits16s(vconst(a, E1))) {
        hazard(a, R1);
        emit_long(a, 0x24010000 | f(R1, 21) | (uint16_t)vconst(a, E1));
        return;
    }
    emit_mem_ref(a);
    hazard(a, R1);
    emit_long(a, 0x10821 | f(R1, 21)); /* addu $at,$at,base */
}

/* true: the base + offset form, with offsets up to `max` (2.67: also
 * %lo(x), and a constant with no base is based on $0) */
static bool unaligned_operands(struct aspsx* a, struct cursor* k, int32_t max) {
    operands(a, k, 2, 2, "rrrr");
    align(a);
    if (E0 || !E1)
        bad_mode(a);
    need_at(a);
    macro_warns(a);
    if (!a->v->unaligned_at)
        return R1 != -1;
    if (R1 == -1)
        R1 = 0;
    a->la_lo = false;
    if (vtype(a, E1) == 0x1C) {
        a->la_lo = true;
        E1--;
        return true;
    }
    int32_t v = (int32_t)vconst(a, E1);
    return vtype(a, E1) == 0 && v >= -0x8000 && v <= max;
}

/* the address form: lui / addiu $at (2.67: emit_at_addr) */
static void unaligned_address(struct aspsx* a) {
    if (a->v->unaligned_at)
        emit_at_addr(a);
    else
        emit_mem_ref(a);
}

/* 2.67: stores check rt */
static void unaligned_store_hazard(struct aspsx* a) {
    if (a->v->unaligned_at)
        hazard(a, R0);
}

/* ulh / ulhu */
static void op_ulh(struct aspsx* a, struct cursor* k) {
    a->imm_unsigned = *k->p == 'u';
    if (a->imm_unsigned)
        k->p++;
    bool based = unaligned_operands(a, k, 0x7FFE);
    uint32_t rt = (uint32_t)R0, lb = a->imm_unsigned ? 0x1000 : 0;
    if (based) {
        uint32_t base = f(R1, 5);
        offset_by(a, 1, 0x2C);
        hazard(a, R1);
        emit_la(a, base | 0x8001 | lb); /* lb(u) $at,off+1(base) */
        offset_by(a, 1, 0x2E);
        hazard(a, R1);
        emit_la(a, base | rt | 0x9000); /* lbu rt,off(base) */
        emit_long(a, 0x00010A00);       /* sll $at,$at,8 */
    } else {
        unaligned_address(a);
        emit_long(a, (rt | 0x8020 | lb) << 16 | 1); /* lb(u) rt,1($at) */
        emit_long(a, 0x90210000);                   /* lbu $at,0($at) */
        emit_long(a, rt << 11 | 0x200 | rt << 16);  /* sll rt,rt,8 */
    }
    emit_long(a, rt << 11 | 0x25 | (rt << 5 | 1) << 16); /* or rt,rt,$at */
}

/* ush */
static void op_ush(struct aspsx* a, struct cursor* k) {
    bool based = unaligned_operands(a, k, 0x7FFE);
    uint32_t rt = (uint32_t)R0;
    if (based) {
        uint32_t base = f(R1, 5);
        unaligned_store_hazard(a);
        hazard(a, R1);
        emit_la(a, base | rt | 0xA000);  /* sb rt,off(base) */
        emit_long(a, 0x0A02 | rt << 16); /* srl $at,rt,8 */
        offset_by(a, 1, 0x2C);
        hazard(a, R1);
        emit_la(a, base | 0xA001); /* sb $at,off+1(base) */
        return;
    }
    unaligned_address(a);
    unaligned_store_hazard(a);
    emit_long(a, (rt | 0xA020) << 16);         /* sb rt,0($at) */
    emit_long(a, rt << 11 | 0x202 | rt << 16); /* srl rt,rt,8 */
    emit_long(a, (rt | 0xA020) << 16 | 1);     /* sb rt,1($at) */
    emit_long(a, 0x90210000);                  /* and rt back */
    emit_long(a, rt << 11 | 0x200 | rt << 16);
    emit_long(a, rt << 11 | 0x25 | (rt << 5 | 1) << 16);
}

/* ulw / ulwu (MIPS III) / usw / uld / usd: `right` then `left` at offset
 * + `n` (2.77: `left` first); the address form loads with emit_insn last */
static void op_unaligned_pair(struct aspsx* a, struct cursor* k, uint32_t right,
                              uint32_t left, uint32_t n, bool load) {
    bool based = unaligned_operands(a, k, 0x7FFF - (int32_t)n);
    uint32_t rt = (uint32_t)R0;
    if (based) {
        uint32_t base = f(R1, 5);
        if (!load)
            unaligned_store_hazard(a);
        hazard(a, R1);
        if (a->v->unaligned_left) { /* offset + n, then (offset + n) - n */
            offset_by(a, n, 0x2C);
            emit_la(a, base | rt | left);
            offset_by(a, n, 0x2E);
            emit_la(a, base | rt | right);
            return;
        }
        emit_la(a, base | rt | right);
        offset_by(a, n, 0x2C);
        hazard(a, R1);
        emit_la(a, base | rt | left);
        return;
    }
    unaligned_address(a);
    if (!load)
        unaligned_store_hazard(a);
    uint32_t first = (rt | right | 0x20) << 16,
             second = (rt | left | 0x20) << 16 | n;
    if (a->v->unaligned_left) {
        uint32_t w = first;
        first = second;
        second = w;
    }
    emit_long(a, first);
    if (load)
        emit_insn256(a, second);
    else
        emit_long(a, second);
}

static void op_ulw(struct aspsx* a, struct cursor* k) {
    a->imm_unsigned = false;
    if (isa(a, MIPS3) && *k->p == 'u') {
        a->imm_unsigned = true;
        k->p++;
    }
    op_unaligned_pair(a, k, 0x9800, 0x8800, 3, true);
    if (!a->imm_unsigned)
        return;
    uint32_t rt = (uint32_t)R0;
    emit_nop(a);
    emit_long(a, (rt << 5 | rt) << 11 | 0x3C); /* dsll32 rt,rt,0 */
    emit_long(a, (rt << 5 | rt) << 11 | 0x3E); /* dsrl32 rt,rt,0 */
}

/* the letter handlers: `w` is the two characters after the first */

static void op_a(struct aspsx* a, struct cursor* k, uint16_t w) {
    if (w == W("dd")) {
        if (*k->p == '.')
            fp3(a, k, 0x44000000);
        else
            alu_add(a, k, 0x20, 0x2000, false);
    } else if (w == W("nd")) {
        set_alu(a, 0x24, 0x3000, true, false, IMM_ANY);
        next(k);
        if (k->c == 'i')
            a->imm_mode = IMM_REQUIRED;
        else
            k->p--;
        alu3(a, k);
    } else if (w == W("bs")) {
        op_abs(a, k);
    } else {
        unknown(a);
    }
}

static void op_c(struct aspsx* a, struct cursor* k, uint16_t w) {
    if (w == W("fc")) {
        cop_control(a, k, 0x4040);
    } else if (w == W("tc")) {
        cop_control(a, k, 0x40C0);
    } else if (w == W("op")) {
        op_cop(a, k);
    } else if (isa(a, MIPS3) && w == W("ac")) {
        op_cache(a, k);
    } else if (w == W("ei")) { /* ceil */
        a->imm_unsigned = false;
        next(k);
        if (k->c != 'l')
            unknown(a);
        fp_round_op(a, k, 0x4400000E, 0x4400000A, 3, 1);
    } else if (w == W("vt")) {
        next(k);
        if (k->c != '.')
            unknown(a);
        next(k);
        if (k->c == 'd')
            fp2(a, k, 0x44000021, FMT_S | FMT_W | FMT_L);
        else if (k->c == 's')
            fp2(a, k, 0x44000020, FMT_D | FMT_W | FMT_L);
        else if (k->c == 'w')
            fp2(a, k, 0x44000024, FMT_S | FMT_D);
        else if (isa(a, MIPS3) && k->c == 'l')
            fp2(a, k, 0x44000025, FMT_S | FMT_D);
        else
            unknown(a);
    } else if ((w & 0xFF) == '.') {
        fp_compare(a, k);
    } else { /* cN: copN */
        k->p -= 2;
        op_cop(a, k);
    }
}

static void op_d(struct aspsx* a, struct cursor* k, uint16_t w) {
    if (w == W("iv")) {
        if (*k->p == '.')
            fp3(a, k, 0x44000003);
        else
            op_div(a, k, 0x1A);
        return;
    }
    if (!isa(a, MIPS3))
        unknown(a);
    if (a->v->ops_281 && w == W("ab")) {
        op_dabs(a, k);
    } else if (w == W("ad")) {
        next(k);
        if (k->c != 'd')
            unknown(a);
        alu_add(a, k, 0x2C, 0x6000, false);
    } else if (w == W("di")) {
        next(k);
        if (k->c != 'v')
            unknown(a);
        op_div(a, k, 0x1E);
    } else if (w == W("mu")) {
        uint16_t w2 = two(k);
        k->p += 2;
        if (w2 != W("lt"))
            unknown(a);
        a->mem_op = 0x1C;
        if (*k->p == 'u') {
            k->p++;
            a->mem_op = 0x1D;
        }
        op_mult(a, k);
    } else if (w == W("sl")) {
        next(k);
        if (k->c != 'l')
            unknown(a);
        shift_op(a, k, 0x38, 0x14, 0x3C);
    } else if (a->v->ops_281 && w == W("re")) {
        next(k);
        if (k->c != 'm')
            unknown(a);
        op_rem(a, k, 0x1E);
    } else if (w == W("sr")) {
        next(k);
        if (k->c == 'l')
            shift_op(a, k, 0x3A, 0x16, 0x3E);
        else if (k->c == 'a')
            shift_op(a, k, 0x3B, 0x17, 0x3F);
        else
            unknown(a);
    } else if (w == W("su")) { /* dsub: 2.86 negates the immediate */
        next(k);
        if (k->c != 'b')
            unknown(a);
        alu_add(a, k, 0x2E, 0x6000, a->v->dsub_negate);
    } else if (w == W("mf")) {
        cop_dmove(a, k, 0x44200000);
    } else if (w == W("mt")) {
        cop_dmove(a, k, 0x44A00000);
    } else if (a->v->dli && w == W("li")) { /* asm: op_dli: li */
        if (a->v->dli64)
            op_dli(a, k);
        else
            op_li(a, k);
    } else if (a->v->ops_281 && w == W("la")) { /* asm: op_dla */
        op_la(a, k);
    } else {
        unknown(a);
    }
}

/* nop, rfe, sync, eret, tlb*: no operands, then a blank or the end */
static void no_operands(
    struct aspsx* a, struct cursor* k, uint32_t w, bool branch) {
    next(k);
    if (k->c != ' ' && k->c != 0)
        unknown(a);
    align(a);
    if (branch)
        branch_word(a, w);
    else
        emit_long(a, w);
}

static void op_l(struct aspsx* a, struct cursor* k, uint16_t w) {
    if (w == W("bu"))
        mem(a, k, 0x9000);
    else if (w == W("hu"))
        mem(a, k, 0x9400);
    else if (w == W("ui"))
        op_lui(a, k);
    else if (w == W("wc"))
        cop_mem(a, k, 0xC000);
    else if (w == W("wl"))
        mem(a, k, 0x8800);
    else if (w == W("wr"))
        mem(a, k, 0x9800);
    else if (w == W("i."))
        op_li_float(a, k);
    else if (w == W(".d"))
        fp_mem(a, k, 0xC400, true);
    else if (w == W(".s"))
        fp_mem(a, k, 0xC400, false);
    else if (isa(a, MIPS3) && w == W("dl"))
        mem(a, k, 0x6800);
    else if (isa(a, MIPS3) && w == W("dr"))
        mem(a, k, 0x6C00);
    else if (isa(a, MIPS3) && w == W("ld"))
        mem(a, k, 0xD000);
    else if (isa(a, MIPS3) && w == W("wu"))
        mem(a, k, 0x9C00);
    else if (isa(a, MIPS2) && w == W("dc"))
        cop_mem(a, k, 0xD000);
    else if (isa(a, ISA_IV) && w == W("dx"))
        fp_indexed(a, k, 0x4C000001);
    else if (isa(a, ISA_IV) && w == W("wx"))
        fp_indexed(a, k, 0x4C000000);
    else if ((w & 0xFF) == 'a') {
        k->p--;
        op_la(a, k);
    } else if ((w & 0xFF) == 'b') {
        k->p--;
        mem(a, k, 0x8000);
    } else if (isa(a, MIPS3) && (w & 0xFF) == 'd') {
        k->p--;
        mem(a, k, 0xDC00);
    } else if (isa(a, MIPS2) && (w & 0xFF) == 'l') {
        k->p--;
        mem(a, k, 0xC000);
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
        unknown(a);
    }
}

static void op_m(struct aspsx* a, struct cursor* k, uint16_t w) {
    if (w == W("fc")) {
        cop_move(a, k, 0x4000);
    } else if (w == W("tc")) {
        cop_move(a, k, 0x4080);
    } else if (w == W("fh") || w == W("fl")) {
        next(k);
        if (k->c != (w == W("fh") ? 'i' : 'o'))
            unknown(a);
        a->mem_op = w == W("fh") ? 0x10 : 0x12;
        operands(a, k, 1, 1, "rrrr");
        align(a);
        if (E0)
            bad_mode(a);
        emit_hilo(a, f(R0, 11) | a->mem_op);
    } else if (w == W("th") || w == W("tl")) {
        next(k);
        if (k->c != (w == W("th") ? 'i' : 'o'))
            unknown(a);
        a->mem_op = w == W("th") ? 0x11 : 0x13;
        operands(a, k, 1, 1, "rrrr");
        align(a);
        if (E0)
            bad_mode(a);
        hazard(a, R0);
        wait_hilo(a, a->mem_op | f(R0, 21));
    } else if (w == W("ul")) {
        next(k);
        if (k->c == '.') {
            k->p--;
            fp3(a, k, 0x44000002);
        } else if (k->c == 't') { /* mult, multu */
            a->mem_op = 0x18;
            if (*k->p == 'u') {
                k->p++;
                a->mem_op = 0x19;
            }
            op_mult(a, k);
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
        } else if (a->cpu == CPU_4650) { /* mul rd, rs, rt */
            k->p--;
            operands(a, k, 3, 3, "rrrr");
            if (E0 || E1 || E2)
                bad_mode(a);
            emit_long(
                a, 0x70000002 |
                       ((f(R1, 5) | (uint32_t)R2) << 5 | (uint32_t)R0) << 11);
        } else { /* mul (multu, as in the original) */
            k->p--;
            a->mem_op = 0x19;
            a->mul_check = false;
            op_mul_macro(a, k);
        }
    } else if (w == W("ov")) {
        op_mov(a, k);
    } else if (w == W("ad")) {
        next(k);
        if (isa(a, ISA_IV) && k->c == 'd')
            fp_madd(a, k, 0x4C000020);
        else if (a->cpu != CPU_4650)
            unknown(a);
        else if (k->c == 'u')
            op_mad(a, k, 0x70000001);
        else {
            k->p--;
            op_mad(a, k, 0x70000000);
        }
    } else if (isa(a, ISA_IV) && w == W("su")) {
        next(k);
        if (k->c != 'b')
            unknown(a);
        fp_madd(a, k, 0x4C000028);
    } else {
        unknown(a);
    }
}

static void op_n(struct aspsx* a, struct cursor* k, uint16_t w) {
    if (w == W("or")) {
        a->alu_funct = 0x27; /* the immediate op-code is not set */
        a->imm_unsigned = true;
        a->imm_negate = false;
        a->imm_mode = IMM_FORBIDDEN;
        alu3(a, k);
    } else if (w == W("op")) {
        no_operands(a, k, 0, false);
    } else if (w == W("eg")) {
        op_neg(a, k);
    } else if (w == W("ot")) {
        op_not(a, k);
    } else if (isa(a, ISA_IV) && (w == W("ma") || w == W("ms"))) {
        uint16_t w2 = two(k);
        k->p += 2;
        if (w2 != (w == W("ma") ? W("dd") : W("ub")))
            unknown(a);
        fp_madd(a, k, w == W("ma") ? 0x4C000030 : 0x4C000038);
    } else {
        unknown(a);
    }
}

static void op_o(struct aspsx* a, struct cursor* k, uint16_t w) {
    if (w == W("ri")) { /* 2.56: the function is left as it was */
        if (a->v->imm_reg_op)
            a->alu_funct = 0x25;
        a->alu_iop = 0x3400;
        a->imm_unsigned = true;
        a->imm_negate = false;
        a->imm_mode = IMM_REQUIRED;
    } else if ((w & 0xFF) == 'r') {
        k->p--;
        set_alu(a, 0x25, 0x3400, true, false, IMM_ANY);
    } else {
        unknown(a);
    }
    alu3(a, k);
}

static void op_r(struct aspsx* a, struct cursor* k, uint16_t w) {
    if (isa(a, ISA_I | ISA_II) && w == W("fe")) {
        no_operands(a, k, 0x42000010, false);
    } else if (w == W("em")) {
        op_rem(a, k, 0x1A);
    } else if (w == W("ol") || w == W("or")) {
        op_rotate(a, k, w == W("ol") ? 0 : 2);
    } else if (w == W("ou")) { /* round */
        a->imm_unsigned = false;
        uint16_t w2 = two(k);
        k->p += 2;
        if (w2 != W("nd"))
            unknown(a);
        fp_round_op(a, k, 0x4400000C, 0x44000008, 0, 0xFFFC);
    } else if (isa(a, ISA_IV) && (w == W("ec") || w == W("sq"))) {
        uint16_t w2 = two(k);
        k->p += 2;
        if (w2 != (w == W("ec") ? W("ip") : W("rt")))
            unknown(a);
        fp2(a, k, w == W("ec") ? 0x44000015 : 0x44000016, FMT_S | FMT_D);
    } else {
        unknown(a);
    }
}

static void op_s(struct aspsx* a, struct cursor* k, uint16_t w) {
    if (w == W("ll"))
        shift_op(a, k, 0, 4, 0);
    else if (w == W("lt"))
        set_op(a, k, SET_LT);
    else if (w == W("le"))
        set_op(a, k, SET_LE);
    else if (w == W("gt"))
        set_op(a, k, SET_GT);
    else if (w == W("ge"))
        set_op(a, k, SET_GE);
    else if (w == W("eq"))
        set_op(a, k, SET_EQ);
    else if (w == W("ne"))
        set_op(a, k, SET_NE);
    else if (w == W("ra"))
        shift_op(a, k, 3, 7, 0);
    else if (w == W("rl"))
        shift_op(a, k, 2, 6, 0);
    else if (w == W("ub")) {
        if (*k->p == '.')
            fp3(a, k, 0x44000001);
        else
            alu_add(a, k, 0x22, 0x2000, true);
    } else if (w == W("wc"))
        cop_mem(a, k, 0xE000);
    else if (w == W("wl"))
        mem(a, k, 0xA800);
    else if (w == W("wr"))
        mem(a, k, 0xB800);
    else if (w == W("ys")) {
        uint16_t w2 = two(k);
        k->p += 2;
        if (w2 != W("ca"))
            unknown(a);
        w2 = two(k);
        k->p += 2;
        if (w2 != W("ll"))
            unknown(a);
        trap(a, k, 0x0C);
    } else if (w == W(".d"))
        fp_mem(a, k, 0xE400, true);
    else if (w == W(".s"))
        fp_mem(a, k, 0xE400, false);
    else if (isa(a, MIPS2) && w == W("dc"))
        cop_mem(a, k, 0xF000);
    else if (isa(a, MIPS2) && w == W("yn")) {
        next(k);
        if (k->c != 'c')
            unknown(a);
        no_operands(a, k, 0x0F, false);
    } else if (isa(a, MIPS2) && w == W("qr")) {
        next(k);
        if (k->c != 't')
            unknown(a);
        fp2(a, k, 0x44000004, FMT_S | FMT_D);
    } else if (isa(a, MIPS3) && w == W("cd"))
        mem(a, k, 0xF000);
    else if (isa(a, MIPS3) && w == W("dl"))
        mem(a, k, 0xB000);
    else if (isa(a, MIPS3) && w == W("dr"))
        mem(a, k, 0xB400);
    else if (isa(a, ISA_IV) && w == W("dx"))
        fp_indexed(a, k, 0x4C000009);
    else if (isa(a, ISA_IV) && w == W("wx"))
        fp_indexed(a, k, 0x4C000008);
    else if ((w & 0xFF) == 'b') {
        k->p--;
        mem(a, k, 0xA000);
    } else if ((w & 0xFF) == 'h') {
        k->p--;
        mem(a, k, 0xA400);
    } else if ((w & 0xFF) == 'w') {
        k->p--;
        mem(a, k, 0xAC00);
    } else if (isa(a, MIPS2) && (w & 0xFF) == 'c') {
        k->p--;
        mem(a, k, 0xE000);
    } else if (isa(a, MIPS3) && (w & 0xFF) == 'd') {
        k->p--;
        mem(a, k, 0xFC00);
    } else
        unknown(a);
}

static void op_t(struct aspsx* a, struct cursor* k, uint16_t w) {
    if (isa(a, MIPS2)) {
        if (w == W("eq")) {
            op_trap_cond(a, k, 0x34, 0x40C, false);
            return;
        }
        if (w == W("ne")) {
            op_trap_cond(a, k, 0x36, 0x40E, false);
            return;
        }
        if (w == W("lt")) {
            op_trap_cond(a, k, 0x32, 0x40A, true);
            return;
        }
        if (w == W("ge")) {
            op_trap_cond(a, k, 0x30, 0x408, true);
            return;
        }
    }
    if (isa(a, ISA_I | ISA_III | ISA_IV) && w == W("lb")) {
        uint32_t op = 0x42000000;
        next(k);
        if (k->c == 'p') {
            op |= 8;
        } else if (k->c == 'r') {
            op |= 1;
        } else if (k->c == 'w') {
            next(k);
            if (k->c == 'i')
                op |= 2;
            else if (k->c == 'r')
                op |= 6;
            else
                unknown(a);
        } else {
            unknown(a);
        }
        no_operands(a, k, op, false);
        return;
    }
    if (w != W("ru"))
        unknown(a);
    a->imm_unsigned = false;
    uint16_t w2 = two(k);
    k->p += 2;
    if (w2 != W("nc"))
        unknown(a);
    fp_round_op(a, k, 0x4400000D, 0x44000009, 3, 2);
}

static void op_u(struct aspsx* a, struct cursor* k, uint16_t w) {
    if (w == W("lh"))
        op_ulh(a, k);
    else if (w == W("lw"))
        op_ulw(a, k);
    else if (w == W("sh"))
        op_ush(a, k);
    else if (w == W("sw"))
        op_unaligned_pair(a, k, 0xB800, 0xA800, 3, false);
    else if (isa(a, MIPS3) && w == W("ld"))
        op_unaligned_pair(a, k, 0x6C00, 0x6800, 7, true);
    else if (isa(a, MIPS3) && w == W("sd"))
        op_unaligned_pair(a, k, 0xB400, 0xB000, 7, false);
    else
        unknown(a);
}

/* asm: asm_line's optab dispatch (2.56): `k->c` is the first letter */
void op_dispatch_256(struct aspsx* a, struct cursor* k) {
    uint16_t w = two(k);
    k->p += 2;
    switch (k->c) {
    case 'a':
        op_a(a, k, w);
        break;
    case 'b':
        op_b(a, k, w);
        break;
    case 'c':
        op_c(a, k, w);
        break;
    case 'd':
        op_d(a, k, w);
        break;
    case 'e': /* eret */
        if (!isa(a, MIPS3) || w != W("re"))
            unknown(a);
        next(k);
        if (k->c != 't')
            unknown(a);
        no_operands(a, k, 0x42000018, true);
        break;
    case 'f': /* floor */
        if (w != W("lo"))
            unknown(a);
        a->imm_unsigned = false;
        w = two(k);
        k->p += 2;
        if (w != W("or"))
            unknown(a);
        fp_round_op(a, k, 0x4400000F, 0x4400000B, 3, 0);
        break;
    case 'j':
        op_j(a, k, w);
        break;
    case 'l':
        op_l(a, k, w);
        break;
    case 'm':
        op_m(a, k, w);
        break;
    case 'n':
        op_n(a, k, w);
        break;
    case 'o':
        op_o(a, k, w);
        break;
    case 'p':
        if (!isa(a, ISA_IV) || w != W("re"))
            unknown(a);
        op_pref(a, k);
        break;
    case 'r':
        op_r(a, k, w);
        break;
    case 's':
        op_s(a, k, w);
        break;
    case 't':
        op_t(a, k, w);
        break;
    case 'u':
        op_u(a, k, w);
        break;
    case 'x':
        if (w != W("or"))
            unknown(a);
        set_alu(a, 0x26, 0x3800, true, false, IMM_ANY);
        next(k);
        if (k->c == 'i')
            a->imm_mode = IMM_REQUIRED;
        else
            k->p--;
        alu3(a, k);
        break;
    default:
        unknown(a);
    }
}
