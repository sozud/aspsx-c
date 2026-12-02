/* Numbers in messages. (The original's hex formatters, fmt_hex_digits and
 * fmt_hex32_digits, serve only its status display, which 1.05 never shows.) */
#include "aspsx.h"

/* asm: udiv10 (1.05 508D). Values below 64K use the 16-bit divide; larger
 * ones go through the *signed* sdiv32, so values with the top bit set come
 * out as the quotient / remainder of their magnitude (reproduced). */
static uint32_t div10(uint32_t v, unsigned* digit) {
    uint32_t r;

    if (v < 0x10000) {
        *digit = v % 10;
        return v / 10;
    }
    uint32_t q = sdiv32(v, 10, &r);
    *digit = r;
    return q;
}

/* asm: fmt_ulong, fmt_ulong_rec (1.05 6A50, 6A59) */
size_t fmt_ulong(char* out, uint32_t v) {
    unsigned digit;
    uint32_t q;
    size_t n = 0;

    if (v == 0) {
        out[0] = '0';
        return 1;
    }
    q = div10(v, &digit);
    if (q != 0)
        n = fmt_ulong(out, q);
    out[n++] = (char)('0' + digit);
    return n;
}

/* asm: fmt_long (1.05 6A3D): NUL-terminated */
void fmt_long(char* out, uint32_t v) {
    if (v & 0x80000000u) {
        *out++ = '-';
        v = -v;
    }
    out[fmt_ulong(out, v)] = 0;
}

/* asm: fmt_uint, fmt_uint_rec (1.05 6A1E, 6A25) */
size_t fmt_uint(char* out, uint16_t v) {
    size_t n = 0;

    if (v >= 10)
        n = fmt_uint(out, (uint16_t)(v / 10));
    out[n++] = (char)('0' + v % 10);
    return n;
}
