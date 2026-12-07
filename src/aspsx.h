/*
 * ASPSX in C: a reimplementation of Psy-Q ASPSX 1.05 - 2.56 (the MIPS
 * assembler of the PlayStation SDK), written from the disassembly. See
 * README.md and docs/.
 *
 * "asm:" comments name the original routine(s) or variables a definition
 * replaces, as named in the disassembly.
 */
#ifndef ASPSX_H
#define ASPSX_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <setjmp.h>

#include "messages.h"

/* lex.c */

/* asm: char_class (the xlat table) */
enum {
    CC_SYM_START = 1, /* letter, '_', '$', '.' */
    CC_SYM_CHAR = 2,  /* may continue a symbol name */
    CC_DIGIT = 4,
};

extern const uint8_t char_class[256];

static inline bool is_sym_start(int c) {
    return char_class[c & 0xFF] & CC_SYM_START;
}
static inline bool is_sym_char(int c) {
    return char_class[c & 0xFF] & CC_SYM_CHAR;
}
static inline bool is_digit(int c) { return char_class[c & 0xFF] & CC_DIGIT; }

/* Sum of the name's characters mod 256; `*len` gets the length (up to the
 * first non-symbol character). */
uint8_t sym_hash(const char* name, size_t* len);

/* `*p` points just after the escape letter `c`; an octal escape reads more
 * digits from it. */
uint8_t escape_char(int c, const char** p, bool octal3);

/* `first`: value of the digit already read. Advances `*p` past the character
 * that ended the number. */
uint32_t parse_decimal(int first, const char** p);

/* arith.c */

uint32_t udiv32(uint32_t n, uint32_t d, uint32_t* rem);
uint32_t sdiv32(uint32_t n, uint32_t d, uint32_t* rem);

/* fmt.c */

size_t fmt_ulong(char* out, uint32_t v); /* decimal, no terminator */
void fmt_long(char* out, uint32_t v);    /* signed decimal, NUL-terminated */
size_t fmt_uint(char* out, uint16_t v);  /* decimal, no terminator */

/* float.c */

/* Kept between literals: the original reuses its scratch words when an
 * exponent is beyond its tables. */
struct flt_state {
    uint32_t low;   /* single: bits below the mantissa (asm: D_855E) */
    uint64_t dlow;  /* double: likewise (asm: D_87BA) */
    uint64_t dprod; /* double: last mantissa product (asm: D_87D4) */
};

bool flt_parse(int c, const char** p, struct flt_state* st, uint32_t* bits);
bool dbl_parse(int c, const char** p, struct flt_state* st, uint64_t* bits);
void libc_float(int c, const char** p, bool dbl, bool v234, uint64_t* bits);
uint64_t watcom_strtod(const char* s, bool v234);
uint32_t watcom_dtof(uint64_t d);

/* heap.c */

/*
 * The LNK object identifies symbols and sections by the segment address of
 * their block in the original's heap, so every allocation and free of the
 * original is mirrored, in order and size. Only the bookkeeping; data lives
 * in C memory. (asm: heap_init, mem_alloc, mem_free, mem_shrink, mem_largest)
 */
struct heap_block {
    uint16_t seg, size; /* paragraphs */
};

struct heap {                       /* free blocks, in address order: */
    struct heap_block free[0x4000]; /* at most half the 7000h paragraphs */
    size_t nfree;
};

void* xrealloc(void* p, size_t n);
void* xcalloc(size_t n);
void heap_init(struct heap* h, uint16_t base, uint16_t size);
uint16_t heap_alloc(struct heap* h, uint16_t paras); /* 0: exhausted */
uint16_t heap_alloc_bytes(struct heap* h, uint16_t bytes);
void heap_free(struct heap* h, uint16_t seg, uint16_t paras);
uint16_t heap_largest(struct heap* h);

/* symbols */

enum {                     /* symbol flags (asm: symbol block +6) */
       SYM_CONST = 0x0001, /* value set by '=' / .set */
       SYM_LABEL = 0x0002, /* defined label */
       SYM_COMM = 0x0008,  /* .comm */
       SYM_LCOMM = 0x0010, /* .lcomm */
       SYM_XREF = 0x0040,  /* referenced while undefined */
       SYM_GLOBL = 0x0080, /* .globl */
       SYM_FUNC = 0x0100,
       SYM_SECTION = 0x1000,
       SYM_REGISTER = 0x2000,
       SYM_NOGP = 0x4000, /* 2.77: never $gp-relative (INI NOGP=, -x) */
};

struct symbol {
    struct symbol* next; /* hash chain (asm: +0) */
    uint16_t seg;        /* the original's block address (the LNK id in 1.x) */
    uint16_t id;         /* 2.x: the LNK id, from a counter (asm: +10h) */
    uint32_t value;      /* asm: +2..+5; labels: section << 24 | offset */
    struct symbol* data_sect; /* 2.x: .comm / .extern placement (asm: +8) */
    uint16_t flags;
    uint8_t len8; /* stored length byte (asm: +8) */
    uint16_t len;
    uint32_t gas_mark; /* --gas: pass-through blocks before its definition */
    char name[];
};

/* debug information (dir.c) */

/*
 * A debug block in the original's heap: a function (.ent / .def .bf, 2Ch
 * bytes), a lexical block (.begin / .def .bb, 1Ch) or a .def (3Ah). Kept as
 * raw words because misused directives write one block type through another's
 * fields. Links are heap addresses (0: none).
 */
struct dbg {
    uint16_t seg;
    uint16_t w[32];
};

enum { /* word indexes into struct dbg */
       F_NEXT = 0,
       F_CHILD = 1,
       F_DEFS = 2,
       FN_SYM = 3,
       FN_SECT = 4,
       FN_START = 5,
       FN_END = 7,
       FN_FILE = 9,
       FN_LINE = 10,
       FN_END_LINE = 12,
       FN_FRAME_REG = 14,
       FN_FRAME_SIZE = 15,
       FN_RET_REG = 17,
       FN_MASK = 18,
       FN_MASK_OFFSET = 20,
       FN_FMASK = 22, /* 2.56 */
       FN_FMASK_OFFSET = 24,
       BL_UP = 3,
       BL_START = 4,
       BL_END = 7,
       BL_LINE = 10,
       BL_END_LINE = 12,
       DF_SYM = 1,
       DF_LINE = 2,
       DF_VAL = 4,
       DF_SCL = 7,
       DF_TYPE = 8,
       DF_SIZE = 9,
       DF_NDIMS = 11,
       DF_DIMS = 12,
       DF_TAG = 28,
       DIM_MAX = 9, /* the 9th overlaps the tag, as in the original */
};

enum { /* .def .bb / .eb / .bf / .ef markers */
       DEF_BB = 'b' | 'b' << 8,
       DEF_EB = 'e' | 'b' << 8,
       DEF_BF = 'b' | 'f' << 8,
       DEF_EF = 'e' | 'f' << 8,
};

struct file_rec { /* .file (asm: 65h-byte block; 2.67: 40Bh) */
    struct file_rec* next;
    uint16_t seg;
    uint32_t num; /* 1.x - 2.56: the low word */
    uint16_t id;  /* 2.x: the LNK id */
    uint8_t len;
    char path[0x4400]; /* the original: 60h (2.67: 400h) bytes, then on */
    char* given; /* the name as written, for DWARF (not in the original) */
};

/* version.c */

struct aspsx_version {
    const char* name; /* "1.05" */
    int id;           /* 105 */
    const char* banner;
    uint16_t dgroup;        /* where the emulator loads DGROUP */
    bool li_float;          /* li.s / li.d */
    bool file_escapes;      /* .file "name" with \ escapes */
    bool fn_records_need_g; /* function debug records only with -g */
    bool fn_first_only;     /* 1.07: the -g heap-byte bug, approximated as one
                               function */
    bool opt_u;             /* -u accepted */
    bool counter_ids; /* 2.x: LNK ids from a counter, not heap addresses */
    bool idiv;   /* 2.x: / and % by x86 idiv (remainder: sign of dividend) */
    bool ctors;  /* 2.x: .ctors and .dtors sections */
    bool octal3; /* 2.21: octal escapes of at most three digits */
    bool full_names; /* 2.x: sources known by their full path */
    bool
        cop_operands; /* 2.x: coprocessor / lwl / lwr operands skip check_reg */
    const char* usage;     /* 2.x: the usage text (version line first) */
    bool group_gp_section; /* 2.34: -s adds an unprefixed .sdata ($gp base); -s
                              -name */
    bool opt_0;            /* 2.34: -0 */
    bool gp_rel;           /* 2.x: .sdata / .sbss accesses through $gp */
    bool dirs_2x;          /* 2.08: .skip .title */
    bool cond_asm; /* 2.21: .if .else .endif .equ .fill .section, bare .end */
    bool imm_after_align_bug; /* 2.34: ALU immediate read from the code after
                                 padding */
    bool align_fill;          /* 2.34: .align's fill is any expression, used for
                                 short padding too */
    bool imm_neg_late;  /* 2.34: sub immediates negated after the range check */
    bool tail_space;    /* 2.34: the command tail ends in a blank */
    bool branch_record; /* 2.56: a branch displacement is always a pass-2 record
                         */
    bool dirs_256;      /* 2.56: .bss .org .set mipsN */
    bool opt_m;         /* 2.56: -mipsN -mcpu= -m4650 -mfpNN */
    bool ops_256; /* 2.56: op-codes as in insn256.c (FPU, MIPS II-IV, R4650) */
    bool fmask;   /* 2.56: .fmask, function records 56h */
    bool fp_regs; /* 2.56: $at, $f0-$f31, $fcc0-$fcc7 */
    bool ops_2x;  /* 2.21: abs neg not rol ror set macros ul* us* lcop scop */
    bool lower_keywords;      /* 2.21: op-codes and directives in any case */
    bool underscore_line;     /* 2.21: .bf line record at the last '_' label */
    bool jump_record;         /* 2.21: j / jal to a constant: a patch record */
    bool branch_sword;        /* 2.21: branch displacements: patch 1Eh (1Ah) */
    bool extern_size;         /* 2.21: .extern name,size: an external */
    bool div_break_bug;       /* 2.08: div overflow check "break" 1770h */
    bool local_99;            /* 2.56: local labels 0-99, "$_n_count" */
    bool li_signed_first;     /* 2.56: li tries addiu first; macro warnings */
    bool path_case;           /* 2.56: full paths keep their case */
    bool path_net_slash;      /* 2.34: "//" starts a network name too */
    bool text_mode_out;       /* 2.56: console output in text mode ("\r\r\n") */
    bool semicolon_same_line; /* 2.34: no new line number after ';' */
    bool hazards; /* 2.34: load-delay checks in the handlers, HI/LO window */
    bool mem_lo_in_insn;  /* 2.34: sym(base) as lui / addu / access with lo */
    bool keep_obj;        /* 2.34: the object file stays after errors */
    bool all_blank_runs;  /* 2.x: every blank run becomes one space */
    bool def_size_short;  /* 2.x: a .def with only .size is a DEF (52h) */
    bool lcomm_align4;    /* 2.x: .lcomm sizes rounded up to 4 */
    bool libc_floats;     /* 2.x: literals through the Watcom strtod */
    bool strtod_234;      /* 2.34 / 2.56: the later strtod_ */
    bool code_chain;      /* 2.x: a full code buffer chains to a new one
                           * (F6), the record stream never spills */
    bool indented_labels; /* 2.x: labels need ':', may be indented; keywords any
                             case */
    bool hilo;            /* 2.67: %hi() / %lo() in expressions */
    bool file_numbers; /* 2.67: every .file keeps its number, .loc finds it */
    bool opt_P;        /* 2.67: -P<dir>: .file names as dir + base name */
    bool lcomm_pow2; /* 2.67: .lcomm aligned to its size's power of 2 (<= 16) */
    bool dshift32;   /* 2.67: dsll / dsrl / dsra 32..63 as the *32 forms */
    bool imm_reg_op; /* 2.67: big addiu, subiu, ori via addu, subu, or */
    bool ldc1_double;  /* 2.67: l.d / s.d / li.d are ldc1 / sdc1 */
    bool unaligned_at; /* 2.67: ul* / us* base + offset through emit_at_addr */
    bool set_imm_sign; /* 2.67: slt / set / bgt immediates: fixed signedness */
    bool abs_no_at;    /* 2.67: abs without the $at check */
    bool gprel;        /* 2.72: $gp accesses: patch 64h */
    bool gp_sym_plus;  /* 2.77: sym+n through $gp too */
    bool opt_x;        /* 2.77: -x: small .extern symbols through $gp */
    bool opt_x_names;  /* 2.79: -xname,... / -x@file: NOGP names */
    bool ini;          /* 2.77: [ASPSX] NOGP= in SN.INI / PSYQ.INI */
    bool lf_messages;  /* 2.77: message texts end lines in LF */
    bool dli;          /* 2.77: dli (MIPS III) */
    bool unaligned_left;  /* 2.77: ulw / usw / uld / usd: left half first */
    bool jr_no_rec;       /* 2.77: jr / jalr leave no record for wait_hilo */
    bool line_flush_0;    /* 2.77: a line record after a flush: offset 0 */
    bool debug_always;    /* 2.81: debug records without -g; -g unknown */
    bool la_gp;           /* 2.81: la of a small symbol: addiu rt,$gp,sym */
    bool ops_281;         /* 2.81: dabs, drem, dremu, dla */
    bool dword;           /* 2.81: .dword */
    bool ctors_rs;        /* 2.81: .ctors / .dtors (2.21 - 2.79: .ctot) */
    bool comma_blanks;    /* 2.81: blanks after a comma dropped */
    bool bf_keep_frame;   /* 2.81: .endef of a .bf leaves the frame register */
    bool gp_patch_error;  /* 2.81: a known 64h / 66h patch: internal error */
    bool opt_g_noop;      /* 2.86: -g, -g0, -g1 accepted and ignored */
    bool opt_c;           /* 2.86: -c: frames 16 bytes smaller */
    bool dli64;           /* 2.86: dli rt,0x... as a 64-bit literal */
    bool div_imm;         /* 2.86: div rd,rs,imm; div $0,rs,rt; no checks for
                             rt $at; ddiv / drem overflow via dsll32 */
    bool dsub_negate;     /* 2.86: dsub / dsubu immediates negated */
    uint16_t word_at_10h; /* 2.21 / 2.34: a .begin at a constant takes its
                             section id from address 10h */
    uint16_t buf_size;    /* code / record buffer (1.x 2000h, 2.x 8000h) */
    uint16_t spill_at;    /* spilled when a buffer passes this */
    uint16_t obj_flush;   /* pass 2 flushes object records past this */
};

const struct aspsx_version* find_version(const char* name);

/* the assembler */

/* A position in the statement: `c` is the current character, `p` points
 * just after it (the original's AL and SI). */
struct cursor {
    const char* p;
    int c;
};

/* Code and record buffers (asm: code_seg, tmp_seg): spilled to the pool when
 * either passes spill_at at the start of a statement. One statement can write
 * past the end (in the original into whatever follows), hence the slack. */
#define NO_REC SIZE_MAX
enum {
    MAX_SECTIONS = 64,
    LINE_MAX = 512,
    BUF_SIZE = 0x8000,
    CODE_BUF = BUF_SIZE + 0x8000,
    TMP_BUF = BUF_SIZE + 0x8000,
    POOL_MAX = 0x400
};

struct pool_block { /* spilled buffers (asm: pool_tab, pool_seg) */
    bool in_heap;   /* a 16 KB heap block; else the temporary file */
    uint16_t seg;
    uint8_t data[2 * BUF_SIZE];
};
enum { IMM_ANY = 0, IMM_FORBIDDEN = 1, IMM_REQUIRED = 0xFF };

/*
 * The original reads sources through a 16 KB DGROUP buffer (src_buf): the
 * first 16 KB, then, whenever the next line starts in the last 512 bytes,
 * those move to the front and the next 15.5 KB follow. A short read ends with
 * 1Ah; a full buffer has no end mark, so a scan for the end of a line (LF-only
 * file, error) runs on into the value stack, the file name and symbol hash
 * tables, and the banner text, which starts with a CR. dmem reproduces that
 * memory so such scans stop at the same byte.
 */
enum {
    DM_BUF = 0x4000,        /* src_buf */
    DM_TAIL = 0x3E00,       /* refill when a line starts at or after this */
    DM_VS = 0x4002,         /* vs_base */
    DM_FILE_NAMES = 0x4202, /* file_names: segment per file number */
    DM_HASH = 0x4602,       /* sym_hash_tab */
    DM_MSG = 0x4820,        /* msg_psy_q_aspsx_version: "\r\n..." */
    DM_SIZE = DM_VS + 0xACE,
};

struct source {        /* a source file being read */
    struct source* up; /* the file that included it */
    char* data;        /* contents */
    size_t len;
    size_t base;     /* file offset of src_buf[0] (asm: src_pos) */
    size_t line_ptr; /* of the including file, while it waits */
    unsigned file_no;
    uint32_t line_no;  /* of the including file, while it waits */
    uint16_t line_seg; /* heap block of push_line_src (0: main file) */
};

/* --gas (gas.c): pass-through source lines, kept in pass 1 and written at
 * their place in the section stream. */
struct gas_pass {
    bool on;
    bool in_app, in_hack; /* inside #APP ... #NO_APP / an include-asm wrapper */
    char** text;
    uint32_t* skip; /* .balign: the padding bytes it replaces */
    uint16_t* sect; /* .balign: LNK id of its section (0: plain text) */
    uint32_t ntext, cap;
    bool any; /* pass-through text so far */
    /* --elf-with-gas-passthrough=<as>: an ELF object when there is none,
     * else GNU as source that the program assembles, with --gas-arg
     * arguments */
    bool elf;
    const char* as_prog;
    const char** as_args;
    int nas_args;
    /* --gas-bss-commons: the .comm names, in the order of the source */
    bool bss_commons;
    char** comm;
    uint32_t ncomm, capcomm;
};

struct aspsx {
    const struct aspsx_version* v;
    struct heap heap;
    uint16_t dgroup; /* the original's DGROUP segment */

    /* options */
    bool quiet, debug, warn;
    bool lf; /* --lf / ASPSX_LF=1: a lone LF reads as CRLF (not in the original)
              */
    bool large_heap; /* --large-heap (not in the original) */
    bool at_avail, opt_macro, opt_reorder, opt_volatile;
    uint16_t gp_size;
    /* source name (D_16C0, 256 bytes), object name (tmp_name_buf), include
     * paths NUL-separated, ending at an empty one (inc_paths, 1 KB); sized
     * for what the original writes past their ends */
    char src_name[0x200], obj_name[0x200];
    char inc_paths[0x400 + 0x4000];
    char file_prefix[0x4000]; /* 2.67: -P */
    bool opt_x;               /* 2.77: -x */
    bool cmd_ah; /* AH nonzero after parse_cmdline (left by -mips / -mfp /
                    -m4650) */

    /* errors */
    unsigned error_count, warn_count, max_errors;
    int exit_code;
    bool banner;        /* asm: D_16B2: no source line echo */
    jmp_buf err_resume; /* asm: err_resume / err_sp */
    struct msg_arg {    /* message arguments in order (asm: err_arg) */
        uint32_t v;     /* %d %h %c %l %f */
        const char* s;  /* %s */
        const struct symbol* sym; /* %n */
    } err_arg[4];

    /* symbols and sections */
    struct symbol* hash[256];
    struct symbol* by_seg[0x10000]; /* heap address -> symbol */
    struct symbol* sect_sym[MAX_SECTIONS];
    unsigned sect_count, cur_sect;
    uint32_t sect_pc, sect_pc_tab[MAX_SECTIONS], sect_mark;
    struct symbol *sect_rdata, *sect_text, *sect_data, *sect_sdata, *sect_sbss,
        *sect_bss, *sect_ctors, *sect_dtors;
    uint32_t common_size, lcommon_size;

    /* source */
    struct source* src;
    char** file_names; /* per file number; 1.x: at most 0x200 */
    unsigned nfiles, file_no;
    uint32_t line_no, lines_total;
    char line_buf[DM_SIZE];        /* a line can run to the end of dmem */
    char cmd_tail[0x4000 + 0x100]; /* the joined arguments */
    uint8_t dmem[DM_SIZE + 1];     /* src_buf ... (see struct source) */
    /* the file name and hash tables and num_buf as dgroup_tables puts them
     * in dmem, rebuilt when a file or a hash chain's first symbol is added */
    uint8_t dgroup_img[DM_MSG + 1 - DM_FILE_NAMES];
    bool dgroup_dirty;
    size_t line_ptr;    /* next byte in dmem (asm: line_ptr) */
    uint16_t* file_seg; /* asm: file_names */
    unsigned files_cap;
    const char* line_start; /* the statement in the source (asm: D_15BC) */
    uint8_t xlat[256];      /* read_line's character table */

    /* statement */
    int label_state; /* 0 none, 1 defined, 2 multiply defined */
    struct symbol* label_sym;
    unsigned local_count[100]; /* 1.x - 2.34: 0-9; 2.56: 0-99 */

    /* pass 1 output: code buffer and temporary record stream */
    uint8_t code[CODE_BUF];
    size_t code_ptr;
    uint8_t* tmp; /* 1.x: TMP_BUF bytes; 2.x keeps all of pass 1 (32 MB) */
    size_t tmp_ptr;
    unsigned tmp_file; /* asm: D_1590 (file of the last line marker) */
    uint32_t tmp_line; /* asm: D_158C */
    uint16_t code_seg, tmp_seg;
    struct pool_block* pool[POOL_MAX];
    unsigned pool_count, pool_next;
    bool pool_in_heap; /* asm: pool_in_mem */
    uint32_t tmp_size; /* bytes in the temporary file */

    /* object output */
    FILE* obj;
    uint8_t objbuf[0x4000];
    size_t objlen;
    size_t code_done; /* code bytes written in pass 2 */
    size_t p2_pos;    /* next temporary record in pass 2 */

    struct flt_state flt;

    /* debug information */
    struct dbg* dbg_by_seg[0x10000];          /* heap address -> debug block */
    uint16_t func_first, func_last, func_cur; /* asm: func_first ... */
    uint16_t defs_first, defs_last;           /* asm: D_1640, D_1642 */
    uint16_t def_cur;                         /* asm: D_1646 */
    struct dbg* def_stale;
    struct file_rec* file_list;
    uint16_t dbg_file;      /* asm: D_1672 */
    uint32_t dbg_line;      /* asm: D_1674 */
    uint16_t globl_code;    /* asm: D_1626 */
    size_t underscore_code; /* 2.x: code offset of the last label starting with
                               _ (D_0A6B8) */
    uint16_t next_id;       /* 2.x: the LNK id counter (asm: next_macro_arg) */
    uint16_t line_file;     /* file of the last line record (asm: D_161C) */
    uint32_t line_last;     /* its line (asm: D_1618) */

    /* instructions */
    uint8_t load_reg;  /* target of the last load (asm: load_reg) */
    int op_reg[4];     /* operand registers or -1 (2.56: four operands) */
    size_t op_expr[4]; /* operand expressions (value-stack ends) or 0 */
    int op_count;
    /* shared encoder parameters; persist between statements as in the
     * original */
    uint32_t alu_funct; /* R-type function (asm: D_848A; 2.56 G_413A30) */
    uint16_t alu_iop;   /* I-type op-code, high half (asm: D_848C) */
    bool imm_unsigned;
    bool imm_negate;   /* asm: D_849C */
    uint8_t imm_mode;  /* asm: D_849E: IMM_* */
    uint32_t mem_op;   /* load / store / branch op-code, high half (asm: D_8486;
                          2.56 G_413A2C, also whole FPU words) */
    uint32_t zero_op;  /* 2.56: bgt / bge / ble / blt against 0 (asm D_0A424) */
    bool branch_swap;  /* asm: D_849F */
    bool mul_check;    /* mulo / mulou overflow check (asm: D_84A0) */
    bool div_quotient; /* div (mflo) vs rem (mfhi) (asm: D_849D) */
    bool div64;        /* ddiv / drem (2.86 asm: D_414BFB -2 / 2) */
    uint8_t cop_unit;  /* asm: D_8499 */
    /* 2.x: check_reg is off for the operand being parsed (asm: D_0A43F) and
     * for the second one (D_0A440) */
    bool nocheck, nocheck2;
    /* 2.56: what operand n may be (general / FP register / either, set by
     * use); an FP operand gets no $at check (asm D_0A41C[n]) */
    uint8_t cop_kind[4];
    uint8_t isa, isa_default; /* 2.56: MIPS level bit (asm D_0A5B4, D_0A43D) */
    uint32_t cpu;             /* 2.56: -mcpu (4650: no HI/LO window) */
    uint8_t fp_bits;          /* 2.56: -mfp32 / -mfp64 */
    uint8_t cop2_wait;        /* 2.56: the cop2 window (asm D_0A440) */
    uint8_t fp_wait;          /* 2.56: the FP condition window (asm D_0A43F) */
    bool imm_neg_late; /* emit_imm16: negate the fitting constant (2.34 sub) */
    char group_name[0x100]; /* 2.x -s (asm D_0AA4C) */
    bool group_dash;        /* 2.34: -s -name */
    struct symbol* group;   /* (asm D_0A6BC) */
    struct symbol* gp_base; /* the section $gp addresses from (asm F_0E22C) */
    bool no_div_check;      /* -0 (asm F_0E287) */
    /* 2.86 -c (asm: opt_compact_frames, shrink_frame, frame_size,
     * frame_alloc_at, frame_free_at); an addiu word by pool block (pool_count:
     * the current buffer) and offset */
    bool opt_compact, shrink_frame;
    int32_t frame_size;
    struct frame_word {
        bool set;
        unsigned block;
        size_t at;
    } frame_alloc, frame_free;
    bool in_pass2;
    uint32_t cond_depth; /* 2.x: open .if blocks (asm D_0A5EC) */
    unsigned cond_file;  /* where the last skip started (asm D_0A6C0) */
    uint32_t cond_line;  /* (asm D_0A6C4) */
    int op_index;        /* 2.56: the operand being parsed (asm D_0A441) */
    uint8_t li_kind;     /* 1.07 li.s / li.d: 's' or 'd' (asm: E_849B) */
    bool la_lo;          /* 2.67: emit_la writes LO16 (asm: D_413AAE) */
    /* 2.34 hazards: the HI/LO window (asm: F_0DA70), the last instruction
     * is a branch wait_hilo may move (F_0DA68) with its record (F_0DA60;
     * F_0DA64: a branch, whose tree holds the pc), the last expression
     * record written (F_0E14C) */
    uint8_t hilo_wait;
    bool movable, move_two;
    size_t move_rec, last_rec;

    /* value stack (expr.c), inside dmem: the folding rules' look-back sees
     * the end of src_buf below it */
    uint8_t* vs;       /* = dmem + DM_VS (asm: vs_base) */
    size_t di, vs_ptr; /* top while evaluating / of the last expression */
    bool expr_known;
    uint32_t expr_value;

    struct gas_pass gas;
};

/* the symbol's id in the object file */
static inline uint16_t lnk_id(const struct aspsx* a, const struct symbol* s) {
    return a->v->counter_ids ? s->id : s->seg;
}

uint16_t next_lnk_id(struct aspsx* a);

/* 2.x: give a symbol the next LNK id */
static inline void new_id(struct aspsx* a, struct symbol* s) {
    if (a->v->counter_ids)
        s->id = next_lnk_id(a);
}

/* msg.c */
void print_char(struct aspsx* a, int c);
void print_str(struct aspsx* a, const char* s);
void print_crlf(struct aspsx* a);
void print_int(struct aspsx* a, uint16_t v);
void print_long(struct aspsx* a, uint32_t v);
void report_msg(struct aspsx* a, const char* msg, bool warning);
void report_error(struct aspsx* a, const char* msg);
void warn(struct aspsx* a, const char* msg, uint32_t arg);
_Noreturn void asm_error(struct aspsx* a, const char* msg);
_Noreturn void asm_fatal(struct aspsx* a, const char* msg);

/* main.c */
_Noreturn void exit_program(struct aspsx* a);

/* stream.c */
void tmp_put_line(struct aspsx* a);
void tmp_rec_word(struct aspsx* a, uint8_t type, uint16_t v);
void begin_text(struct aspsx* a);
void set_section(struct aspsx* a, struct symbol* sect);
void end_pass1(struct aspsx* a);
void tmp_space(struct aspsx* a, uint32_t size);
void spill_buffers(struct aspsx* a);
void spill_buffers_at(struct aspsx* a, size_t limit);
uint16_t mem_alloc(struct aspsx* a, uint16_t paras);
uint16_t mem_alloc_bytes(struct aspsx* a, uint16_t bytes);
void pool_replay(struct aspsx* a);
void code_chain_begin(struct aspsx* a);

/* dir.c */
void dir_dispatch(struct aspsx* a, struct cursor* k);
void frame_addiu(struct aspsx* a, uint32_t w);
void dir_include(struct aspsx* a, struct cursor* k);
void full_path(const char* in, char* out, const struct aspsx_version* v);

/* pass2.c */
void pass2(struct aspsx* a);

/* expr.c */
void eval(struct aspsx* a, struct cursor* k);
void eval_expr(struct aspsx* a, struct cursor* k);
void vs_binop(struct aspsx* a, uint8_t op);
void vs_new_slot(struct aspsx* a);
uint32_t arith(struct aspsx* a, uint8_t op, uint32_t left, uint32_t right);

/* insn.c */

/* the value-stack entry ending at `end` */
static inline uint8_t vtype(const struct aspsx* a, size_t end) {
    return a->vs[(ptrdiff_t)end - 1];
}
static inline uint32_t vconst(const struct aspsx* a, size_t end) {
    const uint8_t* b = a->vs + end - 5;
    return (uint32_t)(b[0] | b[1] << 8 | b[2] << 16 | (uint32_t)b[3] << 24);
}
static inline bool fits16s(uint32_t v) {
    return (uint32_t)(int32_t)(int16_t)v == v;
}

void op_dispatch(struct aspsx* a, struct cursor* k);
void tmp_put_expr(struct aspsx* a, uint8_t type, size_t end);
void emit_li(struct aspsx* a);
void vs_push(struct aspsx* a, uint32_t v);
void push_branch_base(struct aspsx* a);
bool gp_relative(struct aspsx* a, size_t e);
void gp_offset(struct aspsx* a, size_t e);

/* insn256.c */
void op_dispatch_256(struct aspsx* a, struct cursor* k);

/* operand.c */
void emit_long(struct aspsx* a, uint32_t w);
void emit_insn(struct aspsx* a, uint32_t w);
void emit_nop(struct aspsx* a);
void load_hazard(struct aspsx* a, int reg);
void emit_hilo(struct aspsx* a, uint32_t w);
void wait_hilo(struct aspsx* a, uint32_t w);
void fill_delay(struct aspsx* a);
void check_reg(struct aspsx* a, unsigned reg);
void align_long(struct aspsx* a);
void skip_blanks(struct aspsx* a, struct cursor* k);
void end_operand(struct aspsx* a, struct cursor* k);
size_t parse_operand(struct aspsx* a, struct cursor* k, int* reg);
unsigned parse_reg(struct aspsx* a, struct cursor* k);
void parse_operands(struct aspsx* a, struct cursor* k);
void operands_0(struct aspsx* a, struct cursor* k);
void operands_1(struct aspsx* a, struct cursor* k);
void operands_2up(struct aspsx* a, struct cursor* k);
void operands_01(struct aspsx* a, struct cursor* k);
void operands_1up(struct aspsx* a, struct cursor* k);

/* stmt.c */
void asm_line(struct aspsx* a);
void statement(struct aspsx* a, const char* p);

/* source.c */
void xlat_init(uint8_t t[256]);
FILE* open_dos(const char* name);
bool open_source(struct aspsx* a, unsigned file_no);
bool read_line(struct aspsx* a);

/* gas.c */
enum { GAS_TMP_TEXT = 0xEA, GAS_LNK_TEXT = 0x7E }; /* pass-through records */
bool gas_source_line(struct aspsx* a, const char* s, size_t n);
void gas_align(struct aspsx* a, uint32_t step, uint32_t pad);
void gas_comm(struct aspsx* a, const struct symbol* s);
bool gas_write(struct aspsx* a);

/* symbol.c */
struct symbol* sym_find_add(struct aspsx* a, const char** p);
struct symbol* sym_by_seg(struct aspsx* a, uint16_t seg);

#endif
