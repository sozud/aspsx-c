# Branch coverage of the originals

The tests aim to reach every branch outcome of the original executables
that can affect output. Coverage was measured by running the originals in
an instrumented emulator over the test cases. What is not reached is
listed here, grouped by reason.

* 1.05: 2124 of 2431 outcomes (87.4 %); everything not reached is in the
  1.05 tables below.
* 2.21 / 2.34: see the 2.x section.

## 1.05: dead (no input can reach them)

| Routine(s) | Outcomes | Why |
|---|---|---|
| flt_normalise 05375, dbl_normalise 05A85 | taken (zero) | Every caller passes a non-zero mantissa (flt_parse / dbl_parse return early for zero; the scale10 products of non-zero mantissas are non-zero). |
| arith_scale (6), arith_op→arith_scale, tree_const→arith_scale | all | Operator 4Ah (exact shift) is never produced: no operator character maps to it; 4Ah only occurs as the j/jal patch type, never inside a tree. |
| arith_op 04E45, tree_const 04E29 / 04E30, tree_value 04D35 / 04D3C, copy_tree 05291 | table targets of the other index range, err_internal | Two dispatches share each table: one indexed by token type (0, 2, 4), one by operator (2Ch..3Eh). Each can only select its own part; the remaining slots are err_internal for token types pass 1 never writes. |
| tree_value 04D23 | taken (sp < 10h) | Stack guard. A tree's depth is bounded by the value stack (0ACEh bytes, < 300 operators), far from the stack's size. |
| tree_const 04DF5 | taken | Same stack guard. |
| p2_loop 03CF7 (14 handler targets), p2_sbyte, p2_ubyte, p2_word_be, p2_uword_be, p2_sword_be, p2_tri*, p2_utri*, p2_stri*, p2_word16*, p2_long_be, p2_bad_patch | all | Pass 1 only writes patch types 02h, 10h, 1Ah, 1Ch, 1Eh, 4Ah, 4Ch, 52h, 54h; the other handlers are shared with SN's other assemblers. |
| p2_loop 03CB5, p2_incbin (16) | all | Record types EAh, ECh, F8h, FAh (binary include) are never written by 1.05's pass 1. |
| obj_srcinfo (11), status_init, status_text, status_frame, status_file, status_lines, status_errors, status_warnings, status_pass2, status_restore | all | opt_status / opt_srcinfo are never set in 1.05: the status display and source-info records are dead code. |
| fmt_hex_xlat, fmt_hex_digit, fmt_hex_digits, fmt_hex_rec, fmt_hex32_digits, fmt_hex32_rec | all | Only the status display formats hex. |
| report_msg 00B81, 00B91, 00B95 | %h, %f, unknown escape | No message uses %h or %f, and every % in a message is a known escape. |
| print_str 069DE | taken (0FFh) | No string contains 0FFh (the "wait for a key" byte). |
| fmt_int 06A0F | fall (negative) | print_int is only given counts, character codes and tenths of seconds below 8000h (the time is at most 3600.0 s: 16-bit ticks). |
| fmt_dec_far 0021B, 0021D, 0022F (2), fmt_udec_far 0023B | negative / high word | Only used for local-label numbers: a 16-bit count, high word 0. |
| print_position 00C57, 00C60 | taken | file_no starts at 0 and is only loaded with file numbers: never negative, so "(COMMAND LINE" is never printed. |
| dir_frame 01DE2, 01E19 | taken | parse_reg reports a non-register itself; it returns with CF clear, so "Unrecognised register in .frame" is never printed. |
| dir_begin 01779, dir_bend 0185B, dir_val 024C1, vs_binop 04C56, 04C68, 04CA1, 04CDB | "no constant before the section" | A section token (4) only comes from push_location's "const, section, +", and the folding rules keep that shape: the byte before a section token is always a constant's type 0. |
| vs_check_reg 04C3A | taken | Tests the byte just stored, which is the operator, never FFh. |
| eval_atom 04937, 04979 (2) | taken / both | No evaluation starts on top of a register token: eval_sum / eval_bits / eval_product return at once after a register operand, and every caller resets vs_ptr or starts after a non-register expression. |
| eval_atom 049CE | taken | XREF (40h) is only set in pass 2. |
| eval_atom 04A94 | taken (lower-case b) | "0b" is always read as a local label reference before the number parser sees it; binary literals need "0B". |
| eval_char 04B86 | fall | A quote at the end of a line is rejected by read_line ("No closing quote") before evaluation. |
| arith_symbol 04EAB, 04ED4 | fall | tree_const only runs on trees tree_value found constant (never an undefined symbol); flag 4 (redefinable) is never set in 1.05. |
| sym_found 00D8E | fall | Alias symbols (flags FFFFh) are never created in 1.05. |
| skip_blanks 02590 | taken | read_line collapses blanks: two never follow each other. |
| cmd_file 06763 | taken | cmd_file is entered on a non-blank character. |
| align_long 02602 | taken | Every caller tests sect_pc & 3 first; the align-to-2 entry before it is never called. |
| close_source 00736 | taken | Every caller tests src_handle (or restores a non-zero one) first. |
| tmp_write_data 010C4 | taken | flush_output, its only live caller, tests error_count first. |
| exit_program 007A9 | taken | Tests ZF from `test bx,bx` (non-zero) across int 21h, which preserves it. |
| start 00122 | fall | error_count is tested in stmt_done before; here it is always 0. |
| stmt_done 000B1 | taken | `aborting` is only set just after this test, which then falls through. |
| reread_source 00840 | taken | Every include that opened bumped the buffer generation. |
| unhook_break 06C16 | taken | The break hook is always installed at start-up. |
| mem_free 00664 | fall (merge on both sides) | Not found: needs a block freed between two free blocks; .endef / include / pool frees never leave that layout in tests so far. (Open: not proven dead.) |

## 1.05: environment only (not in the reference environment: DOS 5 under daze / the emulator, no EMS or XMS, disks that do not fail, no keyboard input)

| Routine(s) | Outcomes | Needs |
|---|---|---|
| heap_init (3), heap_init_done (23), init 00292 | all listed | DOS older than 2.0 / 5.0, upper memory, an EMS or XMS driver |
| ems_get_block, ems_put_block, pool_store 01204, 01212 (2), 012A8, 012B9 (2), pool_replay→replay_ems/xms, pool_free_all→free_ems/xms | all | EMS or XMS |
| pool_store 0135B, 01362, 0136D, 0137B (2), 013D1, 013EA, parse_cmdline 067B0 | all | DOS before 3.0, or the temporary file failing to create / write |
| file_close, file_create, file_open_rw, file_read, file_write (6), open_source 006FC, refill_source 008A5, read_line 00984, reread_source 00860, 00868, pass2_begin 01019, pass1_end_files 0107E, report_msg 00C32, 00C3A | all | DOS file errors (disk full, read errors) |
| check_break (8) | all | Ctrl-Break or Esc pressed |
| full_path 06827, 0682C, 06834 (2) | all | A current directory other than the root, or DOS failing to report it |

## 1.05: reachable, not reproduced

See known-differences.md ("ASPSX in C (1.05)").

| Routine | Outcome | Why |
|---|---|---|
| p2_dbg_d8 04239, p2_dbg_d6 041AA | fall (flush the object buffer) | The original reads the flush offset from DGROUP instead of the record (a DS bug); what it writes then depends on unrelated memory. Needs -g and ~16 KB of PATCH records in one block. |

## 2.x (2.21, 2.34, 2.56)

Measured with the X-32 / Win32 emulators over the inputs each version's
tests compare: 2.21 2288 of 2556 SN branch
outcomes, 2.34 2334 of 2560, 2.56 2567 of 3725. Every 2.21 / 2.34
outcome not reached is in a group below; 2.56 is only partly sorted.

| Group | Routines | Why not reached |
|---|---|---|
| Dead | p2_incbin, arith_scale, p2_ubyte, p2_sbyte, p2_word_be, p2_sword_be, p2_uword_be, p2_long_be, p2_tri*, p2_stri*, p2_utri*, p2_word16*, p2_jump26 | no producer of the record / operator |
| Dead code | numbered labels nothing jumps to (2.34 L00C0A, L01663, L06D0B, L070ED; 2.21 L00A57, L014D0, L067E6, L06BC8, L0758D) | unreferenced |
| Dead messages | report_msg %h, %f, unknown escape; fmt_int negative; fmt_uint zero; fmt_dec_far negative | the only %d is a character code; "Non-binary character following %%" is unreferenced |
| Dead flags | sdiv32 `jo` and udiv_signs / udiv_signs2 / udiv32; dir_fra and open_source CF tests; dir_if after skip_block; tmp_copy_expr `loop`; the error check after end_pass1 | OF after `idiv` stays clear; parse_reg / full_path return CF clear; skip_block returns only `.else` / `.endif`; end_pass1 reports nothing |
| Dead, as in 1.05 | vs_binop / dir_val / dir_beg / dir_ben / op_lco "no constant before the section"; align_long, skip_blanks, close_source, tmp_write_data, stmt_done, print_position, arith_symbol, eval_atom `0b` and end-of-line quote, next_statement empty line | see the 1.05 table |
| Dead `:` | asm_line: a label not ended by `:` | `:` is a symbol character only during `.def` / `.tag` |
| Dead flush | p2_dbg_d6 flush | a section record always flushes just before |
| No output effect | eval_atom register look-back (2.34 06E9E / 06EEB, 2.21 06979 / 069C6) | both outcomes continue alike |
| Jump tables | err_internal entries of tree_const / tree_value / arith_op / copy_tree / p2_loop; operator entries of the token dispatch and token entries of the operator dispatch | a site counts its whole table |
| Harness | parse_cmdline: two leading blanks; the blank test after a source name's first character | the reference harness joined arguments with one blank |
| Limits | next_macro_arg id wrap | the heap runs out (~27 K symbols) first |
| DOS / extender | status_*, fmt_hex*, check_break, x32 handlers, start-up environment search, init, heap_grow, mem_alloc / mem_free failures, file_* and source read errors, "could not delete", print_str 0FFh (waits for a key), full_path outside the root directory, to_upper, build_cmd_tail empty tail | console, keyboard, memory, disk |
| Original faults | stale `.def` writes (sym_lookup alias, arith_symbol flag 4), a block open at `.end`, 2.21 `.begin` outside a function, 2.56 `.begin` at a constant, 2.56 sgt with a symbol, the rest of a line after division by zero | see known-differences.md |
| 2.56 out of scope | FPU op-codes and operands (`l.d` op_lco, `mov.fmt`, `trunc`), FP hazards, MIPS II–IV op-codes, R4650 `mul` / `mad` | not implemented |
| 2.56 not yet sorted | error exits of cop_load_store, op_add, op_abs, op_beq, op_bgt, op_bgtz, op_bcf, op_c_, op_li_s, op_ulw, op_jal, parse_operand, eval_product, dir_def, dir_ende, dir_lin, dir_setv, dir_asciz, full_path, lnk_blocks / lnk_functions | to do |
