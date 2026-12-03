# The documented disassembly

The C program was written from a byte-matching, documented x86 disassembly
of the fourteen ASPSX executables. That disassembly is not stored here: it
is generated from your own copies of the executables, and only the parts
written for this project are kept:

* `1x/names.txt`, `2x/names<tag>.txt`: names of routines, labels and data,
  and the comment above each routine;
* `2x/raw<tag>.txt`: instruction encodings the original's compiler chose
  (a reassembly must keep them);
* `2x/hints<tag>.txt` (X-32 builds), `2x/data<tag>.txt` (Win32 builds):
  code / data boundaries the emitter cannot infer;
* `tools/`: the generator (Python 3 with capstone and pefile).

    pip install capstone pefile
    disasm/regen.sh <105> <107> <208> <221> <234> <256> <256D> <267> <272D> <277> <279> <279D> <281> <286>

with the path of each version's executable, in that order. The script
checks each executable's SHA-1 and writes:

* `out/1x/aspsx.asm`: 1.05 and 1.07 in one source (`ASPSX_VER` 105 / 107);
* `out/2x/aspsx.asm` with `os.inc` (DOS / X-32 / Win32 glue) and
  `rt221.inc`, `rt234.inc`, `rt256.inc` (the compiler run-time; versions
  linking the same library share one): the twelve 32-bit versions in one
  source (`ASPSX_VER` the version number, e.g. 286; 1256 / 1279 for the DOS
  builds 2.56D / 2.79D).

| File | Version | SHA-1 |
|---|---|---|
| ASPSX.EXE (Psy-Q 2.6) | 1.05 | 647c43aa8846c34daea494a01e39473baa1d4f0d |
| ASPSX.EXE (Psy-Q 3.0) | 1.07 | 777c93da190d13bb0836bc1719ec68e7f341f167 |
| ASPSX.EXE (Psy-Q, April 1995) | 2.08 | 67c8744dce0478bf1b4ae63425a5f2e9a6282289 |
| ASPSX.EXE (Psy-Q 3.3) | 2.21 | e8ecc5524151d3e7fca304f33aefa73d86a5acb6 |
| ASPSX.EXE (Psy-Q 3.5 / 3.6) | 2.34 | efeddd97d33c5f91ab9b545355f7ad10a7ca228e |
| ASPSX.EXE (Psy-Q 4.0) | 2.56 | 7c2c48d4cd36106f4f5eaed537d253705c292e50 |
| DOS\ASPSXD.EXE (Psy-Q 4.0) | 2.56D | 4d5ef2feefb5a284f2df26c9d3ece5d1b7bf5ab2 |
| ASPSX.EXE (Psy-Q 4.1) | 2.67 | 822d47af177a35677d35b8175fde57c65b98352d |
| ASPSXD.EXE (Psy-Q 4.3) | 2.72D | ff2b5897364cf2d3d16935951e246e90ccc78e43 |
| ASPSX.EXE (Psy-Q 4.3) | 2.77 | f615dcbff8e2e2bc76b3f4bbb03f80a5feb2301d |
| ASPSX.EXE (Psy-Q 4.4) | 2.79 | 0322137ea6bdfc7beb93474900fe922df6be1436 |
| ASPSXD.EXE | 2.79D | 6a62084749a3da7081e692eda5d0321d5475aaa0 |
| ASPSX.EXE (Psy-Q 4.5) | 2.81 | 0cd61f4a794f8f243deaa48217bb61be59608740 |
| ASPSX.EXE (Psy-Q 4.6) | 2.86 | 6bd89c639055cabd66edb196fcb325601cdb75d7 |

Each routine's comment names what it does, and a `; Registers:` line
derived from the code gives its register interface. The C functions name
the routines they replace in `asm:` comments.
