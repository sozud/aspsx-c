# Testing

## Golden tests (`make check`)

`tests/cases/` holds the test inputs, grouped by the versions that run
them (`1x`: every version, less a few cases listed in tests/run.py that
2.x originals get wrong; `107`: 1.07; `2x`: every 2.x; `22x`: 2.21 and
2.34; `234p`: 2.34 and 2.56; `gas`: 2.34 with `--gas`, output compared;
`slow`: 1.05, only with `make check-slow`).
`tests/golden/<version>/` holds, for every case, the original's exit code,
console output and object file. `tests/run.py check` assembles each case
under each version and compares all three byte for byte; `--lf` also runs
every pure-CRLF case as an LF copy with `--lf` (which must give the same
result); `--gas` checks that every error-free 2.x case translates.

The goldens were produced with this program and are identical to the
original executables' results: in the development repository every case is
run through the original under emulation (DOS / X-32 versions under daze,
2.56 under wibo) and compared with the C, and the whole set matches. Only
2.56 runs with a fixed directory name (`ASPSX_CWD=Z:\WORK`) so that no
machine path is recorded.

## What was checked against the originals

Beyond the test cases, in the development repository:

* every compiler-generated source of the Psy-Q libraries built with each
  version (about 6,000 files from Psy-Q 2.6 - 4.0), with and without `-g`:
  identical except LF-only sources, which the originals reject (their
  error output differs), and five multi-function files with 1.07 `-g`
  (both in known-differences.md);
* branch coverage of the original executables (every version) over
  the test cases, to find untested behaviour; the result and what is left
  unreached are in [coverage.md](coverage.md);
* a full build of a PlayStation game decompilation (Twisted Metal,
  SIPS-60007) with this assembler in place of maspsx: identical ROM.
