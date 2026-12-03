"""tools/aspsx/emit32.py with two more kinds of symboliser hints, for the
X-32 builds whose Win32 sibling shows the answer (2.08 and the DOS builds).

    emit32x.py <emit32.py arguments>   (--hints FILE as for emit32.py)

Extra lines in the hints file (emit32.py itself only reads `ptrarg`):

    nosym <insn hex>    the immediate of this instruction is a number,
                        not an address (it only equals one by chance)
    immsym <insn hex>   the immediate of this instruction is an address
    nomem <insn hex>    the displacement of this instruction's memory
                        operand is a number (`lea esi, [edx+15180h]`)
    seed <hex>          decode code from here (dead code after a `ret`
                        that the gap scan leaves as bytes, e.g. a
                        `mov esi, offset msg` whose address would stay fixed)

emit32.py's analysis has no relocations to go by; the Win32 builds have
them, so `tools/aspsx/symcheck.py` (aligned against the Win32 source)
finds the instructions where the two disagree. Examples: 2.56's
`cmp [hilo_hook], 122Ah` (the value equals the image offset of `warn` in
the DOS build), the Watcom `fopen` mode `push 180h`, 86400 seconds per day
(`15180h`, inside the BSS range).
"""
import sys

import emit32
import sym32


def main():
    sets = {'nosym': set(), 'immsym': set(), 'nomem': set(), 'seed': set()}
    if '--hints' in sys.argv:
        for line in open(sys.argv[sys.argv.index('--hints') + 1]):
            f = line.split('#')[0].split()
            if len(f) == 2 and f[0] in sets:
                sets[f[0]].add(int(f[1], 16))
    nosym, immsym, nomem = sets['nosym'], sets['immsym'], sets['nomem']
    for v in sorted(sets['seed']):
        sys.argv += ['--seed', f'{v:x}']
    orig, orig_mem = sym32.imm_ref, sym32.mem_refs

    def imm_ref(c, i):
        if i.address in nosym:
            return None
        if i.address in immsym:
            v = i.operands[-1].imm & 0xFFFFFFFF
            # kind() calls nothing below 0x100 code; the start-up lives there
            return (c.kind(v) or ('C' if v in c.insns else 'D'), v)
        return orig(c, i)

    def mem_refs(c, i):
        return [] if i.address in nomem else orig_mem(c, i)

    sym32.imm_ref = imm_ref
    sym32.mem_refs = mem_refs
    emit32.main()


if __name__ == '__main__':
    main()
