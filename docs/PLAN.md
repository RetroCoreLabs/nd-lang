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
| B3 | REAL8 on the ND-100, what is still refused by name (BUGS.md nd100 D46; built: `docs/measurements/real8-nd100-2026-11-29.md`, the last INPUT forms R8N40-R8N45 in section 13): INPUT into a REAL8 element whose index is not a constant or a 16-bit INTEGER of the module, or into a REAL8 component of a record that is not a data-element of the module (`input_real8_place_ok`, message "INPUT on the ND-100 into this kind of REAL8"); the neighbours of the built forms no probe held | each of those built, or measured and kept in BUGS.md B3 with the evidence |
| B4 | REAL on the host, what is left (BUGS.md H21; the REAL and the REAL8 arithmetic, conversions and OUTPUT are built and tested): `r ** n` where the result needs rounding, and `**` on a REAL8 (the cases the manual settles are built; neither manual gives the algorithm, PLANC-500 G is one `AXI` instruction known only through nd500x: H21 item 2); INPUT of a REAL cut to the `d` of `Fw.d` as the manual's examples show (`#INRE` does not cut; not measured, H21 item 3); a REAL8 read from a D register copy (no probe reaches it, H21 item 1); RD66 (H21 top: the host lays no text descriptors) | T1704 passes on the host |
| B6 | REAL on the ND-100, what is left (BUGS.md nd100 D45; `docs/measurements/real-nd100-2026-10-19.md`, `docs/measurements/real-nd100-fold-2026-10-21.md` sections 6 and 7): for a REAL array of two dimensions as a parameter: an index other than a constant 0 to 3 or a 16-bit INTEGER of the module, MININDEX / MAXINDEX, a local, imported or passed-on array as the argument; a constant-index element beside a worked-out one in two different arrays or with two dimensions; `**` in a relation beside anything but a data-element, or two `**`; an operation with a `**` operation as its right operand and anything but a data-element on the left; OUTPUT of a `**` whose base is not a data-element or whose exponent is not a constant; `**` of a literal with an exponent that is 0, a local or worked out; the fold of literals beyond the exponent range. `++` and `--` stay refused (a fault of PLANC-100 F, `real-compiler-faults.md` 1.46) | a probe for each of these equals the real object |

### Phase K - The front end on the real compiler's mechanism (owner 2026-10-15: map, then port)

Why: the ND-500 back end was read from the real compiler's code (`src/be-nd500/regs.inc`, 160
addresses); the front end was, until 2026-10-15, fitted to probe output. Decided: first a map,
then `src/fe` rebuilt part by part on the real mechanism.

Exit gate: every part of `src/fe` stands for a named routine of the real compiler, read at its
address; the 681 message probes and the byte tests still pass.

| # | Todo | Done when |
|---|---|---|
| K2 | Two scanner cases of PLANC-500 G, both in `BUGS.md`: (1) `+$` is one token in the real compiler; ours ends the run at the `$` because a macro body is recorded from tokens - needs the macro body read in a mode of its own as the real compiler does (flag `08008F6C`), BUGS.md K2-1, probe LEX77, the one line of `tests/oracle/TEXT-OPEN`; (2) C11: two `%%`/`&&` in a row (LEX106) and `1 =: assertfalsex` (LEX114, FLEX101), probes kept, not in the MANIFEST | LEX77 out of TEXT-OPEN and matching; LEX106 and LEX114 in the MANIFEST and matching |
| K3 | The statement level: five branches the parser still picks by the word it sees instead of by the real order check (`src/fe/order.c`; the check runs beside the parser and agrees about MISPLACED STATEMENT on all 2300 programs of the `tests/oracle` and `tests/tutorial` MANIFESTs (planc_unit_tests 2026-12-11), `tests/oracle/ORDER-OPEN` names none, test `diag_text.order_check_agrees_with_the_parser`): the ENDROUTINE end of a routine, the declaration kinds ("" and "BYTES"), a LABEL, the module-level catch-all, and WHILE outside a loop inside a routine (built only before the module, CSX27, `misplaced_construct`; a list inside a construct does not run the check, so read where `08009D1F` refuses it there). They move with K4: once the parser dispatches on the statement table, the branch is the check's verdict | the five branches go through the order check; the probes and byte tests pass |
| K4 | Dispatch on the real statement table and symbol kinds. Built: the table of module level and routine body (`src/fe/stmt.c`, `fe_statement_route`), but the parser asks it in three places only (the order shadow, `stray_closer`, a ":" that starts a module statement); every other statement is still picked by its first word. Left: (1) the parser asks the table and the symbol kind of the first word for every statement; (2) the table of the lists inside IF, CASE, FOR, DO, ON (`080094E4`; which kinds end the list is not read completely); (3) `shadow_kind` (parse.c) gives the real kind for punctuation 2F-35, `@`, RECORD, POINTER, ARRAY, SET, RANGE, PRECISION, READ, ALIAS, REVERSE and the error names only, every other word falls in kind 05; (4) operator priorities and codes from the real symbol table; (5) the rows of `docs/measurements/frontend-map-2026-10-15.md` marked MISSING (15) and not read or not settled (7) - counted 2026-10-15, the map not brought up to date since. A found word read as the declared name of an unknown declaration (UNK05) is built for operator words only (`op_overwritten`) | every statement dispatched through the table; `diag_text.order_check_agrees_with_the_parser` and the oracle gates pass |
| K5 | PLANC-100 F against G for the ND-100 target: of the 10 groups in `docs/measurements/planc100-f-vs-g-2026-10-18.md`, built are CASE/INCASE, USING, types and operators, after ILLEGAL CHARACTER (FSZ01-FSZ08 and FLEX82 in `tests/oracle100-fe/MANIFEST`), number and line limits, commands, STD07/STD11 (no `*ELSTR` warning on F), and MS01, PKD02 of "Other". Left: (1) `ADDR name(` - 8 programs (ADP01, ADP02, ADP04, ADP09-ADP11, ADP13, DCL50), no F probe yet; (2) inline assembler FASM2 and FASM5, kept but not in the MANIFEST (BUGS.md A1, a `$*` line outside a routine); (3) "Other" where only where the compiler stops differs: DCL05, DCL06, DCL31, DCL58, RS03, TYN09, CSX06 - no F probe yet; (4) the mechanism of each group read in Ghidra (`/PLANC-100-F00.PROG`; notes in `planc100-f-start-2026-10-18.md`) | each group built or named in `BUGS.md`, with an F probe |

### Phase C - Messages the same as the real compiler's (in progress)

Exit gate: `TEXT-OPEN` and `tests/tutorial/TEXT-OPEN` empty, or each line a named `BUGS.md` entry.

| # | Todo | Done when |
|---|---|---|
| C7 | B4 last case: `INTEGER POINTER t` on PLANC-100 F (FIB23: `"T"`, then `ILLEGAL DATA TYPE` with no name); read why in PLANC-100 F (the other three and FB22/FB23 built 2026-12-11) | FIB23 in the MANIFEST of `tests/oracle100-fe` and matching, or its cause written in `BUGS.md` B4 |
| C13 | The "doubtful point" rows in `docs/spec/` (section 3 of `declarations.md`, X-01..X-70; section 5 of `expressions-statements.md` and section 6 of `routines-modules-commands.md`, D-01..), one probe each. Counted 2026-12-11, fifth round: 211 rows; 146 settled (row starts **Settled (probe)**, probes QD, QE, QR, QF, QG, QH, QJ in `tests/oracle/dcl`, `tests/oracle/exp` and `tests/oracle/pre`), 15 partly measured (**Partly measured**), 50 not touched: 65 left. Where ours differs: BUGS.md B12. Rows that are only scan damage or a slip in the manual's text (for example X-39, X-40, D-10) cannot be settled by a probe; that is for the owner to decide | no `D-` row left |
| C17 | The real scanners. PLANC-500 G is read and its differences listed (`docs/measurements/lexer-real-2026-10-15.md` section 3: 24 rows, all built or the same except `+$`, which is K2-1; the 20-character `$` word limit cannot be told from no limit by a probe, LEX125-LEX130 match). Left: (1) PLANC-100 F's scanner - the per-character table behind pool word 537 (token reader `ram:04c9`) and the end-of-statement flag are not read (`planc100-f-start-2026-10-18.md`); write it with addresses and list where `lexer.c` differs for `--target 100`; (2) name and comment the scanner routines and tables of both compilers in Ghidra (asked 2026-10-15, no record that it was done) | F's scanner written, each difference built or named in `BUGS.md`; the Ghidra names in place |
| C16 | The message table `src/fe/messages.c` (77 codes, up to PLANC078; the F text `EXPONENT IS TOO LARGE` in `f_forms`) - what is left: (1) 13 calls in the front end still pass a literal text (parse.c 12: lines with `ILLEGAL DATA TYPE`, `"*ELSTR"`, `"GO"`, `ILLEGAL SYNTAX ","`/`")"`, `ILLEGAL OPERAND FOR STORE OPERATOR ""`, `MUST BE A RECORD OR RECORD POINTER "INTEGER"`, `REQUIRE ELSE ...`; types.inc 1); (2) 32 `snprintf` sites in parse.c put a name into the table's head by hand - make the table carry the form with the name; (3) the language server (`src/lsp`) and the docs do not read the table (no use of `planc_message_*` there, no doc names a PLANC code); (4) the LIMIT comment at the top of messages.c still says no message is built from the table | no message text left outside the table; `src/lsp` and the docs read it |

### Phase D - ND-500 back end leftovers (in progress)

Exit gate: nothing refused by name that a real program can reach.

| # | Todo | Done when |
|---|---|---|
| D4 | The inline assembly forms still refused by name (the list in `BUGS.md` A1; what is built: A1, `docs/measurements/inline-asm500-2026-10-21.md`, probes AS* in `tests/oracle/pre`). ND-500: a number outside -128 to 127 in the place the string words `SMVTR SMVTU SCOTR SCOPT SSCAN SSPAN` and `BLADDR RLADDR` write to (measured 2026-12-11, probe `tests/oracle/pre/ASP71`, real NRF/LIST in `tests/bytes/golden`: three bytes, five beyond 16 bits; not built because nd500-as refuses a constant there, `Operand 3 - invalid type` / `Operand 1 - invalid type`; pcc-nd500 commit `40aba44` (2026-11-30, not pushed, not installed in `/usr/local/bin`) takes a constant in a written place with a warning); the F and D registers with a data-element named R; the loops with a number as the count of LOOP, or numbers beyond -32 to 31 other than the measured 100; other typed words with an INTEGER2 (only `H MOVE h,n` built, ASP59); the special registers with a record or an array; the words nd500-as does not know: `WHOLE PLCCN NCPLC` with the three operands PLANC-500 G writes, `MHOLE` (FE 9F), `SSMOV` (FE 77) (the real ND-500 Assembler 2.15 does not know them either, `docs/measurements/asm500-unknown-words-2026-12-05.md`, so their bytes come from PLANC-500 G's object only); blanks inside a word other than the measured ones (ASP32, ASP33, ASP48, ASP49). ND-100: the list of A1. Next step: the long constants of ASP71 (at most 25 to a probe: nd500-as stops after 30 warnings), and give `jumps_forms.inc` their lengths | the same |
| D9b | An element of a BOOLEAN ARRAY PACKED as a MONITOR_CALL parameter (PKM03: the real compiler traps, `BUGS.md` PD5) | no object to copy; stays refused by name |
| D8 | Rows of bits on the ND-100, what is still refused by name (the rest is built, `docs/measurements/bit-rows-2026-12-10.md` sections 4 and 5): BYTES with an unused byte in front over a row (PKQA `wh(1:2)`, measured); BYTES over a packed record (PKQ6, PKQ7, measured); a row in a record with lowest index below 0 or above 31 | each measured on PLANC-100 F and built, or refused by name; BYTES longer than the row (PKU11 `wm`) stays refused |
| D19 | `nd500-as` C3, C5, C6, C7 in pcc-nd500 (owner may fix himself) | fixed there, our work-rounds removed |

### Phase E - ND-100 back end (in progress)

Exit gate: `e2e_nd100` green with every measured construct built.

| # | Todo | Done when |
|---|---|---|
| E10 | D2 rest, refused by name (BUGS.md nd100 D2): MONITOR_CALL inside an inner routine (EZ5: the real object needs `5MON_P`, missing from the PLANC-1BANK library on the oracle pack - find a library that has it), a FOR over a list in a routine with an inner routine (EZ7 measured; waits for FOR over a list on the ND-100) | probes matching |
| E17 | A21 packing on the ND-100: an enumeration ARRAY PACKED (code not measured); D5, D6 assembler: commit the fixed nd100-as in its repository (no push) and install it in /usr/local/bin (owner 2026-12-04) | built, probes equal |

### Phase F - ndlink (in progress)

Exit gate: `ndlink_oracle`, `ndlink_chat`, `domains_nd500` green; every N entry measured or named.

| # | Todo | Done when |
|---|---|---|
| F7 | Later: common blocks, debug info, routine vectors, the ND-100 BRF reader and `:PROG` writer | - |

### Phase G - Tutorial and documents

| # | Todo | Done when |
|---|---|---|
| G6 | Take the manual text out of the repository (owner 2026-12-04, Q16: real compiler outputs - objects, listings, messages - stay; manual text and scans go out, referred to by name). The tutorial is already on GitHub Pages (2026-12-11: `retrocorelabs.github.io/nd-lang/docs/tutorial/` answers 200, the deploy job of `docs.yml` is green). No scan is tracked (no PDF or picture but the two icons). Found so far: the three rule tables `docs/spec/declarations.md`, `docs/spec/expressions-statements.md`, `docs/spec/routines-modules-commands.md` (2118 lines, published as "The language"): their "Exact syntax" and "Example" columns quote the manual as printed. Not yet searched: the other tracked pages | no manual text quoted in a tracked file; each place names the manual and its line |

### Phase H - Editor and tools

| # | Todo | Done when |
|---|---|---|
| H1 | The owner installs the `.vsix` (`vscode-npl/README.md` "Setting up on Windows, step by step") and opens a `.PLNC` file with an error in VS Code: the messages of `planc --lsp` in the Problems panel (`docs/TODO.md` B1) - **owner** | the owner has seen it work in his VS Code |
| H2 | AST step one: comments, brackets and skipped `$IF` text kept in the tree (trivia), error nodes, and a round trip test (source -> tree -> the same source). None of it is built: the tree holds no trivia and no function hands it out (`docs/frontend-design.md` section 4 "As built"); the tools work from the token list and the symbol list | round trip passes on every source |
| H3 | `planc_root` (the tree walk of `docs/frontend-design.md` section 7, not in `src/fe/planc.h`), the tree of a broken file, and a test that feeds the parser broken and cut-short sources (today only the lexer gets random bytes, `lexer.never_crashes_on_any_bytes`, and the language server random JSON) | broken files give a tree, no crash |
| H4 | PLANC formatting in `planc --lsp` (answers MethodNotFound today, `src/lsp/server.c` header); completion inside `USING` and behind a record and "." | one test each |
| H5 | The `planc --lint` rules not yet built (`docs/tools/lint-rules.md` section 2): old rule 55, an `IMPORT` that differs from the exporting declaration (measured true; the front end gives `type_text` as source text only, so a type comparison is missing); old rules 16 and 19 wait for the uses and types of a name from the front end, and 19 has no clear definition yet | each rule with a test |
| H6 | User documentation, one page per task, as `docs/tools/editor-plan.md` section 6 lists it. The folder `docs/plugin/` does not exist; `vscode-npl/README.md` already covers install, commands, settings, debugging, crash dumps and problems. Missing: writing code and reading code (completion, signature help, outline, hover, references, rename), errors and lint rules (how to turn one off), the feature table checked by a test; screenshots taken by a person - **owner** for those | written |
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
| J3 | Move the chat measurement scripts into `tools/` - **waits on the owner** (which to keep, `BUGS.md` J3). Checked 2026-12-11: the 18 scripts are still in the WSL scratch folder `~/npc-chat/scripts`, none in `tools/` | the kept ones in `tools/`, the folder gone |
| J6 | Sweep the repository by the two rules at the end of this plan: Markdown outside `docs/` (listed 2026-12-11: `tests/corpus/README.md`, `tests/corpus/ndchat/README.md`, `tools/image/README.md`, `tools/image/nd500-c-include/README.md`, `tools/oracle/README.md`, `tools/oracle/README-ND100.md`, `tools/planc-check/README.md`, `vscode/README.md` - each kept beside its tool or moved to `docs/`; `vscode-npl/README.md` and `CHANGELOG.md` are placed on the docs site), the stray folder `C:` in the root (still there 2026-12-11; look before deleting, `docs/TODO.md` F4), dated work notes in `docs/` that a later reader does not need (handoffs, round reports; 2026-12-05: three PLANC handoffs and the old plan archive removed, `handoff-2026-10-13.md` kept because the old briefs in `docs/agent-briefs/` name it and its owner-rules section is not yet checked against the current docs, `comment-audit-2026-10-12.md` kept because `src/be-nd100/emit100.c`, BUGS.md and real-compiler-faults.md cite it), and scratch folders in the WSL home (`docs/repo-hygiene.md`) | every Markdown file has a reader; nothing left over |

## Decisions waiting for the owner

| Q | Question | Blocks |
|---|---|---|
| Q8 | nd100-as writes `banc` as 177200B, the word of `band`; the manual says 177000B (pages 240, 246). Fix it in nd100-as or leave it (`docs/be-nd100/nd100-as-changes.md`; our back end does not write `banc`) | - |
| Q9, Q11 | The image (`docs/image/contents.md` section 6): who starts the swapper after a boot (START-SWAPPER by hand, a start-up job, or other access bits); whether the domains move from SYSTEM to `DOMAIN-USER`. (Q10, `PLANC-100-B-I01:PROG`, is no question any more: measured, the second segment of PLANC-100-I01, same section) | - |
| J3 | Which of the 18 chat measurement scripts in `~/npc-chat/scripts` are kept in `tools/` (`BUGS.md` J3) | J3 |
| Q14 | Host value of `$TARGET-MACHINE`; option name for checked arithmetic (`docs/ir.md` section 10) | - |
| Q15 | `ndlink`'s own choices (own NRF reader, VERSION B / REVISION 1, LINKLOCK 0, sparse layout; `docs/ndlink/measurements.md` section 1) | - |
| Q19, Q20 | Host monitor-call handlers (`runtime/planc_monx.c`); who starts `ndxmsgd` (`docs/host/ndlibxmsg.md`) | XMSG hold |

Answered: Q12 - inline assembly on the host works like the oracle (2026-10-14); Q1 and Q2 - copy the real compiler (2026-10-13); Q17 - grow the AST (trivia, ranges, error nodes, use lists; owner 2026-10-13), which also settles Q13: the full tree and `planc_root` that `docs/frontend-design.md` promises are built (H2, H3), the page stays; Q3/Q4 - packed data: copy the real compiler on the ND targets, follow the manual on the host and `.snx` (2026-12-04); Q6 - a short link field as the real ND Linker B01 (2026-12-04); Q7 - commit the fixed nd100-as in its repository and install it (2026-12-04); Q16 - real compiler outputs stay, manual text and scans go (2026-12-04, G6); Q-NPL - NPL in this repository, MAC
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
