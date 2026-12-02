/*
 * Decimal literals in the 2.x versions: the Watcom C library's strtod
 * (2.21 rt_strtod, 2.34 / 2.56 strtod_) with the helpers it calls
 * (rt_dscale, rt_dnormalise, rt_dpow10). The run-time multiplies and
 * divides on the x87 with 53-bit precision control: each operation rounds
 * to a 53-bit mantissa (to nearest, ties to even) with the x87's wide
 * exponent range, then is stored as a double (rounded again if denormal).
 * Emulated here in integer arithmetic.
 */
#include <stdbool.h>
#include <stdint.h>

#include "aspsx.h"

struct xf { /* a finite value: (-1)^neg * m * 2^e */
    bool neg;
    uint64_t m; /* 0, or 53 significant bits (2^52 <= m < 2^53) */
    int e;
};

enum { DBL_EXP_BIAS = 1023 };

static struct xf unpack(uint64_t b) {
    struct xf x = {.neg = b >> 63};
    int ef = (int)(b >> 52 & 0x7FF);
    uint64_t f = b & ((1ull << 52) - 1);
    if (ef == 0) { /* zero or denormal */
        x.m = f;
        x.e = 1 - DBL_EXP_BIAS - 52;
        while (x.m && x.m < (1ull << 52)) {
            x.m <<= 1;
            x.e--;
        }
        return x;
    }
    x.m = f | 1ull << 52;
    x.e = ef - DBL_EXP_BIAS - 52;
    return x;
}

/* Round m (with `sticky` set if bits were lost below it) to the nearest
 * multiple of 2^drop, ties to even; returns m >> drop. */
static uint64_t round_shift(
    uint64_t m, int drop, bool sticky, bool* carry_sticky) {
    if (drop <= 0)
        return m;
    if (drop > 63) {
        *carry_sticky = m != 0 || sticky;
        return 0;
    }
    uint64_t keep = m >> drop, rest = m & ((1ull << drop) - 1),
             half = 1ull << (drop - 1);
    if (rest > half || (rest == half && (sticky || (keep & 1))))
        keep++;
    *carry_sticky = rest != 0 || sticky;
    return keep;
}

/* Store a 53-bit-rounded value as a double: overflow to infinity, small
 * values to a denormal (a second rounding) or zero. */
static uint64_t pack(struct xf x) {
    uint64_t sign = (uint64_t)x.neg << 63;
    if (x.m == 0)
        return sign;
    int ef = x.e + 52 + DBL_EXP_BIAS;
    if (ef >= 0x7FF)
        return sign | 0x7FF0000000000000ull;
    if (ef >= 1)
        return sign | (uint64_t)ef << 52 | (x.m & ((1ull << 52) - 1));
    bool st;
    uint64_t m = round_shift(x.m, 1 - ef, false, &st);
    return sign | m; /* a carry into bit 52 gives the smallest normal */
}

/* The x87 at 53-bit precision: round the exact mantissa hi:lo, scaled by
 * 2^e, to 53 bits. */

static struct xf round53(
    bool neg, uint64_t hi, uint64_t lo, int e, bool sticky) {
    struct xf r = {.neg = neg};
    int n = 0; /* significant bits in hi:lo */
    if (hi) {
        for (uint64_t t = hi; t; t >>= 1)
            n++;
        n += 64;
    } else {
        for (uint64_t t = lo; t; t >>= 1)
            n++;
    }
    if (n == 0)
        return r;
    int drop = n - 53;
    if (drop <= 0) {
        r.m = lo << -drop;
        r.e = e + drop;
        return r;
    }
    /* bring hi:lo down to 64 bits with a sticky bit, then round */
    uint64_t m;
    if (n > 64) {
        int s = n - 64;
        bool lost = (lo & ((1ull << s) - 1)) != 0;
        m = hi << (64 - s) | lo >> s;
        sticky = sticky || lost;
        e += s;
        drop -= s;
    } else {
        m = lo;
    }
    bool st;
    m = round_shift(m, drop, sticky, &st);
    e += drop;
    if (m >> 53) {
        m >>= 1;
        e++;
    }
    r.m = m;
    r.e = e;
    return r;
}

static uint64_t mul_d(uint64_t a, uint64_t b) {
    struct xf x = unpack(a), y = unpack(b);
    if (x.m == 0 || y.m == 0)
        return (uint64_t)(x.neg ^ y.neg) << 63;
    uint64_t xl = x.m & 0xFFFFFFFF, xh = x.m >> 32, yl = y.m & 0xFFFFFFFF,
             yh = y.m >> 32;
    uint64_t ll = xl * yl, lh = xl * yh, hl = xh * yl, hh = xh * yh;
    uint64_t mid = (ll >> 32) + (lh & 0xFFFFFFFF) + (hl & 0xFFFFFFFF);
    uint64_t lo = (ll & 0xFFFFFFFF) | mid << 32;
    uint64_t hi = hh + (lh >> 32) + (hl >> 32) + (mid >> 32);
    return pack(round53(x.neg ^ y.neg, hi, lo, x.e + y.e, false));
}

static uint64_t div_d(uint64_t a, uint64_t b) {
    struct xf x = unpack(a), y = unpack(b);
    if (x.m == 0)
        return (uint64_t)(x.neg ^ y.neg) << 63;
    /* 64 quotient bits by long division, then the remainder as sticky */
    uint64_t q = 0, r = x.m;
    int e = x.e - y.e;
    while (r < y.m) {
        r <<= 1;
        e--;
    }
    for (int i = 0; i < 64; i++) {
        q <<= 1;
        if (r >= y.m) {
            r -= y.m;
            q |= 1;
        }
        r <<= 1;
    }
    return pack(round53(x.neg ^ y.neg, 0, q, e - 63, r != 0));
}

/* Powers of ten the run-time scales with (asm: D_0A528), largest first */
static const struct {
    int exp;
    uint64_t value;
} pow10_steps[] = {
    {216, 0x6CC734E940C6F9C6ull}, {108, 0x565B403DCC834E12ull},
    {54, 0x4B24E1878814C9CEull},  {27, 0x4589D971E4FE8402ull},
    {14, 0x42D6BCC41E900000ull},  {8, 0x4197D78400000000ull},
    {4, 0x40C3880000000000ull},   {1, 0x4024000000000000ull},
};

/* asm: rt_dpow10: x * 10^n. The factor 10^|n| is built by multiplying
 * the steps above (greedily, largest first); x is then multiplied or
 * divided by it. (The disassembly's names rt_dmul / rt_ddiv are the other
 * way round: rt_dmul divides.) */
static uint64_t dpow10(uint64_t x, int n) {
    if (x == 0x7FF0000000000000ull)
        x = 0x7FEFFFFFFFFFFFFFull;
    else if (x == 0xFFF0000000000000ull)
        x = 0xFFEFFFFFFFFFFFFFull;
    int left = n < 0 ? -n : n;
    if (left > 308) {
        x = n < 0 ? div_d(x, pow10_steps[0].value)
                  : mul_d(x, pow10_steps[0].value);
        left -= 216;
    }
    uint64_t f = 0x3FF0000000000000ull; /* 1.0 */
    for (size_t i = 0;;) {
        if (left >= pow10_steps[i].exp) {
            f = mul_d(f, pow10_steps[i].value);
            left -= pow10_steps[i].exp;
        }
        if (left == 0)
            break;
        if (pow10_steps[i].exp != 1)
            i++;
    }
    return n < 0 ? div_d(x, f) : mul_d(x, f);
}

/* asm: rt_dscale + rt_dnormalise: up to 17 decimal digits to a double. A
 * mantissa wider than 53 bits is shifted down with the last bit out added
 * (halves round up), and the carry out of the top is masked away as in
 * the original. */
static uint64_t dscale(const char* digits) {
    uint64_t m = 0;
    for (; *digits; digits++)
        m = m * 10 + (uint64_t)(*digits & 0x0F);
    if (m == 0)
        return 0;
    uint32_t hi = (uint32_t)(m >> 32), lo = (uint32_t)m;
    uint32_t ex = 0x43300000;
    if (!(hi & 0xFFF00000)) {
        while (!(hi & 0xFFF00000)) {
            ex -= 0x100000;
            hi = hi << 1 | lo >> 31;
            lo <<= 1;
        }
    } else if (hi & 0xFFE00000) {
        uint32_t out = 0;
        while (hi & 0xFFE00000) {
            ex += 0x100000;
            out = out >> 1 | lo << 31;
            lo = lo >> 1 | hi << 31;
            hi >>= 1;
        }
        uint64_t v = ((uint64_t)hi << 32 | lo) + (out >> 31);
        hi = (uint32_t)(v >> 32);
        lo = (uint32_t)v;
    }
    hi = (hi & 0xFFFFF) | ex;
    return (uint64_t)hi << 32 | lo;
}

/* asm: rt_strtod (2.21), strtod_ (2.34, 2.56): the text at `s` (already cut
 * at the end of the literal) to a double. `v234`: the later library
 * (underflow below 1e-308, negating needs a non-zero value in either word). */
uint64_t watcom_strtod(const char* s, bool v234) {
    char digits[18];
    int nd = 0, frac = 0, exp = 0;
    bool neg = false, dot = false, any = false, nonzero = false;

    while (*s == ' ' || (*s >= 9 && *s <= 13))
        s++;
    if (*s == '+' || *s == '-')
        neg = *s++ == '-';
    for (;; s++) {
        if (*s == '.' && !dot) {
            dot = true;
            continue;
        }
        if (*s < '0' || *s > '9')
            break;
        if (dot)
            frac++;
        if (*s != '0')
            nonzero = true;
        if (nonzero) {
            if (nd < 17)
                digits[nd] = *s;
            nd++;
        }
        any = true;
    }
    if (any &&
        (*s == 'e' || *s == 'E' || (!v234 && (*s == 'd' || *s == 'D')))) {
        const char* p = s + 1;
        bool eneg = false;
        if (*p == '+' || *p == '-')
            eneg = *p++ == '-';
        for (; *p >= '0' && *p <= '9'; p++)
            if (exp < 1000)
                exp = exp * 10 + (*p - '0');
        if (eneg)
            exp = -exp;
    }
    int ten = exp - frac;
    if (nd > 17) {
        ten += nd - 17;
        nd = 17;
    }
    while (nd > 0 && digits[nd - 1] == '0') {
        nd--;
        ten++;
    }
    if (nd == 0)
        return 0;
    digits[nd] = 0;
    uint64_t x = dscale(digits);
    /* the range checks: 2.21 on the exponent of the last digit kept,
     * 2.34 on that of the first */
    int lead = v234 ? ten + nd - 1 : ten;
    if (lead > 308)
        return neg ? 0xFFF0000000000000ull : 0x7FF0000000000000ull;
    if (lead < (v234 ? -308 : -325))
        return 0;
    if (ten)
        x = dpow10(x, ten);
    if (neg && (v234 ? x != 0 : (x >> 32) != 0))
        x ^= 1ull << 63;
    return x;
}

/* asm: rt_dtof (2.21), __FDFS (2.34, 2.56): double to single precision.
 * Halves round up (half an ulp is added, then the bits are cut); results
 * below the smallest normal single become +0 (the sign is lost), results
 * too large become infinity. */
uint32_t watcom_dtof(uint64_t d) {
    uint32_t hi = (uint32_t)(d >> 32), lo = (uint32_t)d;
    if (!(hi & 0x7FF00000))
        return 0;
    uint32_t sign = hi & 0x80000000;
    hi = hi << 1 | lo >> 31; /* drop the sign */
    lo <<= 1;
    uint64_t v = ((uint64_t)hi << 32 | lo) + 0x20000000;
    hi = (uint32_t)(v >> 32);
    if (hi == 0 || hi >= 0x8FE00000)
        return 0x7F800000 | sign;
    if (hi < 0x70200000)
        return 0;
    hi -= 0x70000000;
    return (hi << 2 | (uint32_t)v >> 30) | sign;
}
