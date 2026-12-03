# Known differences from the original executables

What the originals do that this program does not reproduce. Three items can
affect a valid input (1.07 with `-g`, 2.08 / 2.21 denormal doubles, 2.x
line records before any `_` label); the rest only happen on input the
original rejects, crashes on, or handles by corrupting its own memory.
The DOS builds 2.56D and 2.79D behave as 2.56 / 2.79 unless noted.

## Valid input

**1.07 `-g`: function records after the first function.** From the second
function on, 1.07 tests a byte of the previous function's heap block
instead of the `-g` flag (DS still points at that block). That byte is
usually zero, so only the first function's records are written, and this
program does the same. When other data happens to lie there, the original
writes more records. On the Psy-Q 3.0 library sources with `-g`, 439 of
444 files match; the other 5 are multi-function files. Reproducing them
would need a byte-exact model of the original's heap contents. Without
`-g` 1.07 writes no function records and matches.

**2.08 / 2.21: denormal `.double` literals.** The 2.08 / 2.21 run-time
stores denormal results wrongly (`1e-308` comes out with twice the right mantissa; values
near 4.9e-324 give unrelated bits). Every normal value matches; 2.34 and
later store denormals correctly and match.

**2.x: `.def .bf` or `.line` before any label starting with `_`.** The
original writes a line record at a garbage address; this program writes 0.
Compiler output always has such a label first (`__gnu_compiled_c`).

## Input the original rejects or crashes on

**LF line ends (2.x, files over 16 KB).** The originals reject LF line
ends. On a large LF file 2.x's error recovery reads past its source
buffer into unrelated memory and may loop for ever; this program reports
the same first error but continues differently. (`--lf` accepts such
files.)

**2.x: the rest of a line after "Division by zero" / "Remainder by
zero".** The error report overwrites the register that holds the
expression parser's character table, so 2.x misreads the rest of that
line (`.word 7/0, 7/0` reports one error, `.word (7/0)+(7/0)` reports
"Unexpected characters at end of line"). This program reports each
division, as 1.x does.

**2.56 - 2.86 crash** (no output) where 2.21 / 2.34 read or write
harmlessly through a null pointer:

* `sgt rd, rs, symbol` (the low-half record reads operand 2's expression,
  which is a register), up to 2.77;
* debug directives outside their block: `.end`, `.frame`, `.mask`,
  `.fmask` with no open function; `.val`, `.scl`, `.size`, `.line`,
  `.type`, `.tag`, `.dim`, `.endef` with no open `.def`;
* 2.67 on: a line record (`.ln`, `.line`) or function record (`.ent`)
  before the first `.loc` (the current file is a null pointer until
  then); 2.81 and 2.86 always write debug records, so this needs no `-g`
  there;
* `.begin` at a constant (2.81 and 2.86 even without `-g`).

This program behaves as 2.21 / 2.34 there (file id 0 for the records
before `.loc`; for `.begin` at a constant, 2.21 / 2.34 read their own code
for the section id, and this program writes the same words).

**2.x: `0x80000000 / -1` and `0x80000000 % -1`.** The x86 divide
overflows: the X-32 builds stop after the banner, the Win32 builds die.
This program gives 80000000h (remainder 0).

**2.77 / 2.79: a `$gp` patch known in pass 2** (a `-x` `.extern` symbol
later given a value with `.equ`). The original indexes its pass-2 table
past the end and jumps through what follows; 2.81 added the entry
("Internal error (gp) - please report"), which this program reproduces.
For 2.77 / 2.79 it reports "internal error (patch 50)".

**1.05 - 2.72D: an object file that cannot be created.** After "Could not
open file" the originals carry on with the failed handle: 1.x, 2.08 and
2.21 also print "Error writing object file", 2.34, 2.56D and 2.72D also
"Error closing file", 2.56 / 2.67 crash. This program stops after the
message, as 2.77 does. 1.x with `-q` also echoes the command tail there;
this program prints an empty line.

**2.77 on: an INI file whose last `NOGP=` line has no line end.** The
original's line scan runs past its 16 KB buffer into its own pointers
until it meets a CR, LF, 1Ah or `[`; this program stops at the end of the
data. Only bytes there spelling a `NOGP=` line could make a difference.

**2.x debug blocks through stale pointers.** Reproducing these would need
the original's memory contents:

* a block still open at `.end`: the original writes a word read from an
  arbitrary address; this program writes the block's end address;
* 2.21: `.begin` / `.bend` outside a function stop the original with no
  output; this program ignores them, as 2.34 / 2.56 do;
* `.val` and the other `.def` operands after `.endef` write into the
  freed `.def` block (and into whatever was allocated there since); this
  program drops them.

**1.x memory overruns.** The original writes past its own buffers; what
happens then depends on what lies there. This program checks the limits
or has room instead:

* expressions of more than about 40 tokens (value stack);
* a single statement adding more than 512 bytes of code (long `.ascii`,
  long `.byte` lists);
* `.dim` with more than 9 values;
* `.frame`, `.mask`, `.bend`, `.endef`, `.dim`, `.scl` … with no current
  function or `.def`;
* `.file` names longer than 96 bytes after the path is expanded.

**1.x: a register as the right operand of an operator in an expression
left to pass 2** (`.word 2+$1`). Pass 2 jumps through a table with a
negative index and runs into unrelated code. This program stops with
"Assembler internal error". (2.x rejects it in pass 1, and this program
does too.)

**1.x `-g` with very large pass-2 record blocks.** When the object buffer
fills during line records, 1.x flushes up to an offset read from the
wrong segment. It needs about 16 KB of patch records in one block, which
compiler output never produces; this program flushes at the right offset.
