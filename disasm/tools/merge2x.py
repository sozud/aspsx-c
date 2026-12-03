"""Merge the per-version ASPSX 2.x sources into one tree.

    merge2x.py <dir> <outdir> [ver ...]

reads <dir>/aspsx<tag>.asm for each version of VERS (or the ones given)
and writes outdir/aspsx.asm (core + data), os.inc (OS glue, merged) and
one rt<n>.inc per vendor run-time (RTFILE: versions linking the same
library share one file, the same code at other addresses).

As tools/aspsx/merge1x.py does for 1.x:

* generated labels (Lxxxxx code, D_xxxxx data) of each version are aligned
  onto those of its closest relative (PARENT) and take that label's final
  name. The rest get version-specific names (PREFIX: 2.34 Mxxxxx / F_xxxxx,
  2.56 Nxxxxxx / G_xxxxxx, ...). Named routines and variables already carry
  the same name in every version where they exist.
* every line is tagged with the versions it belongs to (each version's
  source aligned with the merged result so far, in VERS order); runs of
  lines with the same tag that do not belong to all versions are put in
  IF (ASPSX_VER EQ ...) [OR ...] / ENDIF blocks.

Assembling the result with /DASPSX_VER=VER(tag) gives exactly the lines of
that version's source, so the executables come out as before.
"""
import difflib
import re
import sys

TOK = re.compile(r'\b(L[0-9A-F]{5,6}|D_[0-9A-F]{5,6})\b')

# version tags (file names, ninja targets) in merge order; ASPSX_VER is the
# number, 1000 + version for the DOS builds of a Win32 version (VER)
VERS = ('221', '208', '234', '256d', '272', '279d', '256', '267', '277', '279',
        '281', '286')
PARENT = {'208': '221', '234': '221', '256d': '234', '272': '256d', '279d': '272',
          '256': '234', '267': '256', '277': '267', '279': '277', '281': '279',
          '286': '281'}
PREFIX = {'221': ('L', 'D_'), '234': ('M', 'F_'), '256': ('N', 'G_'),
          '267': ('P', 'H_'), '277': ('Q', 'I_'), '279': ('R', 'J_'),
          '281': ('S', 'K_'), '286': ('T', 'O_'), '208': ('U', 'E_'),
          '256d': ('V', 'A_'), '272': ('W', 'B_'), '279d': ('X', 'C_')}
GLUE = 'file_open'                               # first OS glue routine
RT = {'221': 'rt_strtod', '208': 'rt_strtod', '234': '__CMain', '256d': '__CMain',
      '272': '__CMain', '279d': '__CMain'}       # first run-time routine; else putchar_
# versions sharing a run-time file (the same library at other addresses)
RTFILE = {'208': '221', '256d': '234', '272': '234', '279d': '234', '267': '256',
          '277': '256', '279': '256', '281': '256', '286': '256'}


def VER(t):
    return 1000 + int(t[:-1]) if t.endswith('d') else int(t)


def name(t):
    v = VER(t) % 1000
    return f'{v // 100}.{v % 100:02d}' + ('D' if t.endswith('d') or t == '272' else '')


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


DERIVED = re.compile(r'\(derived, ([^)]*)\)$')


def nodrv(line):
    return DERIVED.sub('(derived)', line)


def join_derived(x, y):
    """one register line for versions whose derived lines agree"""
    if x == y:
        return x
    vs = DERIVED.search(x).group(1) + ' / ' + DERIVED.search(y).group(1)
    return DERIVED.sub(f'(derived, {vs})', x)


def align(tagged, b, vb):
    """tagged: [(line, set)], b: [line] -> [(line, set)] with vb added."""
    sm = difflib.SequenceMatcher(None, [nodrv(x) for x, _ in tagged],
                                 [nodrv(y) for y in b], autojunk=False)
    out = []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            out += [(join_derived(x, y), s | {vb})
                    for (x, s), y in zip(tagged[i1:i2], b[j1:j2])]
            continue
        out += tagged[i1:i2]
        out += [(y, {vb}) for y in b[j1:j2]]
    return out


def cond(vs):
    return 'IF ' + ' OR '.join(f'(ASPSX_VER EQ {v})' for v in sorted(VER(t) for t in vs))


def emit(tagged, every):
    out, cur, nblk = [], every, 0
    for line, vs in tagged:
        if vs != cur:
            if cur != every:
                out.append('ENDIF')
            if vs != every:
                out.append(cond(vs))
                nblk += 1
            cur = vs
        out.append(line)
    if cur != every:
        out.append('ENDIF')
    return out, nblk


def merge(srcs):
    """srcs: [(version, lines)] -> [(line, set of versions)]."""
    (v0, a), *rest = srcs
    t = [(x, {v0}) for x in a]
    for v, b in rest:
        t = align(t, b, v)
    return t


def head_start(L, label):
    """index of the first header comment line above `label:`."""
    k = L.index(label + ':')
    while k > 0 and L[k - 1].startswith(';'):
        k -= 1
    return k


def split(L, v):
    g = head_start(L, GLUE)
    r = head_start(L, RT.get(v, 'putchar_'))
    e = max(k for k, l in enumerate(L) if re.match(r'^(_TEXT|BEGTEXT)\s+ends', l))
    main = L[:g] + ['\tINCLUDE\tos.inc', f'\tINCLUDE\trt{RTFILE.get(v, v)}.inc'] + L[e:]
    return main, L[g:r], L[r:e]


def final_names(raw, v, parent_raw, parent_final):
    """raw symbol -> merged name for version v's source."""
    if parent_raw is None:
        return {}
    m = label_map(parent_raw, raw)
    out, seen = {}, set()
    for t, p in sorted(m.items()):
        n = parent_final.get(p, p)
        if n not in seen:
            seen.add(n)
            out[t] = n
    return out


def main():
    indir, outdir = sys.argv[1:3]
    vers = [v for v in VERS if not sys.argv[3:] or v in sys.argv[3:]]
    srcs = {v: open(f'{indir}/aspsx{v}.asm').read().splitlines() for v in vers}
    # the END directive stops ML reading: it cannot sit in a conditional
    # block, so it is taken out and written once at the end, the entry
    # point coming from a text equate
    entry = {}
    for v, L in srcs.items():
        while L and not L[-1].strip():
            L.pop()
        m = re.match(r'^\s*end\b\s*(\S*)', L[-1], re.I)
        assert m, f'{v}: last line is not END'
        entry[v] = m.group(1)
        L.pop()
    # each version onto its closest relative, through that one's final names
    full, renamed, nmap = {}, {}, 0
    for v in vers:
        p = PARENT.get(v)
        m = final_names(srcs[v], v, srcs.get(p), full.get(p, {}))
        nmap += len(m)
        code, data = PREFIX[v]
        renamed[v] = rename(srcs[v], m, code, data)
        full[v] = {t: (m[t] if t in m else (code + t[1:] if t[0] == 'L' else data + t[2:]))
                   for t in set(TOK.findall('\n'.join(srcs[v])))}
    parts = {v: split(renamed[v], v) for v in vers}
    every = set(vers)
    rts = sorted(set(RTFILE.get(v, v) for v in vers))
    # core + data
    tagged = merge([(v, parts[v][0]) for v in vers])
    out, nblk = emit(tagged, every)
    out = [f'; ASPSX {" / ".join(name(v) for v in vers)}: assemble with',
           f'; /DASPSX_VER={", ".join(str(VER(v)) for v in vers)}.',
           '; Core assembler and data. OS glue (file / console / break handling:',
           '; DOS int 21h in 2.08 / 2.21, the Watcom C library in 2.34 and the DOS',
           '; builds, Win32 through the Watcom library in the others): os.inc. Vendor run-time',
           '; (FlashTek / Watcom, not SN code): '
           + ', '.join(f'rt{f}.inc' for f in rts) + '.',
           'IFNDEF ASPSX_VER', f'ASPSX_VER = {VER(vers[0])}', 'ENDIF'] + out
    first = True
    for v in vers:
        out.append(('IF' if first else 'ELSEIF') + f' ASPSX_VER EQ {VER(v)}')
        out.append(f'ASPSX_ENTRY TEXTEQU <{entry[v]}>')
        first = False
    out += ['ENDIF', '\tend\tASPSX_ENTRY']
    open(f'{outdir}/aspsx.asm', 'w').write('\n'.join(out) + '\n')
    # OS glue
    gt = merge([(v, parts[v][1]) for v in vers])
    gout, gblk = emit(gt, every)
    open(f'{outdir}/os.inc', 'w').write('\n'.join(
        ['; ASPSX 2.x OS glue: files, console output, break check, status line.',
         '; Included by aspsx.asm (same ASPSX_VER conditionals).'] + gout) + '\n')
    # run-time: one file per vendor library, shared where the code is
    rblk = []
    for f in rts:
        vs = [v for v in vers if RTFILE.get(v, v) == f]
        rout, n = emit(merge([(v, parts[v][2]) for v in vs]), set(vs))
        rblk.append(f'rt{f} {n}')
        open(f'{outdir}/rt{f}.inc', 'w').write('\n'.join(
            [f'; ASPSX {" / ".join(name(v) for v in vs)}: vendor run-time (not SN code),',
             '; included by aspsx.asm. Disassembled like the rest; compiler encodings',
             '; kept as bytes (aspsx/2x/raw*.txt), names from the Watcom 10.5 libraries.']
            + rout) + '\n')
    shared = sum(1 for _, vs in tagged if vs == every)
    print(f'{nmap} symbols mapped; core: {nblk} conditional blocks, {shared} of '
          f'{len(tagged)} lines shared; glue: {gblk} blocks; run-time blocks: '
          + ', '.join(rblk))


if __name__ == '__main__':
    main()
