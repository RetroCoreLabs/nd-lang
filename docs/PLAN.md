# nd-lang - plan

**Next:** `docs/TODO.md` phase 3 C3: the ND-500 inline assembly forms still refused (D4), the real ND-500 Assembler as an oracle (D60), then the REAL leftovers (B3); phase 2 waits on the owner.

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
| `planc_unit_tests` | 239 of 239 |
| `bytes_nd500` (ND-500 object = the real one) | 906 of 906 probes, none open |
| `domains_nd500` (whole `:DOM` = the real one) | 915 equal; 1 refused by name (PKA01; BUGS.md A2) |
| `domains_nd500_via_nrf` (the same, each object written as NRF by `ndlink --emit-nrf` and loaded as NRF) | 915 equal; 1 refused by name (PKA01) |
| `realnrf_nd500` (the REAL ND Linker B01 links the NRF that `ndlink --emit-nrf` wrote from our object; the domain compared with `tests/ndlink/whole`) | 203 of 203 |
| `emitnrf_bytes_nd500` (the NRF of `ndlink --emit-nrf` = the real compiler's NRF, byte for byte) | 203 of 203 |
| `e2e_nd500` (runs on nd500x, prints what the real build prints) | 757 of 757 |
| `tutorial_nd500` | 171 of 212; none open by name (`tests/tutorial/OPEN` is empty), 41 have no output to compare (2026-11-29: 38 the real PLANC-500 G stops with an ERROR, their `.diag` is the real output; T1308 the compiler stops without a message, T1311 and T1404 do not link, `tests/tutorial/MANIFEST` head) |
| `e2e_host` and `e2e_host_g` (run natively) | 434 of 434 each |
| `tutorial_host` (the tutorial, natively) | 168 of 212; 3 open by name (`tests/tutorial/HOST-OPEN`: H23, H2, H15), 41 have no output to compare |
| `snx_tutorial` (the tutorial as `.snx`) | ND REAL: 150 passed, 21 open by name; IEEE REAL: 146 passed, 25 open by name |
| `ndlink_oracle` | 215 + 32 probes and 819 links, the real domain every byte; 3 sintran links equal but for the LINKLOCK |
| `e2e_nd100` | 540 of 540 probes match the real object and program file, 438 of 438 designed, 3 written differences (D12, D25, D26) (measured 2026-10-21; the gate passed again in `tools/run-gates.sh --nd100` on 2026-11-28 by `docs/TODO.md`, count not recorded). Needs an nd100x with the 32-place shift fix (nd100x `51d2e34`, BUGS.md D45). About 34 minutes more than the rest |
| MAC assembler (`src/mac`) | `mac_unit` 778 passed (2026-12-05); BRF output `mac -B`: `mac_brf` 622 of 622 equal to the real MAC (2026-10-31) |
| NPL compiler (`src/npl`) | 1475 of 1475 probes equal, `npl_unit_tests` 3051 checks (2026-12-05); 45 of 45 SINTRAN units equal to the real compiler (2026-10-31; `docs/npl/handoff-2026-10-31.md`) |
| Message texts word for word | G: 1700 match, 1 open (LEX77); tutorial programs without an output: 40 match, 1 open (T1212); PLANC-100 F: 548 match; order check beside the parser: 1948 programs agree |

## Phases and todos

Every todo is one action. "Done when" is how it is checked. Each phase has an exit gate.

### Phase A - The host prints what the real ND-500 prints (in progress)

Exit gate: `tutorial_host` green; BE08, RM07, PT01, PL01, FL04, CS08 on the `e2e_host` list and passing (2026-12-05: all but CS08 are on it and pass).

| # | Todo | Done when |
|---|---|---|
| A17 | Fill the missing handlers in the order of `docs/host/monitor-calls-used.md`, each checked on SINTRAN III under nd100x (lane 2) | list empty |
| A22 | T1406: read on the ND-500 what lies in the frame word behind the operands; copy it or name it (H15) | T1406 off `HOST-OPEN` or a measured entry |

### Phase B - Lane 2 (SINTRAN III on nd100x with its ND-5000): what it showed; REAL numbers, B3 (next)

Exit gate: `ch16/T1601` passes on the ND-500 and the host; REAL refused nowhere.

| # | Todo | Done when |
|---|---|---|
| B2a | Probe EOF01 (`docs/measurements/end-of-input-2026-10-14.md`) into the gates: `e2e_nd500` and `e2e_host` need a data file in the SINTRAN root of the run | EOF01 in both gates |
| B5 | H18 rest: the compiler's trap on DCL06 (not the nd500x CONV fault: DCL06.diag is the same under the fixed nd500x) | explained |
| B3 | REAL on the ND-500, what is left after the fifth slice (`docs/measurements/real8-2026-10-19.md`; built: REAL, REAL8, `REAL PRECISION (constant)`, `$REAL-PRECISION n`, a REAL beside a REAL8 in parameters, in-value, RETURN, stores and WRITE arguments, the fold of REAL literals, `:=:` with the left value in no register, record components, STANDARD routines, routine pointers, a routine inside a routine): REAL8 on the ND-100 (refused by name, BUGS.md B3: the forms not measured in `docs/measurements/real8-nd100-2026-11-29.md` section 5 - an array declared in a routine, a REAL8 in a routine inside a routine, INPUT into a REAL8 that is not a data-element of the module, and the neighbours of the built forms no probe held; stores into parameters, elements copied and a worked-out in-value built 2026-12-10, R8N17 to R8N19, section 9). (Built: on the host the REAL8 WRITE forms R8A03 and RD87, 2026-11-29; a store used as the value of the other type, RD95; the value of a CALL, an element of an array parameter and a component of a packed record, RD90 to RD94; on the host a REAL8 parameter, in-value and out-value, 2026-11-29, BUGS.md B3) | each of those built, or measured and kept in BUGS.md B3 with the evidence |
| B4 | REAL on the host, what is left (BUGS.md H21; the REAL and the REAL8 arithmetic, conversions and OUTPUT are built and tested): INPUT of a REAL typed without a point (`#INRE` reads a stack word it never wrote, H21 item 3), `r ** n` where the result needs rounding (the cases the manual settles are built: H21 item 2; the rest stops the program by name), the REAL8 parts still refused by name (a REAL8 parameter, in-value or out-value; INPUT into a REAL8; OUTPUT of the eight bytes behind `$REAL-PRECISION`: item 1) | T1704 passes on the host |
| B6 | REAL on the ND-100, what is left after the second slice (BUGS.md nd100 D45; `docs/measurements/real-nd100-2026-10-19.md`): arithmetic on two literals (RM07, RK02: the 55-bit fold is derived for `+ - /` but the `*` rounding is not, `docs/measurements/real-nd100-fold-2026-10-21.md`; OUTPUT of a literal is built), `**` inside an expression (RP06), `++` and `--` (a fault of PLANC-100 F, `real-compiler-faults.md` 1.46, refused), INPUT of a REAL (RP03 holds the form; INPUT of an INTEGER and a BYTES is built, BUGS.md nd100 D46), REAL8 and `REAL PRECISION` (RP04 compiles; 5DADD), a REAL array as a parameter, in a routine, with two dimensions, and the element shapes RQ01 and RQ02 do not hold | RK01, RK02, RM06, RM07 equal the real object |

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
| C2 | B2 rest (the 28 probes of the old list are closed): the tails of `7 WORD` before the module for RETURN, FOR, CASE, WHILE (needs a message id), OUTPUT, ROUTINE - probes CSX22, CSX25 to CSX29 hold the real ones; ELSE and ENDIF match | CSX22, CSX25 to CSX29 in the MANIFEST and matching |
| C6 | The last tutorial message difference: `ch12/T1212`, where the real compiler stops with an ND 500 TRAP after its messages (`tests/tutorial/TEXT-OPEN`, 1 line on 2026-12-05) | `tests/tutorial/TEXT-OPEN` empty, or the line a named `BUGS.md` entry |
| C7 | B4 rest: the messages after `ILLEGAL SYNTAX ":"` for `INTEGER ARRAY : t` and `INTEGER POINTER : t` in an inner block (probes FIB13, FIB15 to FIB23, FIB26 to FIB31 hold the real ones; FIB24 and FIB25 match) | the parse of the real compiler read in Ghidra; probes in a MANIFEST |
| C9 | A6 rest: `2 mod 3` with MOD declared (STD06): the real compiler gives EXPECTS "(" ILLEGAL SYNTAX "" and INVALID PARAMETER LIST "MOD"; the same shape with MOD not declared is taken without a message (tests/oracle/be/BE05), and one probe does not say what the declaration changes | STD06 is in the MANIFEST and matches |
| C10 | A14: the 8 special cases built by likeness, one probe each | each proven or refused |
| C12 | `docs/ir.md` section 10 checks (2-D array parameter descriptor, `REFERENCE`, order of `FOR x IN set`) | measured, written down |
| C13 | The 197 "doubtful point" rows in `docs/spec/`, one probe each | no `D-` row left |
| C17 | The real lexers and dispatch tables (owner 2026-10-15, relayed by the NPL session): read how the scanner of PLANC-500 G (then PLANC-100 F) works - the per-character table, two-character operators, numbers, names and keyword lookup, strings, comments, `$` commands, case - write it with addresses in `docs/measurements/`, list every place `src/fe/lexer.c` differs, then make ours copy the mechanism; name and comment the routines and tables in Ghidra (the ghidra server did not answer on 2026-10-15) | the list of differences written and each one built or named in `BUGS.md` |
| C16 | (Started 2026-10-18: the table `src/fe/messages.c` has one entry for each of the 56 ids with a fixed code PLANC001..PLANC057 (PLANC031 retired); the test also checks that each text written where a message is made starts as the entry's form, the real form and a plain sentence; `planc --grammar` lists it under `messages`; the test `messages.every_id_has_one_entry` keeps it complete. Done too: `error_named` takes its head from the table and 47 more literal texts are `planc_message_text(id)`. Left: the messages with a name or a number put in (snprintf at the site), the EXPECTS form and the text of PLANC-100 F that differs (`EXPONENT IS TOO LARGE`); then none from a text written where it is made, and give the language server and the docs the same table.) One message table for the PLANC front end (owner 2026-10-15, relayed by the NPL session; the shape of `ERR[]` in `src/npl/npl.c`): each entry a fixed code (PLANC001 ...), the real compiler's text and a plain text; every message raised by its entry, none by a text written where it is made; `planc --grammar` lists the codes; the language server and the docs read the same table | no message text left outside the table; `planc_grammar` covers the codes |

### Phase D - ND-500 back end leftovers (in progress)

Exit gate: nothing refused by name that a real program can reach.

| # | Todo | Done when |
|---|---|---|
| D4 | The inline assembly forms still refused (the list in `BUGS.md` A1). ND-500, what is left after round two (`docs/measurements/inline-asm500-2026-10-21.md`; `W LOOPI` and `W LOOPD` with two data-elements and a label are built, ASL01, ASL02; `%` comments are built, ASC01, ASC02): a number outside -32 to 31 in a place that is written to (from -32 to 31 built 2026-12-03, ASM53, ASP11, ASP14), the F and D registers with a data-element of another type (the other F and D forms are built 2026-12-04, ASP18 to ASP24; AND OR XOR there is OPERATION NOT RECOGNIZED, ASP25) or a data-element named R (the measured forms are built, ASP12, ASP13), the loops with operands other than data-elements and a label (built: LOOP, LOOPI and LOOPD of every letter, ASP01 to ASP05, ASP27; their long jump back, ASL02, ASP28; W LOOPI and W LOOPD with a W register as the counter or a number as the limit, ASP38; other letters, a register as the limit and a number as the counter are not measured), the special registers with other operands than an INTEGER data-element (`=: name` built for all 22, ASP15, ASP16, ASP26; `:= name` for the eleven that take it, ASP17; `LL := 5`, `LL =: W1`, `LL := W1`, `TOS =: 3` and a BYTES after `HL =:`, ASP34; a W register or a number from -32 to 31 after all eleven with either, ASP35, and after the eleven that take only `=:`, ASP36; any number, ASP37), the words nd500-as does not know (`WHOLE PLCCN SSMOV REXT AREMB POLY` ...; the real ND-500 Assembler 2.15 does not know MHOLE SSMOV WHOLE PLCCN NCPLC either, measured 2026-12-05, so their bytes come from PLANC-500 G's object only), (built 2026-12-05: a BOOLEAN in a loop, ASP47; a number data-element of any size in a loop of any letter: an INTEGER2 and an INTEGER1, ASP46; a REAL8 in a W, H and F loop, ASP45; an INTEGER as counter and limit of an H or BY loop and as the limit of an F loop, ASP43; an INTEGER in a D loop, a REAL in an H and a W loop, ASP44; built 2026-12-04: a BYTES alone as an operand, of the module, ASP30, the address it has for index 0, ASP39; local, the place in the frame of its first byte for any lowest index, ASP39, ASP40; after an F or D register, ASP41; in a loop, and an INTEGER as the limit of a BY loop, ASP42); an element, `a(2)` or `txt(1)`, is SYNTAX ERROR IN GENERAL OPERAND, built 2026-12-04, ASP29) blanks inside a word other than the measured ones (`W1 : = n`, `W1 = : m`, `W1 CO MP n` are OPERATION NOT RECOGNIZED, built 2026-12-04, ASP32; `W 1 := n` is W1 on PLANC-500 G, built 2026-12-04, ASP33; `F 1`, `D 2`, `BY 1`, `H 1` are the register, and `L L`, `H L` are OPERATION NOT RECOGNIZED, built 2026-12-05, ASP48, ASP49; a BY register with an INTEGER1 and an H register with an INTEGER2, built 2026-12-05, ASP49). ND-100: the list of A1. **nd500-as, pcc-nd500 commit `40aba44` (2026-11-30, not pushed, not installed in `/usr/local/bin`; build it there or set `ND500_AS`):** a constant in a place that is written to now assembles, with a warning, to the bytes of the real object (`w1 =: $5` 20 05, `w stz $6` 4A 06, `w move n,$5`, the CD/CE/CF sizes; there was no crash, it was the message `Operand 1 - invalid type`, exit 1); `by rhole`, `ces =:` and `cas =:` are new. Every special register of the measured list already assembled to the real bytes (`L HL LL ST1 TOS THA CAD OTE1 OTE2 R B` with `:=` and `=:`, the others with `=:`). `WHOLE PLCCN NCPLC` were already known with the two operands of the manual; PLANC-500 G writes three for them, and for `MHOLE` (FE 9F) and `SSMOV` (FE 77) the manual gives no operands, so these are not in nd500-as. `POLY` is known; the real compiler writes `UNREASONABLE NO. OF OPERANDS` for `F1 POLY x,n`. `REXT WEXT AREMB AMODB` (`W REXT n`, `W AREMB n,m`) are NOT RECOGNIZED by PLANC-500 G. Next step: the other special registers (each measured first), and give `jumps_forms.inc` their lengths | the same |
| D9b | An element of a BOOLEAN ARRAY PACKED as a MONITOR_CALL parameter (PKM03: the real compiler traps, `BUGS.md` PD5) | no object to copy; stays refused by name |
| D8 | Rows of bits in a record (`PKU10`, `PKU11`) and `= other` over a row of bits (`PKA01`): measure | measurement written; built with the real width on the ND targets, the manual's on the host (owner 2026-12-04) |
| D19 | `nd500-as` C3, C5, C6, C7 in pcc-nd500 (owner may fix himself) | fixed there, our work-rounds removed |
| D60 | The real ND-500 Assembler (ND-10311A, `ASSEMBLER-500:BPUN`; product sheet ND-10311-A1-EN in NDInsight `Installation/Product-Info`; floppy images in the norskdata-software-archive, product ND-10311). Owner 2026-12-04: the reference is version 2.15 (ND-500 ASSEMBLER 2.15, 13 JANUARY 1982; the owner's ASSEMBLER-500:PROG, not in the archive), not the archive's 2.13 (10 JUNE 1981, ASSEMBLER-500:BPUN); manual ND-60.113.02 in NDInsight Reference-Manuals (describes version 1, no line editor). **2.15 runs in nd100x shell mode (measured 2026-12-04, NDInsight `Developer/ND500/ASSEMBLER-500-GUIDE.md`):** `RUN-PROGRAM ASSEMBLER-500` from a terminal (a pseudo-terminal such as `script`; from a pipe it reads no commands), then `ASSEMBLE SRC,"LST","OBJ"`; its NRF links with ndlink and runs on nd500x. **The script is `tools/oracle/asm500-oracle.sh` (2026-12-05):** one source in, the real listing, NRF and console text out (CR LF, 7-bit and the parity flag on the source, as for PLANC-500; a plain LF file gave an empty object); the HELLO example's object, linked with ndlink, prints its text on nd500x. **First forms compared (2026-12-10, `docs/measurements/asm500-vs-nd500as-2026-12-10.md`, rerun with `tools/oracle/asm500-compare.py`, cases in `tools/oracle/asm500-forms.txt`):** 103 of 107 forms the back end writes give the same bytes as nd500-as; the 4 others are monitor calls (the real CALL refuses a number as its address, ADDRESS REQUIRED, same bytes) - none changes our objects (bytes_nd500 911 of 911). **Second round (2026-12-10, same file and script):** 69 more forms - data, program and outside names (the filled-in words compared as NRF: `ndlink --dump-nrf` prints the real NRF and `--emit-nrf` of the nd500-as object the same way), `$name`, `name-N(reg)`, `INIT ENTM ENTS`, CALL with parameters, `SMOVE SFILL RLADDR SMVTR`, the F and D forms - all 69 equal; a planted fault in each kind of word is caught. Left: `ndlib_` names (`#X`), a real-number constant (`3.0`, not written by the back end). Also the words nd500-as does not know (D4: `WHOLE PLCCN SSMOV ...`; measured 2026-12-05: the real assembler 2.15 does not know MHOLE SSMOV WHOLE PLCCN NCPLC either, OPERATION NOT RECOGNIZED, `docs/measurements/asm500-unknown-words-2026-12-05.md`, so their bytes come from PLANC-500 G's object only). Not found in this repository before 2026-12-04 | loaded and run once, an oracle script in `tools/oracle/` (done), the first forms compared (done), the second round (done), `ndlib_` names |

### Phase E - ND-100 back end (in progress)

Exit gate: `e2e_nd100` green with every measured construct built.

| # | Todo | Done when |
|---|---|---|
| E10 | D2 rest: a text or a WRITE 32-bit parameter and a 32-bit in-value of an inner routine, a handler, a FOR over a list, a local array or a BYTES store in a routine that has an inner routine, ERRETURN and MONITOR_CALL inside an inner routine | probes matching |
| E16 | Chat on the ND-100 with two clients (needs a second terminal on nd100x) | session run, logged |
| E17 | A20, A21 packing: the real compiler's width and unsigned read on the ND targets, the manual's width and sign on the host and .snx (owner 2026-12-04); D5, D6 assembler: commit the fixed nd100-as in its repository (no push) and install it in /usr/local/bin (owner 2026-12-04) | built, probes equal |

### Phase F - ndlink (in progress)

Exit gate: `ndlink_oracle`, `ndlink_chat`, `domains_nd500` green; every N entry measured or named.

| # | Todo | Done when |
|---|---|---|
| F5 | Build `ndlink` and its tests on Windows | `ndlink_unit` passes on Windows |
| F6 | N19: a REF/DRF/LRF with a 1-3 byte field does what the real ND Linker B01 does (owner 2026-12-04); measure it on the real linker, then build | built, a probe equal to the real domain |
| F7 | Later: common blocks, debug info, routine vectors, the ND-100 BRF reader and `:PROG` writer | - |

### Phase G - Tutorial and documents

| # | Todo | Done when |
|---|---|---|
| G6 | Publish the tutorial on GitHub Pages. Owner 2026-12-04 (Q16): real compiler outputs (objects, listings, messages) stay in the repository; manual text and scans go out, referred to by name - sweep them first | published |

### Phase H - Editor and tools

| # | Todo | Done when |
|---|---|---|
| H1 | Run `planc --lsp` in VS Code with the extension; `.vsix`; install steps | works in an editor |
| H2 | AST step one: trivia, ranges, error nodes, round trip test | round trip passes on every source |
| H3 | Parser recovery, use lists, `planc_root` API | broken files give a tree, no crash |
| H4 | Editor features: references, rename, completion, signature help, formatting | one unit test each |
| H5 | The `planc --lint` rules not yet built | each rule with a test |
| H6 | User documentation in `docs/plugin/` | written |
| H7 | Host debugging: the VS Code session on the PC (`docs/TODO.md` A8); `#line`, the DATA and LOCALS views and `planc-run --on host --debug` are built, ctest `gdb_host` | the owner has stopped on a PLANC line in VS Code on the PC |
| H8 | ND-500 / ND-100 debugging: built (F5 on both machines); what is left is `docs/TODO.md` part A | the owner has stepped a program on each machine in VS Code |
| H9 | Run one program from the command line and from the editor: `planc-run --on host` (or `500`, `100`) `FILE.PLNC` (on the code of `e2e_host`, `e2e_nd500`, `e2e_nd100`), and the editor commands run on PC, run on ND-500, run on ND-100, run on all three with the outputs side by side (`docs/TODO.md` B1) | a tutorial program prints the same text on the three machines from the editor |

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
| J5 | The image questions Q9, Q10, Q11 - **owner** (Q16 answered 2026-12-04, see G6) | - |
| J6 | Sweep the repository by the two rules at the end of this plan: Markdown outside `docs/` (2026-10-14: `tests/corpus/README.md`, `tools/image/README.md`, `tools/oracle/README.md`, `tools/oracle/README-ND100.md`, `vscode/README.md` - each kept beside its tool or moved to `docs/`), dated work notes in `docs/` that a later reader does not need (handoffs, round reports; 2026-12-05: three PLANC handoffs and the old plan archive removed, `handoff-2026-10-13.md` kept because the old briefs in `docs/agent-briefs/` name it and its owner-rules section is not yet checked against the current docs, `comment-audit-2026-10-12.md` kept because `src/be-nd100/emit100.c`, BUGS.md and real-compiler-faults.md cite it), and scratch folders in the WSL home (`docs/repo-hygiene.md`) | every Markdown file has a reader; nothing left over |

## Decisions waiting for the owner

| Q | Question | Blocks |
|---|---|---|
| Q8 | The word of `banc` (table says = `band`, manual 177000B; `docs/be-nd100/nd100-as-changes.md`) | - |
| Q9-Q11 | The image (`docs/image/contents.md` section 6): who starts the swapper after a boot (START-SWAPPER by hand, a start-up job, or other access bits); `PLANC-100-B-I01:PROG` (measured since: the second segment of PLANC-100-I01, not a program of its own); whether the domains move from SYSTEM to `DOMAIN-USER` | J5 |
| Q13 | `docs/frontend-design.md` promises a full tree and `planc_root`: change the page or build (`docs/algorithms.md` section 15) | H3 |
| Q14 | Host value of `$TARGET-MACHINE`; option name for checked arithmetic (`docs/ir.md` section 10) | - |
| Q15 | `ndlink`'s own choices (own NRF reader, VERSION B / REVISION 1, LINKLOCK 0, sparse layout; `docs/ndlink/measurements.md` section 1) | - |
| Q19, Q20 | Host monitor-call handlers (`runtime/planc_monx.c`); who starts `ndxmsgd` (`docs/host/ndlibxmsg.md`) | XMSG hold |

Answered: Q12 - inline assembly on the host works like the oracle (2026-10-14); Q1 and Q2 - copy the real compiler (2026-10-13); Q17 - grow the AST; Q-NPL - NPL in this repository, MAC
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
