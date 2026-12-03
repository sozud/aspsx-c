/*
 * Unit driver: reads "<function> <arguments>" lines, calls the C function,
 * prints its results. tools/aspsx-c/unittest.py feeds it the inputs recorded
 * from the original routines and compares the output (tests/aspsx-c/specs.py
 * defines both sides).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../aspsx-c/aspsx.h"

static size_t unhex(const char *s, char *out, size_t max)
{
    size_t n = 0;

    if (strcmp(s, "-") == 0)
        return 0;
    while (s[0] && s[1] && n + 1 < max) {
        unsigned v;
        sscanf(s, "%2x", &v);
        out[n++] = (char)v;
        s += 2;
    }
    out[n] = 0;
    return n;
}

/* The routines under test never stop the program; the real asm_fatal is in
 * main.c, which the driver replaces. */
_Noreturn void asm_fatal(struct aspsx *a, const char *msg)
{
    (void)a;
    fprintf(stderr, "fatal: %s\n", msg);
    abort();
}

int main(void)
{
    char line[4096], fn[64], a1[2048], a2[2048];
    char buf[1024];

    while (fgets(line, sizeof line, stdin)) {
        a1[0] = a2[0] = 0;
        if (sscanf(line, "%63s %2047s %2047s", fn, a1, a2) < 1)
            continue;
        if (strcmp(fn, "sym_hash") == 0) {
            size_t len;
            unhex(a1, buf, sizeof buf);
            unsigned h = sym_hash(buf, &len);
            printf("%u %zu\n", h, len);
        } else if (strcmp(fn, "escape_char") == 0) {
            unhex(a2, buf, sizeof buf);
            const char *p = buf;
            unsigned v = escape_char(atoi(a1), &p, false);
            printf("%u %td\n", v, p - buf);
        } else if (strcmp(fn, "parse_decimal") == 0) {
            unhex(a2, buf, sizeof buf);
            const char *p = buf;
            unsigned long v = parse_decimal(atoi(a1), &p);
            printf("%lu %td\n", v, p - buf);
        } else if (strncmp(fn, "fmt_", 4) == 0) {
            unsigned long v = strtoul(a1, NULL, 10);
            size_t n = 0;
            if (strcmp(fn, "fmt_ulong") == 0)
                n = fmt_ulong(buf, (uint32_t)v);
            else if (strcmp(fn, "fmt_uint") == 0)
                n = fmt_uint(buf, (uint16_t)v);
            else if (strcmp(fn, "fmt_long") == 0) {
                fmt_long(buf, (uint32_t)v);
                n = strlen(buf);
            }
            printf("%.*s\n", (int)n, buf);
        } else if (strcmp(fn, "udiv32") == 0 || strcmp(fn, "sdiv32") == 0) {
            uint32_t r, n = (uint32_t)strtoul(a1, NULL, 10);
            uint32_t d = (uint32_t)strtoul(a2, NULL, 10);
            uint32_t q = fn[0] == 'u' ? udiv32(n, d, &r) : sdiv32(n, d, &r);
            printf("%lu %lu\n", (unsigned long)q, (unsigned long)r);
        } else if (strcmp(fn, "flt_parse") == 0) {
            char a3[2048] = "";
            sscanf(line, "%*s %*s %*s %2047s", a3);
            unhex(a3, buf, sizeof buf);
            struct flt_state st = { .low = (uint32_t)strtoul(a2, NULL, 10) };
            const char *p = buf;
            uint32_t bits;
            if (flt_parse(atoi(a1), &p, &st, &bits))
                printf("%08lX %td\n", (unsigned long)bits, p - buf);
            else
                printf("error\n");
        } else if (strcmp(fn, "dbl_parse") == 0) {
            char a3[64] = "", a4[2048] = "";
            sscanf(line, "%*s %*s %*s %63s %2047s", a3, a4);
            unhex(a4, buf, sizeof buf);
            struct flt_state st = { .dlow = strtoull(a2, NULL, 10), .dprod = strtoull(a3, NULL, 10) };
            const char *p = buf;
            uint64_t bits;
            if (dbl_parse(atoi(a1), &p, &st, &bits))
                printf("%016llX %td\n", (unsigned long long)bits, p - buf);
            else
                printf("error\n");
        } else {
            printf("? unknown function %s\n", fn);
        }
        fflush(stdout);
    }
    return 0;
}
