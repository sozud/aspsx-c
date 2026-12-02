"""Merge the ASPSX 2.21, 2.34 and 2.56 sources into one tree.

    merge2x.py aspsx221.asm aspsx234.asm aspsx256.asm outdir

writes outdir/aspsx.asm (core + data), os.inc (OS glue, merged) and
rt221.inc / rt234.inc / rt256.inc (vendor run-time of each version).

As tools/aspsx/merge1x.py does for 1.x, with three versions:

* generated labels (Lxxxxx code, D_xxxxx data) of 2.34 that line up with a
  2.21 label take the 2.21 name; 2.56's are mapped onto 2.34's (and so on
  to 2.21's). The rest get version-specific names: 2.34 Mxxxxx / F_xxxxx,
  2.56 Nxxxxxx / G_xxxxxx. Named routines and variables already carry
  the same name in every version where they exist.
* every line is tagged with the versions it belongs to (2.21 aligned with
  2.34, the result aligned with 2.56); runs of lines with the same tag
  that do not belong to all three are put in
  IF (ASPSX_VER EQ ...) [OR ...] / ENDIF blocks.

Assembling the result with /DASPSX_VER=221, 234 or 256 gives exactly the
lines of that version's source, so the three executables come out as
before.
"""
import difflib
import re
import sys

TOK = re.compile(r'\b(L[0-9A-F]{5,6}|D_[0-9A-F]{5,6})\b')


def norm(line):
    return TOK.sub(lambda m: m.group(0)[0], line)


def label_map(a, b):
    """b symbol -> a symbol, from lines that align."""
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
    pairs = sorted(((n, tb, ta) for tb, d in votes.items()
                    for ta, n in d.items()), reverse=True)
    for n, tb, ta in pairs:
        if tb in out or ta in used:
            continue
        out[tb] = ta
        used.add(ta)
    return out


def rename(lines, mapping, code, data):
    def sub(m):
        t = m.group(0)
        if t in mapping:
            return mapping[t]
        return (code + t[1:]) if t[0] == 'L' else (data + t[2:])
    return [TOK.sub(sub, x) for x in lines]


def align(tagged, b, vb):
    """tagged: [(line, set)], b: [line] -> [(line, set)] with vb added."""
    sm = difflib.SequenceMatcher(None, [x for x, _ in tagged], b,
                                 autojunk=False)
    out = []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            out += [(x, s | {vb}) for x, s in tagged[i1:i2]]
            continue
        out += tagged[i1:i2]
        out += [(y, {vb}) for y in b[j1:j2]]
    return out


def cond(vs):
    return 'IF ' + ' OR '.join(f'(ASPSX_VER EQ {v})' for v in sorted(vs))


ALL = {221, 234, 256}
GLUE = 'file_open'                               # first OS glue routine
RT = {221: 'rt_strtod', 234: '__CMain', 256: 'putchar_'}   # vendor run-time


def emit(tagged):
    out, cur, nblk = [], ALL, 0
    for line, vs in tagged:
        if vs != cur:
            if cur != ALL:
                out.append('ENDIF')
            if vs != ALL:
                out.append(cond(vs))
                nblk += 1
            cur = vs
        out.append(line)
    if cur != ALL:
        out.append('ENDIF')
    return out, nblk


def merge3(a, b, c):
    t = [(x, {221}) for x in a]
    t = align(t, b, 234)
    return align(t, c, 256)


def head_start(L, label):
    """index of the first header comment line above `label:`."""
    k = L.index(label + ':')
    while k > 0 and L[k - 1].startswith(';'):
        k -= 1
    return k


def split(L, v):
    g = head_start(L, GLUE)
    r = head_start(L, RT[v])
    e = max(k for k, l in enumerate(L) if re.match(r'^(_TEXT|BEGTEXT)\s+ends', l))
    main = L[:g] + ['\tINCLUDE\tos.inc', f'\tINCLUDE\trt{v}.inc'] + L[e:]
    return main, L[g:r], L[r:e]


def main():
    srcs = [open(f).read().splitlines() for f in sys.argv[1:4]]
    outdir = sys.argv[4]
    # the END directive stops ML reading: it cannot sit in a conditional
    # block, so it is taken out and written once at the end, the entry
    # point coming from a text equate
    entry = {}
    for v, L in zip((221, 234, 256), srcs):
        while L and not L[-1].strip():
            L.pop()
        m = re.match(r'^\s*end\b\s*(\S*)', L[-1], re.I)
        assert m, f'{v}: last line is not END'
        entry[v] = m.group(1)
        L.pop()
    a, b, c = srcs
    m_ba = label_map(a, b)
    b2 = rename(b, m_ba, 'M', 'F_')
    # 2.56 onto 2.34 (its closest relative), through 2.34's final names
    m_cb = label_map(b, c)
    b_final = {t: (m_ba[t] if t in m_ba else ('M' + t[1:] if t[0] == 'L' else 'F_' + t[2:]))
               for t in set(TOK.findall('\n'.join(b)))}
    m_c = {tc: b_final[tb] for tc, tb in m_cb.items() if tb in b_final}
    seen, m_c2 = set(), {}
    for tc, n in sorted(m_c.items()):
        if n not in seen:
            seen.add(n)
            m_c2[tc] = n
    c2 = rename(c, m_c2, 'N', 'G_')
    parts = {v: split(L, v) for v, L in zip((221, 234, 256), (a, b2, c2))}
    # core + data
    tagged = merge3(*(parts[v][0] for v in (221, 234, 256)))
    out, nblk = emit(tagged)
    out = ['; ASPSX 2.21 / 2.34 / 2.56 -- assemble with /DASPSX_VER=221, 234 or 256',
           '; Core assembler and data. OS glue (file / console / break handling:',
           '; DOS int 21h in 2.21, Watcom C library calls in 2.34, Win32 through',
           '; the Watcom library in 2.56): os.inc. Vendor run-time (FlashTek /',
           '; Watcom, not SN code): rt221.inc, rt234.inc, rt256.inc.',
           'IFNDEF ASPSX_VER', 'ASPSX_VER = 221', 'ENDIF'] + out
    first = True
    for v in (221, 234, 256):
        out.append(('IF' if first else 'ELSEIF') + f' ASPSX_VER EQ {v}')
        out.append(f'ASPSX_ENTRY TEXTEQU <{entry[v]}>')
        first = False
    out += ['ENDIF', '\tend\tASPSX_ENTRY']
    open(f'{outdir}/aspsx.asm', 'w').write('\n'.join(out) + '\n')
    # OS glue
    gt = merge3(*(parts[v][1] for v in (221, 234, 256)))
    gout, gblk = emit(gt)
    open(f'{outdir}/os.inc', 'w').write('\n'.join(
        ['; ASPSX 2.x OS glue: files, console output, break check, status line.',
         '; Included by aspsx.asm (same ASPSX_VER conditionals).'] + gout) + '\n')
    for v in (221, 234, 256):
        open(f'{outdir}/rt{v}.inc', 'w').write('\n'.join(
            [f'; ASPSX {v // 100}.{v % 100:02d}: vendor run-time (not SN code), included by aspsx.asm.',
             '; Disassembled like the rest; compiler encodings kept as bytes',
             '; (aspsx/2x/raw*.txt), names from the Watcom 10.5 libraries.']
            + parts[v][2]) + '\n')
    shared = sum(1 for _, vs in tagged if len(vs) == 3)
    print(f'{len(m_ba)} + {len(m_c2)} symbols mapped; core: {nblk} conditional '
          f'blocks, {shared} of {len(tagged)} lines shared; glue: {gblk} blocks')


if __name__ == '__main__':
    main()
