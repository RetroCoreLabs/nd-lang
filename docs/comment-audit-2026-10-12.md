# Comment audit - 2026-10-12

The rule checked: a root-cause fix, a limitation, and a thing that must follow a rule is
written down IN THE CODE at the place where it acts - not only in `BUGS.md`, the measurement
files or the plan.

What was done: comments only. No line of code was changed.

- **Proof.** Every file that was edited was compared with a copy taken before the first edit,
  with the comments taken out of both (`gcc -fpreprocessed -dD -E -P`, white space squeezed):
  50 files, 50 times "same code". The build prints no warning and no error.
  `planc --emit c tests/oracle/be/BE01.PLNC` gives the same text before and after, byte for
  byte. `ctest -R 'host_unit|tools_unit'`: 3 of 3 passed.
- **The unit suite is NOT 132 of 132, and was not before this audit either.**
  `planc_unit_tests` gave 119 passed and 13 failed before the first edit, and 117 passed and
  15 failed after the last. Every failing case is `be_nd500.*` (if_else, do_while,
  output_integer, output_text, routine_entry_and_exit, call, for, arrays, handlers_and_text,
  modules, pointers_lists_and_array_pointers, sets, sub_arrays_convert_and_standard,
  records_as_parameters, using). `src/be-nd500/emit.c` was being changed by another worker
  while the audit ran (its time stamp moved during the last run). `tests/unit/test_be_nd500.c`
  has the same code as before. Which of the 15 were among the first 13 was not recorded: only
  the last line of the first run was kept.
- **Not run:** `e2e_host`, `e2e_nd500`, `ndlink_unit`, the byte comparison tests.

How to read the tables. State is one of: **there** (the comment was there and true),
**added**, **corrected** (with what it said before), or **OTHER WORKER** (the place is in a
file another worker was editing: nothing was changed, the comment is MISSING, THIN or WRONG,
and the text to paste in is in section 7 under the number given). Line numbers are those of
the day and move.

`BUGS.md` changed while the audit ran: it now has a section "nd100" with D1 to D6. The
numbers C0, C5 and C8 that code cites are not in it (section 8).

## 1. Lexer, macros, compiler commands

Files: `src/fe/lexer.c`, `macros.inc`, `directives.inc`, `support.c`; tests
`tests/unit/test_lexer.c`, `test_lexer_oracle.c`, `test_macros.c`, `test_diag_text.c`,
`test_files.c`.

| Item | Source of truth | File: function | State |
|---|---|---|---|
| Two layers: a character reader under the tokens | lexer-2026-10-11 "Character and string literals" | `lexer.c`: head, `rd` | there |
| No column limit; a leading `-` is an operator; word operators are names | LEX08, LEX42, LEX58 | `lexer.c`: head | added |
| What the lexer has not measured | lexer-2026-10-11 "Not measured here"; PLAN 0b | `lexer.c`: head | added |
| Parity bit taken off; three readers must agree; PLANC-100 differs | SKILL "The ND-100 is not a small ND-500" | `lexer.c`: `raw_at`; `support.c`: `source_piece` | added (the 7-bit note was there) |
| `%%`, `&&`, a single `%` also inside a string | RM 3516, 3782, 3502; LEX20 | `lexer.c`: `rd` | there |
| `&` joins exactly one line; empty line; `&` alone; `&` in a string | LEX32, LEX35, LEX21 | `lexer.c`: `rd` | added |
| Folding is "subtract 40B" | LEX39 | `lexer.c`: `fold` | there |
| The double quote is an operator character | MAC11, MAC12; macros 1.6 | `lexer.c`: `is_solo` | there |
| `is_solo` and `is_operator_char` must stay in step | code | `lexer.c`: `is_solo`; `macros.inc`: `is_operator_char` | added, both sides |
| `%%` / `&&` outside a string: not measured | "Not measured here"; RM 3521 | `lexer.c`: `is_run_char` | added |
| Six manual keywords are plain names, the other 65 predeclared; `PACK`, `USING`, `ENDUSING`; redeclaring some hangs the real compiler | preprocessor-keywords; KW01-KW41, DCL30, DCL31 | `lexer.c`: `kw_names` | added |
| A keyword is compared in full, not by ten characters | PLAN 0b | `lexer.c`: `find_keyword` | corrected (the comment broke off in the middle of a sentence) |
| Valid operator runs come from probes, not the damaged manual table | RM 3423-3424; LEX01, 41, 42, 44 | `lexer.c`: `find_run` | added |
| What happens after ILLEGAL CHARACTER | BUGS B1; LEX02, 04, 31, 62, 67 | `lexer.c`: `illegal_character` | corrected (it said "All three fit ... That is what is done here", with no word that B1 is open and LEX04 does not fit) |
| A malformed token in an include file ends the reading of that file | PRE04 | `lexer.c`: `illegal_character` | there |
| Our own messages for what is not measured | lexer file, last lines | `lexer.c`: `own_error` | added |
| Identifier rule, trailing `_` | RM 3801; LEX02, 03, 47 | `lexer.c`: `lex_word` | there |
| Numbers: octal, glued text, modulo 2^32, exponent forms, `1E5`, `.5` | lexer "Numbers" | `lexer.c`: `lex_number` | added (probe per row; the rule was there) |
| REAL kept as text, never converted on the host | BUGS B3 | `lexer.c`: `lex_number` | added |
| `#` takes the next character raw; `#` at a line end not measured | LEX01, LEX14 | `lexer.c`: `lex_char` | added (the limit) |
| A line end in a string is ONE carriage return | LEX19, row corrected 2026-10-11 | `lexer.c`: `lex_string` | added: the true statement was there; now also what was believed before ("adds nothing", read from the printed `abcdef`) and why it must stay |
| `$` and `$$` kept; OUTPUT gives them meaning at run time | LEX18 | `lexer.c`: `lex_string` | added |
| A string that is not closed | LEX12 | `lexer.c`: `lex_string` | added |
| Command table: where each name comes from | preprocessor-keywords HELP list; new-findings B.12 | `lexer.c`: `commands` | added |
| Short command names; a name that fits several | RM 10555; PRE03 | `lexer.c`: `names_command`, `find_command` | added (limits) |
| `$` in the middle of a line | LEX28, 43, 59 | `lexer.c`: `dollar_starts_command` | added (what is not measured) |
| `$EOF`; an include file without it | RM 10627; PRE02 | `lexer.c`: `lex_directive`; `directives.inc`: `include_file` | added |
| Control characters | "Not measured here" | `lexer.c`: `lex_source` | added |
| Lines are counted through includes | PRE02 | `lexer.c`: `fe_lex`; `directives.inc`: `include_file` | added |
| The text of a macro call carries the line of the call | MAC03 | `lexer.c`: `fe_lex_expansion` | there |
| Where macros are carried out and why | MAC04, 06, 13, 15, 16, 20, 22 | `macros.inc`: head | there |
| The body keeps every line end; the manual's example fails; no names in strings; `$IF` per call | macros 1.1, 1.2; MAC01, MAC26; T1512 | `macros.inc`: head | added |
| 15 calls deep | MAC21 | `macros.inc`: `MACRO_MAX_DEPTH` | there |
| A reference is a byte with bit 7 set; needs the parity strip; 100 is ours | code | `macros.inc`: `MACRO_MAX_FORMALS` | added |
| A call that fails becomes a malformed token | BUGS B1; MAC05, 14, 17, 18, 21 | `macros.inc`: `bad_call` | added (B1 and the chain count) |
| Actual parameters: the first `)` ends the list; quoted form | MAC13, MAC14; T1511, T1504 | `macros.inc`: `read_actuals` | added |
| Ten characters of a macro name; gone after ENDROUTINE | MAC15 | `macros.inc`: `expand_macro`, `define_macro` | added |
| A macro with formals needs `(` | MAC01, 05, 10 | `macros.inc`: `expand_macro` | there |
| Wrong number of parameters: warning, then error; nothing of the body compiled | macros 1.5; MAC17, MAC18 | `macros.inc`: `expand_macro` | added (the known difference) |
| The double quote in a body | macros 1.6; MAC01, 11, 12 | `macros.inc`: `copy_body` | corrected (it said a quote in a string "was not measured"; T1510 measured it; the code still refuses it) |
| Formal names: cut at ten, no clash | MAC08; RM 11369 | `macros.inc`: `define_macro` | added |
| `$MACRO` line shapes not measured are refused whole | macros 1.7 | `macros.inc`: `define_macro` | added |
| A macro name that is taken; `$MACRO m`, m a macro | MAC04, MAC19; BUGS B2 | `macros.inc`: `define_macro` | added (the B2 part) |
| An operator character in front of `$ENDMACRO` | MAC24 | `macros.inc`: `define_macro` | added (what was measured, what is by likeness) |
| A stray `$ENDMACRO` | MAC04, 09, 10; RM 11469 | `macros.inc`: `misplaced_endmacro` | there |
| Compile-time values: what stays "not known" | nd500-traps; BUGS B3; EXP02 | `directives.inc`: `eval` | added |
| `SIZE(type)` worked out at compile time | backend section 4 | `directives.inc`: `eval` | there |
| Messages for text that is not compiled are dropped | MAC22 | `directives.inc`: `drop_diagnostics` | added (it named `$IF` only; macros use it too) |
| `$IF` skipping; lines still count | PRE01, PRE06 | `directives.inc`: `skip_branch_text`, `conditional` | added (limit) |
| `$INCLUDE`: where ours differs; the look-up contract | PRE02, 04, 05; RM 10695 | `directives.inc`: `include_file`; `test_files.c`: `test_include` | added |
| `$TARGET-MACHINE` | PRE03 | `directives.inc`: `command` | added |
| `$DATE` not built, fails loudly | PLAN "Not done"; new-findings B.12 (T1509) | `directives.inc`: `command` | added |
| Commands read and ignored | PLAN phase 2, 3 | `directives.inc`: `command`, default | added |
| Order of messages | MAC11 | `support.c`: `order_diagnostics` | there |
| Chained ILLEGAL CHARACTER: 4 in planc, 0 in the tools | PLAN "Decided by Ronny" 2; LEX48, 65, 66, 69 | `support.c`: `order_diagnostics`; `test_diag_text.c`; `test_lexer_oracle.c` | added |
| Order of steps in an analysis | code | `support.c`: `planc_analyse`, `fe_sort_tokens` | added |
| Test: a string over lines | LEX19 | `test_lexer.c`: `t_string_over_lines` | corrected (the case is still labelled "prints abcdef"; a block above says why that reading was wrong) |
| Tests: the B1 shape, open string, reals | BUGS B1, B3; LEX12 | `test_lexer.c` | added |
| Test: what the word-for-word test does not cover | TEXT-OPEN; BUGS B1, B2 | `test_diag_text.c` | added |
| Test: probe count 70 | code | `test_lexer_oracle.c`: `PROBE_COUNT` | added |
| Test: refused macro shapes | T1510 | `test_macros.c`: `t_not_measured_is_refused` | corrected (it said a quote in a string is not measured) |

## 2. Parser, names, types

Files: `src/fe/parse.c`, `types.inc`, `fe_internal.h`; tests `test_parser_oracle.c`,
`test_corpus.c` (edited), `test_types.c`, `test_using.c`, `test_corpus_compile.c`,
`test_main.c` (read, nothing to add), `test_symbols.c` (its comments were read, not every
line).

| Item | Source of truth | File: function | State |
|---|---|---|---|
| Strength table: MOD above `*`, SHIFT equal to `+`, `**` from the left, unary minus below MOD and `**`, the store takes one operand | expressions-2026-10-11; EXP01-03 | `parse.c`: head, `predeclare`, `binary_strength` | added (the table was there; the rows that look wrong and the three places that must stay in step were not) |
| An in-value call binds before `+` | new-findings B.11 (T1013) | `parse.c`: head | added |
| Chained ILLEGAL CHARACTER: the compiler gives up after N, the tools do not | PLAN "Decided" 2; lexer measurements | `parse.c`: `bad_token_passed`; `fe_internal.h`: `quiet*` | added ("do not write the 4 in here", the tie to `order_diagnostics`, the missing ILLEGAL MODULE TERMINATION line) |
| A good statement breaks the chain | LEX69 | `parse.c`: `statement_done` | there |
| A start value that begins with `(` is read twice; a bad token counts once | code | `parse.c`: `parse_init` | added |
| Predeclared words can be declared; warning only | KW03-KW39 | `parse.c`: `name_token`, `accept_word` | there |
| The real compiler never finishes after NIL, TRUE ... are declared; an array named `input` | preprocessor-keywords; new-findings A.6 | `parse.c`: `name_token` | added (the two faults are not copied) |
| A number has no name in a message | macros 1.8 | `parse.c`: `tok_name` | there |
| One error per statement is OUR limit | BUGS B2 | `parse.c`: `error_text`, `skip_statement` | added |
| EXPECTS does not end the statement | LEX54 | `parse.c`: `error_expects` | there |
| What follows a malformed token is not understood | BUGS B1 | `parse.c`: `parse_statements`, `parse_module_items` | added |
| No name hides an outer one; components are names of the record's scope | types 1 | `parse.c`: `declare_how`; `fe_internal.h`: `SY_COMPONENT` | there |
| Names count by 10 characters | RM 3801; LEX06 | `parse.c`: `make_key`, `predeclare`; `fe_internal.h`: `fe_sym.key` | added |
| Set member type and CASE selector: start 0 or 1, end 255 or below | types 2 | `parse.c`: `small_range_fails` | there |
| SET MEMBER OVERLAP; a range partly outside 0..255 not measured | types 2 | `parse.c`: `check_members` | added (the not-measured case) |
| OUT OF RANGE twice at the type, once per constant | types 2; DCL37 | `parse.c`: `parse_type`, `check_set_constant` | there |
| BOOLEAN SET is an error | DCL52 | `parse.c`: `parse_type` | there |
| REAL is read, never compiled; the literal stays text | BUGS B3 | `parse.c`: `parse_type`, `parse_operand`; `fe_internal.h`: `TY_REAL` | added |
| Enumeration literal with a taken name: four more messages not built | BUGS B2; DCL64, DCL65 | `parse.c`: `parse_type` | added |
| Unknown type name: ours ILLEGAL SYNTAX, real NOT PREVIOUSLY DECLARED (CHATXMS) | PLAN "The end goal" | `parse.c`: `parse_type` | added (no BUGS number - section 8) |
| One ARRAY word per dimension | types 3; DCL66, TYP01 | `parse.c`: `parse_type`; `fe_internal.h`: `TY_ARRAY` | added |
| Fix: a type named inside its own definition kept an empty type | backend 1.12; BE18 | `parse.c`: `parse_type`, `parse_typedef` | added in `parse_typedef` (the half in `parse_type` was there) |
| An open bracket does not carry an expression over a line; a start-value list does | DCL25, DCL15 | `parse.c`: `parse_list`, `parse_init` | added in `parse_list` |
| `name (` is always an index list | BUGS B2; LEX54, TYP10 | `parse.c`: `parse_operand` | added |
| MONITOR_CALL name rule | backend 1.19; BE30-32 | `parse.c`: `monitor_call_name` | added |
| `ADDR n1.cnt` is `(ADDR n1).cnt`; `ADDR ia(2)` open | types 3; BUGS B2; DCL41, 44, 50 | `parse.c`: `parse_prefix_call` | added |
| ADDR of a component named alone | DCL43 | `parse.c`: `parse_prefix_call` | there |
| MININDEX / MAXINDEX need the dimension | backend 1.13; DCL32 | `parse.c`: `parse_prefix_call` | there |
| Store rules; a store into a parameter that is not WRITE | types 4; backend 1.12, 1.16 | `parse.c`: `check_store`; `types.inc`: `value_fits` | corrected (it said "The full type rules belong to the checker phase"; there is no such phase) |
| ILLEGAL OPERAND FOR STORE OPERATOR for a number or a CONSTANT as target | new-findings B.1 | `parse.c`: `check_store`, `parse_expr` | added (not built - section 8) |
| One integer into BYTES or an array fills it | backend 1.20; new-findings C | `types.inc`: `value_fits` | added |
| FORCE between sizes: warning | types 3; DCL36 | `parse.c`: `force_size`, `check_force` | there |
| A routine name after a value is a call with it | DCL28 | `parse.c`: `parse_expr` | there |
| A routine name that is taken: heading dropped | DCL47 | `parse.c`: `parse_routine` | there |
| ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN; CASE, loop, GO, handler not measured | types 7, 8 | `parse.c`: `parse_routine`; `types.inc`: `ends_routine` | added |
| Bounds at module level; inside a routine not measured | types 3, 8; DCL66 | `parse.c`: `parse_declaration` | added |
| ARRAY BOUNDS MISSING for an imported array; the SPLITB decision | backend 1.21; SKILL "Decided later"; BE34 | `parse.c`: `parse_declaration` | added |
| An array takes its bounds from its start value | GEN03, DCL67 | `parse.c`: `parse_declaration` | there |
| CONSTANT counts on, skips real and boolean | DCL01, DCL02 | `parse.c`: `parse_constant` | there |
| CONSTANT / TYPE with a taken name | types 1; DCL42, DCL62 | `parse.c`: `parser.resume`, `parse_module_items` | there |
| A set constant as first statement after the declarations | backend 1.14; DCL33 | `parse.c`: `starts_local_declaration` | there |
| IMPORT before the first data declaration | backend 1.17 | `parse.c`: `parse_import` | added (not built: ours takes IMPORT anywhere - section 8) |
| IMPORT / EXPORT types are not compared | new-findings A.10 | `parse.c`: `parse_import` | added |
| IMPORT (SYSTEM), (COMMON), EXPORT ALIAS refused | backend 1.11 | `parse.c`: `parse_import`, `parse_export`; `fe_internal.h`: `NF_ALIAS`, `NF_SYSTEM` | added |
| USING: pointer set once, the last record wins, the messages | macros-using 2 | `parse.c`: `parse_using`, `is_word`; `fe_internal.h`: `N_USING` | added |
| CASE: OUT OF RANGE, INCASE CONTAINS INVALID VALUE, CASE given up | types 2, 6; backend 1.10 | `parse.c`: `parse_statement` | added |
| FOR type errors lose the ENDFOR | types 6; TYP13-15 | `parse.c`: `parse_statement`, `missing_end`; `types.inc`: `check_for` | corrected in `check_for` (it said "FOR over a set is not measured"; T1306 and T1206 measured it) |
| ON conditions; no trap enabled | nd500-traps; backend 5 | `parse.c`: `parse_statement` | added |
| GO to an undeclared label; `unknown : ...` | BUGS B2; DCL16, DCL24 | `parse.c`: `parse_statement` | added |
| A label on an empty statement | new-findings B.12 | `parse.c`: `parse_statement` | added |
| EXPRESSION DOES NOT STORE A VALUE is made when the statement is done | macros 1.8; MAC11 | `parse.c`: `parse_statement` | added |
| Declarations close at the first statement; INISTACK does not | DCL20, DCL16, LEX44 | `parse.c`: `parse_statements` | there |
| After MISPLACED STATEMENT the statement is still read | macros 1.8 | `parse.c`: `misplaced_value` | there |
| `INTEGER : n(1:3)` ends at the name | types 3; DCL66 | `parse.c`: `parse_module_items` | added |
| A main program without INISTACK: the message twice | new-findings B.3 | `parse.c`: `parse_module_items` | added (not built - section 8) |
| A module name is a name like any other | new-findings B.2 | `parse.c`: `parse_module` | added (not built - section 8) |
| Type rules: what is passed unchecked, what goes against the manual | types 4-8 | `types.inc`: head | added |
| Type names in messages; INTEGER1 for a number | types 6; TYP11, TYP16 | `types.inc`: `type_name` | added (only 1 was measured) |
| Operands, conditions, INCASE values | types 5, 6 | `types.inc`: `check_binary`, `check_unary`, `check_std`, `check_condition`, `check_incase` | there |
| Calls: fit, number, WRITE | types 7 | `types.inc`: `check_user_call` | added (limits) |
| `pending` = 2 | DCL66 | `fe_internal.h`: `fe_sym.pending` | corrected (it said only "declared with ?") |
| Word-for-word comparison of messages | SKILL "The gates" | `test_parser_oracle.c`: head | corrected (it said texts "are not compared yet; that needs the checker phase") |
| Corpus read as ND-100; SPLITB; CHATXMS | backend 1.21 | `test_corpus.c`: head | corrected (it said "Today the finished phase is the lexer") |
| SPLITB must give exactly the real message | SKILL "Decided later" | `test_corpus_compile.c` | there |

## 3. Host back end, runtime, driver

Files: `src/be-c/emit_c.c`, `emit_c.h`, `runtime/*.c`, `runtime/*.h`, `src/driver/planc.c`;
tests `tests/host/e2e_host.c`, `test_mon_binding.c`, `test_runtime.c`.

| Item | Source of truth | File: function | State |
|---|---|---|---|
| ND-500 memory picture on every host; no host type on PLANC data | SKILL "Decided later"; design 1 | `planc_rt.h` head; `emit_c.c` head; `planc_mon_ndmon.c` head | added (the fact was there; the decision and "do not make a data-element a C variable" were not) |
| Windows tool chain is MinGW GCC | SKILL "Decided later" | `planc_rt.h` head | added |
| No trap: wrap, `/0`, bad shift count | nd500-traps; HM 1 | `planc_arith.c`, each routine | there |
| "Emulator only" values; checked arithmetic not built | HM 1; nd500-traps | `planc_arith.c` head | added |
| Which divide is the front end's table | backend 1.23; HM 1 | `emit_c.c`: `gen` IRX_DIV/IRX_MOD; `planc_arith.c`: `planc_udiv` | added (says what was believed first: "UDIV only for one-byte ranges") |
| `planc_udiv` gives a whole word | backend 1.4, 1.23 | `planc_arith.c`: `planc_udiv` | there; "do not cut" added |
| SHIFT size and logical shift | backend 1.24 | `emit_c.c`: `gen` IRX_SHIFT; `planc_arith.c`: `planc_sha`, `planc_shl` | added in `emit_c.c`; there in the runtime |
| One operand without sign makes the compare without sign | backend 1.4 | `emit_c.c`: `compare` | added |
| AND / OR skip the right operand in a condition | new-findings B.4 | `emit_c.c`: `gen_jump` | added |
| BE08: 44, not 300 | PLAN "Decided" 1; backend 2 | `emit_c.c`: `gen` IRX_WIDEN; `e2e_host.c` list | added; there in the test, cause added |
| `IF K RET` returns with K set; the main program goes on | backend 1.7 corrected; HM 3; ND5 8158, 8188 | `emit_c.c`: `after_call`; `planc_core.c`: `planc_init` | there and true; added what was believed before ("K no longer set") and the nd500x-only limit |
| REMOVE / APPEND end the program; no error exit | backend 1.13 corrected; HM 4; BE41, BE42 | `planc_lib.c`: `planc_remv`, `planc_appd`; `emit_c.c`: `gen`; `planc_rt.h` | there in `planc_remv`; added the earlier belief ("leaves through the error exit") and the other three places |
| NIL record in REMOVE; 256 zero bytes at address 0 | HM 4; design 1 | `planc_core.c`: `FIRST_DATA`; `planc_lib.c`: `planc_remv` | added at `FIRST_DATA` (it said only "data starts here") |
| `#NEW` in a full array: read as RETK, a real run shows NIL and no handler | HM 5; new-findings A.8 | `planc_lib.c`: `planc_new`; `emit_c.c`: IRX_NEW; `test_runtime.c` | added (open - section 8) |
| `#NEW` heap layout | HM 5; BE19 | `planc_lib.c` | there; evidence added |
| `#DEMAND` | HM 5 | `planc_lib.c`: `planc_demand` | there |
| `#FATA` prints `(HOST)` | BUGS H2 | `planc_lib.c`: `planc_fata`; `emit_c.c`: IRS_FATAL | there; the two unknown bytes added |
| Twelve differences of the real library from the manual | HM 5 | `planc_io.c` head and each routine | there per routine; pointer to the list added |
| `#GETNO` reads one byte past the format text | HM 5 point 11 | `planc_io.c`: `getno`; `test_runtime.c` | there; "do not rewrite the sum" added |
| Z only as a capital | HM 5; HSF01 | `planc_io.c`: `planc_uti4` | added |
| Terminal: CR LF becomes one line feed; byte 0 not written | HM 6; design 6 | `planc_io.c`: `planc_outbt` | there; "emulator only" added |
| A device other than 1 stops the program | design 6 | `planc_io.c`: `planc_outbt` | corrected (it said "A file number comes from OPEN, which the host runtime does not have") |
| K after a same-length text store taken as 0 | HM 7 | `planc_core.c`: `planc_smove` | there; "a choice, not a fact" added |
| Text into BYTES does not fill up | backend 1.8; BE14 | `planc_core.c`: `planc_smove`; `emit_c.c`: `gen_effect` | there; added in `emit_c.c` |
| A single value into BYTES fills it | backend 1.20; BE33 | `emit_c.c`: `gen_effect`; `planc_core.c`: `planc_sfill` | added |
| A part of an array keeps its element numbers | backend 1.15; BE23 | `emit_c.c`: `build_sub_array` | added |
| Values worked out before the parameter block is touched | backend 1.17 | `emit_c.c`: `gen_call` | there; "do not merge the loops" added |
| WRITE parameter copied back after the handler | backend 1.6; BE13 | `emit_c.c`: `gen_call` | added |
| STANDARD routine: addresses in the CALL | backend 1.16; design 8 | `emit_c.c`: `gen_call` | there; refused list added |
| INISTACK in a routine | backend 1.18; BE28 | `emit_c.c`: `emit_routine`, `leave`; `planc_core.c`: `planc_entm` | there; the why added |
| RETURN in the main program; ERRETURN there refused | backend 1.15; design 8 | `emit_c.c`: IRS_RETURN, `leave` | there |
| Main program without INISTACK refused | design 8; new-findings B.3 | `emit_c.c`: `emit_routine` | added |
| Monitor calls are not a pass-through | SKILL; backend 1.19; ndmonlib-review 5 | `planc_mon_ndmon.c` head, `planc_mon_call`; `emit_c.c`: `gen_mon_call` | there in the runtime; added in `gen_mon_call` |
| ndmonlib is the one implementation; the submodule is not changed from here | PLAN "Monitor calls" | `planc_mon_ndmon.c` head; `planc_lib.c`: `planc_mon_p` | added in the head |
| Seven calls refused | BUGS H1; review 6 | `planc_mon_ndmon.c`: `not_settled`; `planc_mon_ndmon.h`; `test_mon_binding.c` | there without the number; H1 and "do not take a call off the list" added |
| Calls a native program cannot supply | review 4 | `planc_mon_ndmon.c`: `cannot_supply` | there; "must stay in step with the review table" added |
| A stub stops the program | review 1 | `planc_mon_ndmon.c`: `must_be_runnable` | added |
| Error 76B from `#MON_P` itself | review 4, 5.2 | `planc_mon_ndmon.c`: `monp_inner` case 7 | added (`62u` stood with no word) |
| A number above 514B | review 5.2 | `planc_mon_ndmon.c`: `planc_mon_call` | there |
| W1 = 0 after a call that went well | review 5.3 | `planc_mon_ndmon.c`: `planc_mon_call` | added |
| Call 11B: the time | review 5.3 | `planc_mon_ndmon.c`: `cb_instruction_count` | there; "must stay in step with ndmonlib's handler" added |
| Start and stop order of ndmonlib | review 2; design 5a | `planc_mon_ndmon.c`: `planc_mon_start`, `planc_mon_stop`; `planc_core.c`: `planc_start` | there per step; the silent failures and "no stop after abort" added |
| Environment variables; where this is not SINTRAN | design 5a | `planc_mon_ndmon.c`; `planc_mon_ndmon.h` | added |
| K follows the callback | review D10 | `planc_mon_ndmon.c` | there |
| Terminal input | design 5a; review 3 | `planc_mon_ndmon.c` | there; break key and "never tried with a real terminal" added |
| Call 0: files closed, scratch files deleted | review 5.3 | `planc_mon_ndmon.c`: `monitor` | added |
| Registry counts | review 1 | `test_mon_binding.c`: `test_registry` | there |
| `planc` sets the chain limit 4 | PLAN "Decided" 2 | `planc.c`: `main` | there (short); the decision and what is not measured added |
| `planc` refuses with "not compiled yet" | SKILL "What exists" | `planc.c`: `main` | there |
| `--emit c` with `--target 100` refused | SKILL | `planc.c`: `main`; `emit_c.h` | added |
| `-I` look-up also serves the names file; three copies of the name mapping | backend 1.19; PRE02, PRE05 | `planc.c`: `find_include` | added |
| The gate adds one line feed; what a pass does not prove; 8 minutes | HM 6; BUGS H5 | `e2e_host.c` head | there; H5 added |
| Probe list must match `src/ndlink/tests/e2e_nd500.c` | code | `e2e_host.c` | added |
| A refusal keeps the first reason only | design 8 | `emit_c.c`: `refuse`, `c_emit`; `emit_c.h` | added |
| Stack overflow not tested | design 3; new-findings A.9 | `planc_core.c` | there; "do not add a test" added |
| Routine addresses from E0000000H | design 1 | `planc_core.c` | there |
| IMPORT type not compared with EXPORT | new-findings A.10 | `emit_c.c`: `c_emit` | added |
| External names cut at 10 characters | PLAN "final files must match" | `emit_c.c`: `fn_name` | added (this file does no cutting) |
| String literal layout | design 1 | `emit_c.c`: `module_size`, `text_span`, `emit_placing` | corrected: the comment said "(emit.c puts them in the same order)"; it does not any more. See section 8, first point |

## 4. Linter and language server

Files: `src/lint/*`, `src/lsp/*`, `tests/tools/*`. Not touched: `src/lint/main.c`,
`src/lsp/json.h`, `tests/tools/test_json.c`, `test_main.c` (nothing to add).

| Item | Source of truth | File: function | State |
|---|---|---|---|
| The tools report every malformed token (limit 0) | PLAN "Decided" 2; LEX48, 65, 66, 69 | `lint.c`: `lint_analyse`; `lint.h`; `planc_lint.c` head; `lsp.h`; `server.c` head | added |
| The same for hover, definition, outline | same | `server.c`: `analyse_document` | there (one line); why and limit added |
| Why only three lint rules | lint-rules 2; needed-from-front-end 3 | `lint.c`: head | added |
| L001 slang words | lint-rules 1 | `lint.c`: `rule_comment_words` | there; source and limit added |
| L002 / L003: the measured OUTPUT lines | lint-rules 1; HM 2, 5; LEX18 | `lint.c`: `rule_output_width` | there; evidence and limit added |
| `'ARn'` is never judged | lint-rules 1 | `lint.c`: `text_field` | there; limits added |
| OUTPUT is not reserved | LEX58, DCL28 | `lint.c`: `output_is_standard` | there; evidence added |
| Finding ids C / F / L | lint-rules | `lint.c`: `lint_analyse` | added |
| Target 0 is the ND-500 | backend 1.21 | `lint.c`: `lint_analyse` | added |
| A finding in an included file is shown on the `$INCLUDE` line | PRE02; lsp-notes | `lint.c`: `lint_analyse` | there; limit added |
| `$INCLUDE` name mapping; three copies | RM 10695 | `tool_files.c`: `tool_include_file_name`; `lint.h` | added |
| Include search order; a missing file does not stop the tool | lsp-notes; PRE05 | `tool_files.c`: `tool_include` | added |
| Line ends and the parity bit must match the front end | lint-rules rows 50, 52 | `tool_files.c`: `tool_end_position` | added |
| Bytes handed on as they are | `lexer.c` `raw_at` | `tool_files.c`: `tool_read_file` | added |
| Where planc --lint differs from the compiler on purpose | lint-rules | `planc_lint.c`: head | added |
| Positions: bytes sent as UTF-16 units | lsp-notes "Positions" | `server.c`: head, `write_position` | there; pointers added |
| What the server does not do | lsp-notes 2 | `server.c`: head, `lsp_handle` | added |
| Protocol parts written from memory, never run in an editor | lsp-notes 3, 4 | `server.c`; `frame.c`; `main.c` | added |
| Error codes and SymbolKind numbers were looked up | lsp-notes 3 | `server.c`: `ERR_*`, `outline_kind` | added |
| Every name is `variable` | needed-from-front-end 3; LEX58 | `server.c`: `token_type` | added |
| Semantic tokens come from the lexer alone | lsp-notes | `server.c`: `semantic_tokens` | added |
| One piece per line for a token over a line end | LEX19 | `server.c`: `semantic_tokens` | there; evidence added |
| Legend order must match in three places | lsp-notes | `server.c`: `ST_*`, `legend_json`; `test_lsp.c` | added |
| Diagnostics are the list planc --lint prints | lsp-notes | `server.c`: `publish_diagnostics` | added |
| Whole-document sync only | lsp-notes 1 | `server.c`: `do_initialize`, `do_did_change` | there; added at `do_initialize` |
| What `planc_symbol_at` answers | needed-from-front-end 2a | `server.c`: `symbol_at_position` | added |
| Hover text | needed-from-front-end 2a | `server.c`: `do_hover` | added |
| Go to definition for a declaration made by a macro | needed-from-front-end 2a | `server.c`: `do_definition` | there (one line); why added |
| Outline from symbols, never from the words | needed-from-front-end 1 | `server.c`: `in_outline` | added |
| Nothing kept between requests | lsp-notes | `server.c`: head, `analyse_document` | added |
| Bad frames, 64 MB limit | lsp-notes "Bad input" | `frame.c`: `lsp_read_frame`; `lsp.h` | there; cost added |
| Nothing but frames on standard output; MinGW | lsp-notes 4 | `lsp/main.c`: head | added |
| The JSON writer copies bytes from 80 hex up | `json.h` | `json.c`: `json_write_string` | added |
| The tools use the front end through `planc.h` only | needed-from-front-end | `src/lint/CMakeLists.txt` | added |
| WebAssembly build not made | PLAN phase 8 | `src/lsp/CMakeLists.txt` | added |
| Tests: what they prove and do not | TEXT-OPEN; lsp-notes 3, 4 | `test_lint.c`, `test_lsp.c`, `test_frame.c` | added |

## 5. ND-500 emitter, lowering, layout, the intermediate form (OTHER WORKER files)

Read in full, not edited: `src/be-nd500/emit.c`, `src/fe/lower.c`, `src/fe/layout.inc`,
`src/fe/planc.h`, `src/ir/ir.h`. Edited: `tests/unit/test_be_nd500.c`,
`tests/unit/test_layout.c`.

| Item | Source of truth | File: function | State |
|---|---|---|---|
| Value slot is the wider of in-value and out-value | backend 1.1 (BE03, BE15) | `lower.c`: `lay_out_signature` (498) | OTHER WORKER - WRONG: the head says "size of the in-value type, or of the out-value type if there is no in-value"; the code takes the wider. P1 |
| A STANDARD routine has a value slot too | backend 1.18 | `lower.c`: `lay_out_signature` (537) | there |
| A record slot is one word | backend 1.17 | `lower.c`: `lay_out_signature`; `ir.h` `IRA_VALUE` | there |
| A constant beside a narrow operand | backend 1.2 | `lower.c`: `const_size` (653) | OTHER WORKER - THIN. P2 |
| `**` always in a word | backend 1.3 | `lower.c`: `binary` | there |
| Compare without sign | backend 1.4 | `lower.c`: `make_rel`, `relation` | there |
| Calls inside a routine inside a routine | backend 1.5 | `emit.c`: `after_call`; `ir.h` `leave_slot` | there |
| No handler in force inside a handler | backend 1.6 | `lower.c`: `N_ON` | there |
| `IF K RET` returns with K still set | backend 1.7 corrected | `emit.c`: `after_call` (1051) | OTHER WORKER - THIN: nothing about K staying set, the main program, nd500x only. P3 |
| Text into BYTES does not fill up | backend 1.8 | `ir.h` `IRX_TEXT_MOVE`; `emit.c` `gen_effect` | there |
| FOR | backend 1.9; CP 6.5 | `lower.c`: `lower_for_range`, `lower_for` | there |
| CASE: compares in turn; a negative selector | backend 1.10 | `lower.c`: `lower_case` (2823) | OTHER WORKER - WRONG in part: "which picks the same group" is not true for a negative selector. P4 |
| EXPORT / IMPORT names, `d2_` / `p2_` | backend 1.11 | `emit.c`: `emit_unit`, `var_name` | there |
| `Ln` / `Mn` names refused; nd500-as and capitals | backend 1.11, 4; BUGS C3 | `lower.c`: `check_link_name` (3895) | OTHER WORKER - WRONG in part: says a capital name "cannot be taken for a register or an instruction"; C3 showed otherwise. P5 |
| EXPORT ALIAS, IMPORT (SYSTEM) / (COMMON), nested modules refused | backend 1.11; CP 13 | `lower.c`: `lower_module` | OTHER WORKER - MISSING. P6 |
| `.globl` for every imported name | BUGS C3 | `emit.c`: `emit_unit` (1483) | OTHER WORKER - THIN. P7 |
| Pointers, NEW | backend 1.12; CP 7 | `lower.c`: `lower_standard`; `emit.c` `IRX_NEW` | there; the full-heap case MISSING. P8 |
| REMOVE / APPEND end the program (corrected) | backend 1.13 | `ir.h` `IRX_LIST_*` | there and true |
| The same, where the call is written | same | `emit.c`: `gen` `IRX_LIST_*` (790) | OTHER WORKER - THIN. P9 |
| `NIL =: ap`, `ADDR array =: ap` word by word | backend 1.13 | `lower.c`: `lower_desc_store` (2933) | OTHER WORKER - THIN. P10 |
| DISPOSE of an array pointer; a pointer call with an in-value | backend 1.13 | `lower.c`: `lower_standard`, `lower_pointer_call` | there |
| Set size: whole words of 32 members | backend 1.14; CP 1.2 | `layout.inc`: `type_size_of`; `lower.c` `set_shape` | there |
| Sets that do not start at 0 | types 2 (DCL37, 52, 55) | `lower.c`: `set_shape` (272) | OTHER WORKER - WRONG: says "not followed up"; it was. P11 |
| `set_shape` and `layout.inc` are not in step for a range above 0 | same | `layout.inc`: `type_size_of` (127) | OTHER WORKER - MISSING. P12 |
| NOT on sets; `ABS set` | backend 1.14 | `lower.c`: `set_value`, `lower_standard` | there |
| Set `<` and `>` in two loops | backend 1.14 | `lower.c`: `set_relation` (1999) | OTHER WORKER - THIN. P13 |
| A set constant member outside the set refused | types 2 (DCL57, DCL38) | `lower.c`: `set_image` (1772) | OTHER WORKER - MISSING. P14 |
| `IN`: the left side worked out once | backend 1.14 | `lower.c`: `lower_in` | there |
| A part of an array keeps its numbers | backend 1.15 | `ir.h` `IRX_SUB_ARR`; `emit.c` `build_sub_array` | there |
| CONVERT / FORCE | backend 1.15; types 3 | `lower.c`: `lower_standard` (2161-2206) | there; CONVERT to and from BOOLEAN refused with no reason - THIN. P15 |
| RETURN in the main program | backend 1.15 | `emit.c`: `IRS_RETURN` | there |
| STANDARD routines | backend 1.16 | `emit.c`: `gen_call`, `ref_operand` | there |
| WRITE parameter must be a plain data-element of the same size | backend 5 | `lower.c`: `lower_call_to` (1640, 1656) | OTHER WORKER - THIN. P16 |
| Records | backend 1.17 | `lower.c`: `record_where`, `lower_record_store`; `emit.c` `IRX_COPY` | there |
| INISTACK in a routine | backend 1.18 | `lower.c`; `emit.c` `leave`, `emit_unit` | there |
| ON / nested routine with a stack of its own refused | backend 1.18 | `lower.c` (3413, 3558) | there at 3413; MISSING at 3558. P17 |
| MONITOR_CALL | backend 1.19 | `lower.c`: `lower_monitor_call`; `emit.c` `gen_mon_call` | there |
| A single value into BYTES fills it | backend 1.20 | `lower.c` (3223); `emit.c` (929); `ir.h` `IRX_FILL` | there |
| "Arrays of other elements are not measured" | new-findings C (T0806) | `lower.c` (3226) | OTHER WORKER - WRONG now: the result was seen; only the code is unknown. P18 |
| An imported array without bounds | backend 1.21 | `lower.c`: `lower_data` | there |
| ARRAY BOUNDS MISSING unless target 100 | backend 1.21; SPLITB decision | `planc.h` (168) | OTHER WORKER - THIN. P19 |
| Arrays inside records, arrays of records | backend 1.22 | `lower.c`: `field_elem_place`, `record_where` | there |
| Which divide | backend 1.23 | `lower.c`: `divide` (721) | there, complete; "do not simplify" and the two differences from the manual not said. P20 |
| SHIFT | backend 1.24 | `lower.c`: `shift`; `ir.h`; `emit.c` | there |
| BE08: ours follows the manual | backend 2; PLAN "Decided" 1 | `emit.c`: head | OTHER WORKER - MISSING. P21 |
| Instruction forms checked against the manual | backend 3 | `emit.c` | there |
| External names cut at 10 characters | PLAN "final files must match" | `emit.c`: `var_name` (205) | OTHER WORKER - MISSING; the code does not cut. P22 |
| nd500-as pads the code to an even length | PLAN | `emit.c`: `emit_unit` (1499) | OTHER WORKER - MISSING. P23 |
| 12 bytes more data for programs with text | PLAN | `emit.c`: head, `pool_flush` | there (this is the fix) |
| String literal layout must stay in step with the host back end | design 1 | `emit.c`: head; `ir.h` `ir_string` | OTHER WORKER - MISSING. P24 |
| A stored relation is not short-circuit, one in an IF is | CP 12 finding 5 | `emit.c`: `gen_jump`; `ir.h` `IRX_AND` | there |
| OUTPUT routine picked by the type of the value | CP 12 finding 7 | `lower.c`: `lower_output` | there |
| USING: one place per item, never used again | macros-using 2.2 | `lower.c`: `N_USING` | there |
| No traps | nd500-traps | `lower.c`: `N_ON`; `ir.h` `IRX_ADD..IRX_DIV` | there in `lower.c`; `ir.h` THIN. P25 |
| REAL refused | BUGS B3 | `lower.c`: `scalar_of` (230); `planc.h` | OTHER WORKER - MISSING: neither file names B3. P26 |
| ERRCODE outside a handler | backend 5 | `lower.c` (2423) | there |
| RETURN in a handler or FOR-list body; ERRETURN in main; other ON conditions | backend 5 | `lower.c` (3352, 3379, 3404) | OTHER WORKER - MISSING. P27 |
| GO out of a FOR-list body | backend 5 | `lower.c`: `N_GO` | there |
| FOR ... IN REVERSE over a list | backend 5; new-findings C | `lower.c`: `lower_for` (2781) | OTHER WORKER - MISSING. P28 |
| A start value on a local | backend 5 | `lower.c`: `lower_local` (2926) | OTHER WORKER - MISSING. P29 |
| Main program without INISTACK | new-findings B.3 | `lower.c`: `lower_routine` (3547) | OTHER WORKER - MISSING. P30 |
| `max_chained_illegal_characters` | decision 2 | `planc.h`: `planc_options` | there and true |
| PACKED sizes | new-findings D (T0903) | `layout.inc`: head, `layout_record` | OTHER WORKER - THIN / WRONG for components smaller than a byte. P31 |
| Enumeration 4 bytes | new-findings D | `layout.inc` | there. Variant record sizes: not found in the files read |
| Tests: REAL refusal, APPEND / REMOVE, ABS set, operators, modules | BUGS B3; backend 1.13, 1.14, 1.23, 1.24, 1.11 | `test_be_nd500.c` | added |
| Test: "not measured" for a value into an INTEGER array | new-findings C | `test_be_nd500.c`: `t_fill_bytes` | corrected (it said "not measured, so refused"; the result is seen, the code is not) |
| Tests: layout facts | CP 1.1, 1.2; new-findings D | `test_layout.c` | added |

## 6. ndlink, ND-100 back end, BRF, byte comparison (OTHER WORKER files, nothing edited)

Read in full: `src/ndlink/link.c`, `link.h`, `dom.c`, `dom.h`, `main.c`,
`tests/e2e_nd500.c`, `tests/test_oracle.c`, `src/be-nd100/emit100.c`, `src/brf/aout2brf.c`,
`aout2brf.h`, `tests/bytes/bytes_nd500.c`, `tests/bytes/OPEN`, the CMake files. Read in
part or by search only: `test_dom.c`, `test_link.c`, `test_aout.c`, `e2e_nd100.c`, `brf.h`,
`aout.c`, `aout.h`, `nrf.c`, `nrf.h`, `brf.c`, the two `main_*.c` of `src/brf`, `test_brf.c`.

| Item | Source of truth | File: function | State |
|---|---|---|---|
| N1 MIS arithmetic | BUGS N1; LM 8412-8415 | `link.c`: `exec_group` `NRF_MIS` | there |
| N2 REP count 0 | BUGS N2 | `link.c`: `exec_repeat` | there |
| N3 common blocks | BUGS N3 | `link.c`: `NRF_LIB`, `NRF_DDF` | there |
| N4 LRF | BUGS N4 | `link.c`: `NRF_LRF` | there (does not name the older manual line BUGS cites) |
| N5, N6, N7 | BUGS | `link.c`: `check_not_pending`, `check_kind`, `define_symbol` | there |
| N8 a module that ends with the file | BUGS N8; ndlink measurements 10 | `link.c`: `exec_group` (619), `skip_module` (900) | OTHER WORKER - WRONG at 620 ("What the real linker makes of that is not measured"; it was measured). MISSING at 900. F1, F2 |
| N9 - N13 | BUGS | `link.c`: `NRF_DBG`, `do_module`, `segment_size`, `ndl_close`; `dom.c` | there |
| N14 link information not written | BUGS N14 | `dom.c`: `dom_build_header` (97); `dom.h` (145); `main.c` (223) | OTHER WORKER - THIN in `dom.c` and `dom.h`; `main.c` is there. F3, F4 |
| N14: three tests red by design | BUGS N14 | `test_dom.c`, `test_oracle.c` | there |
| N15 vector entry without a symbol | BUGS N15 | `link.c`: `load_by_vector` | there (the number is also used for a second case - section 8) |
| N16, N17 | BUGS | `link.c`: `ndl_load_aout`, `aout_relocate` | there |
| Not numbered: segment 1 only, linking to other files, SET-TRAP-CONDITION | BUGS "Parts not written" | `link.c`: `locate`; `link.h`; `dom.h`; `dom.c` | there |
| ndlink needs no change for modules | backend 1.11 (BE17) | `link.c`: `check_kind` (371) | OTHER WORKER - THIN. F5 |
| MON-CALL-LIB before PLANC-LIB | backend 1.19 | `e2e_nd500.c` (63) there; `main.c` head | `main.c`: OTHER WORKER - MISSING. F6 |
| `e2e_nd500` NOT RUN rules, its variables | PLAN; SKILL | `e2e_nd500.c` head | there |
| BE08 out of the run lists | PLAN "Decided" 1 | `e2e_nd500.c` (81) | there |
| BE08 out of the byte lists | same | `tests/bytes/OPEN` | OTHER WORKER - MISSING. F7 |
| The domain IS compared byte for byte now | PLAN "final files must match" | `e2e_nd500.c` head (14) | OTHER WORKER - WRONG: "The domain is not compared byte for byte with the real one ... What must be the same is what the program does." F8 |
| MATCH / OPEN lists; a listed probe that matches fails | SKILL "identical files" | `bytes_nd500.c` head, `run_list` | there |
| First difference, never a count | same | `bytes_nd500.c`: `compare_area` | OTHER WORKER - THIN. F9 |
| What was measured (N14 the only difference with the real object) | PLAN; SKILL | `bytes_nd500.c` head | OTHER WORKER - MISSING. F10 |
| The assembler pads to an even length | PLAN | `bytes_nd500.c` head; `link.c`: `ndl_load_aout` (1394) | `bytes_nd500.c` cites "BUGS.md C5", which does not exist; `link.c` THIN. F11 |
| ND-100: constant cut to 16 bits | nd100-vs-nd500 3.1 | `emit100.c`: `constant_word` (267) | OTHER WORKER - MISSING. F12, F13 |
| ND-100: one-byte types are not cut | nd100-vs-nd500 3.3 | `emit100.c`: `eval` | OTHER WORKER - MISSING. F12 |
| ND-100: `10/0` is 0, ON OVERFLOW runs | nd100-vs-nd500 3.5 | `emit100.c`: `binary` `IRX_DIV` (384) | OTHER WORKER - MISSING. F14 |
| ND-100: an ERRETURN nobody handles ends the program | nd100-vs-nd500 3.4 | `emit100.c`: `IRS_ERRETURN` (710) | OTHER WORKER - MISSING. F15 |
| ND-100: CASE without ELSE, FOR warning | nd100-vs-nd500 2 | the front end | no place in these folders; one line in F12 |
| ND-100: parity bits | nd100-vs-nd500 4 | `tools/oracle/` | not looked at (not in scope) |
| ND-100: D1, D2, D3, D5, D6 | BUGS D1-D6 | `emit100.c` head; `e2e_nd100.c` | there (line 1036 lacks the number D3: one word) |
| Check which compiler answered | SKILL | `e2e_nd100.c` head | OTHER WORKER - THIN. F16 (the script was not read; its owner should confirm) |
| End goal order: BRF, `:PROG`, BPUN | PLAN "The end goal" | `emit100.c` head | OTHER WORKER - MISSING: the word BPUN stands in no file of these folders. In F12 |
| LR gets 1 added | brf-decoded 5 | `aout2brf.h`, `aout2brf.c` | there |
| MSVC wrongly assumed | PLAN monitor calls step 4 | root `CMakeLists.txt` (12) | there (already corrected). No `build.bat` exists |

## 7. Comment texts to paste into files other workers hold

### ND-500 side (P1 - P31)

**P1** `src/fe/lower.c`, `lay_out_signature`, replaces the head comment:
```c
/* Lays out parameters and value slot from `at` on (CP 2.3).
 *
 * The value slot: ONE slot serves the in-value and the out-value, and it has the size of
 * the WIDER of the two types. Measured (docs/measurements/backend-2026-10-11.md 1.1):
 * probe BE03, "ROUTINE INTEGER2,INTEGER2" has a one-byte local straight after at B.26B,
 * so the slot is two bytes; probe BE15, "INTEGER1 in, INTEGER out" stores the in-value
 * at B.24B and has its first local at B.30B, so the slot is four. This comment first said
 * "the size of the in-value type, or of the out-value type if there is no in-value";
 * BE15 showed otherwise. INTEGER2 and INTEGER1 values travel in the low part of the same
 * register (BY1, H1).
 * Not measured: a two-byte type beside a one-byte type. The rule above is used for it.
 * Callers and the routine itself must agree on this layout, and so must the real library:
 * do not change it without a probe. */
```

**P2** `lower.c`, `const_size`, after the existing comment:
```c
/* docs/measurements/backend-2026-10-11.md 1.2. The two ranges are used for every operand,
 * whatever its type. Not measured: a constant above 32767 beside an INTEGER2 (ours puts
 * it in a halfword). divide() and shift() use this function too, so a change here changes
 * which divide and which shift a line gets (1.23, 1.24). */
```

**P3** `src/be-nd500/emit.c`, `after_call`, added to the head comment:
```c
 * IF K RET returns WITH K STILL SET ("a subroutine return is performed with the flag bit
 * remaining set", ND5 8158), so an error goes up through every routine that has no
 * handler. The main program has the same IF K RET after its calls and there it cannot
 * return: its frame was made by INIT, PREVB is 0, that is a stack underflow trap
 * condition (ND5 8188) and no trap is enabled in a program linked the usual way. Under
 * nd500x the program then goes on with the next instruction, K still set. Read from the
 * instruction trace of probe BE04 (docs/measurements/backend-2026-10-11.md 1.7, corrected
 * 2026-10-12: it first said K was cleared when the middle routine returned).
 * Limit: what a real machine does at that IF K RET is not measured (ND5 1580 speaks of a
 * return to address 0). Do not put a "clear K" or a "stop" after a call in the main
 * program: the real compiler writes neither.
```

**P4** `lower.c`, `lower_case`, replaces the last sentence of the head comment:
```c
 * The real compiler jumps through a table (CP 6.3): BY1 := highest value, W COMP2 x,W1,
 * IF > GO else-group, W2 := x, JUMPG table(W2). Here the selector is compared with the
 * values of each group in turn. For a selector from 0 up that picks the same group. For a
 * NEGATIVE selector it does not do the same: the real code uses the value as an index in
 * front of its table, ours takes the ELSE group
 * (docs/measurements/backend-2026-10-11.md 1.10). The front end has warned OUT OF RANGE
 * for such a CASE (docs/measurements/types-2026-10-12.md section 2).
 * Limit: the bytes are not the real compiler's for any CASE; the jump table is owed to
 * "the final files must match" (PLAN.md). CASE on a BOOLEAN is refused: not measured. */
```

**P5** `lower.c`, `check_link_name`, after the existing comment:
```c
/* Found later, and it limits the sentence above: nd500-as does NOT keep every name in
 * capitals apart from its own words. A name that starts with a capital L, is neither
 * defined nor declared .globl in the file and has + or - beside it ends the assembler with
 * a segmentation fault (BUGS.md C3; docs/measurements/backend-2026-10-11.md section 4).
 * The emitter declares every imported name with .globl for that reason (emit_unit in
 * src/be-nd500/emit.c). Which other capital names the assembler treats in a way of its
 * own is not known. */
```

**P6** `lower.c`, `lower_module`, above the EXPORT loop:
```c
    /* Refused here, each because nothing was measured for it (CP 13;
     * docs/measurements/backend-2026-10-11.md 1.11): EXPORT with ALIAS (which name the
     * real compiler writes into the DEF group), IMPORT (SYSTEM) and IMPORT (COMMON)
     * (common blocks: BUGS.md N3 on the linker side), and a module inside a module.
     * Each needs one probe with the real compiler's NRF read with nrfdump before it is
     * built. */
```

**P7** `emit.c`, `emit_unit`, added to the comment at the `.globl` lines:
```c
     * This is BUGS.md C3; the fault is the assembler's (the pcc-nd500 repository) and is
     * not fixed there. It was found on the corpus program CHATVT, which imports
     * lenMbrRoom(1:16): our text for an element is LENMBRROOM-4(r2). For names that
     * assembled before, the object file is byte for byte the same with and without the
     * .globl line. Do not take these lines out as "not needed": they are needed for
     * every imported array whose name starts with L and whose lowest index is not 0.
```

**P8** `emit.c`, `gen`, case `IRX_NEW`:
```c
        /* Limit: what the real library does when the array is full is not settled. Its
         * code reads as "RETK with W1 = 0" (docs/host/measurements.md section 5); a run
         * showed the eighth NEW give NIL and an ON ROUTINEERROR handler in force print
         * nothing (docs/tutorial/new-findings.md A.8, program ch12/T1207). Which of the
         * two is right needs the listing of that program and a trace. What stands after
         * the call here is what stands after any call. */
```

**P9** `emit.c`, `gen`, case `IRX_LIST_*`, added to the comment:
```c
         * The IF K RET (or the handler call) after #APPD and #REMV is written because
         * the real compiler writes it. It can never fire: both routines are entered with
         * ENTD, left with RETD and do not touch K. REMOVE of a record that is not in the
         * list, and APPEND of one that is, END THE PROGRAM with monitor call 0 inside
         * the library (probes BE19, BE41, BE42; the routine's code is at IRX_LIST_REMOVE
         * in src/ir/ir.h and in docs/measurements/backend-2026-10-11.md 1.13). */
```

**P10** `lower.c`, `lower_desc_store`, added to the head comment:
```c
 * Where ours is correct and not the real compiler's bytes (backend-2026-10-11.md 1.13):
 *     NIL          the real compiler writes BY BMOVE 0B,ap,14B. What BMOVE does with the
 *                  constant 0 as its source was not looked up in the machine manual, so
 *                  ours stores zero into each of the three words. A test against NIL
 *                  reads the first word either way.
 *     ADDR array   for BYTES the real compiler block moves a descriptor that lies in
 *                  the data (BY BMOVE descriptor,R.0B:S,14B); ours stores the three
 *                  words one by one in every case.
 * Both are open under "the final files must match" (PLAN.md).
 * Refused, not measured: an array pointer inside a record or behind another pointer,
 * NEW of an array IN an array, pointers to arrays with two dimensions. */
```

**P11** `lower.c`, `set_shape`, replaces the last sentence ("... not followed up"):
```c
 * Returns 0 for a set this compiler does not handle: a member type that is not an
 * enumeration or an INTEGER RANGE that starts at 0.
 * This comment first said that a range from 10 on "made the real compiler warn OUT OF
 * RANGE, not followed up". It was followed up (docs/measurements/types-2026-10-12.md
 * section 2; probes DCL37, DCL52, DCL55): a member type must start at 0 or 1 and end at
 * 255 or below, anything else gets the warning OUT OF RANGE twice at the type.
 * Limit: a range that starts at 1 - (1:20), (1:31) - is taken by the real compiler with
 * no message and is REFUSED here, because where bit 0 lies in such a set was not
 * measured. Do not "fix" that by letting lo = 1 through with bit = value: probe it. */
```

**P12** `src/fe/layout.inc`, `type_size_of`, case `TY_SET`:
```c
        /* Must stay in step with set_shape() in src/fe/lower.c: the same rule, whole
         * words of 32 members (CP 1.2: 4 bytes for 4 or 7 members, 8 for 41; probe BE22:
         * 16 for 100). TODAY THE TWO DIFFER for an INTEGER RANGE that does not start at
         * 0: this function gives it a size (hi + 1 members), set_shape() refuses it. A
         * set of (1:20) so gets room in the data area and no code. Not measured: where
         * bit 0 lies in a set whose range starts at 1 (the real compiler takes such a
         * type with no message, docs/measurements/types-2026-10-12.md section 2). */
```

**P13** `lower.c`, `set_relation`:
```c
/* For sets longer than a word the real compiler does < and > in ONE loop and uses the
 * flag K to note a pair of bytes that differ (CLRK before, IF = GO 4B; SETK in the loop,
 * IF -K GO after it). Ours runs two loops - one for "subset", one for "equal" - and
 * joins the two BOOLEANs; for four-byte sets it compares whole words. The answers are
 * the same, the bytes are not (docs/measurements/backend-2026-10-11.md 1.14). The front
 * end lets any two sets be compared with = (types-2026-10-12.md section 5: "ds = ns");
 * here sets of two sizes are refused in set_value(): not measured. */
```

**P14** `lower.c`, `set_image`, above `if (lo < 0 || hi >= (int32_t)bits)`:
```c
        /* A member the set has no bit for is refused here. The real compiler takes
         * "(41)" for a set of (0:40) and "s3 (1, 7)" for (0:3) with no message, and
         * warns SET MEMBER OVERLAP only below 0 or above 255 (probes DCL57, DCL38;
         * docs/measurements/types-2026-10-12.md section 2). Which bits it then writes
         * was not measured, so no image is made up for it. */
```

**P15** `lower.c`, `lower_standard`, CONVERT / FORCE, above the first `refuse`:
```c
        /* Refused, because the CODE was not measured: CONVERT to or from BOOLEAN, an
         * enumeration and REAL (backend-2026-10-11.md 1.15). The real compiler takes
         * "i CONVERT BOOLEAN", "f CONVERT INTEGER" and "c CONVERT INTEGER" with no
         * message (probe TYP12, types-2026-10-12.md section 5); what it emits for them
         * was not read from a listing. BIT_SIZE and BIT_POSITION: the same. */
```

**P16** `lower.c`, `lower_call_to`, in the WRITE branch:
```c
            /* Refused: a WRITE parameter that is an array element or a record
             * component, or of another size than the parameter. Not measured
             * (backend-2026-10-11.md section 5): where the real compiler keeps the
             * address of the element across the call, and how it copies a slot back
             * into a place of another size. */
```

**P17** `lower.c`, `lower_routine`, the nested branch:
```c
        /* Refused, none of them measured (backend-2026-10-11.md 1.18 and section 5;
         * CP 13): a routine inside a routine inside a routine, and a routine inside a
         * routine that has INISTACK of its own (probe BE28 has neither; what stands
         * after a call there, and where the return address slot lies on the new stack,
         * is not known). */
```

**P18** `lower.c`, `lower_statement`, the fill branch, replaces the last sentence of the comment:
```c
             * Measured for BYTES of the module and of the frame. A BYTES PARAMETER as
             * the target is not measured and is refused.
             * An array that is not BYTES: this comment first said "not measured". The
             * RESULT was seen since - "7 =: a" with INTEGER ARRAY : a(1:4) puts 7 into
             * every element (docs/tutorial/new-findings.md section C, program
             * ch08/T0806). The real compiler's CODE for it was not read (no listing),
             * so it stays refused. The same holds for text into a part of an array,
             * "'abc' =: s(5:15)" (ch08/T0805), and for comparing BYTES (ch08/T0809). */
```

**P19** `src/fe/planc.h`, `PLANC_D_ARRAY_BOUNDS_MISSING`, replaces the comment behind it:
```c
    PLANC_D_ARRAY_BOUNDS_MISSING,    /* "ARRAY BOUNDS MISSING \"<name>\"": an array without
                                        bounds and without a start value - in IMPORT (probe
                                        BE34) or at the outer level of a module (DCL66).
                                        Given unless target_machine is 100: the corpus
                                        program SPLITB was written for PLANC-100 and has
                                        such an IMPORT. Decided: for the ND-500 the error
                                        IS the right result for SPLITB and the corpus test
                                        expects exactly it (tests/corpus/README.md). Do not
                                        turn it into a warning to make SPLITB compile. */
```

**P20** `lower.c`, `divide`, at the end of the head comment:
```c
 * DO NOT SIMPLIFY THIS FUNCTION. Two results differ from what the manual gives and are
 * what PLANC-500 G does: 40000 / 200 with a (0:65535) and a (0:255) operand is 65409,
 * and 200 / -3 with a (0:255) operand is 18. Decided by the rule "a measurement
 * overrules the manual"; the one exception the owner made is probe BE08, which is a
 * fault of the real compiler's register memory and not a rule of arithmetic.
 * Refused, not measured: a divisor of the type of rule 1 that is neither a data-element,
 * a call nor the result of an operator (the value of a store, CONVERT). x / 0 is left to
 * the machine: no trap is enabled (docs/measurements/nd500-traps-2026-10-11.md).
```

**P21** `emit.c`, head comment, after the "Not the same:" paragraph:
```c
 *   What may be copied from the real compiler's register memory, and what may not
 *   (owner, 2026-10-12): it may be copied only where it leaves out work whose result is
 *   already there (a load of a value a register still holds). Where it changes what a
 *   program computes it is a FAULT of the real compiler and this emitter follows the
 *   manual. The case: probe BE08. "w =: u1" then "u1 =: w" with u1 an INTEGER RANGE
 *   (0:255) and w = 300: the real compiler stores the whole of W1 again and w is 300;
 *   ours loads the byte again (by1 := u1; w1 =: w) and w is 44, the value that was
 *   stored into u1. BE08 is in neither run-and-compare list
 *   (docs/measurements/backend-2026-10-11.md section 2). Do not "fix" 44 into 300.
```

**P22** `emit.c`, `var_name`:
```c
/* NOT DONE, and a known difference from the real files: PLANC-500 G cuts an external
 * name at 10 characters (BLANKSCREE for BlankScreen). Here an imported or exported name
 * is written as long as the source has it (ir_var.name, ir_routine.name), also in the
 * .globl lines of emit_unit and emit_data. So an object of ours and one of the real
 * compiler do not find each other under a name longer than 10 characters, and the link
 * information differs. Owed to "the final files must match" (PLAN.md; measured on the
 * chat client, 2026-10-12). is_exported() in src/fe/lower.c already compares by 10. */
```

**P23** `emit.c`, `emit_unit`, above `out(em, "        .text\n")`:
```c
    /* Known difference in the finished domain, not caused here: nd500-as pads the code
     * of an object to an even length. The smallest probe has 23 bytes of code from the
     * real compiler and 24 from ours, one header byte in the :DOM (PLAN.md, "the final
     * files must match", measured 2026-10-12). The cure belongs in the assembler or in
     * ndlink's a.out reader, not in the text written here. */
```

**P24** `emit.c`, head, end of "WHERE STRING LITERALS AND DESCRIPTORS LIE":
```c
 *   MUST STAY IN STEP WITH the host back end, src/be-c/emit_c.c (where it places the
 *   literals in planc_mem): a native program must have the same bytes at the same
 *   offsets, because the real library reads ONE BYTE PAST a format text when it reads
 *   the width (#GETNO, docs/host/measurements.md section 5) - what lies after the text
 *   decides what is printed. docs/host/design.md section 1 still describes the layout
 *   this file wrote before (each literal as text, zeros, 12-byte descriptor, after the
 *   data-elements); whoever changes one side changes the other and that page.
```
and `src/ir/ir.h`, at `ir_string`:
```c
 * Literals are never shared: each use gets its text and its descriptor again (CP 12
 * finding 9). WHERE they lie is the back ends' business and both must agree: see the
 * head of src/be-nd500/emit.c and src/be-c/emit_c.c.
```

**P25** `ir.h`, at `IRX_ADD, IRX_SUB, IRX_MUL, IRX_DIV`:
```c
                                            /* a, b. Wrapping in `size`; x/0 as the machine
                                               gives it: the largest value with the sign
                                               of x, 0 for 0/0 (ND-05.009.4 6.5). No trap
                                               is enabled in a PLANC program linked the
                                               usual way (docs/measurements/
                                               nd500-traps-2026-10-11.md), so a back end
                                               for a host must MAKE these results: C has
                                               none for signed overflow and for /0. */
```

**P26** `lower.c`, `scalar_of`, added to the head comment:
```c
 * REAL and REAL8 are not here ON PURPOSE: everything with REAL is refused on every
 * target, as "this kind of data-element". The real PLANC-500 G under nd500x makes wrong
 * REAL constants (1.5 and 2.5 give the same bytes, 1.0 =: r stores zero; probes LEX46,
 * GEN01), so there is no oracle to check ours against (BUGS.md B3). REAL literals are
 * kept as text by the front end; no back end converts them. Do not add a case that
 * routes them through a host double: the ND real formats are not the host's. */
```

**P27** `lower.c`, `lower_statement`, above `case N_RETURN`:
```c
    /* Refused in RETURN, ERRETURN and ON below, each because it was not measured
     * (backend-2026-10-11.md section 5; CP 13): RETURN inside the body of a FOR over a
     * list or inside ON ... ENDON (both are local subroutines: a return address would
     * be left behind); ERRETURN in the main program, in a routine inside a routine or
     * in a FOR-list body; ON with more than one condition, or with RANGEERROR,
     * POINTERERROR, STACKERROR (the manual says the last two are not implemented by
     * ND, RM 6.8); ON inside a routine inside a routine, inside a FOR-list body or
     * inside another ON. */
```

**P28** `lower.c`, `lower_for`:
```c
            /* The RESULT is known: REVERSE 1:3, 7, 10:12 gives 3 2 1 7 12 11 10, as RM
             * 6.5 says (docs/tutorial/new-findings.md section C, program ch06/T0603).
             * The real compiler's code for it was not read, so it is refused. FOR over
             * a set (ch13/T1306: the members in rising order) is in the same state. */
```

**P29** `lower.c`, `lower_local`:
```c
    /* A start value or an equivalence on a data-element inside a routine is refused:
     * not measured (backend-2026-10-11.md section 5) - when the real compiler stores
     * the value (at every entry?) was never read from a listing. */
```

**P30** `lower.c`, `lower_routine`, at the INISTACK refusal:
```c
        /* The real compiler says INISTACK INVOCATION MISSING twice - on the line of
         * PROGRAM and on the line of the first statement - then MISPLACED STATEMENT
         * "ENDMODULE", and prints no summary line (docs/tutorial/new-findings.md B.3,
         * program ch01/T0104). The front end does not give those messages yet; this
         * refusal is ours and is what the user sees. */
```

**P31** `src/fe/layout.inc`, head, replaces the line `RECORD PACKED no gaps at all`:
```c
 *   RECORD PACKED                            no gaps between components of whole bytes
 *                                            (GEN02: INTEGER1, INTEGER, INTEGER1, INTEGER2
 *                                            is 8 bytes). NOT RIGHT for components smaller
 *                                            than a byte: a tutorial run gave 7 bytes for
 *                                            RECORD PACKED of INTEGER1, INTEGER, INTEGER1,
 *                                            BOOLEAN, BOOLEAN, INTEGER RANGE (0:7) - this
 *                                            table gives 15 - and 3 bytes for BOOLEAN
 *                                            ARRAY PACKED (1:16), where this file gives 64
 *                                            (docs/tutorial/new-findings.md section D,
 *                                            ch09/T0903). How the bits are laid out was
 *                                            not measured. Until it is, a PACKED type with
 *                                            a BOOLEAN or a small range in it must be
 *                                            refused, not given a size.
```

### ndlink, ND-100, byte comparison (F1 - F16)

**F1** `src/ndlink/link.c`, `exec_group`, replaces the comment at 620-622:
```c
        /* A module that ends with the file, without END, stops the link (BUGS.md, ndlink
         * N8). Measured (docs/ndlink/measurements.md section 10): the last module of the
         * real PLANC-LIB-F00 (LIB FREE_P, at 3FA9H) has no END and no EOF; the file just
         * stops. The real ND Linker B01 LOADS it, and ends with the data address 4 bytes
         * higher than the groups in the file explain; with an END byte added to the file
         * the 4 bytes are gone. Two small hand-made files without END load as if END were
         * there. Where the 4 bytes come from is not found, so nothing is loaded here.
         * (This comment said before "what the real linker makes of that is not measured";
         * it was measured, the cause was not found.) Do not treat the end of the file as
         * an END: that gives another data address than the real linker's.
         * Effect: a PLANC program that needs FREE_P cannot be linked. */
```

**F2** `link.c`, `skip_module`, above line 900:
```c
        /* The same case as in exec_group: a module without END, here in a module that is
         * left out. The real linker must have skipped such a module in every link that
         * did not want FREE_P, and how it finds the end is not measured (BUGS.md, ndlink
         * N8). */
```

**F3** `src/ndlink/dom.c`, `dom_build_header`, replaces the comment at line 97:
```c
    /* Both areas start where the real linker puts them and are EMPTY (size 0, nothing
     * written at 202000H). This is the one known difference between a domain of ndlink
     * and one of ND Linker B01 for the same object (BUGS.md, ndlink N14; three tests are
     * red for it by design: ndlink_unit "link information size equals the real
     * TRAP2.DOM" and the two ndlink_oracle "link information" cases).
     *
     * The real linker writes the defined symbols to 202000H and their total size to
     * D4H. Known (docs/ndlink/measurements.md section 9): the entry layout (LM appendix
     * G), the pointers are 18000000H + file offset, the order is the exclusive-or of the
     * name's bytes, ascending, definition order within one value, and the flag byte.
     * NOT known: one bit of the byte after the name length, and the 16 to 56 bytes the
     * real linker leaves after the end of the list.
     *
     * A domain without it runs: under nd500x, and placed and run on real SINTRAN III
     * (docs/ndlink/link-information-on-real-sintran.md). The real linker cannot APPEND
     * to it or LINK to it. Do not write a size here without the bytes, and do not take
     * these two fields out of the comparison in the tests to make them green. */
```

**F4** `src/ndlink/dom.h`, replaces the comment at 145-149:
```c
/*
 * Fill in a domain header for `d`. `header` is DOM_HEADER_BYTES long.
 * The link information and debug information areas are empty (size 0). For the link
 * information that is a known difference from the real linker's file: BUGS.md "ndlink
 * N14"; what is known and not known about it is at the place in dom.c that writes the
 * size. The debug area is empty in the real files too when no DBG group was loaded
 * (N9: a DBG group stops the link).
 */
```

**F5** `link.c`, `check_kind`, replaces the comment at 371-372:
```c
    /* A reference out of an a.out object does not say which kind of symbol it wants
     * (REF_ANY): the assembler knows nothing about a name it does not define. So it is
     * filled from a DEF or a DDF alike. This is all that linking separately compiled
     * modules needs: measured with a pair of modules compiled by both compilers, all
     * five mixes of our objects and the real compiler's NRF print the same
     * (docs/measurements/backend-2026-10-11.md 1.11, probe BE17). Do not add a kind
     * check for a.out references: the object has nothing to check against. */
```

**F6** `src/ndlink/main.c`, head comment, after line 25:
```c
 * The order of the -l options matters, as the order of SPECIAL-LOAD lines does for the
 * real linker: a library is gone through when it is named, and a module is taken only if
 * one of its symbols is wanted at that moment. A program with MONITOR_CALL needs
 * MON-CALL-LIB-A00 (it defines #MON_P) BEFORE PLANC-LIB - the order of the job file the
 * real link was made with (docs/measurements/backend-2026-10-11.md 1.19).
```

**F7** `tests/bytes/OPEN`, first lines of the file:
```text
# be/BE08 is in neither list, by decision of the owner (2026-10-12). The real compiler's
# code for it is wrong: it stores a whole remembered register where one byte was stored
# (docs/measurements/backend-2026-10-11.md section 2). Ours follows the manual, so its
# bytes must NOT become the real compiler's. Do not add BE08 here or to MATCH.
```

**F8** `src/ndlink/tests/e2e_nd500.c`, replaces lines 14-15:
```c
 * This test compares what the program PRINTS. It is necessary and no longer enough: since
 * 2026-10-12 the final :DOM must also match the real one byte for byte (PLAN.md,
 * "Requirement: the final files must match"). That comparison is another test,
 * tests/bytes/bytes_nd500.c, with its own named open list. (This comment said before
 * that the domain "is not compared byte for byte ... what must be the same is what the
 * program does"; that was the rule until that date.)
```

**F9** `tests/bytes/bytes_nd500.c`, above `compare_area`, in front of the existing comment:
```c
/* Stops at the FIRST place that differs and says where. It never counts differing
 * bytes: one instruction of another length moves everything after it, so a count says
 * nothing about how many instructions are wrong (measured on the first five probes,
 * 2026-10-12). Fix the first difference, run again. */
```

**F10** `tests/bytes/bytes_nd500.c`, head comment, after line 18:
```c
 * WHY OBJECTS AND NOT DOMAINS. The requirement is about the final :DOM file (PLAN.md,
 * "Requirement: the final files must match"). Measured 2026-10-12 on five probes: ndlink
 * fed the REAL compiler's object writes the real linker's file, except for the link
 * information area (BUGS.md, ndlink N14), and exactly the same file for a program that
 * takes nothing from the library. So what still differs in a domain of ours comes from
 * the compiler's object, and it is found here, where a difference can be named by
 * source line. The link information is not covered by this test; the ndlink tests cover
 * it and are red for it.
 *
 * be/BE08 is in neither list by decision: tests/bytes/OPEN, first lines.
```

**F11** `link.c`, `ndl_load_aout`, replaces the comment at 1394-1395:
```c
    /* The text goes to the program segment, the data to the data segment, each in one
     * piece. That includes the zero byte nd500-as adds to make a size even (aout.h).
     * It is loaded because it is in the object, and it moves the load address: the
     * smallest program has code size 24 in our domain where the real compiler's has 23
     * (measured 2026-10-12, PLAN.md "Requirement: the final files must match"). The
     * cause is the assembler's, and the linker cannot tell a padding byte from a zero
     * the program needs. Do not cut it off here by guessing. */
```

**F12** `src/be-nd100/emit100.c`, head comment, a new block after line 44:
```c
 * THE ND-100 IS NOT A SMALL ND-500. Measured on PLANC-100 F with the same sources
 * (docs/be-nd100/nd100-vs-nd500.md); nothing learnt on the ND-500 may be taken over here
 * without a probe on PLANC-100:
 *   - INTEGER is 16 bits; a constant, a start value or a range bound that does not fit
 *     is cut to its low 16 bits with no message (section 3.1);
 *   - INTEGER1, BYTE and ranges that fit a byte are NOT cut to one byte: the same sums
 *     give a full 16-bit value (3.3). Whether such a data-element takes a whole word in
 *     storage was not read out of the listings; values of one byte are refused here;
 *   - an ERRETURN nobody handles ends the program with "NO ROUTINEERROR HANDLER,
 *     ERRETURN=nnnnnnB" (3.4); on the ND-500 the program goes on;
 *   - 10 / 0 is 0, and an ON OVERFLOW handler DOES run for it and for 32767 + 1 (3.5);
 *   - a CASE over a range without ELSE that does not name every value is an ERROR, and
 *     a FOR range that runs downwards a warning (section 2). Both are the front end's
 *     to say; CASE and FOR are refused here.
 * WHAT IS NOT WRITTEN AT ALL: a BPUN file. The owner's order for the ND-100 is BRF
 * objects, :PROG and BPUN (PLAN.md, "The end goal"); BRF comes from src/brf, :PROG from
 * the real BRF-LINKER, and nothing in this repository makes BPUN.
```

**F13** `emit100.c`, above `constant_word`:
```c
/* A constant as one word of a list. The value is cut to its low 16 bits with no message,
 * as PLANC-100 F does it: "100000 =: k" stores -31072 and compiles with 0 DIAGNOSTICS
 * (docs/be-nd100/nd100-vs-nd500.md 3.1, probes BE05, BE06, BE11). The same cut is the
 * (int16_t) in eval, case IRX_CONST. Do not add a range message here. */
```

**F14** `emit100.c`, `binary`, case `IRX_DIV`, in front of the comment at 389:
```c
        /* Nothing is done about a divisor of 0: the instruction is RDIV ST as the real
         * compiler writes it, and the result is the machine's and the library's. Measured
         * on PLANC-100 F with PLANC-1BANK-F00: 10 / 0 prints 0 with no handler, and with
         * ON OVERFLOW in force the handler runs (docs/be-nd100/nd100-vs-nd500.md 3.5,
         * probes TRAP1, TRAP2). That is NOT the ND-500's answer (the largest value, no
         * handler); do not bring the ND-500 rule over. Handlers are refused here so far. */
```

**F15** `emit100.c`, `statement`, case `IRS_ERRETURN`:
```c
    /* Refused with every routine (BUGS.md nd100 D2). When it is built: on the ND-100 an
     * ERRETURN that no handler takes ends the program with "NO ROUTINEERROR HANDLER,
     * ERRETURN=000007B" (docs/be-nd100/nd100-vs-nd500.md 3.4, probe BE04) - the main
     * program does NOT go on as it does on the ND-500. The call of 5ERET after 5UTI4 and
     * 5UTBY above is that error exit (PT 5). */
```
Also `emit100.c` line 1036: "(design.md, open points)" should read "(BUGS.md nd100 D3;
design.md, open points)".

**F16** `src/be-nd100/tests/e2e_nd100.c`, head comment, after line 18. The script
`planc100-oracle.sh` was not read for this audit; its owner should confirm before pasting.
```c
 *      The script reads the compiler's banner and fails on the wrong one ("ND-100 PLANC
 *      COMPILER - APRIL 18, 1985   VERSION F"): no pack has both compilers, and a golden
 *      file from the wrong one would look right. This test relies on the script for
 *      that check and has none of its own.
```

## 8. Code with NO source of truth in any document

These are fixes, special cases and limits that no `BUGS.md` entry, measurement, decision or
manual line stands behind - or things that were measured, are not built, and have no
`BUGS.md` entry. Line numbers are those of the day.

### Numbers cited in code that do not exist in `BUGS.md`

- `tests/bytes/OPEN`, all 129 lines: every probe is "not sorted yet (BUGS.md C0)". There
  is no C0. One bucket for every probe is not a named cause per probe. `tests/bytes/MATCH`
  is empty, so the test holds nothing to "must match" today.
- `tests/bytes/bytes_nd500.c`, `run_list` line 821: a line of OPEN passes if it holds the
  text `BUGS.md C`. The number is not checked, and a cause with an N, B or D number would
  be refused.
- `tests/bytes/bytes_nd500.c`, head line 55, `main` line 881, `compare_area` line 570:
  "BUGS.md C5" for the assembler's even padding. There is no C5, so the one-byte allowance
  in `compare_area` has no open entry behind it.
- `src/be-nd500/emit.c`, `move_to`, line 278: cites `BUGS.md C8` for the register memory.
  There is no C8. Line 22 says "PLAN.md carries that step"; PLAN.md has no such step.

### Places where our program does something else than the real compiler, with no entry

- `src/fe/directives.inc`, `command`, default branch: **a `$*` inline assembly line is
  dropped without a message.** The real compiler compiles it (T1605). A program with `$*`
  compiles here and does something else. In the same branch `CPU-EXTENSION`,
  `REAL-PRECISION`, `SEPARATE-DATA`, `ND100-EXTENDED`, `DEBUG-MODE`, `LIBRARY-MODE`,
  `MODULE-LIBRARY-MODE` are ignored without a message.
- `src/be-c/emit_c.c`, `module_size`, `text_span`, `emit_placing`: **the string literal
  layout of the host back end matches neither `docs/host/design.md` 1 nor what
  `src/be-nd500/emit.c` writes now.** The byte after a format text is read by `#GETNO` when
  it is a digit, so a format followed by a value text that starts with a digit can print
  differently on the host. Whether a gate probe has that shape was not checked.
- `src/fe/layout.inc`, `layout_record`, `type_size_of`: `PACKED` on an array is never looked
  at, and `RECORD PACKED` with a BOOLEAN gives 4 bytes per BOOLEAN - a plausible wrong size
  with no refusal (measured: 7 bytes and 3 bytes, T0903).
- `src/fe/layout.inc` against `src/fe/lower.c` `set_shape`: a set of `(1:20)` gets a size
  and no code.
- `src/fe/lower.c`, `lower_routine`, line 3522: a main program with parameters, an in-value
  or an out-value sets `failed` and returns with no message.
- `src/fe/parse.c`, `parse_type`: an unknown type name gives ILLEGAL SYNTAX, the real
  compiler NOT PREVIOUSLY DECLARED (CHATXMS). PLAN calls it a defect; no BUGS number.
- `parse.c`, `parse_module_items`, `parse_statements`: IMPORT is taken anywhere; the real
  compiler refuses it after the first data declaration (backend 1.17).
- `parse.c`, `parse_module`: a module name is never looked up (`MODULE bits`, T0508).
- `parse.c`: INISTACK INVOCATION MISSING is given nowhere in `src/`.
- `parse.c`, `check_store`, `parse_expr`: ILLEGAL OPERAND FOR STORE OPERATOR only for an
  unknown name; a number or a CONSTANT as target gets no message.
- `src/fe/macros.inc`, `copy_body`: a double quote in a string of a macro body is refused;
  the real compiler takes it (T1510). `macros-using-2026-10-12.md` 1.6 still lists it as
  not measured.
- `src/fe/lexer.c` `lex_directive` / `directives.inc` `include_file`: an include file
  without `$EOF` is taken; the real compiler never returns from it (PRE02). No decision.
- `runtime/planc_io.c`, `planc_outbt`: `device != 1` stops the program for `OUTPUT(n, ...)`.
  The real library would make monitor call 2B with that device; under nd500x devices 0
  and 2 print like device 1. `design.md` 6 states the stop as a rule with no measurement.
- `runtime/planc_lib.c`, `planc_new`: K is set when there is no room - from the
  disassembly; the one real run (T1207) shows no handler running. Open, no BUGS entry.
- `runtime/planc_mon_ndmon.c`, `not_settled`, case 215 (327B): the whole call is refused;
  BUGS H1 says "(function 3)" only.
- `src/ndlink/link.c`, `ndl_close`, line 1615: undefined references stop the link and no
  domain is written; the comment itself says the real linker writes one marked
  "insufficiently loaded".
- The include name mapping exists three times (`find_include` in `src/driver/planc.c`,
  `tool_include_file_name` in `src/lint/tool_files.c`, `test_include` in
  `tests/unit/test_files.c`) and the copies differ: two cut a name that is too long, one
  refuses it; two hand the front end the bare file name, one the host path. All three drop
  `(user)`, so two files of one name under two SINTRAN users are one file.

### Special cases built by likeness, not by a probe

- `macros.inc`, `copy_body`, the branch for `(`, `)`, `,`, `.`, `;` after a quote: MAC11
  measured `)` only.
- `macros.inc`, `define_macro`, the `$ENDMACRO` check: only `-&` with `$ENDMACRO` on the
  next line was measured (MAC24); the same-line shape is refused by likeness.
- `directives.inc`, `skip_branch_text`: text a `$IF` skips was already cut into tokens, so
  a malformed token there still swallows the next line (which can be the `$ELSE` or
  `$ENDIF`) and still ends the reading of an include file. Not measured.
- `lexer.c`, `commands`: `KILL`, `EJECT`, `SEPARATE-DATA`, `ND100-EXTENDED` have no probe
  and no manual line cited; `$KILL` has behaviour built in `command` with no source.
- `lexer.c`, `find_command`: "an exact spelling wins" and the name that fits several
  commands are not measured; the real `AMBIGUOUS COMMAND` message is never given.
- `lexer.c`, `lex_source` / `dollar_starts_command`: `$` followed by anything but a letter,
  `*` or a blank ends the statement; only the blank was measured (LEX43).
- `lexer.c`, `is_run_char`: `%%` and `&&` outside a string join an operator run; not
  measured.
- `lexer.c`, `fold`: the code folds 140B-176B, the measurement file says 140B-177B. Only
  `~` and `{` were measured.
- `directives.inc`, `conditional`: `UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME` is taken
  from the manual's list (RM 11543) and given under the id `PLANC_D_ILLEGAL_SYNTAX`; no
  probe has produced it.
- `types.inc`, `type_name`: every number up to 127 is named "INTEGER1"; only the number 1
  was measured.
- `types.inc`, `check_std`: PRED on an integer, and MOD / SHIFT with any non-integer on
  the left, give a message; only "a BOOLEAN on the right" and SUCC were measured.
- `lower.c`, `shift`, line 832: a shifted constant counts as never negative above 127 /
  32767. BE38 is cited for 200 in a byte; the halfword limit names no probe.
- `lower.c`, `divide`, line 786: the `same` expression. The rule is stated; the one-sided
  form `!b_const && sa <= sb` names no row.
- `lower.c`, `lower_data`, line 3762: two data-elements with one name get labels `NAME.2`,
  `NAME.3`. Nothing says nd500-as takes a dot in a label or what the real compiler does
  with the second one.
- `lower.c`, `hidden_var`, line 1795: set constants are named `0C<n>`. No note that
  nd500-as takes `d_0C9`; only the unit test pins it.
- `layout.inc`, lines 71-73: the two-byte range limits on the ND-500 name no probe.
- `emit.c`, `emit_unit`, lines 1537, 1553: the stack size is written `:h` up to 32767 and
  `:w` above. No probe or CP line for the limit.
- `emit.c`, `IRS_JUMP` and every `if .. go`: no size is written on the jump. CP 12 finding
  3 says the compiler picks jump sizes and nd500-as does not; what nd500-as writes for a
  plain `go L` is stated nowhere that was read.
- `emit.c`, `gen`, `IRX_WIDEN` line 609 and `IRX_NARROW` line 636: `w1 and $255` /
  `$65535`. The first cites RM 6146 and no probe; BE23 shows no AND in the real code.
- `emit_c.c`, `gen_statement`, IRS_SUB_ENTRY / IRS_SUB_END: `g->ftemp_floor =
  g->max_ftemps`. Why frame words given out before a local subroutine are not given out
  again is written nowhere.
- `planc_mon_ndmon.c`, `monp_inner` case 12, the `else` branch ("no monitor call at all"):
  no table entry reaches it as far as the review says, and no document explains it.
- `link.c`, `load_by_vector` line 1145: a vector entry with a NUL symbol and a value other
  than -1 is refused under the number N15; BUGS N15 is about another case.
- `link.c`, `exec_group`: `NRF_IHB` line 832 refused ("not measured", no number);
  `NRF_RMV` line 721 (RMV of a symbol with waiting references); `NRF_SLA` line 735 and
  `NRF_FMO` line 768 to an undefined symbol - no source for any of them.
- `link.c`, `exec_repeat` line 582: REP of BEG, END, EOF, LIB, LBB refused, and line 547 a
  negative count. No source.
- `link.c`, `do_module` line 975: a BEG address length of 0 is taken as well as 4; the
  manual line cited says "Must be 4, if used".
- `emit100.c`, `binary` line 372: `* 2, * 4, * 8` become `SHA`. `emitter-patterns.md`
  backs it; the comment at the place does not cite it.
- `src/brf/brf.c` line 23, the STAMP group 30B: read off one library file.

### Limits with a number nobody chose in a document

- `parse.c`: `params[64]`, `formals[64]`, `late[64]` drop the rest without a message;
  `monitor_call_name` `want[64]`.
- `parse.c`, `parse_export`: `(SYSTEM)` after EXPORT is read and thrown away.
  `parse_declaration`: `MOD expr` after a record component is read and dropped.
  `parse_type`: the expression of REAL PRECISION is read and dropped.
- `macros.inc`: `MACRO_MAX_FORMALS` 100; formal names cut at ten characters.
- `directives.inc`, `include_file`: `nfiles < 4096`; when hit, the message says the file
  cannot be read.
- `emit_c.c`: `mk` / `txt` 128-byte expression text, the `vsnprintf` result not checked, so
  a longer text is cut without a message; `MAX_ARGS 64`; `cname` makes one C name of two
  PLANC names that differ only in a character outside letters, digits and `_`.
- `planc_core.c`: `planc_place` stops above 7FFFFFFFH; `planc_stop` uses `exit(3)`.
- `emit100.c`, `output_head` line 593 and `statement` line 685: formats and texts longer
  than 128 characters are refused; the reason is not written at either place.
- `link.c` line 516: `MAX_NESTING 32`.
- `src/lsp/server.c`: `outline_parent` `guard = 64`; `write_outline` `depth < 32`;
  `char dir[1024]` (also in `planc_lint.c`). `src/lsp/lsp.h` `LSP_MAX_BODY` 64 MB;
  `frame.c` `MAX_HEADER_LINE 512`. `tool_files.c` `char file[300]`.
- `src/lint/lint.c`: `text_field` stops at 100000 and takes capital `A` / `L` only;
  `rule_comment_words` has seven words copied from the old `planc-lint.py`.

### Tests that are missing or stale

- No test in `tests/tools/` checks that the linter or the language server reports past
  four chained ILLEGAL CHARACTER errors.
- No test makes any of the seven H1 calls, so nothing fails if one is taken off the
  refused list.
- `tests/unit/test_be_nd500.c`: several cases expect text the emitter no longer writes
  (`sd_0`, `.align 4`, two instructions where `move_to` now writes one). These are the red
  cases of the unit suite. The line "Whole probes through the real assembler." above
  `t_using` belongs to `t_probes_assemble`.
- `tests/tools/test_lint.c` expects no finding for a routine named `output`; what the real
  compiler says for a routine of that name is not measured.

### Documents that disagree with each other or with the code

- The manual lines for USING: `parse.c` and `fe_internal.h` cite RM 6723-6819 and RM 6763,
  `macros-using-2026-10-12.md` cites RM 7663-7740. Not checked against the manual.
- `docs/host/design.md` section 1 describes a string literal layout that neither back end
  writes now.
- PLAN phase 2 says "every rule in `planc-lint.py` reproduced as a test";
  `docs/tools/lint-rules.md` records that 39 of 56 rules were not carried over.
- No file in the repository writes or names BPUN, which is in the owner's order for the
  ND-100 target.

## 9. Section 7 texts put into the code (2026-10-19)

Each text of section 7 was checked against the code first. Comments only; no code changed.

- **Added now:** P1, P2, P4, P5, P6, P10 (the refused cases only), P14, P15, P16 (the size
  case only), P17 (the INISTACK case only), P19 (planc.h), P20 (without the BE08 clause),
  P26, P27, P29, P30, F5, F6, F8, F9, F12 (the BPUN sentence marked unverified), F13, F14,
  F15, F16.
- **Already in the code in another form:** P3, P7, P8, P9, P11, P12, P21, P22, P23, P24, P25,
  P31, F10; also the ND-500 NIL and ADDR notes of P10.
- **No longer true, so not added:** P13 (set relations are now one byte loop like the real
  compiler), P18 and P28 (the fill of an array and FOR over a list in REVERSE are built),
  F1 to F4 and F11 (link.c now carries its own N8 text, the link information is written
  by linkinfo.c, and the pad byte is handled in ndl_load_aout), F7
  (BE08 is copied now, owner rule of 2026-10-13).
