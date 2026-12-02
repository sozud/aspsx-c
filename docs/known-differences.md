# Known differences from the original executables

What the originals do that this program does not reproduce. Two items can
affect a valid input (1.07 with `-g`, 2.21 denormal doubles); the rest only
happen on input the original rejects, crashes on, or handles by
corrupting its own memory.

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

**2.21: denormal `.double` literals.** 2.21's run-time stores denormal
results wrongly (`1e-308` comes out with twice the right mantissa; values
near 4.9e-324 give unrelated bits). Every normal value matches; 2.34 and
2.56 store denormals correctly and match.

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

**2.56 crashes** (no output) where 2.21 / 2.34 read or write harmlessly
through a null pointer:

* `sgt rd, rs, symbol` (the low-half record reads operand 2's expression,
  which is a register);
* debug directives outside their block: `.end`, `.frame`, `.mask`,
  `.fmask` with no open function; `.val`, `.scl`, `.size`, `.line`,
  `.type`, `.tag`, `.dim`, `.endef` with no open `.def`.

This program behaves as 2.21 / 2.34 there. 2.56 also crashes on `.begin`
at a constant; 2.21 / 2.34 read their own code for the section id, and
this program writes the same words.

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
