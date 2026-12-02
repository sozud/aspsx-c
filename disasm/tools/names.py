"""Apply routine / variable names to the ASPSX sources.

    names.py aspsx/1x/aspsx.asm aspsx/1x/names.txt

names.txt, one entry per line (blank lines and #-comments ignored):

    L039DB  out_word        ; Emit AX:DX (low, high) to the section buffer...
    D_1578  sect_pc         ; current section location counter (32 bit)

The first field is the generated name, the second the new one. For code
labels the text after `;` becomes the routine's header comment (continue it
on following lines that start with `;`). Entries already applied are
skipped, so the file is the record of every rename and can be re-run.
"""
import re
import sys


def parse(path):
    out = []
    cur = None
    for line in open(path).read().splitlines():
        if not line.strip() or line.lstrip().startswith('#'):
            continue
        if line.startswith(';') and cur is not None:
            cur[2].append(line[1:].strip())
            continue
        m = re.match(r'(\S+)\s+(\S+)\s*(?:;\s*(.*))?$', line)
        if not m:
            sys.exit(f'bad line: {line}')
        cur = [m.group(1), m.group(2), [m.group(3)] if m.group(3) else []]
        out.append(cur)
    return out


def apply(src, entries):
    text = open(src).read()
    for old, new, doc in entries:
        if not re.search(rf'\b{re.escape(old)}\b', text):
            if not re.search(rf'^{re.escape(new)}(:|\s+label)', text, re.M):
                print(f'warning: {old} not found', file=sys.stderr)
            continue
        # quoted strings and comments are not code
        code = '\n'.join(re.sub(r"'(?:[^']|'')*'", "''", l).split(';', 1)[0]
                         for l in text.splitlines())
        if re.search(rf'\b{re.escape(new)}\b', code):
            sys.exit(f'{new} already used')
        text = re.sub(rf"'(?:[^'\n]|'')*'|\b{re.escape(old)}\b",
                      lambda m: new if m.group(0) == old else m.group(0), text)
        if doc and old[0] in 'LK':
            hdr = '\n'.join(f'; {d}' if d else ';' for d in doc)
            block = f';\n{hdr}\n{new}:'
            text = re.sub(rf'^{re.escape(new)}:', lambda m: block, text,
                          count=1, flags=re.M)
        elif doc:
            text = re.sub(rf'^({re.escape(new)}\tlabel\t\w+)',
                          lambda m: f'{m.group(1)}\t; {doc[0]}', text,
                          count=1, flags=re.M)
    open(src, 'w').write(text)


if __name__ == '__main__':
    apply(sys.argv[1], parse(sys.argv[2]))
