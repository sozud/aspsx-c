/* Source files and the line reader. */
#define _POSIX_C_SOURCE 200809L /* dirent */
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "aspsx.h"

#ifndef _WIN32
#include <dirent.h>
#endif

/* Codes of read_line's character table (asm: D_0D5F): characters below 80h
 * stand for themselves. */
enum {
    X_ILLEGAL = 0x80,
    X_LF = 0x8A, /* a bare LF inside a line is illegal too */
    X_CR = 0x8D,
    X_EOF = 0x9A,
    X_BLANK = 0xA0,
    X_DQUOTE = 0xA2,
    X_COMMENT = 0xA3, /* '#' (set by init) */
    X_SQUOTE = 0xA7,
    X_POINT = 0xAE, /* '.': blanks are kept after it */
    X_SEP = 0xBB,   /* ';': statement separator */
    X_BACKSLASH = 0xDC,
};

/* asm: D_0D5F, with init's change for '#' (D_0D82) */
void xlat_init(uint8_t t[256]) {
    for (int c = 0; c < 256; c++)
        t[c] = c >= 0x21 && c <= 0x7E ? (uint8_t)c : X_ILLEGAL;
    t['\t'] = X_BLANK;
    t['\n'] = X_LF;
    t['\r'] = X_CR;
    t[0x1A] = X_EOF;
    t[' '] = X_BLANK;
    t['"'] = X_DQUOTE;
    t['#'] = X_COMMENT;
    t['\''] = X_SQUOTE;
    t['.'] = X_POINT;
    t[';'] = X_SEP;
    t['\\'] = X_BACKSLASH;
}

#ifndef _WIN32
/* Case-sensitive hosts: replace each component of the relative path with
 * the directory entry that matches it ignoring case. */
static bool fold_case(char* path) {
    char* comp = path;

    for (;;) {
        char* end = strchr(comp, '/');
        size_t len = end ? (size_t)(end - comp) : strlen(comp);
        if (comp != path)
            comp[-1] = 0;
        DIR* d = opendir(comp == path ? "." : path[0] ? path : "/");
        if (comp != path)
            comp[-1] = '/';
        if (!d)
            return false;
        struct dirent* e;
        bool found = false;
        while (!found && (e = readdir(d))) {
            if (strlen(e->d_name) != len)
                continue;
            size_t i = 0;
            while (i < len && tolower((unsigned char)e->d_name[i]) ==
                                  tolower((unsigned char)comp[i]))
                i++;
            if (i == len) {
                memcpy(comp, e->d_name, len);
                found = true;
            }
        }
        closedir(d);
        if (!found)
            return false;
        if (!end)
            return true;
        comp = end + 1;
    }
}
#else
static bool fold_case(char* path) {
    (void)path;
    return false;
}
#endif

/* A DOS file name ('\' separators) opened on the host. */
FILE* open_dos(const char* name) {
    char host[LINE_MAX + 256];

    /* a drive and the root ("C:\") stand for the current directory, as in
     * the reference environments; full paths are upper case, so lower case
     * is tried too */
    const char* cwd = getenv("ASPSX_CWD"); /* as full_path assumes */
    size_t cl = cwd ? strlen(cwd) : 0;
    if (cl && strlen(name) > cl && name[cl] == '\\') {
        size_t i = 0;
        while (i < cl && (name[i] | 0x20) == (cwd[i] | 0x20))
            i++;
        if (i == cl)
            name += cl;
    }
    if (name[0] && name[1] == ':')
        name += 2;
    while (name[0] == '\\')
        name++;
    size_t n = strlen(name);
    if (n >= sizeof host)
        return NULL;
    for (size_t i = 0; i <= n; i++)
        host[i] = name[i] == '\\' ? '/' : name[i];
    FILE* f = fopen(host, "rb");
    if (f)
        return f;
    for (size_t i = 0; i < n; i++)
        if (host[i] >= 'A' && host[i] <= 'Z')
            host[i] = (char)(host[i] + 0x20);
    f = fopen(host, "rb");
    if (!f && fold_case(host))
        f = fopen(host, "rb");
    return f;
}

/* asm: file_read into src_buf: up to `max` bytes of the file from `from`
 * at dmem[at], 1Ah after a short read */
static void load_window(struct aspsx* a, const struct source* s, size_t at,
                        size_t from, size_t max) {
    size_t n = from < s->len ? s->len - from : 0;

    if (n > max)
        n = max;
    memcpy(a->dmem + at, s->data + from, n);
    if (n < max)
        a->dmem[at + n] = 0x1A;
}

/* asm: refill_source */
static void refill_source(struct aspsx* a) {
    struct source* s = a->src;

    memmove(a->dmem, a->dmem + DM_TAIL, DM_BUF - DM_TAIL);
    a->line_ptr -= DM_TAIL;
    s->base += DM_TAIL;
    load_window(a, s, DM_BUF - DM_TAIL, s->base + (DM_BUF - DM_TAIL), DM_TAIL);
}

/* The memory after src_buf as the original has it while reading a line:
 * the value stack is already there; the tables follow it. They are copied
 * in for every line, as an expression can run the value stack over them. */
static void dgroup_tables(struct aspsx* a) {
    uint8_t* img = a->dgroup_img;

    if (a->dgroup_dirty) {
        for (unsigned i = 0; i < 0x200; i++) {
            uint16_t v = i < a->nfiles ? a->file_seg[i] : 0;
            img[2 * i] = (uint8_t)v;
            img[2 * i + 1] = (uint8_t)(v >> 8);
        }
        for (unsigned h = 0; h < 256; h++) {
            uint16_t v = a->hash[h] ? a->hash[h]->seg : 0;
            img[DM_HASH - DM_FILE_NAMES + 2 * h] = (uint8_t)v;
            img[DM_HASH - DM_FILE_NAMES + 2 * h + 1] = (uint8_t)(v >> 8);
        }
        memset(img + DM_HASH + 0x200 - DM_FILE_NAMES, 0,
               DM_MSG - (DM_HASH + 0x200)); /* num_buf */
        img[DM_MSG - DM_FILE_NAMES] = '\r';
        a->dgroup_dirty = false;
    }
    memcpy(a->dmem + DM_FILE_NAMES, img, sizeof a->dgroup_img);
}

/* asm: open_source / file_open + file_read */
bool open_source(struct aspsx* a, unsigned file_no) {
    /* --gas (not in the original): the name as given is a host path, so an
     * absolute one opens; the records keep the DOS form */
    FILE* f = a->gas.on ? open_dos(a->file_names[file_no]) : NULL;
    if (a->v->full_names) { /* 2.x: the name becomes its full path */
        char* full = xrealloc(NULL, 0x60 + LINE_MAX);
        full_path(a->file_names[file_no], full, a->v);
        a->file_names[file_no] = full;
    }
    if (!f)
        f = open_dos(a->file_names[file_no]);
    if (!f) { /* asm: file_open */
        a->err_arg[0].s = a->file_names[file_no];
        report_error(a, M_COULD_NOT_OPEN_FILE);
        return false;
    }
    struct source* s = xcalloc(sizeof *s);
    size_t cap = 0x4000, n = 0, got;
    s->data = xrealloc(NULL, cap);
    while ((got = fread(s->data + n, 1, cap - n, f)) > 0) {
        n += got;
        if (n == cap)
            s->data = xrealloc(s->data, cap *= 2);
    }
    fclose(f);
    if (a->lf) { /* --lf: each lone LF becomes CRLF */
        size_t add = 0;
        for (size_t i = 0; i < n; i++)
            add += s->data[i] == '\n' && (i == 0 || s->data[i - 1] != '\r');
        if (add) {
            char *d = xrealloc(NULL, n + add), *q = d;
            for (size_t i = 0; i < n; i++) {
                if (s->data[i] == '\n' && (i == 0 || s->data[i - 1] != '\r'))
                    *q++ = '\r';
                *q++ = s->data[i];
            }
            free(s->data);
            s->data = d;
            n += add;
        }
    }
    s->len = n;
    s->file_no = file_no;
    if (a->src)
        a->src->line_ptr = a->line_ptr; /* asm: push_line_src */
    s->up = a->src;
    a->src = s;
    a->file_no = file_no;
    a->line_no = 0;
    load_window(a, s, 0, 0, DM_BUF);
    a->line_ptr = 0;
    return true;
}

/* asm: end_of_file: back to the including file; false for the main one */
static bool end_of_file(struct aspsx* a) {
    struct source* s = a->src;

    if (!s->up)
        return false;
    heap_free(&a->heap, s->line_seg, 1); /* asm: pop_line_src */
    a->src = s->up;
    a->file_no = a->src->file_no;
    a->line_no = a->src->line_no;
    a->line_ptr = a->src->line_ptr;
    load_window(a, a->src, 0, a->src->base, DM_BUF); /* asm: reread_source */
    free(s->data);
    free(s);
    return true;
}

/* asm: L00A84: skip the rest of the line after an error */

static void skip_line(struct aspsx* a, const char* p) {
    p--;
    while (*p != '\r' && *p != 0x1A)
        p++;
    if (*p == '\r')
        p++;
    a->line_ptr = (size_t)((const uint8_t*)p - a->dmem);
}

/* asm: read_line (1.05 0951). Copy the next statement into line_buf,
 * normalised: blanks become one space (only the first two runs are kept
 * until a '.' appears), '#' starts a comment, ';' ends the statement, a
 * backslash before the line end joins lines, strings are copied as they
 * are. Counts lines; returns false at the end of the main file. */
bool read_line(struct aspsx* a) {
next:
    /* 2.34: a statement after ';' stays on its line */
    if (!(a->v->semicolon_same_line && a->line_ptr &&
          a->dmem[a->line_ptr - 1] == ';')) {
        a->lines_total++;
        a->line_no++;
    }
    for (;;) {
        if (a->line_ptr >= DM_TAIL)
            refill_source(a);
        dgroup_tables(a);
        const char* p = (const char*)a->dmem + a->line_ptr;
        char* d = a->line_buf;
        int keep = 2; /* blank runs still kept (asm: CX) */
        int c, x;

        while (*p == '\n')
            p++;
        a->line_start = p;
        if (a->gas.on &&
            (p == (const char*)a->dmem || p[-1] == '\n' || p[-1] == '\r')) {
            /* --gas: a pass-through line is kept whole, not assembled */
            const char *e = p, *end = (const char*)a->dmem + DM_BUF;
            while (e < end && *e != '\r' && *e != '\n' && *e != 0x1A)
                e++;
            if (gas_source_line(a, p, (size_t)(e - p))) {
                if (e < end && *e == '\r')
                    e++;
                a->line_ptr = (size_t)((const uint8_t*)e - a->dmem);
                goto next;
            }
        }
        c = (uint8_t)*p++;
        if (a->xlat[c] == X_EOF) {
            a->line_ptr = (size_t)((const uint8_t*)p - 1 - a->dmem);
            if (end_of_file(a))
                goto next;
            return false;
        }
        for (;;) {
            x = a->xlat[c];
            if (!(x & 0x80)) {
                *d++ = (char)x;
                c = (uint8_t)*p++;
                continue;
            }
            switch (x) {
            case X_BLANK:
                /* at the start the original tests the byte before
                 * line_buf, never a space */
                if ((keep > 0 || a->v->all_blank_runs) &&
                    (d == a->line_buf ||
                     (d[-1] != ' ' && (d[-1] != ',' || !a->v->comma_blanks)))) {
                    keep--;
                    *d++ = ' ';
                }
                c = (uint8_t)*p++;
                continue;
            case X_POINT:
                keep = 0xFFFF;
                *d++ = '.';
                c = (uint8_t)*p++;
                continue;
            case X_SQUOTE:
                *d++ = '\'';
                c = (uint8_t)*p++;
                if (c == '\r' || c == 0x1A)
                    goto no_quote;
                if (c == '\\') {
                    *d++ = (char)c;
                    c = (uint8_t)*p++;
                    if (c == '\r' || c == 0x1A)
                        goto no_quote;
                }
                *d++ = (char)c;
                c = (uint8_t)*p++;
                continue;
            case X_DQUOTE:
                *d++ = '"';
                for (;;) {
                    c = (uint8_t)*p++;
                    if (c == '\\') {
                        *d++ = (char)c;
                        c = (uint8_t)*p++;
                    } else if (c == '"') {
                        *d++ = (char)c;
                        break;
                    }
                    if (c == '\r' || c == 0x1A) {
                        *d++ = '"'; /* an open string is closed */
                        break;
                    }
                    *d++ = (char)c;
                }
                if (c != '"')
                    continue; /* reprocess the line end */
                c = (uint8_t)*p++;
                continue;
            case X_COMMENT:
                while (c != '\r' && c != 0x1A)
                    c = (uint8_t)*p++;
                if (c == 0x1A)
                    p--;
                goto end;
            case X_BACKSLASH:
                if (a->xlat[(uint8_t)*p] != X_CR) {
                    *d++ = '\\';
                    c = (uint8_t)*p++;
                    continue;
                }
                p++; /* the CR */
                c = (uint8_t)*p++;
                if (c == '\n')
                    c = (uint8_t)*p++;
                while (a->xlat[c] == X_BLANK)
                    c = (uint8_t)*p++;
                a->line_no++;
                a->lines_total++;
                continue;
            case X_CR:
            case X_SEP:
                goto end;
            case X_EOF:
                p--;
                goto end;
            default: { /* illegal character */
                bool banner = a->banner;
                a->err_arg[0].v = (uint8_t)p[-1];
                a->err_arg[1].v = (uint8_t)p[-1];
                a->banner = true;
                report_error(a, M_ILLEGAL_CHARACTER_C_D);
                a->banner = banner;
                skip_line(a, p);
                goto next;
            }
            }
        }
    no_quote:
        /* asm: err_no_quote: the line as read so far, less its last
         * character, is echoed with the error; reading goes on. */
        d[-1] = 0;
        report_error(a, M_NO_CLOSING_QUOTE_ON);
        skip_line(a, p);
        goto next;
    end:
        if (d > a->line_buf && d[-1] == ' ')
            d--;
        *d = 0;
        a->line_ptr = (size_t)((const uint8_t*)p - a->dmem);
        if (a->line_buf[0] == 0)
            goto next;
        return true;
    }
}

/* asm: find_include: the name as written, else along the -I paths (DOS
 * find first); returns the name to use */
static const char* find_include(
    struct aspsx* a, const char* name, size_t len, char* buf) {
    size_t n = 0;
    const char* path = a->inc_paths; /* NUL-separated, "" ends it */

    for (;;) {
        memcpy(buf + n, name, len - 1);
        buf[n + len - 1] = 0;
        FILE* f = open_dos(buf);
        if (f) {
            fclose(f);
            return buf;
        }
        if (*path == 0)
            return NULL;
        n = strlen(path);
        memcpy(buf, path, n);
        buf[n++] = '\\';
        path += n;
    }
}

/* asm: dir_include: .include "name" (or 'name', or name) */
void dir_include(struct aspsx* a, struct cursor* k) {
    char buf[2 * LINE_MAX + 256];

    skip_blanks(a, k);
    const char* start = k->p;
    mem_alloc_bytes(a, 0x12);                     /* asm: push_include */
    uint16_t line_seg = mem_alloc_bytes(a, 0x0A); /* push_line_src */
    char quote = start[-1];
    if (quote != '"' && quote != '\'') {
        quote = 0;
        start--;
    }
    const char* e = start;
    while (*e++ != quote)
        ;
    size_t len = (size_t)(e - start); /* with the terminator */
    const char* found = find_include(a, start, len, buf);
    if (found) {
        start = found;
        len = strlen(found) + 1;
    } else if (a->v->counter_ids) {
        /* 2.x: open_source takes the name to the end of the line (the
         * closing quote and anything after it) */
        len = strlen(start) + 1;
    }
    uint16_t name_seg = mem_alloc_bytes(a, (uint16_t)len);
    char* name = xrealloc(NULL, len);
    memcpy(name, start, len - 1);
    name[len - 1] = 0;
    if (a->nfiles >= 0x200 && !a->v->counter_ids) /* 2.x: no limit */
        asm_fatal(a, M_TOO_MANY_INCLUDE_FILES);
    if (a->nfiles >= a->files_cap) {
        a->files_cap *= 2;
        a->file_names =
            xrealloc(a->file_names, a->files_cap * sizeof *a->file_names);
        a->file_seg = xrealloc(a->file_seg, a->files_cap * sizeof *a->file_seg);
    }
    unsigned no = a->nfiles++;
    a->file_names[no] = name;
    a->file_seg[no] = name_seg;
    a->dgroup_dirty = true;
    a->src->line_no = a->line_no;
    if (open_source(a, no))
        a->src->line_seg = line_seg;
    else
        heap_free(&a->heap, line_seg, 1); /* pop_line_src, pop_include */
}
