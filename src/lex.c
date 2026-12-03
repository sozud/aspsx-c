/* Characters, symbol names and numbers in source text. */
#include "aspsx.h"

/* asm: char_class (1.05 DGROUP:0E5F) */
const uint8_t char_class[256] = {
    ['$'] = CC_SYM_START | CC_SYM_CHAR,
    ['.'] = CC_SYM_START | CC_SYM_CHAR,
    ['_'] = CC_SYM_START | CC_SYM_CHAR,
    ['0'] = CC_SYM_CHAR | CC_DIGIT,
    ['1'] = CC_SYM_CHAR | CC_DIGIT,
    ['2'] = CC_SYM_CHAR | CC_DIGIT,
    ['3'] = CC_SYM_CHAR | CC_DIGIT,
    ['4'] = CC_SYM_CHAR | CC_DIGIT,
    ['5'] = CC_SYM_CHAR | CC_DIGIT,
    ['6'] = CC_SYM_CHAR | CC_DIGIT,
    ['7'] = CC_SYM_CHAR | CC_DIGIT,
    ['8'] = CC_SYM_CHAR | CC_DIGIT,
    ['9'] = CC_SYM_CHAR | CC_DIGIT,
#define L(c)                                                                   \
    [c] = CC_SYM_START | CC_SYM_CHAR, [c + 32] = CC_SYM_START | CC_SYM_CHAR
    L('A'),
    L('B'),
    L('C'),
    L('D'),
    L('E'),
    L('F'),
    L('G'),
    L('H'),
    L('I'),
    L('J'),
    L('K'),
    L('L'),
    L('M'),
    L('N'),
    L('O'),
    L('P'),
    L('Q'),
    L('R'),
    L('S'),
    L('T'),
    L('U'),
    L('V'),
    L('W'),
    L('X'),
    L('Y'),
    L('Z'),
#undef L
};

/* asm: sym_hash (1.05 0CF1) */
uint8_t sym_hash(const char* name, size_t* len) {
    uint8_t sum = 0;
    size_t n = 0;

    do
        sum += (uint8_t)name[n++];
    while (is_sym_char(name[n]));
    *len = n;
    return sum;
}

/* asm: escape_char (1.05 4773, 2.21 675F) */
uint8_t escape_char(int c, const char** p, bool octal3) {
    switch (c) {
    case 'b':
        return 8;
    case 'f':
        return 12;
    case 'n':
        return 10;
    case 'r':
        return 13;
    case 't':
        return 9;
    }
    if (c < '0' || c > '9')
        return (uint8_t)c; /* \\, \", and any other character itself */
    /* Octal, but the original accepts the digits 8 and 9 too (reproduced);
     * 2.21: at most three digits, ORed */
    uint8_t v = (uint8_t)(c - '0');
    for (int n = 1; (unsigned)(**p - '0') <= 9 && (!octal3 || n < 3); n++) {
        uint8_t d = (uint8_t)(*(*p)++ - '0');
        v = octal3 ? (uint8_t)(v << 3 | d) : (uint8_t)(v * 8 + d);
    }
    return v;
}

/* asm: parse_decimal (1.05 4A68) */
uint32_t parse_decimal(int first, const char** p) {
    uint32_t v = (uint32_t)first;
    int d;

    while ((d = (uint8_t) * (*p)++ - '0') >= 0 && d <= 9)
        v = v * 10 + (uint32_t)d;
    return v;
}
