"""Emit MASM source for ASPSX 2.56 (Win32 PE linked by Watcom WLINK).

    emitpe.py ASPSX.EXE out.asm [--raw FILE] [--data FILE] [--probe] [--pad VA]

--data lists byte ranges of BEGTEXT that are data although nothing marks
them (`lo hi` VAs in hex, hi exclusive, `#` comments): 2.77's keyword
string and one-entry jump table in the middle of code.

Every section becomes a segment at its virtual address. Unlike the DOS
versions, the base relocation table lists every absolute address in the
image, so symbols come straight from it: a relocated field is an address
(a label at its target), anything else is a number. Import table RVAs are
written as `symbol - IMAGEBASE`.
"""
import argparse
import struct

import capstone
from capstone import x86
import pefile

import emit32 as E

BASE = 0x400000


def load(path):
    pe = pefile.PE(path)
    secs = []
    for s in pe.sections:
        name = s.Name.rstrip(b'\0').decode()
        va = BASE + s.VirtualAddress
        # WLINK gives .bss a raw size but no file data (PointerToRawData 0):
        # it is uninitialised, not the file's first bytes
        data = s.get_data()[:s.SizeOfRawData] \
            if s.SizeOfRawData and s.PointerToRawData else b''
        secs.append({'name': name, 'va': va, 'data': data,
                     'raw': s.SizeOfRawData, 'ch': s.Characteristics})
    relocs = []
    for b in pe.DIRECTORY_ENTRY_BASERELOC:
        for e in b.entries:
            if e.type == 3:
                relocs.append(BASE + e.rva)
    rvas = set()
    idir = pe.OPTIONAL_HEADER.DATA_DIRECTORY[1].VirtualAddress
    for k, imp in enumerate(pe.DIRECTORY_ENTRY_IMPORT):
        d = imp.struct
        drva = idir + 20 * k
        for off in (0, 12, 16):         # OriginalFirstThunk, Name, FirstThunk
            rvas.add(BASE + drva + off)
        for th in (d.OriginalFirstThunk, d.FirstThunk):
            p = th
            while True:
                v = pe.get_dword_at_rva(p)
                if not v:
                    break
                if not v & 0x80000000:
                    rvas.add(BASE + p)
                p += 4
    entry = BASE + pe.OPTIONAL_HEADER.AddressOfEntryPoint
    return pe, secs, relocs, rvas, entry


def discover_pe(img, code_end, seeds, data, pad=frozenset()):
    """Recursive descent that never decodes across `data` bytes (relocated
    pointer words in the code section: jump / pointer tables)."""
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    cs.detail = True
    insns, labels = {}, {}
    work = list(seeds)
    for sd in seeds:
        labels.setdefault(sd, 'seed')
    while work:
        pc = work.pop()
        while 0 <= pc < code_end and pc not in insns and pc not in data \
                and pc not in pad:
            try:
                i = next(cs.disasm(img[pc:pc + 16], pc, 1))
            except StopIteration:
                break
            if any(q in data for q in range(pc, pc + i.size)):
                break
            insns[pc] = i
            m = i.mnemonic
            if m in E.COND or m in ('call', 'jmp'):
                op = i.operands[0]
                if op.type == x86.X86_OP_IMM:
                    t = op.imm & 0xFFFFFFFF
                    labels.setdefault(t, 'jump')
                    work.append(t)
            if m in E.FLOW_END:
                break
            if m == 'call' and i.operands[0].type == x86.X86_OP_IMM:
                t = i.operands[0].imm & 0xFFFFFFFF
                if 0 <= t < len(img) - 1 and 0x58 <= img[t] <= 0x5F \
                        and img[t + 1] == 0xC3:
                    break
            pc += i.size
    return insns, labels


def sec_of(secs, va):
    for s in secs:
        size = max(len(s['data']), s['raw'], 0x1000)
        if s['va'] <= va < s['va'] + size:
            return s
    return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('exe')
    ap.add_argument('out')
    ap.add_argument('--raw', default=None)
    ap.add_argument('--data', default=None)
    ap.add_argument('--probe', action='store_true')
    ap.add_argument('--pad', type=lambda s: int(s, 16), default=None)
    ap.add_argument('--pad-size', type=int, default=16)
    a = ap.parse_args()
    pe, secs, relocs, rvas, entry = load(a.exe)
    code = secs[0]
    assert code['name'] == 'BEGTEXT'
    cva, cimg = code['va'], code['data']
    mem = {}
    for s in secs:
        mem[s['name']] = s
    # flat view for reading relocated values
    def dword(va):
        s = sec_of(secs, va)
        o = va - s['va']
        return struct.unpack_from('<I', s['data'], o)[0]
    rset = set(relocs)
    targets = {dword(v) for v in relocs}
    # code discovery on BEGTEXT (offsets relative to its start)
    code_end = len(cimg)
    seeds = [entry - cva] + [t - cva for t in targets
                             if cva <= t < cva + code_end]
    # relocated words inside BEGTEXT that are not instructions are data
    # (jump tables, pointers): don't seed from their own address
    # relocated words in BEGTEXT that come in runs (4 apart) are tables
    csites = sorted(v - cva for v in relocs if cva <= v < cva + code_end)
    cset = set(csites)
    data = set()
    dec = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    dec.detail = True

    def insn_fields(o):
        # o and o + 4 as the displacement and immediate of one instruction
        # (mov dword ptr [x], offset y: C7 05 disp32 imm32), not a table
        for k in (2, 3, 4):
            try:
                i = next(dec.disasm(cimg[o - k:o - k + 16], o - k, 1))
            except StopIteration:
                continue
            if getattr(i, 'disp_offset', 0) == k and \
                    getattr(i, 'imm_offset', 0) == k + 4 and i.size == k + 8:
                return True
        return False
    pairs = set()
    for o in csites:
        if o + 4 in cset and insn_fields(o):
            pairs.update((o, o + 4))
    for o in csites:
        if o in pairs:
            continue
        if (o + 4 in cset and o + 4 not in pairs) or \
                (o - 4 in cset and o - 4 not in pairs):
            data.update(range(o, o + 4))
    if a.data:
        for l in open(a.data):
            f = l.split('#')[0].split()
            if f:
                data.update(range(int(f[0], 16) - cva, int(f[1], 16) - cva))
    seeds = sorted(set(seeds))
    lin = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    pad = set()
    while True:
        insns, labels = discover_pe(cimg, code_end, seeds, data, pad)
        # a branch target inside an instruction that starts with a 00 byte:
        # that "instruction" is alignment padding running into the target
        # routine (e.g. 00 51 52 decoded as add [ecx+52h], dl); keep the
        # padding as bytes and decode from the target
        starts = {}
        for p_, i in insns.items():
            for q in range(p_ + 1, p_ + i.size):
                starts[q] = p_
        clash = [t for t, k in labels.items() if k == 'jump' and t in starts
                 and cimg[starts[t]] == 0]
        if clash:
            for t in clash:
                pad.update(range(starts[t], t))
            continue
        cov = bytearray(code_end)
        for p_, i in insns.items():
            cov[p_:p_ + i.size] = b'\1' * i.size
        for o in data:
            cov[o] = 2
        new, g = [], None
        for p_ in range(code_end + 1):
            c = cov[p_] if p_ < code_end else 1
            if not c and g is None:
                g = p_
            elif c and g is not None:
                if E.classify_gap(lin, cimg, g, p_, set(labels)) == 'CODE?' \
                        and g not in seeds and g not in pad:
                    new.append(g)
                else:
                    # code the descent never reached (after a ret, or only
                    # reached through data): a call / jmp rel32 to a decoded
                    # instruction is code, decode from there so its target
                    # stays symbolic
                    # a relocated word that is the operand field of an
                    # instruction starting in the gap (dead code after a ret)
                    hit = None
                    for q in range(g, p_):
                        if q in cset and q not in data:
                            for k in (1, 2, 3):
                                if q - k < g:
                                    break
                                try:
                                    i = next(dec.disasm(cimg[q - k:q - k + 16], q - k, 1))
                                except StopIteration:
                                    continue
                                if k in (getattr(i, 'disp_offset', 0),
                                         getattr(i, 'imm_offset', 0)) and \
                                        q - k + i.size <= p_ and q - k not in pad:
                                    hit = q - k
                                    break
                            if hit is not None:
                                break
                    if hit is not None and hit not in seeds:
                        new.append(hit)
                        g = None
                        continue
                    for q in range(g, p_ - 4):
                        if cimg[q] in (0xE8, 0xE9) and q not in seeds \
                                and q not in pad:
                            t = q + 5 + struct.unpack_from('<i', cimg, q + 1)[0]
                            if t in insns and t in labels:
                                new.append(E.start_of(lin, cimg, g, q))
                                break
                g = None
        if not new:
            break
        seeds += new
    # a relocated site must be an operand field of its instruction
    fields = set()
    for p_, i in insns.items():
        for k in (getattr(i, 'disp_offset', 0), getattr(i, 'imm_offset', 0)):
            if k:
                fields.add(p_ + k)
    stray = [o for o in csites if o not in fields and o not in data]
    if stray:
        print('relocated words outside instruction fields:',
              [hex(cva + o) for o in stray[:10]], len(stray))
    # pointer words in the code section that are not inside instructions
    inside = set()
    for p, i in insns.items():
        inside.update(range(p, p + i.size))
    raw = set()
    if a.raw:
        raw = {int(x, 16) for x in open(a.raw).read().split()}
    # symbols: every relocated target
    labels_va = {cva + p for p in labels}
    dsyms = set()
    for t in targets:
        s = sec_of(secs, t)
        if s is code:
            labels_va.add(t)
        else:
            dsyms.add(t)
    for r in rvas:
        dsyms.add(BASE + dword(r))

    # a target inside a relocated word cannot carry a label: name it
    # relative to the word
    inner = {}
    for site in list(rset) + list(rvas):
        if sec_of(secs, site) is not code or (site - cva) not in insns:
            for k in (1, 2, 3):
                inner[site + k] = (site, k)
    for t in list(dsyms) + list(labels_va):
        if t in inner:
            base_, k = inner[t]
            (labels_va if sec_of(secs, base_) is code else dsyms).add(base_)

    def name(t):
        if t in inner:
            base_, k = inner[t]
            return f'{name(base_)}+{k}'
        s = sec_of(secs, t)
        return f'L{t:06X}' if s is code else f'D_{t:06X}'

    out = []
    w = out.append
    w('; ASPSX 2.56 (Win32) -- generated by tools/aspsx/emitpe.py')
    w('\t.386p')
    segnames = {'BEGTEXT': 'BEGTEXT', 'DGROUP': 'DATA_', '.bss': 'BSS_',
                '.idata': 'IDATA_'}
    for s in secs:
        if s['name'] == '.reloc':
            continue
        w(f"{segnames[s['name']]}\tsegment page public use32 '{s['name']}'")
        w(f"{segnames[s['name']]}\tends")
    w('PEGRP\tgroup BEGTEXT, DATA_, BSS_, IDATA_')
    w('\tassume cs:PEGRP, ds:PEGRP, es:PEGRP, ss:PEGRP')

    def emit_bytes(s, lo, hi):
        """data (or data-in-code) from section offset lo to hi"""
        p = lo
        while p < hi:
            va = s['va'] + p
            if va == a.pad:
                w(f'\tdb\t{a.pad_size} dup (0CCh)\t; shift test padding')
            if va in labels_va or va in dsyms:
                w(f'{name(va)}:' if s is code else f'{name(va)}\tlabel\tbyte')
            if va in rset and p + 4 <= hi:
                w(f'\tdd\t{name(dword(va))}')
                p += 4
                continue
            if va in rvas and p + 4 <= hi:
                w(f'\tdd\t{name(BASE + dword(va))} - {BASE:X}h')
                p += 4
                continue
            q = p + 1
            while q < hi and (s['va'] + q) not in labels_va and \
                    (s['va'] + q) not in dsyms and (s['va'] + q) not in rset \
                    and (s['va'] + q) not in rvas and \
                    (s['va'] + q) != a.pad and q - p < 16:
                q += 1
            w('\tdb\t' + ', '.join(f'0{x:02X}h' for x in s['data'][p:q]))
            p = q

    # --- BEGTEXT
    w('BEGTEXT\tsegment')
    p = 0
    while p < code_end:
        va = cva + p
        if p in insns:
            if va == a.pad:
                w(f'\tdb\t{a.pad_size} dup (0CCh)\t; shift test padding')
            if va in labels_va:
                w(f'L{va:06X}:')
            i = insns[p]
            fields = {}
            for k in (getattr(i, 'disp_offset', 0), getattr(i, 'imm_offset', 0)):
                if k and va + k in rset:
                    fields[k] = name(dword(va + k))
            if a.probe:
                w(f'\torg\t{E.hexnum(p)}')
            if p in raw or (fields and a.probe and False):
                emit_raw(w, i, fields)
            elif a.probe and (i.mnemonic in E.COND or i.mnemonic == 'jmp') \
                    and i.operands and i.operands[0].type == x86.X86_OP_IMM:
                t = i.operands[0].imm & 0xFFFFFFFF
                sz = 'short' if i.bytes[0] in (0xEB, 0xE3) or \
                    0x70 <= i.bytes[0] <= 0x7F or 0xE0 <= i.bytes[0] <= 0xE2 \
                    else 'near ptr'
                w(f'\t{i.mnemonic}\t{sz} L{cva + t:06X}')
            else:
                w(sym_line(i, cva, fields))
            p += i.size
        else:
            q = p + 1
            while q < code_end and q not in insns:
                q += 1
            emit_bytes(code, p, q)
            p = q
    w('BEGTEXT\tends')
    for s in secs[1:]:
        if s['name'] == '.reloc':
            continue
        seg = segnames[s['name']]
        w(f'{seg}\tsegment')
        if s['data']:
            emit_bytes(s, 0, len(s['data']))
        else:
            # WLINK records the BSS size as the section's raw size
            size = pe.sections[[x['name'] for x in secs].index(s['name'])].SizeOfRawData
            pos = 0
            for t in sorted(x for x in dsyms if s['va'] <= x < s['va'] + size):
                if t - s['va'] > pos:
                    w(f'\tdb\t{t - s["va"] - pos} dup (?)')
                    pos = t - s['va']
                w(f'{name(t)}\tlabel\tbyte')
            if size > pos:
                w(f'\tdb\t{size - pos} dup (?)')
        w(f'{seg}\tends')
    w(f'\tend\tL{entry:06X}')
    open(a.out, 'w').write('\n'.join(out) + '\n')
    if a.probe:
        import json
        json.dump(sorted((p_, i.size) for p_, i in insns.items()),
                  open(a.out + '.insns.json', 'w'))
    print(f'{len(insns)} insns, {len(labels_va)} code labels, '
          f'{len(dsyms)} data symbols, {len(relocs)} relocations')


def emit_raw(w, i, fields):
    bs = bytes(i.bytes)
    note = f'\t; {i.mnemonic} {i.op_str} (encoded as in the original)'
    q = 0
    for k in sorted(fields):
        if k > q:
            w('\tdb\t' + ', '.join(f'0{x:02X}h' for x in bs[q:k]) + note)
            note = ''
        w(f'\tdd\t{fields[k]}' + note)
        note = ''
        q = k + 4
    if q < len(bs):
        w('\tdb\t' + ', '.join(f'0{x:02X}h' for x in bs[q:]) + note)


def sym_line(i, cva, fields):
    line = E.insn_line(i).replace('xword ptr', 'tbyte ptr')
    # ML picks the short form by itself wherever it fits; writing `short`
    # would only turn a shifted build's longer jump into an error
    line = line.replace('\tjmp\tshort ', '\tjmp\t')
    b0 = i.bytes[0]
    if (i.mnemonic in E.COND or i.mnemonic == 'jmp') and \
            (b0 == 0xE9 or b0 == 0x0F) and i.operands and \
            i.operands[0].type == x86.X86_OP_IMM and 'near ptr' not in line:
        t = i.operands[0].imm & 0xFFFFFFFF
        if abs(t - (i.address + i.size)) < 0x100:
            # the original kept the long form; stop ML's jump relaxation
            # from shortening it into a different (smaller) fixed point
            line = line.replace('\t' + i.mnemonic + '\t',
                                '\t' + i.mnemonic + '\tnear ptr ', 1)
    # branch targets are BEGTEXT offsets in emit32's naming: rename to VAs
    import re
    line = re.sub(r'\bL([0-9A-F]{5})\b',
                  lambda m: f'L{cva + int(m.group(1), 16):06X}', line)
    if not fields:
        return line
    head, _, ops = line.partition('\t')[2].partition('\t')
    dofs = getattr(i, 'disp_offset', 0)
    iofs = getattr(i, 'imm_offset', 0)
    if dofs in fields:
        nm = fields[dofs]
        # replace the displacement number inside the memory operand
        ops = re.sub(r'\[([^\]]*?)([+-]?)(0?[0-9A-F]+h|\d+)\]',
                     lambda m: f'[{m.group(1)}{m.group(2) or ""}{nm}]'
                     if m.group(1) else f'[{nm}]', ops, count=1)
        ops = re.sub(r'ds:\[(L|D_)', r'ds:[\1', ops)
    if iofs in fields:
        nm = fields[iofs]
        ops = re.sub(r'(^|, )(0?[0-9A-F]+h|\d+)$',
                     lambda m: f'{m.group(1)}offset {nm}', ops)
    return '\t' + head + '\t' + ops


if __name__ == '__main__':
    main()
