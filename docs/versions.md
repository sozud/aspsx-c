# Differences between ASPSX versions

`--as=<version>` (or `ASPSX_VERSION`; default 1.07) selects an entry of
`struct aspsx_version` in src/version.c. The last column names its field.

## 1.05 → 1.07

| What | 1.07 (1.05) | Field |
|---|---|---|
| Banner | "… version 1.07" | `banner` |
| DGROUP segment | 1707h (16F4h); visible to scans that run past the source | `dgroup` |
| `li.s` / `li.d reg, literal` | new: the literal's bits loaded with `li` (a double into reg, reg+1) | `li_float` |
| `.file n "name"` | `\` escapes processed (taken as written) | `file_escapes` |
| Function debug records | only with `-g`, and normally only for the first function (always) — see known-differences.md | `fn_records_need_g`, `fn_first_only` |
| `-u` | accepted (unknown option) | `opt_u` |

## 1.07 → 2.21 (the 32-bit port)

| What | 2.21 | Field |
|---|---|---|
| Symbol ids in objects | a counter (1.x: heap addresses): sections first, then each `.globl`, `.comm`, `.extern`, `.file`, and pass-2 references to undefined symbols | `counter_ids` |
| Sections | also `.ctors`, `.dtors` | `ctors` |
| Source names | stored with their full path (`C:\IN.S`) | `full_names` |
| Labels | need `:`, may be indented; keywords in any case | `indented_labels` |
| Blanks | every run of blanks becomes one space | `all_blank_runs` |
| Buffers | 32 KB; a full code buffer chains to a new one | `buf_size`, `spill_at`, `code_chain` |
| Object flush point | 3800h (3F00h) | `obj_flush` |
| Floats | Watcom `strtod` (see below); `.float` (1.x `.floble`); little-endian (1.x: big-endian words) | `libc_floats` |
| Branch patch type | 1Eh (1Ah) | `counter_ids` |
| `j` / `jal` target | always a patch record, even for a constant | `counter_ids` |
| Register right of an operator | error in pass 1 ("Illegal use of register equate") | `counter_ids` |
| `$at` check | skipped for the coprocessor operand of lwc / swc / lwl / lwr / lcop / scop / mfc / mtc / cfc / ctc | `cop_operands` |
| New op-codes | abs, neg(u), not, rol / ror, seq / sne / sge(u) / sgt(u) / sle(u), ulh(u) / ulw / ush / usw, lcopN / scopN; `slt` needs three operands | `ops_2x` |
| New directives | `.if` / `.else` / `.endif`, `.equ`, `.fill`, `.section`, `.skip`, `.title`, `.stabs "___CTOR_LIST__"` / `"___DTOR_LIST__"`, `.end` without a name | `dirs_2x`, `ctors` |
| `$gp` addressing | accesses to `.sdata` / `.sbss` symbols (labels, small `.comm`, small `.lcomm`) use `$gp` when `-G` > 0; `.comm` placed in `.sbss` up to `-G` | `gp_rel` |
| `-s name` | an LNK group; sections named `name.text` … | `counter_ids` |
| `.lcomm` | sizes rounded up to 4 | `lcomm_align4` |
| `.extern name, size` | an external with an id (1.x ignores `.extern`) | `counter_ids` |
| `.loc` | the file must be 1; line records refer to the last `.file` | `counter_ids` |
| `-g` function records | every function | `fn_first_only` off |
| Include files | no limit (1.x: 512); a missing file is named with the rest of the line | `counter_ids` |
| DOS memory limit | none (the extender's memory) | `counter_ids` |
| Usage text | starts with the version line | `usage` |
| `.ctors` / `.dtors` directives | spelled `.ctot` / `.dtot` (the original compares `t`) | `ctors` |
| `.begin` at a constant, or at a symbol with no section | section id = the word at address 10h (2.21 B866h, 2.34 9090h; 2.56 crashes) | `word_at_10h` |
| `.bend` at a symbol | the symbol's own id (`.begin`: its section's) | `counter_ids` |
| `.def` with only `.size` | a DEF (52h), not DEF2 | `def_size_short` |
| A new code buffer | zeros (fresh heap) | `code_chain` |

## 2.21 → 2.34

| What | 2.34 | Field |
|---|---|---|
| Load delay | handlers check the registers they read just before emitting (no padding in the register check) | `hazards` |
| HI/LO | `mfhi` / `mflo` start a two-instruction window; `mult` / `div` / `mthi` / `mtlo` wait it out with nops, or after a noreorder branch move the branch down | `hazards` |
| Far branches | the code buffer chains at 7C00h before a branch | `hazards` |
| `sym(base)` access | `lui` / `addu` / access with the low half (2.21: `lui` / `addiu` / `addu` / access) | `mem_lo_in_insn` |
| Absolute `lwl` / `lwr` | through `$at` | `hazards` |
| `;` | the statement after it keeps the line number | `semicolon_same_line` |
| ALU immediate after alignment | read from the code buffer (a bug: EDI left there by the alignment) | `imm_after_align_bug` |
| `sub` immediate | negated after the range check (also 2.56) | `imm_neg_late` |
| Floats | later `strtod`: range checked on the first digit, denormals correct | `strtod_234` |
| Command tail | ends in a blank (a later source name is terminated) | `tail_space` |
| `-0` | no divide checks | `opt_0` |
| `.align n,fill` | the fill is any expression; up to 16 bytes take its low byte (2.21: value's low byte compared with `,`, zeros) | `align_fill` |
| `-s name` | also an unprefixed `.sdata` as the `$gp` base; `-s -name`: no group | `group_gp_section` |
| Object after errors | kept (header only) after pass-1 errors, deleted after pass-2 errors | `keep_obj` |

## 2.34 → 2.56 (Win32)

| What | 2.56 | Field |
|---|---|---|
| Console | text mode: each `\n` gains a `\r` (`\r\r\n`) | `text_mode_out` |
| Full paths | the current directory keeps its case | `path_case` |
| `li` | `addiu` first when the value fits | `li_signed_first` |
| nomacro | a warning, not an error; a multi-word expansion in a delay slot warns | `macro_warns` |
| Delay slots | a branch or jump in a noreorder delay slot is an error | `delay_errors` |
| Branch displacement | always a patch record (range checked in pass 2) | `branch_record` |
| Coprocessor 2 | a `cop2` instruction within two instructions of `mtc2` / `ctc2` / `lwc2` gets nops | `cop2_window` |
| `$at` check | per operand kind; lwl / lwr no longer exempt | `cop_kinds` |
| abs / neg / not | one operand allowed | `unary_one_operand` |
| Local labels | 0–99; `0b1` is binary | `local_99` |
| Directives | `.bss`, `.org`, `.set mips0`–`mips4` | `dirs_256` |
| `-mipsN`, `-mcpu=[r]N`, `-m4650`, `-mfp32` / `-mfp64` | ISA level and CPU; R4650: no HI/LO window | `opt_m` |
| tlbp, tlbr, tlbwi, tlbwr | new (MIPS I, III, IV; text after a blank ignored) | `tlb_ops` |
| `.fmask` | stored; a function with one is a 56h record (2.34: ignored) | `fmask` |
| HI/LO move of a branch | a folded displacement is decremented (2.34: no record) | `branch_record` |
| Registers | `$at`, `$f0`–`$f31`, `$fcc0`–`$fcc7` | `fp_regs` |
| `lwc0` / `swc0`, `li.s` errors | accepted; "Expected comma after operand" | `fp_regs` |
| lcop / scop | removed | `macro_warns` |
| Object after errors | deleted | — |
| Not implemented | FPU op-codes and `$f` operands, FP hazard windows, MIPS II–IV and R4650 op-codes (not recognised in the default MIPS I mode, as here) | — |

## Float literals (2.x)

The Watcom C library's `strtod` (src/wfloat.c): up to 17 significant
digits make an integer, normalised to 53 bits with halves rounded up; it
is multiplied or divided by a power of ten built from 10^216, 10^108, …,
10 by multiplication, each step on the x87 at 53-bit precision and stored
as a double. 2.21 checks the range on the exponent of the last digit kept
(> 308: infinity, < −325: 0) and also accepts `d` / `D` as the exponent
letter; 2.34 / 2.56 check the first digit's exponent (> 308, < −308).
`-0` gives +0. Single precision: the double rounded half up, below the
smallest normal → +0, too large → infinity.
