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
it must succeed). Cases in tests/cases/gas/ (2.34), gas256/ (2.56) and
gas267/ (2.67) always run with --gas and their GNU as output is compared;
cases in elf256/ (2.56) run with --elf-with-gas-passthrough and have no
pass-through text, so their ELF object is compared.

A case is tests/cases/<group>/<name>.s (or .s.gz). Optional first lines:
`# options: ...` (default -G0), `# args: ...` (the whole command line), `#
mem: XXXX` (1.x: top of DOS memory, paragraphs), `# env: NAME=value ...`
(environment, e.g. SN_PATH). A directory <name>.s.files next to it is
copied into the work directory (include files).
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

# which case groups each version runs (the DOS builds 2.56D / 2.79D run
# their Win32 sibling's)
G256 = ['1x', '2x', '234p', '256']
G267 = G256 + ['267']
GROUPS = {
    '105': ['1x'],
    '107': ['1x', '107'],
    '208': ['1x', '107', '2x', '22x', '208'],
    '221': ['1x', '2x', '22x'],
    '234': ['1x', '2x', '22x', '234p'],
    '256': G256,
    '256d': G256,
    '267': G267,
    '272': G267 + ['277', '272'],
    '277': G267 + ['277'],
    '279': G267 + ['277', '279'],
    '279d': G267 + ['277', '279'],
    '281': G267 + ['277', '279', '281'],
    '286': G267 + ['277', '279', '281', '286'],
}
SLOW = {'105': ['slow']}
GAS = {'234': ['gas'], '256': ['gas256', 'elf256'], '267': ['gas267']}
# cases the originals get wrong (docs/known-differences.md): division by
# zero, 2.08 / 2.21 denormals, 2.56 - 2.86 crashes on debug directives
# outside their block, on sgt with a symbol (to 2.77), on debug records
# before the first .loc (2.67 on), on .begin (2.81 on: debug always on)
SKIP_256 = ['1x/' + n + '.s' for n in
            ['arith', 'dbg', 'dir-err', 'dir-tail', 'keywords7', 'misc3']]
SKIP = {
    '208': ['1x/arith.s', '1x/double.s'],
    '221': ['1x/arith.s', '1x/double.s'],
    '234': ['1x/arith.s'],
    '256': SKIP_256 + ['1x/operands18.s'],
}
SKIP['256d'] = SKIP['256']
SKIP['267'] = SKIP['256'] + ['256/dirs256.s']
SKIP['272'] = SKIP['267'] + ['277/obj-open.s']  # the DOS build goes on after the message
SKIP['277'] = SKIP['267']
SKIP['279'] = SKIP['279d'] = SKIP_256 + ['256/dirs256.s', '277/x277.s']   # x277: -x then a name
SKIP['281'] = SKIP['279'] + ['1x/begin.s']
SKIP['286'] = SKIP['281'] + ['1x/lcomm-g.s']    # 2.86 accepts -g0
# the Win32 builds print and record the full work path
WIN32 = ('256', '267', '277', '279', '281', '286')
CWD_256 = 'Z:\\WORK'
INI_VARS = ('SN_PATH', 'PSYQ_PATH')     # 2.77 on: removed unless a case sets them


def gas_extra(group):
    """the option a case group in GAS runs with"""
    return ['--elf-with-gas-passthrough=as'] if group.startswith('elf') else ['--gas']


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
        m = re.match(rb'# (options|args|mem|env):(.*)', line)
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
        env = {k: v for k, v in os.environ.items() if k not in INI_VARS + ('ASPSX_CWD',)}
        env.update(kv.partition('=')[::2] for kv in h.get('env', '').split())
        env.update(ASPSX_VERSION=ver,
                   ASPSX_HEAP_SIZE=f'{int(h.get("mem", "9FFF"), 16) - 0x3000:X}')
        if ver in WIN32:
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
            rc, out, obj = run(prog, ver, g, name, extra=gas_extra(g) if gas else ())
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
                      extra=gas_extra(g) if g in GAS.get(ver, []) else ())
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
        def gas_one(item):
            ver, g, name = item
            rc = run(prog, ver, g, name, extra=['--gas'])[0]
            return item, rc not in (0, 2)       # 2: an expression with no relocation
        todo = [(v, g, n) for v in GROUPS if not v.startswith('1')
                for g, n in cases(v, False) if expected(v, g, n)[0] == 0]
        with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
            for (ver, g, name), failed in ex.map(gas_one, todo):
                if failed:
                    bad += 1
                    print(f'FAIL {ver} {g}/{name} (--gas)')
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
