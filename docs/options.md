# Command line

    aspsx [--as=<version>] [--lf] [--gas] [original options] source.s -oobject.obj

## Choosing the version

`--as=1.05`, `1.07`, `2.21`, `2.34` or `2.56` (also `105` ... `256`), or the
environment variable `ASPSX_VERSION`. Without either, 1.07 is used. Every
version behaves as its original executable does, including its messages,
console line ends and object layout; the differences are listed in
[versions.md](versions.md).

| Version | Shipped with | Notes |
|---|---|---|
| 1.05 | Psy-Q 2.6 | DOS, 16-bit |
| 1.07 | Psy-Q 3.0 | DOS, 16-bit |
| 2.21 | Psy-Q 3.3 | DOS extender (X-32) |
| 2.34 | Psy-Q 3.5 / 3.6 | DOS extender (X-32) |
| 2.56 | Psy-Q 4.0 | Win32 |

## Options that are not in the original

These start with `--`, which the originals reject, so they cannot clash
with a real option. They are taken off the command line before the
original's option parser sees it, in any position.

* `--lf`: a lone LF line end is read as CRLF, in the source and every
  included file. Output is then exactly what the original gives for the
  CRLF version of the file. Without it an LF file fails as in the
  original ("Illegal character"). Also `ASPSX_LF=1`.
* `--gas`: write GNU as source to the `-o` file instead of the object
  (implies `--lf`). See [gas-and-lf.md](gas-and-lf.md).

## Original options

As the originals parse them (the parser is reproduced, quirks included):
`-o<file>`, `-I<path>`, `-G<n>` (small data size; default 8),
`-g` / `-g0` (debug records), `-q` (no banner), `-W` (no warnings),
`-s <name>` (2.x: group and section-name prefix), `-0` (2.34 / 2.56: no
divide checks), `-u` (1.07), `-a…`, `-D`, `-f`, `-K`, `-L`, `-R`, `-v`
(accepted and ignored), and `@file` (arguments from a response file).

## Environment the originals depended on

The originals' output depends on things the C program cannot see in the
same way, so they can be set explicitly:

| Variable | Default | Meaning |
|---|---|---|
| `ASPSX_CWD` | `C:\` | the current directory as the original saw it: 2.x writes full paths of source files into debug records and messages (under Wine-like loaders 2.56 sees e.g. `Z:\...`) |
| `ASPSX_HEAP`, `ASPSX_HEAP_SIZE` | the DOS layout of a 640 KB machine | 1.x only: where DOS memory starts and how much is free (paragraphs). 1.x writes heap addresses into the object as symbol ids, and runs out of memory where the original did |
| `ASPSX_TICKS` | 0 | the BIOS timer ticks reported as elapsed time in the summary line |
