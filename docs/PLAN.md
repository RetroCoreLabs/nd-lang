# nd-lang - plan

**Next:** phase K. K3 and K4 are closed except LEX77 (needs the macro port, BUGS.md K2-1), T1212 (the real compiler traps). K5: the PLANC-100 F groups that are not built (`docs/measurements/planc100-f-vs-g-2026-10-18.md`): what follows a scanner error when the next line starts with IF or FOR (FSZ04, FSX05, FSX06, FSY06; the other cases are built, BUGS.md K5-1), where F's order check is. The C16 message table is done. Round two of the C standard cleanup (one declaration per line, fixed-width types, no system()) is with four agents. Phase C's other message work waits for K (owner 2026-10-15). B5 (DCL06) waits on a run of the real compiler on a CPU that is not nd500x's. B3 (REAL): literals, start values, REAL8, REAL PRECISION, the directive, mixes, the fold, components, STANDARD routines and pointers are built (fifth slice); what is left is in the B3 row.

This file holds outstanding work only. A finished todo is deleted, never ticked; its facts go into `docs/`. Defects are
in `BUGS.md` by number. Older plans are in `docs/plan-archive-2026-10-13.md`.

**HOLD (owner, 2026-10-12): no XMSG development** (`ndlibxmsg`, `ndxmsgd`, the XMP routines, Q19, Q20) until the owner
says he is involved.

## Goal

A new PLANC compiler in C: one front end for compiler, linter and language server; back ends for the ND-500, the ND-100
and the host (C with `libplanc` on ndmonlib); the linker `ndlink`. The real compilers and linkers under nd500x and nd100x
are the oracles. Our `:DOM` and `:PROG` are the real chain's, byte for byte. End goal: the chat client and server
(NDInsight, `SINTRAN/XMSG/SINTRAN-CHAT`) compiled by ours run on the host, the emulated ND-5000 and a real ND-5000.

## Where it stands (measured 2026-10-20, Debug build; 27 of 27 ctest groups on tree `1233ff1c` (`tools/run-gates.sh`, without `e2e_nd100`); `e2e_nd100` 538 of 538 measured 2026-10-21 on an nd100x with the 32-place right shift fix, which is NOT committed in nd100x (BUGS.md D45); the nine REAL `.out` files hold only on that nd100x)

| Gate | Result |
|---|---|
| `planc_unit_tests` | 215 of 215 (measured 2026-10-20) |
| `bytes_nd500` (ND-500 object = the real one) | 819 of 824 probes (measured 2026-10-21 after the inline assembly round two, 658 of 663 before); 5 open (NH01, NH02, NH04, NH06, BUGS.md PD6; SQ25, BUGS.md A3) |
| `domains_nd500` (whole `:DOM` = the real one) | 828 equal (measured 2026-10-21 after the inline assembly round two, 667 before); 1 refused by name (PKA01; BUGS.md A2) |
| `domains_nd500_via_nrf` (the same, each object written as NRF by `ndlink --emit-nrf` and loaded as NRF) | 828 equal (measured 2026-10-21 after the inline assembly round two, 667 before); 1 refused by name (PKA01) |
| `realnrf_nd500` (the REAL ND Linker B01 links the NRF that `ndlink --emit-nrf` wrote from our object; the domain compared with `tests/ndlink/whole`) | 203 of 203 (measured 2026-10-20) |
| `emitnrf_bytes_nd500` (the NRF of `ndlink --emit-nrf` = the real compiler's NRF, byte for byte) | 203 of 203 (measured 2026-10-20) |
| `e2e_nd500` (runs on nd500x, prints what the real build prints) | 710 of 710 (measured 2026-10-21 after the inline assembly round two, 549 before) |
| `tutorial_nd500` | 163 of 212; 2 open by name (`tests/tutorial/OPEN`: T1905, T1907, nd500x differs from SINTRAN III, BUGS.md B10), 47 have no output to compare (measured 2026-10-20) |
| `e2e_host` (runs natively) | 284 of 284 (measured 2026-10-20 after the host file routines, 275 before; 15 REAL probes among them) |
| `tutorial_host` (the tutorial, natively) | 149 of 212 (145 before the host file routines); 16 open by name (`tests/tutorial/HOST-OPEN`, BUGS.md H15, H21, B3, B10 and others), 47 have no output to compare (measured 2026-10-20) |
| `ndlink_oracle` | 215 + 1 + 574 links (measured 2026-10-20), the real domain every byte; 3 sintran links equal but for the LINKLOCK |
| `e2e_nd100` | 538 of 538 probes (measured 2026-10-20 after the C14/C15 work, 535 before) match the real object and program file, 322 of 322 designed (measured 2026-10-20 after the ND-100 REAL second slice, 518 before; and 2026-10-19 after the ND-100 REAL first slice, 501 before; and 2026-10-19 after record arrays behind addresses, 489 before; and after E12, E13 and the D20 rest, 384 before; 2026-10-19 after arrays and BYTES inside a record, 375 before; 2026-10-18 after arrays of records, 365 before; and after the NOT, SHIFT, ABS, `**`, AND/OR/XOR, WRITE-element, BYTES-store and 32-bit FOR work; 293 before), 322 of 322 designed probes have the real object; 3 written differences (D12, D25, D26). Run with `tools/run-gates.sh --nd100`, 34 minutes more than the rest (2022 s measured) (it was 14 before that work added 72 probes that are loaded and run, and about 250 that are compared as objects only) |
| Message texts word for word (G) | 1614 match, 1 open (LEX77); tutorial: 46 match, 1 open; PLANC-100 F: 506 match (measured 2026-10-21 after the inline assembly round two, 1365 before) |

## Phases and todos

Every todo is one action. "Done when" is how it is checked. Each phase has an exit gate.

### Phase A - The host prints what the real ND-500 prints (in progress)

Exit gate: `tutorial_host` green; BE08, RM07, PT01, PL01, FL04, CS08 on the `e2e_host` list and passing.

| # | Todo | Done when |
|---|---|---|
| A14 | H1: settle the 7 refused monitor calls (22B 24B 122B 162B 214B 313B 327B) on SINTRAN III under nd100x (lane 2) | each one built or written as a fault of ndmonlib |
| A15 | A15: a test that makes each of those 7 calls | test in `host_unit_monlib` |
| A17 | Fill the missing handlers in the order of `docs/host/monitor-calls-used.md`, each checked on SINTRAN III under nd100x (lane 2) | list empty |
| A18 | Inline assembly on the host works like the oracle (owner, Q12, 2026-10-14): the host carries out every `$*` form the ND-500 back end builds on its copies of the registers (`rg[]`, `docs/host/register-memory-on-host.md`), so the program prints what the real one prints | ASM1, ASM3 and T1605 pass on the host |
| A22 | T1406: read on the ND-500 what lies in the frame word behind the operands; copy it or name it (H15) | T1406 off `HOST-OPEN` or a measured entry |

### Phase B - Lane 2 (SINTRAN III on nd100x with its ND-5000): what it showed; REAL numbers, B3 (next)

Exit gate: `ch16/T1601` passes on the ND-500 and the host; REAL refused nowhere.

| # | Todo | Done when |
|---|---|---|
| B2a | Probe EOF01 (`docs/measurements/end-of-input-2026-10-14.md`) into the gates: `e2e_nd500` and `e2e_host` need a data file in the SINTRAN root of the run | EOF01 in both gates |
| B5 | H18 rest: the compiler's trap on DCL06 (not the nd500x CONV fault: DCL06.diag is the same under the fixed nd500x) | explained |
| B3 | REAL on the ND-500, what is left after the fifth slice (`docs/measurements/real8-2026-10-19.md`; built: REAL, REAL8, `REAL PRECISION (constant)`, `$REAL-PRECISION n`, a REAL beside a REAL8 in parameters, in-value, RETURN, stores and WRITE arguments, the fold of REAL literals, `:=:` with the left value in no register, record components, STANDARD routines, routine pointers, a routine inside a routine): `REAL PRECISION (variable)` and `REAL PRECISION (1.5)` (the real compiler answers with a cascade of 7 messages, RD51: message work, BUGS.md B2); the messages COMMAND NOT PERMITTED WITHIN MODULES for `$REAL-PRECISION` inside a module (RD58, RD60) and ILLEGAL DATA TYPE for an in-value on a STANDARD routine (RS32, RS34); an 8-byte REAL8 constant as a parameter of a STANDARD routine (RS33: the instruction is written as bytes before its temporary has an offset); the cross-type forms that are refused by name (the value of a CALL, an element of a parameter array, a component of a packed record); REAL8 on the host back end and on the ND-100; the output 0.000 of RX06 and RX08 under nd500x (cause not known) | each of those built, or measured and kept in BUGS.md B3 with the evidence |
| B4 | REAL on the host, what is left (BUGS.md H21; arithmetic, conversions, parameters, arrays and OUTPUT in F, E, D are built and tested): INPUT of a REAL (port `#INRE`, U 0542 and 07A6 of probe RX03's domain), `r ** n` (the AXI algorithm is not in the manual), REAL8 and `REAL PRECISION` (refused on the host: `REAL8 on the host back end`; the runtime has the D arithmetic in `runtime/planc_real.c`, the C emitter does not use it for REAL8 yet; BUGS.md H21) | T1705 passes on the host; T1601, T1702, T1704, T1708 pass on the host |
| B6 | REAL on the ND-100, what is left after the second slice (BUGS.md nd100 D45; `docs/measurements/real-nd100-2026-10-19.md`): arithmetic on two literals and OUTPUT of a literal (RM06, RM07: the wide form of the compiler is not derivable yet), `**` inside an expression (RP06), `++` and `--` (a fault of PLANC-100 F, `real-compiler-faults.md` 1.46, refused), INPUT of a REAL (RP03 holds the form; INPUT is not built on the ND-100 at all), REAL8 and `REAL PRECISION` (RP04 compiles; 5DADD), a REAL array as a parameter, in a routine, with two dimensions, and the element shapes RQ01 and RQ02 do not hold; the wrong text of OUTPUT for 1.0, 2.0, 7.0 and 22/7 is a fault of nd100x (a shift of 32 places; BUGS.md nd100 D45, `docs/measurements/real-nd100-d45-output-2026-10-20.md`): when nd100x is fixed, make the `.out` of RF05 RF08 RF0C RF0D RH01 RH04 RK01 RM06 RN04 again | RK01, RK02, RM06, RM07 equal the real object |

### Phase K - The front end on the real compiler's mechanism (owner 2026-10-15: map, then port)

Why: the ND-500 back end was read from the real compiler's code (`src/be-nd500/regs.inc`, 160
addresses); the front end was, until 2026-10-15, fitted to probe output. Decided: first a map,
then `src/fe` rebuilt part by part on the real mechanism.

Exit gate: every part of `src/fe` stands for a named routine of the real compiler, read at its
address; the 681 message probes and the byte tests still pass.

| # | Todo | Done when |
|---|---|---|
| K1 | (done 2026-10-15 in `docs/measurements/frontend-map-2026-10-15.md`: 4 routines read, 64 fitted to probes, 15 missing, 7 not settled; what is left is what the map names "not covered") The map: every routine of the PLANC-500 G front end (scanner, statement table and order check `08004C5A`, error catchers, declarations `080063D4`, expressions `0800D33C`/`0800F143`/`0800F451`, symbol table and its kinds, messages `080035A8`/`0800500A`/`080050C9`) with its address and what it does, and beside it the `src/fe` code that stands for it, marked "read from the binary" or "fitted to probes" | `docs/measurements/frontend-map-2026-10-15.md` covers the whole front end; its size is known |
| K2 | The scanner leftovers (the rest is built, 2026-10-15, `docs/measurements/lexer-real-2026-10-15.md`): `$` going on with a run of operator characters needs the macro port (K2-1); the 20-character limit of a `$` command word; the length of a line joined with `&`; PLANC-100 F's scanner (K5) | each built or in `BUGS.md` |
| K3 | The statement level on the real compiler's parse states and catchers. Done: the order check as a function (`src/fe/order.c`, spec `docs/measurements/order-check-2026-10-15.md`); step (a), the check run beside the parser at every module-level and body statement (`planc --order-shadow`, test `diag_text.order_check_agrees_with_the_parser`): all programs agree about MISPLACED STATEMENT, none is named in `tests/oracle/ORDER-OPEN` any more (MAC01 and T1505 agree since a ":" that starts a statement takes the statement table's ILLEGAL SYNTAX); the stray closing words of a body are ILLEGAL SYNTAX at state 4 as in the real compiler (T0610 matches). Done in (b): the stray closing word of a body, IMPORT/EXPORT after data, a statement outside a module, MODULE or PROGRAM in a body. Also done: `given_up` (a routine left by an error is the check's state 3 or 4 before the token; the end of the source gives the message only for a $EXIT or an included file that ends, probes EOF01-EOF04). Done too: IMPORT in a routine body. Left, all inside branches the parser has already picked by the word it sees (the check agrees with every one on 917 programs, so they give the same messages): the ENDROUTINE end of a routine, the declaration kinds ("" and "BYTES"), WHILE outside a loop (not the check: a list inside a construct does not run it; read where the real compiler refuses it), a LABEL, the module-level catch-all. These go with K4, which replaces the dispatch by the real statement table (symbol kinds) - after that the branch IS the check's verdict. `eos_back` (the symbol the real catcher puts back) and `escape` (the error code the real catcher passes outwards) are the real mechanism and stay | the probes and byte tests pass; the remaining branches move with K4 |
| K4 | Port declarations and expressions (symbol kinds, operator priorities and codes from the real symbol table). Done: the statement table of module level and routine body as a function (`src/fe/stmt.c`, test `stmt.the_table_of_kinds`); not built: the table of the lists inside IF, CASE, FOR, DO, ON (`080094E4`; which kinds end the list is not read completely). Beside the parser (`planc --order-shadow`, the same test `diag_text.order_check_agrees_with_the_parser`): every statement whose first word the table sends to ILLEGAL SYNTAX gets that message from the parser, on all 921 programs; the other way round cannot be told this way (an expression gives ILLEGAL SYNTAX at its first word too). The classification of words into symbol kinds (`shadow_kind`) was made finer for it: punctuation 2F-35, `@`, RECORD, POINTER, ARRAY, SET, RANGE, PRECISION, READ, ALIAS, REVERSE and the error names; the rest still falls in kind 05. Done too (spec `docs/measurements/unknown-name-2026-10-15.md`, probes NPD01, UNK01-UNK05): a name that is not declared at parse state 3 of a body is the type of an unknown declaration (the name becomes a type entry, the word behind it a data element of the error type); used as an operand later it is NOT PREVIOUSLY DECLARED / ILLEGAL DATA TYPE; a type name at state 3 always goes to the declaration. Open: a FOUND word behind an unknown type gets its entry overwritten (UNK05), and the rest of TEXT-OPEN. Next: the parser asks the table and the symbol kind of the first word instead of the word itself | the same |
| K5 | PLANC-100 F (Ghidra, `/PLANC-100-F00.PROG`): where F differs from G, for the ND-100 target. Done 2026-10-18: the same 563 programs through both real compilers, 483 equal, 80 differ, grouped in `docs/measurements/planc100-f-vs-g-2026-10-18.md`; Ghidra notes in `docs/measurements/planc100-f-start-2026-10-18.md` (raiser `ram:2025`, block routine `ram:33f1`). Left: the mechanism of each group, read in Ghidra, and a probe folder for F per group | differences written; each built or named |

### Phase C - Messages the same as the real compiler's (in progress)

Exit gate: `TEXT-OPEN` and `tests/tutorial/TEXT-OPEN` empty, or each line a named `BUGS.md` entry.

| # | Todo | Done when |
|---|---|---|
| C2 | B2: follow-on messages after an error. Every message of the real compiler raises the error the catchers of `docs/measurements/recovery-2026-10-15.md` take (built for malformed tokens in `src/fe/parse.c`); give the other messages the same path, one probe per case | the 28 B2 probes match |
| C6 | The 13 tutorial message differences | `tests/tutorial/TEXT-OPEN` empty |
| C7 | B4 rest: the messages after `ILLEGAL SYNTAX ":"` for `INTEGER ARRAY : t` and `INTEGER POINTER : t` in an inner block (probes FIB13, FIB15 to FIB23, FIB26 to FIB31 hold the real ones; FIB24 and FIB25 match) | the parse of the real compiler read in Ghidra; probes in a MANIFEST |
| C9 | A6 rest (probes kept, not in the MANIFEST): the four-message cascade of `INISTACK` with no array (STI03, STI07, STJ16, STM02, STM04-STM07, STM09), `inistack` as a value (STI11, STI13), the argument checks of `or(n)` ... `blocksize(n)` (STL01-STL03, STL05, STL09, STL11, STL19, STL24, STL27, STL28, STL32), `2 mod 3` with MOD declared (STD06) | the probes are in the MANIFEST and match |
| C10 | A14: the 8 special cases built by likeness, one probe each | each proven or refused |
| C12 | `docs/ir.md` section 10 checks (2-D array parameter descriptor, `REFERENCE`, order of `FOR x IN set`) | measured, written down |
| C13 | The 197 "doubtful point" rows in `docs/spec/`, one probe each | no `D-` row left |
| C17 | The real lexers and dispatch tables (owner 2026-10-15, relayed by the NPL session): read how the scanner of PLANC-500 G (then PLANC-100 F) works - the per-character table, two-character operators, numbers, names and keyword lookup, strings, comments, `$` commands, case - write it with addresses in `docs/measurements/`, list every place `src/fe/lexer.c` differs, then make ours copy the mechanism; name and comment the routines and tables in Ghidra (the ghidra server did not answer on 2026-10-15) | the list of differences written and each one built or named in `BUGS.md` |
| C16 | (Started 2026-10-18: the table `src/fe/messages.c` has one entry for each of the 56 ids with a fixed code PLANC001..PLANC057 (PLANC031 retired); the test also checks that each text written where a message is made starts as the entry's form, the real form and a plain sentence; `planc --grammar` lists it under `messages`; the test `messages.every_id_has_one_entry` keeps it complete. Done too: `error_named` takes its head from the table and 47 more literal texts are `planc_message_text(id)`. Left: the messages with a name or a number put in (snprintf at the site), the EXPECTS form and the text of PLANC-100 F that differs (`EXPONENT IS TOO LARGE`); then none from a text written where it is made, and give the language server and the docs the same table.) One message table for the PLANC front end (owner 2026-10-15, relayed by the NPL session; the shape of `ERR[]` in `src/npl/npl.c`): each entry a fixed code (PLANC001 ...), the real compiler's text and a plain text; every message raised by its entry, none by a text written where it is made; `planc --grammar` lists the codes; the language server and the docs read the same table | no message text left outside the table; `planc_grammar` covers the codes |

### Phase D - ND-500 back end leftovers (in progress)

Exit gate: nothing refused by name that a real program can reach.

| # | Todo | Done when |
|---|---|---|
| D5 | Records compared as a whole (built: module, frame, pointer of the module, parameters, elements; `docs/measurements/nd500-d-items-2026-10-18.md`): a pointer that lies in the frame, a record inside a record, an element with a data-element index beside `><` | probes matching or refused by name |
| D4 | The inline assembly forms still refused (the list in `BUGS.md` A1). ND-500, what is left after round two (`docs/measurements/inline-asm500-2026-10-21.md`): a number in a place that is written to (`W1 =: 5`, ASM53: nd500-as ends with a fault on it), `LOOPI` `LOOPD` `LOOP`, `IF` with the conditions other than `= >< > < >= <= >>` and `IF K RET`, the F and D registers with the operators, the special registers (`L := x`, `TOS =: x` ...), the words nd500-as does not know (`WHOLE PLCCN SSMOV REXT AREMB POLY` ...), operands that are BYTES or elements, `%` comments, blanks inside a word. ND-100: the list of A1 | the same |
| D9b | An element of a BOOLEAN ARRAY PACKED as a MONITOR_CALL parameter (PKM03: the real compiler traps, `BUGS.md` PD5) | no object to copy; stays refused by name |
| D8 | Rows of bits in a record (`PKU10`, `PKU11`) and `= other` over a row of bits (`PKA01`): measure | measurement written; build after Q3 |
| D19 | `nd500-as` C3, C5, C6, C7 in pcc-nd500 (owner may fix himself) | fixed there, our work-rounds removed |

### Phase E - ND-100 back end (in progress)

Exit gate: `e2e_nd100` green with every measured construct built.

| # | Todo | Done when |
|---|---|---|
| E2b | D15 rest (arrays and BYTES inside a record behind an address are built; `docs/measurements/record-inner-arrays-behind-addresses-nd100-2026-10-19.md` section 4): a variable index inside the record when the index of the record is worked out (measured, DRQ1, DRT2: the real compiler loads the inner index twice); an element of the array of records worked out as an operand beside a left side that is not a data-element; a record of one word with an array in it; a record inside a record behind an address | the probes match |
| E7 | D13 rest (arrays of records in a routine are built; the slot of the product in `i * 70000 =: q(i)` is built, `docs/measurements/product-slot-nd100-2026-10-21.md`; the 32-bit product into an INTEGER or INTEGER2 element and in an IF, OUTPUT or call argument are built too, QS11 QS12 QS29 QS40 to QS50): `ADDR` of an element of an array in a routine, a whole element copy, two dimensions, a record array as a parameter | the probes match |
| E10 | D2 rest: a routine inside a routine inside a routine (`NR4`, measured: innermost code first), a text or a WRITE 32-bit parameter and a 32-bit in-value of an inner routine, a handler, a FOR over a list, a local array or a BYTES store in a routine that has an inner routine, ERRETURN and MONITOR_CALL inside an inner routine | probes matching |
| E11 | D41 rest: a CASE selector that is an INTEGER expression (`CW6`, `CW7`: the real compiler warns `OUT OF RANGE` and writes an object that is not run; read that object) | the object read and matched, or refused by name |
| E18 | Stepping a PLANC program in nd100x. `planc -g` and its source lines are built (`docs/be-nd100/design.md` 7b); open: the map is in the layout of `nd100-ld`, the real program is the `:PROG` of the BRF-LINKER with the runtime library under SINTRAN. Measure where the linker puts the unit (load address of the first word, link map), make the `.srcmap` from that, and find out whether nd100x can run and debug a `:PROG` (it debugs `bpun` and `aout` images today) | one PLANC program stopped on its first source line and stepped two lines in nd100x, test in `vscode-npl/tests` |
| E15 | Two-bank code | probe matching |
| E16 | Chat on the ND-100 with two clients (needs a second terminal on nd100x) | session run, logged |
| E17 | A20, A21 packing - **blocked on Q3, Q4**; D5, D6 assembler - **blocked on Q7** | - |

### Phase F - ndlink (in progress)

Exit gate: `ndlink_oracle`, `ndlink_chat`, `domains_nd500` green; every N entry measured or named.

| # | Todo | Done when |
|---|---|---|
| F5 | Build `ndlink` and its tests on Windows | `ndlink_unit` passes on Windows |
| F6 | N19 - **blocked on Q6** | - |
| F7 | Later: common blocks, debug info, routine vectors, the ND-100 BRF reader and `:PROG` writer | - |

### Phase G - Tutorial and documents

| # | Todo | Done when |
|---|---|---|
| G6 | Publish the tutorial on GitHub Pages - **blocked on Q16** | - |
| G7 | Make nd500x's `CloseFile` and file-size answers as SINTRAN III does (`BUGS.md` B10 part 2; not our repository). The file routines are built on the ND-500 (`docs/measurements/file-routines-2026-10-20.md`) and on the host (`docs/measurements/file-routines-host-2026-10-20.md`; open items in `BUGS.md` B10 part 4) | `ch19/T1905` and `T1907` leave `tests/tutorial/HOST-OPEN` and `tests/tutorial/OPEN` |

### Phase H - Editor and tools

| # | Todo | Done when |
|---|---|---|
| H1 | Run `planc --lsp` in VS Code with the extension; `.vsix`; install steps | works in an editor |
| H2 | AST step one: trivia, ranges, error nodes, round trip test | round trip passes on every source |
| H3 | Parser recovery, use lists, `planc_root` API | broken files give a tree, no crash |
| H4 | Editor features: references, rename, completion, signature help, formatting | one unit test each |
| H5 | The `planc --lint` rules not yet built | each rule with a test |
| H6 | User documentation in `docs/plugin/` | written |
| H7 | Host debugging with `#line` and gdb | a test stops on a PLANC line |
| H8 | ND-500 / ND-100 debugging - **blocked on Q18** | - |

### Phase I - Chat on three machines (on hold: XMSG)

| # | Todo | Done when |
|---|---|---|
| I1 | Emulated ND-5000 under SINTRAN III on nd100x: all client commands, two clients, another user | session run, faults to `BUGS.md` |
| I2 | XMSG under nd500x (513B, 512B) - **XMSG hold** | - |
| I3 | A real ND-5000 - **needs a machine** | - |

### Phase J - Test setup and repository

| # | Todo | Done when |
|---|---|---|
| J3 | Move the chat measurement scripts into `tools/` - stopped, they are not in the repository (`BUGS.md` J3) | in the repo |
| J5 | The image questions Q9, Q10, Q11; the file question Q16 - **owner** | - |
| J6 | Sweep the repository by the two rules at the end of this plan: Markdown outside `docs/` (2026-10-14: `tests/corpus/README.md`, `tools/image/README.md`, `tools/oracle/README.md`, `tools/oracle/README-ND100.md`, `vscode/README.md` - each kept beside its tool or moved to `docs/`), dated work notes in `docs/` that a later reader does not need (handoffs, round reports, `plan-archive-*`), and scratch folders in the WSL home (`docs/repo-hygiene.md`) | every Markdown file has a reader; nothing left over |

## Decisions waiting for the owner

| Q | Question | Blocks |
|---|---|---|
| Q3 | Packed ranges the real compiler lays out too narrow (A19): copy the real width, or the width the values need | D8, E17 |
| Q4 | `INTEGER1 ARRAY PACKED` on the ND-100 reads without sign (A20): copy or follow the manual | E17 |
| Q6 | REF/DRF/LRF with a 1-3 byte field (N19): manual or ND Linker B01 | F6 |
| Q7 | Review, commit, install the fixed `nd100-as` | E17 |
| Q8 | The word of `banc` (table says = `band`, manual 177000B) | - |
| Q9-Q11 | The image: START-SWAPPER, `PLANC-100-B-I01:PROG`, where the domains sit | J5 |
| Q13 | `docs/frontend-design.md` promises a full tree and `planc_root`: change the page or build | H3 |
| Q14 | Host value of `$TARGET-MACHINE`; option name for checked arithmetic | - |
| Q15 | `ndlink`'s own choices (own NRF reader, VERSION B / REVISION 1, LINKLOCK 0, sparse layout) | - |
| Q16 | Which Norsk Data files may stay in the repository | G6, J5 |
| Q18 | How debugging reaches the machines (emulator DAP directly or an adapter of ours) | H8 |
| Q19, Q20 | Host monitor-call handlers; who starts `ndxmsgd` | XMSG hold |

Answered: Q12 - inline assembly on the host works like the oracle (2026-10-14); Q1 and Q2 - copy the real compiler (2026-10-13); Q17 - grow the AST; Q-NPL - NPL in this repository, MAC
text first; Q21 - the host prints 300 too (2026-10-14); C16 closed, the owner may fix `nd500-as`.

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
