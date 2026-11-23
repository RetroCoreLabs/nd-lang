# TODO - the order of the work

**Next:** R4 - the 2,358 ND-500 cases where nd500x and RetroCore differ, by the manual; then the owner tries debugging in
VS Code on the ND-100, the ND-500 and the PC (A2, A8).

The owner's goal: write PLANC (and NPL, MAC, assembly) in VS Code, see beside the source what it became, run it on the
ND-100, the ND-500 and the PC, and step it in a debugger. The detail of every id (A14, E7, K5 ...) is in `docs/PLAN.md`
(PLANC) and `docs/plan-npl-mac-editor.md` (NPL, MAC, the editor). This page fixes the order. A finished item is deleted
here; its facts go to the files above or to `docs/`.

## State (measured 2026-11-22 and 2026-11-23)

| Gate | Result |
|---|---|
| `tools/run-gates.sh --nd100` | 60 of 60 on 2026-11-23 (tree 45470ff4); later commits by the gates without the ND-100 part (58 of 58) |
| `planc_unit_tests` | 231 of 231 |
| debugger tests (`planc_dap_*`, ND-100 and ND-500) | all pass |
| nd100x ctest / nd500x ctest | 107 of 107 / 49 of 49 |
| `vscode-npl` `tests/run-tests.js` | 694 of 694 (Windows node and Linux node) |
| RetroCore ND-500 instruction corpus | 38,619 of 38,627 (8 open, named; was 985 failing and 2 unloadable in the morning) |
| the same corpus through nd500x | 36,269 of 38,627: 2,358 differ (R4) |
| VS Code suite (`tests/vscode`) | 90 of 90 (2026-11-22, before the radix work) |

What works now: errors as you type; run on the PC, the ND-500, the ND-100 and all three; the views beside the source with
the highlighted lines; F5 debugging on the ND-100 and the ND-500 (breakpoints, steps, the call chain, Locals and Globals
with arrays, records, descriptors, BYTES, pointers and REALs, logpoints); numbers in octal by default with decimal and hex
selectable (setting `ndlang.debug.radix`, a command, the DAP request `setRadix`, the MCP tool `debug_set_radix`).

## R - The ND-500 CPU instruction tests that fail (first)

Found 2026-11-23: RetroCore's ND-500 instruction corpus (`TestND500_Table13Constants.Comprehensive_Corpus_Failure_List`,
`TestData/JsonTests/Comprehensive`, 226 files) failed in silence: the test asserted nothing while 985 cases failed. It now
fails on any failing case; 8 are open, each named in RetroCore `Emulated.Tests.ND500/docs/CORPUS-FAILURES.md`. The
manuals are the evidence, not the microcode (owner 2026-11-23).

- [ ] R1 The 8 open cases: F acos 0.5 (4; the true value lies between two words, the manual gives no rounding rule) and
      F atan 0.5 (4; one last bit above the true value in both emulators - every step rounds correctly, the extra bit is
      the algorithm's own error at 23 bits: a tie in one step plus the F constant pi/6; removing it means changing the
      algorithm, which is the owner's decision).
- [ ] R2 The corpus's expected values came from an emulator; each instruction family gets its values checked against
      ND-05.009.4 (the acos/atan check tool `Emulated.Tests.ND500/tools/nd500_true_value.py` is one way).
- [ ] R5 The corpus test is `[Explicit]` (about 5.5 minutes), so the normal test run skips it: decide how it runs every time.
- [ ] R4 nd500x on the same 38,627 cases (its `test_conformance --file F --continue`): 2,358 differ from RetroCore.
      Each group to be decided by ND-05.009.4, then fixed in the emulator that is wrong (with the corpus run before and
      after in both):
      A ST bit 1 (privileged instructions allowed) set in 1,278 cases - nd500x resets with it set (`src/cpu/cpu.c`),
      RetroCore with it clear; B CALLG 108 (nd500x traps: instruction sequence); C P=: 108 (the case sets `p` and `pc`
      apart, nd500x has one register - corpus or runner); D TEMM1=:/TEMM2=: 216 (reset value FFFFFFFF against 0);
      E SFILL/SFILLN 192 (nd500x sets descriptor range); F SMOVE/SMOVN of F elements 308 (nd500x copies 1 byte of 4);
      G SSKIP/SCHPAR 72 (Z/S); H ADD/PSUM 25 (carry); I HCONV 5 (S); J F SWAP of registers 24; K INTR 0.5 4 (the
      rounding of a half); L ENTT/RETT 10 (nd500x writes extra trap data); BMOVE prints "Invalid data type 4" 280 times
      and still passes.

## A - Finish the debugger and hand it over (now)

- [ ] A2 The owner runs F5 in VS Code: on the ND-100 and the ND-500, through the Windows route (wsl.exe, the paths between
      the two forms; not tried), the stopped line lit in the assembly view (`asmlink.ts showStoppedLine`, not tested in
      `tests/vscode`), the radix command.
- [ ] A3 nd100x BUGS.md D5: console text sometimes never reaches SINTRAN, with or without the debugger (66 runs did not
      repeat it). The console input trace (`ND100X_INPUT_TRACE`, kept by `planc100-oracle.sh` on a failure) shows the next
      one; read it, find the cause, fix it.
- [ ] A6 Views still without contents (`docs/debug-types.md` "no text yet", `docs/BUGS.md` P5 "Still missing"):
      pointers to arrays or BYTES (measured, probe DBP1; no ND-100 program of ours holds one, and the ND-500 oracle
      did not run programs on 2026-11-23, BUGS.md P5 item 3); packed BOOLEAN parameters on the ND-500; two-dimension
      BYTES parameters on the ND-100 (measured, probe DBP2; our compiler refuses the heading); arrays of more than three
      dimensions; our compiler does not index a three-dimension
      array (probe DA3D holds the real output) and has no ND-100 test of one. Each needs a probe on the real compiler
      first.
- [ ] A7 nd500x monitor in the radix, the rest (typed numbers, disassembly operands and the main listings are done, nd500x
      1158b91): the `bp cond` text still reads numbers by C rules; the address and byte columns of the disassembly and the
      other `0x` printers in `commands.c` (domain headers, `phyladr`, `listpst`, `loadseg`); `memmap` guesses the page count
      of a paged segment (fixed 50 and 100, "Approximate") instead of reading it; an NDIX kernel init file with bare decimal
      numbers would now be read as octal (none found in the WSL home).
- [ ] A8 PC debugging in VS Code, by a person: `NDL: PLANC: debug on PC (gdb)` on Windows (w64devkit gdb 17.2) and Linux, the steps of `docs/manual-testing-vscode.md` 4.7. The command line part is built and tested (`gdb_host` ctest: stop on a PLANC line, call chain, two values); the VS Code session (cppdbg) has had no run yet.

## B - The editor

- [ ] B1 The owner opens a `.PLNC` file with an error in VS Code (Problems panel), and runs "run on all three" on
      `tests/tutorial/ch02/T0201.PLNC`; then remove the old `vscode/` extension folder (its `.vsix` and `node_modules`).
- [ ] B3 The ND-100 listing with addresses beside the PLANC (and C) source. Neither assembler prints a listing (read in their
      source, run 2026-11-23): nd500-as and nd100-as only write a line-to-address map with `-am`. The ND-500 listing is
      built from that map and the object (`PLANC: show ND-500 listing beside`, `vscode-npl/src/asmlisting.ts`). The ND-100
      map cannot be used: on `vscode-npl/tests/data/planc/LINES.nd100-g.s` (`nd100-as -u -am`) the first instruction, line
      25, is at 000457 (behind 301+1+1 words of `.space`), and the map gives 000457 to line 12, a label line; the rows checked by hand
      (lines 25, 31, 38, 44, 49) are all 13 lines early. Needs a fix in nd100-as (`ofile.c`, the line number it writes) - not in this
      repository. Also open: the ND-500 listing for the C views (`C: show ND-500 assembly beside`), and the symbols of
      the object's symbol table (the listing shows the labels of the source lines only).
- [ ] B5 The kept ND-100 SINTRAN (`planc-run --keep-machine`, ctest `planc_run_keep_100`) still differs from a fresh
      boot in the date and time a program reads (the clock counts instructions; a fresh boot gives every run the same
      time); it takes BRF objects only (no PLANC-100 compile, no `ORACLE_INCLUDE`/`ORACLE_PUT`, no `--debug`); files a
      program writes under another user than the one it runs as are not looked for; `--terminal` on it was tried by
      hand only (LIVE1, the same `NUMBER? 2142`), no ctest.
- [ ] B6 The same editor features in every ND language (`docs/editor-features.md`, the measured table): find references,
      rename, signature help, workspace symbols, formatting everywhere; PLANC completion and quick fixes; NPL semantic
      colouring; MAC and the MAC listing, ND-100 and ND-500 assembly, ND C: errors while typing, completion, go to
      definition, outline.
- [ ] B7 Assembly hover: 13 nd500-as instructions have no section in the ND-500 Reference Manual copy (`notFound` in
      `vscode-npl/data/asm/nd500-as-table.json`: `if><go`, `if>>=go`, `if<<=go`, `a1=:`..`e4=:`, `wdus`, `ps:=`); what
      `halt` (140200) does on a real ND-100 is not known (no manual lists it); nd100-definitions has CM2 as CM1 AD1 in
      cpu.yaml but as CM1 ADC in radd.yaml.
- [ ] B8 The tree for the editor (H2), recovery (H3; Q13), lint rules (H5), the message table for the language server (C16).
- [ ] B9 Lessons from the tutorial programs, runnable in VS Code and later on a web page (`docs/asm-editor-study-2026-11-22.md`
      part 2); our ND-100 messages for the tutorial are held by no gate (`docs/tutorial-lessons-2026-11-22.md`).
- [ ] B10 npl, mac and planc built as WebAssembly in a CI job that runs their tests.

## C - What a normal program hits: the back-end gaps

- [ ] C1 PC: `r ** n` (B4; T1704 - the FPU double multiply rounding, BUGS.md H21 item 2; T1601, T1702, T1705, T1708 pass); the programs in
      `tests/tutorial/HOST-OPEN`, one at a time; the missing monitor calls and handlers (A14, A15, A17), inline assembly
      (A18), T1406 (A22).
- [ ] C2 ND-100: REAL leftovers (B6), the INPUT forms still refused (BUGS.md D46), the message for the record-number
      INPUT/OUTPUT of an INTEGER ARRAY (D47), records and arrays behind addresses (E2b), arrays of records in routines
      (E7), routines inside routines (E10), two-bank code (E15).
- [ ] C3 ND-500: REAL leftovers (B3), D5 (RK19), the inline assembly forms still refused (D4), the 5 objects that differ
      (NH01, NH02, NH04, NH06, SQ25).
- [ ] C4 The 41 tutorial programs with no output to compare. 38 the real PLANC-500 G refuses with an ERROR (the
      program is there to show the message; its .diag is the real output, checked by the unit case
      diag_text.messages_match_tutorial_without_output, T1212 open in TEXT-OPEN). 3 compile clean and still have no
      output, each traced 2026-11-23: T1404 is meant not to link (it shows the linker's message); T1308 and
      T1311 are real-compiler faults with the exact step found (real-compiler-faults.md 4.1, 4.10), so no
      changed program; T1014 now ends and has its output (nd500x ENTS fixed from the microcode, BUGS.md P7).
      Left: P7 - commit the nd500x ENTS/ENTSN change.
- Done when: the tutorial gates green with every open line a named BUGS.md entry; nothing a tutorial program reaches is
  refused on any machine.

## D - Messages the same as the real compilers' (fidelity)

- [ ] D1 The PLANC-100 F groups not built (K5; `docs/measurements/planc100-f-vs-g-2026-10-18.md`), each read in Ghidra first;
      FLEX90 to FLEX92. B11 and the `$*` line outside a routine (A1) from the tutorial work.
- [ ] D2 PLANC-500 G: CSX22, CSX25 to CSX29 (C2); the FIB probes after `ILLEGAL SYNTAX ":"` (C7); STD06 (C9).
- [ ] D3 The front end on the real mechanism: K2, K3, K4, UNK05, C17; LEX77 (K2-1, the macro processor).
- [ ] D4 The 13 tutorial message differences (C6), the special cases (C10), the ir.md checks (C12), the 197 doubtful rows (C13).

## E - Linker and tools

- [ ] E1 `ndlink_unit` on Windows (F5).
- [ ] E2 B2a (EOF01 into the gates), B5 (DCL06, needs the real compiler on a CPU that is not nd500x's).
- [ ] E3 nd500x file calls as SINTRAN III (G7, its repository): T1905, T1907.
- [ ] E4 nd500-as faults C3, C5, C6, C7 (D19, pcc-nd500).

## F - Release and documents

- [ ] F1 nd-lang public; the rename of the repository and of `vscode-npl`; the `.vsix` files on the release; Linux and macOS
      packages (`docs/plan-npl-mac-editor.md` phases 4, 8, 9).
- [ ] F2 TSS takes nd-lang as a submodule.
- [ ] F3 PLANC user documentation (H6); NPL training chapters; the tutorial on GitHub Pages (G6, Q16).
- [ ] F4 Repository sweep (J6). The root holds two stray folders, `C:` and `C:Usersronny` (2026-10-12, not made by these
      sessions; look before deleting).

## G - After everything else (owner 2026-11-22)

- [ ] G1 Windows, Mac and the web: npl, mac and planc inside the extension as WebAssembly; one toolchain per machine; the
      Windows route tested end to end; a web page that edits any ND language and shows its output (ideas from asm-editor,
      AGPL: no code).
- [ ] G2 Step back in the debugger (`docs/step-back-design-2026-11-22.md`; section 10 has the open questions): nd100x record
      of old values, libdap stepBack and reverseContinue, nd500x.

## H - SIMULA: a new compiler, as documented in NDInsight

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
| only if needed | reverse NPL, FMAC, MODULE/IMPORT/EXPORT, a closed `###` text, D9b, F7, J3 |

## Last of all: a grammar table for the NPL parser (phase 7c) - DO NOT START without the owner

Moved here by the owner on 2026-10-31: only after everything above is done, and only after a fresh count shows it is not a
huge job. Counted 2026-10-31 in `src/npl`: `stmt.inc` and `expr.inc` are 5545 of the compiler's 9716 lines; 601 `if`/`else
if` branches, 190 comments that mark a rule as measured, 156 places that report an error, 41 statement handlers for 25
statement words. Every branch must give byte-equal output again (1475 probes, 45 units). Count again before starting, and
ask the owner.
