# TODO - the order of the work

**Next:** A1 - the full gate run with the ND-100 part (`tools/run-gates.sh --nd100`).

The owner's goal: write PLANC (and NPL, MAC, assembly) in VS Code, see beside the source what it became, run it on the
ND-100, the ND-500 and the PC, and step it in a debugger.

This page is the one order of work (owner, 2026-12-12). The phases run A to F, and inside a phase the items run top to
bottom. Each item names its row in `docs/PLAN.md` (PLANC) or `docs/plan-npl-mac-editor.md` (NPL, MAC, the editor); the
detail lives in that row, not here. A finished item is deleted here.

The modern SINTRAN (sintranx), its XMSG/COSMOS work and the emulator side have their own plan, in phases, in the
sintranx repository: `src/docs/PLAN.md`. Since 2026-12-03 this repository does the languages only.

## State (each row dated)

Measured 2026-12-12 on a Debug build of the working tree, with other sessions' uncommitted changes in it. The counts of
each gate are in `docs/PLAN.md` "Where it stands".

| Gate | Result |
|---|---|
| `tools/run-gates.sh` (without `--nd100`) | 2026-12-12: 66 of 73 groups passed; 3 NOT RUN (the `.snx` groups, `WASI_SDK` not set); 3 failed: `tutorial_nd500` (T1804), `bytes_nd500` (ASP86), `moncall_nd500` (all 18 probes failed at the link step); `realnrf_nd500` was stopped after 59 minutes without an end. 67 of 67 on 2026-12-05 |
| `tools/run-gates.sh --nd100` | 60 of 60 on 2026-11-28 (tree e0519a9c, nd500x with the Table 13 exception); A1 |
| `planc_unit_tests` | 254 of 254 (2026-12-12) |
| NPL and MAC ctest groups (`npl_unit`, `npl_grammar`, `mac_grammar`, `npl_tutorial`, `npl_lsp_unit`, `mac_unit`, `mac_brf`) | 7 of 7 (2026-12-12) |
| debugger tests (`planc_dap_*`, ND-100 and ND-500) | all 25 passed (2026-12-12) |
| nd100x ctest / nd500x ctest | 107 of 107 / 61 of 61 (2026-11-24) |
| `vscode-npl` `tests/run-tests.js` | 855 checks, 0 failed, Linux node, with the tools of this build (2026-12-12; the ND-500, ND-100, WebAssembly and nd100x debug parts not run: no emulator paths given). With the repository's own `build/` it gave 4 failed: that build's `libplanc.a` is built with the address sanitizer and does not link |
| RetroCore ND-500 suite, both corpora in it | 2538 passed, 0 failed, 15 skipped (2026-11-24) |
| the same corpora through nd500x | 42,787 cases, 0 differ (2026-11-24) |
| VS Code suite (`tests/vscode`) | 90 of 90 (2026-11-22, before the radix work) |
| GitHub Actions | build (Linux, Windows, macOS, WASI, VS Code extension) and docs site green on 2026-11-28; the repository is public since that day (owner) |

What works now: errors as you type; run on the PC, the ND-500, the ND-100 and all three; the views beside the source with
the highlighted lines; F5 debugging on the ND-100 and the ND-500 (breakpoints, steps, the call chain, Locals and Globals
with arrays, records, descriptors, BYTES, pointers and REALs, logpoints); numbers in octal by default with decimal and hex
selectable (setting `ndlang.debug.radix`, a command, the DAP request `setRadix`, the MCP tool `debug_set_radix`).

## A - Trust and tidiness

- [ ] A1 Full gate run with the ND-100 part: `tools/run-gates.sh --nd100` (last run 2026-11-28).
- [ ] A2 Every status table (`docs/PLAN.md`, this page, `README.md`) measured and dated; stale "Next" lines fixed.
      Done 2026-12-12 for the numbers in the tables below and in PLAN.md "Where it stands"; rows not run that day keep
      their old date and are re-measured with A1.
- [ ] A3 Docs cleanup: the list at the end of this page; nothing is deleted or moved without the owner's yes.
- [ ] A4 README rewrite (done 2026-12-12; the owner reads it).

## B - Front end exact

- [ ] B1 K4 - dispatch on the real statement table and symbol kinds ([PLAN.md](PLAN.md) row K4).
- [ ] B2 C13 - the doubtful-point rows of `docs/spec/` (42 rows left; PLAN.md row C13).
- [ ] B3 C7 - the last type-word case, FIB23 on PLANC-100 F (PLAN.md row C7).
- [ ] B4 K5 - PLANC-100 F against G for the ND-100 target (PLAN.md row K5).
- [ ] B5 C17 part 2 - the real scanners (PLAN.md row C17).

## C - Back ends complete

- [ ] C1 ND-100 REAL and REAL8: what is still refused by name (PLAN.md rows B3 and B6).
- [ ] C2 E10 - ND-100 routines inside routines and FOR forms still refused (PLAN.md row E10).
- [ ] C3 D4 - the inline assembly forms still refused by name (PLAN.md row D4).
- [ ] C4 PLAN.md row B4 - REAL on the host, what is left (`r ** n` where the result needs rounding).
- [ ] C5 PLAN.md row B5 - the real compiler's trap on DCL06.

## D - End goal: the chat compiled by ours

- [ ] D1 The chat client and server compiled by ours run on the host, the emulated ND-5000 and a real ND-5000. Waits
      for the owner to lift the XMSG hold (PLAN.md row I2).

## E - The editor, and the owner trying it

- [ ] E1 H1 - the owner installs the `.vsix` and opens a `.PLNC` file with an error (PLAN.md row H1).
- [ ] E2 H7 - the owner runs PC debugging (gdb) in VS Code on Windows and Linux (PLAN.md row H7).
- [ ] E3 H8 - the owner runs F5 on the ND-100 and the ND-500 in VS Code (PLAN.md row H8).
- [ ] E4 H9 - the owner runs "run on all three" on `tests/tutorial/ch02/T0201.PLNC` (PLAN.md row H9).
- [ ] E5 H2 - the tree for the editor, step one (PLAN.md row H2).
- [ ] E6 H5 - the `planc --lint` rules not yet built (PLAN.md row H5).
- [ ] E7 H6 - user documentation (PLAN.md row H6).

## F - Later

- [ ] F1 Q15 - `ndlink`'s own choices (PLAN.md row Q15).
- [ ] F2 Q14 - option name for checked arithmetic (PLAN.md row Q14).
- [ ] F3 D19 - `nd500-as` C3, C5, C6, C7 in pcc-nd500 (PLAN.md row D19).
- [ ] F4 E17 - commit the fixed nd100-as in its repository (PLAN.md row E17).
- [ ] F5 F7 - common blocks, debug info, routine vectors, the ND-100 BRF reader and `:PROG` writer (PLAN.md row F7).

## How it scales out

Work runs in lanes split by the files they touch, so two agents never edit the same file:

| Lane | Files |
|---|---|
| parser | `src/fe/parse.c`, `src/fe/stmt.c` |
| language rules | `docs/spec/`, the probes in `tests/oracle*` |
| ND-100 back end | `src/fe/lower.c`, `src/be-nd100/`; one user of the ND-100 emulator at a time |
| ND-500 back end | `src/be-nd500/emit.c`, `src/fe/asm500*.inc` |
| host | `runtime/` |
| docs | `docs/` |

## Not placed in A-F yet (old TODO items, kept for the owner to place)

These were in this page before 2026-12-12 and are not covered by an item above. They are kept as they were written.

- Debugger: nd100x BUGS.md D5 (console text sometimes never reaches SINTRAN; the trace `ND100X_INPUT_TRACE` shows the
  next one). Views still without contents (`docs/debug-types.md` "no text yet", BUGS.md P5 "Still missing"). nd500x
  monitor in the radix, the rest (`bp cond`, the `0x` printers in `commands.c`, `memmap` page count, NDIX init files).
- Host: the programs in `tests/tutorial/HOST-OPEN`; the missing monitor call handlers (A17); inline assembly refused on
  the host (BUGS.md A1); T1406 (A22); T1014 on the PC runs past its storage (H23).
- ND-100: the INPUT forms still refused (BUGS.md D46), rows of bits (D8).
- Editor: the same editor features in every ND language (`docs/editor-features.md`); the ND-100 listing with addresses
  beside the source (`vscode-npl/src/asmlisting.ts`, needs the fixed nd100-as installed); the kept ND-100 SINTRAN
  (`planc-run --keep-machine`) date/time, BRF-only and `--terminal` gaps; assembly hover gaps (13 nd500-as instructions
  without a manual section, `halt` 140200, CM2 in nd100-definitions); recovery (H3; Q13), the message table for the
  language server (C16); lessons from the tutorial programs (`docs/asm-editor-study-2026-11-22.md` part 2,
  `docs/tutorial-lessons-2026-11-22.md`); npl, mac and planc built as WebAssembly in a CI job.
- Fidelity: FLEX90 to FLEX92; B11 and the `$*` line outside a routine (A1); K2, K3, UNK05; LEX77 (K2-1); T1212
  (BUGS.md T17).
- Linker and tools: B2a (EOF01 into the gates); nd500x's `test/nd500-conformance.json` is a fresh export of RetroCore's
  generator since 2026-12-12 (nd500x 4b4cf49); left: retire the two Python case scripts when the owner says so; `.snx`
  runtime for `wasm32` (`docs/snx-format.md`).
- Release: the rename of the repository and of `vscode-npl`, the `.vsix` files on the release, Linux and macOS packages
  (`docs/plan-npl-mac-editor.md` phases 4, 8, 9); TSS takes nd-lang as a submodule; NPL training chapters; the manual
  text out of the repository (G6); repository sweep (J6; a stray folder `C:` in the root, look before deleting).
- After everything else (owner 2026-11-22): npl, mac and planc inside the extension as WebAssembly, one toolchain per
  machine, a web page that edits any ND language; step back in the debugger (`docs/step-back-design-2026-11-22.md`).
- SIMULA (owner 2026-11-20): get the real TPH SIMULA compiler (ND 10058) running under nd100x from floppy ND-10058O;
  what it writes; probes and an oracle script; whether an ND-500 SIMULA exists. NDInsight
  `Developer/Languages/Application/SIMULA/`.
- Parked: owner questions Q9 and Q11 (the image), J3 (which chat scripts to keep); the XMSG hold: I1, I2, E16; a real
  ND-5000: I3; only if needed: reverse NPL, FMAC, MODULE/IMPORT/EXPORT, a closed `###` text, D9b.
- R7 (owner 2026-11-24), waits on a working ND-500/ND-5000 microcode CPU - check there every ND-500 point decided without
  hardware (record of each fix: RetroCore `Emulated.Tests.ND500/docs/CORPUS-FAILURES.md`): the Table 13 exception (a byte
  instruction takes the low byte of a 2-byte constant in both emulators, nd500x d5f94b2, because the real PLANC-500 G
  writes `BY := 128` as `06 CE 00 80`, BE22, T1307); INCR carry (Appendix I says always cleared, 10.19 says set when -1 is
  incremented; both emulators follow 10.19); math functions rounded once by 7.2.7 and that rule for INTR, WCONR, BYCONR,
  HCONR; the points the manual leaves open (C/O after a float divide by zero, ENTT as a CALL target, SCHPAR with an
  illegal mode, HCONV overflow, SCOPA/SCOPT outside a string, POLY overflow at a middle step).
- Last of all, DO NOT START without the owner: a grammar table for the NPL parser. Counted 2026-10-31 in `src/npl`:
  `stmt.inc` and `expr.inc` are 5545 of the compiler's 9716 lines; 601 `if`/`else if` branches; every branch must give
  byte-equal output again (1475 probes, 45 units). Count again before starting, and ask the owner.

## A3 - docs that may go (for the owner; nothing deleted or moved)

Read 2026-12-12: every `docs/*.md` at the top level (51 files). "Linked from" is a `git grep` of the file name, not
counting the file itself and `docs/BUGS.md`; `tools/gen_docs_site.py` lists most docs for the site and must be updated
with any removal.

Belongs to another repository (sintranx, ndmonlib; since 2026-12-03 nd-lang does languages only):

| File | What it is | Linked from |
|---|---|---|
| `analysis-cosmos-xmsg-placement.md` | where the COSMOS client and XMSG kernel live (2026-12-11) | gen_docs_site.py |
| `analysis-shell-commands.md` | one set of commands for the three shells (2026-12-02) | plan-many-cpus.md, gen_docs_site.py |
| `analysis-sintran-dates.md` | SINTRAN date limits in ndmonlib (2026-12-02) | 3 measurements, gen_docs_site.py |
| `analysis-sintranx-os-direction.md` | sintranx as an operating system (2026-12-11) | gen_docs_site.py |
| `analysis-tools-as-snx.md`, `analysis-tools-as-snx-review.md` | our tools as `.snx` programs, and its review (2026-12-11) | each other, os-direction, gen_docs_site.py |
| `cosmos-coverage.md` | COSMOS user functions in sintranx; has its own Next line | 3 measurements, not-implemented-stops.md |
| `design-nd100-monitor-frontend.md` | ndmonlib ND-100 front end, built 2026-11-30 | plan-monitor-calls.md, 1 measurement, gen_docs_site.py |
| `file-rights-xat-analysis.md` | file rights in ndmonlib (2026-12-01); not committed yet | 1 measurement, gen_docs_site.py |
| `not-implemented-stops.md` | stops in sintranx/ndmonlib/nd100x/nd500x; the owner put it here 2026-12-09 | several measurements |
| `plan-crash-dump.md` | crash dumps, next step is sintranx's | 2 measurements, plan-many-cpus.md, gen_docs_site.py |
| `plan-many-cpus.md` | several programs in one process (sintranx) | 1 measurement, plan-scheduler.md, gen_docs_site.py |
| `plan-modern-sintran.md` | the first sintranx plan (2026-12-01); its repository exists now | analysis-shell-commands.md, plan-scheduler.md, gen_docs_site.py |
| `plan-moncall-tests.md` | monitor call tests on four lanes | 2 measurements, plan-monitor-calls.md, `tests/moncall` |
| `plan-monitor-calls.md` | monitor calls on three machines (ndmonlib) | design-nd100-monitor-frontend.md, several measurements |
| `plan-ndmonlib-file-layer.md` | ndmonlib shared file layer | gen_docs_site.py |
| `plan-scheduler.md` | scheduler for ndmonlib and sintranx | gen_docs_site.py |
| `plan-sintran-state.md` | SINTRAN state records for the shells | 2 measurements, 3 plans, gen_docs_site.py |
| `plan-xmsg-library.md` | XMSG C library in two layers | gen_docs_site.py |
| `plan-sintran-commands.md` | one section per SINTRAN command (CLAUDE.md names it here; another session edits it) | PLAN.md, gen_docs_site.py |
| `sintran-commands-manual-differences.md` | SINTRAN commands vs the manual; already staged for deletion by another session | plan-sintran-commands.md, gen_docs_site.py |

One-off or finished (handoffs, audits, studies, task queues):

| File | What it is, why it may go | Linked from |
|---|---|---|
| `handoff-2026-10-13.md` | handoff of 2026-10-13; its Next points at a plan phase that no longer exists | PLAN.md, 3 files in `docs/agent-briefs/` |
| `task-queue.md` | how agent cards were run (2026-10-14), one-off working rules | PLAN.md, handoff-2026-10-13.md, gen_docs_site.py |
| `comment-audit-2026-10-12.md` | one-off audit of comments | PLAN.md, real-compiler-faults.md, `src/be-nd100/emit100.c` |
| `repo-hygiene.md` | one-off measure of 2026-10-13; Next waits on Q16 | PLAN.md, handoff, setup-new-machine.md, gen_docs_site.py, `tools/run-gates.sh` |
| `mac-c-move-plan.md` | plan to move mac-c from TSS (2026-10-15); `src/mac` is here now | CMakeLists.txt, plan-npl-mac-editor.md, `src/mac/Makefile`, gen_docs_site.py |
| `ndinsight-format-review.md`, `ndinsight-doc-fixes.md` | review of NDInsight format docs (2026-10-12); Next is an owner commit in NDInsight | `docs/be-nd100`, `docs/ndlink`, `src/brf`, `tools/oracle/docfacts`, e2e_nd100.c |
| `formats-code-map.md` | map of format code, 2026-10-12, not updated since | ndinsight-format-review.md, gen_docs_site.py |
| `analysis-q1-masks.md`, `analysis-q2-for-limit.md` | analyses of 2026-10-13 waiting for an owner pick | `docs/be-nd500/byte-differences.md`; Q2 also PLAN.md, real-compiler-faults.md |
| `asm-editor-study-2026-11-22.md` | study of another editor | TODO.md, step-back design |
| `step-back-design-2026-11-22.md` | design study for step back (item kept above) | TODO.md |
| `tutorial-lessons-2026-11-22.md` | open items from the tutorial on 2026-11-22, not re-checked | TODO.md |

Screen library (`screen-library-analysis.md`, `screen-library-design.md`) and `snx-format.md` are language work
(PLANC library, `.snx` output) and are linked from code in `runtime/`; not on the list.
