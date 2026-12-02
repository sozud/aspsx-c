#!/usr/bin/env python3
"""Golden tests: each case assembled under each version it belongs to, its
console output, exit code and object compared with the stored result.

    tests/run.py check   [--bin build/aspsx] [--slow] [--lf] [--gas] [--jobs N]
    tests/run.py capture [--bin PROG]  [--slow]

`capture` writes tests/golden/ from a program known to equal the original
executables (the goldens shipped here were checked against them; see
docs/testing.md). `check` compares a build against them. `--lf` also runs
every case as an LF copy with --lf, which must give the same results.
`--gas` assembles every error-free 2.x case with --gas (needs no golden:
it must succeed). Cases in tests/cases/gas/ always run with --gas (2.34) and
their GNU as output is compared.

A case is tests/cases/<group>/<name>.s (or .s.gz). Optional first lines:
`# options: ...` (default -G0), `# args: ...` (the whole command line), `#
mem: XXXX` (1.x: top of DOS memory, paragraphs). A directory <name>.s.files
next to it is copied into the work directory (include files).
"""
import argparse
import concurrent.futures
import gzip
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
CASES = os.path.join(HERE, 'cases')
GOLDEN = os.path.join(HERE, 'golden')

# which case groups each version runs
GROUPS = {
    '105': ['1x'],
    '107': ['1x', '107'],
    '221': ['1x', '2x', '22x'],
    '234': ['1x', '2x', '22x', '234p'],
    '256': ['1x', '2x', '234p'],
}
SLOW = {'105': ['slow']}
GAS = {'234': ['gas']}          # assembled with --gas, the output compared
# 1.x cases the 2.x originals get wrong (docs/known-differences.md):
# division by zero, 2.21 denormals, 2.56 crashes
SKIP = {
    '221': ['1x/arith.s', '1x/double.s'],
    '234': ['1x/arith.s'],
    '256': ['1x/arith.s', '1x/dbg.s', '1x/dir-err.s', '1x/dir-tail.s',
            '1x/keywords7.s', '1x/misc3.s', '1x/operands18.s'],
}
CWD_256 = 'Z:\\WORK'        # 2.56 prints and records the full work path


def cases(ver, slow, gas=False):
    groups = GAS.get(ver, []) if gas else GROUPS[ver] + (SLOW.get(ver, []) if slow else [])
    for g in groups:
        d = os.path.join(CASES, g)
        for n in sorted(os.listdir(d)):
            if n.endswith(('.s', '.s.gz')) and f'{g}/{n}' not in SKIP.get(ver, []):
                yield g, n


def read_case(path):
    with (gzip.open if path.endswith('.gz') else open)(path, 'rb') as f:
        return f.read()


def headers(data):
    h = {}
    for line in data.split(b'\n'):
        m = re.match(rb'# (options|args|mem):(.*)', line)
        if not m:
            break
        h[m.group(1).decode()] = m.group(2).decode('latin1').strip()
    return h


def run(prog, ver, group, name, extra=(), lf=False):
    """(exit code, console output, object bytes or None)"""
    src = os.path.join(CASES, group, name)
    data = read_case(src)
    h = headers(data)
    w = tempfile.mkdtemp(prefix='aspsx-test.')
    try:
        conv = (lambda b: b.replace(b'\r\n', b'\n')) if lf else (lambda b: b)
        with open(os.path.join(w, 'in.s'), 'wb') as f:
            f.write(conv(data))
        files = src + '.files' if not src.endswith('.gz') else src[:-3] + '.files'
        if os.path.isdir(files):
            for root, _, fs in os.walk(files):
                for fn in fs:
                    rel = os.path.relpath(os.path.join(root, fn), files)
                    os.makedirs(os.path.dirname(os.path.join(w, rel)), exist_ok=True)
                    with open(os.path.join(root, fn), 'rb') as a, open(os.path.join(w, rel), 'wb') as b:
                        b.write(conv(a.read()))
        if 'args' in h:
            args = h['args'].split()
        else:
            args = (h['options'].split() if 'options' in h else ['-G0']) + ['in.s', '-oout.obj']
        env = dict(os.environ, ASPSX_VERSION=ver,
                   ASPSX_HEAP_SIZE=f'{int(h.get("mem", "9FFF"), 16) - 0x3000:X}')
        if ver == '256':
            env['ASPSX_CWD'] = CWD_256
        cmd = [prog] + (['--lf'] if lf else []) + list(extra) + args
        p = subprocess.run(cmd, cwd=w, capture_output=True, env=env, timeout=3600)
        obj = os.path.join(w, 'out.obj')
        return p.returncode, p.stdout, open(obj, 'rb').read() if os.path.exists(obj) else None
    finally:
        shutil.rmtree(w, ignore_errors=True)


def pure_crlf(path):
    """A case whose every line ends in CRLF (others, e.g. lexer tests with
    stray CR / LF bytes, have no LF equivalent)"""
    d = read_case(path)
    return d.count(b'\n') == d.count(b'\r\n') and d.count(b'\r') == d.count(b'\r\n')


def golden_paths(ver, group, name):
    base = os.path.join(GOLDEN, ver, group, re.sub(r'\.s(\.gz)?$', '', name))
    return base + '.rc', base + '.out.gz', base + '.obj'


def capture(prog, slow):
    n = 0
    for ver, gas in [(v, False) for v in GROUPS] + [(v, True) for v in GAS]:
        for g, name in cases(ver, slow, gas):
            rc, out, obj = run(prog, ver, g, name, extra=['--gas'] if gas else ())
            prc, pout, pobj = golden_paths(ver, g, name)
            os.makedirs(os.path.dirname(prc), exist_ok=True)
            open(prc, 'w').write(f'{rc}\n')
            with gzip.GzipFile(pout, 'wb', mtime=0) as f:
                f.write(out)
            if obj is not None:
                open(pobj, 'wb').write(obj)
            elif os.path.exists(pobj):
                os.remove(pobj)
            n += 1
    print(f'captured {n} results')


def expected(ver, g, name):
    prc, pout, pobj = golden_paths(ver, g, name)
    with gzip.open(pout, 'rb') as f:
        out = f.read()
    return int(open(prc).read()), out, open(pobj, 'rb').read() if os.path.exists(pobj) else None


def check(prog, slow, lf, gas, jobs):
    work = []
    for ver in GROUPS:
        for g, name in cases(ver, slow):
            work.append((ver, g, name, False))
            if lf and pure_crlf(os.path.join(CASES, g, name)):
                work.append((ver, g, name, True))
    for ver in GAS:
        for g, name in cases(ver, slow, True):
            work.append((ver, g, name, False))

    def one(item):
        ver, g, name, as_lf = item
        try:
            got = run(prog, ver, g, name, lf=as_lf,
                      extra=['--gas'] if g in GAS.get(ver, []) else ())
            want = expected(ver, g, name)
        except Exception as e:      # missing golden, timeout, ...
            return item, str(e)
        if got == want:
            return item, None
        why = []
        if got[0] != want[0]:
            why.append(f'exit code {got[0]} != {want[0]}')
        if got[1] != want[1]:
            why.append('console output differs')
        if got[2] != want[2]:
            why.append('object differs' if got[2] and want[2] else 'object presence differs')
        return item, ', '.join(why)

    bad = 0
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for (ver, g, name, as_lf), err in ex.map(one, work):
            if err:
                bad += 1
                print(f'FAIL {ver} {g}/{name}{" (--lf)" if as_lf else ""}: {err}')
    if gas:
        for ver in ('221', '234', '256'):
            for g, name in cases(ver, False):
                want = expected(ver, g, name)
                if want[0] != 0:
                    continue
                rc, out, _ = run(prog, ver, g, name, extra=['--gas'])
                if rc not in (0, 2):        # 2: an expression with no relocation
                    bad += 1
                    print(f'FAIL {ver} {g}/{name} (--gas): exit code {rc}')
    print(f'{len(work)} runs, {bad} failed')
    return bad == 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('mode', choices=['check', 'capture'])
    ap.add_argument('--bin', default=os.path.join(os.path.dirname(HERE), 'build', 'aspsx'))
    ap.add_argument('--slow', action='store_true')
    ap.add_argument('--lf', action='store_true')
    ap.add_argument('--gas', action='store_true')
    ap.add_argument('--jobs', type=int, default=os.cpu_count() or 2)
    a = ap.parse_args()
    prog = os.path.abspath(a.bin)
    if a.mode == 'capture':
        capture(prog, a.slow)
    else:
        sys.exit(0 if check(prog, a.slow, a.lf, a.gas, a.jobs) else 1)


if __name__ == '__main__':
    main()
