/* Console output, errors and warnings. */
#include <stdlib.h>

#include "aspsx.h"

/* asm: print_char (DOS function 2: standard output) */
void print_char(struct aspsx* a, int c) {
    if (c == '\n' && a->v->text_mode_out) /* 2.56: Win32 text mode */
        putchar('\r');
    putchar(c);
}

static void print_raw(struct aspsx* a, const char* s) {
    for (; *s; s++)
        print_char(a, *s);
}

/* asm: print_str: message text. (A 0FFh byte made the original wait for a
 * key press; none of its strings has one.) */
void print_str(struct aspsx* a, const char* s) {
    for (; *s; s++)
        if (!(a->v->lf_messages && s[0] == '\r' && s[1] == '\n'))
            print_char(a, *s);
}

/* asm: print_crlf (2.77: print_newline) */
void print_crlf(struct aspsx* a) {
    if (!a->v->lf_messages)
        print_char(a, '\r');
    print_char(a, '\n');
}

/* asm: print_int (fmt_int): the values printed (counts, character codes,
 * tenths of seconds) are below 8000h, so its sign never shows */
void print_int(struct aspsx* a, uint16_t v) {
    char buf[16];

    buf[fmt_uint(buf, v)] = 0;
    print_str(a, buf);
}

void print_long(struct aspsx* a, uint32_t v) {
    char buf[16];

    fmt_long(buf, v);
    print_str(a, buf);
}

/* asm: print_position: "FILE(line" (upper case), then the message prefix;
 * nothing before the source file is known (1.05 never shows "(COMMAND
 * LINE": its file number is never negative). */
static void print_position(struct aspsx* a, const char* prefix) {
    const char* name = a->file_names[a->file_no];
    if (!name)
        return;
    for (; *name; name++)
        print_char(a, *name >= 'a' && *name <= 'z' ? *name - 32 : *name);
    print_char(a, '(');
    print_long(a, a->line_no);
    print_str(a, prefix);
}

/* asm: report_error, report_msg (1.05 0B22, 0B24) */
void report_msg(struct aspsx* a, const char* msg, bool warning) {
    const struct msg_arg* arg = a->err_arg;

    a->error_count++;
    if (warning) {
        if (a->exit_code < 2)
            a->exit_code = 2;
    } else if (a->exit_code < 3) {
        a->exit_code = 3;
    }
    print_position(a, warning ? M_WARNING : M_ERROR);
    for (const char* p = msg; *p; p++) {
        if (*p != '%') {
            print_char(a, *p);
            continue;
        }
        /* the original also has %h (hex) and %f (file name); no message
         * uses them */
        switch (*++p) {
        case 'd':
            print_int(a, (uint16_t)arg++->v);
            break;
        case 'c':
            print_char(a, (uint8_t)arg++->v);
            break;
        case 'l':
            print_long(a, arg++->v);
            break;
        case 's':
            print_raw(a, arg++->s);
            break;
        default: { /* 'n': a symbol name */
            const struct symbol* s = arg++->sym;
            for (unsigned k = 0; k < s->len8; k++)
                print_char(a, s->name[k]);
            break;
        }
        }
    }
    print_crlf(a);
    if (!a->banner) { /* (the original also skips it after a write error) */
        print_raw(a, a->line_buf);
        print_crlf(a);
    }
}

void report_error(struct aspsx* a, const char* msg) {
    report_msg(a, msg, false);
}

/* asm: warn (counted apart from the errors) */
void warn(struct aspsx* a, const char* msg, uint32_t value) {
    if (!a->warn)
        return;
    a->err_arg[0].v = value;
    report_msg(a, msg, true);
    a->error_count--;
    a->warn_count++;
}

/* asm: asm_error (resumes after the statement) */

_Noreturn void asm_error(struct aspsx* a, const char* msg) {
    report_error(a, msg);
    longjmp(a->err_resume, 1);
}
