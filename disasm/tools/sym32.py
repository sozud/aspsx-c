"""Address symbolisation for the flat 32-bit ASPSX 2.x images.

The image is one flat segment: every absolute address is an offset from the
image start; addresses past its end are uninitialised memory (BSS). The
questions are which displacements / immediates are addresses, decided with
the same evidence as for 1.x (tools/aspsx/emit16.py): memory operands with
an address-sized displacement, and immediates that end up used as pointers,
that the code also addresses directly, or that are code continuations.
"""
import capstone
from capstone import x86

import emit32 as E

PTR_REGS = {'esi', 'edi', 'ebx', 'ebp', 'edx', 'eax', 'ecx'}
STRING_USES = {'esi': ('lods', 'movs', 'cmps', 'outs'),
               'edi': ('stos', 'movs', 'cmps', 'scas', 'ins'),
               'ebx': ('xlat',)}


def routine_of(c, addr):
    k = c._bisect.bisect_right(c.entries, addr) - 1
    return c.entries[k] if k >= 0 else None


class Ctx:
    def __init__(self, img, insns, labels, code_end, bss_end):
        self.img, self.insns, self.labels = img, insns, labels
        self.code_end, self.bss_end = code_end, bss_end
        self.memrefs = set()
        self.ptrargs = set()     # (routine, register): pointer parameters
        self.ptrvars = set()
        self.unsure = {}
        # return sites: routine entry (call target) -> addresses after calls
        import bisect
        self.rets = {}
        for i in insns.values():
            if i.mnemonic == 'call' and i.operands and \
                    i.operands[0].type == x86.X86_OP_IMM:
                self.rets.setdefault(i.operands[0].imm & 0xFFFFFFFF,
                                     []).append(i.address + i.size)
        self.entries = sorted(self.rets)
        self._bisect = bisect
        # variables used by `jmp dword ptr [V]` / `call dword ptr [V]`
        self.codevars = set()
        for i in insns.values():
            if i.mnemonic in ('jmp', 'call') and i.operands and \
                    i.operands[0].type == x86.X86_OP_MEM and \
                    not i.operands[0].mem.base and \
                    not i.operands[0].mem.index:
                self.codevars.add(i.operands[0].mem.disp & 0xFFFFFFFF)
        self.callregs = {i.reg_name(i.operands[0].reg) for i in insns.values()
                         if i.mnemonic in ('call', 'jmp') and i.operands and
                         i.operands[0].type == x86.X86_OP_REG}

    def kind(self, v):
        if 0x100 <= v < self.code_end:
            return 'C'
        if self.code_end <= v < self.bss_end:
            return 'D'
        return None


def mem_parts(i):
    out = []
    for op in i.operands:
        if op.type != x86.X86_OP_MEM:
            continue
        m = op.mem
        seg = i.reg_name(m.segment) if m.segment else None
        base = i.reg_name(m.base) if m.base else None
        idx = i.reg_name(m.index) if m.index else None
        out.append((seg, base, idx, m.scale, m.disp & 0xFFFFFFFF, op))
    return out


def mem_refs(c, i):
    if i.mnemonic.split()[-1] in E.STRING or i.mnemonic in ('lea',) and False:
        return []
    res = []
    for seg, base, idx, scale, disp, op in mem_parts(i):
        if seg in ('fs', 'gs'):
            continue            # other selectors (PSP, environment, DOS)
        if (base or idx) and (disp < 0x100 or disp >= 0xFFFFFF00):
            continue            # structure field offset
        k = c.kind(disp)
        if k == 'C' and base:
            continue            # base + small offset (e.g. BIOS data area)
        if k:
            res.append((k, disp))
    return res


def regname(i, op):
    return i.reg_name(op.reg) if op.type == x86.X86_OP_REG else None


def use_kind(c, i, r, limit=200):
    """Does a path after i use register r as a pointer before overwriting
    it (addressing, string operation, passed on in a copy)?"""
    seen = set()
    work = [(i.address + i.size, 0, True, 0, r)]
    while work:
        p, n, live, saved, r = work.pop()
        key = (p, live, saved, r)
        if key in seen or n > limit or saved > 4:
            continue
        seen.add(key)
        j = c.insns.get(p)
        if j is None:
            continue
        mn = j.mnemonic
        ops = j.operands
        isr = [regname(j, o) == r for o in ops]
        if live:
            for seg, base, idx, scale, disp, op in mem_parts(j):
                if r in (base, idx):
                    return 'ptr'
            if mn.split()[-1].startswith(STRING_USES.get(r, ('-',))):
                return 'ptr'
            if mn == 'int' and r == 'edx':
                return 'ptr'
            if mn == 'mov' and len(ops) == 2 and isr[1] and \
                    ops[0].type == x86.X86_OP_REG and regname(j, ops[0]) != r:
                work.append((p + j.size, n + 1, True, 0, regname(j, ops[0])))
        nxt = (live, saved)
        if mn == 'push' and isr and isr[0]:
            nxt = (live, saved + 1)
        elif mn == 'pop' and isr and isr[0]:
            if saved == 0:
                continue
            nxt = (True, saved - 1)
        elif mn in ('inc', 'dec') or (mn in ('add', 'sub') and len(ops) == 2
                                     and ops[1].type == x86.X86_OP_IMM and
                                     ops[1].imm & 0xFFFFFFFF < 0x10):
            pass
        elif mn in ('cmp', 'test') or (mn in ('mov', 'push') and isr and
                                       not isr[0]):
            pass                    # only read
        elif any(isr):
            if not live:
                pass
            elif saved:
                nxt = (False, saved)
            else:
                continue
        op0 = ops[0] if ops else None
        tgt = op0.imm & 0xFFFFFFFF if op0 is not None and \
            op0.type == x86.X86_OP_IMM else None
        if mn == 'call':
            if tgt is not None and live:
                work.append((tgt, n + 1, True, 0, r))
            if saved:
                work.append((p + j.size, n + 1, False, saved, r))
            continue
        if mn in E.COND:
            work.append((tgt, n + 1) + nxt + (r,))
        if mn == 'jmp':
            if tgt is not None:
                work.append((tgt, n + 1) + nxt + (r,))
            continue
        if mn == 'ret' and live and not saved and n < limit // 2:
            # value returned in r: follow it into the callers
            f = routine_of(c, p)
            for rs in c.rets.get(f, [])[:12]:
                work.append((rs, n + 1, True, 0, r))
            continue
        if mn in E.FLOW_END:
            continue
        work.append((p + j.size, n + 1) + nxt + (r,))
    return None


def reaches_call_reg(c, i, r):
    nx = c.insns.get(i.address + i.size)
    if nx is None:
        return False
    if nx.mnemonic == 'ret':
        return True
    if nx.mnemonic != 'call' or nx.operands[0].type != x86.X86_OP_IMM:
        return False
    work, seen = [nx.operands[0].imm & 0xFFFFFFFF], set()
    while work and len(seen) < 80:
        p = work.pop()
        if p in seen or p not in c.insns:
            continue
        seen.add(p)
        j = c.insns[p]
        if j.mnemonic == 'call' and j.operands and \
                regname(j, j.operands[0]) == r:
            return True
        if j.mnemonic in E.COND or j.mnemonic == 'jmp':
            if j.operands[0].type == x86.X86_OP_IMM:
                work.append(j.operands[0].imm & 0xFFFFFFFF)
            if j.mnemonic == 'jmp':
                continue
        if j.mnemonic in E.FLOW_END:
            continue
        work.append(p + j.size)
    return False


def is_string_start(c, v):
    """v is the start of a NUL/$-terminated printable string (6+ chars)."""
    img = c.img
    if not (c.code_end <= v < len(img)) or (v > 0 and 0x20 <= img[v - 1] < 0x7F):
        return False
    n = 0
    while v + n < len(img) and (0x20 <= img[v + n] < 0x7F or
                                img[v + n] in (9, 10, 13)):
        n += 1
    return n >= 6 and v + n < len(img) and img[v + n] in (0, 0x24)


def passed_as_ptr(c, i, r, limit=8):
    """r is handed to a routine whose parameter r is a pointer (hint)."""
    p = i.address + i.size
    for _ in range(limit):
        j = c.insns.get(p)
        if j is None:
            return False
        if j.mnemonic == 'call' and j.operands[0].type == x86.X86_OP_IMM:
            return ((j.operands[0].imm & 0xFFFFFFFF), r) in c.ptrargs
        if j.mnemonic in E.FLOW_END or j.mnemonic in E.COND:
            return False
        if j.operands and regname(j, j.operands[0]) == r:
            return False
        p += j.size
    return False


BITOPS = {'or', 'and', 'xor', 'shl', 'shr', 'sar', 'rol', 'ror', 'not'}


def first_use(c, i, r, limit=8):
    """Mnemonic of the first later instruction (straight line) that reads
    or writes r."""
    p = i.address + i.size
    for _ in range(limit):
        j = c.insns.get(p)
        if j is None or j.mnemonic in E.FLOW_END:
            return None
        if any(regname(j, o) == r for o in j.operands):
            return j.mnemonic
        if j.mnemonic == 'call':
            return 'call'
        p += j.size
    return None


def numvars(c):
    """Variables changed by bit operations (or/xor/and/shifts): they hold
    numbers (e.g. a MIPS op-code under construction), so a value stored
    into one is not an address even when it equals a label."""
    if getattr(c, '_numvars', None) is None:
        c._numvars = set()
        for i in c.insns.values():
            if i.mnemonic in ('or', 'xor', 'and', 'shl', 'shr', 'sar', 'rol',
                              'ror') and i.operands and \
                    i.operands[0].type == x86.X86_OP_MEM:
                m0 = i.operands[0].mem
                if not m0.base and not m0.index:
                    c._numvars.add(m0.disp & 0xFFFFFFFF)
    return c._numvars


def imm_ref(c, i):
    """('C'|'D', value) if the immediate of i is an address."""
    m = i.mnemonic
    ops = i.operands
    if m == 'push' and ops and ops[0].type == x86.X86_OP_IMM:
        v = ops[0].imm & 0xFFFFFFFF
        k = c.kind(v)
        if k == 'C' and v in c.insns:
            return ('C', v)         # pushed return address / handler
        if k == 'D' and (v in c.memrefs or is_string_start(c, v)):
            return ('D', v)
        return None
    if m not in ('mov', 'cmp', 'add', 'sub') or len(ops) != 2 or \
            ops[1].type != x86.X86_OP_IMM:
        return None
    v = ops[1].imm & 0xFFFFFFFF
    k = c.kind(v)
    if not k or v % 0x1000 == 0:
        return None
    if ops[0].type == x86.X86_OP_MEM:
        m0 = ops[0].mem
        if k == 'D' and not m0.base and not m0.index and \
                (m0.disp & 0xFFFFFFFF) in c.ptrvars and ops[0].size == 4:
            return ('D', v)         # stored into a pointer variable
        if not m0.base and not m0.index and \
                (m0.disp & 0xFFFFFFFF) in c.codevars and v in c.insns:
            return ('C', v)         # continuation for `jmp [V]`
        # stored to a variable: an address if the value is addressed directly
        if ops[0].size == 4 and (m0.disp & 0xFFFFFFFF) not in numvars(c) and \
                (v in c.memrefs or (k == 'C' and v in c.labels)):
            return (k, v)
        return None
    r = regname(i, ops[0])
    if r not in PTR_REGS or ops[0].size != 4:
        return None
    if k == 'C':
        if r in c.callregs and v in c.insns and reaches_call_reg(c, i, r):
            return ('C', v)
        if m == 'mov' and v in c.labels and \
                c.insns.get(i.address + i.size) is not None and \
                c.insns[i.address + i.size].mnemonic == 'push':
            return ('C', v)
        return None
    if m == 'mov':
        if use_kind(c, i, r) == 'ptr' or v in c.memrefs or \
                is_string_start(c, v) or passed_as_ptr(c, i, r):
            return ('D', v)
        if v >= len(c.img) and v % 0x100 and \
                first_use(c, i, r) not in BITOPS:
            return ('D', v)         # past the image: BSS / end-of-BSS address
        c.unsure[i.address] = v
        return None
    # cmp / add / sub with a pointer register
    if v in c.memrefs or use_kind(c, i, r) == 'ptr':
        return ('D', v)
    if v % 0x100:
        c.unsure[i.address] = v     # accepted if the value is a pointer elsewhere
    return None


def find_ptrvars(c):
    """Variables loaded into a register that is then used as a pointer."""
    for i in c.insns.values():
        if i.mnemonic != 'mov' or len(i.operands) != 2:
            continue
        d, src = i.operands
        if d.type != x86.X86_OP_REG or src.type != x86.X86_OP_MEM or \
                d.size != 4 or src.mem.base or src.mem.index:
            continue
        v = src.mem.disp & 0xFFFFFFFF
        if c.kind(v) == 'D' and use_kind(c, i, i.reg_name(d.reg)) == 'ptr':
            c.ptrvars.add(v)
