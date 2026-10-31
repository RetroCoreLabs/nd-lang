# TODO - the order to get NPL, MAC and PLANC done

The detail of every todo is in `docs/PLAN.md` (PLANC, ids A to K) and `docs/plan-npl-mac-editor.md` (NPL, MAC, the editor,
phases 1 to 11). This page only fixes the order. What the files fix: phase K is next for PLANC (`docs/PLAN.md`, "Next"),
and nd-lang goes public only when PLANC, NPL and MAC are done, the TSS switch after that (`docs/plan-npl-mac-editor.md`
phases 6 and 8). The order between those is the owner's to change. A finished step is deleted here; its facts go to the files above.

## State (2026-10-31)

| Gate | Result | Measured |
|---|---|---|
| NPL probes | 1475 equal, `OPEN` empty | 2026-10-31 |
| NPL SINTRAN units | 45 of 45; version J 23 of 23 with a real text | 2026-10-31 |
| MAC | `mac_unit` 770, `mac_brf` 622 of 622 | 2026-10-31 |
| PLANC | the gate table of `docs/PLAN.md` | 2026-10-21, not rerun since |

## Step 1 - Close NPL and MAC

- [x] Commit the NPL work (d03dd0a7, 2026-10-31).
- [x] The MAC and NPL lines in the gate table of `docs/PLAN.md` (eee316f7).
- [x] The grammar table for NPL (phase 7c): moved to the end, step 9 (owner, 2026-10-31).

## Step 2 - PLANC front end on the real mechanism (`docs/PLAN.md` phase K)

- [ ] Run the PLANC gates once (`tools/run-gates.sh --nd100`) so the start numbers are measured, not copied.
- [ ] K2 the scanner leftovers.
- [ ] K3 the statement level.
- [ ] K4 declarations and expressions.
- [ ] K5 where PLANC-100 F differs from G.
- Done when: every part of `src/fe` stands for a routine of the real compiler read at its address; the 681 message probes and
  the byte tests still pass.

## Step 3 - PLANC messages (`docs/PLAN.md` phase C)

- [ ] C16 one message table, C17 the real lexers.
- [ ] C2, C7, C9 the probe groups.
- [ ] C6 the 13 tutorial messages.
- [ ] C10, C12, C13 the special cases and the doubtful rows.
- Done when: `tests/oracle/TEXT-OPEN` and `tests/tutorial/TEXT-OPEN` are empty, or each line is a `BUGS.md` entry.

## Step 4 - PLANC back ends and linker (`docs/PLAN.md` phases D, E, F)

- [ ] D5, D4, D8 (ND-500).
- [ ] E2b, E7, E10, E15 (ND-100).
- [ ] F5 ndlink on Windows.
- Done when: `e2e_nd100` green with every measured form built; nothing a real program reaches is refused on the ND-500; the
  ndlink gates green.

## Step 5 - PLANC on the host and REAL (`docs/PLAN.md` phases A, B)

- [ ] A14, A15, A17 the monitor calls and handlers; A18 inline assembly on the host; A22 T1406.
- [ ] B2a EOF01 into the gates; B5 the DCL06 trap.
- [ ] B3, B4, B6 REAL on the ND-500, the host and the ND-100.
- Done when: `tutorial_host` green; T1601 passes on the ND-500 and the host.

## Step 6 - Release

- [ ] nd-lang public; the rename of the repository and of `vscode-npl` (`docs/plan-npl-mac-editor.md` phases 8, 9).
- [ ] TSS takes nd-lang as a submodule (phase 6, five steps).
- [ ] The `.vsix` files on the release (phase 4).
- Done when: a fresh `--recurse-submodules` clone of TSS passes `make golden`.

## Step 7 - One editor for the three languages

- [ ] One extension, the task provider, the per-platform packages (phase 9).
- [ ] PLANC in the editor: H1 to H5 (`docs/PLAN.md`), compile and run from the editor (phase 4b).
- [ ] The debugger: phase 4c, then H7 and E18.
- [ ] Polish: phases 3 and 11.
- Done when: a fresh VS Code with only the `.vsix` compiles, assembles and runs a probe (phase 9 gate).

## Step 8 - Documents

- [ ] NPL training: the `@LIB`/`@ELIB` and real-time and BRF chapters, then a reading by a newcomer (phase 10).
- [ ] PLANC user documentation (H6).

## Parked

| Waits on | Todos |
|---|---|
| owner questions | Q3/Q4 and Q7 (E17), Q6 (F6), Q16 (G6), Q18 (H8), Q9 to Q11 (J5) |
| the XMSG hold | I1, I2, E16 |
| a real ND-5000 | I3 |
| another repository | D19 (nd500-as), G7 (nd500x), the nd500x map loader, the libsymbols drive letter |
| only if needed | reverse NPL, FMAC, MODULE/IMPORT/EXPORT, a closed `###` text, D9b, F7, J3, J6 |

## Step 9 - Last of all: a grammar table for the NPL parser (phase 7c) - DO NOT START without the owner

Moved here by the owner on 2026-10-31: only after everything above is done, and only after a fresh count shows it is not a huge
job. Counted 2026-10-31 in `src/npl`: `stmt.inc` and `expr.inc` are 5545 of the compiler's 9716 lines; they hold 601 `if`/`else if`
branches, 190 comments that mark a rule as measured, 156 places that report an error and 41 statement handlers for 25 statement
words. A table would replace most of that, and every branch must give byte-equal output again (1475 probes, 45 units). By that
count it is a large job: count again before starting, and ask the owner.
