# The documented disassembly

The C program was written from a byte-matching, documented x86 disassembly
of the five ASPSX executables. That disassembly is not stored here: it is
generated from your own copies of the executables, and only the parts
written for this project are kept:

* `1x/names.txt`, `2x/names221.txt`, `names234.txt`, `names256.txt`: names
  of routines, labels and data, and the comment above each routine;
* `2x/raw*.txt`: instruction encodings the original's compiler chose
  (a reassembly must keep them);
* `2x/hints234.txt`: code / data boundaries the emitter cannot infer;
* `tools/`: the generator (Python 3 with capstone).

    pip install capstone
    disasm/regen.sh ASPSX105.EXE ASPSX107.EXE ASPSX221.EXE ASPSX234.EXE ASPSX256.EXE

The script checks each executable's SHA-1 and writes:

* `out/1x/aspsx.asm`: 1.05 and 1.07 in one source (`ASPSX_VER` 105 / 107);
* `out/2x/aspsx.asm` with `os.inc` (DOS / X-32 / Win32 glue) and
  `rt221.inc`, `rt234.inc`, `rt256.inc` (the compiler run-time): 2.21,
  2.34 and 2.56 in one source (`ASPSX_VER` 221 / 234 / 256).

| File | Version | SHA-1 |
|---|---|---|
| ASPSX.EXE (Psy-Q 2.6) | 1.05 | 647c43aa8846c34daea494a01e39473baa1d4f0d |
| ASPSX.EXE (Psy-Q 3.0) | 1.07 | 777c93da190d13bb0836bc1719ec68e7f341f167 |
| ASPSX.EXE (Psy-Q 3.3) | 2.21 | e8ecc5524151d3e7fca304f33aefa73d86a5acb6 |
| ASPSX.EXE (Psy-Q 3.5 / 3.6) | 2.34 | efeddd97d33c5f91ab9b545355f7ad10a7ca228e |
| ASPSX.EXE (Psy-Q 4.0) | 2.56 | 7c2c48d4cd36106f4f5eaed537d253705c292e50 |

Each routine's comment names what it does, and a `; Registers:` line
derived from the code gives its register interface. The C functions name
the routines they replace in `asm:` comments.
