"""Emit MASM source for an ASPSX 2.x X-32VM application image.

    emit32.py ASPSX.EXE out.asm [--seed HEX ...] [--code-end HEX]

Flat 32-bit model: one segment, offsets from the start of the image.
Stage 1: branch targets get labels, jump tables become `dd` lists, the rest
is numeric. The extender in front of the image is not part of the source
(tools/aspsx/x32.py puts it back).
"""
import argparse
import re

import capstone
from capstone import x86

import x32

COND = {'je', 'jne', 'jb', 'jae', 'jbe', 'ja', 'jl', 'jge', 'jle', 'jg',
        'js', 'jns', 'jo', 'jno', 'jp', 'jnp', 'jecxz', 'jcxz', 'loop',
        'loope', 'loopne'}
FLOW_END = {'ret', 'retf', 'iretd', 'iret', 'jmp', 'ljmp'}
STRING = tuple(f'{b}{s}' for b in ('lods', 'stos', 'movs', 'scas', 'cmps',
                                   'ins', 'outs') for s in 'bwd')
RENAME = {'pushal': 'pushad', 'popal': 'popad'}


def table_base(op_str):
    m = re.search(r'\[(?:e[a-z]{2})\*([248]) \+ (0x[0-9a-f]+)\]', op_str)
    return (int(m.group(2), 16), int(m.group(1))) if m else None


def explore(img, code_end, seeds, tables, pad=frozenset()):
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    cs.detail = True
    insns, labels = {}, {}
    work = list(seeds)
    for s in seeds:
        labels.setdefault(s, 'seed')
    while True:
        while work:
            pc = work.pop()
            while 0 <= pc < code_end and pc not in insns and pc not in pad:
                try:
                    i = next(cs.disasm(img[pc:pc + 16], pc, 1))
                except StopIteration:
                    break
                insns[pc] = i
                m = i.mnemonic
                if m in COND or m in ('call', 'jmp'):
                    op = i.operands[0]
                    if op.type == x86.X86_OP_IMM:
                        t = op.imm & 0xFFFFFFFF
                        labels.setdefault(t, 'call' if m == 'call' else 'jump')
                        work.append(t)
                    else:
                        tb = table_base(i.op_str)
                        if tb:
                            tables.setdefault(tb[0], None)
                if m in FLOW_END:
                    break
                if m == 'call' and i.operands[0].type == x86.X86_OP_IMM:
                    t = i.operands[0].imm & 0xFFFFFFFF
                    if 0 <= t < len(img) - 1 and 0x58 <= img[t] <= 0x5F \
                            and img[t + 1] == 0xC3:
                        break   # call over inline data to a pop/ret thunk
                pc += i.size
        new = False
        for base, ents in list(tables.items()):
            if ents is not None:
                continue
            ents, p, lowest = [], base, code_end
            while p + 4 <= code_end and p < lowest and p not in insns:
                w = int.from_bytes(img[p:p + 4], 'little')
                if not (0 < w < code_end):
                    break
                ents.append(w)
                if w > base:
                    lowest = min(lowest, w)
                p += 4
            tables[base] = ents
            for t in ents:
                labels.setdefault(t, 'case')
                work.append(t)
                new = True
        if not new:
            return insns, labels


def classify_gap(lin, img, g, e, labels):
    words = [int.from_bytes(img[p:p + 4], 'little') for p in range(g, e - 3, 4)]
    if words and sum(w in labels for w in words) >= 0.6 * len(words):
        return 'TABLE'
    for i in lin.disasm(img[g:e], g):
        if i.bytes[:2] == b'\0\0':
            break
        if i.mnemonic in FLOW_END:
            return 'CODE?'
    return 'DATA?'


def discover(img, code_end, seeds):
    lin = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    seeds = list(seeds)
    spans = {}
    pad = set()
    while True:
        tables = {}
        insns, labels = explore(img, code_end, seeds, tables, pad)
        # a branch target inside an instruction that starts with a 00 byte:
        # alignment padding decoded into the target routine (as in emitpe)
        starts = {}
        for i in insns.values():
            for q in range(i.address + 1, i.address + i.size):
                starts[q] = i.address
        clash = [t for t in labels if t in starts and img[starts[t]] == 0]
        if clash:
            for t in clash:
                pad.update(range(starts[t], t))
            continue
        for b, ents in tables.items():
            if ents:
                spans.setdefault(b, b + 4 * len(ents))
        cov = bytearray(code_end)
        for i in insns.values():
            cov[i.address:i.address + i.size] = b'\1' * i.size
        for b, e in spans.items():
            cov[b:e] = b'\2' * (e - b)
        gaps, s = [], None
        for p in range(code_end + 1):
            c = cov[p] if p < code_end else 1
            if not c and s is None:
                s = p
            elif c and s is not None:
                gaps.append((s, p))
                s = None
        new = []
        for g, e in gaps:
            k = classify_gap(lin, img, g, e, set(labels))
            if k == 'TABLE':
                spans[g] = e - (e - g) % 4
                for p in range(g, spans[g], 4):
                    w = int.from_bytes(img[p:p + 4], 'little')
                    if 0 < w < code_end and w not in seeds:
                        new.append(w)
            elif k == 'CODE?' and g not in seeds and g not in pad:
                new.append(g)
            else:
                # a call / jmp rel32 to a decoded instruction inside a gap is
                # code the descent did not reach: decode it (as in emitpe)
                for q in range(g, e - 4):
                    if img[q] in (0xE8, 0xE9) and q not in seeds and q not in pad:
                        t = q + 5 + int.from_bytes(img[q + 1:q + 5], 'little', signed=True)
                        if t in insns and t in labels:
                            new.append(start_of(lin, img, g, q))
                            break
        if not new:
            return insns, labels, spans
        seeds += new


def start_of(lin, img, g, q):
    """g if decoding straight on from the gap start g lands on q (the code
    starts there), else q."""
    p = g
    while p < q:
        try:
            i = next(lin.disasm(img[p:p + 16], p, 1))
        except StopIteration:
            return q
        p += i.size
    return g if p == q else q


def hexnum(v):
    if v < 10:
        return str(v)
    s = f'{v:X}h'
    return '0' + s if s[0] in 'ABCDEF' else s


def masm_ops(s):
    s = s.replace(' + ', '+').replace(' - ', '-')
    s = re.sub(r'0x[0-9a-f]+', lambda m: hexnum(int(m.group(0), 16)), s)
    s = re.sub(r'(?<![a-z]:)\[([0-9][0-9A-Fa-fh]*)\]', r'ds:[\1]', s)
    return s


SHIFT = {'shl', 'shr', 'sal', 'sar', 'rol', 'ror', 'rcl', 'rcr'}
PREF = {0x26: 'es', 0x2E: 'cs', 0x36: 'ss', 0x3E: 'ds', 0x64: 'fs',
        0x65: 'gs'}


def insn_line(i):
    mn, ops, b = i.mnemonic, i.op_str, bytes(i.bytes)
    if (mn in COND or mn in ('call', 'jmp')) and i.operands and \
            i.operands[0].type == x86.X86_OP_IMM:
        t = i.operands[0].imm & 0xFFFFFFFF
        # (a plain `jmp`: ML picks the short form itself where it fits, and
        # a shifted build may need the long one)
        if mn != 'call' and (b[0] == 0xE9 or b[0] == 0x0F) and \
                -126 <= t - (i.address + 2) <= 127:
            # long form where a short one would do: the original forced it
            return f'\t{mn}\tnear ptr L{t:05X}'
        return f'\t{mn}\tL{t:05X}'
    mn = RENAME.get(mn, mn)
    base = mn.split()[-1]
    if base in STRING:
        sg = next((PREF[x] for x in b if x in PREF), None)
        if sg and sg != 'ds':
            parts = mn.split()
            form = base[:-1]
            size = {'b': 'byte', 'w': 'word', 'd': 'dword'}[base[-1]]
            if form in ('movs', 'cmps'):
                o = f'{size} ptr es:[edi], {size} ptr {sg}:[esi]'
            else:
                o = f'{size} ptr {sg}:[esi]'
            pre = ' '.join(parts[:-1])
            return f'\t{pre + " " if pre else ""}{form}\t{o}'
        return f'\t{mn}'
    p = 0
    while b[p] in (0x26, 0x2E, 0x36, 0x3E, 0x64, 0x65, 0x66, 0x67, 0xF2,
                   0xF3):
        p += 1
    core = b[p:]
    if core[0] in (0x86, 0x87) and core[1] >> 6 == 3:
        names8 = ['al', 'cl', 'dl', 'bl', 'ah', 'ch', 'dh', 'bh']
        names = (['ax', 'cx', 'dx', 'bx', 'sp', 'bp', 'si', 'di']
                 if 0x66 in b[:p] else
                 ['eax', 'ecx', 'edx', 'ebx', 'esp', 'ebp', 'esi', 'edi'])
        tab = names8 if core[0] == 0x86 else names
        return f'\txchg\t{tab[(core[1] >> 3) & 7]}, {tab[core[1] & 7]}'
    if mn in SHIFT and ',' not in ops:
        ops += ', 1'
    if mn in ('les', 'lds', 'lfs', 'lgs', 'lss'):
        ops = re.sub(r', ptr ', ', fword ptr ', ops)
    if core[0] == 0xFF and len(core) > 1 and (core[1] >> 3) & 7 in (3, 5):
        kw = 'call' if (core[1] >> 3) & 7 == 3 else 'jmp'
        o = masm_ops(re.sub(r'^(fword |dword |word )?ptr ', '', ops))
        return f'\t{kw}\tfword ptr {o}'
    if mn == 'int':
        return f'\tint\t{masm_ops(ops)}'
    if mn in ('aam', 'aad') and ops == '0xa':
        return f'\t{mn}'
    if mn in ('faddp', 'fsubp', 'fsubrp', 'fmulp', 'fdivp', 'fdivrp') and \
            re.fullmatch(r'st\(\d\)', ops):
        return f'\t{mn}\t{ops}, st'
    if mn in ('fadd', 'fsub', 'fsubr', 'fmul', 'fdiv', 'fdivr') and \
            re.fullmatch(r'st\(\d\)', ops):
        return f'\t{mn}\tst, {ops}'
    return f'\t{mn}\t{masm_ops(ops)}' if ops else f'\t{mn}'


SYMS = {}


def symname(k, v):
    return f'D_{v:05X}' if k == 'D' else f'L{v:05X}'


def sym_line(i, line):
    d = SYMS.get('syms', {}).get(i.address)
    if not d or line.lstrip().startswith(('db', 'dd')):
        return line
    head, _, ops = line.partition('\t')[2].partition('\t')
    if 'mem' in d:
        import sym32
        seg, base, idx, scale, disp, op = sym32.mem_parts(i)[0]
        k, v = d['mem']
        regs = '+'.join(x for x in (base, f'{idx}*{scale}' if idx and
                                    scale > 1 else idx) if x)
        name = symname(k, v)
        inner = f'[{regs}+{name}]' if regs else name
        ov = f'{seg}:' if seg else 'ds:'
        ops = re.sub(r'(?:(?:cs|ds|es|ss|fs|gs):)?\[[^\]]*\]', ov + inner,
                     ops, count=1)
    if 'imm' in d:
        k, v = d['imm']
        ops = re.sub(r'(^|, )-?[0-9][0-9A-F]*h?$',
                     lambda m: m.group(1) + 'offset ' + symname(k, v), ops)
    return '\t' + head + '\t' + ops


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('exe')
    ap.add_argument('out')
    ap.add_argument('--seed', type=lambda s: int(s, 16), action='append',
                    default=[])
    ap.add_argument('--code-end', type=lambda s: int(s, 16), required=True)
    ap.add_argument('--probe', action='store_true',
                    help='put `org` before every instruction (encoding check)')
    ap.add_argument('--symbols', action='store_true',
                    help='symbolise addresses (shiftable source)')
    ap.add_argument('--pad-text', type=lambda s: int(s, 16), default=None)
    ap.add_argument('--info', type=lambda s: int(s, 16), default=None,
                    help='image offset of the X-32 information block')
    ap.add_argument('--hints', default=None,
                    help='file of hints: "ptrarg <routine hex> <register>"')
    ap.add_argument('--raw', default=None,
                    help='file of hex addresses to emit as raw bytes')
    a = ap.parse_args()
    ext, img = x32.load(a.exe)
    code_end = a.code_end
    entries = [0] + x32.ENTRIES.get(len(img), [])
    insns, labels, spans = discover(img, code_end, entries + a.seed)
    tword = {}
    for b, e in spans.items():
        for p in range(b, e - 3, 4):
            w = int.from_bytes(img[p:p + 4], 'little')
            if 0 < w < code_end:
                labels.setdefault(w, 'case')
                tword[p] = w
    syms = {}            # insn address -> {'mem': (k, v), 'imm': (k, v)}
    dsyms, bss_end = set(), len(img)
    if a.symbols:
        import sym32
        import capstone as _c
        hi = len(img)
        for i in insns.values():
            for op in i.operands:
                v = None
                if op.type == _c.x86.X86_OP_MEM:
                    v = op.mem.disp & 0xFFFFFFFF
                elif op.type == _c.x86.X86_OP_IMM:
                    v = op.imm & 0xFFFFFFFF
                if v is not None and len(img) <= v < len(img) + 0x8000:
                    hi = max(hi, v + 4)
        bss_end = (hi + 15) & ~15
        c = sym32.Ctx(img, insns, labels, code_end, bss_end)
        if a.hints:
            for line in open(a.hints):
                f = line.split('#')[0].split()
                if len(f) == 3 and f[0] == 'ptrarg':
                    c.ptrargs.add((int(f[1], 16), f[2]))
        for p_, i in insns.items():
            r = sym32.mem_refs(c, i)
            if r:
                syms.setdefault(p_, {})['mem'] = r[0]
                if r[0][0] == 'D':
                    c.memrefs.add(r[0][1])
        sym32.find_ptrvars(c)
        for p_, i in insns.items():
            r = sym32.imm_ref(c, i)
            if r:
                syms.setdefault(p_, {})['imm'] = r
        confirmed = {d['imm'][1] for d in syms.values()
                     if 'imm' in d and d['imm'][0] == 'D'}
        for p_, v in c.unsure.items():
            if v in confirmed:
                syms.setdefault(p_, {})['imm'] = ('D', v)
        for d in syms.values():
            for k, v in d.values():
                if k == 'D':
                    dsyms.add(v)
                else:
                    labels.setdefault(v, 'ref')
    xrefs = set(x32.refs(ext).values())
    dptr = {}       # data offset -> ('C'|'D', value): pointer words in data
    if a.symbols:
        dw_ = lambda o: int.from_bytes(img[o:o + 4], 'little')
        is_code = lambda v: 0x100 <= v < code_end and v in insns
        for o in range(code_end, len(img) - 3):
            v = dw_(o)
            if not is_code(v):
                continue
            run4 = sum(1 for k in (-8, -4, 4, 8) if code_end <= o + k <=
                       len(img) - 4 and is_code(dw_(o + k)))
            run6 = sum(1 for k in (-6, 6) if code_end <= o + k <=
                       len(img) - 4 and is_code(dw_(o + k)))
            if (o % 4 == 0 and (v in labels or run4 >= 2)) or run6 >= 1 or \
                    (v in labels and v >= 0x1000):
                dptr[o] = ('C', v)
        # a pointer word may not cover another symbol or label
        for o in list(dptr):
            if any(q in dsyms or q in labels or q in xrefs
                   for q in range(o + 1, o + 4)):
                del dptr[o]
        # drop overlapping candidates (keep the first of a chain)
        for o in sorted(dptr):
            if o in dptr and any(q in dptr for q in range(o + 1, o + 4)):
                for q in range(o + 1, o + 4):
                    dptr.pop(q, None)
        for o in range(code_end + (-code_end) % 4, len(img) - 3, 4):
            v = dw_(o)
            if code_end <= v < bss_end and v in dsyms and o not in dptr and \
                    not any(q in dsyms or q in labels for q in range(o + 1, o + 4)):
                dptr[o] = ('D', v)
        # pointer words straight after a NUL-terminated name (the section
        # name table: ".text\0" + address of the section variable)
        for o in range(code_end + 2, len(img) - 3):
            v = int.from_bytes(img[o:o + 4], 'little')
            if img[o - 1] == 0 and 0x20 <= img[o - 2] < 0x7F and \
                    code_end <= v < bss_end and o not in dptr and \
                    not any(q in dptr for q in range(o - 3, o + 4)):
                dptr[o] = ('D', v)
        for k, v in dptr.values():
            (dsyms.add(v) if k == 'D' else labels.setdefault(v, 'data'))
    SYMS.update(syms=syms)
    raw = set()
    if a.raw:
        raw = {int(x, 16) for x in open(a.raw).read().split()}
    out = []
    w = out.append
    w('; ASPSX 2.x application image -- generated by tools/aspsx/emit32.py')
    w('\t.386p')
    w("_TEXT\tsegment para public use32 'CODE'")
    w('_TEXT\tends')
    w("_BSS\tsegment byte public use32 'BSS'")
    w('_BSS\tends')
    w('DGROUP\tgroup _TEXT, _BSS')
    w('_TEXT\tsegment')
    w('\tassume cs:_TEXT, ds:DGROUP, es:DGROUP, ss:DGROUP')
    p = 0
    inside = []
    while p < len(img):
        if p == a.pad_text:
            w('\tdb\t16 dup (0CCh)\t; shift test padding')
        if p in xrefs:
            w(f'\tpublic\tx32_ref_{p:05X}\t; offset known to the extender')
            w(f'x32_ref_{p:05X}\tlabel\tbyte')
        if p in dsyms and p >= code_end:
            w(f'D_{p:05X}\tlabel\tbyte')
        if p in labels:
            w(f'L{p:05X}:')
        if p in insns:
            i = insns[p]
            inside += [q for q in range(p + 1, p + i.size) if q in labels]
            if a.probe:
                w(f'\torg\t{hexnum(p)}')
            if a.probe and p not in raw and \
                    (i.mnemonic in COND or i.mnemonic == 'jmp') and \
                    i.operands and i.operands[0].type == x86.X86_OP_IMM:
                t = i.operands[0].imm & 0xFFFFFFFF
                sz = 'short' if i.bytes[0] in (0xEB, 0xE3) or \
                    0x70 <= i.bytes[0] <= 0x7F or 0xE0 <= i.bytes[0] <= 0xE2 \
                    else 'near ptr'
                w(f'\t{i.mnemonic}\t{sz} L{t:05X}')
            elif p in raw:
                bs = bytes(i.bytes)
                d = SYMS.get('syms', {}).get(p, {})
                cuts = []   # (offset in insn, symbol) for 4-byte fields
                dofs = getattr(i, 'disp_offset', 0)
                iofs = getattr(i, 'imm_offset', 0)
                if 'mem' in d and dofs and dofs + 4 <= len(bs):
                    cuts.append((dofs, symname(*d['mem'])))
                if 'imm' in d and iofs and iofs + 4 <= len(bs) and \
                        getattr(i, 'imm_size', 4) == 4:
                    cuts.append((iofs, symname(*d['imm'])))
                cuts.sort()
                note = f'\t; {i.mnemonic} {i.op_str} (encoded as in the original)'
                q = 0
                for k, nm in cuts:
                    if k > q:
                        w('\tdb\t' + ', '.join(f'0{x:02X}h' for x in bs[q:k]) + note)
                        note = ''
                    w(f'\tdd\t{nm}' + note)
                    note = ''
                    q = k + 4
                if q < len(bs):
                    w('\tdb\t' + ', '.join(f'0{x:02X}h' for x in bs[q:]) + note)
            else:
                w(sym_line(i, insn_line(i)))
            p += i.size
        elif p in tword:
            w(f'\tdd\tL{tword[p]:05X}')
            p += 4
        elif p in dptr:
            w(f'\tdd\t{symname(*dptr[p])}')
            p += 4
        else:
            q = p + 1
            while q < len(img) and q not in insns and q not in tword and \
                    q not in labels and not (q in dsyms and q >= code_end) \
                    and q not in dptr and q not in xrefs:
                q += 1
            for k in range(p, q, 16):
                w('\tdb\t' + ', '.join(f'0{x:02X}h' for x in img[k:min(q, k + 16)]))
            p = q
    w('_TEXT\tends')
    w('_BSS\tsegment')
    pos = len(img)
    for v in sorted(x for x in dsyms if x >= len(img)) + [bss_end]:
        if v > pos:
            w(f'\tdb\t{v - pos} dup (?)')
            pos = v
        if v < bss_end:
            w(f'D_{v:05X}\tlabel\tbyte')
    w('_BSS\tends')
    w('\tend')
    if a.probe:
        import json
        json.dump(sorted((p_, i.size) for p_, i in insns.items()),
                  open(a.out + '.insns.json', 'w'))
    open(a.out, 'w').write('\n'.join(out) + '\n')
    cov = sum(i.size for i in insns.values())
    print(f'{len(insns)} insns ({cov} bytes of {code_end}), {len(labels)} '
          f'labels, {len(spans)} tables'
          + (f'; labels inside insns: {[hex(x) for x in inside]}'
             if inside else ''))


if __name__ == '__main__':
    main()
