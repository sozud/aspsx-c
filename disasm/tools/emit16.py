"""Emit MASM source for an ASPSX 1.x image (code segment + DGROUP).

First stage: every branch target gets a label, everything else is numeric,
DGROUP is a byte blob. The point is a byte-exact round trip through ML; the
symbolisation (shiftability) is done on top of this.

    emit16.py ASPSX.EXE out.asm [--seed HEX ...]
"""
import argparse
import re
import capstone

import mz
import explore16 as X

BRANCH = X.COND | {'jmp', 'call'}
# capstone's 16-bit names that differ from MASM's
RENAME = {'cdq': 'cwd', 'cwde': 'cbw', 'xlatb': 'xlat', 'lcall': 'call',
          'ljmp': 'jmp'}
SHIFT = {'shl', 'shr', 'sal', 'sar', 'rol', 'ror', 'rcl', 'rcr'}
STRING = {'lodsb', 'lodsw', 'stosb', 'stosw', 'movsb', 'movsw', 'cmpsb',
          'cmpsw', 'scasb', 'scasw'}


def hexnum(m):
    v = int(m.group(0), 16)
    if v < 10:
        return str(v)
    s = f'{v:X}h'
    return '0' + s if s[0] in 'ABCDEF' else s


def masm_ops(op_str):
    s = op_str.replace(' + ', '+').replace(' - ', '-')
    s = re.sub(r'0x[0-9a-f]+', hexnum, s)
    # absolute memory operand without a segment: MASM needs ds: or it is
    # read as an immediate
    s = re.sub(r'(?<![a-z]:)\[([0-9][0-9A-Fa-fh]*)\]', r'ds:[\1]', s)
    s = s.replace(' ptr ptr ', ' ptr ').replace('ptr [', 'ptr ds:[') \
        if re.search(r'ptr \[[0-9]', s) else s
    return s


def full_discovery(img, code_end, seeds):
    """Explore, then repeatedly take TABLE / CODE? gaps as code or tables
    until nothing changes. Returns insns, labels, tables, gap kinds."""
    lin = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
    seeds = list(seeds)
    table_spans = {}  # start -> end
    while True:
        tables = {}
        insns, labels, _ = X.explore(img, code_end, seeds, tables)
        for b, ents in tables.items():
            if ents:
                table_spans.setdefault(b, b + 2 * len(ents))
        cov = bytearray(code_end)
        for i in insns.values():
            cov[i.address:i.address + i.size] = b'\1' * i.size
        for b, e in table_spans.items():
            cov[b:e] = b'\2' * (e - b)
        gaps, s = [], None
        for p in range(code_end + 1):
            c = cov[p] if p < code_end else 1
            if not c and s is None:
                s = p
            elif c and s is not None:
                gaps.append((s, p))
                s = None
        known = set(labels) | {0x0CE7}
        new = []
        kinds = {}
        for g, e in gaps:
            k = X.classify_gap(lin, img, g, e, known)
            kinds[g] = (e, k)
            if k == 'TABLE':
                table_spans[g] = e
                for p in range(g, e - 1, 2):
                    w = img[p] | img[p + 1] << 8
                    if 0 < w < code_end and w not in seeds:
                        new.append(w)
            elif k == 'CODE?' and g > 2 and g not in seeds:
                new.append(g)
        if not new:
            return insns, labels, table_spans, kinds
        seeds += new


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('exe')
    ap.add_argument('out')
    ap.add_argument('--seed', type=lambda s: int(s, 16), action='append',
                    default=[])
    ap.add_argument('--pad-text', type=lambda s: int(s, 16), default=None,
                    help='shift test: insert 16 bytes before this address')
    ap.add_argument('--symbols', action='store_true',
                    help='symbolise DGROUP / CS data references')
    ap.add_argument('--pad-data', type=lambda s: int(s, 16), default=None,
                    help='shift test: insert 16 bytes before this DGROUP '
                         'symbol offset')
    a = ap.parse_args()
    m = mz.load(a.exe)
    img = m.image
    dg = {m.word(l) for l in m.reloc_sites()}.pop()
    code_end = dg * 16
    relocs = set(m.reloc_sites())
    seeds = [m.entry] + a.seed
    insns, labels, tspans, kinds = full_discovery(img, code_end, seeds)
    if a.symbols:
        # code addresses handed to DOS with DS=CS (interrupt handlers) are
        # entry points too
        st0 = segment_states(insns, labels, tspans, img, code_end,
                             relocs, m.entry)
        extra = [i.operands[1].imm & 0xFFFF for p_, i in insns.items()
                 if i.mnemonic == 'mov' and len(i.operands) == 2 and
                 i.operands[1].type == capstone.x86.X86_OP_IMM and
                 i.operands[0].type == capstone.x86.X86_OP_REG and
                 i.reg_name(i.operands[0].reg) == 'dx' and
                 st0[p_].get('ds') == 'CS' and
                 (i.operands[1].imm & 0xFFFF) not in insns]
        if extra:
            insns, labels, tspans, kinds = full_discovery(
                img, code_end, seeds + extra)
    # every word of a table that is a code address becomes a label
    tword = {}
    for b, e in tspans.items():
        for p in range(b, e - 1, 2):
            w = img[p] | img[p + 1] << 8
            if 0 < w < code_end:
                labels.setdefault(w, 'case')
                tword[p] = w
    ss_lin = m.ss * 16
    dumped = len(img) > ss_lin   # unpacker rebuilt from a memory dump
    dg_size = ss_lin - code_end  # DGROUP: _DATA + _BSS
    states = segment_states(insns, labels, tspans, img, code_end, relocs,
                            m.entry) if a.symbols else {}
    dsyms, csyms = set(), set()
    SYM.clear()
    SYM['insns'] = insns
    SYM['labels'] = labels
    SYM['callregs'] = {i.reg_name(i.operands[0].reg) for i in insns.values()
                       if i.mnemonic in ('call', 'jmp') and i.operands and
                       i.operands[0].type == capstone.x86.X86_OP_REG}
    for p_, i in insns.items():
        st = states.get(p_)
        if st:
            for kind, v in mem_refs(i, st, dg_size, code_end):
                (dsyms if kind == 'D' else csyms).add(v)
    memrefs = set(dsyms)
    SYM['memrefs'] = memrefs
    SYM['relocs'] = relocs
    imms = {}
    SYM['insns'] = insns
    ptrvars = pointer_vars(insns, states, dg_size, code_end)
    SYM['codevars'] = {r[1] for p_, i in insns.items()
                       if i.mnemonic in ('jmp', 'call') and states.get(p_)
                       for r in mem_refs(i, states[p_], dg_size, code_end)
                       if r[0] == 'D' and i.operands[0].size == 2}
    for p_, i in insns.items():
        st = states.get(p_)
        r = st and store_ref(i, st, dg_size, code_end, ptrvars)
        if r:
            imms[p_] = r
            (dsyms if r[0] == 'D' else csyms).add(r[1])
    for p_, i in insns.items():
        if p_ in imms:
            continue
        st = states.get(p_)
        r = st and imm_ref(i, st, dg_size, code_end, labels)
        if r:
            imms[p_] = r
            (dsyms if r[0] == 'D' else csyms).add(r[1])
    # values that were confirmed as addresses somewhere are addresses in
    # the uncertain places too
    confirmed = {v for k, v in imms.values() if k == 'D'}
    for p_, v in SYM.get('unsure', {}).items():
        if v in confirmed:
            imms[p_] = ('D', v)
    ptr_vals = {v for k, v in imms.values() if k == 'D'}
    for p_, i in insns.items():
        if p_ in imms or i.mnemonic not in ('sub', 'add', 'cmp') or \
                len(i.operands) != 2 or \
                i.operands[1].type != capstone.x86.X86_OP_IMM or \
                i.operands[0].type != capstone.x86.X86_OP_REG:
            continue
        v = i.operands[1].imm & 0xFFFF
        if v in ptr_vals and v % 0x100 and v >= 0x100 and \
                i.operands[0].size == 2:
            imms[p_] = ('D', v)    # pointer arithmetic against a buffer
    # an immediate pointer a few bytes off a symbol the code also addresses
    # directly (e.g. `mov si, offset buf-1` before a pre-increment loop) is
    # written relative to that symbol instead of getting its own label
    from collections import Counter
    uses = Counter(v for k, v in imms.values() if k == 'D')
    for v in memrefs:
        uses[v] += 2
    memsyms = set(memrefs)
    dbase = {}
    for v in sorted(uses):
        if v in memrefs:
            continue
        near = [b for b in uses if b != v and abs(b - v) <= 2 and
                b not in dbase and (uses[b], b > v) >= (uses[v], True)]
        if near:
            dbase[v] = max(near, key=lambda b: (uses[b], b > v))
    dsyms -= set(dbase) - memsyms
    for v in csyms:
        labels.setdefault(v, 'cs data')
    SYM['dbase'] = dbase
    SYM.update(states=states, dg_size=dg_size, code_end=code_end, imms=imms,
               insns=insns)
    out = []
    w = out.append
    w('; ASPSX 1.05 -- generated by tools/aspsx/emit16.py')
    w('_TEXT\tsegment word public \'CODE\'')
    w('_TEXT\tends')
    w('_DATA\tsegment para public \'DATA\'')
    w('_DATA\tends')
    w('_BSS\tsegment para public \'BSS\'')
    w('_BSS\tends')
    w('STACK\tsegment para stack \'STACK\'')
    w('STACK\tends')
    w('DGROUP\tgroup _DATA, _BSS')
    w('_TEXT\tsegment')
    w('\tassume cs:_TEXT, ds:DGROUP, es:DGROUP, ss:nothing')
    p = 0
    inside = set()
    while p < code_end:
        if p == a.pad_text:
            w('\tdb\t16 dup (0CCh)\t; shift test padding')
        if p in labels:
            w(f'L{p:05X}:')
        if p in insns:
            i = insns[p]
            for q in range(p + 1, p + i.size):
                if q in labels:
                    inside.add(q)
            w(insn_line(i, labels, relocs))
            p += i.size
        elif p in tword:
            w(f'\tdw\tL{tword[p]:05X}')
            p += 2
        else:
            if p in relocs:
                w('\tdw\tDGROUP')
                p += 2
                continue
            q = p + 1
            while q < code_end and q not in insns and q not in tword \
                    and q not in labels and q not in relocs:
                q += 1
            for k in range(p, q, 16):
                chunk = img[k:min(q, k + 16)]
                w('\tdb\t' + ', '.join(f'0{b:02X}h' for b in chunk))
            p = q
    w('_TEXT\tends')
    w('_DATA\tsegment')
    data = img[code_end:ss_lin] if dumped else img[code_end:]
    if a.pad_data is not None:
        assert a.pad_data in dsyms, 'pad point must be a symbol'
    emit_blob(w, data, 0, dsyms, a.pad_data)
    w('_DATA\tends')
    if dumped:
        # 1.07: the de-protected file holds DGROUP, the (zero) stack and the
        # MaxPro protector's leftovers after it, all as initialised bytes
        w('_BSS\tsegment')
        w('_BSS\tends')
        stack = img[ss_lin:ss_lin + m.sp]
        assert not any(stack)
        w('STACK\tsegment')
        w(f'\tdb\t{m.sp} dup (0)')
        w('STACK\tends')
        tail = img[ss_lin + m.sp:]
        w('MAXPRO\tsegment para public \'MAXPRO\'')
        w('; leftovers of the MaxPro protector (vendor code), kept as dumped')
        for k in range(0, len(tail), 16):
            w('\tdb\t' + ', '.join(f'0{b:02X}h' for b in tail[k:k + 16]))
        w('MAXPRO\tends')
    else:
        # uninitialised tail of DGROUP up to SS, then the stack (minalloc)
        bss_off = ((len(img) + 15) & ~15) - code_end
        w('_BSS\tsegment')
        cuts = sorted(v for v in dsyms if v >= bss_off) + [dg_size]
        pos = bss_off
        for c in cuts:
            if c > pos:
                w(f'\tdb\t{c - pos} dup (?)')
                pos = c
            if c < dg_size:
                w(f'D_{c:04X}\tlabel\tbyte')
        w('_BSS\tends')
        assert all(v < len(data) or v >= bss_off for v in dsyms), \
            'symbol in DATA/BSS alignment gap'
        w('STACK\tsegment')
        w(f'\tdb\t{m.sp} dup (?)')
        w('STACK\tends')
    w(f'\tend\tL{m.entry:05X}')
    open(a.out, 'w').write('\n'.join(out) + '\n')
    if inside:
        print('labels inside instructions:',
              ' '.join(f'{q:05x}' for q in sorted(inside)))
    print(f'{len(insns)} insns, {len(labels)} labels, '
          f'{len(tspans)} tables -> {a.out}')


SYM = {}


def data_pointers(data, syms):
    """Pointer words inside DGROUP: a word straight after a NUL-terminated
    name whose value is a referenced DGROUP symbol (e.g. the section name
    table: `.text\\0` followed by the address of the section's variable)."""
    out = {}
    for o in range(1, len(data) - 1):
        v = data[o] | data[o + 1] << 8
        if data[o - 1] == 0 and v >= 0x100 and v % 0x100 and v in syms \
                and o >= 2 and 0x20 <= data[o - 2] < 0x7F:
            out[o] = v
    return out


def emit_blob(w, data, base, syms, pad=None):
    ptrs = data_pointers(data, syms) if base == 0 else {}
    cuts = sorted(v - base for v in syms if 0 <= v - base < len(data))
    pos = 0
    for c in cuts + [len(data)]:
        k = pos
        while k < c:
            if k in ptrs and k + 2 <= c:
                w(f'\tdw\toffset DGROUP:D_{ptrs[k]:04X}')
                k += 2
                continue
            e = min(c, k + 16)
            nxt = [q for q in ptrs if k < q < e]
            if nxt:
                e = min(nxt)
            w('\tdb\t' + ', '.join(f'0{b:02X}h' for b in data[k:e]))
            k = e
        if c < len(data):
            if c + base == pad:
                w('\tdb\t16 dup (0CCh)\t; shift test padding')
            w(f'D_{c + base:04X}\tlabel\tbyte')
        pos = c


def segment_states(insns, labels, tspans, img, code_end, relocs, entry):
    import sym16
    succ = {}
    calls = {}
    call_edges = set()
    for p, i in insns.items():
        mn = i.mnemonic
        nxt = p + i.size
        out = []
        op0 = i.operands[0] if i.operands else None
        imm = op0 is not None and op0.type == capstone.x86.X86_OP_IMM
        if mn in X.COND or mn.startswith('loop') or mn == 'jcxz':
            out += [op0.imm & 0xFFFF, nxt]
        elif mn == 'jmp':
            if imm:
                out.append(op0.imm & 0xFFFF)
            else:
                base = X.cs_table(i.op_str)
                if base is not None and base in tspans:
                    for q in range(base, tspans[base] - 1, 2):
                        t = img[q] | img[q + 1] << 8
                        if t in insns:
                            out.append(t)
        elif mn == 'call':
            if imm:
                calls.setdefault(op0.imm & 0xFFFF, []).append(p)
                out.append(op0.imm & 0xFFFF)  # callee sees caller's state
                call_edges.add((p, op0.imm & 0xFFFF))
            out.append(nxt)
        elif mn not in X.FLOW_END:
            out.append(nxt)
        succ[p] = [t for t in out if t in insns]
    sym16.analyze.relocs = relocs
    init = {entry: {'ds': 'PSP', 'es': 'PSP', 'ss': None, 'cs': 'CS',
                    'stack': ()}}
    # routines nobody reaches by a direct path start with unknown segments
    reached = {t for v in succ.values() for t in v} | {entry}
    for p in labels:
        if p in insns and p not in reached:
            init[p] = {'cs': 'CS', 'ds': 'DG', 'stack': ()}
    st = sym16.analyze(insns, succ, init, call_edges)
    for v in st.values():
        v['cs'] = 'CS'
    return st


SEGNAME = {capstone.x86.X86_REG_DS: 'ds', capstone.x86.X86_REG_ES: 'es',
           capstone.x86.X86_REG_SS: 'ss', capstone.x86.X86_REG_CS: 'cs'}


def mem_parts(i):
    """(seg name, base, index, disp, op) of each memory operand."""
    out = []
    for op in i.operands:
        if op.type != capstone.x86.X86_OP_MEM:
            continue
        mm = op.mem
        base = i.reg_name(mm.base) if mm.base else None
        idx = i.reg_name(mm.index) if mm.index else None
        if mm.segment:
            seg = SEGNAME[mm.segment]
        else:
            seg = 'ss' if 'bp' in (base, idx) else 'ds'
        out.append((seg, base, idx, mm.disp & 0xFFFF, op))
    return out


def mem_refs(i, st, dg_size, code_end):
    if i.mnemonic.startswith(('lods', 'stos', 'movs', 'scas', 'cmps',
                              'rep', 'xlat')):
        return []
    res = []
    for seg, base, idx, disp, op in mem_parts(i):
        if (base or idx) and (disp < 0x100 or disp >= 0xFF00):
            continue        # struct field offset, not an address
        if not (base or idx) and not (op.mem.disp or True):
            continue
        v = st.get(seg)
        if v in (None, 'bottom') and seg in ('ds', 'es') and \
                0x100 <= disp < dg_size:
            v = 'DG'   # convention: other segments use small offsets only
        if v == 'DG' and disp < dg_size:
            res.append(('D', disp))
        elif v == 'CS' and disp < code_end:
            res.append(('C', disp))
    return res


PTR_REGS = {'si', 'di', 'dx', 'bx', 'bp'}
ANY_REGS = PTR_REGS | {'ax', 'cx'}
STRING_USES = {'si': ('lods', 'movs', 'cmps', 'outs'),
               'di': ('stos', 'movs', 'cmps', 'scas', 'ins'),
               'bx': ('xlat',)}


def use_kind(i, r, insns, limit=60, depth=0):
    """Does any path from just after i use register r as a pointer
    (addressing, string op, xlat) while it still holds the value? Follows
    branches and calls (into the callee) and push/pop of r. Returns 'ptr'
    or None."""
    seen = set()
    work = [(i.address + i.size, 0, True, 0)]
    R = capstone.x86
    while work:
        p, n, live, saved = work.pop()
        key = (p, live, saved)
        if key in seen or n > limit or saved > 4:
            continue
        seen.add(key)
        j = insns.get(p)
        if j is None:
            continue
        mn = j.mnemonic
        ops = j.operands
        isr = [o.type == R.X86_OP_REG and j.reg_name(o.reg) == r for o in ops]
        if live:
            for op in ops:
                if op.type == R.X86_OP_MEM and r in (
                        j.reg_name(op.mem.base) if op.mem.base else '',
                        j.reg_name(op.mem.index) if op.mem.index else ''):
                    return 'ptr'
            if mn.split()[-1].startswith(STRING_USES.get(r, ('-',))):
                return 'ptr'
            if r == 'dx' and mn == 'int':
                return 'ptr'
            if mn == 'int' and r in ('ax', 'bx', 'cx'):
                continue          # DOS function number / handle / count
        if live and mn == 'mov' and len(ops) == 2 and isr[1] and \
                ops[0].type == R.X86_OP_REG and depth < 2:
            # copied into another register: follow the copy too
            if use_kind(j, j.reg_name(ops[0].reg), insns, limit,
                        depth + 1) == 'ptr':
                return 'ptr'
        nxt = (live, saved)
        if mn == 'push' and isr and isr[0]:
            nxt = (live, saved + 1)
        elif mn == 'pop' and isr and isr[0]:
            if saved == 0:
                continue
            nxt = (True, saved - 1)
        elif mn in ('inc', 'dec') or (mn in ('add', 'sub') and len(ops) == 2
                                     and ops[1].type == R.X86_OP_IMM and
                                     ops[1].imm & 0xFFFF < 0x10):
            pass                          # pointer stepping: still live
        elif mn in ('mov', 'push') and isr and not isr[0]:
            pass                          # only read (copied): still live
        elif any(isr):
            if not live:
                pass
            elif saved:
                nxt = (False, saved)      # clobbered, but a copy is pushed
            else:
                continue                  # used / overwritten as a value
        op0 = ops[0] if ops else None
        tgt = op0.imm & 0xFFFF if op0 is not None and \
            op0.type == R.X86_OP_IMM else None
        if mn == 'call':
            if tgt is not None and live:
                work.append((tgt, n + 1, True, 0))
            if saved:      # callers save the register around calls
                work.append((p + j.size, n + 1, False, saved))
            continue
        if mn in X.COND or mn.startswith('loop') or mn == 'jcxz':
            work.append((tgt, n + 1) + nxt)
        if mn == 'jmp':
            if tgt is not None:
                work.append((tgt, n + 1) + nxt)
            continue
        if mn in X.FLOW_END:
            continue
        work.append((p + j.size, n + 1) + nxt)
    return None


def imm_ref(i, st, dg_size, code_end, labels):
    """An address loaded into / compared with a pointer register."""
    if i.mnemonic not in ('mov', 'cmp', 'add', 'sub') or \
            len(i.operands) != 2:
        return None
    d, sop = i.operands
    if d.type != capstone.x86.X86_OP_REG or sop.type != capstone.x86.X86_OP_IMM:
        return None
    r = i.reg_name(d.reg)
    v = sop.imm & 0xFFFF
    if r not in ANY_REGS or v % 0x1000 == 0:
        return None
    if i.mnemonic != 'mov' and (r not in PTR_REGS or v < 0x100 or (
            use_kind(i, r, SYM['insns']) != 'ptr' and
            v not in SYM.get('memrefs', ()))):
        return None        # compared / added: only for a live pointer
    if i.address + i.size - 2 in SYM.get('relocs', ()):
        return None        # DGROUP paragraph, not an offset
    nx = SYM['insns'].get(i.address + i.size)
    if i.mnemonic == 'mov' and nx is not None and nx.mnemonic == 'push' \
            and nx.op_str == r and v in SYM['labels']:
        return ('C', v)    # pushed return address
    if r not in PTR_REGS:
        # ax / cx: only when the value ends up used as a pointer
        if i.mnemonic != 'mov' or v < 0x100 or \
                use_kind(i, r, SYM['insns']) != 'ptr':
            return None
    if v < 0x100:
        # small values are mostly constants: need a pointer-like use
        if v < 0x10 or i.mnemonic != 'mov' or \
                use_kind(i, r, SYM['insns']) != 'ptr':
            return None
    if st.get('ds') == 'CS' and v < code_end:
        return ('C', v)
    if r in SYM.get('callregs', ()) and v in SYM['insns'] and v % 0x100 and \
            use_kind(i, r, SYM['insns']) != 'ptr' and \
            reaches_call_reg(i, r, SYM['insns']):
        return ('C', v)    # continuation address for `call reg`
    seg = st.get('es' if r == 'di' else 'ds')
    if seg not in (None, 'bottom', 'DG'):
        return None        # e.g. si -> PSP command tail
    if v >= dg_size:
        return None
    if i.mnemonic == 'mov' and use_kind(i, r, SYM['insns']) != 'ptr' and \
            v not in SYM.get('memrefs', ()) and \
            v not in SYM.get('confirmed', ()):
        # no evidence it is an address (e.g. `mov dx,3C01h`: a MIPS opcode
        # half); a second pass accepts values confirmed elsewhere
        SYM.setdefault('unsure', {})[i.address] = v
        return None
    return ('D', v)


def pointer_vars(insns, states, dg_size, code_end):
    """DGROUP words that are loaded into a pointer register (and used as a
    pointer) or used as the offset of a far pointer (lds/les)."""
    out = set()
    for p, i in insns.items():
        st = states.get(p)
        if not st or len(i.operands) != 2:
            continue
        refs = mem_refs(i, st, dg_size, code_end)
        if not refs or refs[0][0] != 'D':
            continue
        d = i.operands[0]
        if i.mnemonic in ('lds', 'les'):
            out.add(refs[0][1])
        elif i.mnemonic == 'mov' and d.type == capstone.x86.X86_OP_REG:
            r = i.reg_name(d.reg)
            if r in ('si', 'di', 'bx', 'bp') and use_kind(i, r, insns) == 'ptr':
                out.add(refs[0][1])
    return out


def store_ref(i, st, dg_size, code_end, ptrvars):
    """`mov word ptr [V], imm` where V is a pointer variable."""
    if i.mnemonic != 'mov' or len(i.operands) != 2:
        return None
    d, sop = i.operands
    if d.type != capstone.x86.X86_OP_MEM or d.size != 2 or \
            sop.type != capstone.x86.X86_OP_IMM:
        return None
    refs = mem_refs(i, st, dg_size, code_end)
    v = sop.imm & 0xFFFF
    if refs and refs[0][0] == 'D' and refs[0][1] in SYM.get('codevars', ()) \
            and v in SYM['insns']:
        return ('C', v)    # continuation stored for `jmp word ptr [V]`
    if refs and refs[0] == ('D', refs[0][1]) and refs[0][1] in ptrvars \
            and 0x10 <= v < dg_size:
        return ('D', v)
    return None


def reaches_call_reg(i, r, insns, limit=60):
    """Is the value handed on to a `call r`: either returned right away
    (the dispatcher calls it) or passed to a routine that does `call r`?"""
    nx = insns.get(i.address + i.size)
    if nx is None:
        return False
    if nx.mnemonic == 'ret':
        return True
    if nx.mnemonic != 'call' or not nx.operands or \
            nx.operands[0].type != capstone.x86.X86_OP_IMM:
        return False
    p = nx.operands[0].imm & 0xFFFF
    seen = set()
    work = [p]
    while work and len(seen) < limit:
        p = work.pop()
        if p in seen or p not in insns:
            continue
        seen.add(p)
        j = insns[p]
        if j.mnemonic == 'call' and j.operands and \
                j.operands[0].type == capstone.x86.X86_OP_REG and \
                j.reg_name(j.operands[0].reg) == r:
            return True
        if j.mnemonic in X.COND or j.mnemonic == 'jmp':
            if j.operands and j.operands[0].type == capstone.x86.X86_OP_IMM:
                work.append(j.operands[0].imm & 0xFFFF)
            if j.mnemonic == 'jmp':
                continue
        if j.mnemonic in X.FLOW_END:
            continue
        work.append(p + j.size)
    return False


def sym_imm(i, line):
    st = SYM.get('states', {}).get(i.address)
    if not st or i.address not in SYM['imms']:
        return line
    kind, v = SYM['imms'][i.address]
    if kind == 'D':
        b = SYM['dbase'].get(v, v)
        name = f'DGROUP:D_{b:04X}' + (f'{v - b:+d}' if v != b else '')
    else:
        name = f'L{v:05X}'
    return re.sub(r', [0-9][0-9A-F]*h?$', f', offset {name}', line)


def sym_ops(i, text):
    """Replace the memory operand in MASM text by its symbolic form."""
    st = SYM.get('states', {}).get(i.address)
    if not st:
        return text
    refs = mem_refs(i, st, SYM['dg_size'], SYM['code_end'])
    if not refs:
        return text
    kind, v = refs[0]
    seg, base, idx, disp, op = mem_parts(i)[0]
    name = f'D_{v:04X}' if kind == 'D' else f'L{v:05X}'
    regs = '+'.join(r for r in (base, idx) if r)
    inner = f'[{regs}+{name}]' if regs else name
    return re.sub(r'(?:(?:cs|ds|es|ss):)?\[[^\]]*\]', f'{seg}:{inner}',
                  text, count=1)


def insn_line(i, labels, relocs):
    return sym_imm(i, sym_line(i, insn_line0(i, labels, relocs)))


def sym_line(i, line):
    if '[' not in line or line.lstrip().startswith(('db', 'dw')):
        return line
    head, _, ops = line.partition('\t')[2].partition('\t')
    return '\t' + head + '\t' + sym_ops(i, ops)


def insn_line0(i, labels, relocs):
    mn = RENAME.get(i.mnemonic, i.mnemonic)
    ops = i.op_str
    b = i.bytes
    if mn in BRANCH or mn.startswith('loop') or mn == 'jcxz':
        if i.operands and i.operands[0].type == capstone.x86.X86_OP_IMM \
                and mn not in ('call', 'jmp') or (
                    mn in ('call', 'jmp') and b[0] in (0xE8, 0xE9, 0xEB)):
            t = i.operands[0].imm & 0xFFFF
            if mn == 'jmp' and b[0] == 0xEB:
                return f'\tjmp\tshort L{t:05X}'
            return f'\t{mn}\tL{t:05X}'
    # anything with a DGROUP fixup or that we can't express yet: raw bytes
    if any(q in relocs for q in range(i.address, i.address + i.size)):
        # relocated word = DGROUP paragraph; it must be the trailing imm16
        assert i.address + i.size - 2 in relocs, i
        v = b[-2] | b[-1] << 8
        o = masm_ops(ops)
        hv = re.sub(r'0x[0-9a-f]+', hexnum, hex(v))
        assert o.endswith(hv), (o, hv)
        return f'\t{mn}\t{o[:-len(hv)]}DGROUP'
    if mn in STRING or mn == 'xlat' or mn.startswith(('rep', 'repne', 'repe')):
        parts = mn.split()
        base = parts[-1]
        pre = ' '.join(parts[:-1])
        # segment override from the prefix bytes (capstone omits it for
        # some forms, e.g. xlatb)
        pref = {0x26: 'es', 0x2E: 'cs', 0x36: 'ss', 0x3E: 'ds'}
        sg = next((pref[x] for x in b if x in pref), None)
        seg = re.match(r'(..)', sg) if sg else None
        if seg and seg.group(1) != 'ds':
            form = base[:-1] if base != 'xlat' else 'xlat'
            size = 'byte' if base.endswith('b') or base == 'xlat' else 'word'
            if base.startswith(('movs', 'cmps')):
                o = f'{size} ptr es:[di], {size} ptr {seg.group(1)}:[si]'
            elif base == 'xlat':
                o = f'byte ptr {seg.group(1)}:[bx]'
            else:
                o = f'{size} ptr {seg.group(1)}:[si]'
            return f'\t{pre + " " if pre else ""}{form}\t{o}'
        return f'\t{mn}'
    if mn in ('int',):
        return f'\tint\t{masm_ops(ops)}'
    core = b[next(k for k, x in enumerate(b)
                  if x not in (0x26, 0x2E, 0x36, 0x3E, 0xF2, 0xF3)):]
    if core[0] == 0xFF and len(core) > 1 and (core[1] >> 3) & 7 in (3, 5):
        # far indirect call/jmp through a dword
        o = masm_ops(re.sub(r'^(dword |word )?ptr ', '', i.op_str))
        kw = 'call' if (core[1] >> 3) & 7 == 3 else 'jmp'
        return f'\t{kw}\tdword ptr {o}'
    if core[0] in (0x86, 0x87) and core[1] >> 6 == 3:
        # MASM puts the first operand in modrm.reg; capstone prints r/m
        # first. Keep the original register order.
        regs = ([ 'al', 'cl', 'dl', 'bl', 'ah', 'ch', 'dh', 'bh'],
                ['ax', 'cx', 'dx', 'bx', 'sp', 'bp', 'si', 'di'])[core[0] & 1]
        r, m_ = regs[(core[1] >> 3) & 7], regs[core[1] & 7]
        return f'\txchg\t{r}, {m_}'
    if mn in SHIFT and ',' not in ops:
        ops += ', 1'
    if mn in ('les', 'lds'):
        ops = re.sub(r', ptr ', ', dword ptr ', ops)
    return f'\t{mn}\t{masm_ops(ops)}' if ops else f'\t{mn}'


if __name__ == '__main__':
    main()
