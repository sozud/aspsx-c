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
| Labels | need `:`, may be indented | `indented_labels` |
| Keywords | in any case (op-code / directive lowered in place) | `lower_keywords` |
| Blanks | every run of blanks becomes one space | `all_blank_runs` |
| Buffers | 32 KB; a full code buffer chains to a new one | `buf_size`, `spill_at`, `code_chain` |
| Object flush point | 3800h (3F00h) | `obj_flush` |
| Floats | Watcom `strtod` (see below); `.float` (1.x `.floble`); little-endian (1.x: big-endian words) | `libc_floats` |
| Branch patch type | 1Eh (1Ah) | `branch_sword` |
| `j` / `jal` target | always a patch record, even for a constant | `jump_record` |
| Register right of an operator | error in pass 1 ("Illegal use of register equate") | `counter_ids` |
| `$at` check | skipped for the coprocessor operand of lwc / swc / lwl / lwr / lcop / scop / mfc / mtc / cfc / ctc | `cop_operands` |
| New op-codes | abs, neg(u), not, rol / ror, seq / sne / sge(u) / sgt(u) / sle(u), ulh(u) / ulw / ush / usw, lcopN / scopN; `slt` needs three operands | `ops_2x` |
| New directives | `.skip`, `.title`, `.stabs "___CTOR_LIST__"` / `"___DTOR_LIST__"` | `dirs_2x`, `ctors` |
| Conditional assembly | `.if` / `.else` / `.endif`, `.equ`, `.fill`, `.section`, `.end` without a name | `cond_asm` |
| `$gp` addressing | accesses to `.sdata` / `.sbss` symbols (labels, small `.comm`, small `.lcomm`) use `$gp` when `-G` > 0; `.comm` placed in `.sbss` up to `-G` | `gp_rel` |
| `-s name` | an LNK group; sections named `name.text` … | `counter_ids` |
| `.lcomm` | sizes rounded up to 4 | `lcomm_align4` |
| `.extern name, size` | an external with an id (1.x ignores `.extern`) | `extern_size` |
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
| `/`, `%` | x86 `idiv`: remainder takes the dividend's sign (1.x: magnitudes) | `idiv` |
| `~` / `-` on a non-constant, then a blank | blanks skipped unless the operand ends in `x + y` with `y` a constant / symbol, or is a label (1.x: never skipped) | `counter_ids` |
| `.def .bf` … `.line` | line record at the last label starting with `_` (1.x: the last `.globl`) | `underscore_line` |
| Octal escapes | at most three digits, ORed (1.x: any number, `* 8 +`; 8 and 9 accepted by both) | `octal3` |
| Object file | created before the source is opened (2.34 keeps it when the source is missing) | `counter_ids` |
| Command tail | copied to the line buffer: an error before the first line echoes it (with `-q`) | `counter_ids` |

## 2.08 (Psy-Q of April 1995) against 2.21

The first 32-bit build: 2.21's code (rt_strtod, full paths, counter ids,
`.lcomm` in `.sbss`, ...) without the 2.21 additions below.

| What | 2.08 | Field |
|---|---|---|
| Banner, usage | "Psy-Q ASPSX version 2.08" | `banner`, `usage` |
| Object flush point | 3F00h, as 1.x | `obj_flush` |
| Op-codes, directives | not lowered: `NOP`, `.TEXT` are not recognised | `lower_keywords` |
| abs neg not rol ror seq sne sge sgt sle ulh ulw ush usw lco sco | "Op-code not recognised" (slt as in 1.x) | `ops_2x` |
| `.if` `.else` `.endif` `.equ` `.fill`, `.end` alone | not recognised (`.end` alone looks up an empty name) | `cond_asm` |
| `.section` | the rest of the line after `.section` is a statement (asm_line's dispatch): `.section x`: "Op-code not recognised", `.section` alone: nothing, `.sectionnop`: a nop | `cond_asm` |
| `j` / `jal` to a constant | encoded in place; a symbol known in pass 2 patched without the segment check | `jump_record` |
| Branch displacement | patch 1Ah (any 16-bit value) | `branch_sword` |
| `.extern` | ignored | `extern_size` |
| `$gp` | never: `.comm` in `.bss`, no `$gp`-relative access (`.lcomm` still placed in `.sbss` up to `-G`) | `gp_rel` |
| `$at` check | also on coprocessor operands | `cop_operands` |
| `.def .bf` … `.line` | at the last `.globl`, as 1.x | `underscore_line` |
| Octal escapes | any number of digits, as 1.x | `octal3` |
| `div` / `rem rd,rs,rt` | the overflow check ends in word 1770h, not `break 6` (6000 decimal for 6000Dh) | `div_break_bug` |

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
| Full paths | `//` (with `/`) starts a network name too | `path_net_slash` |
| Object after errors | kept (header only) after pass-1 errors, deleted after pass-2 errors | `keep_obj` |

## 2.34 → 2.56 (Win32)

| What | 2.56 | Field |
|---|---|---|
| Console | text mode: each `\n` gains a `\r` (`\r\r\n`) | `text_mode_out` |
| Full paths | the current directory keeps its case | `path_case` |
| `li` | `addiu` first when the value fits | `li_signed_first` |
| nomacro | a warning, not an error; a multi-word expansion in a delay slot warns | `ops_256` |
| Delay slots | a branch or jump in a noreorder delay slot is an error | `ops_256` |
| Branch displacement | always a patch record (range checked in pass 2) | `branch_record` |
| Coprocessor 2 | a `cop2` instruction within two instructions of `mtc2` / `ctc2` / `lwc2` gets nops | `ops_256` |
| `$at` check | per operand kind; lwl / lwr no longer exempt | `ops_256` |
| abs / neg / not | one operand allowed | `ops_256` |
| Local labels | 0–99; `0b1` is binary | `local_99` |
| Directives | `.bss`, `.org`, `.set mips0`–`mips4` | `dirs_256` |
| `-mipsN`, `-mcpu=[r]N`, `-m4650`, `-mfp32` / `-mfp64` | ISA level and CPU; R4650: no HI/LO window | `opt_m` |
| tlbp, tlbr, tlbwi, tlbwr | new (MIPS I, III, IV; text after a blank ignored) | `ops_256` |
| `.fmask` | stored; a function with one is a 56h record (2.34: ignored) | `fmask` |
| HI/LO move of a branch | a folded displacement is decremented (2.34: no record) | `branch_record` |
| Registers | `$at`, `$f0`–`$f31`, `$fcc0`–`$fcc7` | `fp_regs` |
| `lwc0` / `swc0`, `li.s` errors | accepted; "Expected comma after operand" | `ops_256` |
| lcop / scop | removed | `ops_256` |
| `jalr` | rd = rs, or `$31` alone: "Register operands must differ in jalr instruction" | `ops_256` |
| Operands | up to four; each position a general, an FP or either register: "Illegal use of floating point register", "Operand must be a floating point register" | `ops_256` |
| `ops_256` | read as `beql rs,$0` in any MIPS mode | `ops_256` |
| Object after errors | deleted | — |
| Op-codes | a new handler set (src/insn256.c); `bgt` / `bge` / `ble` / `blt` against `$0` or 0 as `bgtz` … `bltz`, `beq` / `bne` with 0 as `$0`, `cN` as `copN`, the divide checks counted by the hazard windows | `ops_256` |
| FPU | `add` `sub` `mul` `div` `abs` `neg` `mov` `sqrt` `recip` `rsqrt` `cvt` `c.cond` `.s` / `.d` (`.w`, MIPS III `.l`); `mfc1` … `dmtc1`, `bc1f` / `bc1t` (+`l`, MIPS IV condition codes) | `ops_256` |
| FP memory | `l.s` / `s.s`; `l.d` / `s.d` as two `lwc1` / `swc1` (`-mfp64`: `ldc1` / `sdc1`), one instruction up to offset 7FFBh; `li.s` / `li.d $fN`: the literal in `.rdata`, loaded like `l.s` / `l.d` | `ops_256` |
| trunc / round / ceil / floor | MIPS III one instruction; MIPS I / II and the `u` forms `fd, fs, rt` through the FCSR rounding mode (cfc1 / ctc1) | `ops_256` |
| FP hazards | FP load delay (`lwc1` / `mtc1` target); `bc1f` / `bc1t` wait 1 after `c.cond`, 2 after `ctc1 …,$31` or a rounding macro (none in MIPS IV); no load delay from MIPS II on | `ops_256` |
| MIPS II–IV | II: branch-likely, `ll` `sc` `ldc1` `sdc1` `sync` `teq` … `tgeiu`; III: `d*` ALU / shift / multiply / divide, `ld` `sd` `ldl` `ldr` `sdl` `sdr` `lld` `scd` `lwu` `cache` `eret` `ulwu` `uld` `usd` (no `rfe`); IV: `movn` `movz` `movf` `movt` (`.fmt`), `madd` `msub` `nmadd` `nmsub`, `pref` `prefx`, `ldxc1` `lwxc1` `sdxc1` `swxc1`; "Op-code not recognised" below their level | `ops_256` |
| R4650 (`-m4650`) | `mul` one instruction, `mad`, `madu` | `ops_256` |
| Original bugs | `teqi` … with a negative constant ORs its sign bits over the word; `rem` in a delay slot reads its operands from the warning text ("Op-code not recognised"); `pref` with a symbolic offset emits nothing; `dsub` immediates are not negated | `ops_256` |

## 2.56 → 2.67 (SDevTC, Psy-Q 4.1)

| What | 2.67 | Field |
|---|---|---|
| Banner, usage | "SDevTC ASPSX version 2.67", copyright 1988-1997 | `banner`, `usage` |
| `%hi(expr)` / `%lo(expr)` | an atom: the expression, then marker 1Ah / 1Ch (2.56: syntax error) | `hilo` |
| A tree starting with a marker | pass 2 makes it a HI16 / LO16 patch, marker left out; a marker deeper in: "Assembler internal error" | `hilo` |
| `%lo(x)(base)` | in a load / store / `lwcN` / `swcN`: one instruction, LO16 of `x` | `hilo` |
| `.file n` | every entry keeps its 32-bit number; does not change the current file | `file_numbers` |
| `.loc n` | the latest `.file n` becomes the current file; none: "Illegal file number" | `file_numbers` |
| `-P<dir>` | `.file` names as `<dir>` + the name after its last `/` or `\` (not in the usage text) | `opt_P` |
| `.lcomm` | the offset aligned to the size's power of two (at most 16); the size not rounded | `lcomm_pow2` |
| `dsll` / `dsrl` / `dsra` | a constant 32..63 gives the `*32` form; a register with a constant: "Illegal addressing mode" | `dshift32` |
| `addiu` / `subiu` / `daddiu` / `dsubiu` / `ori`, `la r,off(base)` | a 32-bit immediate expands to `addu` / `subu` / `daddu` / `dsubu` / `or` | `imm_reg_op` |
| `l.d` / `s.d` / `li.d $fN` | `ldc1` / `sdc1` like `lwc1` (no `-mfp32` pair); `li.d` aligns its literal to 8 | `ldc1_double` |
| `ul*` / `us*` | base + offset up to 7FFEh / 7FFCh / 7FF8h or `%lo` in place; other offsets through `$at` (`addiu` or `lui` / `addiu` / `addu`); no base: `$0` | `unaligned_at` |
| `ush` / `usw` / `usd` | load hazard check on rt | `unaligned_at` |
| `slt(i)u`, `sge` / `sle` immediates | signed range; `seq` / `sne` unsigned | `set_imm_sign` |
| `bgt` / `bge` / `blt` / `ble` immediate | unsigned range, signed forms too | `set_imm_sign` |
| `abs` | no `$at` check | `abs_no_at` |

## 2.72D (Psy-Q 4.3, DOS build only)

2.67's code (no INI file, `-x`, `dli`; 2.67 `ul*` / `us*`; `sym+n` not
`$gp`-relative) with these 2.77 changes:

| What | 2.72D | Field |
|---|---|---|
| Banner, usage | "SDevTC ASPSX version 2.72D", lines end in LF | `banner`, `usage`, `lf_messages` |
| `$gp` load / store | patch 64h over the address | `gprel` |
| `jr` / `jalr` in noreorder | as 2.77 | `jr_no_rec` |
| `-g` line record after a full object buffer | as 2.77 | `line_flush_0` |
| Full paths | upper case (DOS) | `path_case` off |

## 2.67 → 2.77 (Psy-Q 4.3)

| What | 2.77 | Field |
|---|---|---|
| Banner, usage | "SDevTC ASPSX version 2.77" | `banner`, `usage` |
| Message texts | lines end in LF; text mode makes them `\r\n` (2.67 `\r\r\n`) | `lf_messages` |
| First LF of the banner | no CR after `-mipsN` / `-mfp32` / `-mfp64` / `-m4650` (unless a later `-G` / `-mcpu`): `print_char` passes `putchar_` all of EAX, AH still set by their `lodsw` | `lf_messages` |
| `$gp` load / store | patch 64h (GPREL16) over the address (2.67: 1Eh over `secstart(.sdata) - address`) | `gprel` |
| `sym+n`, `sym` small (`.comm` ≤ `-G`, `.sdata` / `.sbss` label) | `$gp`-relative too (2.67: `lui` / access) | `gp_sym_plus` |
| `-x` | `.extern sym,size` with size ≤ `-G`: `$gp`-relative unless NOGP; the rest of the option word is the next argument (not in the usage text) | `opt_x` |
| INI file | `%SN_PATH%\SN.INI` (`\` added unless it ends in `\` or `/`), else `%PSYQ_PATH%\PSYQ.INI` (`\` added unless it ends in `\`); 16 KB; `[ASPSX]` (any case), lines `NOGP=` (any case) name symbols, up to a `[`; no file: ignored | `ini` |
| NOGP | only stops `-x`; read before the command line | `ini` |
| `dli` | MIPS III+: as `li` | `dli` |
| `ulw` / `usw` / `uld` / `usd` | left half first (`lwl` at offset + n, then `lwr` at `(offset + n) - n`); no load-delay check before the second | `unaligned_left` |
| `jr` / `jalr` (also `j` / `jal reg`) in noreorder | a HI/LO nop before them no longer moves the previous instruction's patch | `jr_no_rec` |
| `-g` line record after a full object buffer | code offset 0 (2.67: the offset before the flush) | `line_flush_0` |
| Object that cannot be created | "Could not open file 'x'" (no position, no echo; with `-q` the command tail is echoed), exit 3 (2.67: crash) | — (all 2.x create it before the source) |
| Heap | a request of 256 KB or more grows the heap by its size (no output effect) | — |

## 2.77 → 2.79 (Psy-Q 4.4)

| What | 2.79 | Field |
|---|---|---|
| Banner, usage | "SDevTC ASPSX version 2.79" | `banner`, `usage` |
| `-xname,...` | each name NOGP; names start with a letter, `_`, `$` or `.`, anything else separates; the list ends at a blank (2.77: the next argument) | `opt_x_names` |
| `-x@file` | names from the file (16 KB, read into the source buffer: with a response file, the rest of the command line is overwritten); `@` may follow a name | `opt_x_names` |
| `-x@file` missing | "Could not open file specified in -x option", an empty line, exit 3 | `opt_x_names` |
| `-x` then the banner | `-x` clears AH (the first LF gets its CR again) | `opt_x_names` |
| `operands18` (sgt with a symbol) | no crash (memory) | — |

## 2.79 → 2.81 (Psy-Q 4.5)

| What | 2.81 | Field |
|---|---|---|
| Banner, usage | "SDevTC ASPSX version 2.81" | `banner`, `usage` |
| Debug information | always written, as 2.79 `-g` (line records, function records); `-g` is "Unknown option -g", exit 3 | `debug_always` |
| `.ln` | no record and no line before the first function (2.79 `-g`: crash) | `debug_always` |
| `la rt,sym` / `sym+n` | with `-G` non-zero, a small symbol (as for `$gp` loads) is `addiu rt,$gp,sym`, patch 64h (load-delay check on `$gp`, no macro warnings) | `la_gp` |
| `dabs rd[,rs]` | MIPS III: `bgez rs,+2` / `daddu rd,rs,$0` / `dsub rd,$0,rs` (no `$at` check) | `ops_281` |
| `drem` / `dremu rd,rs,rt` | MIPS III: the `rem` macro with `ddiv` / `ddivu`; the overflow check loads `lui $at,0x8000` | `ops_281` |
| `dla rt,expr` | MIPS III: as `la` | `ops_281` |
| `.dword expr,...` | 8 bytes, little-endian, high word the low word's sign; unknown: patch 10h on the low word, high word 0; not aligned | `dword` |
| `.ctors` / `.dtors` | spelled so (2.21 - 2.79 took `.ctot` / `.dtot`) | `ctors_rs` |
| Blanks after a comma | dropped when the line is read | `comma_blanks` |
| `.endef` of a `.bf` | leaves the frame register (2.79: 14) | `bf_keep_frame` |
| Patch 64h / 66h known in pass 2 | "Internal error (gp) - please report", exit 3 (2.79 read past its table) | `gp_patch_error` |

## 2.81 → 2.86 (Psy-Q 4.6)

| What | 2.86 | Field |
|---|---|---|
| Banner, usage | "SDevTC ASPSX version 2.86" | `banner`, `usage` |
| `-g` | `-g`, `-g0`, `-g1` accepted, no effect (debug information stays on); any other character after `-g` is read as the next | `opt_g_noop` |
| `-c` | inside a function, `.frame $sp,size` (16 ≤ size ≤ 7FBCh) arms a 16-byte frame shrink: at `.end` (or `.def .ef`) the first `addiu $sp,$sp,-n` gets `-n+16` and the first `addiu $sp,$sp,n` gets `n-16` (any instruction encoded so, e.g. `subu` / `la`); `$sp` offsets and the debug frame size stay. A second `.frame $sp` re-arms; a size out of range, a second `addiu` of either sign, or an `n($sp)` operand with `n` unknown or ≥ the frame size disarms | `opt_c` |
| `dli rt,0x...` | the hexadecimal literal alone on the line is 64 bits: sign-extended low word as `li`; high word 0: `ori` / `dsll 16` / `ori`; else `li high` / `dsll 16` / `ori` / `dsll 16` / `ori`; no alignment, no load-delay checks. Anything else as `li` (the register is parsed first) | `dli64` |
| `div` / `divu` / `ddiv` / `ddivu rd,rs,imm` | `li $at,imm`, the divide, `mflo rd`, no checks (2.81: "Illegal addressing mode"); `rem` with an immediate still is | `div_imm` |
| `div $0,rs,rt` | the plain instruction (2.81: the macro) | `div_imm` |
| Divide macros with `rt` = `$at` | no zero / overflow checks (also `rem`) | `div_imm` |
| `ddiv` / `drem` overflow check | `dsll32 $at,$at,31` (2.81: `lui $at,0x8000`) | `div_imm` |
| `dsub` / `dsubu` immediate | negated, as `sub` (2.81: added) | `dsub_negate` |

## DOS builds (ASPSXD.EXE): 2.56D, 2.79D

`--as=2.56D` / `--as=2.79D`: the same SN code as the Win32 build, so the
same entries apart from these. The console output is the same (Watcom's
text-mode stdout in both).

| What | DOS build | Field |
|---|---|---|
| Banner, usage | 2.79D: "SDevTC ASPSX version 2.79D" (2.56D: as 2.56) | `banner`, `usage` |
| Full paths | upper case, as DOS returns the current directory | `path_case` off |
| Object that cannot be created | "Could not open file", "Error writing object file", "Error closing file", exit 3, as 2.34 (2.56 Win32: crash; 2.79D: as 2.79) | — (not reproduced, known-differences.md) |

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
