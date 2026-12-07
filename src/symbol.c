/* The symbol table. */
#include <stdlib.h>
#include <string.h>

#include "aspsx.h"

/* asm: sym_chain / sym_found: the stored length byte, then the name (a
 * name of 256 characters or more only matches one of its own length: the
 * original compares on into the memory after the shorter one) */
static bool same(const struct symbol* s, const char* name, size_t len) {
    return s->len8 == (uint8_t)len && s->len == len &&
           memcmp(s->name, name, len) == 0;
}

/* asm: next_macro_arg: the 2.x LNK id counter; fatal (with an unrelated
 * message) when it wraps */
uint16_t next_lnk_id(struct aspsx* a) {
    uint16_t id = a->next_id++;
    if (a->next_id == 0)
        asm_fatal(a, M_MISSING_STRING_OPERNAD_I);
    return id;
}

/* asm: sym_find_add, sym_chain, sym_found (1.05 0D97). `*p` points at the
 * name; on return it points just after it. A new symbol is appended to its
 * hash chain. */
struct symbol* sym_find_add(struct aspsx* a, const char** p) {
    size_t len;
    uint8_t h = sym_hash(*p, &len);
    const char* name = *p;
    struct symbol** link = &a->hash[h];

    *p += len;
    for (struct symbol* s = *link; s; s = s->next) {
        if (same(s, name, len))
            return s;
        link = &s->next;
    }
    struct symbol* s = xcalloc(sizeof *s + len + 1);
    s->seg = mem_alloc_bytes(a, (uint16_t)(len + 9));
    a->by_seg[s->seg] = s;
    s->len8 = (uint8_t)len;
    s->len = (uint16_t)len;
    memcpy(s->name, name, len);
    if (link == &a->hash[h]) /* the chain's head, in the DGROUP hash table */
        a->dgroup_dirty = true;
    *link = s;
    return s;
}

/* `seg`: block address, as used for ids in expression trees */

struct symbol* sym_by_seg(struct aspsx* a, uint16_t seg) {
    return a->by_seg[seg];
}
