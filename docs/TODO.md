# TODO - the order of the work, quickest value first

The owner's goal (2026-11-02): write PLANC in VS Code and see what the program prints on the ND-100, the ND-500 and the PC
(x86, through the host back end). So the editor and "run it" come first; the compiler's remaining gaps follow in the order a
real program meets them; matching the real compiler's message texts to the last word comes after that.

The detail of every id (A14, E7, K5 ...) is in `docs/PLAN.md` (PLANC) and `docs/plan-npl-mac-editor.md` (NPL, MAC, the
editor, phases 1 to 11). This page fixes the order. A finished item is deleted here; its facts go to the files above.

## State (2026-11-02)

| Gate | Result | Measured |
|---|---|---|
| PLANC gates (`tools/run-gates.sh --nd100`) | 28 of 28 | 2026-11-02 |
| PLANC gates without the ND-100 part (`tools/run-gates.sh`) | 30 of 30, with `planc_run`, `planc_run_500`, `planc_run_100` | 2026-11-02 |
| `npm test` in `vscode-npl` | 385 checks, 1 red (BUGS.md P1, NPL, not PLANC) | 2026-11-02 |
| `planc_unit_tests` | 216 of 216; message texts 1683 match, 1 open (LEX77) | 2026-11-02 |
| PLANC-100 F probes FS[WXYZ] | 36 of 36 equal (K5-1 built) | 2026-11-02 |
| NPL probes | 1475 equal, `OPEN` empty | 2026-10-31 |
| MAC | `mac_unit` 770, `mac_brf` 622 of 622 | 2026-10-31 |

What exists today for the editor and for running a program (read 2026-11-02 from the tree):

- `vscode-npl` (0.4.3, "ND Languages"): NPL has the language server, tasks, run and debug; PLANC has only colouring and
  hover help for keywords. `bin/win32-x64` carries `npl.exe` and `mac.exe`, no `planc`.
- `vscode/` (PLANC 0.1.0): an older, separate extension that starts `planc --lsp` for the Problems panel. Not merged.
- `planc` options: `--target 100|500`, `--emit c`, `-g`, `--lsp`, `--lint`, `--grammar`.
- Running a program is done today only inside the test programs: `e2e_nd500` (planc, ndlink, nd500x with a SINTRAN root),
  `e2e_host` (planc `--emit c`, the C compiler, `runtime/` libplanc), `e2e_nd100` (planc, aout2brf, the real BRF-LINKER
  under SINTRAN on nd100x). For the PC, `planc-run` does it now (phase 2).
- The emulators and the SINTRAN root are in the WSL here (`tools/run-gates.sh` names them); nd100x has no debugger on
  Windows (`docs/plan-npl-mac-editor.md` phase 4c).
- `planc`, the host runtime, `ndlink` and `planc-run` build on Windows (w64devkit, 2026-11-02); `planc_unit_tests` and the
  `planc-run` test pass there. `ndlink_unit` was not run on Windows (F5).

## Phase 1 - PLANC in the editor: errors as you type (small; value at once)

Built 2026-11-02 (`vscode-npl` 0.5.0, `src/planc.ts`): the `planc --lsp` client is in the one extension, `planc.exe` comes
inside the Windows package (`scripts/package.js --planc`), and `npm test` compares the server with `planc --lint` on 40 probes
(370 checks with phase 2.1). The setting `planc.target` (100 or 500) reaches the server as `initializationOptions.target`
and sets what `$TARGET-MACHINE` gives, as `planc --lint --target` does (test `lsp.target_from_initialize`). `planc` builds on Windows (w64devkit, `build.bat`) after four faults the Windows compiler found were
fixed; `planc_unit_tests` 216 of 216 there.

- [ ] 1.1 The owner opens a `.PLNC` file with an error in VS Code. (0.5.0 was installed in his VS Code on 2026-11-02, replacing 0.4.3,
      and the `planc.wsl.*`, `planc.nd500.*` and `planc.nd100.*` user settings were set to the WSL tool paths.)
- [ ] 1.2 `npm test` has one red check since `npl.exe` was rebuilt: the NPL token fault BUGS.md P1 (not PLANC).
- [ ] 1.3 Remove `vscode/` once 1.1 is seen to work (its `.vsix` and `node_modules` with it).
- Done when: a `.PLNC` file opened in VS Code shows the compiler's messages in the Problems panel, as NPL does now (the owner
  looks; nothing drives his editor).

## Phase 2 - "Run" for one program, on all three machines (the main value)

Each step is first a mode of `planc-run` (`src/run/planc_run.c`) with a test, then an editor command that calls it. The
program runs in a VS Code terminal: what it prints shows there, what it reads is typed there.

Built 2026-11-02: `planc-run --on host FILE.PLNC` (planc `--emit c`, the C compiler with libplanc, run; test `planc_run`:
BE01 to BE03 print what the real ND-500 program printed, on Linux and on Windows) and the editor command "PLANC: run on PC"
(the play button; `vscode-npl/src/plancrun.ts`, `npm test` runs its command line on BE01 and BE02). `planc-run` and the
runtime (`planc_rt.h`, `libplanc.a`) come inside the package; the C compiler is the user's (`planc.tools.cc`).

Built 2026-11-02 too: `planc-run --on 500` (planc, nd500-as, ndlink with the real PLANC-LIB, nd500x in a SINTRAN root of its
own; the output cut out of the log by `tests/common/nd500log.h`, the same code as the gate `e2e_nd500`; test `planc_run_500`:
BE01 and BE02 print exactly the real output) and the editor command "PLANC: run on ND-500" (settings `planc.nd500.*`). On
Windows it runs the `planc-run` of the WSL build through `wsl.exe` with the paths written as WSL paths; `npm test` ran BE01 and
BE02 that way. LIMIT: on the ND-500 the program reads the lines of `planc.nd500.input`, then EXIT - not the terminal.

Built 2026-11-02 too: `planc-run --on 100` (planc `--target 100`, nd100-as, aout2brf, then `tools/oracle/planc100-oracle.sh`:
SINTRAN III boots on nd100x from a copy of the pack image, the real BRF-LINKER loads the object with PLANC-1BANK and the
program runs; test `planc_run_100`: HELLO and N100A print exactly the real output). ONE RUN TAKES 18 TO 31 SECONDS, the boot
included (measured 2026-11-02 in WSL: HELLO 31 s, N100A 18 s, T0201 18 s). The editor commands "PLANC: run on ND-100"
(settings `planc.nd100.*`) and "PLANC: run on all three", which runs the three and opens one page with the three outputs
and, for each pair of machines, whether they printed the same or the first line that differs (`allThreeReport` in
`vscode-npl/src/plancrun.ts`, tested in `npm test`). On Windows both emulator commands run the `planc-run` of the WSL build
(`planc.wsl.runProgram`) through `wsl.exe`; `npm test` ran HELLO on the ND-100 that way in 20 s.

Measured from the command line in WSL, 2026-11-02, with the command lines the editor builds: tutorial `ch02/T0201` prints
"apples 12 / pears 30 / both 42" on the PC, the ND-500 and the ND-100, the same text on all three (the PC has one line end
less at the end: the emulator shell prints that one, see `tests/host/e2e_host.c`); the ND-500 output is `T0201.out` byte
for byte.

- [ ] 2.1 The owner runs "PLANC: run on all three" on `tests/tutorial/ch02/T0201.PLNC` in his VS Code (the commands were
      not run inside a VS Code here; their command lines and the page were tested headless).
- [ ] 2.2 The program reads from the terminal on the ND-500 and the ND-100 (today: the lines of `planc.nd500.input` and
      `planc.nd100.input`). nd500x reads its shell's commands and the program's input from one standard input; the run
      would have to hand the terminal over after the domain's name. On the ND-100 the script types the lines.
Built 2026-11-02 too: the views beside the file ("PLANC: show ND-500 assembly / ND-100 assembly / C code for the PC beside",
`vscode-npl/src/planc.ts`, test `plancViewChecks` in `npm test`) and the live panel "PLANC run" of run on all three (the owner
saw nothing for half a minute before it). A Linux package (`nd-lang-linux-x64-0.5.0.vsix`, made from a Release build in the WSL home folder that a WSL restart
does not empty) is installed in the owner's VS Code inside WSL (2026-11-03); the Windows setting `planc.wsl.runProgram`
points at the `planc-run` of that build. Also the window "ND-lang: settings" (`vscode-npl/src/settingsview.ts`): every setting in one form, Browse, Check paths, Save.

- [ ] 2.3 The ND-100 run boots SINTRAN every time (18 to 31 s). Keep one SINTRAN running between runs.
- Done when: from the editor, one tutorial program (ch02) prints the same text on the PC, the ND-500 and the ND-100 (the
  owner looks).

## Phase 3 - What a normal program hits: the back-end gaps

A program that compiles must run. The order: what refuses or prints wrong output for common code first.

- [ ] 3.1 PC (host): REAL input, `r ** n`, REAL8 and `REAL PRECISION` (B4; T1601, T1702, T1704, T1705, T1708). The 16 programs
      in `tests/tutorial/HOST-OPEN`, one at a time.
- [ ] 3.2 PC (host): the missing monitor calls and handlers (A14, A15, A17), the inline assembly (A18), T1406 (A22).
- [ ] 3.3 ND-100: REAL leftovers (B6), the INPUT forms still refused (BUGS.md nd100 D46: element, component, REAL, the value inside
      an expression), records and arrays behind addresses (E2b), arrays of
      records in routines (E7), routines inside routines (E10), two-bank code (E15).
- [ ] 3.4 ND-100: get the 32-place shift fix into nd100x (BUGS.md D45, not committed there), then make the `.out` files of RF05
      RF08 RF0C RF0D RH01 RH04 RK01 RM06 RN04 again.
- [ ] 3.5 ND-500: REAL leftovers (B3), D5 (RK19), the inline assembly forms still refused (D4), the 5 objects that differ (NH01,
      NH02, NH04, NH06, SQ25).
- [ ] 3.6 The 47 tutorial programs with no output to compare: give each a real output from the real compiler, so the tutorial
      gates say something about them.
- Done when: `tutorial_host` and `tutorial_nd500` green; `HOST-OPEN` and `tests/tutorial/OPEN` empty or each line a named
  `BUGS.md` entry; nothing a tutorial program reaches is refused on any machine.

## Phase 3b - The editor: see the code a line becomes, then step it (owner 2026-11-21; next after the running ND-100 INPUT work)

The owner's goal: program in NPL, PLANC or C in VS Code; beside the source, the assembly it became (the MAC text, the
assembler listing with addresses and symbol names, or both); the assembly lines of the source line the cursor is on
highlighted; then debugging that steps in the source while the assembly follows. Order set by the owner: part 1, then part 2.

Part 1 - views beside the source, with highlighting (shared work; per compiler only the line information):
- [ ] 1d The listing with addresses and symbols: MAC has one (NPL, with the highlight: each row names its MAC line,
      vscode-npl/src/tasks.ts `listingOwners`); whether nd100-as and nd500-as print one is not checked. The rows of
      more than one line (a text of many words) are read by their rule only: no NPL program in tests/ makes one, so the
      test data has none.
- Done when: for each language and machine with line information, moving the cursor in the source highlights its code.

Part 2 - debugging, one machine at a time, ND-100 first (the owner may change the order):
  Measured 2026-11-21 (`docs/measurements/nd100-debug-path-2026-11-21.md`): the program's addresses are the
  linker's (first unit at 0, MAIN 470 = its offset in the object); a source breakpoint stops the program
  under SINTRAN when nd100x is given the map by `launch` before the boot; stepping and breakpoints do not
  know which program runs, so a step ends in another program when SINTRAN switches.
- [ ] 2b-rest The second unit's load address is not measured: a program of two units (the oracle's
      `A.PLNC+B.PLNC` form) to see that the second LOAD goes to the `FREE: P` start of the first
      (src/brf/loadlog.h reads it so; planc-run loads one unit only and refuses a base other than 0).
- [ ] 2c-rest The F5 session (debug type `planc`, vscode-npl/src/planc.ts) is built and its parts are
      checked by npm test, but it was not run in VS Code: the session test (tests/nd100debug) is a
      script client. On Windows (wsl.exe, the paths changed between the two forms) not tried at all.
- [ ] 2d-rest The stopped line lights the ND-100 assembly view (asmlink.ts `showStoppedLine`, called on each
      stop): not tested in tests/vscode (needs nd100x and the pack in that VS Code instance).
- [ ] 2f nd100x BUGS.md D4: `setBreakpoints` with an empty list (clearing a file's breakpoints) answers
      "Command failed". Also nd100x D3: a step's temporary breakpoints stay armed when a user breakpoint ends it.
- [ ] 2g Changed values marked when the program stops (owner 2026-11-22: early). VS Code marks a value that
      differs from the last stop by itself, keyed by scope and variable name; nd100x keeps the names, so the
      registers are marked (measured: planc_dap_100 checks that the 272 names stay and P changes over a step).
      The module's data-elements are shown in a Globals scope (planc -g writes a stab per element,
      aout2brf -S a GLOBAL line, nd100x reads it; planc_dap_100 checks A, B, C and that C is marked).
      A BYTE data-element takes a whole word and is stored with STA (measured: `65 =: x` is `saa 65;
      sta i`), so it is shown as a word, rightly; one-byte elements only occur in BYTES arrays.
      The elements of a word array are shown under it (planc_dap_100: STACK has 301). A routine's
      parameters and scalar locals are shown in Locals (planc -g writes their B displacements, aout2brf -S
      LOCAL lines; planc_dap_locals_100: BE01's LOC has P=4 X=4 Y=5 Z=3).
      Left: (1) arrays, records and descriptor parameters in Locals (only word scalars now); (2) the old
      value beside the new one, if the owner wants it (VS Code shows only the colour).
- [ ] 2e Then the ND-500 (nd500x; its debugger not yet checked for this) and the PC (gdb on the C text).

## Phase 4 - Better editing

- Assembly hover (vscode-npl, `scripts/gen-asm.js`): the ND-500 instructions show only their nd500-as forms; a
  description per instruction needs a source a program can read (the ND-500 reference manual in nd500x docs is prose).
  ND-100 words without a description in nd100-definitions: `halt`, `ad1`, `adc`, `cld`, `cm1`, `cm2`, `shr`.

- [ ] 4.1 The tree for the editor: trivia, ranges, error nodes, round trip (H2); recovery so a broken file still gives a tree (H3;
      Q13 decides how far).
- [ ] 4.2 The same editor features in every ND language (owner 2026-11-22; the rule and the measured table:
      `docs/editor-features.md`). The gaps, each with a test on a real file:
      - all languages: find references, rename, signature help, workspace symbol search, formatting;
      - PLANC: completion, quick fixes, a colouring test; NPL: semantic colouring, the 2 colouring faults (P1);
      - MAC and the MAC listing: errors while typing, completion, go to definition, outline (a MAC language
        server, or mac --lsp); a colouring test for the listing;
      - ND-100 and ND-500 assembly: errors while typing, completion, go to definition, outline (an assembler
        language server or the assemblers' messages);
      - ND C: errors while typing, hover, completion, go to definition, outline (ours, beside VS Code's C).
- [ ] 4.3 The lint rules not yet built (H5).
- [ ] 4.4 The message table also feeds the language server and the docs (C16 rest).
- Done when: one unit test for each feature, and the owner has used them on a tutorial program.

## Phase 5 - Debugging

- [ ] 5.1 PC: `#line` and gdb, stop on a PLANC line (H7). The quickest of the three.
- [ ] 5.2 ND-500: a map loader in nd500x (its repository), a line table from planc through ndlink, a debug type for PLANC
      (phase 4c; Q18 decides the way).
- 5.3 ND-100: built (phase 3b part 2); what is left is listed there.
- [ ] 5.4 Lessons from the tutorial programs (owner 2026-11-22: early): the tested programs of `tests/tutorial`
      become lessons with runnable code blocks and exercises checked by tests, in VS Code first and on a web
      page later (`docs/asm-editor-study-2026-11-22.md`, part 2).
- [ ] 5.5 The compilers built as WebAssembly in CI (owner 2026-11-22: early): npl, mac and planc built for WASI
      in a CI job that runs their tests, so nothing that works only on one system creeps in. Shipping them in the
      extension waits for phase 8b.
- Done when: F5 stops on the first PLANC line and steps two lines, on each machine.

## Phase 6 - Messages the same as the real compilers' (fidelity)

Not needed to write and run programs; needed for "the same compiler".

- [ ] 6.1 The PLANC-100 F groups that are not built (K5; `docs/measurements/planc100-f-vs-g-2026-10-18.md`), each read in Ghidra
      first. FLEX90 to FLEX92 (after INVALID COMMAND) are one of them.
- [ ] 6.2 PLANC-500 G: CSX22 and CSX25 to CSX29 (C2); the FIB probes after `ILLEGAL SYNTAX ":"` (C7); STD06 (C9).
- [ ] 6.3 The front end on the real mechanism: K2 (scanner leftovers), K3 and K4 (the remaining branches, the list table
      `080094E4`, UNK05), C17 (the real lexers).
- [ ] 6.4 LEX77 (K2-1): the macro processor port.
- [ ] 6.5 The 13 tutorial message differences (C6), the special cases (C10), the ir.md checks (C12), the 197 doubtful rows (C13).
- Done when: `tests/oracle/TEXT-OPEN` and `tests/tutorial/TEXT-OPEN` empty, or each line a `BUGS.md` entry.

## Phase 7 - Linker and tools

- [ ] 7.1 `ndlink_unit` on Windows (F5: it builds there since 2026-11-02, the tests were not run).
- [ ] 7.2 B2a (EOF01 into the gates), B5 (DCL06, needs a run of the real compiler on a CPU that is not nd500x's).
- [ ] 7.3 nd500x file calls as SINTRAN III (G7, its repository): T1905, T1907.
- [ ] 7.4 nd500-as faults C3, C5, C6, C7 (D19, pcc-nd500; the owner may fix them himself).

## Phase 8 - Release and documents

- [ ] 8.1 nd-lang public; the rename of the repository and of `vscode-npl`; the `.vsix` files on the release; packages for Linux
      and macOS (`docs/plan-npl-mac-editor.md` phases 4, 8, 9).
- [ ] 8.2 TSS takes nd-lang as a submodule (phase 6).
- [ ] 8.3 PLANC user documentation (H6); NPL training chapters (phase 10); the tutorial on GitHub Pages (G6, Q16).
- [ ] 8.4 Repository sweep (J6). Also: the root holds two stray folders, one named after a drive and one after a Windows home path with its slashes lost (seen 2026-11-02, not made
      by this session; look before deleting).

## Phase 8b - Windows, Mac and the web (owner 2026-11-22: only when everything else works)

- [ ] 8b.1 npl, mac and planc inside the extension as WebAssembly, so they run on every system with nothing to
      install. The C compilers (nd100 pcc, pcc-nd500) and their tools are too big for that now: they stay
      outside, and getting them to run on Windows and Mac is its own job.
- [ ] 8b.2 One toolchain for the ND-100 and one for the ND-500 (compiler, assembler, linker, tools together).
- [ ] 8b.3 The Windows route of the extension (wsl.exe, paths between the two forms) tested end to end.
- [ ] 8b.4 A web page where one edits any ND language and sees its output, as the views in VS Code do. Learn
      from asm-editor (`docs/asm-editor-study-2026-11-22.md`): the emulator in a background worker, one debug
      interface shaped like DAP for both VS Code and the page, the language servers built to WebAssembly.
      asm-editor is AGPL: ideas, not code.

## Phase 8c - Step back in the debugger (owner 2026-11-22: after everything else)

Design: `docs/step-back-design-2026-11-22.md`. The owner's answers: step past an effect that left the machine
(a printed character, a written disc sector, a sent frame) and mark it; a budget of 64 MB, changeable per debug
session; nd100x first, nd500x after. Not yet answered (section 10 of the design): whether forward steps after a
step back replay the record or run the machine; recording from attach or from the first stop; per-device records.
- [ ] 8c.1 nd100x: a record of old values per instruction, switched off at no measurable cost without a debugger.
- [ ] 8c.2 libdap: stepBack and reverseContinue (today named but not built).
- [ ] 8c.3 nd500x, with both CPUs stopped together for a step back.

## Phase 9 - SIMULA: a new compiler, as documented in NDInsight

Owner, 2026-11-20: nd-lang gets a SIMULA compiler, the language as documented in the NDInsight repository. Same method
as NPL and PLANC: the real compiler under the emulator is the reference, our output is compared with its output, and
every difference from the manual is written down.

What NDInsight holds (read 2026-11-20):

- `Developer/Languages/Application/SIMULA/`: `README.md` (which SIMULA, the sources), `SIMULA-LANGUAGE-GUIDE.md` (the
  whole language, an example per feature, each fact tagged ND manual or SIMULA Common Base), `SIMULA-COMPILER-AND-RUN.md`
  (the `>` commands, the options, separate compilation), `SIMULA-DEBUGGING.md` (option O, run-time errors),
  `SIMULA-INSTALL.md` (floppy ND-10058O, `DRC-LOAD-O:MODE`, the files on it).
- `Reference-Manuals/`: ND-60.092.03 (NORD-100 SINTRAN III SIMULA, 12/80) and ND-60208-1-EN (ND-500 SIMULA; not yet
  used by the NDInsight pages).
- The compiler is TPH SIMULA (TPH Data A.S., sold by ND as ND 10058), ND-100 only; the floppy holds "level 4", 1982-83,
  newer than the manual (4.017) and the product sheet (4.036).
- NDInsight says none of its SIMULA pages has been run on a machine: every command and example is from the manual.

- [ ] 9.1 Get the real compiler running under nd100x: install from floppy ND-10058O as `SIMULA-INSTALL.md` says, compile
      and run one program. Not verified: where the floppy image is on this machine, and whether it is complete.
- [ ] 9.2 Find out what the real compiler writes (BRF objects, a `:PROG` through `S-LOAD`, `:BIN` with `>BIN`), and so
      what our compiler must write to be compared byte for byte.
- [ ] 9.3 Probes and an oracle script in `tools/oracle/`, as for NPL, and the first slice of the language.
- [ ] 9.4 Decide on the ND-500: ND-60208-1-EN describes an ND-500 SIMULA. Not known: whether a real ND-500 SIMULA
      compiler exists in any image we have.
- Done when: written by the owner's next decision after 9.1 and 9.2 (scope, order against phases 1 to 8).

## Parked

| Waits on | Todos |
|---|---|
| owner questions | Q3/Q4 and Q7 (E17, D8), Q6 (F6), Q13 (H3), Q16 (G6), Q18 (5.2), Q9 to Q11 (J5) |
| the XMSG hold | I1, I2, E16 |
| a real ND-5000 | I3 |
| only if needed | reverse NPL, FMAC, MODULE/IMPORT/EXPORT, a closed `###` text, D9b, F7, J3 |

## Last of all: a grammar table for the NPL parser (phase 7c) - DO NOT START without the owner

Moved here by the owner on 2026-10-31: only after everything above is done, and only after a fresh count shows it is not a huge
job. Counted 2026-10-31 in `src/npl`: `stmt.inc` and `expr.inc` are 5545 of the compiler's 9716 lines; 601 `if`/`else if`
branches, 190 comments that mark a rule as measured, 156 places that report an error, 41 statement handlers for 25 statement
words. Every branch must give byte-equal output again (1475 probes, 45 units). Count again before starting, and ask the owner.
