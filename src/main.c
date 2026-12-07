/* Start-up, the command line, pass 1 and the summary (asm: start). */
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include "aspsx.h"

/* As in the reference environments: the heap at segment 3000h, the rest of
 * conventional memory free. Override with ASPSX_HEAP=seg. */
enum { HEAP_BASE = 0x3000, HEAP_SIZE = 0x6FFF };

static const char* const sect_names[] = {
    ".rdata", ".text", ".data", ".sdata", ".sbss", ".bss", ".ctors", ".dtors",
};
static const struct {
    const char* name;
    uint8_t reg;
} reg_names[] = {
    {"$0", 0},    {"$1", 1},   {"$2", 2},   {"$3", 3},   {"$4", 4},
    {"$5", 5},    {"$6", 6},   {"$7", 7},   {"$8", 8},   {"$9", 9},
    {"$10", 10},  {"$11", 11}, {"$12", 12}, {"$13", 13}, {"$14", 14},
    {"$15", 15},  {"$16", 16}, {"$17", 17}, {"$18", 18}, {"$19", 19},
    {"$20", 20},  {"$21", 21}, {"$22", 22}, {"$23", 23}, {"$24", 24},
    {"$25", 25},  {"$26", 26}, {"$27", 27}, {"$28", 28}, {"$29", 29},
    {"$30", 30},  {"$31", 31}, {"$fp", 30}, {"$gp", 28}, {"$kt0", 26},
    {"$kt1", 27}, {"$sp", 29},
};

static struct symbol* add_section(struct aspsx* a, const char* name) {
    struct symbol* s = sym_find_add(a, &name);
    a->sect_sym[a->sect_count] = s;
    s->value = a->sect_count;
    s->flags = SYM_SECTION;
    new_id(a, s);
    a->sect_count++;
    return s;
}

/* asm: make_sections: the predefined sections, numbered in order */
static void make_sections(struct aspsx* a) {
    struct symbol** var[] = {
        &a->sect_rdata, &a->sect_text, &a->sect_data,  &a->sect_sdata,
        &a->sect_sbss,  &a->sect_bss,  &a->sect_ctors, &a->sect_dtors};
    size_t n = a->v->ctors ? 8 : 6;
    char name[sizeof a->group_name + 16];

    a->next_id = 1;
    if (a->group_name[0]) {         /* 2.x -s name */
        if (a->v->group_gp_section) /* 2.34: an unprefixed .sdata, the $gp base
                                     */
            a->gp_base = add_section(a, ".sdata");
        if (!a->group_dash) { /* the group */
            const char* p = a->group_name;
            a->group = sym_find_add(a, &p);
            a->group->flags = 0x400;
            a->group->value &= ~0xFFFFu;
            new_id(a, a->group);
        }
    }
    for (size_t k = 0; k < n; k++) { /* -s: the names get the prefix */
        snprintf(name, sizeof name, "%s%s", a->group_name, sect_names[k]);
        *var[k] = add_section(a, name);
        (*var[k])->data_sect = a->group; /* asm +8: the section's group */
    }
    if (!a->gp_base)
        a->gp_base = a->sect_sdata;
}

static struct symbol* predefine(
    struct aspsx* a, const char* name, uint16_t flags, uint32_t value) {
    struct symbol* s = sym_find_add(a, &name);
    s->flags = flags;
    s->value = value;
    return s;
}

/* asm: make_registers. 2.56 adds $at, the FP registers $f0-$f31 (register
 * numbers 20h-3Fh: bit 5 marks a floating point register) and the FP
 * condition codes $fcc0-$fcc7 (constants, flags 21h). */
static void make_registers(struct aspsx* a) {
    char name[8];

    for (size_t k = 0; k < sizeof reg_names / sizeof *reg_names; k++) {
        if (a->v->fp_regs && reg_names[k].reg == 30 &&
            reg_names[k].name[1] == 'f')
            predefine(a, "$at", SYM_REGISTER, 1); /* before $fp */
        predefine(a, reg_names[k].name, SYM_REGISTER, reg_names[k].reg);
    }
    if (!a->v->fp_regs)
        return;
    for (unsigned n = 0; n < 32; n++) {
        snprintf(name, sizeof name, "$f%u", n);
        predefine(a, name, SYM_REGISTER, 0x20 | n);
    }
    for (unsigned n = 0; n < 8; n++) {
        snprintf(name, sizeof name, "$fcc%u", n);
        predefine(a, name, 0x21, n);
    }
}

/* asm: init */
static void init(struct aspsx* a) {
    const char* base = getenv("ASPSX_HEAP");

    /* paragraphs; the 32-bit versions always get the default, the largest */
    const char* size = a->v->counter_ids ? NULL : getenv("ASPSX_HEAP_SIZE");
    uint16_t seg = base ? (uint16_t)strtoul(base, NULL, 16) : HEAP_BASE;
    /* --large-heap: the same start, up to the last segment; allocations
     * that fit the default heap keep their addresses */
    heap_init(&a->heap, seg,
              a->large_heap ? (uint16_t)(0xFFFF - seg)
              : size        ? (uint16_t)strtoul(size, NULL, 16)
                            : HEAP_SIZE);
    a->dgroup_dirty = true;
    mem_alloc_bytes(a, 0x100); /* asm: D_15C4 */
    a->max_errors = 64;
    a->tmp_line = 1;
    a->warn = true;
    if (!a->v->counter_ids) /* 2.x: after the command line */
        make_sections(a);
    a->at_avail = true;
    a->opt_macro = true;
    a->opt_reorder = true;
    a->gp_size = 8;
    a->debug = a->v->debug_always;
    make_registers(a);
    xlat_init(a->xlat);
}

static int parse_cmdline(struct aspsx* a, int argc, char** argv);
static void read_ini(struct aspsx* a);

/* asm: open_temp: the object file, with its 6-byte header */
static void open_object(struct aspsx* a) {
    static const uint8_t hdr[] = {'L', 'N', 'K', 2, 0x2E, 7};

    /* --gas: the LNK object goes to a temporary file, translated at the end */
    a->obj = a->gas.on ? tmpfile() : fopen(a->obj_name, "wb");
    if (!a->obj) { /* 2.56 / 2.67 crash after the message */
        a->err_arg[0].s = a->obj_name;
        asm_fatal(a, M_COULD_NOT_OPEN_FILE);
    }
    fwrite(hdr, 1, sizeof hdr, a->obj);
    mem_alloc_bytes(a, (uint16_t)(strlen(a->obj_name) + 1)); /* str_dup */
}

/* 2.x -s: GROUP (14h): id, 0, name */
static void group_record(struct aspsx* a) {
    if (!a->group)
        return;
    const uint8_t rec[] = {
        0x14, (uint8_t)a->group->id, (uint8_t)(a->group->id >> 8),
        (uint8_t)a->group->value, a->group->len8};
    fwrite(rec, 1, sizeof rec, a->obj);
    fwrite(a->group->name, 1, a->group->len8, a->obj);
}

/* asm: exit_program */
_Noreturn void exit_program(struct aspsx* a) {
    if (a->obj && a->gas.on) { /* the temporary object */
        fclose(a->obj);
        if (a->error_count)
            remove(a->obj_name);
    } else if (a->obj) {
        fclose(a->obj);
        /* 2.34 keeps the object after pass-1 errors (asm exit_program
         * tests leftover flags) but deletes it after pass-2 errors (asm
         * pass1_end_files) */
        if (a->error_count && (!a->v->keep_obj || a->in_pass2))
            remove(a->obj_name);
    }
    fflush(stdout);
    exit(a->exit_code);
}

/* asm: asm_fatal */
_Noreturn void asm_fatal(struct aspsx* a, const char* msg) {
    report_error(a, msg);
    exit_program(a);
}

/* asm: stmt_done ... the summary (1.05 00AC - 01B4) */
static void summary(struct aspsx* a) {
    const char* t = getenv("ASPSX_TICKS");
    unsigned ticks = t ? (unsigned)strtoul(t, NULL, 10) : 0;
    unsigned tenths = (unsigned)(ticks * 100u / 182u);

    if (a->quiet)
        return;
    print_str(a, M_ASSEMBLY_COMPLETED);
    print_int(a, (uint16_t)a->error_count);
    print_str(a, M_ERROR_S_FROM);
    print_long(a, a->lines_total);
    print_str(a, M_LINES_IN);
    print_int(a, (uint16_t)(tenths / 10));
    print_char(a, '.');
    print_int(a, (uint16_t)(tenths % 10));
    print_str(a, M_SECONDS);
    if (a->tmp_size) {
        print_str(a, M_TEMPORARY_FILE_OF);
        print_long(a, a->tmp_size);
        print_str(a, M_BYTES_WAS_CREATED);
    }
}

int main(int argc, char** argv) {
#ifdef _WIN32
    _setmode(
        _fileno(stdout), _O_BINARY); /* the console bytes exactly as written */
#endif
    static struct aspsx asx;
    struct aspsx* a = &asx;

    /* Options of the C program (the original rejects "--"), removed before
     * the command tail is built: --as=<ver> (else ASPSX_VERSION), --lf (or
     * ASPSX_LF=1: lone LF reads as CRLF), --gas (GNU as source instead of
     * the object; implies --lf), --gas-bss-commons (--gas, with each common
     * defined in its section as PSYLINK places it), --large-heap (the heap
     * runs on to the last segment instead of ending with conventional
     * memory), --elf-with-gas-passthrough=<as> and --gas-arg=<arg> (an
     * ELF object; GNU as runs on the files that need pass-through) */
    const char* ver = getenv("ASPSX_VERSION");
    const char* lf = getenv("ASPSX_LF");
    a->lf = lf && strcmp(lf, "1") == 0;
    for (int k = 1; k < argc; k++) {
        if (strncmp(argv[k], "--as=", 5) == 0)
            ver = argv[k] + 5;
        else if (strcmp(argv[k], "--lf") == 0)
            a->lf = true;
        else if (strcmp(argv[k], "--gas") == 0)
            a->gas.on = a->lf = true;
        else if (strcmp(argv[k], "--gas-bss-commons") == 0)
            a->gas.on = a->lf = a->gas.bss_commons = true;
        else if (strncmp(argv[k], "--elf-with-gas-passthrough=", 27) == 0) {
            a->gas.on = a->lf = a->gas.elf = true;
            a->gas.as_prog = argv[k] + 27;
        } else if (strncmp(argv[k], "--gas-arg=", 10) == 0) {
            a->gas.as_args = xrealloc(
                a->gas.as_args,
                (size_t)(a->gas.nas_args + 1) * sizeof *a->gas.as_args);
            a->gas.as_args[a->gas.nas_args++] = argv[k] + 10;
        } else if (strcmp(argv[k], "--large-heap") == 0)
            a->large_heap = true;
        else
            continue;
        memmove(argv + k, argv + k + 1, (size_t)(argc - k) * sizeof *argv);
        argc--;
        k--;
    }
    a->v = find_version(ver ? ver : "1.07");
    if (!a->v) {
        fprintf(stderr, "aspsx: unknown version %s\n", ver);
        return 3;
    }
    a->tmp = xrealloc(NULL, a->v->code_chain ? (size_t)32 << 20 : TMP_BUF);
    a->file_no = 0; /* never negative in 1.x: no "(COMMAND LINE" */
    a->vs = a->dmem + DM_VS;
    a->pool_in_heap = true;
    a->move_rec = a->last_rec = NO_REC;
    a->dgroup = a->v->dgroup;
    a->files_cap = 0x200;
    a->file_names = xcalloc(a->files_cap * sizeof *a->file_names);
    a->file_seg = xcalloc(a->files_cap * sizeof *a->file_seg);
    a->file_seg[0] =
        (uint16_t)(a->dgroup + 0x16C); /* name in DGROUP (D_16C0) */
    init(a);
    a->isa = a->isa_default = 1; /* 2.56: MIPS I, R3000 */
    a->cpu = 3000;
    a->fp_bits = 32; /* 2.56: -mfp32 */
    if (a->v->ini)
        read_ini(a);
    if (parse_cmdline(a, argc, argv)) {
        a->exit_code = 3;
        exit_program(a);
    }
    if (!a->quiet) {
        const char* b = a->v->banner;
        a->banner = true;
        /* 2.77: print_char hands putchar_ all of EAX; with a stale AH its
         * first LF is no '\n' to the C library (no CR) */
        if (a->v->lf_messages && a->cmd_ah)
            putchar(*b++);
        print_str(a, b);
    }
    a->code_seg = mem_alloc(a, 0x200); /* asm: alloc_buffers */
    a->tmp_seg = mem_alloc(a, 0x200);
    /* 2.x: before the source is known, so its errors have no position */
    if (a->v->counter_ids)
        open_object(a);
    if (a->v->counter_ids)
        make_sections(a);
    begin_text(a);
    a->line_no = 1;
    a->file_names[0] = a->src_name;
    if (!open_source(a, 0))
        exit_program(a);
    a->banner = false;
    if (!a->v->counter_ids)
        open_object(a);
    group_record(a);

    /* pass 1 */
    setjmp(a->err_resume);
    for (;;) {
        if (a->error_count >= a->max_errors) { /* asm: stmt_done */
            print_str(a, M_TOO_MANY_ERRORS_ASSEMBLE);
            break;
        }
        if (!read_line(a))
            break;
        asm_line(a);
        if (a->label_state == 2) {
            a->err_arg[0].sym = a->label_sym;
            report_error(a, M_LABEL_N_MULTIPLY_DEFINED);
        }
    }
    if (a->error_count) {
        print_str(a, M_ERRORS_DURING_PASS_1);
    } else {
        end_pass1(a);
        a->sect_pc_tab[a->cur_sect] = a->sect_pc;
        set_section(a, a->sect_text);
        if (a->debug)
            tmp_rec_word(a, 0xD6, (uint16_t)a->code_ptr);
        tmp_rec_word(a, 0xFE, (uint16_t)a->code_ptr);
        a->banner = true;
        a->in_pass2 = true;
        pass2(a);
        /* --gas: translate the object (an error: message, exit code 2) */
        if (a->gas.on && a->error_count == 0 && !gas_write(a))
            a->exit_code = 2;
    }
    summary(a);
    exit_program(a);
}

/* The word after -I / -o (blanks before it skipped) to `d`, with a NUL;
 * returns the end. */
static char* cmd_word(char** pp, char* d) {
    char* p = *pp;
    int c;

    do
        c = (uint8_t)*p++;
    while (c == ' ');
    while (c != 0) {
        *d++ = (char)c;
        c = (uint8_t)*p++;
        if (c == ' ')
            break;
    }
    *d++ = 0;
    *pp = p;
    return d;
}

static int cmd_error(struct aspsx* a, const char* msg) {
    print_str(a, msg);
    print_crlf(a);
    a->exit_code = 3;
    return 1;
}

/* asm: L40B50F (2.56): -m options; -1, or the character "Unknown option"
 * shows (for a bad digit, the digit less '0' or '1', as in the original) */
static int cmd_m_option(struct aspsx* a, char** pp) {
    char* p = *pp;
    char c0 = p[0], c1 = p[1];
    p += 2;
    if (c0 == 'c' && c1 == 'p') { /* -mcpu=[rR]N */
        if (p[0] != 'u' || p[1] != '=')
            return (uint8_t)p[0];
        p += 2;
        int c = (uint8_t)*p++;
        if (c == 'r' || c == 'R')
            c = (uint8_t)*p++;
        if ((uint8_t)(c - '0') > 9)
            return (uint8_t)(c - '0');
        uint32_t n = (uint32_t)(c - '0');
        while ((uint8_t)(*p - '0') <= 9)
            n = n * 10 + (uint32_t)(*p++ - '0');
        a->cpu = n;
        a->isa = n < 4000 ? 1 : n < 5000 ? 4 : n < 6000 ? 8 : n < 8000 ? 2 : 8;
        a->cmd_ah = false; /* digits read with movzx */
        *pp = p;
        return -1;
    } else if (c0 == 'f' && c1 == 'p') { /* -mfp32, -mfp64 */
        if (p[0] == '3' && p[1] == '2')
            a->fp_bits = 32;
        else if (p[0] == '6' && p[1] == '4')
            a->fp_bits = 64;
        else
            return (uint8_t)p[0];
        p += 2;
    } else if (c0 == '4' && c1 == '6') { /* -m4650 */
        if (p[0] != '5' || p[1] != '0')
            return (uint8_t)p[0];
        p += 2;
        a->cpu = 4650;
        a->isa = 4;
    } else if (c0 == 'i' && c1 == 'p') { /* -mips1 .. -mips4 */
        if (*p++ != 's')
            return (uint8_t)p[-1];
        unsigned n = (uint8_t)(*p++ - '1');
        if (n >= 4)
            return (uint8_t)n;
        static const uint16_t cpu[] = {3000, 6000, 4000, 5000};
        a->isa = a->isa_default = (uint8_t)(1u << n);
        a->cpu = cpu[n];
    } else {
        return (uint8_t)c0;
    }
    a->cmd_ah = true; /* the last two characters read with lodsw */
    *pp = p;
    return -1;
}

static void set_nogp(struct aspsx* a, char** p) {
    sym_find_add(a, (const char**)p)->flags |= SYM_NOGP;
}

/* 2.79: -xname,...: NOGP names up to a blank, any other character
 * separating them; -x@file reads them from a file into the source buffer
 * (where a response file's rest of the command line is). `*c`: the
 * character after -x, then the one that ends the list. False: the file
 * cannot be opened. */
static bool x_names(struct aspsx* a, char** pp, int* c) {
    char* p = *pp;
    while (*c != ' ' && *c != 0 && *c != '@') {
        if (is_sym_start(*c)) {
            p--;
            set_nogp(a, &p);
        }
        *c = (uint8_t)*p++;
    }
    if (*c == '@') {
        char name[0x4000], *end = p;
        while (*end != ' ' && *end != 0)
            end++;
        snprintf(name, sizeof name, "%.*s", (int)(end - p), p);
        *c = (uint8_t)*end;
        p = end + 1;
        FILE* f = open_dos(name);
        if (!f)
            return false;
        char* buf = (char*)a->dmem;
        buf[fread(buf, 1, 0x4000, f)] = 0;
        fclose(f);
        for (char* q = buf; *q;)
            if (is_sym_start(*q))
                set_nogp(a, &q);
            else
                q++;
        p[-1] = (char)*c; /* the original's terminator, put back */
    }
    *pp = p;
    return true;
}

static int to_upper(int c) { return c >= 'a' && c <= 'z' ? c - 0x20 : c; }

/* asm: match_keyword: the text at `*p` (upper-cased) starts with `kw` */
static bool match_keyword(char** p, const char* kw) {
    char* q = *p;
    for (; *kw; kw++)
        if (to_upper((uint8_t)*q++) != *kw)
            return false;
    *p = q;
    return true;
}

/* asm: read_ini, ini_nogp, get_env (2.77): the [ASPSX] section of
 * %SN_PATH%\SN.INI, else %PSYQ_PATH%\PSYQ.INI, read into the source buffer (the
 * path is built in the expression buffer); NOGP=name ... flags names, up to the
 * next '['. A missing file is ignored. */
static void read_ini(struct aspsx* a) {
    const char *dir = getenv("SN_PATH"), *file = "SN.INI";
    bool slash = true; /* SN_PATH may end in '/' */
    if (!dir) {
        dir = getenv("PSYQ_PATH");
        file = "PSYQ.INI";
        slash = false;
        if (!dir)
            return;
    }
    char* path = (char*)a->vs;
    size_t n = strlen(dir), room = DM_SIZE - DM_VS - 10;
    memcpy(path, dir, n < room ? n : room);
    n = n < room ? n : room;
    char last = path[(ptrdiff_t)n - 1]; /* empty: the byte before */
    if (last != '\\' && !(slash && last == '/'))
        path[n++] = '\\';
    strcpy(path + n, file);
    FILE* f = open_dos(path);
    if (!f)
        return;
    char *p = (char*)a->dmem, *end = p + DM_SIZE - 0x10, c;
    p[fread(p, 1, 0x4000, f)] = 0x1A;
    fclose(f);
    /* (after a last line "NOGP=x" without a line end the original reads on
     * through memory; here the scan stops at the end of the buffer) */
    for (;;) { /* lines up to "[ASPSX]" */
        c = *p++;
        if (c == '[') {
            const char* k = "ASPSX";
            c = (char)to_upper((uint8_t)*p++);
            while (*k && c == *k) {
                k++;
                c = (char)to_upper((uint8_t)*p++);
            }
            if (c == ']' && !*k)
                break;
        }
        for (; c != '\r' && c != '\n'; c = *p++)
            if (c == 0x1A)
                return;
        if (c == '\r' && *p == '\n')
            p++;
    }
    for (;;) { /* the rest of the line, then the next one's keyword */
        c = *p++;
        if (c == 0x1A || c == '[' || p >= end)
            return;
        if (c != '\r' && c != '\n')
            continue;
        if (c == '\r' && *p == '\n')
            p++;
        if (!match_keyword(&p, "NOGP="))
            continue;
        while ((c = *p) != '\r' && c != '\n' && c != 0)
            if (c == ' ')
                p++;
            else
                set_nogp(a, &p);
    }
}

/* asm: parse_cmdline / cmd_next / cmd_file (1.05 6592). The arguments are
 * joined into one DOS command tail, zero-filled after its end (reading may
 * go past it, as in the original). */

static int parse_cmdline(struct aspsx* a, int argc, char** argv) {
    char *line = a->cmd_tail, *buf = line, *inc_end = a->inc_paths, *p;
    size_t n = 0;
    int c;

    for (int k = 1; k < argc; k++) {
        size_t l = strlen(argv[k]);
        if (n + l + 2 >= 0x4000)
            break;
        if (n)
            line[n++] = ' ';
        memcpy(line + n, argv[k], l + 1);
        n += l;
    }
    if (n &&
        a->v->tail_space) { /* 2.34: the C run-time's copy ends in a blank */
        line[n++] = ' ';
        line[n] = 0;
    }
    strcpy(a->obj_name, "a.out");
    a->src_name[0] = 0;
    p = line;
    while (*p == ' ')
        p++;
    if (*p == '@') { /* a response file, read into src_buf */
        char name[0x4000];
        snprintf(name, sizeof name, "%s", p + 1);
        for (size_t l = strlen(name); l && name[l - 1] == ' ';)
            name[--l] = 0; /* DOS / Windows drop trailing blanks */
        FILE* f = fopen(name, "rb");
        if (!f)
            return cmd_error(a, M_UNABLE_TO_OPEN_COMMAND);
        buf = (char*)a->dmem;
        n = fread(buf, 1, 0x4000, f);
        fclose(f);
        buf[n] = 0;
        for (char* q = buf;; q++) {
            if (*q == '\n' || *q == '\r') {
                *q = ' ';
            } else if (*q == 0x1A || *q == 0) {
                *q = 0;
                break;
            }
        }
        p = buf;
    } else if (a->v->counter_ids) { /* 2.x: parsed in the line buffer */
        strcpy(a->line_buf, p);
    }
    do
        c = (uint8_t)*p++;
    while (c == ' ');
    if (c == 0)
        return cmd_error(
            a, a->v->usage ? a->v->usage : M_COPYRIGHT_C_1988_1994);
    for (;;) { /* c: the next character */
        if (c == ' ') {
            c = (uint8_t)*p++;
            continue;
        }
        if (c == 0)
            break;
        if (c != '-') { /* asm: cmd_file: the source name */
            p--;
            do
                c = (uint8_t)*p++;
            while (c == ' ');
            /* the name ends with a NUL only when a blank ends it */
            for (char* d = a->src_name; c != 0;) {
                *d++ = (char)c;
                c = (uint8_t)*p++;
                if (c == ' ') {
                    *d = 0;
                    break;
                }
            }
            continue;
        }
        c = (uint8_t)*p++;
        switch (c) {
        case '0': /* 2.34: no divide checks */
            if (!a->v->opt_0)
                goto unknown;
            a->no_div_check = true;
            c = (uint8_t)*p++;
            continue;
        case 's': /* 2.x: -s group (section name prefix) */
            if (!a->v->counter_ids)
                goto unknown;
            do
                c = (uint8_t)*p++;
            while (c == ' ');
            a->group_dash = false;
            if (c == '-' && a->v->group_gp_section)
                a->group_dash = true; /* 2.34: -s -name: no group */
            else
                p--;
            {
                size_t n = 0;
                do {
                    c = (uint8_t)*p++;
                    if (n < sizeof a->group_name - 1)
                        a->group_name[n++] = (char)c;
                } while (c > ' ');
                a->group_name[n ? n - 1 : 0] = 0;
            }
            continue;
        case 'a': /* -al, -as: ignored */
            c = (uint8_t)*p++;
            if (c == 'l' || c == 's')
                c = (uint8_t)*p++;
            continue;
        case 'c': /* 2.86 */
            if (!a->v->opt_c)
                goto unknown;
            a->opt_compact = true;
            break;
        case 'D':
        case 'f':
        case 'K':
        case 'L':
        case 'R':
        case 'v':
            break; /* accepted, ignored */
        case 'g':  /* -g, -g0; takes the next character */
            if (a->v->debug_always && !a->v->opt_g_noop)
                goto unknown;
            c = (uint8_t)*p++;
            if (a->v->opt_g_noop) { /* 2.86: -g, -g0, -g1 */
                if (c != '0' && c != '1')
                    p--;
                break;
            }
            if (c == '0') {
                a->debug = false;
            } else {
                if (c == ' ')
                    p--;
                a->debug = true;
            }
            break;
        case 'G': {
            do
                c = (uint8_t)*p++;
            while (c == ' ');
            if ((uint8_t)(c - '0') > 9)
                return cmd_error(a, M_EXPECTING_A_DECIMAL_NUMB);
            uint16_t v = (uint16_t)(c - '0');
            while ((uint8_t)((c = (uint8_t)*p++) - '0') <= 9)
                v = (uint16_t)(v * 10 + (c - '0'));
            a->gp_size = v;
            a->cmd_ah = false;
            p--;
            break;
        }
        case 'I': /* the size is checked after the copy */
            inc_end = cmd_word(&p, inc_end);
            if (inc_end - a->inc_paths >= 0x400)
                return cmd_error(a, M_TOO_MANY_INCLUDE_PATHS);
            c = (uint8_t)p[-1];
            continue;
        case 'o':
            cmd_word(&p, a->obj_name);
            c = (uint8_t)p[-1];
            continue;
        case 'P': /* 2.67: not in the usage text */
            if (!a->v->opt_P)
                goto unknown;
            cmd_word(&p, a->file_prefix);
            c = (uint8_t)p[-1];
            continue;
        case 'q':
            a->quiet = true;
            break;
        case 'm': /* 2.56: -mipsN, -mcpu=[r]N, -m4650, -mfp32 / -mfp64 */
            if (!a->v->opt_m)
                goto unknown;
            if ((c = cmd_m_option(a, &p)) >= 0)
                goto unknown;
            break;
        case 'W':
            a->warn = false;
            break;
        case 'x': /* 2.77; not in the usage text */
            if (!a->v->opt_x)
                goto unknown;
            a->opt_x = true;
            if (!a->v->opt_x_names)
                break;
            a->cmd_ah = false;
            c = (uint8_t)*p++;
            if (!x_names(a, &p, &c))
                return cmd_error(a, M_COULD_NOT_OPEN_X_FILE);
            continue;
        case 'u': /* 1.07: sets a flag nothing reads */
            if (!a->v->opt_u)
                goto unknown;
            break;
        default: /* (exit code 3 set by the caller) */
        unknown:
            print_str(a, M_UNKNOWN_OPTION);
            print_char(a, c);
            print_crlf(a);
            return 1;
        }
        c = (uint8_t)*p++; /* asm: cmd_next */
    }
    *inc_end = 0;
    if (a->src_name[0] == 0)
        return cmd_error(a, M_NO_SOURCE_FILE_SPECIFIED);
    if (!a->v->counter_ids) /* 2.x: known once the source is opened */
        a->file_names[0] = a->src_name;
    a->nfiles = 1;
    a->dgroup_dirty = true;
    return 0;
}
