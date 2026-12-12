# nd-lang - plan

**Next:** `docs/TODO.md` phase 3: D4 (long constants where the string words and conversions write), B3 (REAL8 on the ND-100); then C1 (host) and C2 (ND-100: B6, E10). Phase 2 waits on the owner.

This file holds outstanding work only. A finished todo is deleted, never ticked; its facts go into `docs/`. Defects are
in `BUGS.md` by number. The first plans (2026-10-11 to 2026-10-14) are in the git history; their design decisions
are in `docs/how-it-builds.md` section 8.

**HOLD (owner, 2026-10-12): no XMSG development** (`ndlibxmsg`, `ndxmsgd`, the XMP routines, Q19, Q20) until the owner
says he is involved.

## Goal

A new PLANC compiler in C: one front end for compiler, linter and language server; back ends for the ND-500, the ND-100
and the host (C with `libplanc` on ndmonlib); the linker `ndlink`. The real compilers and linkers under nd500x and nd100x
are the oracles. Our `:DOM` and `:PROG` are the real chain's, byte for byte. End goal: the chat client and server
(NDInsight, `SINTRAN/XMSG/SINTRAN-CHAT`) compiled by ours run on the host, the emulated ND-5000 and a real ND-5000.

## Where it stands (measured 2026-12-05, Debug build, 67 of 67 ctest groups with `tools/run-gates.sh` without `--nd100`, numbers read from that run's ctest log; rows with another date were not run that day)

| Gate | Result |
|---|---|
| `planc_unit_tests` | 244 of 244 (2026-12-11) |
| `bytes_nd500` (ND-500 object = the real one) | 949 of 949 probes, none open (2026-12-11) |
| `domains_nd500` (whole `:DOM` = the real one) | 953 equal, none refused, none failed (2026-12-11) |
| `domains_nd500_via_nrf` (the same, each object written as NRF by `ndlink --emit-nrf` and loaded as NRF) | 953 equal, none refused, none failed (2026-12-11) |
| `realnrf_nd500` (the REAL ND Linker B01 links the NRF that `ndlink --emit-nrf` wrote from our object; the domain compared with `tests/ndlink/whole`) | 203 of 203 |
| `emitnrf_bytes_nd500` (the NRF of `ndlink --emit-nrf` = the real compiler's NRF, byte for byte) | 203 of 203 (2026-12-11) |
| `e2e_nd500` (runs on nd500x, prints what the real build prints) | 757 of 757 |
| `tutorial_nd500` | 171 of 212; none open by name (`tests/tutorial/OPEN` is empty), 41 have no output to compare (2026-11-29: 38 the real PLANC-500 G stops with an ERROR, their `.diag` is the real output; T1308 the compiler stops without a message, T1311 and T1404 do not link, `tests/tutorial/MANIFEST` head) |
| `e2e_host` and `e2e_host_g` (run natively) | 434 of 434 each (2026-12-05); passed again 2026-12-11, count not read |
| `tutorial_host` (the tutorial, natively) | 168 of 212; 3 open by name (`tests/tutorial/HOST-OPEN`: H23, H2, H15), 41 have no output to compare |
| `snx_tutorial` (the tutorial as `.snx`) | ND REAL: 150 passed, 21 open by name; IEEE REAL: 146 passed, 25 open by name |
| `ndlink_oracle` | 236 + 32 probes and 846 links, the real domain every byte; 3 sintran links equal but for the LINKLOCK (2026-12-11) |
| `e2e_nd100` | 699 of 699 probes match the real object and program file, 481 of 481 designed, 0 failed (full run 2026-12-11, commit 10bab1e8). Needs an nd100x with the 32-place shift fix (nd100x `51d2e34`, BUGS.md D45). About 34 minutes more than the rest |
| MAC assembler (`src/mac`) | `mac_unit` 778 passed (2026-12-05); BRF output `mac -B`: `mac_brf` 622 of 622 equal to the real MAC (2026-10-31) |
| NPL compiler (`src/npl`) | 1475 of 1475 probes equal, `npl_unit_tests` 3051 checks (2026-12-05); 45 of 45 SINTRAN units equal to the real compiler (2026-10-31; `docs/npl/handoff-2026-10-31.md`) |
| Message texts word for word | G: 1700 match, 1 open (LEX77); tutorial programs without an output: 40 match, 1 open (T1212); PLANC-100 F: 548 match; order check beside the parser: 1948 programs agree |

## Phases and todos

Every todo is one action. "Done when" is how it is checked. Each phase has an exit gate.

### Phase A - The host prints what the real ND-500 prints (in progress)

Exit gate: `tutorial_host` green; BE08, RM07, PT01, PL01, FL04, CS08 on the `e2e_host` list and passing (2026-12-05: all but CS08 are on it and pass).

| # | Todo | Done when |
|---|---|---|

### Phase B - Lane 2 (SINTRAN III on nd100x with its ND-5000): what it showed; REAL numbers, B3 (next)

Exit gate: `ch16/T1601` passes on the ND-500 and the host; REAL refused nowhere.

| # | Todo | Done when |
|---|---|---|
| B2a | Probe EOF01 (`docs/measurements/end-of-input-2026-10-14.md`) into the gates: `e2e_nd500` and `e2e_host` need a data file in the SINTRAN root of the run | EOF01 in both gates |
| B5 | H18 rest: the compiler's trap on DCL06 (not the nd500x CONV fault: DCL06.diag is the same under the fixed nd500x) | explained |
| B3 | REAL8 on the ND-100, what is still refused by name (BUGS.md nd100 D46; built: `docs/measurements/real8-nd100-2026-11-29.md`, the last INPUT forms R8N46-R8N4B in section 14): INPUT into a REAL8 element whose index is a parameter, a call or 32 bits; a component at word 0 of a record local or behind a parameter word; a record inside a record; ar(k).x with a constant k (`input_real8_place_ok`, message "INPUT on the ND-100 into this kind of REAL8"); OUTPUT and the other uses of q.x, a REAL8 component behind a record parameter's word ("this form of REAL8 on the ND-100") | each of those built, or measured and kept in BUGS.md B3 with the evidence |
| B4 | REAL on the host, what is left (BUGS.md H21; the REAL and the REAL8 arithmetic, conversions and OUTPUT are built and tested): `r ** n` on a REAL or a REAL8 where the result needs rounding (the cases the manual settles are built for both, `**` on a REAL8 since 2026-12-11; neither manual gives the algorithm, PLANC-500 G is one `AXI` instruction known only through nd500x: H21 item 2); INPUT of a REAL cut to the `d` of `Fw.d` as the manual's examples show (`#INRE` does not cut; not measured, H21 item 3); a REAL8 read from a D register copy (no probe reaches it, H21 item 1); RD66 (H21 top: the host lays no text descriptors) | T1704 passes on the host |
| B6 | REAL on the ND-100, what is left (BUGS.md nd100 D45; `docs/measurements/real-nd100-2026-10-19.md`, `docs/measurements/real-nd100-fold-2026-10-21.md` sections 6 to 8): for a REAL array of two dimensions as a parameter: an index other than a constant 0 to 3 or a 16-bit INTEGER of the module or of the routine, a local, imported or passed-on array as the argument; a constant-index element beside a worked-out one in two arrays that are not both of the module, or with two dimensions; `**` in a relation beside anything but a data-element, a literal or another `**`; an operation with a `**` operation as its right operand and anything but a data-element on the left; OUTPUT of a `**` whose base is a literal or has a call, or whose exponent is not a constant or a data-element of the module; the fold of literals beyond the exponent range. `++` and `--` stay refused (a fault of PLANC-100 F, `real-compiler-faults.md` 1.46) | a probe for each of these equals the real object |

### Phase K - The front end on the real compiler's mechanism (owner 2026-10-15: map, then port)

Why: the ND-500 back end was read from the real compiler's code (`src/be-nd500/regs.inc`, 160
addresses); the front end was, until 2026-10-15, fitted to probe output. Decided: first a map,
then `src/fe` rebuilt part by part on the real mechanism.

Exit gate: every part of `src/fe` stands for a named routine of the real compiler, read at its
address; the 681 message probes and the byte tests still pass.

| # | Todo | Done when |
|---|---|---|
| K4 | Dispatch on the real statement table and symbol kinds. Built: the table of module level and routine body (`src/fe/stmt.c`, `fe_statement_route`), and the parser asks it in four places: the order shadow, `stray_closer`, a ":" that starts a module statement, and the statement words IF, CASE, FOR, DO, WHILE, GO, ASSERT, ON in `parse_statement` (by the reader address the table gives; both tables, `08009344` and `080094E4`, send these kinds to stubs that call the same readers - read in the table words of the domain file). Every other statement is still picked by its first word. Left: (1) the parser asks the table and the symbol kind of the first word for every statement; (2) the table of the lists inside IF, CASE, FOR, DO, WHILE, ON (`080094E4`) is built (`fe_inner_route`, stmt.c) and ends the list where it sends a word to `080049F2` (put back, return, no message; probes dcl/K4P01-K4P13), only for a word at the start of a statement whose kind `shadow_kind` knows. `080049D4` (kind 01) and `080048D4` (value kinds) are the same code: put back, expression statement `0800D33C` - the parser does not yet take its expression statements from this table. ROUTINE is kind 12 and PROGRAM kind 03 class B (their entries in the .dom), so the table ends the list at ROUTINE (K4P13); ENDROUTINE in such a list gives MISSING KEYWORD in the list (`080049B5`) and the construct does not look for its end word (K4P14). Built from the table too: USING and ENDUSING are kinds 56 and 57 (predeclared names, `using_kind`), and in parse state 4 a word the expression statement refuses at once (kinds 0F, 12: operand-start table `0800A55C` to `0800F104`, `fe_operand_start`) gives ILLEGAL SYNTAX. Left in (2): the list ends only at a word where a statement starts (`at_start`). The catcher `08004892` passes an error up (`080048A7`, retk) when its code is not 0 or after ENDROUTINE (b.18), and returns from the list for code 0; twelve errors inside an IF list (probes dcl/K4P15-K4P26: store, syntax, bracket, closer, unknown name, declaration) are equal on G with no change; which statement errors carry a code other than 0 is not read. TYPEOF (kind 10, G `080141A0`, F the same kind), USING and ENDUSING are taken by the kinds of their entries (`fe_predeclared_kind`, stmt.c), not by spelling. The operator entries are read (`fe_operator_kind`, stmt.c): the store takes a target of kind 3F or 4 only (`0800F46C`, `0800F49B`), any other kind is ILLEGAL OPERAND FOR STORE OPERATOR (`0800F500`; dcl/STQ01-STQ13); a kind 4 operator with no one-operand form where an operand is wanted is ILLEGAL DATA TYPE (dcl/K4P27-K4P31). The operator words ABS, MOD, SHIFT, AND, OR, XOR, NOT, IN are found by their entries (`fe_word_operator`, stmt.c): as a store target they make the store a call of the operator (`080114DE`, `0800FC17`; NOT and ABS, with no form with a first operand, read the operand and give ILLEGAL DATA TYPE), and a statement that is only such a call gets EXPRESSION DOES NOT STORE A VALUE (`operator_word_call`; dcl/K4P32, K4P34-K4P48, K4P53). A refused statement that starts with an operator is read by the expression statement (`misplaced_value`; dcl/K4P33, K4P49-K4P55). At parse state 3 a name of kind 01 or 03 goes to the declaration by the table (`stmt_list_statement`); kind 01's NOT PREVIOUSLY DECLARED is the type reader's (`08008130`, kind 1 at `080081EC`, message at `0800823A`). Still picked by word: the expression statement and the declaration in parse state 4 and at module level, and TYPEOF, RECORD, ROUTINE at state 3. PLANC-100 F gives the same messages for all the probes (tests/oracle100-fe K4P15-K4P55, STQ01-STQ10, STQ12, STQ13; K4P51 "=: n" among the declarations goes another way, equal already); (3) every keyword now has the kind of its .dom entry (PACK/PACKED 0A at 080140A6/080140D8, WRITE 0C at 0801413C, ENDRECORD 2C at 0801477A; a keyword with none stops by name), kind 05 is POINTER only; parse state 3 of a body is chosen by the table: TYPE, CONSTANT by their targets, kinds 01, 03, 0F, 10, 12 to the declaration whatever follows; TYPEOF in the type reader as G 0800815E (a kind 04 name, else "(" name ")" each reported and gone on from) (dcl/K4P62-K4P75, K4P77, K4P79, K4P83; K4P62-K4P71 equal on F too). Left in (3): the table and the kinds now decide in parse state 4 too (kinds 01, 03, 0F, 10, 12 to the expression statement through `0800469A`); a plain INTEGER, REAL or BOOLEAN that starts a statement is read as a constant value of its type (`0800E6FE`, `08008D5B`, class 4-7 to `08008DF0`, `0800D60D` with strength 7, UNABLE TO EVALUATE from `0800D64B`; `type_constant_operand`; dcl/K4P97, equal on G and F); a real number has no name in a message (dcl/K4P98, module level, equal on G and F); other type words and value types are refused by name (the class check `0800B455` for other pairs not read); K4P76, K4P80-K4P82, K4P84 built 2026-12-12 and in the MANIFEST (K4P76, K4P80-K4P82 also on F; K4P84 does not finish on F, it waits for input, so it is not in the F list): at state 3 a kind the table sends to `08004848` (":", ")" left behind a declaration, which puts the word back at `08006D34`) is ILLEGAL SYNTAX and the body catcher skips, no INISTACK test (the order check case `08004F97`); at state 4 the ILLEGAL SYNTAX of `0800F104` is raised through `0800500A`, which always passes code 0 (`080050C6`), so the expression catcher `0800E41E` skips to kind 18H-2FH and `0800D344` ends the statement normally - a word such as ENDRECORD on the line starts the next statement; a predeclared word declared a second time gets one warning. The record flag is built (`p->shadow.record`, G `08008E44`): set by the record body (`08008767`), put back only at its normal end (`080087F0`); while it is set every error gets "- IN RECORD SPECIFICATION" (`0800500A` at `080050AA`, in `diag_at`). At the outer level of a module a record body is read by the module's statement list (`record_list`, as `08004620` from `080087CE`, after the order check with kind 03 at `080087C7`); ENDRECORD returns from it (kind 2C), an ENDMODULE in it ends the module with code 3 and nothing more is said (dcl/K4P78, equal on G and F, in both MANIFESTs). A record inside a routine (parse state 3) is read the same way: order check with kind 03, then the routine's statement list (`parse_statements`, `in_record`); ENDRECORD returns from it in state 2 or 3, after a statement (state 4) it is MISPLACED STATEMENT and the record goes on; ENDROUTINE ends the list, the ENDRECORD check (`0800C67E` at `080087E2`) reports and returns normally, so the flag and state are put back (trace of dcl/K4P88). EXPECTS cuts the word to 8 characters (`0800C6EE`-`0800C711`: EXPECTS "ENDRECOR"). TYPE reads `name = type { , name = type }` and then `0800C786` kind 2F: any other word gets ILLEGAL SYNTAX and stays to start the next statement (`parse_typedef`; K4P91-K4P93). A declaration that ended with no error ends where its form ends: any word behind it on the line starts the next statement with no message (`module_item_tail`, `decl_done`; K4P94; the ROL02 special case is gone). K4P85, K4P88, K4P91-K4P94 equal on G and F; K4P89 on G (F does not finish). TYPEOF where an operand is wanted (kind 10, operand table to `0800E63B`, `0800E6FE`): put back, the type reader, then the value reader `08009377`/`08008C70` by class; a TYPEOF that found no data element has type 0, its class read (`08008D63`) traps and the compiler's trap handler (`08003A46`) reads again from `08000000`: class 0, MISPLACED STATEMENT with no word (`08008E35`; `parse_typeof_operand`; dcl/K4P96 equal on G and F, in both MANIFESTs; real-compiler-faults.md). A TYPEOF that found its type is refused by name (G: `TYPEOF (n)` alone ILLEGAL SYNTAX "END OF STATEMENT", `TYPEOF (n) (n)` UNABLE TO EVALUATE - the start-value reader). Left, built and kept out of the MANIFESTs: K4P86 (line 9 now equal; line 13 `r1 : x`, a record type where an operand is wanted, class 10 to `08008D85`: G EXPECTS "(" ILLEGAL SYNTAX ":", then ILLEGAL SYNTAX ":" twice; ours one ILLEGAL SYNTAX ":". The record value list `08008E50` is not read; measured 2026-12-12: `r1` alone gives EXPECTS "(" ILLEGAL SYNTAX "END OF STATEMENT", ILLEGAL SYNTAX "END OF STATEMENT" twice, ILLEGAL SYNTAX "," (no comma in the source) and nothing for `r1 5` on the next line; `r1 (5 : x)` EXPECTS ")" ILLEGAL SYNTAX ":", ILLEGAL SYNTAX "X"; `r1 (5) : n` ILLEGAL DATA TYPE "R1"; `r1 (5)` the warning only.); K4P87 (line 9 now equal: a component of the open record used as an operand gets QUALIFIER REQUIRED from `0801097A`/`08010A86` through `080050C9`, which does not end the statement, after the statement's own messages - `qualifiers_said`; not in an equivalence `= a1`, PKR04-PKR11; K4P95 equal on G and F and in both MANIFESTs; line 11 `r1 : x` is the K4P86 line 13 case below); K4P90 (PROGRAM inside a record in a routine: G WARNING ILLEGAL SYNTAX "M2", then MISPLACED STATEMENT "M2"; ours MISPLACED STATEMENT "PROGRAM"; F does not finish). The INISTACK check in a record inside the main program before INISTACK is not measured (the record's list is no main body); (4) the strengths are read: bits 26-29 of the word at +24 of each operator entry (`0800FC90`), equal to `binary_strength` and the prio of the operator words in `predeclare` (all listed there); NOT and ABS behind a store read their operand at that strength (4, 11; dcl/K4P56-K4P61, same on F). Left: bits 20-25 of the same word (the operation code): 30 readers found (`getbf r.0x24,$0x14,$0x6`, first 08005EA2, last 08010B4C; one writer 080074F0), e.g. 0800F262 tests code 2F (":") and 0800F401 code 17 (IN) - what each does is not read; (5) the rows of `docs/measurements/frontend-map-2026-10-15.md` marked MISSING (15) and not read or not settled (7) - counted 2026-10-15, the map not brought up to date since. A found word read as the declared name of an unknown declaration (UNK05) is built for operator words only (`op_overwritten`) | every statement dispatched through the table; `diag_text.order_check_agrees_with_the_parser` and the oracle gates pass |
| K5 | PLANC-100 F against G for the ND-100 target: the 10 groups of `docs/measurements/planc100-f-vs-g-2026-10-18.md` are built, or not copied by decision (ASSERT VIOLATION of KW16, FDCL31, `[1 2]`). Left: (1) inline assembler FASM2 and FASM5, kept but not in the MANIFEST (BUGS.md A1, a `$*` line outside a routine); (2) a statement at the outer level beginning with `-`, a character constant or a real number (BUGS.md A24); (3) the mechanism of the groups not yet read in F's code (`nd100/PLANC-100-F00.PROG`; notes in `planc100-f-start-2026-10-18.md`) | each item built or named in `BUGS.md`, with an F probe |

### Phase C - Messages the same as the real compiler's (in progress)

Exit gate: `TEXT-OPEN` and `tests/tutorial/TEXT-OPEN` empty, or each line a named `BUGS.md` entry.

| # | Todo | Done when |
|---|---|---|
| C7 | B4 last case: `INTEGER POINTER t` on PLANC-100 F (FIB23: `"T"`, then `ILLEGAL DATA TYPE` with no name); read why in PLANC-100 F (the other three and FB22/FB23 built 2026-12-11) | FIB23 in the MANIFEST of `tests/oracle100-fe` and matching, or its cause written in `BUGS.md` B4 |
| C13 | The "doubtful point" rows in `docs/spec/` (section 3 of `declarations.md`, X-01..X-70; section 5 of `expressions-statements.md` and section 6 of `routines-modules-commands.md`, D-01..), one probe each. Counted 2026-12-12, tenth round: 211 rows; 169 settled (row starts **Settled (probe)** or **Settled (QD..)**, probes QD, QE, QR, QF, QG, QH, QJ, QK, QL, QM in `tests/oracle/dcl`, `tests/oracle/exp` and `tests/oracle/pre`; the QK, QL and QM probes also on PLANC-100 F in `tests/oracle100-fe`), 13 partly measured (**Partly measured**), 11 marked **Scan damage** with the evidence (X-31, X-33, X-35, X-39, X-40, X-41, D-06, D-08, D-10, D-12, D-44 of section 6: no probe can settle them; for the owner to decide), 18 not touched: 42 left. The 18: X-06, X-08, X-09, X-20 and section 5's D-01, D-02, D-03, D-10, D-11, D-20, D-21, D-34, D-38, D-50, D-68, D-74, D-81 (most of them scan damage or slips too), and D-30 ($INCLUDE without $EOF: needs a second file, which the oracle scripts do not carry). Open in the partly measured rows: D-46 lifetime over later COMPILE commands (the oracle runs one COMPILE), the PRIORITY clause of D-42 (form only in the UG). Where ours differs: BUGS.md B12 (round 10: QM05, QM31) | no `D-` row left |
| C17 | The real scanners. PLANC-500 G is read and its differences listed (`docs/measurements/lexer-real-2026-10-15.md` section 3: 24 rows, all built or the same except `+$`, which is K2-1; the 20-character `$` word limit cannot be told from no limit by a probe, LEX125-LEX130 match). PLANC-100 F is read too (section 6: the class table at data `1671` is G's, the handlers are G's but for no based numbers, the 150-character line and the fixed 7FH mask, all three already in `lexer.c`; the scanner's error exit `04B6` drops the rest of the line as G; probes tests/oracle100-fe FSC01-FSC11, the six where ours differs are the parser's, `BUGS.md` B14). Left: (2) name and comment the scanner routines and tables of both compilers in Ghidra (asked 2026-10-15, no record that it was done) | F's scanner written, each difference built or named in `BUGS.md`; the Ghidra names in place |

### Phase D - ND-500 back end leftovers (in progress)

Exit gate: nothing refused by name that a real program can reach.

| # | Todo | Done when |
|---|---|---|
| D4 | The inline assembly forms still refused by name (the list in `BUGS.md` A1; what is built: A1, `docs/measurements/inline-asm500-2026-10-21.md`, probes AS* in `tests/oracle/pre`). ND-500: the string words and `BLADDR RLADDR` with a number from -128 to 127 in the written place or a constant elsewhere, a string word with a letter other than BY (long constants built 2026-12-11, ASP71); the F and D registers with a data-element named R; a number outside -32 to 31 as the count of BY F D `LOOP` or the step of D `LOOP` (the other loop numbers built 2026-12-11, ASP72, ASP73); other typed words with an INTEGER2 (only `H MOVE h,n` built, ASP59); the special registers with a record or an array; the 1987 words and `REXT WEXT AREMB AMODB` with an element or a record, and the register places not measured (data-elements, locals, parameters, registers and numbers built 2026-12-11, ASP51, ASP74, ASP75, ASP77, ASP79); `POLY` in the forms not measured (a register in place 6 or 7 or of another letter, a number in place 5, more than eight operands or four data-elements, data-elements other than INTEGER, REAL, REAL8; the measured forms built 2026-12-11, ASP80 to ASP82); blanks inside a word other than the measured ones (ASP32, ASP33, ASP48, ASP49). ND-100: the list of A1. Next step: another group of this list, its bytes read from the real object | the same |
| D9b | An element of a BOOLEAN ARRAY PACKED as a MONITOR_CALL parameter (PKM03: the real compiler traps, `BUGS.md` PD5) | no object to copy; stays refused by name |
| D19 | `nd500-as` C3, C5, C6, C7 in pcc-nd500 (owner may fix himself) | fixed there, our work-rounds removed |

### Phase E - ND-100 back end (in progress)

Exit gate: `e2e_nd100` green with every measured construct built.

| # | Todo | Done when |
|---|---|---|
| E10 | D2 rest, refused by name, not measured (BUGS.md nd100 D2): FOR over a list with a range, a set or a worked-out value in the list, in the main program, in an inner routine, nested or with a handler or a waiting value in its body; a 32-bit READ WRITE argument; a FOR limit or CASE selector worked out once round an inner routine; ERRETURN two levels deep | probes matching |
| E17 | D5, D6 assembler: commit the fixed nd100-as in its repository (no push; installed in /usr/local/bin 2026-12-11). Uncommitted there: `nd100-instr.awk` line 178, `banc` 0177000 - commit 493b63d fixed only the made `instr.h`, and the next `make` wrote 0177200 back (test_instr_bop failed) | committed, 47 of 47 tests |

### Phase F - ndlink (in progress)

Exit gate: `ndlink_oracle`, `ndlink_chat`, `domains_nd500` green; every N entry measured or named.

| # | Todo | Done when |
|---|---|---|
| F7 | Later: common blocks, debug info, routine vectors, the ND-100 BRF reader and `:PROG` writer | - |

### Phase G - Tutorial and documents

| # | Todo | Done when |
|---|---|---|
| G6 | Take the manual text out of the repository (owner 2026-12-04, Q16: real compiler outputs - objects, listings, messages - stay; manual text and scans go out, referred to by name). The tutorial is already on GitHub Pages (2026-12-11: `retrocorelabs.github.io/nd-lang/docs/tutorial/` answers 200, the deploy job of `docs.yml` is green). No scan is tracked (no PDF or picture but the two icons). Round 1 done (2026-12-12): the three rule tables `docs/spec/declarations.md`, `docs/spec/expressions-statements.md`, `docs/spec/routines-modules-commands.md` have no manual example column any more; quoted rule text, the verbatim operator and statement blocks, the scan-damage quotes and the "Was" parts of the D-/X- rows are in our words with the RM/UG line; every row id, probe name, Settled/Partly measured note and link kept; each file says a row is "manual, not measured" unless it names a probe. Round 2 done (2026-12-12): the editor hover data holds no manual text - `vscode-npl/scripts/gen-asm.js` writes for ND-500 the section number, heading and a short operation formula of ND-05.009.4 (the description text is gone from `data/asm/nd500-as-table.json`), for ND-100 the one-line summary, the register-transfer formula, the example code and the manual and page of the nd100-definitions YAML (its longer text is not copied); `npl-help.json`, `mac-commands.json`, `mac-symbols.json` name the manual (ND-60.047.03, ND-60.096.01, ND-06.014.2A) in every source; the help files, `docs/npl/language.md` (its "MAC text the manual shows" column dropped) and `docs/real-compiler-faults.md` were checked against the manuals for runs of 7 equal words and the quotes rewritten; what still matches is code examples, keyword lists and real compiler messages. Round 3 done (2026-12-12, owner decision of that day): every "Form (grammar shape)" cell and "Call form" cell of the three rule tables, the inline forms of `docs/spec/expressions-statements.md` and the forms in the command table of `docs/spec/routines-modules-commands.md` are in our EBNF (the notation and names of section 4 of `docs/spec/expressions-statements.md`); where a settled probe shows the real compiler takes something else, the form is what it takes and the cell says so. The command format lines of `docs/plan-sintran-commands.md` are in the same notation, and `docs/analysis-q2-for-limit.md` gives the two manual sentences in our words with RM 7147, 7149. Left: the ND-100 one-line summaries and the register and skip-condition texts come from the nd100-definitions YAML as they are, not checked against the manuals one by one (a change belongs in nd100-definitions itself); `docs/BUGS.md` not checked | no manual text quoted in a tracked file; each place names the manual and its line |

### Phase H - Editor and tools

| # | Todo | Done when |
|---|---|---|
| H1 | The owner installs the `.vsix` (`vscode-npl/README.md` "Setting up on Windows, step by step") and opens a `.PLNC` file with an error in VS Code: the messages of `planc --lsp` in the Problems panel (`docs/TODO.md` B1) - **owner** | the owner has seen it work in his VS Code |
| H2 | AST step one: comments, brackets and skipped `$IF` text kept in the tree (trivia), error nodes, and a round trip test (source -> tree -> the same source). None of it is built: the tree holds no trivia and no function hands it out (`docs/frontend-design.md` section 4 "As built"); the tools work from the token list and the symbol list | round trip passes on every source |
| H5 | The `planc --lint` rules not yet built (`docs/tools/lint-rules.md` section 2): old rule 55 ACROSS TWO FILES (inside one file it is `L006`; across files `planc --lint` must keep each file's type keys from `planc_symbol_type_key`, as it keeps the exports for `L005`); old rules 16 and 19 wait for the uses and types of a name from the front end, and 19 has no clear definition yet | each rule with a test |
| H6 | User documentation, `docs/tools/editor-plan.md` section 6. Pages in `docs/plugin/` (writing code, reading code, errors and lint rules, what works where) are written and on the docs site; install, build, run, debug, settings and problems stay in `vscode-npl/README.md`. Left: a test that reads the language servers' capability lists and checks them against the table in `docs/plugin/features.md` (section 6 item 9; today the page is kept by hand from `docs/editor-features.md`); the pictures at the places marked `[PICTURE: ...]`, taken by a person - **owner** for those | written |
| H7 | The owner runs `NDL: PLANC: debug on PC (gdb)` in VS Code on Windows and on Linux (`docs/TODO.md` A8, steps in `docs/manual-testing-vscode.md` 4.7) - **owner** | the owner has stopped on a PLANC line in VS Code on the PC |
| H8 | The owner runs F5 on the ND-100 and the ND-500 in VS Code (`docs/TODO.md` A2) - **owner**; the debugger leftovers A3, A6, A7 of `docs/TODO.md` phase 4 | the owner has stepped a program on each machine in VS Code |
| H9 | The owner runs "NDL: PLANC: run on all three (PC, ND-500, ND-100) and compare" on `tests/tutorial/ch02/T0201.PLNC` in VS Code (`docs/TODO.md` B1) - **owner** | a tutorial program prints the same text on the three machines from the editor |

### Phase I - Chat on three machines (on hold: XMSG)

| # | Todo | Done when |
|---|---|---|
| I2 | XMSG under nd500x (513B, 512B) - **on hold by the owner (XMSG hold, 2026-10-12); kept until he lifts it** | - |

### Phase J - Test setup and repository

| # | Todo | Done when |
|---|---|---|
| J3 | The chat scripts: sorted 2026-12-11 (owner: keep the useful ones). Three are now in `tools/chat/` (`monscan.py`, `real-link-chat.sh`, `run500.sh`), each run once; three were already in `tools/oracle/chat100-run/`; twelve are dead (`BUGS.md` J3 has the list). Left: the owner deletes `~/npc-chat/scripts` | the folder gone |
| J6 | Sweep the repository by the two rules at the end of this plan: Markdown outside `docs/` checked 2026-12-11: all eight READMEs stay beside the folder they describe (the rule bars documents from the root only; each is on the docs site by `tools/gen_docs_site.py`, `vscode/README.md` off it as the old extension's package page), the stray folder `C:` in the root (still there 2026-12-11; look before deleting, `docs/TODO.md` F4), dated work notes in `docs/` that a later reader does not need (handoffs, round reports; 2026-12-05: three PLANC handoffs and the old plan archive removed, `handoff-2026-10-13.md` kept because the old briefs in `docs/agent-briefs/` name it and its owner-rules section is not yet checked against the current docs, `comment-audit-2026-10-12.md` kept because `src/be-nd100/emit100.c`, BUGS.md and real-compiler-faults.md cite it), and scratch folders in the WSL home (`docs/repo-hygiene.md`) | every Markdown file has a reader; nothing left over |

## Decisions waiting for the owner

| Q | Question | Blocks |
|---|---|---|
| Q9, Q11 | The image (`docs/image/contents.md` section 6): who starts the swapper after a boot (START-SWAPPER by hand, a start-up job, or other access bits); whether the domains move from SYSTEM to `DOMAIN-USER`. (Q10, `PLANC-100-B-I01:PROG`, is no question any more: measured, the second segment of PLANC-100-I01, same section) | - |
| Q14 | Option name for checked arithmetic (owner 2026-12-11: `$TARGET-MACHINE` is 500 on the PC and in .snx, as today: both lay out data as the ND-500 and act as one) (`docs/ir.md` section 10) | - |
| Q15 | `ndlink`'s own choices (own NRF reader, VERSION B / REVISION 1, LINKLOCK 0, sparse layout; `docs/ndlink/measurements.md` section 1) | - |
| Q19, Q20 | Host monitor-call handlers (`runtime/planc_monx.c`); who starts `ndxmsgd` (`docs/host/ndlibxmsg.md`) | XMSG hold |

Answered: Q8 - check real MAC, then fix (2026-12-11): real MAC writes BANC as 177000B, nd100-as fixed (`docs/measurements/banc-real-mac-2026-12-11.md`); Q12 - inline assembly on the host works like the oracle (2026-10-14); Q1 and Q2 - copy the real compiler (2026-10-13); Q17 - grow the AST (trivia, ranges, error nodes, use lists; owner 2026-10-13), which also settles Q13: the full tree and `planc_root` that `docs/frontend-design.md` promises are built (H2, H3), the page stays; Q3/Q4 - packed data: copy the real compiler on the ND targets, follow the manual on the host and `.snx` (2026-12-04); Q6 - a short link field as the real ND Linker B01 (2026-12-04); Q7 - commit the fixed nd100-as in its repository and install it (2026-12-04); Q16 - real compiler outputs stay, manual text and scans go (2026-12-04, G6); Q-NPL - NPL in this repository, MAC
text first; Q21 - the host prints 300 too (2026-10-14); C16 closed, the owner may fix `nd500-as`; Q18 - VS Code talks to
each emulator's own debugger directly, no adapter of ours (built that way on the ND-100 and then the ND-500, 2026-11-22; the
owner may still change it); radix - numbers in octal by default, decimal and hex selectable (owner, 2026-11-23).

## Rules for this repository

- DOCUMENTS LIVE IN `docs/` (owner, 2026-10-14), never in the root folder. The root holds only what
  tools and GitHub expect there: `README.md`, `CMakeLists.txt`, the build scripts, the licence. This
  plan and `BUGS.md` moved to `docs/` that day.
- CLEAN UP WHEN A PIECE OF WORK IS DONE (owner, 2026-10-14): temp files, scratch scripts, notes and
  Markdown files made along the way are deleted, not kept. What a later reader needs goes into the one
  document it belongs in (`docs/`, `docs/BUGS.md`, this plan); everything else goes. Before a commit:
  `git status` shows nothing untracked but the work itself.
- No machine-specific paths in any file. Sibling repositories are named, not located.
- A failing test names a real defect or goes into `BUGS.md`. No tolerated-failure counts.
- COPY THE REAL COMPILER (owner, 2026-10-13): proved by a probe on it; the difference with the manual written down; a
  unit case for ours and the probe's real object and output for the oracle. Not sure: refused by name with a `BUGS.md`
  entry. Every oddity of the real compiler goes into `docs/real-compiler-faults.md`.
- One todo at a time (rules in `docs/task-queue.md`).
