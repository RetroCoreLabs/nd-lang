# Plan: one VS Code extension for every ND language and tool chain

Next: step 1 below (a test that starts every language's features from one list, before anything moves).

Asked by the owner on 2026-12-14: one extension for all ND languages, tools and tool chains (NPL, MAC, PLANC,
ND-100 and ND-500 assembly, ND C, and later more ND languages such as SIMULA), with modern compiler messages,
quick fixes and language server features. The name was decided earlier (`docs/plan-npl-mac-editor.md` phase 9):
repository `vscode-nd-dev`, extension id `nd-dev`, display name "ND Development", publisher `retrocorelabs`
(`NAMING.md`: "Editor / tool plugin: host first, lowercase").

This page is a design. Nothing in it is built yet unless section 1 says it exists. A point that is not settled
is marked **open** and is asked in section 5.

## 1. What exists today (read from the code, 2026-12-14)

### The extension

`vscode-npl/package.json`: name `nd-lang`, display name "ND Languages", publisher `retrocorelabs`, version 0.5.0.

| Part | What is there |
|---|---|
| Languages (6) | `npl` (.npl .NPL .SYMB), `mac` (.mac .MAC), `maclist` (.lst), `planc` (.plnc .PLNC), `nd100asm` (.s .asm .nd100.s), `nd500asm` (.nd500.s .s500). ND C has no language of its own: VS Code's `c`. |
| Commands (21, prefix `ndl.`) | PLANC: run on host / ND-500 / ND-100 / all three, debug on PC / ND-500 / ND-100, show ND-500 assembly, ND-500 listing, ND-100 assembly, C code. NPL: compile, assemble, run, show MAC, show listing. C: show ND-100 / ND-500 assembly. Debug: radix, open dump. Settings window. |
| Debuggers (2) | `npl` (for npl and mac: starts `nd100x` with its debugger, VS Code speaks DAP to its port), `planc` (ND-500 and ND-100 through `planc-run --dap`; on PC through `gdbserver` and the C/C++ extension's `cppdbg`). A crash dump (`.DUMP`) opens through `--dump FILE --dap PORT`. |
| Task types (2) | `npl` (compile, assemble, run) and `planc`. |
| Settings (31) | three prefixes: `npl.*`, `planc.*`, `ndlang.*` (tool paths, target, ND-500 and ND-100 machine files, include paths, debug port and radix, the ND C compilers and assemblers). |
| Language servers | `npl --lsp` and `planc --lsp`, both over stdio through `vscode-languageclient`. |
| Features written in TypeScript | MAC and listing: hover, outline, definition, references, rename, completion, errors (runs our `mac -u`). ND-100 / ND-500 assembly: hover, outline, completion, definition, references, rename, errors (runs `nd100-as -u` / `nd500-as -L`). NPL quick fix NPL002 (`src/fixes.ts`). ND C errors on save (`src/cbeside.ts`). |
| Tool lookup | `bin/<platform>-<arch>/<tool>` in the extension first, then the setting (`src/extension.ts` line 41, `src/planc.ts` lines 35, 102). On Windows the ND tools and emulators run through `wsl.exe` with paths changed by `wslPath` (`src/plancrun.ts`); `planc.wsl.runProgram` must name a `planc-run` inside WSL. Bundled today: `npl.exe`, `mac.exe`, `planc.exe`, `planc-run.exe` (win32 only). |
| Tests | `vscode-npl/tests`: `run-tests.js`, `asm-checks.js`, `grammar-test.js`, `dap-test.js`, `dap-step-test.js`, `dump-dap-test.js`, `wasi-test.js`, `wasi-run.js` - all outside a running VS Code; `tests/vscode` exists. |
| Second extension | `vscode/` (the old PLANC-only extension, `planc-0.1.0.vsix`) still in the repository; its removal waits for the owner (`docs/TODO.md` B1). |

The language-by-feature table, with the evidence for each cell, is `docs/editor-features.md` (measured 2026-11-22,
updated to 2026-12-11). In short: hover, outline, definition, references and rename exist for every language
except ND C; workspace symbol search is missing everywhere; signature help only PLANC; formatting only PLANC;
semantic colouring only NPL and PLANC; quick fixes only NPL (one); references and rename only inside one file.

### The tools (what a feature can stand on)

| Tool | Where | What it gives the editor today |
|---|---|---|
| `npl` | `src/npl` | compile; `--lsp`, `--tokens`, `--grammar`, `--list-errors` |
| `mac` | `src/mac` | assemble, `-u` messages, listing, `--grammar`; BRF; no `--lsp` |
| `planc` | `src/planc/driver/planc.c` | `--emit`, `--target`, `--lint`, `--lsp`, `--grammar`, `--format`, `--counts`. No `--explain` yet. |
| `planc-run` | `src/planc/run` | runs a PLANC program on host / ND-500 / ND-100: `--on`, `--dap`, `--dap-wait`, `--gdbserver`, `--image`, `--sintran-root`, `--terminal`, `--keep-machine`, ... It starts other programs, so it is native only. |
| `ndlink` | `src/ndtools/ndlink` | NRF objects + real ND libraries -> `:DOM` (the ND-100 `:PROG` is made by the real BRF-LINKER) |
| `brf` tools | `src/ndtools/brf` | read BRF objects, `aout2brf` |
| `nd100-as`, `nd100-ld`, `nd100-dis`, `nd100-dump`, `nd100-nd-bsd-pcc` | `toolchain/nd100` | ND-100 assemble, link, disassemble, C |
| `nd500-as`, `nd500-ld`, `nd500-cc` | `toolchain/nd500/pcc-nd500` | ND-500 assemble, link, C |
| `nd100x`, `nd500x` | sibling repositories (WSL `~/repos/nd100x`, `~/repos/nd500x`) | the emulators, DAP through libdap; on Windows `nd100x` is built without the debugger (phase 9 facts) |
| `ndtool` | norskdata-ndfs (WSL `/usr/local/bin/ndtool`, checked 2026-12-14) | read and write SINTRAN disc images. The extension does not use it. |
| `nd100-mkfs` | `toolchain/nd100/nd100-tools` | marked deprecated in its README (use nd-bsd mkfs) |

Modern messages: the PLANC language server already sends the code of each message (`PLANCnnn`, table
`src/planc/fe/messages.c`, list `docs/tools/message-codes.md`, 91 codes). Another session is now adding the
`file:line:col` form, a marker line, help text and `planc --explain CODE`. This plan uses that work; it does not
touch its files.

## 2. The target: every language, every feature, and where the work is

Key: **LS** = the language's server in C (the compiler's own front end); **TS** = extension TypeScript;
**tool** = a command-line tool the extension runs; **have** = exists and tested (`docs/editor-features.md`).

### Editor features

| Feature | NPL | PLANC | MAC + listing | ND-100 asm | ND-500 asm | ND C |
|---|---|---|---|---|---|---|
| Colouring | have (2 probes wrong, BUGS P1); grammar from `npl --grammar` | have, no test: add a test | have (listing: no test) | have | have | VS Code's C grammar |
| Errors while typing, modern form | have; LS: move to the modern form when NPL gets it (**open**, Q2) | have; LS: take the new message fields (span, help) into the diagnostic | have via `mac -u` (TS) | have via `nd100-as` (TS) | have via `nd500-as` (TS) | on save only (TS + `nd100-nd-bsd-pcc` / `nd500-cc`) |
| Hover, with the long help of an error code | have for names; LS: hover on a diagnostic shows the `--explain` text | LS: the same, from the message table | TS: MAC error text (MAC has no codes, **open**) | assembler text only | assembler text only | none |
| Completion | have | have | have | have | have | none (needs a C server: **open**, Q4) |
| Signature help | LS (NPL calls) | have | none in MAC (no call form with parameters to check: **open**) | not applicable unless a tool gives call forms | same | none |
| Definition | have | have | have | have | have | none |
| References and rename across the project | LS: today open document only | LS: today open document only | TS: today one file | TS: one file | TS: one file | none |
| Outline | have | have | have | have | have | none |
| Workspace symbols | LS | LS | TS | TS | TS | none |
| Folding | LS (blocks from the parser) | LS | TS | TS | TS | VS Code C |
| Semantic colouring | have | have | TS from `mac` tokens | TS | TS | none |
| Formatting | LS (rules copied from real sources, as PLANC was) | have (indent, line ends) | **open** | **open** | **open** | none |
| Quick fixes | have (NPL002); more only where a fix is certain | LS: none today; one per code where the fix is certain | none | none | none | none |

"Across the project" needs a project (section 3.3): the files that belong together. Without it a server sees only
open documents.

### Tool chain actions

| Action | NPL | PLANC | MAC | ND-100 asm | ND-500 asm | ND C | Where the work is |
|---|---|---|---|---|---|---|---|
| Build a project | have per file (task `npl`) | have per file (task `planc`) | have (assemble) | TS: task on `nd100-as` | TS: task on `nd500-as` | have the compile step for views | TS: one task provider for all, problem matchers on the modern form |
| Link | via MAC/BPUN | `ndlink` (ND-500), real BRF-LINKER (ND-100, in `planc-run`) | BRF | `nd100-ld` | `nd500-ld` | the same | tool: exists; TS: call it from the build task |
| Run on PC | no (NPL is ND-100 only) | have | no | no | no | no | - |
| Run on ND-500 | no | have | no | **open** | **open** | **open** | `planc-run` does PLANC; others **open** (Q5) |
| Run on ND-100 | have (`nd100x --boot=bpun`) | have | have (BPUN) | **open** | no | **open** | same |
| Debug | have on `nd100x` | have on PC, ND-500, ND-100 | have (debug type `npl`) | **open** | **open** | **open** | the emulators' DAP; TS only starts them |
| Show generated code | have (MAC, listing) | have (ND-500, ND-500 listing, ND-100, C) | have (listing) | `nd100-dis` exists | `nd500-dis` exists | have (ND-100, ND-500 assembly) | TS |
| Disc images | `ndtool` exists; nothing in the extension | same | same | same | same | same | **open** (Q6): only if the owner wants it |
| Emulators | started by run/debug only | same | same | same | same | same | **open** (Q7): a "start the machine" command or not |

## 3. Architecture

### 3.1 One server per language, not one for all

Each compiler already carries its own front end: `npl --lsp` uses NPL's lexer and tables, `planc --lsp` uses
`plancfe`. NPL and PLANC share no code (`CLAUDE.md`). A single server would have to link every front end and
would move work into a new program that no compiler uses. So: **one server per language, inside that
language's own tool** (`npl --lsp`, `planc --lsp`, later `mac --lsp`, ...). The extension starts one
`LanguageClient` per language from one table.

The TypeScript providers for MAC and assembly stay where they are until a tool gives the same answer; then the
feature moves into the tool and the TS code goes (each such move is its own step, with the owner's yes: rule 0d).

The modern messages reach the editor in one way for every language: the LSP diagnostic carries `code`, the
range of the marker, `codeDescription` (or a hover) with the `--explain` text, and the help line as
related information. The exact fields wait for the other session's form (**open**, Q1).

### 3.2 Finding the tools: Windows, WSL, Linux, macOS

Today's order is kept and written down as the rule:

1. the setting for the tool, if not empty;
2. the tool bundled in the extension under `bin/<platform>-<arch>/`;
3. the PATH.

On Windows the native tools (`npl`, `mac`, `planc`) run as `.exe`; the ND tool chain (`nd100-as`, `nd500-as`,
`ndlink`, the emulators, `planc-run`) runs inside WSL through `wsl.exe`, with paths changed by `wslPath`. Under
VS Code Remote - WSL the extension runs inside Linux and takes the Linux branch. macOS: no package has been
built or tested there; the same rule applies (**open**: is macOS wanted, Q8). WebAssembly (phase 9 step 3) is
a later fourth source in this list; `npl` already builds as WASI.

One settings prefix: `nd-dev.*`, with one group per language and one per tool (`nd-dev.tools.<name>`, as phase 9
named them). The 31 settings of today move to it; the old names are read once and copied (**open**: keep the old
names working or not, Q3).

### 3.3 What a "project" is

Today there is none: a file is built alone; `npl.entry` and `planc.includePaths` are the only settings that
reach past one file. There is no ND project file in SINTRAN to copy, as far as read; ND tool chains used command
files (MODE files, BRF-LINKER and ND Linker command files). Choices for the owner (**open**, Q4b):

- a. the workspace folder is the project: every source of a known language under it belongs to it; settings say
  the entry and the target;
- b. a small project file (for example `nd-project.json`) listing sources, target, entry, libraries;
- c. the real ND command files (linker command file, MODE file) as the project, read by our tools.

### 3.4 Adding a language (SIMULA or another)

A language is one entry in one table in the extension: id, file endings, grammar, the tool that serves it
(`<tool> --lsp`), its task commands, its debugger if any. A new language needs: a compiler or checker in a tool
(nothing is invented in TypeScript beyond starting it), a `--grammar` output for the colouring test, a
`--lsp` with at least diagnostics, and its row in `docs/editor-features.md`. SIMULA: no compiler or manual is
in this repository today (not searched beyond the repo); the oracle would be the real ND SIMULA under the
emulators, if it exists on a disc image (**open**, Q9).

## 4. Steps, each small and testable

Each step ends with a test on a real file in the repository; a step without such a test is not done.

1. **One language table.** Move the six languages' start code into one table in `src/extension.ts`; no feature
   changes. Done when `npm test` gives the same count as before and a new check lists, for each language, the
   providers registered.
2. **Rename the extension** to `nd-dev` / "ND Development", settings prefix `nd-dev.*`, command prefix kept or
   changed per Q3. Done when the package test reads the new names and an old setting value is still found.
3. **Modern messages into the editor (PLANC).** When the other session's form is merged: the diagnostic carries
   the span and help. Done when a `tools_unit` LSP case on a real probe with a known error checks code, range and
   help text equal to `planc` on the command line.
4. **Hover on an error shows `planc --explain CODE`.** Done when a test hovers a diagnostic of a real probe and
   gets the same text as `planc --explain`.
5. **Project files** (after Q4b): a server reads every file of the project. Done when references of a name
   EXPORTed in one real PLANC file and IMPORTed in another find both, in a `tools_unit` case.
6. **Workspace symbols, PLANC and NPL** (LS). Done when a query on the real tutorial programs returns the routine
   names with their files.
7. **Folding from the parser, PLANC and NPL** (LS). Done when the ranges of a real probe equal its blocks.
8. **One task provider** for every language's build (compile, assemble, link) with one problem matcher on the
   modern form. Done when a test runs the task line on a real file with an error and the matcher yields the same
   file, line, column and code as the tool.
9. **NPL modern messages** (if Q2 says so): the same as 3 and 4 for NPL.
10. **`mac --lsp`** (if Q10 says so), then the MAC TypeScript providers go, each after the server gives the same
    answers on `tests/data/npl/LINES.mac`.
11. **Remove `vscode/`** only when the owner says (B1).
12. **New repository `vscode-nd-dev`** (phase 9 way 1) when the owner says; per-platform packages after.

## 5. Open questions for the owner

1. **Modern message fields in the editor.** The other session is making `file:line:col`, a marker, help and
   `planc --explain`. Should the extension show the help text under the error (as related information), only
   on hover, or both? Options: both (recommended); hover only; under the error only.
2. **NPL messages.** NPL prints the real NPL-1896D text today. Should NPL also get the modern form and error
   codes with long help? Options: yes, the same form as PLANC, real text kept as the first line (recommended);
   no, NPL stays as the real compiler.
3. **Old setting and command names** (`npl.*`, `planc.*`, `ndlang.*`, `ndl.*`). Options: copy them to `nd-dev.*`
   once and drop the old (recommended); keep both for good.
4. **ND C editor features** (completion, definition, ...). No C language server exists in this repository.
   Options: leave ND C to VS Code's own C extension, ours gives only errors and views (recommended); build
   features on the PCC front ends.
   4b. **What a project is**: a. the folder (recommended, nothing new to learn); b. a small project file;
   c. the real ND command files.
5. **Run and debug of hand-written assembly and ND C** on the emulators: only PLANC and NPL can today. Wanted?
   Options: yes, through the same path `planc-run` uses; no.
6. **Disc images**: `ndtool` can put files on a SINTRAN image. Should the extension do that (for example "copy
   this program to the image")? Options: no (recommended until asked); yes.
7. **Emulators from the extension**: only started by run and debug today. Options: keep it so (recommended);
   add a command that starts a machine with a console.
8. **Platforms**: Windows (with WSL) and Linux are built; macOS never. Options: Windows + Linux only
   (recommended); add macOS.
9. **SIMULA and other ND languages**: is there a real ND SIMULA (or FORTRAN, PASCAL, COBOL) on a disc image to
   copy, and which comes first? Open until the owner names one.
10. **MAC server**: move MAC's TypeScript features into `mac --lsp` in C? Options: yes, one place per language
    (recommended); no, keep TypeScript.
