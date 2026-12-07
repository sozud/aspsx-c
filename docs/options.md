# Command line

    aspsx [--as=<version>] [--lf] [--gas] [original options] source.s -oobject.obj

## Choosing the version

`--as=<version>` with a version from the table (also without the dot and
in any case: `105`, `256d`), or the environment variable `ASPSX_VERSION`.
Without either, 1.07 is used. Every version behaves as its original executable does, including its messages,
console line ends and object layout; the differences are listed in
[versions.md](versions.md).

| Version | Shipped with | Notes |
|---|---|---|
| 1.05 | Psy-Q 2.6 | DOS, 16-bit |
| 1.07 | Psy-Q 3.0 | DOS, 16-bit |
| 2.08 | Psy-Q of April 1995 | DOS extender (X-32) |
| 2.21 | Psy-Q 3.3 | DOS extender (X-32) |
| 2.34 | Psy-Q 3.5 / 3.6 | DOS extender (X-32) |
| 2.56 | Psy-Q 4.0 | Win32 |
| 2.56D | Psy-Q 4.0 | DOS build (ASPSXD.EXE, X-32) |
| 2.67 | Psy-Q 4.1 | Win32 |
| 2.72 | Psy-Q 4.3 | DOS build only (ASPSXD.EXE, banner 2.72D) |
| 2.77 | Psy-Q 4.3 | Win32 |
| 2.79 | Psy-Q 4.4 | Win32 |
| 2.79D | DOS build of 2.79 | ASPSXD.EXE, X-32 |
| 2.81 | Psy-Q 4.5 | Win32 |
| 2.86 | Psy-Q 4.6 | Win32 |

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
* `--elf-with-gas-passthrough=<as>`: as `--gas`, but the `-o` file is an
  ELF object (MIPS I, relocatable), with DWARF line and function
  information under `-g`. When the source has pass-through text, its GNU
  as source is written to `<object>.s` and `<as> <args> -o <object>
  <object>.s` makes the object; `--gas-arg=<arg>`, repeated, gives the
  arguments.
* With `--gas` or `--elf-with-gas-passthrough` two original limits are
  lifted: the source file name is opened as a host path first (an
  absolute Unix path works; records keep the DOS form), and 2.x takes
  `.loc` with any number a `.file` declared, as 2.67 does.
* `--large-heap`: the heap keeps its start but runs on to the last segment
  (FFFFh) instead of ending with conventional memory: 832 KB instead of
  448 KB with the default start. Only a run that would otherwise stop with "Out of memory" can
  change. For sources with much more `.def` debug information than the
  originals handled, such as cc1 `-gcoff` output with large headers.

## Original options

As the originals parse them (the parser is reproduced, quirks included):
`-o<file>`, `-I<path>`, `-G<n>` (small data size; default 8),
`-g` / `-g0` (debug records; 2.81 always writes them and rejects `-g`,
2.86 accepts `-g`, `-g0`, `-g1` with no effect), `-q` (no banner), `-W`
(no warnings), `-s <name>` (2.x: group and section-name prefix), `-0`
(2.34 on: no divide checks), `-mips1`…`-mips4`, `-mcpu=<cpu>`, `-m4650`,
`-mfp32` / `-mfp64` (2.56 on: instruction set, CPU and FPU register
size), `-P<dir>` (2.67 on: `.file` names as `<dir>` + the base name), `-u`
(1.07), `-a…`, `-D`, `-f`, `-K`, `-L`, `-R`, `-v` (accepted and ignored),
and `@file` (arguments from a response file).

From 2.72D / 2.77:

* `-x`: `.extern sym,size` with size up to `-G` is accessed `$gp`-relative,
  unless the symbol is listed as NOGP. 2.77 takes the rest of the option
  word as the next argument.
* `-xname,...` (2.79 on): those names are NOGP; the list ends at a blank.
  `-x@file` reads the names from a file.
* INI file (2.77 on): `%SN_PATH%\SN.INI`, else `%PSYQ_PATH%\PSYQ.INI`;
  `NOGP=` lines in its `[ASPSX]` section name NOGP symbols. No file: ignored.

`-c` (2.86): a function's `.frame $sp,size` arms a 16-byte frame shrink of
its first `addiu $sp,$sp,-n` / `addiu $sp,$sp,n` pair.

Exact rules for each: [versions.md](versions.md).

## Environment the originals depended on

The originals' output depends on things the C program cannot see in the
same way, so they can be set explicitly:

| Variable | Default | Meaning |
|---|---|---|
| `ASPSX_CWD` | `C:\` | the current directory as the original saw it: 2.x writes full paths of source files into debug records and messages (under Wine-like loaders the Win32 builds see e.g. `Z:\...`; the DOS builds print it upper case) |
| `SN_PATH`, `PSYQ_PATH` | unset | 2.77 on: where the INI file is read from, as in the original |
| `ASPSX_HEAP`, `ASPSX_HEAP_SIZE` | the DOS layout of a 640 KB machine | 1.x only: where DOS memory starts and how much is free (paragraphs). 1.x writes heap addresses into the object as symbol ids, and runs out of memory where the original did |
| `ASPSX_TICKS` | 0 | the BIOS timer ticks reported as elapsed time in the summary line |
