# new-planc - plan

**Next:** A3, then A4 ... in order. One todo at a time.

This file holds outstanding work only. A finished todo is deleted, never ticked; its facts go into `docs/`. Defects are
in `BUGS.md` by number. Older plans are in `docs/plan-archive-2026-10-13.md`.

**HOLD (owner, 2026-10-12): no XMSG development** (`ndlibxmsg`, `ndxmsgd`, the XMP routines, Q19, Q20) until the owner
says he is involved.

## Goal

A new PLANC compiler in C: one front end for compiler, linter and language server; back ends for the ND-500, the ND-100
and the host (C with `libplanc` on ndmonlib); the linker `ndlink`. The real compilers and linkers under nd500x and nd100x
are the oracles. Our `:DOM` and `:PROG` are the real chain's, byte for byte. End goal: the chat client and server
(NDInsight, `SINTRAN/XMSG/SINTRAN-CHAT`) compiled by ours run on the host, the emulated ND-5000 and a real ND-5000.

## Where it stands (measured 2026-10-14, Debug build with sanitizers, tree `c0c18c4`)

| Gate | Result |
|---|---|
| `planc_unit_tests` | 191 of 191 |
| `bytes_nd500` (ND-500 object = the real one) | 344 of 344 probes |
| `domains_nd500` (whole `:DOM` = the real one) | 353; 1 refused by name |
| `e2e_nd500` (runs on nd500x, prints what the real build prints) | 328 of 328 |
| `tutorial_nd500` | 130 of 131; open: `ch16/T1601` (REAL, B3) |
| `e2e_host` (runs natively) | 160 of 160 |
| `tutorial_host` (the tutorial, natively) | 120 of 131; 11 open by name (`tests/tutorial/HOST-OPEN`, BUGS.md H15 and others) |
| `ndlink_oracle` | 170 links, the real file every byte |
| `e2e_nd100` (tree `a31d1f0`) | 186 of 186 probes, 222 of 222 designed probes; 3 written differences (D12, D25, D26) |
| Message texts word for word | 41 probes open (B1, B2, B5); tutorial: 28 match, 15 open (`tests/tutorial/TEXT-OPEN`) |

## Phases and todos

Every todo is one action. "Done when" is how it is checked. Each phase has an exit gate.

### Phase A - The host prints what the real ND-500 prints (in progress)

Exit gate: `tutorial_host` green; BE08, RM07, PT01, PL01, FL04, CS08 on the `e2e_host` list and passing.

| # | Todo | Done when |
|---|---|---|
| A3 | Write the design: how the C back end knows a register still holds an old value (Q21) | page in `docs/host/` with each of the six shapes and its real code |
| A4 | Host copy of BE08 (prints 300) | BE08 on the `e2e_host` list, passes |
| A5 | Host copy of RM07 | the same for RM07 |
| A6 | Host copy of PT01 | the same for PT01 |
| A7 | Host copy of PL01 | the same for PL01 |
| A8 | Host copy of FL04 | the same for FL04 |
| A9 | Host copy of CS08 (falls into the next routine) | the same for CS08, or a `BUGS.md` entry saying why C cannot |
| A10 | H5: find why the host gate once took 512 s, not 70 s | cause written in `BUGS.md` H5, fixed or closed |
| A11 | A10: `OUTPUT` to a device other than 1 | probe passes on the host |
| A12 | H2: `#FATA` prints `(HOST)` for the address | output equals the real one, or entry closed with reason |
| A13 | A9: text layout against the real number reader | `BUGS.md` A9 closed |
| A14 | H1: settle the 7 refused monitor calls (22B 24B 122B 162B 214B 313B 327B) on real SINTRAN | each one built or written as a fault of ndmonlib |
| A15 | A15: a test that makes each of those 7 calls | test in `host_unit_monlib` |
| A16 | List the monitor calls the corpus and tutorial use, most used first | list in `docs/host/` |
| A17 | Fill the missing handlers from A16, in order, each checked on real SINTRAN | list empty |
| A18 | Inline assembly on the host - **blocked on Q12** | - |
| A19 | Text stores on the host: a part of a BYTES, a BYTES component of a record (H15) | T0805, T0904, T0907 off `HOST-OPEN` |
| A20 | Two BYTES compared as a whole on the host (H15, T8) | T0809 off `HOST-OPEN` |
| A21 | A record holding a BYTES stored into an array element on the host (H15) | T0902 off `HOST-OPEN` |
| A22 | T1406: read on the ND-500 what lies in the frame word behind the operands; copy it or name it (H15) | T1406 off `HOST-OPEN` or a measured entry |

### Phase B - REAL numbers, B3 (next; needs real SINTRAN on the image)

Exit gate: `ch16/T1601` passes on the ND-500 and the host; REAL refused nowhere.

| # | Todo | Done when |
|---|---|---|
| B1 | Compile `LEX46` and `GEN01` with the real compiler on real SINTRAN; compare with the nd500x objects | the objects compared byte for byte |
| B2 | If they differ: write the fault into nd500x's list. If the same: write it into `docs/real-compiler-faults.md` | entry written |
| B3 | Build REAL constants and arithmetic in the front end and the ND-500 back end | REAL probes in `bytes_nd500` and `e2e_nd500` |
| B4 | Build REAL on the host, with the `F`, `E`, `D` output formats | T1601 passes on the host |

### Phase C - Messages the same as the real compiler's (in progress)

Exit gate: `TEXT-OPEN` and `tests/tutorial/TEXT-OPEN` empty, or each line a named `BUGS.md` entry.

| # | Todo | Done when |
|---|---|---|
| C1 | B1: read the scanner and the error routine in `nd500/planc-500-g00.asm`; find what is dropped after a bad token | the 11 B1 probes match |
| C2 | B2: follow-on messages after an error, one probe and one rule per case | the 28 B2 probes match |
| C3 | B5: the second `OUT OF RANGE` (sets over 256 members; CASE selector that is a range operation) | 2 B5 probes match |
| C4 | B7: a routine declared behind a statement - give the real message | probe matches |
| C5 | B8: the 17 mistakes the real compiler rejects and ours takes, one probe each | 17 probes match |
| C6 | The 15 tutorial message differences | `tests/tutorial/TEXT-OPEN` empty |
| C7 | B4 rest: set constant first in an inner block on PLANC-100; declaration at the start of an inner block | probes on both compilers, built |
| C8 | A3: a set whose range starts at 1 (NOT, ABS, set operators, constants) | measured, built or refused by name |
| C9 | A6: other predeclared names declared again | measured, built |
| C10 | A14: the 8 special cases built by likeness, one probe each | each proven or refused |
| C11 | Lexer leftovers (`%%` outside a string, `$` and blank, unknown `$` word, control characters, `#` at line end, reserved words over 10 characters) | one probe each, matching |
| C12 | `docs/ir.md` section 10 checks (2-D array parameter descriptor, `REFERENCE`, order of `FOR x IN set`) | measured, written down |
| C13 | The 197 "doubtful point" rows in `docs/spec/`, one probe each | no `D-` row left |
| C14 | `$DATE` on the ND-100 | probe matches on `e2e_nd100` |
| C15 | Include-name mapping: look in the named user's directory, then SYSTEM | the 12 chat sources compile with it |

### Phase D - ND-500 back end leftovers (in progress)

Exit gate: nothing refused by name that a real program can reach.

| # | Todo | Done when |
|---|---|---|
| D1 | INPUT into a parameter or a record component | probe built and matching |
| D2 | A row of BYTES as a parameter | the same |
| D3 | FOR over a set IN REVERSE | the same |
| D4 | The other inline assembly forms; the message `OPERATION NOT RECOGNIZED` (`ASM4`) | the same |
| D5 | Records compared as a whole (T8, records half) | the same |
| D6 | Packed: `++` `--` `:=:` WRITE parameter, FOR variable in a local record, behind a pointer, in an array element | each built and matching |
| D7 | Packed: signed / enumeration / REVERSE FOR variable; `++` on one bit | the same |
| D8 | Rows of bits in a record (`PKU10`, `PKU11`) and `= other` over a row of bits (`PKA01`): measure | measurement written; build after Q3 |
| D9 | A bit component in `MONITOR_CALL`: measure, build | probe matching |
| D10 | An array passed to a STANDARD routine: measure | built or refused by name |
| D11 | Addresses `addr_known` does not name: probe them | built or refused by name |
| D12 | The 4 "not verified" items of `docs/be-nd500/byte-differences.md` 16.6 | each measured |
| D13 | C7: a jump over 32767 bytes | probe matching |
| D14 | C11: index of a 2-D array with one constant index | probe matching |
| D15 | C14: the `abort()` limits in `packed.inc` give a message | no `abort()` reachable |
| D16 | Read the real routine for a local subroutine entry; fix the comment in `regs.inc` (`val_sub`) | comment cites the read addresses |
| D17 | Re-check every open A, B, C entry of `BUGS.md` against today's tree | each closed or still proven open |
| D18 | Re-measure `CHAT`, `CHATMON`, `CHATUI`, `TESTUI` | all four the real object, or the places named |
| D19 | `nd500-as` C3, C5, C6, C7 in pcc-nd500 (owner may fix himself) | fixed there, our work-rounds removed |

### Phase E - ND-100 back end (in progress)

Exit gate: `e2e_nd100` green with every measured construct built.

| # | Todo | Done when |
|---|---|---|
| E1 | D15: arrays of records (`src/be-nd100/emit100_rec.inc`) | probes the real object |
| E2 | D15: arrays and BYTES inside a record (`DR4`) | the same |
| E3 | D20: NOT, shifts, ABS, `**` on 32-bit values | the same |
| E4 | D20: a 32-bit FOR variable; a WRITE parameter that is an element (`LS`) | the same |
| E5 | D33: AND, OR, XOR rest (`WO3`) | the same |
| E6 | D34, D35: whole BYTES store, words behind a pair | the same |
| E7 | D13: arrays of 32-bit elements and records in a routine | the same |
| E8 | D31: ON OVERFLOW per operator (`handler-patterns.md` 1.8) | the same |
| E9 | D2: STANDARD routines (`NS1` to `NS3`) | the same |
| E10 | D2: a pointer call through a local or a parameter; inner routine refusals | the same |
| E11 | D41 rest: a worked-out CASE selector | the same |
| E12 | D17, D18, D19: front-end refusals for the ND-100 | real messages or built |
| E13 | D38 edge, D9 corner, D3 (the eight zero words), D44 | each measured and closed or named |
| E14 | Inline assembly on the ND-100 (`ILL. REFERENCE(S)`, `CH17`) | probes matching |
| E15 | Two-bank code | probe matching |
| E16 | Chat on the ND-100 with two clients (needs a second terminal on nd100x) | session run, logged |
| E17 | A20, A21 packing - **blocked on Q3, Q4**; D5, D6 assembler - **blocked on Q7** | - |

### Phase F - ndlink (in progress)

Exit gate: `ndlink_oracle`, `ndlink_chat`, `domains_nd500` green; every N entry measured or named.

| # | Todo | Done when |
|---|---|---|
| F1 | N8: a module without END in a file with no fast load vector | built, unit case |
| F2 | N1, N2, N5, N6, N7, N10, N11, N12: one hand-made file each on the real linker | each measured and built |
| F3 | N18, A11 leftovers (`REF_ANY`, no order marks, module boundaries, exported stack array, `APPEND-DOMAIN`, 19-letter names) | each built or named |
| F4 | The `a.out` to NRF converter (`--emit-nrf`) so the real linker links our objects | real linker makes the real `:DOM` from it |
| F5 | Build `ndlink` and its tests on Windows | `ndlink_unit` passes on Windows |
| F6 | N14 default - **blocked on Q5**; N19 - **blocked on Q6** | - |
| F7 | Later: common blocks, debug info, routine vectors, the ND-100 BRF reader and `:PROG` writer | - |

### Phase G - Tutorial and documents

| # | Todo | Done when |
|---|---|---|
| G1 | Compare our messages with the `.diag` of the 43 tutorial programs with no real output | a gate does it; differences named |
| G2 | Write the thin tutorial chapters: REAL, files, monitor calls, inline assembly, ND-100 differences | chapters with real-compiled programs |
| G3 | Redraw `docs/how-it-builds.md` as the paths are today | diagrams match the code |
| G4 | Refresh `docs/algorithms.md` numbers | done |
| G5 | The 24 missing and 7 partial comment texts of `docs/comment-audit-2026-10-12.md` 7 | all in the code |
| G6 | Publish the tutorial on GitHub Pages - **blocked on Q16** | - |

### Phase H - Editor and tools

| # | Todo | Done when |
|---|---|---|
| H1 | Run `planc-lsp` in VS Code with the extension; `.vsix`; install steps | works in an editor |
| H2 | AST step one: trivia, ranges, error nodes, round trip test | round trip passes on every source |
| H3 | Parser recovery, use lists, `planc_root` API | broken files give a tree, no crash |
| H4 | Editor features: references, rename, completion, signature help, formatting | one unit test each |
| H5 | The `planc-lint` rules not yet built | each rule with a test |
| H6 | User documentation in `docs/plugin/` | written |
| H7 | Host debugging with `#line` and gdb | a test stops on a PLANC line |
| H8 | ND-500 / ND-100 debugging - **blocked on Q18** | - |

### Phase I - Chat on three machines (on hold: XMSG)

| # | Todo | Done when |
|---|---|---|
| I1 | Emulated ND-5000 on real SINTRAN: all client commands, two clients, another user | session run, faults to `BUGS.md` |
| I2 | XMSG under nd500x (513B, 512B) - **XMSG hold** | - |
| I3 | A real ND-5000 - **needs a machine** | - |

### Phase J - Test setup and repository

| # | Todo | Done when |
|---|---|---|
| J1 | One command that runs every gate and says NOT RUN by name | script in `tools/` |
| J2 | A script that makes the private SINTRAN root from named sources | new machine needs one command |
| J3 | Move the chat measurement scripts into `tools/` | in the repo |
| J4 | One set-up page for a new machine, linked from `README.md` | written |
| J5 | The image questions Q9, Q10, Q11; the file question Q16 - **owner** | - |

## Decisions waiting for the owner

| Q | Question | Blocks |
|---|---|---|
| Q3 | Packed ranges the real compiler lays out too narrow (A19): copy the real width, or the width the values need | D8, E17 |
| Q4 | `INTEGER1 ARRAY PACKED` on the ND-100 reads without sign (A20): copy or follow the manual | E17 |
| Q5 | `ndlink` default segment numbers: 2 and 3 (nd500x) or 0 and 1 (real SINTRAN) | F6 |
| Q6 | REF/DRF/LRF with a 1-3 byte field (N19): manual or ND Linker B01 | F6 |
| Q7 | Review, commit, install the fixed `nd100-as` | E17 |
| Q8 | The word of `banc` (table says = `band`, manual 177000B) | - |
| Q9-Q11 | The image: START-SWAPPER, `PLANC-100-B-I01:PROG`, where the domains sit | J5 |
| Q12 | Inline assembly on the host: refuse for good, or a small ND-500 interpreter | A18 |
| Q13 | `docs/frontend-design.md` promises a full tree and `planc_root`: change the page or build | H3 |
| Q14 | Host value of `$TARGET-MACHINE`; option name for checked arithmetic | - |
| Q15 | `ndlink`'s own choices (own NRF reader, VERSION B / REVISION 1, LINKLOCK 0, sparse layout) | - |
| Q16 | Which Norsk Data files may stay in the repository | G6, J5 |
| Q18 | How debugging reaches the machines (emulator DAP directly or an adapter of ours) | H8 |
| Q19, Q20 | Host monitor-call handlers; who starts `ndxmsgd` | XMSG hold |
| Q22 | A host program that reads past the end of its input: stop by name (now) or give the byte 0 as nd500x does (BUGS.md H16, probes IN01, IN02) | IN01, IN02 on the host |

Answered: Q1 and Q2 - copy the real compiler (2026-10-13); Q17 - grow the AST; Q-NPL - NPL in this repository, MAC
text first; Q21 - the host prints 300 too (2026-10-14); C16 closed, the owner may fix `nd500-as`.

## Rules for this repository

- No machine-specific paths in any file. Sibling repositories are named, not located.
- A failing test names a real defect or goes into `BUGS.md`. No tolerated-failure counts.
- COPY THE REAL COMPILER (owner, 2026-10-13): proved by a probe on it; the difference with the manual written down; a
  unit case for ours and the probe's real object and output for the oracle. Not sure: refused by name with a `BUGS.md`
  entry. Every oddity of the real compiler goes into `docs/real-compiler-faults.md`.
- One todo at a time (rules in `docs/task-queue.md`).
