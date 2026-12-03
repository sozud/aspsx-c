# Testing

## Golden tests (`make check`)

`tests/cases/` holds the test inputs, grouped by the versions that run
them (`1x`: every version, less a few cases listed in tests/run.py that
2.x originals get wrong; `107`: 1.07 and 2.08; `2x`: every 2.x; `22x`:
2.08 - 2.34; `208`: 2.08; `234p`: 2.34 and later; `256`:
2.56 and later; `267`: 2.67 and later; `272`: 2.72D; `277`: 2.72D and
2.77 on; `279`: 2.79 on; `281`: 2.81 and 2.86; `286`: 2.86; `gas`: 2.34
with `--gas`, output compared; `slow`: 1.05, only with `make
check-slow`). The DOS builds 2.56D / 2.79D run their Win32 sibling's
groups. tests/run.py's GROUPS and SKIP are the exact lists.
`tests/golden/<version>/` holds, for every case, the original's exit code,
console output and object file. `tests/run.py check` assembles each case
under each version and compares all three byte for byte; `--lf` also runs
every pure-CRLF case as an LF copy with `--lf` (which must give the same
result); `--gas` checks that every error-free 2.x case translates.

The goldens were produced with this program and are identical to the
original executables' results: in the development repository every case is
run through the original under emulation (DOS / X-32 versions under daze,
the Win32 builds under wibo) and compared with the C, and the whole set
matches. The Win32 builds print the full work path; they run with a fixed
directory name (`ASPSX_CWD=Z:\WORK`) so that no machine path is recorded.
The DOS builds print `C:\` paths in upper case. `SN_PATH` / `PSYQ_PATH`
are removed from the environment unless a case sets them (`# env:`).

## What was checked against the originals

Beyond the test cases, in the development repository:

* every compiler-generated source of the Psy-Q libraries built with each
  version (Psy-Q 2.6 - 4.6; from 184 files for 2.79D to about 2,500 for
  2.77 - 2.86), with and without `-g`:
  identical except LF-only sources, which the originals reject (their
  error output differs), and five multi-function files with 1.07 `-g`
  (both in known-differences.md);
* branch coverage of the original executables (every version; the DOS
  builds 2.56D / 2.79D share their Win32 sibling's code) over
  the test cases, to find untested behaviour; the result and what is left
  unreached are in [coverage.md](coverage.md);
* a full build of a PlayStation game decompilation (Twisted Metal,
  SIPS-60007) with this assembler in place of maspsx: identical ROM.
