/* 32-bit arithmetic exactly as the original computes it. */
#include "aspsx.h"

/* asm: udiv32 (1.05 5146). A 32-step shift-and-subtract division whose
 * remainder register is only 32 bits wide: for a divisor of 2^31 or more the
 * bit shifted out of the remainder is lost, which gives wrong quotients
 * (reproduced). Division by zero gives FFFFFFFFh, remainder = dividend. */
uint32_t udiv32(uint32_t n, uint32_t d, uint32_t* rem) {
    uint32_t q = n, r = 0;

    for (int i = 0; i < 32; i++) {
        r = r << 1 | q >> 31; /* rcl into the remainder (top bit lost) */
        q <<= 1;
        if (r >= d) {
            r -= d;
            q |= 1;
        }
    }
    *rem = r;
    return q;
}

/* asm: sdiv32, sdiv32_acc (1.05 50E2, 510E). The magnitudes are divided; the
 * quotient is negated for each negative operand, the remainder is that of the
 * magnitudes (never negative). */
uint32_t sdiv32(uint32_t n, uint32_t d, uint32_t* rem) {
    bool neg = false;

    if (n & 0x80000000u) {
        n = -n;
        neg = !neg;
    }
    if (d & 0x80000000u) {
        d = -d;
        neg = !neg;
    }
    uint32_t q = udiv32(n, d, rem);
    return neg ? -q : q;
}
