"""Write text in the generated ASPSX sources as quoted strings.

    strings.py source.asm      (rewrites the file in place)

The emitters write data as hex bytes. Runs of consecutive plain `db` lines
(no comment, no dup) form a block. Printable runs that sit like strings
(after the block start or a NUL / CR / LF / 0FFh byte, and ending at one of
those or at the block end) become 'quoted' literals (a quote inside is doubled) and the other bytes
(NUL, CR, LF, the 0FFh escape...) stay numeric. The bytes do not change, so
the build stays identical. Lines with a comment are left alone: those are
instructions kept in their original encoding.
"""
import re
import sys

DB = re.compile(r'^\tdb\t((?:0[0-9A-F]{2}h|[0-9A-F]{2}h|[0-9]+)(?:, (?:0[0-9A-F]{2}h|[0-9A-F]{2}h|[0-9]+))*)$')


def val(t):
    return int(t[:-1], 16) if t.endswith('h') else int(t)


def num(b):
    return f'0{b:02X}h'


def printable(b):
    return 0x20 <= b <= 0x7E


BOUND = (0x00, 0x0A, 0x0D, 0xFF)


def runs(bs):
    """(start, end) of printable runs that sit like strings: starting at the
    block start or after NUL / LF / CR / 0FFh, ending at one of those or at
    the block end, at least 2 characters. Printable bytes elsewhere (inside
    binary tables) are not text."""
    out, k = [], 0
    while k < len(bs):
        if printable(bs[k]) and (k == 0 or bs[k - 1] in BOUND):
            j = k
            while j < len(bs) and printable(bs[j]):
                j += 1
            if j - k >= 2 and (j == len(bs) or bs[j] in BOUND):
                out.append((k, j))
            k = j
        else:
            k += 1
    return out


def texty(bs):
    return bool(runs(bs))


def tokens(bs):
    out, k = [], 0
    for st, en in runs(bs):
        out += [num(c) for c in bs[k:st]]
        for c0 in range(st, en, 60):
            run = bs[c0:min(en, c0 + 60)]
            out.append("'" + ''.join(chr(c) for c in run).replace("'", "''") + "'")
        k = en
    out += [num(c) for c in bs[k:]]
    return out


def lines_of(toks):
    out, cur = [], []
    for t in toks:
        if cur and len('\tdb\t' + ', '.join(cur + [t])) > 96:
            out.append('\tdb\t' + ', '.join(cur))
            cur = []
        cur.append(t)
    if cur:
        out.append('\tdb\t' + ', '.join(cur))
    return out


def main():
    path = sys.argv[1]
    L = open(path).read().split('\n')
    out, k, n = [], 0, 0
    while k < len(L):
        if DB.match(L[k]):
            j = k
            bs = []
            while j < len(L) and DB.match(L[j]):
                bs += [val(t) for t in DB.match(L[j]).group(1).split(', ')]
                j += 1
            if texty(bs):
                out += lines_of(tokens(bs))
                n += 1
            else:
                out += L[k:j]
            k = j
        else:
            out.append(L[k])
            k += 1
    open(path, 'w').write('\n'.join(out))
    print(f'# {n} text blocks quoted', file=sys.stderr)


if __name__ == '__main__':
    main()
