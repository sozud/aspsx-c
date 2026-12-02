"""Merge the ASPSX 1.05 and 1.07 sources into one tree with conditionals.

    merge1x.py aspsx105.asm aspsx107.asm out.asm

Lines are aligned on their normalised form (labels/symbols blanked). Labels
of 1.07 that line up with a 1.05 label take the 1.05 name; the rest get a
version-specific name (K..... for code, E_.... for data). Lines that still
differ end up in IF ASPSX_VER EQ 105 / ELSE / ENDIF blocks. Assembling the
result with ASPSX_VER=105 or 107 must give the two original executables.
"""
import difflib
import re
import sys

TOK = re.compile(r'\b(L[0-9A-F]{5}|D_[0-9A-F]{4})\b')


def norm(line):
    return TOK.sub(lambda m: m.group(0)[0], line)


def label_map(a, b):
    """1.07 symbol -> 1.05 symbol from lines that align."""
    sm = difflib.SequenceMatcher(None, [norm(x) for x in a],
                                 [norm(x) for x in b], autojunk=False)
    votes = {}
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag != 'equal':
            continue
        for x, y in zip(a[i1:i2], b[j1:j2]):
            for ta, tb in zip(TOK.findall(x), TOK.findall(y)):
                votes.setdefault(tb, {}).setdefault(ta, 0)
                votes[tb][ta] += 1
    out, used = {}, set()
    # most-voted first, one 1.07 symbol per 1.05 symbol
    pairs = sorted(((n, tb, ta) for tb, d in votes.items()
                    for ta, n in d.items()), reverse=True)
    for n, tb, ta in pairs:
        if tb in out or ta in used:
            continue
        out[tb] = ta
        used.add(ta)
    return out


def rename(lines, mapping):
    def sub(m):
        t = m.group(0)
        if t in mapping:
            return mapping[t]
        return ('K' + t[1:]) if t[0] == 'L' else ('E_' + t[2:])
    return [TOK.sub(sub, x) for x in lines]


def merge(a, b):
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    out = []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            out += a[i1:i2]
            continue
        out.append('IF ASPSX_VER EQ 105')
        out += a[i1:i2]
        if j2 > j1:
            out.append('ELSE')
            out += b[j1:j2]
        out.append('ENDIF')
    return out


def main():
    a = open(sys.argv[1]).read().splitlines()
    b = open(sys.argv[2]).read().splitlines()
    mapping = label_map(a, b)
    b2 = rename(b, mapping)
    merged = merge(a, b2)
    hdr = ['; ASPSX 1.05 / 1.07 -- assemble with /DASPSX_VER=105 or 107',
           'IFNDEF ASPSX_VER', 'ASPSX_VER = 105', 'ENDIF']
    open(sys.argv[3], 'w').write('\n'.join(hdr + merged) + '\n')
    nif = sum(1 for x in merged if x.startswith('IF ASPSX_VER'))
    print(f'{len(mapping)} symbols mapped, {nif} conditional blocks, '
          f'{len(merged)} lines')


if __name__ == '__main__':
    main()
