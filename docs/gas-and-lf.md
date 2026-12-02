# `--lf` and `--gas`

Neither exists in the original. Without them the program behaves exactly
like the original executable.

## `--lf`

Reads a lone LF line end as CRLF, in the source and every included file
(also `ASPSX_LF=1`). The result is identical to assembling the CRLF
version of the file, line numbers in messages included. Without it an LF
file fails with "Illegal character", as in the original.

## `--gas`

    aspsx --as=2.34 --gas [options] in.s -oout.s

Writes GNU as source instead of a Psy-Q object, for builds that link with
GNU binutils. Implies `--lf`.

The output holds each section's bytes exactly as ASPSX assembled them,
under `.set noreorder` / `.set noat`, with a `.reloc` for every patch, so
GNU as cannot reorder, expand or re-encode anything. Symbols: `.globl` for
globals, a local symbol for every named label, `.comm` for commons,
`.type` / `.size` for `.ent` / `.end` functions. `.rdata` is written as
`.rodata`. A patch that has no MIPS relocation (for example the difference
of symbols in two sections) is an error (exit code 2, no output).

### Pass-through

For decompilation builds that pull in splat-generated assembly, these
lines are copied to the output unchanged, at their place in the section,
instead of being assembled:

* everything between cc1's `#APP` and `#NO_APP` (inline asm);
* lines ending in `# maspsx-keep`;
* `.include ".../labels.inc"` and `.../macro.inc`.

The function cc1 generates around a maspsx include-asm block
(`__maspsx_include_asm_hack_*`) is dropped, as maspsx does.

Limits: ASPSX computes branch offsets without knowing the size of the
pass-through text, so a branch across it is left to GNU as to resolve; any
other value ASPSX computes across pass-through text (such as `.word
L2-L1`) would be wrong. `.align` in a section that holds pass-through text
is written as `.balign` for GNU as. Inline asm is assembled by GNU as, not ASPSX (GNU as
writes `move` as `or` and adds no load-delay nops).

### How it was checked

GNU as on the output gives the same sections, symbols and relocations as
an independent conversion of the Psy-Q object to ELF, on the test cases
and a corpus sample. In a PlayStation game decompilation (14 translation
units, with and without include-asm blocks; a full build gives the same
ROM) the objects equal those made
by maspsx + GNU as, apart from `.lcomm` symbols, which maspsx makes global
and ASPSX keeps local.
