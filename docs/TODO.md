# TODO - the order of the work

**Next:** P1.2 (the full gate run, under way), then phase 3 C3; phase 2 waits on the owner, P1.1 on the GitHub billing.

The owner's goal: write PLANC (and NPL, MAC, assembly) in VS Code, see beside the source what it became, run it on the
ND-100, the ND-500 and the PC, and step it in a debugger. The detail of every id (A14, E7, K5 ...) is in `docs/PLAN.md`
(PLANC) and `docs/plan-npl-mac-editor.md` (NPL, MAC, the editor). This page fixes the order: the phases run top to
bottom, and inside a phase the items run top to bottom. A finished item is deleted here; its facts go to the files
above or to `docs/`.

## State (measured 2026-11-22 to 2026-11-24)

| Gate | Result |
|---|---|
| `tools/run-gates.sh --nd100` | 60 of 60 on 2026-11-23 (tree 45470ff4); on the new nd500x 58 of 60 on 2026-11-24, the 2 (BE22, T1307) pass since the Table 13 exception by `ctest -R 'e2e_nd500\|tutorial_nd500'` - no full run since (P1.2) |
| `planc_unit_tests` | 231 of 231 |
| debugger tests (`planc_dap_*`, ND-100 and ND-500) | all pass |
| nd100x ctest / nd500x ctest | 107 of 107 / 61 of 61 (2026-11-24) |
| `vscode-npl` `tests/run-tests.js` | 694 of 694 (Windows node and Linux node) |
| RetroCore ND-500 suite, both corpora in it | 2538 passed, 0 failed, 15 skipped (2026-11-24) |
| the same corpora through nd500x | 42,787 cases, 0 differ (2026-11-24) |
| VS Code suite (`tests/vscode`) | 90 of 90 (2026-11-22, before the radix work) |
| GitHub Actions | no job starts since 2026-11-23: account billing (P1.1) |

What works now: errors as you type; run on the PC, the ND-500, the ND-100 and all three; the views beside the source with
the highlighted lines; F5 debugging on the ND-100 and the ND-500 (breakpoints, steps, the call chain, Locals and Globals
with arrays, records, descriptors, BYTES, pointers and REALs, logpoints); numbers in octal by default with decimal and hex
selectable (setting `ndlang.debug.radix`, a command, the DAP request `setRadix`, the MCP tool `debug_set_radix`).

## Phase 1 - Green everywhere (first)

- [ ] P1.1 GitHub Actions (https://github.com/RetroCoreLabs/nd-lang/actions): since 2026-11-23 GitHub starts no job at
      all ("recent account payments have failed or your spending limit needs to be increased") - the owner's billing.
      The two real faults before that are fixed and checked locally: the docs site (six documents not in the site
      policy, f525cf8c) and the macOS tests (a GCC-only attribute in the `-g` C output, 3ed580e1). Left: once jobs run
      again, watch both workflows go green.
- [ ] P1.2 One full `tools/run-gates.sh --nd100` on today's nd500x (after the Table 13 exception, nd500x d5f94b2) and
      write the count in the state table.

## Phase 2 - The owner tries it (needs the owner)

- [ ] A2 The owner runs F5 in VS Code: on the ND-100 and the ND-500, through the Windows route (wsl.exe, the paths between
      the two forms; not tried), the stopped line lit in the assembly view (`asmlink.ts showStoppedLine`, not tested in
      `tests/vscode`), the radix command.
- [ ] A8 PC debugging in VS Code, by a person: `NDL: PLANC: debug on PC (gdb)` on Windows (w64devkit gdb 17.2) and Linux,
      the steps of `docs/manual-testing-vscode.md` 4.7. The command line part is built and tested (`gdb_host` ctest: stop
      on a PLANC line, call chain, two values); the VS Code session (cppdbg) has had no run yet.
- [ ] B1 The owner opens a `.PLNC` file with an error in VS Code (Problems panel), and runs "run on all three" on
      `tests/tutorial/ch02/T0201.PLNC`; then remove the old `vscode/` extension folder (its `.vsix` and `node_modules`).

## Phase 3 - What a normal program hits: the back-end gaps

- [ ] C3 ND-500: the 5 objects that differ from the real PLANC-500 G (NH01, NH02, NH04, NH06, SQ25). NH06's cause is
      found and a half-built fix is described in `docs/PLAN.md` under C3 (set relation with one side worked out first:
      the real compiler keeps it in a register and stores right side, then left side, into pool words; the register
      choice after a set compare must be measured again). Then the REAL leftovers (B3), D5 (RK19), the inline assembly
      forms still refused (D4).
- [ ] C1 PC: `r ** n` (B4; T1704 - the FPU double multiply rounding, BUGS.md H21 item 2; T1601, T1702, T1705, T1708
      pass); the programs in `tests/tutorial/HOST-OPEN`, one at a time; the missing monitor calls and handlers (A14,
      A15, A17), inline assembly (A18), T1406 (A22); T1014 on the PC runs past its storage (H23).
- [ ] C2 ND-100: REAL leftovers (B6), the INPUT forms still refused (BUGS.md D46), the message for the record-number
      INPUT/OUTPUT of an INTEGER ARRAY (D47), records and arrays behind addresses (E2b), arrays of records in routines
      (E7), routines inside routines (E10), two-bank code (E15).
- [ ] C4 The 41 tutorial programs with no output to compare. 38 the real PLANC-500 G refuses with an ERROR (the
      program is there to show the message; its .diag is the real output, checked by the unit case
      diag_text.messages_match_tutorial_without_output, T1212 open in TEXT-OPEN). 3 compile clean and still have no
      output, each traced 2026-11-23: T1404 is meant not to link (it shows the linker's message); T1308 and
      T1311 are real-compiler faults with the exact step found (real-compiler-faults.md 4.1, 4.10), so no
      changed program.
- Done when: the tutorial gates green with every open line a named BUGS.md entry; nothing a tutorial program reaches is
  refused on any machine.

## Phase 4 - Debugger leftovers

- [ ] A3 nd100x BUGS.md D5: console text sometimes never reaches SINTRAN, with or without the debugger (66 runs did not
      repeat it). The console input trace (`ND100X_INPUT_TRACE`, kept by `planc100-oracle.sh` on a failure) shows the next
      one; read it, find the cause, fix it.
- [ ] A6 Views still without contents (`docs/debug-types.md` "no text yet", `docs/BUGS.md` P5 "Still missing"):
      pointers to arrays or BYTES (measured, probe DBP1; no ND-100 program of ours holds one, BUGS.md P5 item 3); packed
      BOOLEAN parameters on the ND-500; two-dimension BYTES parameters on the ND-100 (measured, probe DBP2; our compiler
      refuses the heading); arrays of more than three dimensions; our compiler does not index a three-dimension array
      (probe DA3D holds the real output) and has no ND-100 test of one. Each needs a probe on the real compiler first.
- [ ] A7 nd500x monitor in the radix, the rest (typed numbers, disassembly operands and the main listings are done, nd500x
      1158b91): the `bp cond` text still reads numbers by C rules; the address and byte columns of the disassembly and the
      other `0x` printers in `commands.c` (domain headers, `phyladr`, `listpst`, `loadseg`); `memmap` guesses the page count
      of a paged segment (fixed 50 and 100, "Approximate") instead of reading it; an NDIX kernel init file with bare decimal
      numbers would now be read as octal (none found in the WSL home).

## Phase 5 - The editor

- [ ] B6 The same editor features in every ND language (`docs/editor-features.md`, the measured table): find references,
      rename, signature help, workspace symbols, formatting everywhere; PLANC completion and quick fixes; NPL semantic
      colouring; MAC and the MAC listing, ND-100 and ND-500 assembly, ND C: errors while typing, completion, go to
      definition, outline.
- [ ] B3 The ND-100 listing with addresses beside the PLANC (and C) source. Neither assembler prints a listing: nd500-as
      and nd100-as only write a line-to-address map with `-am`. The ND-500 listing is built from that map and the object
      (`vscode-npl/src/asmlisting.ts`). The ND-100 map is 13 lines early (on `vscode-npl/tests/data/planc/LINES.nd100-g.s`
      line 25 is at 000457 and the map gives 000457 to line 12) - needs a fix in nd100-as (`ofile.c`), not in this
      repository. Also open: the ND-500 listing for the C views, and the symbols of the object's symbol table.
- [ ] B5 The kept ND-100 SINTRAN (`planc-run --keep-machine`, ctest `planc_run_keep_100`) still differs from a fresh
      boot in the date and time a program reads; it takes BRF objects only (no PLANC-100 compile, no
      `ORACLE_INCLUDE`/`ORACLE_PUT`, no `--debug`); files written under another user are not looked for; `--terminal` on
      it was tried by hand only (LIVE1), no ctest.
- [ ] B7 Assembly hover: 13 nd500-as instructions have no section in the ND-500 Reference Manual copy (`notFound` in
      `vscode-npl/data/asm/nd500-as-table.json`); what `halt` (140200) does on a real ND-100 is not known; nd100-definitions
      has CM2 as CM1 AD1 in cpu.yaml but as CM1 ADC in radd.yaml.
- [ ] B8 The tree for the editor (H2), recovery (H3; Q13), lint rules (H5), the message table for the language server (C16).
- [ ] B9 Lessons from the tutorial programs, runnable in VS Code and later on a web page (`docs/asm-editor-study-2026-11-22.md`
      part 2); our ND-100 messages for the tutorial are held by no gate (`docs/tutorial-lessons-2026-11-22.md`).
- [ ] B10 npl, mac and planc built as WebAssembly in a CI job that runs their tests.

## Phase 6 - Messages the same as the real compilers' (fidelity)

- [ ] D1 The PLANC-100 F groups not built (K5; `docs/measurements/planc100-f-vs-g-2026-10-18.md`), each read in Ghidra
      first; FLEX90 to FLEX92. B11 and the `$*` line outside a routine (A1) from the tutorial work.
- [ ] D2 PLANC-500 G: CSX22, CSX25 to CSX29 (C2); the FIB probes after `ILLEGAL SYNTAX ":"` (C7); STD06 (C9).
- [ ] D3 The front end on the real mechanism: K2, K3, K4, UNK05, C17; LEX77 (K2-1, the macro processor).
- [ ] D4 The 13 tutorial message differences (C6), the special cases (C10), the ir.md checks (C12), the 197 doubtful rows (C13).

## Phase 7 - Linker and tools

- [ ] E1 `ndlink_unit` on Windows (F5).
- [ ] E2 B2a (EOF01 into the gates), B5 (DCL06, needs the real compiler on a CPU that is not nd500x's).
- [ ] E3 nd500x file calls as SINTRAN III (G7, its repository): T1905, T1907.
- [ ] E4 nd500-as faults C3, C5, C6, C7 (D19, pcc-nd500).
- [ ] E5 nd500x's own instruction test file (`test/nd500-conformance.json`) and RetroCore's generator have drifted: a
      full regeneration differs in 6 float divide-by-zero cases (generator wrong by 6.5.1) and drops 15,929 cases that
      only nd500x's own scripts make (FConst, Ext87). Decide one source for the file and make it regenerable.

## Phase 8 - Release and documents

- [ ] F1 nd-lang public; the rename of the repository and of `vscode-npl`; the `.vsix` files on the release; Linux and macOS
      packages (`docs/plan-npl-mac-editor.md` phases 4, 8, 9).
- [ ] F2 TSS takes nd-lang as a submodule.
- [ ] F3 PLANC user documentation (H6); NPL training chapters; the tutorial on GitHub Pages (G6, Q16).
- [ ] F4 Repository sweep (J6). The root holds two stray folders, `C:` and `C:Usersronny` (2026-10-12, not made by these
      sessions; look before deleting).

## Phase 9 - After everything else (owner 2026-11-22)

- [ ] G1 Windows, Mac and the web: npl, mac and planc inside the extension as WebAssembly; one toolchain per machine; the
      Windows route tested end to end; a web page that edits any ND language and shows its output (ideas from asm-editor,
      AGPL: no code).
- [ ] G2 Step back in the debugger (`docs/step-back-design-2026-11-22.md`; section 10 has the open questions): nd100x record
      of old values, libdap stepBack and reverseContinue, nd500x.

## Phase 10 - SIMULA: a new compiler, as documented in NDInsight

Owner, 2026-11-20. NDInsight `Developer/Languages/Application/SIMULA/` and the manuals ND-60.092.03 and ND-60208-1-EN; the
compiler is TPH SIMULA (ND 10058), ND-100 only; none of the NDInsight pages has been run on a machine.

- [ ] H1 Get the real compiler running under nd100x from floppy ND-10058O (`SIMULA-INSTALL.md`). Not verified: where the
      floppy image is, and whether it is complete.
- [ ] H2 What the real compiler writes (BRF, `:PROG` through `S-LOAD`, `:BIN`), so what ours must write.
- [ ] H3 Probes and an oracle script in `tools/oracle/`; the first slice of the language.
- [ ] H4 The ND-500: whether a real ND-500 SIMULA compiler exists in any image we have.
- Done when: written by the owner's next decision after H1 and H2.

## Parked

| Waits on | Todos |
|---|---|
| owner questions | Q3/Q4 and Q7 (E17, D8), Q6 (F6), Q13 (H3), Q16 (G6), Q9 to Q11 (J5) |
| the XMSG hold | I1, I2, E16 |
| a real ND-5000 | I3 |
| a working ND-500 / ND-5000 microcode CPU | R7 below |
| only if needed | reverse NPL, FMAC, MODULE/IMPORT/EXPORT, a closed `###` text, D9b, F7, J3 |

R7 (owner 2026-11-24) - check on a working microcode CPU every ND-500 point decided without hardware (record of each fix:
RetroCore `Emulated.Tests.ND500/docs/CORPUS-FAILURES.md`):
- Table 13 exception: a byte instruction takes the low byte of a 2-byte constant in both emulators (nd500x d5f94b2),
  against Table 13, because the real PLANC-500 G compiler writes `BY := 128` as `06 CE 00 80` (BE22, T1307);
- INCR carry: the manual contradicts itself (Appendix I says always cleared; 10.19 says set when -1 is incremented);
  both emulators follow 10.19;
- math functions giving the true value rounded once by 7.2.7, and that rule used for rounding to a whole number (INTR,
  WCONR, BYCONR, HCONR);
- the points the manual leaves open, which are not tested: C/O after a float divide by zero, ENTT as a CALL target, the
  state after SCHPAR with an illegal mode, HCONV overflow, SCOPA/SCOPT outside a string, POLY overflow at a middle step.

## Last of all: a grammar table for the NPL parser (phase 7c) - DO NOT START without the owner

Moved here by the owner on 2026-10-31: only after everything above is done, and only after a fresh count shows it is not a
huge job. Counted 2026-10-31 in `src/npl`: `stmt.inc` and `expr.inc` are 5545 of the compiler's 9716 lines; 601 `if`/`else
if` branches, 190 comments that mark a rule as measured, 156 places that report an error, 41 statement handlers for 25
statement words. Every branch must give byte-equal output again (1475 probes, 45 units). Count again before starting, and
ask the owner.
