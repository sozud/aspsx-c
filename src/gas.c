/*
 * GNU as output mode (--gas): not part of the original.
 *
 * Pass 1 keeps pass-through lines (the #APP blocks app_block_gnu picks,
 * lines ending in "# maspsx-keep", .include of labels.inc / macro.inc) out
 * of the assembler and marks their place in the record stream; pass 2 writes
 * the LNK object to a temporary file, with a GAS_LNK_TEXT record at each
 * mark. gas_write then translates that object into GNU as source: section
 * bytes as data, labels at their offsets, a .reloc per patch, and the
 * pass-through text in place.
 *
 * Patches map to relocations as in lnk2elf, so GNU as on the output gives
 * the ELF lnk2elf makes from the object. Targets inside the file are written
 * as labels, so pass-through bytes in between move them correctly.
 */
#include <ctype.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <process.h>
#else
#include <spawn.h>
#include <sys/wait.h>
extern char** environ;
#endif

#include "aspsx.h"

/* pass 1 */

static const char HACK[] = "__maspsx_include_asm_hack_";

static bool blank(int c) { return c == ' ' || c == '\t'; }

/* `s` (trimmed, `n` bytes) is the word `w`, then blanks and `rest...` */
static bool word_then(
    const char* s, size_t n, const char* w, const char* rest) {
    size_t lw = strlen(w), lr = strlen(rest), k = lw;

    if (n <= lw || memcmp(s, w, lw) != 0 || !blank(s[lw]))
        return false;
    while (k < n && blank(s[k]))
        k++;
    return n - k >= lr && memcmp(s + k, rest, lr) == 0;
}

static bool ends_with(const char* s, size_t n, const char* t) {
    size_t l = strlen(t);
    return n >= l && memcmp(s + n - l, t, l) == 0;
}

/* .include "<dir>/labels.inc" or macro.inc */
static bool labels_include(const char* s, size_t n) {
    if (!word_then(s, n, ".include", "\"") || s[n - 1] != '"')
        return false;
    const char* q = memchr(s, '"', n);
    size_t l = (size_t)(s + n - 1 - (q + 1));
    for (const char* f = q + 1; f < s + n - 1; f++)
        if (*f == '/' || *f == '\\')
            l = (size_t)(s + n - 1 - (f + 1));
    const char* base = s + n - 1 - l;
    return (l == 10 && memcmp(base, "labels.inc", 10) == 0) ||
           (l == 9 && memcmp(base, "macro.inc", 9) == 0);
}

/* A register name ASPSX defines (make_registers), or a $L label */
static bool aspsx_dollar(const struct aspsx* a, const char* n, size_t l) {
    static const char* const named[] = {"fp", "gp", "sp", "kt0", "kt1"};
    size_t k = 0;

    while (k < l && n[k] >= '0' && n[k] <= '9')
        k++;
    if (l && k == l)
        return true;
    if (l > 1 && n[0] == 'L' && n[1] >= '0' && n[1] <= '9')
        return true;
    for (size_t i = 0; i < sizeof named / sizeof *named; i++)
        if (strlen(named[i]) == l && memcmp(named[i], n, l) == 0)
            return true;
    if (!a->v->fp_regs)
        return false;
    if (l == 2 && memcmp(n, "at", 2) == 0)
        return true;
    if (l > 3 && memcmp(n, "fcc", 3) == 0)
        k = 3;
    else if (l > 1 && n[0] == 'f')
        k = 1;
    else
        return false;
    while (k < l && n[k] >= '0' && n[k] <= '9')
        k++;
    return k == l;
}

/* The #APP block after the line at `s` holds GNU as source ASPSX cannot
 * assemble. Any other inline asm is assembled, as by the original. */
static bool app_block_gnu(struct aspsx* a, const char* s) {
    const struct source* src = a->src;
    size_t off = src->base + (size_t)((const uint8_t*)s - a->dmem);
    const char *p = src->data + off, *end = src->data + src->len;

    while (p < end && *p != '\n')
        p++;
    while (p < end) {
        const char *b = ++p, *e;
        while (p < end && *p != '\n')
            p++;
        e = p;
        while (b < e && blank(*b))
            b++;
        while (e > b && (blank(e[-1]) || e[-1] == '\r'))
            e--;
        size_t n = (size_t)(e - b);
        if (n == 7 && memcmp(b, "#NO_APP", 7) == 0)
            return false;
        if (word_then(b, n, ".include", "") ||
            word_then(b, n, ".set", "push") || word_then(b, n, ".set", "pop") ||
            word_then(b, n, ".balign", "") || word_then(b, n, "glabel", "") ||
            word_then(b, n, "jlabel", "") || word_then(b, n, "dlabel", ""))
            return true;
        /* .set name, value: a GNU symbol assignment (ASPSX's .set takes no
         * comma) */
        if (word_then(b, n, ".set", "") && memchr(b, ',', n))
            return true;
        for (const char* q = b; q < e; q++) {
            if (*q != '$')
                continue;
            const char* r = ++q;
            while (q < e && (isalnum((unsigned char)*q) || *q == '_'))
                q++;
            if (!aspsx_dollar(a, r, (size_t)(q - r)))
                return true;
        }
    }
    return false;
}

/* the text, and a mark at the current code position */
static void keep(struct aspsx* a, const char* s, size_t n) {
    struct gas_pass* g = &a->gas;

    if (g->ntext == g->cap) {
        g->cap = g->cap ? 2 * g->cap : 64;
        g->text = xrealloc(g->text, g->cap * sizeof *g->text);
        g->skip = xrealloc(g->skip, g->cap * sizeof *g->skip);
        g->sect = xrealloc(g->sect, g->cap * sizeof *g->sect);
    }
    char* t = xrealloc(NULL, n + 1);
    memcpy(t, s, n);
    t[n] = 0;
    if (a->code_ptr >= a->v->spill_at || a->tmp_ptr >= a->v->spill_at)
        spill_buffers(a);
    uint8_t* r = a->tmp + a->tmp_ptr;
    uint32_t k = g->ntext;
    r[0] = GAS_TMP_TEXT;
    r[1] = (uint8_t)a->code_ptr;
    r[2] = (uint8_t)(a->code_ptr >> 8);
    for (int i = 0; i < 4; i++)
        r[3 + i] = (uint8_t)(k >> (8 * i));
    a->tmp_ptr += 7;
    g->any = true;
    g->skip[g->ntext] = 0;
    g->sect[g->ntext] = 0;
    g->text[g->ntext++] = t;
}

/* .align after pass-through text (which may switch sections itself):
 * ASPSX's padding assumes the text adds no bytes, so GNU as aligns. */
void gas_align(struct aspsx* a, uint32_t step, uint32_t pad) {
    char t[32];

    if (!a->gas.on || !a->gas.any)
        return;
    snprintf(t, sizeof t, "\t.balign\t%lu", (unsigned long)step);
    keep(a, t, strlen(t));
    a->gas.skip[a->gas.ntext - 1] = pad;
    a->gas.sect[a->gas.ntext - 1] = lnk_id(a, a->sect_sym[a->cur_sect]);
}

/* `s`: a raw source line (no line end). True when it is taken out of the
 * assembly: kept as pass-through text, or dropped (cc1's wrapper function
 * around an include-asm block, as maspsx drops it). */

bool gas_source_line(struct aspsx* a, const char* s, size_t n) {
    struct gas_pass* g = &a->gas;
    const char* b = s;
    size_t m = n;

    /* the end of file, also inside an #APP block that cc1 left open */
    if (s[0] == 0x1A)
        return false;
    while (m && blank(*b))
        b++, m--;
    while (m && (blank(b[m - 1]) || b[m - 1] == '\r'))
        m--;
    if (m == 4 && memcmp(b, "#APP", 4) == 0 && app_block_gnu(a, s)) {
        g->in_app = true;
        return true;
    }
    if (g->in_app) {
        if (m == 7 && memcmp(b, "#NO_APP", 7) == 0)
            g->in_app = false;
        else
            keep(a, s, n);
        return true;
    }
    if (ends_with(b, m, "# maspsx-keep") || labels_include(b, m)) {
        keep(a, s, n);
        return true;
    }
    if (g->in_hack) {
        if (word_then(b, m, ".end", HACK))
            g->in_hack = false;
        return true;
    }
    if (word_then(b, m, ".ent", HACK)) {
        g->in_hack = true;
        return true;
    }
    return word_then(b, m, ".globl", HACK);
}

/* the LNK object */

enum {
    R_16 = 1,
    R_32 = 2,
    R_26 = 4,
    R_HI16 = 5,
    R_LO16 = 6,
    R_GPREL16 = 7,
    R_PC16 = 10
};
enum { MAX_NODES = 512, MAX_TERMS = 16 };

struct gsec {
    uint16_t id;
    char name[260];
    size_t kind; /* where the name without a -s group prefix starts in it (an
                  * offset, as the array moves when it grows) */
    bool nobits;
    bool debug; /* a DWARF section: not loaded */
    uint8_t* data;
    size_t len, cap;
    size_t base; /* patch offsets count from here */
};

/* -g debug records (2.x), for DWARF in ELF output */
struct gfile {
    uint16_t id;
    char name[256];
};

struct gline {
    int sect;
    uint32_t off, line;
    uint16_t file;
};

struct gfunc {
    int sect;
    uint32_t start, end, line, frame_size;
    uint16_t file, frame_reg;
    char name[256];
};

struct gsym {
    uint16_t id;
    char kind; /* 'd' XDEF, 'r' XREF, 'c' XBSS */
    uint16_t sect;
    uint32_t val;
    char name[256];
};

struct patch {
    size_t at; /* record offset in the object */
    int sect;
    uint8_t type;
    uint32_t off;
    const uint8_t* expr;
};

struct key {      /* a relocation target */
    bool is_sect; /* section (index into sects) or symbol */
    int idx;
};

struct reloc {
    uint8_t type;
    uint32_t off;
    struct key k;
    int64_t a;
    int lo;       /* HI16: index of its LO16 */
    int hi_label; /* HI16 written at its LO16 through a label */
};

struct chunk { /* a run of one section in stream order */
    int sect;  /* -1: pass-through text */
    uint32_t start, end, text;
    uint32_t marks; /* pass-through blocks before it */
};

struct ev { /* a label or relocation at an offset of a chunk */
    int chunk;
    uint32_t off;
    int kind; /* EV_* */
    size_t seq;
    char* label;
    int sect;
    size_t rel;
};

enum { EV_LABEL, EV_RELOC, EV_BRANCH };

struct enode {
    uint8_t op;
    uint16_t id;
    uint32_t c;
    int right, left;
};

struct lin {
    int n;
    struct {
        uint8_t kind;
        uint16_t id;
        int64_t c;
    } t[MAX_TERMS];
    int64_t k;
};

struct gctx {
    struct aspsx* a;
    jmp_buf fail;
    char msg[600];
    const uint8_t* b;
    size_t len;
    struct gsec* sects;
    int nsects;
    struct gsym* syms;
    int nsyms;
    struct patch* patches;
    size_t npatches;
    struct reloc** rel; /* per section, in lnk2elf's order */
    size_t* nrel;
    struct chunk* chunks;
    size_t nchunks;
    struct ev* ev;
    size_t nev, capev;
    struct enode nodes[MAX_NODES];
    int nnodes;
    FILE* out;
    struct gfile* files;
    struct gline* lines;
    struct gfunc* funcs;
    size_t nfiles, nlines, nfuncs, capfile, capline, capfunc;
    uint32_t dl_line; /* line state of the line records */
    uint16_t dl_file;
};

static _Noreturn void fail(struct gctx* g, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g->msg, sizeof g->msg, fmt, ap);
    va_end(ap);
    longjmp(g->fail, 1);
}

static void* grow(void* p, size_t n, size_t* cap, size_t size) {
    if (n < *cap)
        return p;
    *cap = *cap ? 2 * *cap : 16;
    return xrealloc(p, *cap * size);
}

static uint16_t rd16(struct gctx* g, size_t p) {
    if (p + 2 > g->len)
        fail(g, "object truncated");
    return (uint16_t)(g->b[p] | g->b[p + 1] << 8);
}

static uint32_t rd32(struct gctx* g, size_t p) {
    return rd16(g, p) | (uint32_t)rd16(g, p + 2) << 16;
}

static size_t pstr(struct gctx* g, size_t p, char* out) {
    if (p >= g->len || p + 1 + g->b[p] > g->len)
        fail(g, "object truncated");
    memcpy(out, g->b + p + 1, g->b[p]);
    out[g->b[p]] = 0;
    return p + 1 + g->b[p];
}

static int sect_index(struct gctx* g, uint16_t id) {
    for (int i = 0; i < g->nsects; i++)
        if (g->sects[i].id == id)
            return i;
    return -1;
}

static int sym_index(struct gctx* g, uint16_t id) {
    for (int i = g->nsyms - 1; i >= 0; i--)
        if (g->syms[i].id == id)
            return i;
    return -1;
}

/* expression trees: operator, right, left */
static int parse_expr(struct gctx* g, size_t* pp) {
    size_t p = *pp;
    if (p >= g->len)
        fail(g, "object truncated");
    if (g->nnodes == MAX_NODES)
        fail(g, "expression too large at file offset %#zx", p);
    int n = g->nnodes++;
    struct enode* e = &g->nodes[n];
    e->op = g->b[p++];
    if (e->op == 0) {
        e->c = rd32(g, p);
        p += 4;
    } else if (e->op == 2 || e->op == 4 || e->op == 0x0C || e->op == 0x16) {
        e->id = rd16(g, p);
        p += 2;
    } else if (e->op > 0x1E) {
        int r = parse_expr(g, &p);
        int l = parse_expr(g, &p);
        g->nodes[n].right = r;
        g->nodes[n].left = l;
    } else {
        fail(g, "expression opcode %02Xh at file offset %#zx", e->op, p - 1);
    }
    *pp = p;
    return n;
}

static const char* op_name(uint8_t op) {
    static const char* const names[] = {
        "+", "-", "*", "/", "&", "|", "^", "<<", ">>", "%"};
    return op >= 0x2C && op <= 0x3E && !(op & 1) ? names[(op - 0x2C) / 2]
                                                 : NULL;
}

static void cat(char* buf, size_t size, const char* fmt, ...) {
    size_t l = strlen(buf);
    va_list ap;
    if (l + 1 >= size)
        return;
    va_start(ap, fmt);
    vsnprintf(buf + l, size - l, fmt, ap);
    va_end(ap);
}

/* an expression as lnk2elf shows it */
static void show(struct gctx* g, int n, char* buf, size_t size) {
    static const char* const leaf[] = {
        [2] = "sym", [4] = "sec", [0x0C] = "secstart", [0x16] = "secend"};
    const struct enode* e = &g->nodes[n];
    const char* o = op_name(e->op);

    if (e->op == 0) {
        cat(buf, size, "%#x", (unsigned)e->c);
    } else if (e->op <= 0x1E) {
        cat(buf, size, "%s(%u)", leaf[e->op], e->id);
    } else {
        cat(buf, size, "(");
        show(g, e->left, buf, size);
        if (o)
            cat(buf, size, " %s ", o);
        else
            cat(buf, size, " op%02X ", e->op);
        show(g, e->right, buf, size);
        cat(buf, size, ")");
    }
}

static void lin_add(
    struct gctx* g, struct lin* r, uint8_t kind, uint16_t id, int64_t c) {
    for (int i = 0; i < r->n; i++) {
        if (r->t[i].kind == kind && r->t[i].id == id) {
            r->t[i].c += c;
            if (r->t[i].c == 0)
                r->t[i] = r->t[--r->n];
            return;
        }
    }
    if (c == 0)
        return;
    if (r->n == MAX_TERMS)
        fail(g, "expression with too many symbols");
    r->t[r->n].kind = kind;
    r->t[r->n].id = id;
    r->t[r->n].c = c;
    r->n++;
}

/* `n` as a sum of atoms times coefficients plus a constant (lnk2elf's
 * linear()); false when it is not one */
static bool linear(struct gctx* g, int n, struct lin* r) {
    const struct enode* e = &g->nodes[n];
    struct lin ra, la;

    r->n = 0;
    r->k = 0;
    if (e->op == 0) {
        r->k = e->c;
        return true;
    }
    if (e->op <= 0x1E) {
        lin_add(g, r, e->op, e->id, 1);
        return true;
    }
    if (!linear(g, e->right, &ra) || !linear(g, e->left, &la))
        return false;
    switch (e->op) {
    case 0x2C:
    case 0x2E: {
        int64_t s = e->op == 0x2C ? 1 : -1;
        *r = la;
        for (int i = 0; i < ra.n; i++)
            lin_add(g, r, ra.t[i].kind, ra.t[i].id, s * ra.t[i].c);
        r->k = (int64_t)((uint64_t)la.k + (uint64_t)(s * ra.k));
        return true;
    }
    case 0x30:
        if (ra.n == 0 || la.n == 0) {
            const struct lin* t = ra.n == 0 ? &la : &ra;
            int64_t f = ra.n == 0 ? ra.k : la.k;
            for (int i = 0; i < t->n; i++)
                lin_add(g, r, t->t[i].kind, t->t[i].id, t->t[i].c * f);
            r->k = (int64_t)((uint64_t)la.k * (uint64_t)ra.k);
            return true;
        }
        return false;
    }
    if (ra.n || la.n)
        return false;
    uint64_t lv = (uint64_t)la.k & 0xFFFFFFFF, rv = (uint64_t)ra.k & 0xFFFFFFFF;
    switch (e->op) {
    case 0x32:
        if (!rv)
            return false;
        r->k = (int64_t)(lv / rv);
        return true;
    case 0x3E:
        if (!rv)
            return false;
        r->k = (int64_t)(lv % rv);
        return true;
    case 0x34:
        r->k = (int64_t)(lv & rv);
        return true;
    case 0x36:
        r->k = (int64_t)(lv | rv);
        return true;
    case 0x38:
        r->k = (int64_t)(lv ^ rv);
        return true;
    case 0x3A:
        r->k = rv < 32 ? (int64_t)(lv << rv) : 0;
        return true;
    case 0x3C:
        r->k = rv < 32 ? (int64_t)(lv >> rv) : 0;
        return true;
    }
    return false;
}

/* floor(v / 2^s), as Python's >> */
static int64_t shr(int64_t v, int s) {
    return v >= 0 ? v >> s : -((-v - 1) >> s) - 1;
}

static void put16le(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}
static void put32le(uint8_t* p, uint32_t v) {
    put16le(p, v);
    put16le(p + 2, v >> 16);
}
static uint32_t get32le(const uint8_t* p) {
    return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

/* reading */

static void sect_append(
    struct gsec* s, const uint8_t* p, uint8_t fill, size_t n) {
    if (s->len + n > s->cap) {
        while (s->len + n > s->cap)
            s->cap = s->cap ? 2 * s->cap : 1024;
        s->data = xrealloc(s->data, s->cap);
    }
    if (p)
        memcpy(s->data + s->len, p, n);
    else
        memset(s->data + s->len, fill, n);
    s->len += n;
}

static size_t debug_len(struct gctx* g, size_t p, uint8_t t) {
    switch (t) {
    case 0x32:
    case 0x3C:
        return 2;
    case 0x34:
        return 3;
    case 0x36:
        return 4;
    case 0x38:
        return 6;
    case 0x3A:
        return 8;
    case 0x4C:
    case 0x4E:
    case 0x50:
        return 10;
    case 0x4A:
        return 28 + 1 + (size_t)rd16(g, p + 28) % 256;
    case 0x56:
        return 36 + 1 + (size_t)rd16(g, p + 36) % 256;
    case 0x52:
        return 14 + 1 + (size_t)rd16(g, p + 14) % 256;
    case 0x54: {
        size_t n = 16 + 4 * (size_t)rd16(g, p + 14);
        n += 1 + rd16(g, p + n) % 256;
        n += 1 + rd16(g, p + n) % 256;
        return n;
    }
    }
    return 0;
}

static void new_chunk(struct gctx* g, size_t* cap, int sect, uint32_t start,
                      uint32_t text, uint32_t marks) {
    g->chunks = grow(g->chunks, g->nchunks, cap, sizeof *g->chunks);
    g->chunks[g->nchunks++] = (struct chunk){sect, start, start, text, marks};
}

/* Line and function records, kept for DWARF; blocks and .def records are
 * skipped. A line record's offset counts from the code record before it,
 * as a patch's does (2.56; 2.77 counts from after a flush). */
static void debug_record(struct gctx* g, uint8_t t, size_t p, int cur) {
    switch (t) {
    case 0x32:
    case 0x34:
    case 0x36:
    case 0x38:
    case 0x3A: {
        if (t == 0x32)
            g->dl_line++;
        else if (t == 0x34)
            g->dl_line += g->b[p + 2];
        else if (t == 0x36)
            g->dl_line += rd16(g, p + 2);
        else
            g->dl_line = rd32(g, p + 2);
        if (t == 0x3A)
            g->dl_file = rd16(g, p + 6);
        if (cur < 0)
            return;
        g->lines = grow(g->lines, g->nlines, &g->capline, sizeof *g->lines);
        g->lines[g->nlines++] =
            (struct gline){cur, (uint32_t)(g->sects[cur].base + rd16(g, p)),
                           g->dl_line, g->dl_file};
        return;
    }
    case 0x4A:
    case 0x56: {
        g->funcs = grow(g->funcs, g->nfuncs, &g->capfunc, sizeof *g->funcs);
        struct gfunc* f = &g->funcs[g->nfuncs++];
        memset(f, 0, sizeof *f);
        f->sect = sect_index(g, rd16(g, p));
        f->start = f->end = rd32(g, p + 2);
        f->file = rd16(g, p + 6);
        f->line = rd32(g, p + 8);
        f->frame_reg = rd16(g, p + 12);
        f->frame_size = rd32(g, p + 14);
        pstr(g, p + (t == 0x4A ? 28 : 36), f->name);
        return;
    }
    case 0x4C:
        if (g->nfuncs)
            g->funcs[g->nfuncs - 1].end = rd32(g, p + 2);
        return;
    }
}

static void read_object(struct gctx* g) {
    size_t p = 6, capsect = 0, capsym = 0, cappatch = 0, capchunk = 0;
    int cur = -1;
    uint32_t marks = 0;
    struct {
        uint16_t id;
        char name[256];
    } groups[16];
    int ngroups = 0;

    if (g->len < 6 || memcmp(g->b, "LNK\2", 4) != 0)
        fail(g, "not a LNK version 2 object");
    for (;;) {
        if (p >= g->len)
            fail(g, "no end record");
        size_t at = p;
        uint8_t t = g->b[p++];
        struct gsec* s = cur >= 0 ? &g->sects[cur] : NULL;
        if ((t == 0x02 || t == 0x08 || t == 0x0A || t == 0x3E) && !s)
            fail(g,
                 "record at file offset %#zx: data before any section switch",
                 at);
        switch (t) {
        case 0x00:
            if (cur >= 0)
                g->chunks[g->nchunks - 1].end = (uint32_t)g->sects[cur].len;
            return;
        case 0x02: {
            uint16_t n = rd16(g, p);
            if (p + 2 + n > g->len)
                fail(g, "object truncated");
            s->base = s->len;
            sect_append(s, g->b + p + 2, 0, n);
            p += 2 + n;
            break;
        }
        case 0x06: {
            int k = sect_index(g, rd16(g, p));
            if (k < 0)
                fail(g,
                     "record at file offset %#zx: switch to unknown section id "
                     "%u",
                     at, rd16(g, p));
            p += 2;
            if (cur >= 0)
                g->chunks[g->nchunks - 1].end = (uint32_t)g->sects[cur].len;
            cur = k;
            new_chunk(g, &capchunk, cur, (uint32_t)g->sects[cur].len, 0, marks);
            break;
        }
        case 0x08:
            sect_append(s, NULL, 0, rd32(g, p));
            p += 4;
            break;
        case 0x0A: {
            g->patches =
                grow(g->patches, g->npatches, &cappatch, sizeof *g->patches);
            struct patch* q = &g->patches[g->npatches++];
            q->at = at;
            q->sect = cur;
            q->type = g->b[p];
            q->off = (uint32_t)(s->base + rd16(g, p + 1));
            q->expr = g->b + p + 3;
            p += 3;
            g->nnodes = 0;
            parse_expr(g, &p);
            break;
        }
        case 0x0C:
        case 0x0E:
        case 0x30: {
            g->syms = grow(g->syms, (size_t)g->nsyms, &capsym, sizeof *g->syms);
            struct gsym* y = &g->syms[g->nsyms++];
            memset(y, 0, sizeof *y);
            y->id = rd16(g, p);
            if (t == 0x0E) {
                y->kind = 'r';
                p = pstr(g, p + 2, y->name);
            } else {
                y->kind = t == 0x0C ? 'd' : 'c';
                y->sect = rd16(g, p + 2);
                y->val = rd32(g, p + 4);
                p = pstr(g, p + 8, y->name);
                if (t == 0x0C && y->sect && sect_index(g, y->sect) < 0)
                    fail(g,
                         "record at file offset %#zx: XDEF %s: unknown section "
                         "id %u",
                         at, y->name, y->sect);
            }
            break;
        }
        case 0x10: {
            g->sects =
                grow(g->sects, (size_t)g->nsects, &capsect, sizeof *g->sects);
            struct gsec* n = &g->sects[g->nsects];
            memset(n, 0, sizeof *n);
            n->id = rd16(g, p);
            uint16_t grp = rd16(g, p + 2);
            if (sect_index(g, n->id) >= 0)
                fail(g,
                     "record at file offset %#zx: section id %u defined twice",
                     at, n->id);
            p = pstr(g, p + 5, n->name);
            n->kind = 0;
            for (int i = 0; i < ngroups; i++) {
                size_t l = strlen(groups[i].name);
                if (groups[i].id == grp &&
                    strncmp(n->name, groups[i].name, l) == 0 &&
                    n->name[l] == '.')
                    n->kind = l;
            }
            const char* k = n->name + n->kind;
            n->nobits = !strcmp(k, ".bss") || !strcmp(k, ".sbss") ||
                        !strncmp(k, ".bss.", 5) || !strncmp(k, ".sbss.", 6);
            g->nsects++;
            break;
        }
        case 0x12: {
            char name[256];
            p = pstr(g, p + 6, name); /* locals: from the symbol table */
            break;
        }
        case 0x14:
            if (ngroups == 16)
                fail(g, "too many groups");
            groups[ngroups].id = rd16(g, p);
            p = pstr(g, p + 3, groups[ngroups++].name);
            break;
        case 0x1C: {
            g->files = grow(g->files, g->nfiles, &g->capfile, sizeof *g->files);
            struct gfile* f = &g->files[g->nfiles++];
            f->id = rd16(g, p);
            p = pstr(g, p + 2, f->name);
            break;
        }
        case 0x2E:
            p++;
            break;
        case 0x3E: {
            struct lin l;
            g->nnodes = 0;
            int e = parse_expr(g, &p);
            if (!linear(g, e, &l) || l.n)
                fail(g,
                     "record at file offset %#zx: fill value is not a constant",
                     at);
            sect_append(s, NULL, (uint8_t)l.k, rd32(g, p));
            p += 4;
            break;
        }
        case GAS_LNK_TEXT:
            if (cur >= 0)
                g->chunks[g->nchunks - 1].end = (uint32_t)g->sects[cur].len;
            new_chunk(g, &capchunk, -1, 0, rd32(g, p), marks);
            marks++;
            p += 4;
            if (cur >= 0)
                new_chunk(
                    g, &capchunk, cur, (uint32_t)g->sects[cur].len, 0, marks);
            break;
        default: {
            size_t n = debug_len(g, p, t);
            if (!n)
                fail(g, "unknown record type %02Xh at file offset %#zx", t, at);
            debug_record(g, t, p, cur);
            p += n;
            break;
        }
        }
    }
}

/* patches to relocations (lnk2elf: convert_patch) */

static bool gp_section(const struct gsec* s) {
    return !strcmp(s->name, ".sdata") || !strcmp(s->name, ".sbss");
}

static void field(struct gctx* g, const struct patch* q, const char* what,
                  uint32_t off, int size) {
    const struct gsec* s = &g->sects[q->sect];
    if (off + (uint32_t)size > s->len)
        fail(g, "%s: outside the section data", what);
    if (s->nobits)
        fail(g, "%s: in a bss section", what);
}

static void apply_const(
    struct gctx* g, const struct patch* q, const char* what, int64_t v64) {
    uint8_t* d = g->sects[q->sect].data + q->off;
    uint32_t v = (uint32_t)v64;

    switch (q->type) {
    case 0x10:
        field(g, q, what, q->off, 4);
        put32le(d, v);
        break;
    case 0x1A:
    case 0x1C:
    case 0x1E:
    case 0x54:
        field(g, q, what, q->off, 2);
        put16le(d, v);
        break;
    case 0x52:
        field(g, q, what, q->off, 2);
        put16le(d, (uint32_t)(((uint64_t)v + 0x8000) >> 16));
        break;
    case 0x02:
        field(g, q, what, q->off, 1);
        *d = (uint8_t)v;
        break;
    case 0x4A:
        field(g, q, what, q->off, 4);
        put32le(d, get32le(d) | (v & 0x0FFFFFFF) >> 2);
        break;
    default:
        fail(g, "%s: unknown patch type", what);
    }
}

static struct key atom_key(
    struct gctx* g, const char* what, uint8_t kind, uint16_t id) {
    int k;
    if (kind == 4 || kind == 2) {
        if ((k = sect_index(g, id)) >= 0)
            return (struct key){true, k};
        if (kind == 4)
            fail(g, "%s: section base of unknown id %u", what, id);
        if ((k = sym_index(g, id)) < 0)
            fail(g, "%s: reference to undefined symbol id %u", what, id);
        return (struct key){false, k};
    }
    fail(g, "%s: %s(%u) has no ELF relocation", what,
         kind == 0x0C ? "secstart" : "secend", id);
}

static void add_reloc(struct gctx* g, const struct patch* q, const char* what,
                      uint8_t type, struct key k, int64_t a, size_t* cap) {
    uint8_t* d = g->sects[q->sect].data + q->off;
    uint32_t f;

    field(g, q, what, q->off, type == R_32 || type == R_26 ? 4 : 2);
    switch (type) {
    case R_32:
        put32le(d, (uint32_t)a);
        break;
    case R_26:
        if (q->off % 4)
            fail(g, "%s: instruction relocation not word aligned", what);
        if (a % 4 || a < 0 || a >= 1 << 28)
            fail(g, "%s: jump addend not expressible", what);
        put32le(d, (get32le(d) & 0xFC000000) | (uint32_t)(a >> 2));
        break;
    default:
        if (type != R_16 && q->off % 4)
            fail(g, "%s: instruction relocation not word aligned", what);
        if (type == R_HI16) {
            f = (uint32_t)shr(a + 0x8000, 16);
        } else if (type == R_PC16) {
            if (a < -0x20000 || a >= 0x20000)
                fail(g, "%s: branch addend out of range", what);
            f = (uint32_t)shr(a, 2);
        } else if (type == R_LO16) {
            f = (uint32_t)a;
        } else {
            if (a < -0x8000 || a > 0xFFFF)
                fail(g, "%s: addend does not fit in 16 bits", what);
            f = (uint32_t)a;
        }
        put16le(d, f & 0xFFFF);
        break;
    }
    struct reloc** r = &g->rel[q->sect];
    size_t* n = &g->nrel[q->sect];
    *r = grow(*r, *n, cap, sizeof **r);
    (*r)[(*n)++] = (struct reloc){type, q->off, k, a, -1, -1};
}

static void branch(struct gctx* g, const struct patch* q, const char* what,
                   int root, size_t* cap) {
    struct lin div, num, all;
    const struct enode* e = &g->nodes[root];

    if (!linear(g, e->right, &div) || !linear(g, e->left, &num) || div.n ||
        div.k != 4)
        fail(g, "%s: no ELF equivalent", what);
    int here = -1;
    for (int i = 0; i < num.n; i++)
        if (num.t[i].kind == 4 && num.t[i].id == g->sects[q->sect].id)
            here = i;
    if (here < 0) {
        if (num.n)
            fail(g, "%s: no ELF equivalent", what);
        linear(g, root, &all);
        apply_const(g, q, what, all.k);
        return;
    }
    if (num.t[here].c != -1)
        fail(g, "%s: no ELF equivalent", what);
    num.t[here] = num.t[--num.n];
    if (num.n != 1 || num.t[0].c != 1)
        fail(g, "%s: no ELF equivalent", what);
    int64_t t = num.k + q->off + 4, a = t - 4;
    if (a % 4)
        fail(g, "%s: branch target not a multiple of 4", what);
    add_reloc(g, q, what, R_PC16, atom_key(g, what, num.t[0].kind, num.t[0].id),
              a, cap);
}

static void convert_patch(struct gctx* g, const struct patch* q, size_t* cap) {
    char what[400];
    struct lin l;
    size_t p = (size_t)(q->expr - g->b);

    g->nnodes = 0;
    int root = parse_expr(g, &p);
    snprintf(what, sizeof what,
             "record at file offset %#zx: patch type %02Xh at %s+%#x, "
             "expression ",
             q->at, q->type, g->sects[q->sect].name, (unsigned)q->off);
    show(g, root, what, sizeof what);
    if ((q->type == 0x1A || q->type == 0x1C || q->type == 0x1E) &&
        g->nodes[root].op == 0x32) {
        branch(g, q, what, root, cap);
        return;
    }
    if (!linear(g, root, &l))
        fail(g, "%s: not symbol + constant", what);
    if (l.n == 0) {
        apply_const(g, q, what, l.k);
        return;
    }
    for (int i = 0; i < l.n; i++) {
        if (l.t[i].kind != 0x0C)
            continue;
        if ((q->type != 0x1A && q->type != 0x1E) || l.n != 2 || l.t[i].c != -1)
            fail(g, "%s: no ELF equivalent", what);
        int gs = sect_index(g, l.t[i].id);
        if (gs < 0 || !gp_section(&g->sects[gs]))
            fail(g, "%s: relative to a section that is not the $gp base", what);
        int o = 1 - i;
        if (l.t[o].c != 1)
            fail(g, "%s: no ELF equivalent", what);
        add_reloc(g, q, what, R_GPREL16,
                  atom_key(g, what, l.t[o].kind, l.t[o].id), l.k, cap);
        return;
    }
    if (l.n != 1 || l.t[0].c != 1)
        fail(g, "%s: not symbol + constant", what);
    uint8_t type;
    switch (q->type) {
    case 0x10:
        type = R_32;
        break;
    case 0x4A:
        type = R_26;
        break;
    case 0x52:
        type = R_HI16;
        break;
    case 0x54:
        type = R_LO16;
        break;
    case 0x1A:
    case 0x1C:
    case 0x1E:
        type = R_16;
        break;
    case 0x64: /* 2.77 */
        type = R_GPREL16;
        break;
    default:
        fail(g, "%s: patch type has no ELF relocation", what);
    }
    add_reloc(
        g, q, what, type, atom_key(g, what, l.t[0].kind, l.t[0].id), l.k, cap);
}

static bool same_key(struct key x, struct key y) {
    return x.is_sect == y.is_sect && x.idx == y.idx;
}

/* lnk2elf order_relocs: each HI16 just before its LO16 (the first later
 * LO16 of the same target whose addend agrees in the low half, else the
 * first such LO16 at all) */
static void order_relocs(struct gctx* g, int s) {
    struct reloc* r = g->rel[s];
    size_t n = g->nrel[s], k = 0;
    if (n == 0)
        return;
    struct reloc* out = xrealloc(NULL, n * sizeof *out);
    int* lo = xrealloc(NULL, n * sizeof *lo);

    for (size_t i = 0; i < n; i++) {
        lo[i] = -1;
        if (r[i].type != R_HI16)
            continue;
        int first = -1;
        for (size_t j = 0; j < n && (lo[i] < 0); j++) {
            if (r[j].type != R_LO16 || !same_key(r[j].k, r[i].k) ||
                ((r[j].a - r[i].a) % 0x10000 + 0x10000) % 0x10000)
                continue;
            if (first < 0)
                first = (int)j;
            if (j > i)
                lo[i] = (int)j;
        }
        if (lo[i] < 0)
            lo[i] = first;
        if (lo[i] < 0)
            fail(g, "HI16 patch at %s+%#x has no LO16 of the same target",
                 g->sects[s].name, (unsigned)r[i].off);
    }
    for (size_t j = 0; j < n; j++) {
        if (r[j].type == R_HI16)
            continue;
        size_t lo_at = k;
        for (size_t i = 0; i < n; i++)
            if (r[i].type == R_HI16 && lo[i] == (int)j)
                out[k++] = r[i];
        out[k] = r[j];
        for (size_t i = lo_at; i < k; i++)
            out[i].lo = (int)k;
        k++;
    }
    memcpy(r, out, n * sizeof *out);
    free(out);
    free(lo);
}

/* writing */

/* The chunk an offset of section `s` is written in: the first one holding
 * it with `marks` pass-through blocks before it (any, for -1), else the
 * last one ending at it; -1 when there is none. */
static int place(struct gctx* g, int s, uint32_t off, int64_t marks) {
    for (int pass = marks < 0; pass < 2; pass++) {
        int at_end = -1;
        for (size_t i = 0; i < g->nchunks; i++) {
            const struct chunk* c = &g->chunks[i];
            if (c->sect != s || (pass == 0 && c->marks != marks))
                continue;
            if (c->start <= off && off < c->end)
                return (int)i;
            if (c->end == off)
                at_end = (int)i;
        }
        if (at_end >= 0)
            return at_end;
    }
    return -1;
}

static void add_ev(struct gctx* g, int chunk, uint32_t off, int kind,
                   const char* label, int sect, size_t rel) {
    char* l = NULL;
    if (label) {
        size_t n = strlen(label) + 1;
        l = memcpy(xrealloc(NULL, n), label, n);
    }
    g->ev = grow(g->ev, g->nev, &g->capev, sizeof *g->ev);
    g->ev[g->nev] = (struct ev){chunk, off, kind, g->nev, l, sect, rel};
    g->nev++;
}

static void add_label(
    struct gctx* g, int chunk, uint32_t off, const char* name) {
    add_ev(g, chunk, off, EV_LABEL, name, -1, 0);
}

/* by chunk, offset, labels before relocations, then in order */
static int ev_cmp(const void* x, const void* y) {
    const struct ev *a = x, *b = y;
    if (a->chunk != b->chunk)
        return a->chunk < b->chunk ? -1 : 1;
    if (a->off != b->off)
        return a->off < b->off ? -1 : 1;
    if (a->kind != b->kind)
        return a->kind < b->kind ? -1 : 1;
    return a->seq < b->seq ? -1 : a->seq > b->seq;
}

static const char* rname(uint8_t t) {
    switch (t) {
    case R_16:
        return "R_MIPS_16";
    case R_32:
        return "R_MIPS_32";
    case R_26:
        return "R_MIPS_26";
    case R_HI16:
        return "R_MIPS_HI16";
    case R_LO16:
        return "R_MIPS_LO16";
    case R_GPREL16:
        return "R_MIPS_GPREL16";
    }
    return "R_MIPS_PC16";
}

static void sect_directive(struct gctx* g, const struct gsec* s, bool first) {
    const char *n = strcmp(s->name, ".rdata") ? s->name : ".rodata",
               *k = s->name + s->kind;
    if (!strcmp(n, ".text") || !strcmp(n, ".data"))
        fprintf(g->out, "\t%s\n", n);
    else if (!strcmp(n, ".rodata") || !strcmp(n, ".sdata") ||
             !strcmp(n, ".sbss") || !strcmp(n, ".bss"))
        fprintf(g->out, "\t.section\t%s\n", n);
    else
        fprintf(g->out, "\t.section\t%s,\"%s\",@%s\n", n,
                !strcmp(k, ".text") || !strncmp(k, ".text.", 6) ? "ax"
                : !strcmp(k, ".rdata") || !strcmp(k, ".rodata") ||
                        !strncmp(k, ".rodata.", 8) || !strncmp(k, ".rdata.", 7)
                    ? "a"
                    : "aw",
                s->nobits ? "nobits" : "progbits");
    if (first) /* 4, as lnk2elf / PSYLINK */
        fputs("\t.balign\t4\n", g->out);
    fputs("\t.align\t0\n", g->out); /* no automatic alignment of data */
}

/* A relocation against a section is written against a label at its
 * target (its offset, for a branch the place it reaches): GNU as puts the
 * label's section offset in place, so pass-through bytes before it count.
 * Outside the section: the label at its start plus the addend. */
static bool target_in(
    const struct gctx* g, const struct reloc* r, uint32_t* off) {
    int64_t v = r->type == R_PC16 ? r->a + 4 : r->a;
    *off = 0;
    if (v < 0 || (uint64_t)v > g->sects[r->k.idx].len)
        return false;
    *off = (uint32_t)v;
    return true;
}

static void target_label(
    char* buf, size_t size, const struct gsec* s, uint32_t off) {
    snprintf(buf, size, ".L_aspsx_%u_%x", s->id, (unsigned)off);
}

/* the pass-through count of a label at `off` of section `s`, -1: none.
 * Of labels on both sides of pass-through text, the later one: a target
 * starts code more often than it ends it. */
static int64_t label_marks(const int64_t* marks_of, int s, uint32_t off) {
    int64_t m = -1;
    for (size_t i = 0; marks_of[2 * i] >= 0; i++)
        if (marks_of[2 * i] == ((int64_t)s << 32 | off) &&
            marks_of[2 * i + 1] > m)
            m = marks_of[2 * i + 1];
    return m;
}

/* the label of section `s` at `off`, once */
static void want_target(
    struct gctx* g, int s, uint32_t off, const int64_t* marks_of) {
    char buf[64];
    struct gsec* t = &g->sects[s];

    target_label(buf, sizeof buf, t, off);
    for (size_t i = 0; i < g->nev; i++)
        if (g->ev[i].kind == EV_LABEL && !strcmp(g->ev[i].label, buf))
            return;
    /* a symbol at the same place says on which side of pass-through text */
    int c = place(g, s, off, label_marks(marks_of, s, off));
    if (c < 0)
        fail(g, "no place for %s+%#x", t->name, (unsigned)off);
    add_label(g, c, off, buf);
}

static bool emitted_name(const char* n) {
    return n[0] != '$' && !(n[0] == '.' && n[1] == 'L');
}

static void write_data(
    struct gctx* g, const struct gsec* s, uint32_t from, uint32_t to) {
    if (s->nobits) {
        for (uint32_t i = from; i < to; i++)
            if (s->data[i])
                fail(g, "section %s: initialised data in a bss section",
                     s->name);
        if (to > from)
            fprintf(g->out, "\t.space\t%u\n", (unsigned)(to - from));
        return;
    }
    for (; to - from >= 4; from += 4)
        fprintf(g->out, "\t.word\t0x%08X\n", (unsigned)get32le(s->data + from));
    if (from < to) {
        fprintf(g->out, "\t.byte\t");
        for (; from < to; from++)
            fprintf(
                g->out, "0x%02X%s", s->data[from], from + 1 < to ? "," : "\n");
    }
}

/* A field relocated against a label: the addend goes in the label
 * expression, so the field is cleared (before any word is written: a HI16
 * can precede its LO16). */
static void clear_field(struct gctx* g, int s, const struct reloc* r) {
    uint8_t* d = g->sects[s].data + r->off;

    if (r->type == R_32)
        put32le(d, 0);
    else if (r->type == R_26)
        put32le(d, get32le(d) & 0xFC000000);
    else
        put16le(d, 0);
}

static void write_reloc(struct gctx* g, int s, const struct reloc* r) {
    char pos[64], tgt[300];
    uint32_t off;

    if (r->type == R_HI16 && r->hi_label >= 0)
        snprintf(pos, sizeof pos, ".L_aspsx_hi%d", r->hi_label);
    else if (r->type == R_HI16)
        snprintf(
            pos, sizeof pos, ".+%u", (unsigned)(r->off - g->rel[s][r->lo].off));
    else
        snprintf(pos, sizeof pos, ".");
    if (!r->k.is_sect) {
        /* the addend stays in place (REL): GNU as keeps the field */
        snprintf(tgt, sizeof tgt, "%s", g->syms[r->k.idx].name);
    } else {
        bool in = target_in(g, r, &off);
        target_label(tgt, sizeof tgt, &g->sects[r->k.idx], off);
        int64_t rest = !in ? r->a : r->type == R_PC16 ? -4 : 0;
        if (rest)
            cat(tgt, sizeof tgt, "%+lld", (long long)rest);
    }
    fprintf(g->out, "\t.reloc\t%s, %s, %s\n", pos, rname(r->type), tgt);
}

/* The displacement of a branch word, or false when `w` is none. */
static bool branch_word(uint32_t w, int32_t* disp) {
    unsigned op = w >> 26, rs = w >> 21 & 31, rt = w >> 16 & 31;
    bool b = (op >= 4 && op <= 7) ||
             (op == 1 && (rt == 0 || rt == 1 || rt == 16 || rt == 17)) ||
             (op >= 16 && op <= 19 && rs == 8);
    *disp = (int16_t)(w & 0xFFFF) * 4;
    return b;
}

/* Branches ASPSX resolved across pass-through text miss its bytes: those
 * to a label on the other side of the text are written with their
 * displacement as an expression of labels. Data words that decode as such
 * a branch would be changed too; cc1 puts no data in code sections. */
static void fix_branches(struct gctx* g, const int64_t* marks_of) {
    char buf[64];
    for (int s = 0; s < g->nsects; s++) {
        const struct gsec* sec = &g->sects[s];
        bool split = false;
        uint32_t m = 0;
        int first = -1;
        if (sec->nobits)
            continue;
        for (size_t i = 0; i < g->nchunks; i++) {
            if (g->chunks[i].sect != s)
                continue;
            if (first < 0)
                m = g->chunks[i].marks;
            split |= g->chunks[i].marks != m;
            first = 0;
        }
        if (!split)
            continue;
        for (size_t ci = 0; ci < g->nchunks; ci++) {
            const struct chunk* c = &g->chunks[ci];
            if (c->sect != s)
                continue;
            for (uint32_t off = (c->start + 3) & ~3u; off + 4 <= c->end;
                 off += 4) {
                int32_t d;
                bool rel = false;
                if (!branch_word(get32le(sec->data + off), &d))
                    continue;
                for (size_t i = 0; i < g->nrel[s] && !rel; i++)
                    rel = g->rel[s][i].off == off;
                int64_t t = (int64_t)off + 4 + d;
                if (rel || t < 0 || t > (int64_t)sec->len)
                    continue;
                int64_t lm = label_marks(marks_of, s, (uint32_t)t);
                if (lm < 0 || lm == c->marks)
                    continue;
                want_target(g, s, (uint32_t)t, marks_of);
                target_label(buf, sizeof buf, sec, (uint32_t)t);
                add_ev(g, (int)ci, off, EV_BRANCH, buf, s, 0);
            }
        }
    }
}

static bool label_symbol(const struct symbol* y) {
    return (y->flags & SYM_LABEL) && !(y->flags & (SYM_XREF | SYM_COMM)) &&
           ((y->flags & SYM_GLOBL) || emitted_name(y->name));
}

/* --gas-bss-commons: the name of a .comm, once, in the order of the source */
void gas_comm(struct aspsx* a, const struct symbol* s) {
    for (uint32_t i = 0; i < a->gas.ncomm; i++)
        if (!strcmp(a->gas.comm[i], s->name))
            return;
    if (a->gas.ncomm == a->gas.capcomm) {
        a->gas.capcomm = a->gas.capcomm ? 2 * a->gas.capcomm : 16;
        a->gas.comm =
            xrealloc(a->gas.comm, a->gas.capcomm * sizeof *a->gas.comm);
    }
    char* n = xrealloc(NULL, strlen(s->name) + 1);
    strcpy(n, s->name);
    a->gas.comm[a->gas.ncomm++] = n;
}

/* --gas-bss-commons: each common is defined at the end of its section (after
 * the module's own data, as PSYLINK puts the commons in the module that
 * declares them), aligned by its size to 1, 2, 4 or 8 bytes as PSYLINK does,
 * in the order of the .comm directives. */
static void write_commons(struct gctx* g, bool* started) {
    struct aspsx* a = g->a;
    for (int j = 0; j < g->nsyms; j++) {
        uint32_t i = 0;
        while (i < a->gas.ncomm && strcmp(a->gas.comm[i], g->syms[j].name))
            i++;
        if (g->syms[j].kind == 'c' && i == a->gas.ncomm)
            fail(g, "common %s: no .comm for it", g->syms[j].name);
    }
    for (uint32_t i = 0; i < a->gas.ncomm; i++) {
        const struct gsym* y = NULL;
        for (int j = 0; j < g->nsyms && !y; j++)
            if (g->syms[j].kind == 'c' &&
                !strcmp(g->syms[j].name, a->gas.comm[i]))
                y = &g->syms[j];
        if (!y)
            fail(g, ".comm %s: no common in the object", a->gas.comm[i]);
        int s = sect_index(g, y->sect);
        if (s < 0)
            fail(g, "common %s: unknown section id %u", y->name, y->sect);
        sect_directive(g, &g->sects[s], !started[s]);
        started[s] = true;
        unsigned al = 1;
        while (al < 8 && 2 * al <= y->val)
            al <<= 1;
        fprintf(g->out, "\t.globl\t%s\n\t.balign\t%u\n%s:\n\t.space\t%u\n",
                y->name, al, y->name, (unsigned)y->val);
    }
}

static void write_source(struct gctx* g) {
    struct aspsx* a = g->a;
    FILE* o = g->out;
    char buf[64];
    size_t capf = 0, nf = 0, nlab = 0, caplab = 0;
    const struct symbol** funcs = NULL;
    int64_t* marks_of =
        NULL; /* (section << 32 | offset, marks) of labels, -1 */

    fprintf(o,
            "# GNU as source from aspsx --gas "
            "(%s)\n\t.set\tnoreorder\n\t.set\tnoat\n",
            a->src_name);
    for (int i = 0; i < g->nsyms; i++) {
        const struct gsym* y = &g->syms[i];
        if (y->kind == 'd') {
            fprintf(o, "\t.globl\t%s\n", y->name);
            if (!y->sect)
                fprintf(o, "\t%s = 0x%X\n", y->name, (unsigned)y->val);
        } else if (y->kind == 'c' && !a->gas.bss_commons) {
            /* lnk2elf's alignment */
            uint32_t al = 1;
            while (al < y->val && al < 16)
                al <<= 1;
            fprintf(o, "\t.comm\t%s,%u,%u\n", y->name, (unsigned)y->val,
                    (unsigned)al);
        }
    }
    /* labels: the global ones, every named local one (objdiff pairs
     * symbols by name), and local constants the object lists */
    for (int h = 0; h < 256; h++) {
        for (const struct symbol* y = a->hash[h]; y; y = y->next) {
            uint16_t f = y->flags;
            if ((f & SYM_CONST) && !(f & (SYM_GLOBL | SYM_XREF | SYM_COMM)) &&
                (f & 0x0310)) {
                fprintf(o, "\t%s = 0x%X\n", y->name, (unsigned)y->value);
                continue;
            }
            if (!(f & SYM_LABEL) || (f & (SYM_XREF | SYM_COMM)))
                continue;
            int s = sect_index(g, lnk_id(a, a->sect_sym[y->value >> 24]));
            uint32_t off = y->value & 0xFFFFFF;
            if (s < 0)
                fail(g, "label %s in no section", y->name);
            marks_of = grow(marks_of, 2 * nlab + 2, &caplab, sizeof *marks_of);
            marks_of[2 * nlab] = (int64_t)s << 32 | off;
            marks_of[2 * nlab + 1] = y->gas_mark;
            nlab++;
            if (!label_symbol(y))
                continue;
            int c = place(g, s, off, y->gas_mark);
            if (c < 0)
                fail(g, "no place for label %s", y->name);
            add_label(g, c, off, y->name);
        }
    }
    marks_of = grow(marks_of, 2 * nlab + 2, &caplab, sizeof *marks_of);
    marks_of[2 * nlab] = -1;
    /* functions: .type and .size, as GNU as makes them from .ent / .end */
    for (uint16_t seg = a->func_first; seg && a->dbg_by_seg[seg];) {
        const uint16_t* w = a->dbg_by_seg[seg]->w;
        const struct symbol* y = sym_by_seg(a, w[FN_SYM]);
        uint32_t start = w[FN_START] | (uint32_t)w[FN_START + 1] << 16;
        uint32_t end = w[FN_END] | (uint32_t)w[FN_END + 1] << 16;
        int s = sect_index(g, w[FN_SECT]), c, ce;
        bool dup = false;
        seg = w[F_NEXT];
        if (!y || !label_symbol(y) || s < 0 || (y->value & 0xFFFFFF) != start ||
            end < start || lnk_id(a, a->sect_sym[y->value >> 24]) != w[FN_SECT])
            continue;
        for (size_t i = 0; i < nf; i++)
            dup |= funcs[i] == y;
        /* the end: with no pass-through text after the start */
        if (dup || (c = place(g, s, start, y->gas_mark)) < 0 ||
            (ce = place(g, s, end, y->gas_mark)) < c ||
            g->chunks[ce].marks != g->chunks[c].marks)
            continue;
        funcs = grow(funcs, nf, &capf, sizeof *funcs);
        funcs[nf] = y;
        snprintf(buf, sizeof buf, ".L_aspsx_fe%zu", nf);
        add_label(g, ce, end, buf);
        fprintf(o, "\t.type\t%s, @function\n", y->name);
        nf++;
    }
    /* relocations at their fields (a HI16 at its LO16), their targets,
     * and labels at HI16s written before a later LO16 or with pass-through
     * text between them */
    int nhi = 0;
    for (int s = 0; s < g->nsects; s++) {
        for (size_t i = 0; i < g->nrel[s]; i++) {
            struct reloc* r = &g->rel[s][i];
            uint32_t off;
            if (r->k.is_sect) {
                target_in(g, r, &off);
                want_target(g, r->k.idx, off, marks_of);
                clear_field(g, s, r);
            }
            int c = place(g, s, r->off, -1), cl = c;
            if (r->type == R_HI16) {
                uint32_t lo = g->rel[s][r->lo].off;
                cl = place(g, s, lo, -1);
                if (r->off < lo || c != cl) {
                    r->hi_label = nhi++;
                    snprintf(buf, sizeof buf, ".L_aspsx_hi%d", r->hi_label);
                    add_label(g, c, r->off, buf);
                }
            }
            add_ev(g, cl, r->type == R_HI16 ? g->rel[s][r->lo].off : r->off,
                   EV_RELOC, NULL, s, i);
        }
    }
    fix_branches(g, marks_of);
    if (g->nev)
        qsort(g->ev, g->nev, sizeof *g->ev, ev_cmp);
    int cur = -1; /* the section GNU as is in */
    bool* started = xcalloc((size_t)g->nsects + 1);
    bool after_text = false;
    uint32_t* skip = xcalloc(((size_t)g->nsects + 1) * sizeof *skip);
    size_t e = 0;
    for (size_t ci = 0; ci < g->nchunks; ci++) {
        const struct chunk* c = &g->chunks[ci];
        if (c->sect < 0) {
            uint16_t id = a->gas.sect[c->text];
            if (id) { /* .balign: in its section, replacing the padding */
                int si = sect_index(g, id);
                sect_directive(g, &g->sects[si], false);
                skip[si] += a->gas.skip[c->text];
            }
            fprintf(o, "%s\n", a->gas.text[c->text]);
            after_text = true;
            continue;
        }
        const struct gsec* s = &g->sects[c->sect];
        uint32_t pos = c->start + skip[c->sect];
        if (pos > c->end || (skip[c->sect] && e < g->nev &&
                             g->ev[e].chunk == (int)ci && g->ev[e].off < pos))
            fail(g, "section %s: .align padding split", s->name);
        skip[c->sect] = 0;
        if (c->end == c->start && (e == g->nev || g->ev[e].chunk != (int)ci))
            continue;
        if (after_text) /* the text may have changed these */
            fputs("\t.set\tnoreorder\n\t.set\tnoat\n", o);
        if (after_text || cur != c->sect)
            sect_directive(g, s, c->start == 0 && !started[c->sect]);
        started[c->sect] = true;
        cur = c->sect;
        after_text = false;
        for (; e < g->nev && g->ev[e].chunk == (int)ci; e++) {
            const struct ev* v = &g->ev[e];
            write_data(g, s, pos, v->off);
            pos = v->off > pos ? v->off : pos;
            if (v->kind == EV_LABEL) {
                fprintf(o, "%s:\n", v->label);
            } else if (v->kind == EV_RELOC) {
                write_reloc(g, v->sect, &g->rel[v->sect][v->rel]);
            } else { /* GNU as works out the displacement */
                fprintf(o, "\t.half\t(%s - . - 4) / 4\n\t.half\t0x%04X\n",
                        v->label, (unsigned)(get32le(s->data + v->off) >> 16));
                pos += 4;
            }
        }
        write_data(g, s, pos, c->end);
    }
    if (a->gas.bss_commons)
        write_commons(g, started);
    for (size_t i = 0; i < nf; i++)
        fprintf(o, "\t.size\t%s, .L_aspsx_fe%zu - %s\n", funcs[i]->name, i,
                funcs[i]->name);
    free(started);
    free(skip);
    free(funcs);
    free(marks_of);
}

/* --elf-with-gas-passthrough: with no pass-through text, the ELF
 * relocatable file GNU as makes from write_source's output, written
 * directly. The fields already hold their addends (REL) and the relocations
 * are in lnk2elf's order, so targets in the file are relocated against
 * their section's symbol. */

enum {
    SHT_PROGBITS = 1,
    SHT_SYMTAB = 2,
    SHT_STRTAB = 3,
    SHT_NOBITS = 8,
    SHT_REL = 9,
    SHF_WRITE = 1,
    SHF_ALLOC = 2,
    SHF_EXECINSTR = 4,
    SHF_INFO_LINK = 0x40,
    SHF_MIPS_GPREL = 0x10000000,
    STB_LOCAL = 0,
    STB_GLOBAL = 1,
    STT_NOTYPE = 0,
    STT_OBJECT = 1,
    STT_FUNC = 2,
    STT_SECTION = 3,
    SHN_ABS = 0xFFF1,
    SHN_COMMON = 0xFFF2
};

struct ebuf {
    uint8_t* p;
    size_t n, cap;
};

static size_t eput(struct ebuf* b, const void* d, size_t n) {
    size_t at = b->n;
    if (b->n + n > b->cap) {
        b->cap = b->cap ? b->cap : 256;
        while (b->n + n > b->cap)
            b->cap *= 2;
        b->p = xrealloc(b->p, b->cap);
    }
    if (d)
        memcpy(b->p + b->n, d, n);
    else
        memset(b->p + b->n, 0, n);
    b->n += n;
    return at;
}

static void eput32(struct ebuf* b, uint32_t v) {
    uint8_t w[4];
    put32le(w, v);
    eput(b, w, 4);
}

static void eput16(struct ebuf* b, uint32_t v) {
    uint8_t w[2];
    put16le(w, v);
    eput(b, w, 2);
}

static uint32_t estr(struct ebuf* b, const char* s) {
    return (uint32_t)eput(b, s, strlen(s) + 1);
}

static void esym(struct ebuf* b, uint32_t name, uint32_t value, uint32_t size,
                 int bind, int type, uint16_t shndx) {
    eput32(b, name);
    eput32(b, value);
    eput32(b, size);
    uint8_t info[2] = {(uint8_t)(bind << 4 | type), 0};
    eput(b, info, 2);
    eput16(b, shndx);
}

static void euleb(struct ebuf* b, uint32_t v) {
    do {
        uint8_t c = v & 0x7F;
        v >>= 7;
        if (v)
            c |= 0x80;
        eput(b, &c, 1);
    } while (v);
}

static void esleb(struct ebuf* b, int32_t v) {
    for (;;) {
        uint8_t c = v & 0x7F;
        v >>= 7; /* arithmetic */
        bool done = (v == 0 && !(c & 0x40)) || (v == -1 && (c & 0x40));
        if (!done)
            c |= 0x80;
        eput(b, &c, 1);
        if (done)
            return;
    }
}

static void ebyte(struct ebuf* b, uint8_t v) { eput(b, &v, 1); }

/* a new section of the object holding `b`, not loaded */
static int add_debug_sect(struct gctx* g, const char* name, struct ebuf* b) {
    g->sects = xrealloc(g->sects, ((size_t)g->nsects + 1) * sizeof *g->sects);
    g->rel = xrealloc(g->rel, ((size_t)g->nsects + 1) * sizeof *g->rel);
    g->nrel = xrealloc(g->nrel, ((size_t)g->nsects + 1) * sizeof *g->nrel);
    struct gsec* s = &g->sects[g->nsects];
    memset(s, 0, sizeof *s);
    snprintf(s->name, sizeof s->name, "%s", name);
    s->debug = true;
    s->data = b->p;
    s->len = s->cap = b->n;
    g->rel[g->nsects] = NULL;
    g->nrel[g->nsects] = 0;
    return g->nsects++;
}

struct drel { /* a 32-bit field of a debug section and its target */
    uint32_t off;
    int target; /* a section index */
};

static void add_relocs(struct gctx* g, int s, const struct drel* r, size_t n) {
    g->rel[s] = xrealloc(g->rel[s], (n ? n : 1) * sizeof *g->rel[s]);
    for (size_t i = 0; i < n; i++)
        g->rel[s][i] =
            (struct reloc){R_32, r[i].off, {true, r[i].target}, 0, -1, -1};
    g->nrel[s] = n;
}

static void drel_add(
    struct drel** r, size_t* n, size_t* cap, uint32_t off, int target) {
    *r = grow(*r, *n, cap, sizeof **r);
    (*r)[(*n)++] = (struct drel){off, target};
}

/* a file record's name as the .file directive wrote it, else as recorded */
static const char* file_name(const struct gctx* g, const struct gfile* f) {
    for (const struct file_rec* r = g->a->file_list; r; r = r->next)
        if (r->id == f->id && r->given)
            return r->given;
    return f->name;
}

static uint32_t file_index(const struct gctx* g, uint16_t id) {
    for (size_t i = 0; i < g->nfiles; i++)
        if (g->files[i].id == id)
            return (uint32_t)i + 1;
    return 1;
}

/* DWARF 2 from the -g line and function records: a compile unit with a
 * subprogram per function, and a line program per code section. Addresses
 * are relocated against their section, the fields holding the offsets. */
static int by_id(const void* x, const void* y) {
    const struct gfile *a = x, *b = y;
    return (a->id > b->id) - (a->id < b->id);
}

static void add_dwarf(struct gctx* g) {
    if (!g->nlines && !g->nfuncs)
        return;
    /* the records come last file first: in .file order, the source first */
    qsort(g->files, g->nfiles, sizeof *g->files, by_id);
    int ncode = g->nsects;
    struct ebuf line = {0}, info = {0}, abbrev = {0};
    struct drel *lrel = NULL, *irel = NULL;
    size_t nl = 0, capl = 0, ni = 0, capi = 0;

    /* .debug_line */
    eput(&line, NULL, 4); /* unit_length */
    eput16(&line, 2);
    size_t hl = eput(&line, NULL, 4); /* header_length */
    static const uint8_t hdr[] = {
        1, 1, (uint8_t)-5, 14, 10, 0, 1, 1, 1, 1, 0, 0, 0, 1};
    eput(&line, hdr, sizeof hdr);
    ebyte(&line, 0); /* no include directories */
    for (size_t i = 0; i < g->nfiles; i++) {
        estr(&line, file_name(g, &g->files[i]));
        ebyte(&line, 0);
        ebyte(&line, 0);
        ebyte(&line, 0);
    }
    if (!g->nfiles)
        estr(&line, g->a->src_name), ebyte(&line, 0), ebyte(&line, 0),
            ebyte(&line, 0);
    ebyte(&line, 0);
    put32le(line.p + hl, (uint32_t)(line.n - hl - 4));
    for (int s = 0; s < ncode; s++) {
        uint32_t addr = 0, ln = 1, file = 1, end = 0;
        bool open = false;
        for (size_t i = 0; i < g->nfuncs; i++)
            if (g->funcs[i].sect == s && g->funcs[i].end > end)
                end = g->funcs[i].end;
        for (size_t i = 0; i < g->nlines; i++) {
            const struct gline* r = &g->lines[i];
            if (r->sect != s)
                continue;
            if (open && r->off < addr) { /* out of order: a new sequence */
                ebyte(&line, 0), ebyte(&line, 1), ebyte(&line, 1);
                open = false;
            }
            if (!open) {
                ebyte(&line, 0), ebyte(&line, 5), ebyte(&line, 2);
                drel_add(&lrel, &nl, &capl, (uint32_t)line.n, s);
                eput32(&line, r->off);
                addr = r->off, ln = 1, file = 1, open = true;
            }
            uint32_t f = file_index(g, r->file);
            if (f != file)
                ebyte(&line, 4), euleb(&line, f), file = f;
            if (r->off != addr)
                ebyte(&line, 2), euleb(&line, r->off - addr), addr = r->off;
            if (r->line != ln)
                ebyte(&line, 3), esleb(&line, (int32_t)(r->line - ln)),
                    ln = r->line;
            ebyte(&line, 1); /* copy */
            if (addr + 4 > end)
                end = addr + 4;
        }
        if (open) {
            if (end > addr)
                ebyte(&line, 2), euleb(&line, end - addr);
            ebyte(&line, 0), ebyte(&line, 1), ebyte(&line, 1);
        }
    }
    put32le(line.p, (uint32_t)(line.n - 4));

    /* .debug_abbrev: 1 compile unit, 2 subprogram */
    static const uint8_t abbrevs[] = {
        1,    0x11, 1,             /* compile_unit, children */
        0x03, 0x08, 0x25, 0x08,    /* name, producer: string */
        0x13, 0x0B, 0x10, 0x06,    /* language: data1, stmt_list: data4 */
        0,    0,    2,    0x2E, 0, /* subprogram, no children */
        0x03, 0x08, 0x3F, 0x0C,    /* name: string, external: flag */
        0x3A, 0x0F, 0x3B, 0x0F,    /* decl_file, decl_line: udata */
        0x11, 0x01, 0x12, 0x01,    /* low_pc, high_pc: addr */
        0x40, 0x0A,                /* frame_base: block1 */
        0,    0,    0};
    eput(&abbrev, abbrevs, sizeof abbrevs);

    /* .debug_info */
    eput(&info, NULL, 4);
    eput16(&info, 2);
    size_t abbrev_off = eput(&info, NULL, 4);
    ebyte(&info, 4);
    euleb(&info, 1);
    estr(&info, g->nfiles ? file_name(g, &g->files[0]) : g->a->src_name);
    char producer[64];
    snprintf(producer, sizeof producer, "ASPSX %s (aspsx-c)", g->a->v->name);
    estr(&info, producer);
    ebyte(&info, 1); /* DW_LANG_C89 */
    size_t stmt = eput(&info, NULL, 4);
    for (size_t i = 0; i < g->nfuncs; i++) {
        const struct gfunc* f = &g->funcs[i];
        if (f->sect < 0)
            continue;
        bool global = false;
        for (int j = 0; j < g->nsyms; j++)
            global |=
                g->syms[j].kind == 'd' && !strcmp(g->syms[j].name, f->name);
        euleb(&info, 2);
        estr(&info, f->name);
        ebyte(&info, global);
        euleb(&info, file_index(g, f->file));
        euleb(&info, f->line);
        drel_add(&irel, &ni, &capi, (uint32_t)info.n, f->sect);
        eput32(&info, f->start);
        drel_add(&irel, &ni, &capi, (uint32_t)info.n, f->sect);
        eput32(&info, f->end);
        /* DW_OP_bregN frame size: the frame register before the prologue */
        struct ebuf fb = {0};
        ebyte(&fb, (uint8_t)(0x70 + (f->frame_reg & 31)));
        esleb(&fb, (int32_t)f->frame_size);
        ebyte(&info, (uint8_t)fb.n);
        eput(&info, fb.p, fb.n);
        free(fb.p);
    }
    ebyte(&info, 0);
    put32le(info.p, (uint32_t)(info.n - 4));

    int sa = add_debug_sect(g, ".debug_abbrev", &abbrev);
    int si = add_debug_sect(g, ".debug_info", &info);
    int sl = add_debug_sect(g, ".debug_line", &line);
    drel_add(&irel, &ni, &capi, (uint32_t)abbrev_off, sa);
    drel_add(&irel, &ni, &capi, (uint32_t)stmt, sl);
    add_relocs(g, si, irel, ni);
    add_relocs(g, sl, lrel, nl);
    free(irel);
    free(lrel);
}

/* the size of the function at the label, 0 when none */
static uint32_t func_size(struct gctx* g, const struct symbol* y, bool* is) {
    struct aspsx* a = g->a;
    *is = false;
    for (uint16_t seg = a->func_first; seg && a->dbg_by_seg[seg];) {
        const uint16_t* w = a->dbg_by_seg[seg]->w;
        uint32_t start = w[FN_START] | (uint32_t)w[FN_START + 1] << 16;
        uint32_t end = w[FN_END] | (uint32_t)w[FN_END + 1] << 16;
        seg = w[F_NEXT];
        if (sym_by_seg(a, w[FN_SYM]) == y && (y->value & 0xFFFFFF) == start &&
            end >= start &&
            lnk_id(a, a->sect_sym[y->value >> 24]) == w[FN_SECT]) {
            *is = true;
            return end - start;
        }
    }
    return 0;
}

static const struct symbol* label_named(struct gctx* g, const char* name) {
    for (int h = 0; h < 256; h++)
        for (const struct symbol* y = g->a->hash[h]; y; y = y->next)
            if ((y->flags & SYM_LABEL) && !strcmp(y->name, name))
                return y;
    return NULL;
}

static void write_elf(struct gctx* g) {
    struct aspsx* a = g->a;
    struct ebuf file = {0}, sym = {0}, str = {0}, shstr = {0};
    int ns = g->nsects;
    /* section header indexes: 1..ns the sections, then one REL per section
     * with relocations, .symtab, .strtab, .shstrtab */
    int* rel_shndx = xcalloc(((size_t)ns + 1) * sizeof *rel_shndx);
    int* symmap = xcalloc(((size_t)g->nsyms + 1) * sizeof *symmap);
    int nsh = ns + 1;

    for (int s = 0; s < ns; s++)
        if (g->nrel[s])
            rel_shndx[s] = nsh++;
    int symtab = nsh++, strtab = nsh++, shstrtab = nsh++;

    estr(&str, "");
    estr(&shstr, "");
    esym(&sym, 0, 0, 0, 0, 0, 0);
    for (int s = 0; s < ns; s++)
        esym(&sym, 0, 0, 0, STB_LOCAL, STT_SECTION, (uint16_t)(s + 1));
    int nsym = ns + 1;

    /* local labels and constants */
    for (int h = 0; h < 256; h++) {
        for (const struct symbol* y = a->hash[h]; y; y = y->next) {
            uint16_t f = y->flags;
            if ((f & SYM_CONST) && !(f & (SYM_GLOBL | SYM_XREF | SYM_COMM)) &&
                (f & 0x0310)) {
                esym(&sym, estr(&str, y->name), y->value, 0, STB_LOCAL,
                     STT_NOTYPE, SHN_ABS);
                nsym++;
                continue;
            }
            if (!label_symbol(y) || (f & SYM_GLOBL))
                continue;
            int s = sect_index(g, lnk_id(a, a->sect_sym[y->value >> 24]));
            if (s < 0)
                fail(g, "label %s in no section", y->name);
            bool fn;
            uint32_t size = func_size(g, y, &fn);
            esym(&sym, estr(&str, y->name), y->value & 0xFFFFFF, size,
                 STB_LOCAL, fn ? STT_FUNC : STT_NOTYPE, (uint16_t)(s + 1));
            nsym++;
        }
    }
    int first_global = nsym;

    /* the undefined symbols relocations refer to */
    bool* used = xcalloc((size_t)g->nsyms + 1);
    for (int s = 0; s < ns; s++)
        for (size_t i = 0; i < g->nrel[s]; i++)
            if (!g->rel[s][i].k.is_sect)
                used[g->rel[s][i].k.idx] = true;
    for (int i = 0; i < g->nsyms; i++) {
        const struct gsym* y = &g->syms[i];
        if (y->kind == 'd') {
            uint16_t shndx = SHN_ABS;
            uint32_t size = 0;
            bool fn = false;
            if (y->sect) {
                int s = sect_index(g, y->sect);
                if (s < 0)
                    fail(g, "symbol %s: unknown section id %u", y->name,
                         y->sect);
                shndx = (uint16_t)(s + 1);
                const struct symbol* l = label_named(g, y->name);
                if (l)
                    size = func_size(g, l, &fn);
            }
            esym(&sym, estr(&str, y->name), y->val, size, STB_GLOBAL,
                 fn ? STT_FUNC : STT_NOTYPE, shndx);
        } else if (y->kind == 'c') {
            uint32_t al = 1; /* lnk2elf's alignment */
            while (al < y->val && al < 16)
                al <<= 1;
            esym(&sym, estr(&str, y->name), al, y->val, STB_GLOBAL, STT_OBJECT,
                 SHN_COMMON);
        } else if (used[i]) {
            esym(&sym, estr(&str, y->name), 0, 0, STB_GLOBAL, STT_NOTYPE, 0);
        } else {
            continue;
        }
        symmap[i] = nsym++;
    }
    free(used);

    /* the file: header, section contents, relocations, tables, headers */
    eput(&file, NULL, 52);
    uint32_t* off = xcalloc(((size_t)nsh + 1) * sizeof *off);
    uint32_t* size = xcalloc(((size_t)nsh + 1) * sizeof *size);
    for (int s = 0; s < ns; s++) {
        const struct gsec* sec = &g->sects[s];
        while (file.n % 4)
            eput(&file, NULL, 1);
        off[s + 1] = (uint32_t)file.n;
        size[s + 1] = (uint32_t)sec->len;
        if (sec->nobits) {
            for (size_t i = 0; i < sec->len; i++)
                if (sec->data[i])
                    fail(g, "section %s: initialised data in a bss section",
                         sec->name);
        } else {
            eput(&file, sec->data, sec->len);
        }
    }
    for (int s = 0; s < ns; s++) {
        if (!rel_shndx[s])
            continue;
        while (file.n % 4)
            eput(&file, NULL, 1);
        off[rel_shndx[s]] = (uint32_t)file.n;
        size[rel_shndx[s]] = (uint32_t)(8 * g->nrel[s]);
        for (size_t i = 0; i < g->nrel[s]; i++) {
            const struct reloc* r = &g->rel[s][i];
            int si = r->k.is_sect ? r->k.idx + 1 : symmap[r->k.idx];
            if (!si)
                fail(g, "relocation to a symbol with no ELF symbol");
            eput32(&file, r->off);
            eput32(&file, (uint32_t)si << 8 | r->type);
        }
    }
    while (file.n % 4)
        eput(&file, NULL, 1);
    off[symtab] = (uint32_t)eput(&file, sym.p, sym.n);
    size[symtab] = (uint32_t)sym.n;
    off[strtab] = (uint32_t)eput(&file, str.p, str.n);
    size[strtab] = (uint32_t)str.n;

    uint32_t* shname = xcalloc(((size_t)nsh + 1) * sizeof *shname);
    char name[300];
    for (int s = 0; s < ns; s++) {
        const char* n =
            strcmp(g->sects[s].name, ".rdata") ? g->sects[s].name : ".rodata";
        shname[s + 1] = estr(&shstr, n);
        if (rel_shndx[s]) {
            snprintf(name, sizeof name, ".rel%s", n);
            shname[rel_shndx[s]] = estr(&shstr, name);
        }
    }
    shname[symtab] = estr(&shstr, ".symtab");
    shname[strtab] = estr(&shstr, ".strtab");
    shname[shstrtab] = estr(&shstr, ".shstrtab");
    off[shstrtab] = (uint32_t)eput(&file, shstr.p, shstr.n);
    size[shstrtab] = (uint32_t)shstr.n;
    while (file.n % 4)
        eput(&file, NULL, 1);
    uint32_t shoff = (uint32_t)file.n;

    eput(&file, NULL, 40); /* the null section header */
    for (int i = 1; i < nsh; i++) {
        uint32_t type, flags = 0, link = 0, info = 0, align = 4, entsize = 0;
        if (i <= ns) {
            const struct gsec* sec = &g->sects[i - 1];
            const char* k = sec->name + sec->kind;
            type = sec->nobits ? SHT_NOBITS : SHT_PROGBITS;
            flags =
                sec->debug ? 0
                : !strcmp(k, ".text") || !strncmp(k, ".text.", 6)
                    ? SHF_ALLOC | SHF_EXECINSTR
                : !strcmp(k, ".rdata") || !strcmp(k, ".rodata") ||
                        !strncmp(k, ".rodata.", 8) || !strncmp(k, ".rdata.", 7)
                    ? SHF_ALLOC
                    : SHF_ALLOC | SHF_WRITE;
            if (gp_section(sec))
                flags |= SHF_MIPS_GPREL;
            if (sec->debug)
                align = 1;
        } else if (i == symtab) {
            type = SHT_SYMTAB;
            link = (uint32_t)strtab;
            info = (uint32_t)first_global;
            entsize = 16;
        } else if (i == strtab || i == shstrtab) {
            type = SHT_STRTAB;
            align = 1;
        } else {
            int s = 0;
            while (rel_shndx[s] != i)
                s++;
            type = SHT_REL;
            flags = SHF_INFO_LINK;
            link = (uint32_t)symtab;
            info = (uint32_t)(s + 1);
            entsize = 8;
        }
        eput32(&file, shname[i]);
        eput32(&file, type);
        eput32(&file, flags);
        eput32(&file, 0);
        eput32(&file, off[i]);
        eput32(&file, size[i]);
        eput32(&file, link);
        eput32(&file, info);
        eput32(&file, align);
        eput32(&file, entsize);
    }

    static const uint8_t ident[16] = {0x7F, 'E', 'L', 'F', 1, 1, 1};
    uint8_t* h = file.p;
    memcpy(h, ident, 16);
    put16le(h + 16, 1); /* ET_REL */
    put16le(h + 18, 8); /* EM_MIPS */
    put32le(h + 20, 1); /* EV_CURRENT */
    put32le(h + 32, shoff);
    put32le(h + 36, 1); /* EF_MIPS_NOREORDER, mips1, as GNU as */
    put16le(h + 40, 52);
    put16le(h + 46, 40);
    put16le(h + 48, (uint32_t)nsh);
    put16le(h + 50, (uint32_t)shstrtab);
    if (fwrite(file.p, 1, file.n, g->out) != file.n)
        fail(g, "cannot write %s", a->obj_name);

    free(file.p);
    free(sym.p);
    free(str.p);
    free(shstr.p);
    free(rel_shndx);
    free(symmap);
    free(off);
    free(size);
    free(shname);
}

/* Translate the finished object (a->obj) into GNU as source in the -o
 * file. False after an error (reported on stderr, no output left). */
/* GNU as: the program with the --gas-arg arguments, then -o object source */
static bool run_as(struct aspsx* a, const char* src) {
    int n = 0;
    const char** argv = xcalloc((size_t)(a->gas.nas_args + 5) * sizeof *argv);
    argv[n++] = a->gas.as_prog;
    for (int i = 0; i < a->gas.nas_args; i++)
        argv[n++] = a->gas.as_args[i];
    argv[n++] = "-o";
    argv[n++] = a->obj_name;
    argv[n++] = src;
    fflush(stdout);
#ifdef _WIN32
    intptr_t status = _spawnvp(_P_WAIT, argv[0], argv);
#else
    pid_t pid;
    int status = -1;
    if (posix_spawnp(&pid, argv[0], NULL, NULL, (char* const*)argv, environ) ==
            0 &&
        waitpid(pid, &status, 0) == pid && WIFEXITED(status))
        status = WEXITSTATUS(status);
    else
        status = -1;
#endif
    free(argv);
    return status == 0;
}

/* gas_write's work: errors leave through fail (longjmp) */
static void translate(struct gctx* g) {
    struct aspsx* a = g->a;
    char as_src[LINE_MAX + 8];

    read_object(g);
    g->rel = xcalloc((size_t)(g->nsects ? g->nsects : 1) * sizeof *g->rel);
    g->nrel = xcalloc((size_t)(g->nsects ? g->nsects : 1) * sizeof *g->nrel);
    size_t* caps = xcalloc((size_t)(g->nsects ? g->nsects : 1) * sizeof *caps);
    for (size_t i = 0; i < g->npatches; i++)
        convert_patch(g, &g->patches[i], &caps[g->patches[i].sect]);
    free(caps);
    for (int s = 0; s < g->nsects; s++)
        order_relocs(g, s);
    bool elf = a->gas.elf && !a->gas.any && !a->gas.bss_commons;
    /* --elf-with-gas-passthrough: the GNU as source beside the object */
    const char* name = a->obj_name;
    if (a->gas.elf && !elf) {
        snprintf(as_src, sizeof as_src, "%s.s", a->obj_name);
        name = as_src;
    }
    g->out = fopen(name, elf ? "wb" : "w");
    if (!g->out)
        fail(g, "cannot create %s", name);
    if (elf) {
        add_dwarf(g);
        write_elf(g);
    } else
        write_source(g);
    if (fclose(g->out))
        fail(g, "cannot write %s", name);
    g->out = NULL;
    if (name == as_src) {
        bool as_ok = run_as(a, as_src);
        remove(as_src);
        if (!as_ok)
            fail(g, "%s failed", a->gas.as_prog);
    }
}

bool gas_write(struct aspsx* a) {
    struct gctx* g = xcalloc(sizeof *g);
    long n;
    uint8_t* buf = NULL;
    bool ok = true;

    g->a = a;
    fflush(a->obj);
    if (fseek(a->obj, 0, SEEK_END) || (n = ftell(a->obj)) < 0 ||
        fseek(a->obj, 0, SEEK_SET)) {
        fprintf(stderr, "aspsx: --gas: cannot read the object\n");
        free(g);
        return false;
    }
    buf = xrealloc(NULL, (size_t)n + 1);
    g->b = buf;
    g->len = fread(buf, 1, (size_t)n, a->obj);
    /* through a volatile pointer, so that translate (and what it inlines) is
     * not inlined here: the locals of a function that calls setjmp may be
     * clobbered by longjmp */
    static void (* volatile translate_fn)(struct gctx*) = translate;
    if (setjmp(g->fail) == 0) {
        translate_fn(g);
    } else {
        fprintf(stderr, "aspsx: --gas: %s\n", g->msg);
        if (g->out)
            fclose(g->out);
        remove(a->obj_name);
        ok = false;
    }
    for (int s = 0; s < g->nsects; s++) {
        free(g->sects[s].data);
        if (g->rel)
            free(g->rel[s]);
    }
    for (size_t i = 0; i < g->nev; i++)
        free(g->ev[i].label);
    free(g->sects);
    free(g->syms);
    free(g->patches);
    free(g->rel);
    free(g->nrel);
    free(g->chunks);
    free(g->ev);
    free(g->files);
    free(g->lines);
    free(g->funcs);
    free(buf);
    free(g);
    return ok;
}
