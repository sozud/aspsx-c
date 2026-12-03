"""Derive each named routine's register interface and add it to its header.

    regsum.py <ver> <source.asm> [--dump]

ver: 105 | 107 | 208 | 221 | 234 | 256 | 256d | 267 | 272 | 277 | 279 |
279d | 281 | 286. For every routine of the names file (a
routine runs from its named label to the next named code label) the code
is decoded from the original binary by recursive descent, and a backward
liveness pass over its control flow gives:

  in       registers read before they are written on some path
           (saving a register in the entry push sequence does not count)
  changes  registers written on some path and not restored (registers
           pushed on entry and popped again count as saved)
  result   CF when the routine sets it on purpose (stc / clc / cmc, or a
           routine it jumps to does): the usual SN success / error flag
  writes   variables the routine itself stores to directly (callees list
           their own)

Calls apply the callee's summary (iterated to a fixed point); `int`
counts as reading and writing the accumulator and setting CF. Indirect
calls and jumps are listed as such, their effect is unknown. The line is
written as the last line of the routine's header comment:

  ; Registers: in ESI | changes EAX ECX | result CF | writes pc (derived)

and replaced on the next run, so sources can be regenerated.
"""
import os
import re
import struct
import sys

import capstone
from capstone import x86

# executables: $ASPSX_EXE_<ver> (set by ../regen.sh); names files next to
# this directory
_D = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VER = {
    '105': (os.environ.get('ASPSX_EXE_105', ''), 'mz', 16, os.path.join(_D, '1x/names.txt')),
    '107': (os.environ.get('ASPSX_EXE_107', ''), 'mz', 16, None),
    '208': (os.environ.get('ASPSX_EXE_208', ''), 'x32', 32, os.path.join(_D, '2x/names208.txt')),
    '221': (os.environ.get('ASPSX_EXE_221', ''), 'x32', 32, os.path.join(_D, '2x/names221.txt')),
    '234': (os.environ.get('ASPSX_EXE_234', ''), 'x32', 32, os.path.join(_D, '2x/names234.txt')),
    '256': (os.environ.get('ASPSX_EXE_256', ''), 'pe', 32, os.path.join(_D, '2x/names256.txt')),
    '256d': (os.environ.get('ASPSX_EXE_256D', ''), 'x32', 32, os.path.join(_D, '2x/names256d.txt')),
    '267': (os.environ.get('ASPSX_EXE_267', ''), 'pe', 32, os.path.join(_D, '2x/names267.txt')),
    '272': (os.environ.get('ASPSX_EXE_272', ''), 'x32', 32, os.path.join(_D, '2x/names272.txt')),
    '277': (os.environ.get('ASPSX_EXE_277', ''), 'pe', 32, os.path.join(_D, '2x/names277.txt')),
    '279': (os.environ.get('ASPSX_EXE_279', ''), 'pe', 32, os.path.join(_D, '2x/names279.txt')),
    '279d': (os.environ.get('ASPSX_EXE_279D', ''), 'x32', 32, os.path.join(_D, '2x/names279d.txt')),
    '281': (os.environ.get('ASPSX_EXE_281', ''), 'pe', 32, os.path.join(_D, '2x/names281.txt')),
    '286': (os.environ.get('ASPSX_EXE_286', ''), 'pe', 32, os.path.join(_D, '2x/names286.txt')),
}
R32 = ['eax', 'ebx', 'ecx', 'edx', 'esi', 'edi', 'ebp']
R16 = ['ax', 'bx', 'cx', 'dx', 'si', 'di', 'bp', 'ds', 'es']
NORM = {}
for big, parts in (('eax', 'al ah ax'), ('ebx', 'bl bh bx'),
                   ('ecx', 'cl ch cx'), ('edx', 'dl dh dx'),
                   ('esi', 'si sil'), ('edi', 'di dil'), ('ebp', 'bp bpl')):
    NORM[big] = big
    for p in parts.split():
        NORM[p] = big
NORM16 = {'al': 'ax', 'ah': 'ax', 'ax': 'ax', 'bl': 'bx', 'bh': 'bx',
          'bx': 'bx', 'cl': 'cx', 'ch': 'cx', 'cx': 'cx', 'dl': 'dx',
          'dh': 'dx', 'dx': 'dx', 'si': 'si', 'di': 'di', 'bp': 'bp',
          'ds': 'ds', 'es': 'es'}
COND = {'ja', 'jae', 'jb', 'jbe', 'jc', 'jcxz', 'jecxz', 'je', 'jg', 'jge',
        'jl', 'jle', 'jna', 'jnae', 'jnb', 'jnbe', 'jnc', 'jne', 'jng', 'jnge',
        'jnl', 'jnle', 'jno', 'jnp', 'jns', 'jnz', 'jo', 'jp', 'jpe', 'jpo',
        'js', 'jz', 'loop', 'loope', 'loopne', 'loopz', 'loopnz'}


# DOS int 21h functions used by ASPSX: registers read (besides AH / AX)
# and written (besides AX and CF)
DOS = {0x02: ('d', ''), 0x06: ('d', ''), 0x09: ('d', ''), 0x0B: ('', ''),
       0x0E: ('d', ''), 0x19: ('', ''), 0x1A: ('d', ''), 0x25: ('d', ''),
       0x2A: ('', 'cd'), 0x2C: ('', 'cd'), 0x30: ('', 'bc'), 0x35: ('', 'b'),
       0x36: ('d', 'bcd'), 0x3C: ('cd', ''), 0x3D: ('d', ''), 0x3E: ('b', ''),
       0x3F: ('bcd', ''), 0x40: ('bcd', ''), 0x41: ('d', ''), 0x42: ('bcd', 'd'),
       0x43: ('cd', 'c'), 0x44: ('bcd', 'd'), 0x45: ('b', ''), 0x47: ('ds', ''),
       0x48: ('b', 'b'), 0x49: ('', ''), 0x4A: ('b', 'b'), 0x4C: ('', ''),
       0x4E: ('cd', ''), 0x4F: ('', ''), 0x56: ('dD', ''), 0x58: ('b', '')}


def dos_function(i):
    """AH for an `int 21h`: the nearest mov ah / mov ax before it."""
    return getattr(i, 'dos_ah', None)


def dos_regs(i, bits):
    names = {'b': 'bx', 'c': 'cx', 'd': 'dx', 's': 'si', 'D': 'di'}
    w = (lambda r: r if bits == 16 else NORM.get('e' + r, 'e' + r))
    acc = w('ax')
    ah = getattr(i, 'dos_ah', None)
    if i.operands and i.operands[0].type == x86.X86_OP_IMM and \
            i.operands[0].imm in (0x16, 0x1A):
        # BIOS keyboard / timer: AH selects the function; results in AX
        # (and CX:DX for the timer)
        R = {acc}
        W = {acc} | ({w('cx'), w('dx')} if i.operands[0].imm == 0x1A else set())
    elif i.operands and i.operands[0].type == x86.X86_OP_IMM and \
            i.operands[0].imm == 0x21 and ah in DOS:
        rd_, wr_ = DOS[ah]
        R = {acc} | {w(names[c]) for c in rd_}
        W = {acc} | {w(names[c]) for c in wr_}
    else:
        R = {acc, w('bx'), w('cx'), w('dx')}
        W = {acc}
    if bits == 16:
        R |= {'ds'}
    return R, W


def image(ver):
    path, kind, bits, _ = VER[ver]
    d = open(path, 'rb').read()
    if kind == 'mz':
        hdr = struct.unpack_from('<H', d, 8)[0] * 16
        return d[hdr:], 0
    if kind == 'x32':
        return d[18297:], 0
    import pefile
    pe = pefile.PE(path)
    s = [x for x in pe.sections if x.Name.startswith(b'BEGTEXT')][0]
    return s.get_data(), 0x400000 + s.VirtualAddress


def routines_of(names_path, src):
    """address -> name for named code labels present in the source."""
    present = set(re.findall(r'^([A-Za-z_]\w*):$', src, re.M))
    # tables / data in the code section (optab, ini_keywords, ...) are not
    # routines: their label is followed by data, not by an instruction
    # (raw-encoded instructions carry an "(encoded as" comment)
    present -= set(m.group(1) for m in re.finditer(
        r'^([A-Za-z_]\w*):\n\td[bdw]\t(?![^\n]*encoded as)', src, re.M))
    out = {}
    for m in re.finditer(r'^L([0-9A-F]{4,6})\t(\S+)', open(names_path).read(), re.M):
        if m.group(2) in present:
            out[int(m.group(1), 16)] = m.group(2)
    return out


def dsym_names(names_path):
    out = {}
    for m in re.finditer(r'^D_([0-9A-F]{4,6})\t(\S+)', open(names_path).read(), re.M):
        out[int(m.group(1), 16)] = m.group(2)
    return out


class Sum:
    def __init__(self):
        self.ins, self.chg, self.cf, self.writes = set(), set(), False, set()
        self.stores = set()     # registers only stored to memory (saved)
        self.indirect = False
        self.out, self.flags, self.callers = set(), set(), 0
        self.sites = []         # (call / tail-jump address, target, live after)
        self.returns = True
        self.retpop = 0         # bytes of stack arguments removed by ret N
        self.table_exit = False # a jump table whose targets return
        self.abandons = set()   # code pointer variables it can jump through
        self.esc = set()        # registers read only for escape codes in a string

    def key(self):
        return (frozenset(self.ins), frozenset(self.chg), self.cf,
                frozenset(self.writes), self.indirect, frozenset(self.stores),
                self.returns, self.retpop, frozenset(self.esc))


def analyse(ver, src):
    path, kind, bits, names_path = VER[ver]
    img, base = image(ver)
    md = capstone.Cs(capstone.CS_ARCH_X86,
                     capstone.CS_MODE_16 if bits == 16 else capstone.CS_MODE_32)
    md.detail = True
    norm = NORM16 if bits == 16 else NORM
    regs = R16 if bits == 16 else R32
    rout = routines_of(names_path, src)
    dnames = dsym_names(names_path)
    starts = sorted(rout)
    ends = {a: (starts[k + 1] if k + 1 < len(starts) else base + len(img))
            for k, a in enumerate(starts)}

    def rd(i):
        try:
            r, w = i.regs_access()
        except capstone.CsError:
            return set(), set()
        R = {norm[i.reg_name(x)] for x in r if i.reg_name(x) in norm}
        W = {norm[i.reg_name(x)] for x in w if i.reg_name(x) in norm}
        if i.mnemonic in ('xor', 'sub', 'sbb') and len(i.operands) == 2 and \
                all(o.type == x86.X86_OP_REG for o in i.operands) and \
                i.operands[0].reg == i.operands[1].reg:
            R -= {norm.get(i.reg_name(i.operands[0].reg))}
        if i.mnemonic == 'int':
            R, W = dos_regs(i, bits)
        return R, W

    decoded = {}

    def decode(a):
        if a not in decoded:
            o = a - base
            if not 0 <= o < len(img):
                decoded[a] = None
            else:
                try:
                    decoded[a] = next(md.disasm(img[o:o + 16], a, 1))
                except StopIteration:
                    decoded[a] = None
        return decoded[a]

    def target(i):
        if i.operands and i.operands[0].type == x86.X86_OP_IMM:
            return i.operands[0].imm & (0xFFFF if bits == 16 else 0xFFFFFFFF)
        return None

    # control flow of each routine
    cfg = {}
    for a in starts:
        lo, hi = a, ends[a]
        insns, work = {}, [a]
        named = set(rout)
        last_ah = None
        while work:
            pc = work.pop()
            last_ah = None
            # follow the code wherever it goes (shared tails outside the
            # range included) up to another named routine: entering one is
            # a tail call into it
            while pc not in insns and (pc == a or pc not in named) and \
                    base <= pc < base + len(img) and len(insns) < 4000:
                i = decode(pc)
                if i is None:
                    break
                insns[pc] = i
                m = i.mnemonic
                t = target(i)
                if m == 'mov' and len(i.operands) == 2 and \
                        i.operands[0].type == x86.X86_OP_REG and \
                        i.operands[1].type == x86.X86_OP_IMM:
                    rn = i.reg_name(i.operands[0].reg)
                    if rn == 'ah':
                        last_ah = i.operands[1].imm & 0xFF
                    elif rn in ('ax', 'eax'):
                        last_ah = (i.operands[1].imm >> 8) & 0xFF
                if m in COND or m == 'jmp':
                    if t is not None and t not in named:
                        work.append(t)
                if m in ('ret', 'retf', 'iret', 'iretd', 'jmp', 'hlt') or \
                        m.startswith('ret'):
                    break
                pc += i.size
        # DOS function number of each int: the nearest mov ah / mov ax
        # before it in address order, if nothing else writes AX in between
        order_ = sorted(insns)
        for k, q in enumerate(order_):
            if insns[q].mnemonic != 'int':
                continue
            ah = None
            for q2 in reversed(order_[max(0, k - 12):k]):
                j = insns[q2]
                if j.mnemonic == 'mov' and len(j.operands) == 2 and \
                        j.operands[0].type == x86.X86_OP_REG and \
                        j.operands[1].type == x86.X86_OP_IMM:
                    rn = j.reg_name(j.operands[0].reg)
                    if rn == 'ah':
                        ah = j.operands[1].imm & 0xFF
                        break
                    if rn in ('ax', 'eax'):
                        ah = (j.operands[1].imm >> 8) & 0xFF
                        break
                try:
                    _, w = j.regs_access()
                except capstone.CsError:
                    break
                if any(j.reg_name(x) in ('ah', 'ax', 'eax') for x in w):
                    break
            insns[q].dos_ah = ah
        cfg[a] = insns

    esz = 2 if bits == 16 else 4

    # jump tables from the source: a label followed (and, for tables with
    # negative indexes, preceded) by dd / dw lines naming routines
    name2addr = {n: a_ for a_, n in rout.items()}
    for m_ in re.finditer(r'^L([0-9A-F]{4,6})\t(\S+)', open(names_path).read(), re.M):
        name2addr.setdefault(m_.group(2), int(m_.group(1), 16))

    def addr_of(sym):
        if sym in name2addr:
            return name2addr[sym]
        m_ = re.match(r'^[LK]([0-9A-F]{4,6})$', sym)
        return int(m_.group(1), 16) if m_ else None
    SL = src.split('\n')
    tables = {}
    for k, l in enumerate(SL):
        m_ = re.match(r'^([A-Za-z_]\w*):$', l)
        if not m_:
            continue
        ta = addr_of(m_.group(1))
        if ta is None:
            continue
        ents = []
        for step in (1, -1):
            q = k + step
            while 0 <= q < len(SL):
                x = SL[q]
                if x.startswith(';') or x in ('ENDIF', 'ELSE') or x.startswith('IF '):
                    q += step
                    continue
                mm = re.match(r'^\td[wd]\t(\w+)$', x)
                if not mm:
                    break
                v = addr_of(mm.group(1))
                if v in rout:
                    ents.append(v)
                q += step
        if ents:
            tables[ta] = ents

    # code pointer variables (`mov var, offset label`): a jmp through one is
    # the error recovery (err_resume) or a continuation, not a return
    daddr = {n: a_ for a_, n in dnames.items()}
    codevars = {}
    for m_ in re.finditer(r'\tmov\t(?:dword|word) ptr (?:ds:)?\[?(\w+)\]?, offset (\w+)', src):
        var, sym = m_.group(1), m_.group(2)
        ca = addr_of(sym)
        if ca is None:
            continue
        va = daddr.get(var)
        if va is None:
            mm = re.match(r'^D_([0-9A-F]{4,6})$', var)
            va = int(mm.group(1), 16) if mm else None
        if va is not None:
            codevars.setdefault(va, (var, set()))[1].add(ca)

    def table(i):
        if not i.operands or i.operands[0].type != x86.X86_OP_MEM:
            return None
        mem = i.operands[0].mem
        if not (mem.index or mem.base) or not mem.disp:
            return None
        return tables.get(mem.disp & (0xFFFF if bits == 16 else 0xFFFFFFFF))

    sums = {a: Sum() for a in starts}
    for _ in range(12):
        changed = False
        for a in starts:
            new = summarise(a, cfg[a], ends[a], sums, rout, rd, target, regs,
                            bits, dnames, table, codevars)
            if new.key() != sums[a].key():
                sums[a] = new
                changed = True
        if not changed:
            break
    # results: what callers read after the call / test after it
    for a in starts:
        for t, kind, after, fl in sums[a].sites:
            if kind == 'call':
                sums[t].callers += 1
                sums[t].out |= after & sums[t].chg
                sums[t].flags |= fl
    for _ in range(12):
        moved = False
        for a in starts:
            for t, kind, after, fl in sums[a].sites:
                if kind == 'tail':
                    n_out = sums[t].out | (sums[a].out & sums[t].chg)
                    n_fl = sums[t].flags | sums[a].flags
                    n_c = max(sums[t].callers, sums[a].callers and 1)
                    if (n_out, n_fl, n_c) != (sums[t].out, sums[t].flags, sums[t].callers):
                        sums[t].out, sums[t].flags, sums[t].callers = n_out, n_fl, n_c
                        moved = True
        if not moved:
            break
    return rout, sums


def modified(order, insns, succ, dfn, regs, rd, popn=None, entry=None):
    """Registers that can differ from their entry value at a return:
    forward over the control flow with an abstract stack, so that a pop
    restores what the matching push saved (pushad / popad included)."""
    if not order:
        return set()
    entry = order[0] if entry is None or entry not in insns else entry
    allr = [r for r in regs if r not in ('ds', 'es')]
    state = {entry: (frozenset(), ())}
    work = [entry]
    result = set()
    steps = 0
    while work and steps < 50000:
        steps += 1
        p = work.pop()
        mod, stk = state[p]
        mod = set(mod)
        i = insns[p]
        m = i.mnemonic
        op = i.operands[0] if i.operands else None
        if m == 'push' and op is not None and op.type == x86.X86_OP_REG:
            r = (rd(i)[0] & set(regs)) or {None}
            r = next(iter(r))
            stk = stk + ((r, r in mod),)
        elif m in ('pushad', 'pushal', 'pusha', 'pushaw'):
            stk = stk + (('*', frozenset(mod)),)
        elif m == 'pop' and op is not None and op.type == x86.X86_OP_REG:
            r = next(iter((rd(i)[1] & set(regs)) or {None}))
            if stk and stk[-1][0] == r and r is not None:
                if stk[-1][1]:
                    mod.add(r)
                else:
                    mod.discard(r)
                stk = stk[:-1]
            else:
                if r:
                    mod.add(r)
                stk = stk[:-1]
        elif m in ('popad', 'popal', 'popa', 'popaw'):
            if stk and stk[-1][0] == '*':
                mod = (mod - set(allr)) | set(stk[-1][1])
                stk = stk[:-1]
            else:
                mod |= set(allr)
        elif m in ('sub', 'add') and len(i.operands) == 2 and \
                i.operands[0].type == x86.X86_OP_REG and \
                i.reg_name(i.operands[0].reg) in ('esp', 'sp') and \
                i.operands[1].type == x86.X86_OP_IMM:
            # stack frame space: as many anonymous slots
            n = (i.operands[1].imm & 0xFFFF) // (2 if 'sp' == i.reg_name(i.operands[0].reg) else 4)
            if m == 'sub':
                stk = stk + ((None, False),) * n
            else:
                stk = stk[:max(0, len(stk) - n)]
        else:
            if m == 'push':
                stk = stk + ((None, False),)
            if m == 'call' and popn and popn.get(p):
                stk = stk[:max(0, len(stk) - popn[p])]   # callee's ret N
            mod |= dfn[p]
        if m.startswith('ret') or m in ('iret', 'iretd') or \
                (not succ[p] and m != 'call' and not getattr(i, 'abandon', False)):
            result |= mod           # an exit (a call that never returns is not)
        for q in succ[p]:
            new = (frozenset(mod), stk)
            if q not in state:
                state[q] = new
                work.append(q)
            else:
                om, ostk = state[q]
                jm = om | new[0]
                js = ostk if len(ostk) >= len(stk) else stk
                if jm != om or js != ostk:
                    state[q] = (jm, js)
                    work.append(q)
    return result


def summarise(a, insns, end, sums, rout, rd, target, regs, bits, dnames,
              table=lambda i: None, codevars={}):
    s = Sum()
    order = sorted(insns)
    mns = {insns[p].mnemonic for p in order}
    all_saved = bool(mns & {'pushad', 'pusha', 'pushal', 'pushaw'}) and \
        bool(mns & {'popad', 'popa', 'popal', 'popaw'})
    # entry push sequence: saved registers
    saved, k0 = [], (order.index(a) if a in insns else 0)
    k = k0
    while k < len(order) and insns[order[k]].mnemonic == 'push' and \
            insns[order[k]].operands and \
            insns[order[k]].operands[0].type == x86.X86_OP_REG:
        i = insns[order[k]]
        r, _ = rd(i)
        saved += list(r & set(regs))
        k += 1
    entry_push = set(order[k0:k])
    popped = set()
    for p in order:
        i = insns[p]
        if i.mnemonic == 'pop' and i.operands and \
                i.operands[0].type == x86.X86_OP_REG:
            popped |= rd(i)[1]
    preserved = set(saved) & popped
    if all_saved:
        preserved |= set(regs) - {'ds', 'es'}

    # successors, uses, defs
    succ, use, dfn, suse, euse = {}, {}, {}, {}, {}
    for p in order:
        i = insns[p]
        m = i.mnemonic
        t = target(i)
        R, W = rd(i)
        if m in ('pushad', 'pusha', 'pushal', 'pushaw') and all_saved:
            R = set()
        if p in entry_push or (m == 'push' and i.operands and
                               i.operands[0].type == x86.X86_OP_REG and
                               rd(i)[0] <= popped):
            R = set()       # saving a register that is popped again
        # a register stored straight to a variable is saved, not used
        S = set()
        if m == 'mov' and len(i.operands) == 2 and \
                i.operands[0].type == x86.X86_OP_MEM and \
                not i.operands[0].mem.base and not i.operands[0].mem.index and \
                i.operands[1].type == x86.X86_OP_REG:
            S = R & set(regs)
            R = R - S
        nxt = p + i.size
        out = []
        tail = None
        tabs = table(i) if m in ('jmp', 'call') and t is None else None
        if tabs:
            # dispatch through a jump table: every entry is a possible target
            for t2 in set(tabs):
                R |= sums[t2].ins
                S |= sums[t2].stores
                W |= sums[t2].chg
                s.sites.append((p, t2, 'tail' if m == 'jmp' else 'call'))
            out = [nxt] if m == 'call' else []
            if m == 'jmp':
                s.table_exit = s.table_exit or any(sums[t2].returns for t2 in set(tabs))
        elif m == 'call':
            out = [nxt]
            if t is not None and t in sums:
                R |= sums[t].ins
                S |= sums[t].stores
                W |= sums[t].chg
                if not sums[t].returns:
                    out = []        # never comes back (fatal error exit)
            elif t is None:
                s.indirect = True
        elif m == 'jmp' and not tabs and t is None and i.operands and \
                i.operands[0].type == x86.X86_OP_MEM and \
                not i.operands[0].mem.base and not i.operands[0].mem.index and \
                (i.operands[0].mem.disp & 0xFFFFFFFF) in codevars:
            # jump through a code pointer variable: a tail call into the
            # routines stored there, or, after reloading the stack pointer
            # (the error recovery longjmp back to the statement loop), an
            # exit that abandons the routine
            var, tset = codevars[i.operands[0].mem.disp & 0xFFFFFFFF]
            tset = [x for x in tset if x in sums]
            k_ = order.index(p)
            longjmp = any(
                insns[q].mnemonic == 'mov' and len(insns[q].operands) == 2 and
                insns[q].operands[0].type == x86.X86_OP_REG and
                insns[q].reg_name(insns[q].operands[0].reg) in ('esp', 'sp') and
                insns[q].operands[1].type == x86.X86_OP_MEM
                for q in order[max(0, k_ - 4):k_])
            if longjmp or (tset and not any(sums[x].returns for x in tset)):
                s.abandons.add(var)
                i.abandon = True
            else:
                for t2 in tset:
                    R |= sums[t2].ins
                    S |= sums[t2].stores
                    W |= sums[t2].chg
                    s.sites.append((p, t2, 'tail'))
                if tset:
                    s.table_exit = s.table_exit or any(sums[x].returns for x in tset)
                else:
                    s.indirect = True
            out = []
        elif m == 'jmp' and not tabs:
            if t is None:
                s.indirect = True
            elif t in insns:
                out = [t]
            elif t in sums:
                tail = t
        elif m in COND:
            out = [nxt] + ([t] if t in insns else [])
            if t is not None and t not in insns and t in sums:
                tail = t
        elif m.startswith('ret') or m in ('iret', 'iretd', 'hlt'):
            out = []
        elif m == 'int' and getattr(i, 'dos_ah', None) == 0x4C and \
                i.operands and i.operands[0].imm == 0x21:
            out = []                # DOS exit
        else:
            out = [nxt]
        if nxt in out and nxt not in insns and nxt in sums and nxt != a:
            tail = nxt              # falls through into the next routine
        if tail is not None:
            R |= sums[tail].ins
            S |= sums[tail].stores
            W |= sums[tail].chg
            if sums[tail].cf:
                s.cf = True
        if m in ('stc', 'clc', 'cmc'):
            s.cf = True
        succ[p] = [x for x in out if x in insns]
        suse[p] = S & set(regs)
        E_ = set()
        if m == 'call' and t in sums:
            E_ |= sums[t].esc
        if tail is not None:
            E_ |= sums[tail].esc
        if tabs:
            for t2 in set(tabs):
                E_ |= sums[t2].esc
        euse[p] = E_ & set(regs)
        if m == 'call' and t in sums and not tabs:
            s.sites.append((p, t, 'call'))
        if tail is not None:
            s.sites.append((p, tail, 'tail'))
        use[p] = R & set(regs)
        dfn[p] = W & set(regs)
        s.chg |= dfn[p]
        # direct stores to variables
        if i.operands and i.operands[0].type == x86.X86_OP_MEM and \
                m not in ('cmp', 'test', 'push', 'jmp', 'call') and \
                not m.startswith('j'):
            mem = i.operands[0].mem
            if not mem.base and not mem.index and mem.disp:
                v = mem.disp & (0xFFFF if bits == 16 else 0xFFFFFFFF)
                s.writes.add(dnames.get(v, f'D_{v:0{4 if bits == 16 else 5}X}'
                                         if bits == 16 or v < 0x100000 else f'D_{v:06X}'))
    # a block that ends in an error exit (report the error, reload the
    # saved stack pointer, jump back to the statement loop) or in a call
    # that never returns (asm_fatal, exit) reads registers only as message
    # values: not part of the routine's interface
    targets_ = {target(insns[q]) for q in order}
    def fatal(q):
        j_ = insns[q]
        if getattr(j_, 'abandon', False):
            return True
        if j_.mnemonic == 'call':
            t_ = target(j_)
            return t_ in sums and not sums[t_].returns
        return False
    for k_, q in enumerate(order):
        if fatal(q):
            j = k_
            while j >= 0:
                use[order[j]] = set()
                suse[order[j]] = set()
                euse[order[j]] = set()
                if order[j] in targets_ or j == 0:
                    break
                prev = insns[order[j - 1]]
                if prev.mnemonic in COND or prev.mnemonic == 'jmp' or \
                        prev.mnemonic.startswith('ret') or \
                        prev.address + prev.size != order[j]:
                    break
                j -= 1

    # string escapes: in a routine that scans a string (lodsb, then
    # cmp al, 0FFh / '%'), code reached only through the escape branch
    # reads registers only when the string holds that escape code
    esc_edges = set()
    for k_, q in enumerate(order):
        j_ = insns[q]
        if j_.mnemonic in ('je', 'jz', 'jne', 'jnz') and k_ >= 1:
            c_ = insns[order[k_ - 1]]
            if c_.mnemonic == 'cmp' and len(c_.operands) == 2 and \
                    c_.operands[0].type == x86.X86_OP_REG and \
                    c_.reg_name(c_.operands[0].reg) == 'al' and \
                    c_.operands[1].type == x86.X86_OP_IMM and \
                    (c_.operands[1].imm & 0xFF) in (0xFF, 0x25) and \
                    any(insns[r_].mnemonic in ('lodsb', 'lods') for r_ in order[max(0, k_ - 8):k_]):
                tgt = target(j_)
                esc_to = tgt if j_.mnemonic in ('je', 'jz') else q + j_.size
                if esc_to in insns:
                    esc_edges.add((q, esc_to))
    if esc_edges and a in insns:
        seen_, work_ = set(), [a]
        while work_:
            q = work_.pop()
            if q in seen_:
                continue
            seen_.add(q)
            work_ += [x for x in succ[q] if (q, x) not in esc_edges]
        for q in order:
            if q not in seen_:
                euse[q] = euse.get(q, set()) | use[q] | suse[q]
                use[q] = set()
                suse[q] = set()

    def liveness(u):
        live = {p: set() for p in order}
        for _ in range(len(order) + 2):
            moved = False
            for p in reversed(order):
                out = set()
                for q in succ[p]:
                    out |= live[q]
                new = u[p] | (out - dfn[p])
                if new != live[p]:
                    live[p] = new
                    moved = True
            if not moved:
                break
        return live
    live = liveness(use)
    live_all = liveness({p: use[p] | suse[p] for p in order})
    s.ins = live[a] if a in insns else set()
    s.stores = (live_all[a] - s.ins) if a in insns else set()
    live_esc = liveness({p_: euse.get(p_, set()) for p_ in order})
    s.esc = (live_esc[a] - s.ins) if a in insns else set()
    popn = {}
    for p_ in order:
        j = insns[p_]
        if j.mnemonic == 'call':
            t_ = target(j)
            if t_ in sums and sums[t_].retpop:
                popn[p_] = sums[t_].retpop // (2 if bits == 16 else 4)
    s.chg = modified(order, insns, succ, dfn, regs, rd, popn, a)
    s.retpop = max((j.operands[0].imm for j in insns.values()
                    if j.mnemonic.startswith('ret') and j.operands
                    and j.operands[0].type == x86.X86_OP_IMM), default=0)
    # what is live after each call (for the callee's results), and which
    # flags the code after it tests
    tail_sites = [(p_, t, k) for p_, t, k in s.sites if k == 'tail']
    sites = []
    for p, t, kind in s.sites:
        after = set()
        for q in succ[p]:
            after |= live_all[q]
        sites.append((t, kind, after, flags_after(insns, p)))
    s.sites = sites
    # does it ever return? (a ret, an unknown jump, or a tail call into a
    # routine that returns)
    reach, work = set(), [a] if a in insns else []
    while work:
        q = work.pop()
        if q in reach:
            continue
        reach.add(q)
        work += succ[q]
    tails = {p_: t for p_, t, k in tail_sites}
    s.returns = rout.get(a) not in NORETURN and any(
        insns[q].mnemonic.startswith('ret') or insns[q].mnemonic in ('iret', 'iretd')
        or (insns[q].mnemonic == 'jmp' and target(insns[q]) is None
            and not getattr(insns[q], 'abandon', False))
        or (q in tails and sums[tails[q]].returns)
        for q in reach) or s.table_exit
    return s


# C library / Win32 exits: they do not come back
NORETURN = {'exit_', '_exit_', '__exit_', '__do_exit_with_msg__', 'abort_',
            'ExitProcess', 'ExitThread', '__fatal_runtime_error_',
            'rt_abnormal_exit'}


FLAGS_READ = {}
for f, ms in (('CF', 'jb jc jnae jae jnb jnc adc sbb rcl rcr setb setc setae '
                     'setnc setnb ja jbe jna jnbe seta setbe cmc'),
              ('ZF', 'je jz jne jnz sete setz setne setnz ja jbe jna jnbe jg '
                     'jle jng jnle seta setbe'),
              ('SF', 'js jns jl jge jnge jnl jg jle jng jnle setl setge sets'),
              ('OF', 'jo jno jl jge jnge jnl jg jle jng jnle seto')):
    for m in ms.split():
        FLAGS_READ.setdefault(m, set()).add(f)


def flags_after(insns, p):
    """Flags the caller tests after the call at p, before changing them."""
    out = set()
    q = p + insns[p].size
    for _ in range(8):
        i = insns.get(q)
        if i is None:
            break
        m = i.mnemonic
        out |= FLAGS_READ.get(m, set())
        try:
            _, w = i.regs_access()
        except capstone.CsError:
            break
        if x86.X86_REG_EFLAGS in w or m in ('call', 'ret', 'jmp') or \
                m.startswith('ret') or m in FLAGS_READ:
            break
        q += i.size
    return out


def fmt(s, bits, ver):
    up = (lambda r: r.upper())
    order = R16 if bits == 16 else R32
    regs_ = lambda xs: ' '.join(up(r) for r in order if r in xs) or '-'
    parts = ['in ' + regs_(s.ins)]
    if not s.returns:
        pass
    elif s.callers:
        parts.append('out ' + regs_(s.out))
        if s.chg - s.out:
            parts.append('clobbers ' + regs_(s.chg - s.out))
        if s.flags:
            parts.append('result ' + ' '.join(f for f in ('CF', 'ZF', 'SF', 'OF') if f in s.flags))
    else:
        parts.append('changes ' + regs_(s.chg) + ' (no direct callers)')
    if s.esc:
        parts.append('on escape codes in the string also ' + regs_(s.esc))
    if s.stores:
        parts.append('stores ' + regs_(s.stores))
    if not s.returns:
        parts.append('does not return')
    if s.writes:
        w = sorted(s.writes)
        parts.append('writes ' + ', '.join(w[:6]) + (f' +{len(w) - 6}' if len(w) > 6 else ''))
    if s.abandons:
        parts.append('error exit via ' + ', '.join(sorted(s.abandons)))
    if s.indirect:
        parts.append('indirect call / jump')
    return '; Registers: ' + ' | '.join(parts) + f' (derived, {ver[0]}.{ver[1:]})'


def main():
    ver, srcpath = sys.argv[1], sys.argv[2]
    src = open(srcpath).read()
    rout, sums = analyse(ver, src)
    bits = VER[ver][2]
    line_of = {name: fmt(sums[a], bits, ver) for a, name in rout.items()}
    if '--dump' in sys.argv:
        for a in sorted(rout):
            print(f'{a:X}\t{rout[a]}\t{line_of[rout[a]]}')
        return
    L = [l for l in src.split('\n') if not l.startswith('; Registers: ')]
    out = []
    for l in L:
        m = re.match(r'^([A-Za-z_]\w*):$', l)
        if m and m.group(1) in line_of:
            out.append(line_of[m.group(1)])
        out.append(l)
    open(srcpath, 'w').write('\n'.join(out))
    print(f'# {len(line_of)} routines summarised', file=sys.stderr)


if __name__ == '__main__':
    main()
