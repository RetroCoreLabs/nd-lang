# Plan: one VS Code extension for every ND language and tool chain

Next: step 1 below (a test that starts every language's features from one list, before anything moves).

Asked by the owner on 2026-12-14: one extension for all ND languages, tools and tool chains (NPL, MAC, PLANC,
ND-100 and ND-500 assembly, ND C, and later more ND languages such as SIMULA), with modern compiler messages,
quick fixes and language server features. The name was decided earlier (section 6 below, moved here on 2026-12-19
from `docs/plan-npl-mac-editor.md` phase 9):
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
| `nd100x`, `nd500x` | sibling repositories (WSL `~/repos/nd100x`, `~/repos/nd500x`) | the emulators, DAP through libdap; on Windows `nd100x` is built without the debugger (section 6 facts) |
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
built or tested there; the same rule applies (**open**: is macOS wanted, Q8). WebAssembly (section 6 step 3, todo 13 in section 4) is
a later fourth source in this list; `npl` already builds as WASI.

One settings prefix: `nd-dev.*`, with one group per language and one per tool (`nd-dev.tools.<name>`, as section 6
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
   Merged here from the old phase 9 todo (2026-12-19), its text: "Rename the repository to `nd-lang` (owner, later)
   and the folder `vscode-npl` with it. The extension is already `retrocorelabs.nd-lang` ("ND Languages", 0.2.0);
   the publisher was already `retrocorelabs`. Add PLANC to it (next item)." State 2026-12-19: the repository is
   `RetroCoreLabs/nd-lang` already (`git remote -v`); PLANC is in the extension (`vscode-npl/package.json` 0.5.0,
   section 1); the folder is still `vscode-npl`.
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
   file, line, column and code as the tool. The same item as the old phase 9 todo (moved 2026-12-19): "Step 1
   settings and the task provider for `npl`, `mac`, `plancc`, `ndlink` with problem matchers for the modern
   message form."
9. **NPL modern messages** (if Q2 says so): the same as 3 and 4 for NPL.
10. **`mac --lsp`** (if Q10 says so), then the MAC TypeScript providers go, each after the server gives the same
    answers on `tests/data/npl/LINES.mac`.
11. **Remove `vscode/`** only when the owner says (B1). The old phase 9 todo, merged here (2026-12-19): "Remove
    `vscode/` (the old separate PLANC extension). Its start code moved into `vscode-npl` on 2026-11-02 (`src/planc.ts`,
    extension 0.5.0: `planc --lsp`, run on PC / ND-500 / ND-100 / all three, the three views beside the file, the
    settings window). Waits for the owner to see 0.5.0 work (docs/TODO.md B1)."
12. **New repository `vscode-nd-dev`** (section 6 way 1) when the owner says; per-platform packages after. The old
    phase 9 todo on the packages, merged here (2026-12-19): "Step 2 per-platform packages. Done for win32-x64
    (2026-11-02, `scripts/package.js`): `npl`, `mac`, `planc`, `planc-run` and the PLANC runtime (`planc_rt.h`,
    `libplanc.a`) under `bin/` and `runtime/`. Not done: linux-x64 and darwin packages built on those platforms."
13. **Step 3, WebAssembly, at the very end** (owner 2026-10-15; moved here from the old phase 9 on 2026-12-19, its
    text as it was). In order (updated 2026-11-02; the owner: "we will start it later"). Done 2026-10-18: `npl`
    (compiler and `--lsp`) built as one WASI module with Emscripten 4.0.8 (`vscode-npl/scripts/build-wasm.sh`,
    188 KB, imports only `wasi_snapshot_preview1`): `vscode-npl/tests/wasi-test.js` runs it with `node:wasi` (the
    stand-in for the engine in VS Code): the MAC text and the console text of 100 probes are byte-equal to the real
    compiler's (`npl -` reads standard input, writes the MAC text to standard output and the messages to standard
    error), and `--lsp` answers initialize, documentSymbol and publishes the diagnostics over standard input and
    output. Two things that were needed: a 4 MB stack (the default 64 KB overflows) and a stub for
    `env.emscripten_notify_memory_growth`.

    Read 2026-11-02 for the order below: a search of `src/planc/fe`, `src/planc/be-nd500`, `src/planc/be-nd100`,
    `src/planc/be-c`, `src/planc/lsp`, `src/planc/lint`, `src/planc/ir`, `src/ndtools/brf`, `src/ndtools/ndlink`
    and `src/npl/lsp` for calls that start a process, a thread or a socket found none (the one hit, in
    `src/npl/compiler/main.c`, is a comment). Emscripten 4.0.8 is still in `~/repos/emsdk` in WSL; no WASM build of
    planc has been tried. `planc-run` (`src/planc/run/planc_run.c`) starts other programs (planc, gcc, nd500-as,
    ndlink, nd500x, nd100-as, aout2brf and the shell script `tools/oracle/planc100-oracle.sh`), so it cannot become
    one WASI program: in WASM its chain must be driven by the extension, one tool after another, the way the `pcc`
    passes must be.

    The order, the quickest value first:
    1. `npl` from the extension: run `npl.wasm` with `@vscode/wasm-wasi-core` and its `--lsp` with
       `@vscode/wasm-wasi-lsp`, in place of `bin/<platform>/npl` (a setting still overrides). Needs a VS Code to
       test (`npm run test:vscode`).
    2. `planc` as WASI (compiler, `--lint`, `--lsp`): the editor's errors and the three views beside the file (show
       ND-500 assembly, ND-100 assembly, C code) then need no native program. planc writes its output only with
       `-o FILE`; either mount a temporary folder into the WASI file system or give planc a standard-output mode as
       `npl -` has.
    3. `mac` (it reads and writes files: the same standard I/O mode or a mounted folder): the NPL MAC view and
       listing.
    4. The ND-500 run without WSL: `nd500-as` (repository pcc-nd500), `ndlink` (here), `nd500x` (`BUILD_WASM`
       exists) as WASI or browser builds, driven step by step from the extension instead of `planc-run`; the
       SINTRAN folder and PLANC-LIB stay files the user names.
    5. The ND-100 run without WSL: `nd100-as`, `aout2brf`, `nd100x` (its WebAssembly front end exists), and the
       work of `planc100-oracle.sh` (boot SINTRAN, type the BRF-LINKER commands, read the output) moved into the
       extension.
    6. `nd100x` debugging with an in-extension DAP channel (gives Windows a debugger without WSL), then `nd500x`
       the same.

    What stays native: run on PC builds C with the user's C compiler; a WASM planc makes the C, it cannot build it.
    Gate for step 3: a fresh VS Code with only the `.vsix`, no tool on the PATH, compiles a probe `.npl`, assembles
    it, boots it in `nd100x` and stops at the first NPL line.
14. **User documentation** (section 7; PLAN.md row H6).
15. **The syntax tree for the editor** (section 8; PLAN.md row H2).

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

## 6. Name, home and the three tool steps (moved from `docs/plan-npl-mac-editor.md` phase 9, 2026-12-19)

Phase 9 of the NPL/MAC/editor plan, "one ND development extension; where it lives; WebAssembly at the very end"
(owner 2026-10-15), moved here as it was. Its todos are now steps 2, 8, 11, 12 and 13 of section 4.

Facts this rests on (read 2026-10-15):

- Naming standard `NAMING.md` ("Editor / tool plugin: host first, lowercase": `vscode-nd-dev`, `ghidra-nd100`, `rz-nd100`). The org
  has `vscode-nd-dev` (PUBLIC; it was `vscode-nd100-dev` when read), `vscode-nd100-assembly` (PUBLIC, the older name; the extension's `package.json` still says publisher
  `hackercorplabs` and the repository URL `HackerCorpLabs/vscode-nd100-assembly`), and `vs-extension-nd110-uc` (PUBLIC, the microcode
  editor, a name outside the standard).
- Visibility: `nd-lang`, `nd100-pcc`, `nd100-tools`, `pcc-nd500` are PRIVATE; `nd100x`, `nd500x`, `libdap`, `libsymbols`,
  `nd100-definitions` are PUBLIC. A public extension repository cannot carry a private repository as a submodule for the public; it can
  carry a built file. (`nd-lang` is public since 2026-11-28, `docs/TODO.md` state table.)
- `nd100x` has a WebAssembly front end (`src/frontend/nd100wasm`, Emscripten 4.0.8 in `~/repos/emsdk`) that links the debugger and
  `libdap`; `nd500x` has `BUILD_WASM`. `libdap` is in `nd100x` as a submodule. On Windows `nd100x` is built WITHOUT the debugger
  (`CMakeLists.txt`: "libdap/libsymbols not ported yet"), so native debugging today means the emulator runs in WSL or Linux.
- Our compilers and servers (`npl`, `planc-lsp`, `plancc`, `ndlink`, `mac`) include only `stdio`, `stdlib`, `string`,
  `ctype`, `fcntl`/`io.h` (binary mode); no threads, sockets or directory reading. `nd100-ld` and `nd100-as` likewise; the `pcc` driver
  (`cc/cc/cc.c`) forks its passes, the passes themselves do not.
- VS Code can run WASI programs inside an extension: `@vscode/wasm-wasi-core` 1.0.1 and `@vscode/wasm-wasi-lsp` 0.1.0-pre.1 are on
  npm (the "WebAssembly Execution Engine" extension; a language server over stdio). Not run in the session that wrote this.

### Name

`vscode-nd-dev` follows the standard (host first, then the subject; the subject is now ND, not ND-100). The extension id becomes
`nd-dev`, display name "ND Development", publisher `retrocorelabs` (the current `hackercorplabs` must go in the same change). GitHub
keeps a redirect from `vscode-nd100-dev`; the `.git/config` of every clone gets the new URL. `vscode-nd100-assembly` is the older
repository with the same extension; it stays or is archived, the owner's call.

### Where the extension lives: three ways, best first

1. **Its own repository `vscode-nd-dev`, the tools as externals only when they are built into it.** The extension is a product of many
   repositories (nd-lang, nd100-tools, nd100-pcc, pcc-nd500, nd100x, nd500x, libdap, libsymbols, nd100-definitions), so it belongs to
   none of them. In the early phases it calls programs found on the PATH or named in settings (what `vscode-nd-dev` does today, and
   what the owner wants as the override anyway). Later phases add submodules and build steps for the tools it embeds. Release: a `.vsix`
   on the GitHub release of this one repository, built by its workflow (`release-vsix.yml` exists). Cost: versions of the tools and the
   extension are kept in step by the submodule pins; a private tool repository is pinned but not fetchable by the public until it is
   public (binaries built from it can still ship).
2. **Inside nd-lang** (`vscode/` and `vscode-npl/` today). Cost: the emulator and `nd100-tools` parts of the extension do not belong to a
   compiler repository; the .NET generator of the `ndasm` data would come into a C repository; nd-lang is private, so the `.vsix` cannot
   be released from it; two small client extensions already exist there and would have to merge. Easiest for the NPL part, worse for all
   the rest.
3. **Keep several extensions** (an extension pack). Cost: three installs, three READMEs, shared settings in three places; the owner
   already said one extension.

### Tools inside the extension, in three steps (the last is WebAssembly)

- **Step 1, PATH and settings (phases 3 to 4c of `docs/plan-npl-mac-editor.md`).** Every tool is a setting with a PATH default (`nd-dev.tools.npl`, `.mac`, `.plancc`,
  `.ndlink`, `.nd100as`, `.nd100ld`, `.pcc`, `.nd100x`, `.nd500x`); the settings panel of `vscode-nd-dev` shows them. This stays for
  good as the override and the upgrade path, whatever the later steps bring.
- **Step 2, native binaries in the package.** One `.vsix` per platform (`vsce package --target win32-x64 | linux-x64 | darwin-arm64`)
  with the tools under `bin/<platform>/`; a setting left empty means the bundled one. The emulators are the exception on Windows (no
  debugger there), so a Windows user still debugs through WSL in this step. Gain: "no external tools" for compiling and the language
  servers, long before WebAssembly.
- **Step 3, WebAssembly (the very end).** Each tool built with Emscripten or wasi-sdk to a WASI program and run by `wasm-wasi-core`
  inside the extension, the workspace mounted as its file system; the language servers through `wasm-wasi-lsp`. What the facts say:
  - the compilers, assemblers, linkers and language servers: plain C with files and stdio, no reason found that blocks a WASI build;
    `pcc` needs the extension to run its passes one by one instead of the forking driver. Not tried yet; the first todo is to build
    `npl` (compiler and `--lsp`) as WASI and run a probe through them in the extension.
  - the emulators: `nd100x` already builds for the browser with the debugger inside; for the extension the DAP must flow over a
    message channel instead of TCP (an in-extension debug adapter that passes DAP messages into the WebAssembly instance), and the
    console over a pseudo-terminal. Biggest piece; it also gives Windows users a debugger without WSL. `nd500x` the same, after.
  - then the extension works with nothing installed, on every platform VS Code runs on, including the web; the settings of step 1
    still override any tool.

## 7. User documentation (moved from `docs/tools/editor-plan.md` section 6, 2026-12-19)

The row that carries it is PLAN.md H6. State there on 2026-12-19: the pages in `docs/plugin/` (writing code, reading
code, errors and lint rules, what works where) are written and on the docs site; install, build, run, debug,
settings and problems stay in `vscode-npl/README.md`. Left: item 9's test, and the pictures.

The list as it was written (2026-10-13):

Written for someone who codes PLANC, not for someone who builds the compiler. A folder `docs/plugin/` and the
extension's own README, with one page per task, each with a screenshot or a short recording taken by a person (no
screenshots of the desktop are taken by a session):

1. Install and first project: install the `.vsix`, choose the target, open a `.PLNC` file.
2. Writing code: colours, completion, signature help, snippets, formatting, folding.
3. Reading code: outline, hover, go to definition, find references, rename, include links.
4. Errors: how messages show up, what a quick fix does, which lint rules exist and how to turn one off, how many chained
   errors are shown and why the compiler stops sooner than the editor.
5. Build: the tasks for host, ND-500 and ND-100, the output files, where the assemblers and libraries are found.
6. Run and debug: for each target, how to start, set a breakpoint, step, look at variables, the limits.
7. Settings: every setting with its default and effect.
8. Troubleshooting: the server does not start, WSL not found, wrong path, no output.
9. A feature table that says per target what works (host, ND-500, ND-100), kept in step with the code by a test that
   reads the server's capability list and the table.

## 8. The syntax tree for the editor (moved from `docs/tools/editor-plan.md` section 3, 2026-12-19)

The row that carries it is PLAN.md H2 (trivia, error nodes, round trip; none of it built). The owner chose to grow
the present tree (Q17, 2026-10-13). `planc_root` exists (`src/planc/fe/planc.h`, checked 2026-12-19). What the
tree is to become, as written on 2026-10-13:

1. **Lossless.** Every token is in the tree, with the comments and blanks before it (leading and trailing trivia). The
   source text can be written back from the tree byte for byte. This is what formatting, rename and quick fixes
   need.
2. **Error tolerant.** A malformed construct becomes an error node that holds the tokens it swallowed, and parsing goes
   on at the next point where a statement or declaration can start. A file that is being typed still has a tree.
3. **Ranges everywhere.** Each node has a start and end offset, so the language server never recomputes positions.
4. **Uses recorded.** Each use of a name points to its declaration, and each declaration has a list of its uses.
   References and rename then need no second pass.
5. **Stable to walk.** A public read-only API (`planc_root`, a node kind, children, range, text) that does not expose
   `fe_node` itself, so the compiler may change its inside.

The way, as recommended then: step one adds trivia, ranges and error nodes to the tokens and nodes and proves with
the existing unit suite and the byte tests that no output of the compiler changes. Step two adds the recovery that
the editor wants, behind an option the compiler does not set (the same way `max_chained_illegal_characters` already
differs between `planc` and the linter). Step three adds the use lists and the public API. Which of points 3 to 5
and steps two and three are built today was not checked on 2026-12-19 beyond `planc_root` existing.

Tests for the tree:

- The tree written back is the source file, for every file under `tests/` and `tests/corpus` (round trip).
- For every probe that has a real compiler message, the tree path and the old path give the same messages.
- A set of broken files (each probe with a message, cut at every statement) must give a tree and no crash; run under the
  sanitizers.
- Ranges: every node's range lies inside its parent's, and the children do not overlap.
