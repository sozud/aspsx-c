/*
 * Decimal floating point literals, converted exactly as the original's own
 * parsers do (asm: flt_parse, dbl_parse and their helpers). They are not
 * correctly rounded in every case, so the host's strtod cannot be used.
 */
#include <stdlib.h>
#include <string.h>

#include "aspsx.h"

/* Mantissas and binary exponents of 10^0 .. 10^13 (asm: D_84A8, D_84E0). */
static const uint32_t pow10_mant[14] = {
    0x80000000, 0xA0000000, 0xC8000000, 0xFA000000, 0x9C400000,
    0xC3500000, 0xF4240000, 0x98968000, 0xBEBC2000, 0xEE6B2800,
    0x9502F900, 0xBA43B740, 0xE8D4A510, 0x9184E72A,
};
static const int16_t pow10_exp[14] = {
    0, 3, 6, 9, 13, 16, 19, 23, 26, 29, 33, 36, 39, 43,
};
/* Larger powers: 10^13, 10^27, 10^40 (asm: D_84FC, D_8508), the first power
 * each covers (asm: D_850E) and the limits (asm: D_8510). */
static const uint32_t big_mant[3] = {0x9184E72A, 0xCECB8F28, 0xEB194F8E};
static const int16_t big_exp[3] = {43, 89, 132};
static const int16_t big_from[3] = {14, 28, 41};
static const int16_t big_limit[3] = {28, 41, 54};

/* asm: flt_mul: 32 x 32 -> 64 */
static uint64_t mul32x32(uint32_t a, uint32_t b) { return (uint64_t)a * b; }

/* asm: flt_normalise: returns the shift count. Never called with zero (the
 * original's zero case, returning 64, is unreachable). */
static int normalise64(uint64_t* v) {
    int n = 0;

    while (!(*v >> 63)) {
        *v <<= 1;
        n++;
    }
    return n;
}

/* asm: flt_div: 64-bit dividend / (32-bit divisor << 32), 33 steps of
 * shift and subtract; returns the low 32 bits of the quotient. */
static uint32_t div64x32(uint64_t n, uint32_t d, uint32_t* rem) {
    uint64_t v = (uint64_t)d << 32;
    uint32_t q = 0;

    for (int i = 0; i < 33; i++) {
        q <<= 1;
        if (n >= v) {
            n -= v;
            q++;
        }
        v >>= 1;
    }
    *rem = (uint32_t)n;
    return q;
}

/* asm: flt_scale10. `low`: the bits below the mantissa; persists between
 * calls because an exponent beyond the tables reuses the previous value
 * (reproduced). */
static void scale10(int16_t* exp, uint32_t* mant, int16_t dexp, uint32_t* low) {
    int n = dexp < 0 ? -dexp : dexp;
    int16_t pexp;   /* binary exponent of the power (asm: D_8558) */
    uint32_t pmant; /* its mantissa (asm: D_855A) */

    if (n <= 13) {
        pexp = pow10_exp[n];
        pmant = pow10_mant[n];
    } else if (n == 27) {
        pexp = 89;
        pmant = 0xCECB8F28;
    } else {
        int k = 0;
        while (k < 3 && n >= big_limit[k])
            k++;
        if (k == 3) {
            pexp = -1; /* beyond the tables */
            pmant = 0;
        } else {
            int m = n - big_from[k] + 1;
            uint64_t p = mul32x32(pow10_mant[m], big_mant[k]);
            int s = normalise64(&p);
            *low = (uint32_t)p;
            pmant = (uint32_t)(p >> 32);
            pexp = (int16_t)(pow10_exp[m] + big_exp[k] + 1 - s);
        }
    }

    if (pexp < 0) {
        *exp = dexp < 0 ? -255 : 255;
        *mant = 0x80000000;
    } else if (dexp < 0) {
        uint32_t rem;
        *exp = (int16_t)(*exp - pexp);
        *mant = div64x32((uint64_t)(*mant >> 1) << 32, pmant, &rem);
        /* round on the remainder against half the divisor */
        *low = rem < (pmant >> 1) ? 0 : 0x80000000;
    } else {
        *exp = (int16_t)(*exp + pexp + 1);
        uint64_t p = mul32x32(*mant, pmant);
        *mant = (uint32_t)(p >> 32);
        *low = (uint32_t)p;
    }

    uint64_t v = (uint64_t)*mant << 32 | *low;
    int s = normalise64(&v);
    *mant = (uint32_t)(v >> 32);
    *low = (uint32_t)v;
    *exp = (int16_t)(*exp - s);
    if (*low & 0x80000000) {
        if (++*mant == 0) {
            ++*exp;
            *mant = 0x80000000;
        }
    }
}

static bool digit(int c, unsigned* v) {
    if (c < '0' || c > '9')
        return false;
    *v = (unsigned)(c - '0');
    return true;
}

/* asm: flt_parse (1.05 5711). `c`: first character; `*p` is advanced past
 * the character that ends the literal. false: exponent without digits. */
bool flt_parse(int c, const char** p, struct flt_state* st, uint32_t* bits) {
    bool neg = false, after_point = false, ok;
    uint32_t mant = 0, sticky = 0;
    bool full = false; /* asm: D_8564 (mantissa no longer grows) */
    int16_t dexp = 0;
    unsigned d;

    if (c == '+' || c == '-') {
        neg = c == '-';
        c = (uint8_t) * (*p)++;
    }
    ok = digit(c, &d);
    if (c == '.')
        goto point;
    for (;;) {
        while (ok) {
            if (after_point)
                dexp--;
            if (full) {
                sticky |= d;
                dexp++;
            } else {
                uint64_t m = mul32x32(mant, 10) + d;
                if (m >> 32) {
                    full = true;
                    sticky |= d;
                    dexp++;
                } else {
                    mant = (uint32_t)m;
                }
            }
            c = (uint8_t) * (*p)++;
            ok = digit(c, &d);
        }
        if (after_point || c != '.')
            break;
    point:
        c = (uint8_t) * (*p)++;
        ok = digit(c, &d);
        after_point = true;
    }

    if (c == 'e' || c == 'E') {
        bool eneg = false;
        int16_t e = 0;
        c = (uint8_t) * (*p)++;
        if (c == '+' || c == '-') {
            eneg = c == '-';
            c = (uint8_t) * (*p)++;
        }
        if (!digit(c, &d))
            return false;
        do {
            if (e < 1000)
                e = (int16_t)(e * 10 + d);
            c = (uint8_t) * (*p)++;
        } while (digit(c, &d));
        dexp = (int16_t)(eneg ? dexp - e : dexp + e);
    }

    uint32_t out = 0;
    if (mant != 0) {
        uint64_t v = (uint64_t)mant << 32;
        int s = normalise64(&v);
        uint32_t nm = (uint32_t)(v >> 32);
        int16_t exp = (int16_t)(31 - s);

        if (dexp != 0)
            scale10(&exp, &nm, dexp, &st->low);
        exp = (int16_t)(exp + 127);
        if (exp >= 255) {
            out = 0x7F800000;
        } else {
            if (exp <= 0) {
                /* denormal: shift right, the bits shifted out are sticky */
                unsigned n = (unsigned)(1 - exp);
                uint64_t w = (uint64_t)nm << 32;
                w = n >= 64 ? 0 : w >> n;
                sticky |= (uint32_t)w;
                nm = (uint32_t)(w >> 32);
                exp = 0;
            }
            if (sticky)
                nm |= 1;
            /* drop the implicit bit, then exponent and 23 mantissa bits */
            uint64_t w = (uint64_t)(uint16_t)exp << 32 | (uint32_t)(nm << 1);
            out = (uint32_t)(w >> 9);
            if ((nm & 0x80) && (nm & 0x17F))
                out++;
        }
    }
    if (neg)
        out |= 0x80000000;
    *bits = out;
    return true;
}

/* double precision */

/* 10^0 .. 10^27 (asm: D_8588, D_8668) */
static const uint64_t dpow10_mant[28] = {
    0x8000000000000000, 0xA000000000000000, 0xC800000000000000,
    0xFA00000000000000, 0x9C40000000000000, 0xC350000000000000,
    0xF424000000000000, 0x9896800000000000, 0xBEBC200000000000,
    0xEE6B280000000000, 0x9502F90000000000, 0xBA43B74000000000,
    0xE8D4A51000000000, 0x9184E72A00000000, 0xB5E620F480000000,
    0xE35FA931A0000000, 0x8E1BC9BF04000000, 0xB1A2BC2EC5000000,
    0xDE0B6B3A76400000, 0x8AC7230489E80000, 0xAD78EBC5AC620000,
    0xD8D726B7177A8000, 0x878678326EAC9000, 0xA968163F0A57B400,
    0xD3C21BCECCEDA100, 0x84595161401484A0, 0xA56FA5B99019A5C8,
    0xCECB8F27F4200F3A,
};
static const int16_t dpow10_exp[28] = {
    0,  3,  6,  9,  13, 16, 19, 23, 26, 29, 33, 36, 39, 43,
    46, 49, 53, 56, 59, 63, 66, 69, 73, 76, 79, 83, 86, 89,
};
/* 10^27, 10^55, ... 10^298 (asm: D_86A0, D_86F8, D_870E, D_8710) */
static const uint64_t dbig_mant[11] = {
    0xCECB8F27F4200F3A, 0xD0CF4B50CFE20766, 0xA8ACD7C0222311BD,
    0x884134FE908658B2, 0xDC21A1171D42645D, 0xB1D219647AE6B31C,
    0x8FA475791A569D11, 0xE8111C87C5C1BA9A, 0xBB764C4CA7A44410,
    0x976E41088617CA02, 0xF4A642E14C6262C9,
};
static const int16_t dbig_exp[11] = {
    89, 182, 272, 362, 451, 541, 631, 720, 810, 900, 989};
static const int16_t dbig_from[11] = {
    28, 56, 83, 110, 137, 164, 191, 218, 245, 272, 299};
static const int16_t dbig_limit[11] = {
    56, 83, 110, 137, 164, 191, 218, 245, 272, 299, 326};

struct u128 {
    uint64_t hi, lo;
};

/* asm: dbl_mul: exact 64 x 64 -> 128 */
static struct u128 mul64x64(uint64_t a, uint64_t b) {
    uint64_t al = (uint32_t)a, ah = a >> 32, bl = (uint32_t)b, bh = b >> 32;
    uint64_t ll = al * bl, lh = al * bh, hl = ah * bl, hh = ah * bh;
    uint64_t mid = (ll >> 32) + (uint32_t)lh + (uint32_t)hl;
    struct u128 r;

    r.lo = (mid << 32) | (uint32_t)ll;
    r.hi = hh + (lh >> 32) + (hl >> 32) + (mid >> 32);
    return r;
}

/* asm: dbl_normalise: shift count. Never called with zero (as
 * normalise64). */
static int normalise128(struct u128* v) {
    int n = 0;

    while (!(v->hi >> 63)) {
        v->hi = v->hi << 1 | v->lo >> 63;
        v->lo <<= 1;
        n++;
    }
    return n;
}

/* asm: dbl_div: 128-bit dividend / (64-bit divisor << 64), 65 steps;
 * returns the low 64 bits of the quotient, *rem = low 64 bits left. */
static uint64_t div128x64(struct u128 n, uint64_t d, uint64_t* rem) {
    struct u128 v = {d, 0};
    uint64_t q = 0;

    for (int i = 0; i < 65; i++) {
        q <<= 1;
        if (n.hi > v.hi || (n.hi == v.hi && n.lo >= v.lo)) {
            uint64_t borrow = n.lo < v.lo;
            n.lo -= v.lo;
            n.hi -= v.hi + borrow;
            q++;
        }
        v.lo = v.lo >> 1 | v.hi << 63;
        v.hi >>= 1;
    }
    *rem = n.lo;
    return q;
}

/* asm: dbl_scale10 (see scale10; `low` likewise persists between calls) */
static void dscale10(
    int16_t* exp, uint64_t* mant, int16_t dexp, uint64_t* low) {
    int n = dexp < 0 ? -dexp : dexp;
    int16_t pexp;
    uint64_t pmant;

    if (n <= 27) {
        pexp = dpow10_exp[n];
        pmant = dpow10_mant[n];
    } else if (n == 55) {
        pexp = 182;
        pmant = 0xD0CF4B50CFE20758; /* differs from the table's 10^55 */
    } else {
        int k = 0;
        while (k < 11 && n >= dbig_limit[k])
            k++;
        if (k == 11) {
            pexp = -1;
            pmant = 0;
        } else {
            int m = n - dbig_from[k] + 1;
            struct u128 p = mul64x64(dpow10_mant[m], dbig_mant[k]);
            int s = normalise128(&p);
            *low = p.lo;
            pmant = p.hi;
            pexp = (int16_t)(dpow10_exp[m] + dbig_exp[k] + 1 - s);
        }
    }

    if (pexp < 0) {
        *exp = dexp < 0 ? -0x7FF : 0x7FF;
        *mant = 0x8000000000000000;
    } else if (dexp < 0) {
        uint64_t rem;
        struct u128 num = {*mant >> 1, 0};
        *exp = (int16_t)(*exp - pexp);
        *mant = div128x64(num, pmant, &rem);
        *low = rem < (pmant >> 1) ? 0 : 0x8000000000000000;
    } else {
        struct u128 p = mul64x64(*mant, pmant);
        *exp = (int16_t)(*exp + pexp + 1);
        *mant = p.hi;
        *low = p.lo;
    }

    struct u128 v = {*mant, *low};
    int s = normalise128(&v);
    *mant = v.hi;
    *low = v.lo;
    *exp = (int16_t)(*exp - s);
    if (*low & 0x8000000000000000) {
        if (++*mant == 0) {
            ++*exp;
            *mant = 0x8000000000000000;
        }
    }
}

/* asm: dbl_parse (1.05 608A) */
bool dbl_parse(int c, const char** p, struct flt_state* st, uint64_t* bits) {
    bool neg = false, after_point = false, ok;
    uint64_t mant = 0, sticky = 0;
    bool full = false;
    int16_t dexp = 0;
    unsigned d;

    if (c == '+' || c == '-') {
        neg = c == '-';
        c = (uint8_t) * (*p)++;
    }
    ok = digit(c, &d);
    if (c == '.')
        goto point;
    for (;;) {
        while (ok) {
            if (after_point)
                dexp--;
            if (full) {
                sticky |= d;
                dexp++;
            } else {
                struct u128 m = mul64x64(mant, 10);
                st->dprod = m.lo;
                if (m.hi == 0) {
                    st->dprod += d;
                    if (st->dprod < d)
                        m.hi = 1; /* the carry out of adding the digit */
                }
                if (m.hi) {
                    full = true;
                    sticky |= d;
                    dexp++;
                } else {
                    mant = st->dprod;
                }
            }
            c = (uint8_t) * (*p)++;
            ok = digit(c, &d);
        }
        if (after_point || c != '.')
            break;
    point:
        c = (uint8_t) * (*p)++;
        ok = digit(c, &d);
        after_point = true;
    }

    if (c == 'e' || c == 'E') {
        /* The original keeps the exponent's sign in the low word of the
         * product of the last mantissa step and tests all of it: a positive
         * exponent counts as negative when bits 32..63 of that product are
         * set (reproduced). */
        bool eneg = (st->dprod >> 32) != 0;
        int16_t e = 0;
        c = (uint8_t) * (*p)++;
        if (c == '+' || c == '-') {
            if (c == '-')
                eneg = true;
            c = (uint8_t) * (*p)++;
        }
        if (!digit(c, &d))
            return false;
        do {
            if (e < 1000)
                e = (int16_t)(e * 10 + d);
            c = (uint8_t) * (*p)++;
        } while (digit(c, &d));
        dexp = (int16_t)(eneg ? dexp - e : dexp + e);
    }

    uint64_t out = 0;
    if (mant != 0) {
        struct u128 v = {mant, 0};
        int s = normalise128(&v);
        uint64_t nm = v.hi;
        int16_t exp = (int16_t)(63 - s);

        if (dexp != 0)
            dscale10(&exp, &nm, dexp, &st->dlow);
        exp = (int16_t)(exp + 0x3FF);
        if (exp >= 0x7FF) {
            out = 0x7FF0000000000000;
        } else {
            if (exp <= 0) {
                unsigned n = (unsigned)(1 - exp);
                struct u128 w = {0, 0};
                /* Through the power tables the smallest value is 1e-325
                 * (a shift below 64); anything smaller took the out-of-range
                 * path, whose exponent shifts everything out. */
                if (n < 64) {
                    w.lo = nm << (64 - n);
                    w.hi = nm >> n;
                }
                sticky |= w.lo;
                nm = w.hi;
                exp = 0;
            }
            if (sticky)
                nm |= 1;
            /* exponent and 52 mantissa bits: (exp : nm << 1) >> 12 */
            uint64_t m2 = nm << 1;
            out = (uint64_t)(uint16_t)exp << 52 | m2 >> 12;
            if ((nm & 0x400) && (nm & 0xBFF))
                out++;
        }
    }
    if (neg)
        out |= 0x8000000000000000;
    *bits = out;
    return true;
}

/* asm: float_text, parse_float / parse_double (2.21 7200): 2.x uses the C
 * library's strtod, then narrows to single for .float / li.s. */

void libc_float(int c, const char** p, bool dbl, bool v234, uint64_t* bits) {
    const char *s = *p - 1, *e = s;
    char text[LINE_MAX];

    (void)c;
    if (*e == '+' || *e == '-')
        e++;
    while (*e >= '0' && *e <= '9')
        e++;
    if (*e == '.')
        for (e++; *e >= '0' && *e <= '9'; e++)
            ;
    if (*e == 'e' || *e == 'E') {
        e++;
        if (*e == '+' || *e == '-')
            e++;
        while (*e >= '0' && *e <= '9')
            e++;
    }
    size_t n =
        (size_t)(e - s) < sizeof text - 1 ? (size_t)(e - s) : sizeof text - 1;
    memcpy(text, s, n);
    text[n] = 0;
    uint64_t db = watcom_strtod(text, v234);
    if (dbl) {
        *bits = db;
    } else {
        *bits = watcom_dtof(db);
    }
    *p = e + 1;
}
