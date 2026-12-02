# Changelog

## 0.5.0

- Crash dumps: the attribute `dump` in debug types `npl` and `planc`, the command NDL: open a crash dump in the debugger, and
  a page for `.DUMP` files that offers it: the dump of an ended program is opened in nd100x or nd500x where it stopped.
- A package for Linux (also for VS Code inside WSL): `node scripts/package.js --target linux-x64` with the Linux programs. A
  program of the package that has lost its "may be run" flag (a Linux package zipped on Windows) gets it back the first time
  the extension starts it.
- NPL: the outline no longer fails with "name must not be falsy" while a SUBR has no name yet ("SUBR" just typed, or a register,
  a word of the language, a number or a string after it): that SUBR is listed as "SUBR (no name), line N".
- ND-lang: settings (the gear on an NPL, MAC or PLANC file, or the command palette): every setting of the extension in one window,
  grouped by machine, with Browse buttons (a path inside WSL gets its Linux path back), "Check paths" (each filled-in path is tested,
  the WSL ones inside WSL) and Save, which writes only what was changed to the user settings.
- PLANC: show ND-500 assembly, show ND-100 assembly and show C code for the PC, each in a view beside the PLANC file (buttons on
  the editor title), made again as you type, the same way as the NPL MAC view.
- PLANC: run on all three writes into the output panel "PLANC run" as it goes: each machine as it starts and ends, the tools' output
  and the time taken.
- PLANC: the compiler's messages in the Problems panel as you type, from planc --lsp (the planc program comes inside the package). Settings
  planc.serverPath, planc.includePaths and planc.target (check the source for the ND-500 or the ND-100: what $TARGET-MACHINE gives).
  This replaces the separate PLANC extension.
- PLANC: run on PC (the play button on a PLANC file): planc-run compiles the file to C, builds it with the C compiler (planc.tools.cc,
  MinGW gcc on Windows) and runs it in a terminal; what it prints is what the real PLANC-500 program prints on the ND-500 (the gate
  e2e_host). planc-run and the runtime library come inside the package.
- PLANC: run on ND-500: planc-run --on 500 compiles the file for the ND-500, assembles it (nd500-as), links it (ndlink with the real
  PLANC-LIB) and runs it under nd500x; what it prints is what the real compiler's program printed (the gate e2e_nd500). nd500-as and
  nd500x are Linux programs: on Windows the command runs the planc-run of a build inside WSL (planc.wsl.runProgram) through
  wsl.exe. Settings planc.nd500.*. The program reads the lines of planc.nd500.input, not the terminal.
- PLANC: run on ND-100: planc-run --on 100 compiles the file for the ND-100, assembles it (nd100-as), makes the BRF object and runs it
  under SINTRAN III on nd100x, loaded by the real BRF-LINKER with PLANC-1BANK (the gate e2e_nd100). One SINTRAN boot per run: about
  20 to 30 seconds. Settings planc.nd100.*.
- PLANC: run on all three (PC, ND-500, ND-100): the three runs, then one page with the three outputs and, for each pair, whether they
  printed the same or the first line that differs.

## 0.4.3

- A number of more than 16 bits gets a warning in the editor (NPL026): only its low 16 bits are kept, and the real compiler says nothing about it. The warning is
  not in the console text, the listing or the MAC text, so those stay equal to the real compiler.


## 0.4.2

- Quick fixes in the light bulb menu (Ctrl+.) for two errors: NPL002 declare the unknown name as INTEGER in its routine, NPL010 remove an ELSE, FI or OD that closes
  nothing. Tested in a real VS Code. The "Fix" and "Explain" next to them are VS Code's own chat actions.
- The listing column that holds the symbol a line defines is called symbol (it was label).

## 0.4.1

- Hover text for NPL source (keywords, registers, operators, @ commands), MAC text, the address listing (commands such as )FILL and )KILL, built-in symbols, the
  symbols of the program, signs, column names, octal words) and PLANC source (keywords). The texts are in data/*.json, written from the manuals with their sections.
- The language planc (.plnc, .PLNC): colouring from the keyword table of the compiler (scripts/gen-planc-grammar.js) and hover text.
- README: a FAQ for finding errors (the Problems panel) and for debugging.

- The listing has a column for the symbol a line defines (`S=*` is the label `S`), the mnemonic and its operand stand in fixed columns, and
  the ascii column is only for text (a statement that starts with a quote); instructions and numbers have none. The example
  `examples/strings.npl` in the package is a longer program with strings.

- NPL: show address listing beside (second icon in the title bar of an NPL file, and the command palette): a read-only tab with the address
  listing of the NPL file, made again 250 ms after the last key you press. One row for each MAC line: the address, the words in octal, the two
  characters of each word, and the MAC statement (`mac -L`). Both previews can be open at once; `npl.preview.position` applies to both.

## 0.3.0

- NPL: show MAC text beside (an icon in the title bar of an NPL file, and the command palette): a read-only tab with the MAC text of the NPL
  file, made again 250 ms after the last key you press, from the text in the editor whether it is saved or not. The messages of the compiler stand on
  top as `%` comment lines. The setting `npl.preview.position` puts the tab to the right (default) or to the left.

## 0.2.0

- The package carries the compiler: `bin/<platform>/npl` (`npl.exe` on Windows), one package for each platform. `npl.serverPath`
  is empty by default and then means the program inside the package; a path set there wins. A package with no program inside
  looks for `npl` on the PATH, as 0.1.0 did.
- The language server answers `textDocument/documentSymbol` (outline and breadcrumbs), `definition`, `hover` and `completion`,
  all from the names the compiler entered. About 25 ms for a 5000 line unit.
- Commands NPL: compile, NPL: assemble and NPL: run (compile, `mac -b`, `nd100x --boot=bpun`), the task type `npl`, the problem matcher `$npl`, the
  settings `npl.entry`, `npl.tools.mac` and `npl.tools.nd100x`. `mac` comes inside the package.
- Debugging: the debug type `npl` starts nd100x with the tape and its debugger and connects to it; the line table is the `.srcmap` that `mac -S`
  writes (a Windows path in it is written with slashes). Needs an nd100x with the debugger (Linux or WSL).
- MAC files (`.mac`) get their own language: colouring from `syntaxes/mac.tmLanguage.json`, whose mnemonics, permanent symbols and `)` commands are written by
  `scripts/gen-mac-grammar.js` from `mac --grammar` (ctest `mac_grammar`).
- `scripts/package.js` builds the program with CMake (Release), copies it in and runs `vsce package --target`.
- `npm test` runs headless tests: the word rules against `npl --grammar`, the published diagnostics against the compiler's own
  records for 60 probes, and the four features. They start no VS Code.

## 0.1.0

- Colouring from a TextMate grammar and diagnostics from `npl --lsp`.
