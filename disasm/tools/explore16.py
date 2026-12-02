"""Recursive-descent code discovery for the 16-bit ASPSX 1.x images.

Small model: CS = image paragraph 0, DS = DGROUP (the one relocated segment
value). Prints coverage of the code segment and every indirect transfer,
which have to be resolved by hand (jump tables) and fed back as --seed.
"""
import argparse
import re
import capstone
from capstone import x86

import mz

FLOW_END = {'ret', 'retf', 'iret', 'jmp', 'ljmp'}
COND = {'je', 'jne', 'jb', 'jae', 'jbe', 'ja', 'jl', 'jge', 'jle', 'jg',
        'js', 'jns', 'jo', 'jno', 'jp', 'jnp', 'jcxz', 'loop', 'loope',
        'loopne'}


def cs_table(op_str):
    """Base of a `cs:[reg + X]` jump table, else None."""
    mt = re.search(r'cs:\[(?:bx|si|di|bp) \+ (0x[0-9a-f]+)\]', op_str)
    return int(mt.group(1), 16) if mt else None


def explore(img, code_end, seeds, tables=None):
    """tables: dict base -> list of entries, filled in as found."""
    if tables is None:
        tables = {}
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
    cs.detail = True
    insns = {}      # addr -> insn
    labels = {}     # addr -> kind ('call', 'jump')
    indirect = []   # (addr, text)
    work = list(seeds)
    for s in seeds:
        labels.setdefault(s, 'seed')
    while work:
        pc = work.pop()
        while 0 <= pc < code_end and pc not in insns:
            try:
                i = next(cs.disasm(img[pc:pc + 16], pc, 1))
            except StopIteration:
                indirect.append((pc, 'UNDECODABLE'))
                break
            insns[pc] = i
            m = i.mnemonic
            nxt = pc + i.size
            if m in COND or m in ('call', 'jmp'):
                op = i.operands[0]
                if op.type == x86.X86_OP_IMM:
                    t = op.imm & 0xffff
                    labels.setdefault(t, 'call' if m == 'call' else 'jump')
                    work.append(t)
                else:
                    base = cs_table(i.op_str)
                    if base is not None:
                        tables.setdefault(base, None)
                    indirect.append((pc, f'{m} {i.op_str}'))
            if m in FLOW_END:
                break
            pc = nxt
        if not work:
            # resolve pending cs: jump tables: entries run until the first
            # word that is not a code address or hits decoded code/targets
            for base, ents in list(tables.items()):
                if ents is not None:
                    continue
                ents, p = [], base
                lowest = code_end
                while p + 2 <= code_end and p < lowest and p not in insns:
                    w = img[p] | img[p + 1] << 8
                    if not (0 < w < code_end) or (base <= w < p + 2):
                        break
                    ents.append(w)
                    lowest = min(lowest, w) if w > base else lowest
                    p += 2
                tables[base] = ents
                for t in ents:
                    labels.setdefault(t, 'case')
                    work.append(t)
    return insns, labels, indirect


def classify_gap(lin, img, g, e, labels):
    """TABLE if most words are known labels, CODE? if it decodes linearly to
    its end and finishes with a flow end (unreferenced routine), else DATA?."""
    words = [img[p] | img[p + 1] << 8 for p in range(g, e - 1, 2)]
    if words and sum(w in labels for w in words) >= 0.6 * len(words):
        return 'TABLE'
    ins = list(lin.disasm(img[g:e], g))
    # code if it reaches a flow end before anything that looks like data
    # (`add [bx+si],al` = zero bytes: variables follow routines)
    for i in ins:
        if i.bytes[:2] == b'\0\0':
            break
        if i.mnemonic in FLOW_END:
            return 'CODE?'
    return 'DATA?'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('exe')
    ap.add_argument('--seed', type=lambda s: int(s, 16), action='append',
                    default=[])
    ap.add_argument('--list', action='store_true')
    a = ap.parse_args()
    m = mz.load(a.exe)
    dgroup = {m.word(l) for l in m.reloc_sites()}
    assert len(dgroup) == 1, dgroup
    code_end = dgroup.pop() * 16
    tables = {}
    insns, labels, ind = explore(m.image, code_end, [m.entry] + a.seed,
                                 tables)
    for b, e in sorted(tables.items()):
        print(f'table {b:05x}: {len(e)} entries')
    covered = sum(i.size for i in insns.values())
    print(f'code segment 0..{code_end:05x} ({code_end} bytes); '
          f'decoded {len(insns)} insns / {covered} bytes '
          f'({100 * covered // code_end}%), {len(labels)} labels')
    # gaps
    cov = bytearray(code_end)
    for i in insns.values():
        cov[i.address:i.address + i.size] = b'\1' * i.size
    gaps, start = [], None
    for p in range(code_end + 1):
        c = cov[p] if p < code_end else 1
        if not c and start is None:
            start = p
        elif c and start is not None:
            gaps.append((start, p))
            start = None
    print(f'{len(gaps)} gaps:')
    lin = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
    known = set(labels) | {0x0ce7}
    for g, e in gaps:
        kind = classify_gap(lin, m.image, g, e, known)
        print(f'  {g:05x}+{e - g:<5} {kind:<6} {m.image[g:g + 10].hex()}')
    print(f'{len(ind)} indirect/undecodable sites:')
    for pc, t in ind:
        print(f'  {pc:05x} {t}')
    if a.list:
        for pc in sorted(insns):
            i = insns[pc]
            if pc in labels:
                print(f'L{pc:05x}:  ; {labels[pc]}')
            print(f'  {pc:05x} {i.bytes.hex():<14} {i.mnemonic} {i.op_str}')


if __name__ == '__main__':
    main()
