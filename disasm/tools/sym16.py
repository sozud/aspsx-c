"""Segment-register dataflow for the 16-bit ASPSX images.

For every decoded instruction, works out what DS / ES / SS hold on entry:
'DG' (DGROUP), 'CS' (the code segment), 'PSP', or None (unknown / other).
General registers carry the same kind of value so `mov ax,DGROUP; mov ds,ax`
and `push ds ... pop es` are followed. Calls are assumed to preserve the
segment registers (checked by the shift tests, not proven).
"""
from capstone import x86

SEGS = {x86.X86_REG_DS: 'ds', x86.X86_REG_ES: 'es', x86.X86_REG_SS: 'ss',
        x86.X86_REG_CS: 'cs'}
R16 = {x86.X86_REG_AX: 'ax', x86.X86_REG_BX: 'bx', x86.X86_REG_CX: 'cx',
       x86.X86_REG_DX: 'dx', x86.X86_REG_SI: 'si', x86.X86_REG_DI: 'di',
       x86.X86_REG_BP: 'bp'}
NAMES = {**SEGS, **R16}
BOT = 'bottom'   # no information yet (lattice bottom); None = conflict (top)
NOWRITE = {'cmp', 'test', 'push', 'jmp', 'call', 'out'}


def meet(a, b):
    """Lattice join. A missing key means 'no information yet' (bottom),
    None means 'conflicting / unknown' (top)."""
    if a is None:
        return b
    out = {}
    for k in set(a) | set(b):
        if k == 'stack':
            sa, sb = a.get(k), b.get(k)
            if sa is None or sb is None:
                out[k] = sa if sb is None else sb
            else:
                out[k] = tuple(x if x == y or y == BOT else
                               y if x == BOT else None
                               for x, y in zip(sa, sb)) \
                    if len(sa) == len(sb) else ()
        elif a.get(k, BOT) == BOT:
            out[k] = b.get(k, BOT)
        elif b.get(k, BOT) == BOT:
            out[k] = a[k]
        else:
            out[k] = a[k] if a[k] == b[k] else None
    return out


def transfer(i, st, relocs):
    st = dict(st)
    stack = list(st.get('stack', ()))
    m = i.mnemonic
    ops = i.operands
    end = i.address + i.size

    def val(op):
        if op.type == x86.X86_OP_REG:
            if op.reg == x86.X86_REG_CS:
                return 'CS'
            return st.get(NAMES.get(op.reg), BOT)
        if op.type == x86.X86_OP_IMM:
            # DGROUP when relocated, otherwise a fixed paragraph (BIOS data,
            # video memory...)
            return 'DG' if end - 2 in relocs else 'CONST'
        return None

    def put(op, v):
        if op.type == x86.X86_OP_REG and op.reg in NAMES:
            st[NAMES[op.reg]] = v

    if m == 'mov' and len(ops) == 2:
        put(ops[0], val(ops[1]))
        if ops[0].type == x86.X86_OP_REG and ops[0].reg == x86.X86_REG_AH \
                and ops[1].type == x86.X86_OP_IMM:
            st['ah'] = ops[1].imm
        elif ops[0].type == x86.X86_OP_REG and ops[0].reg in (
                x86.X86_REG_AX, x86.X86_REG_AH):
            st['ah'] = None
    elif m in ('xor', 'sub') and len(ops) == 2 and \
            ops[0].type == x86.X86_OP_REG and ops[1].type == x86.X86_OP_REG \
            and ops[0].reg == ops[1].reg:
        put(ops[0], 'CONST')          # zeroed register
    elif m == 'xchg' and len(ops) == 2:
        a, b = val(ops[0]), val(ops[1])
        put(ops[0], b)
        put(ops[1], a)
    elif m == 'push' and ops:
        stack.append(val(ops[0]))
    elif m == 'pushf':
        stack.append(None)
    elif m in ('pop', 'popf'):
        v = stack.pop() if stack else BOT
        if ops:
            put(ops[0], v)
    elif m in ('lds', 'les'):
        st['ds' if m == 'lds' else 'es'] = None
        put(ops[0], None)
    elif m in ('call', 'lcall'):
        for r in R16.values():
            st[r] = None
        st['es'] = None    # callees often leave es pointing elsewhere
    elif m == 'int':
        for r in ('ax', 'bx', 'cx', 'dx'):
            st[r] = None
        # DOS 35h / 2Fh return a pointer in es:bx
        if st.get('ah') in (0x35, 0x2F):
            st['es'] = None
    elif m.startswith(('lods', 'stos', 'movs', 'scas', 'cmps', 'rep')):
        pass
    elif ops and m not in NOWRITE:
        put(ops[0], None)
    if m in ('cbw', 'cwde', 'cwd', 'cdq', 'mul', 'div', 'imul', 'idiv',
             'lodsb', 'lodsw', 'xlatb', 'in'):
        st['ax'] = None
        if m in ('cwd', 'cdq', 'mul', 'div', 'imul', 'idiv'):
            st['dx'] = None
    st['stack'] = tuple(stack[-16:])
    return st


def analyze(insns, succ, entry_states, call_edges=frozenset()):
    """insns: addr->insn; succ: addr->list of successor addrs;
    entry_states: addr->state. Returns addr->state on entry."""
    state = dict(entry_states)
    work = list(entry_states)
    relocs = analyze.relocs
    while work:
        a = work.pop()
        if a not in insns:
            continue
        out = transfer(insns[a], state[a], relocs)
        for s in succ.get(a, ()):
            if (a, s) in call_edges:
                # a callee learns only what its callers know for sure
                o = {k: v for k, v in out.items()
                     if v is not None and k in ('ds', 'es', 'ss', 'cs')}
                o['stack'] = ()
                new = meet(state.get(s), o)
            else:
                new = meet(state.get(s), out)
            if new != state.get(s):
                state[s] = new
                work.append(s)
    return state
