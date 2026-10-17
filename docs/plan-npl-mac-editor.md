# Plan: NPL compiler complete, a working VS Code extension, the MAC assembler in this repository

**Next:** phase 1, the version J units (8 differ; cause B is done, go on with C, D, E, F), then phase 2.
The handoff of 2026-10-15 is `docs/npl/handoff-2026-10-15.md`.

This file holds outstanding work only. A finished todo is deleted; its facts go into `docs/npl/*.md` or `docs/mac-c-move-plan.md`.
Each phase has a gate that is measured, never assumed. Reference material (the language, the oracle, the measured rules) stays in
`docs/npl/plan.md` sections 1 to 6, 8 and 9 and in `docs/npl/compiler-internals.md`; the facts behind phases 5 and 6 are in
`docs/mac-c-move-plan.md`. Defects are the owner's, in `BUGS.md`; this file names them so the owner can enter them.

## Where it stands (measured 2026-10-15)

| What | Result | How measured |
|---|---|---|
| NPL probes (`tests/npl/probes`) | 1223 equal, 32 in `OPEN`, 0 different (2026-10-17, after MW, QB, GH, QC, GL, PS, GF, GP, VO, LS, EF, FR, LB, LD, GK, ZR, EE, QD probes) | `tools/npl/compare.sh` |
| NPL listings (`NAME.list` beside 294 probes) | 291 checked, all equal; 3 belong to open probes | `tools/npl/compare.sh` with `npl --list=FILE` |
| SINTRAN units s3vs-4 (`tests/npl/sintran/MATCH`) | 44 of 45 equal; U38 differs (after an error). U44 and U45 have their real texts from a boot of their own each: in the one-boot batch U44 ran out of pages and U45 gave no text | `tools/npl/compare-units.py` in WSL |
| SINTRAN units version J (`NPL-SOURCE-2/NPL-CLEAN`, J01..J25) | 15 of 23 with a real text equal (J01 J02 J05 J09 J10 J11 J12 J13 J16 J18 J20 J21 J22 J23 J24); J15 and J19 gave no real text; 8 differ | real texts from boots of their own, 2026-10-15; compared 2026-10-17; see phase 1 |
| Object check (phase 5 of the NPL plan) | 622 of 622 BRF equal | `tools/npl/object-check.sh`, 2026-10-14 |
| `cmake` in WSL, Debug with `-fsanitize=address,undefined` | 27 of 27 pass (2026-10-15, tree `3f60441`) | `/tmp/cmks`, gcc 11.4 |
| `build.bat test` on Windows | 27 tests, none failed (2026-10-15, same tree) | MinGW gcc 16.2, `-O3` |
| NPL unit tests | 2566 checks, 0 failed (2026-10-17; also with the sanitizers, with `npl_lsp_tests` 30 and `npl_grammar`) | `npl_unit_tests` |
| `npl --lsp` (was `npl-lsp` until 2026-10-15) | diagnostics only: `initialize`, `shutdown`, `exit`, `didOpen`, `didChange`, `didClose`, `didSave`, `publishDiagnostics`; `npl_lsp_unit` passes | `src/npl_lsp/npl_lsp.c`, `tests/npl/test_lsp.c` |
| VS Code extension `vscode-npl` | compiles (`tsc`), packaged as `npl-0.1.0.vsix` (7 files, no server inside), installed on this machine as `retrocorelabs.npl`; `npl-lsp` is NOT on the PATH here, so the installed extension shows its "could not be started" message and gives colouring only | `npm run compile`, `unzip -l`, `code --list-extensions`, `which npl-lsp` |
| `mac` assembler (`src/mac`) | `mac_unit` 756 passed, 0 failed in WSL (also under the sanitizers) and with MinGW gcc 16.2 | ctest `mac_unit` |

## Phase 1: the NPL compiler is complete against the real compiler

"Complete" means: every probe equal, every SINTRAN unit with a real text equal, and every construct the corpus uses understood from a
probe. Nothing is implemented from the manual alone (`copy-the-real-compiler` rule).

- [ ] **A line for the owner's `docs/BUGS.md` (not entered yet):** "U38 differs only after `WRDMT+0 ILL. DISP` (the prelude's
      `DISP SUWA=SYUWA` fails): from there real and ours both print ILL. OPERATION lines, but ours says ERROR IN IF -WIMFL- at
      `WRDMT+30` and writes `MIN (HOME` at source line 300. Not matched by the 2026-10-14 decision (no matching after an error).
      The 32 `OPEN` probes are the same kind (28 junk statements over 128 bytes, Y605 after a failed `DISP`) or forms no real
      source uses (Y701, Y702, Y711, the `#` constants)."
- [ ] **Version J units (J01..J25 from `NPL-SOURCE-2/NPL-CLEAN`), 8 differ.** Made with `clean-unit.py` then `add-prelude.py`,
      each run in a boot of its own (`runj.sh` in the handoff). The first difference of each, grouped by cause; each cause is one
      task: find it in Ghidra or with a probe, fix, rerun all units and probes.
  - [ ] **B. ERROR IN DATA EXPR where ours says ILL. STATEMENT** at the same place (J05 console 30, J07, J08, J09, J20, J22,
        J23, J25). In J07, J08, J23 and J25 the real text goes on with a `SUBR` label line (`ERRMO=*`, `APIOC=*`) or a
        `NAME=value` line that ours does not write. Read the source line before each first message. Done 2026-10-17: a quote
        whose data expression fails before any name (QB01..QB12) - J05 equal, J25 and J07 consoles equal (J25 text differs at
        1324, J07 at 181), J08 first difference at 459 (was 53). Done 2026-10-17: a refused operator statement outside a SUBR
        (GH01..GH24) - J23 equal, J22 text equal; a command line lost with an error (QC01..QC09) - J09 writes its text now
        (differs at line 59, wrote none before); labels after a refused statement, a variable before a colon, PSID with no
        DISP (GL01..GL18, PS01..PS05); jump targets first named there are global (GF01..GF10) - J21 equal, J24 differs at 882.
        A pointer declared outside a SUBR (GP01..GP06) - J09 equal. The name in ILL. OPERATION, the listing after RBUS, the
        closing % (VO, LS, EF probes) - J22 equal. A FOR whose start value is in error (FR01..FR07) - J24 differs at 1700 (was
        882). Text skipped by a false @LIB (LB01..LB08, LD01..LD07) - J24 and J13 equal. A refused label sets the refused
        state, a bare 0 writes nothing (GK01..GK05, ZR01..ZR07) - J20 equal. Every unit of B is equal now; J07, J08 and J25
        still differ for other causes (to be read again from the compare output).
  - [ ] **C. ERROR IN ELEMENT where ours says ILL. STATEMENT** (J01, J03, J04 first messages, numbers one or two lines apart).
        Part done 2026-10-17: the line lost after an ERROR IN ELEMENT reads its first statement (EE01..EE12); J01 now differs
        at 657, J02 at 312, J03 at 469, J04 at 746; a statement lost after a lone quote still gives its ERROR IN ELEMENT
        (QD01..QD04) - J01 equal; a lost MAC line is not read (EE13 EE14) - J02 equal. Next: J03 at 468 (BUFFER FULL), J04
        at 746 (DOUBLE DEF).
  - [ ] **D. MAC commands inside NPL lines:** `SGNUM; )KILL TEMP;TEMP=SGNUM+1;...` (J24) and `" *)KILL YENDC; YENDC=*` (J20):
        the real compiler writes nothing for them, ours writes `LDA I (TEMP`.
  - [ ] **E. Single cases:** J06 a lone `0` in the operand column (`*POF` after `CALL SETSTACK(0)`); J13 END OF FILE where ours
        says ILL. STATEMENT; J14 ILL. ELEM -OUT- where ours says ILL. STATEMENT; J17 our text is cut at `CO` (the 512-byte END OF
        FILE cut) where the real one goes on with `COPY ST DA`; J21 `BFDIS+0 ILL. OPERATION -TADRG-`.
  - [ ] **F. J15 and J19 gave no real text** (10 and 9 lines; the oracle reports that the compiler did not come back). Run them
        again with a long limit, as Y264 was, before calling it a hang.
  - Gate: add every J unit that becomes equal to `tests/npl/sintran/MATCH` (next to the U units). After cause A (2026-10-17)
    J01, J21 and J22 differ later (first difference at line 567, 195 and 104, was 2, 65 and 34); no J unit is equal yet
    beyond the five.
- [ ] **Small known gaps, unused by real code** (kept so nothing is forgotten; do them only if a real source needs them): the tab in
      the listing (Y660, four blanks, rule unknown); the `###...#` text constant, element 3C (Y701); the sign path at 6200 for
      `TAD:=-1.5` (equal by a general error path, not decoded); the element 3C as the first element of a data expression.
- Gate: `tests/npl/probes/OPEN` is empty or every line in it is a `BUGS.md` entry; `MATCH` names every equal unit (44 U units
  today, the J units as they become equal); the listing test passes.

## Phase 2: table refactor of `src/npl` (owner, 2026-10-14)

- [ ] Each stage in `docs/npl/plan.md` phase 7b (`COL_*`, `MEM_MN`, `OPND_FORM`, `ERR`, `JUMP_FORM`, `REL_FORM`, `CONST_LOAD`,
      `STMT_TABLE`, register widths and shifts) becomes a table; after each stage all probes and every unit in `MATCH` are byte-equal.
- [ ] Decide with the owner whether the per-construct parsing rules (about 100 `measured:` branches) get a grammar table (phase 7c).
- Gate: the same numbers as phase 1 after every stage.

## Phase 3: the language server does what an editor needs

Today `npl --lsp` publishes diagnostics and nothing else. Each feature gets its unit tests in `tests/npl/test_lsp.c` (strings in,
JSON out, no process), and each uses the compiler's own tables, never a second parser.

- [ ] Colour every probe and unit with the grammar and compare with the compiler's own token classes (`npl --grammar` and the
      generated word rules are done: test `npl_grammar`, `vscode-npl/scripts/gen-grammar.js`).
- [ ] A colouring grammar for MAC text generated from `mac --grammar` (done: `mac --grammar`, the `)` commands as one dispatch
      table, test [20] in `mac_unit`; the whole TSS build with the table: 53 of 53 files equal to the old if-chain).
- [ ] `textDocument/documentSymbol`: `SUBR` names, labels, `DISP`/`BASE` names, globals; gives the outline and breadcrumbs.
- [ ] `textDocument/definition`: a label, a `SUBR` name or a variable goes to its declaration; names cut to five characters the way
      the compiler cuts them, so `INTEGER` and `INTEG` are one name.
- [ ] `textDocument/hover`: the declaration line, the five-character name the compiler uses, and for a MAC word the note that it is
      one (the `macwords.inc` table).
- [ ] `textDocument/completion`: statement words, the declared names in scope, the registers.
- [ ] Large files: the 44 units (up to several thousand lines) in under a second per change; measured with the unit sources.
- [ ] The modern message form (`--messages=modern`, gcc shape) is documented in the extension README for make-style use.
- Gate: `npl_lsp_unit` covers every method the server answers; each method is tried on one unit source in the test.

## Phase 4: the VS Code extension works out of the box

"Works" means: install the `.vsix`, open an `.npl` file, see colouring and the compiler's diagnostics, with no PATH work. Today the
server is not inside the package and is not on the PATH, so an installed extension gives colouring only.

- [ ] Ship the server inside the extension: `bin/<platform>/npl[.exe]`, one `.vsix` per platform (`vsce package --target
      win32-x64`, `linux-x64`), `npl.serverPath` default empty meaning "the bundled one", a set value wins. Needs phase 0 for the
      Windows binary.
- [ ] A build script in `vscode-npl/` that builds the server (CMake Release) and packages; the README says exactly that.
- [ ] Extension tests with `@vscode/test-electron`, headless: open a probe file, wait for `publishDiagnostics`, compare the codes and
      ranges with the compiler's JSON form; one test per feature of phase 3 as it lands. These run from `npm test`, never on the
      owner's open editor.
- [ ] Grammar tests: tokenise every probe and every unit with `vscode-tmgrammar-test` snapshots, so a grammar change is seen.
- [ ] The grammar: check the five-character word rule against `macwords.inc` and the statement words of the compiler so the
      colouring and the compiler agree on what is a word.
- [ ] Version `0.2.0`, a `CHANGELOG.md`, the `.vsix` attached to a nd-lang release once the repository is public.
- Gate: on this machine, `code --install-extension` of the packaged `.vsix`, open `tests/npl/probes/Y237*.npl`, the diagnostics the
  test expects show in the Problems view (the owner looks; nothing drives his editor). `npm test` passes headless.

## Phase 4b: compile, assemble and run from the editor (owner 2026-10-15: part of "working")

What exists today, read from the tools (nothing here is assumed):

| Tool | Writes | Debug information it can give |
|---|---|---|
| `npl IN.npl OUT.mac OUT.diag OUT.map` | MAC text, messages (classic, modern, json) | `OUT.map`: one NPL line number per MAC line |
| `mac -b FILE -e ENTRY -L LIST -o IMG` (`src/mac`) | bootable BPUN, memory image, symbol list | `-L`: one row per source line, `file:line address words statement` |
| `plancc --target 500` + `ndlink` | `:DOM` (the real linker's link information, `src/ndlink/linkinfo.c`) | the symbol table of the domain; no line table |
| `plancc --target 100` + `nd100-as` + `aout2brf` | a.out, then BRF for the real BRF-LINKER under SINTRAN | the a.out symbol table; no line table |
| `nd100x --boot=bpun --image=X --debugger` | runs a bare ND-100 from a tape image | DAP on port 4711 (`src/debugger/debugger.c`): launch, attach, source and instruction breakpoints, stack, scopes, step with granularity, source, disassemble, read memory; symbols from a.out, STABS, or a map file in the `libsymbols` form `file:line -> address` (octal 6 digits or hex) |
| `nd500x --monitor ... --dap 4711` | runs a `:DOM` under the SINTRAN shell | DAP (`src/debugger/dap_adapter.c`): the same set plus data breakpoints, set variable, symbol list, console; symbols from an a.out only (`ndlib_symbols_load`), nothing from a `:DOM` or a map file |
| `vscode-npl`, `vscode` (PLANC) | colouring and diagnostics | no `debuggers`, `tasks` or `commands` contribution yet |

- [ ] Commands and tasks in the NPL extension: "NPL: compile" (`npl`, messages into Problems), "NPL: assemble" (`mac -b`, BPUN next to
      the source), "NPL: run" (`nd100x --boot=bpun`, console in a VS Code terminal). The paths of `npl`, `mac` and `nd100x` are settings;
      `npl` and `mac` ship inside the extension (phase 4), `nd100x` does not.
- [ ] The same three for a `.mac` file (assemble, run).
- [ ] PLANC: "compile" for the three targets through `plancc`, "link" through `ndlink`, "run on nd500x". Another session is building PLANC
      (owner 2026-10-15); the extension only calls the programs, and asks nothing of their code.
- Gate: a probe `.npl` goes from source to a running `nd100x` with the three commands; the output is the one the oracle lane shows.

### What `vscode-nd100-dev` already has (read 2026-10-15, `RetroCoreLabs/vscode-nd100-dev`, 7 commits, last 2026-09-08)

The owner's ND-100 extension (`nd100-dev` 0.0.4, folder `extension/`, language `ndasm` = `nd100-as` assembly) is the pattern to
copy or to extend:

- **Debugging is done the way option (a) describes.** `src/debugger.ts` (340 lines): a `DebugConfigurationProvider` fills the launch
  configuration (`program` = the `.out`, `mapFile` = `.map` for assembly or `.srcmap` for C, `sourceFile`, `stopOnEntry`, `autoLaunch`,
  `port`, `sourcePaths`); a `DebugAdapterDescriptorFactory` spawns `nd100x -d -p PORT`, waits for its "listening" line and returns a
  `DebugAdapterServer(port)`, so VS Code speaks DAP to the emulator directly. Only `launch` is supported. Breakpoints are contributed for
  `ndasm` and `c`.
- **The line table is the `.srcmap` file written by `nd100-ld -m`** (`nd100-tools/nd100-ld/docs/nd100-ld.md`, "Source map"): lines
  `filename:line -> 000034` (octal), then from STABS `FUNC`/`PARAM`/`LOCAL` lines for C. `nd100x` reads the lines with `libsymbols`
  and the C part with `symbols_load_srcmap_debug`. So `mac` has to write exactly this form with NPL lines (from the `npl` map) and the
  MAC lines; no new format.
- **Build integration:** a `TaskProvider` (`nd100: compile | assemble | link | build | make | clean`) with `ShellExecution` of
  `nd100-nd-bsd-pcc -S -g`, `nd100-as`, `nd100-ld -m`; problem matchers `$nd100-pcc`, `$nd100-as`, `$nd100-ld`; commands that run the
  tasks; a settings panel (`settingsPanel.ts`, 437 lines) for tool paths, flags, include and library paths, the DAP port. Tools are
  looked up on the PATH (`command -v`), nothing is bundled.
- **Language features from data:** hover, completion, signature help, inlay hints, formatting for `ndasm`, all from
  `src/generated/generatedData.ts` (5997 lines) and a TextMate grammar, both generated by a .NET 9 tool from the `nd100-definitions`
  YAML submodule. No language server.
- **No tests** of any kind. Dependencies: `vscode-jsonrpc`, `@vscode/debugprotocol` only.

What to take from it for NPL and PLANC: the descriptor factory and the launch configuration shape (one `debuggers` type per emulator,
`program` + `mapFile` + `sourceFile`), the task provider with problem matchers (our modern message form is already the gcc shape), the
settings for tool paths with PATH lookup, and `.srcmap` as the one line-table format. What not to take: the .NET code generator (our
words come from the compiler's own tables through the language server), and the absence of tests.

## Phase 4c: debug with DAP, stepping the source and the assembly

The emulators already speak DAP; what is missing is the line table from our tools to the emulator, and the `debuggers` contribution
in the extensions. Three ways to carry the line table; the owner picks (D1):

- **(a) One map file, read by the emulators.** `nd100x` already reads `file:line -> address`. `mac` writes it from `-L` and the `npl`
  map (so the lines are NPL lines, with the MAC lines as a second map for the assembly view); `ndlink`/`plancc` write the same form for
  a `:DOM`. `nd500x` needs a map loader (its repository, a small change). The extension then only starts the emulator and hands VS Code
  the port (`DebugAdapterServer`); no adapter code of our own. Cost: a change in `nd500x`; a check that `nd100x` loads the map when the
  program is a BPUN boot and not an a.out (not verified; `launch` only probes for a.out). Gain: one format, both emulators, stack and
  breakpoints are the emulator's own.
- **(b) A TypeScript adapter in the extension** between VS Code and the emulator, translating lines to addresses with our map files and
  using instruction breakpoints only. Cost: a second program that knows symbols, stack traces translated back by hand, and every DAP
  request passed through; gain: no emulator change.
- **(c) Both**: (a) for `nd100x` now, (b) only until `nd500x` has the loader. Cost: two code paths that must then be removed again.

- [ ] `debuggers` contribution: type `nd100x` (program = BPUN, map, entry) and type `nd500x` (domain, map); the extension starts the
      emulator with `--debugger`/`--dap` and connects; stop on entry; the console in a terminal.
Measured 2026-10-15 on `nd100x` (the `mcp__dap-debugger` tools, a 6-line NPL loop: `npl` then `mac -b ex.bpun -e S -S ex.srcmap
-n ex.npl ex.map`, then `nd100x --boot=bpun --image=ex.bpun --debugger`): the launch takes the `.srcmap` with a BPUN boot (no
emulator change needed for that); the entry maps to `ex.npl:2`; step by line goes `ex.npl:2` to `:3`; a breakpoint on NPL line 6
stops there with A = 5 (the loop ran to its end); step by instruction works; `disassemble` gives the ND-100 words; the registers
scope shows A, T, X, B, L, D, P, STS and the internal registers. One defect found and fixed: the stack frame carried line 0 and no
source, because `nd100x` kept an empty C debug info table when the map had no `FUNC` lines; fixed on the `nd100x` branch
`dap-map-only-source` (commits `76cb227` and `e31ad7c`, 90 of 90 nd100x tests pass, frame now `ex.npl` line 2 then 3). Waiting for the owner's review.
Still open from that run: the frame name is `<unknown>` (the map has no label names), `disassemble` gives no source line per
instruction, and the program sits at address 0 (no location set in the NPL text).

- [ ] Label names in the map (a `FUNC:` or symbol line per `SUBR` and label, in a form `libsymbols` reads), so frames are named.
- [ ] Source line per instruction in `disassemble`: done on branches for review, libdap `disasm-source-line` (`aa33549`, the response
      carries location and line) and nd100x `dap-disasm-source-line` (`b9bc216`, on top of `dap-map-only-source`; measured: every
      instruction of the NPL test program carries its NPL line, 90 of 90 nd100x tests pass). Left: VS Code's Disassembly view with it.
- [ ] A load address for a bare NPL program (`mac` location before the NPL text, without breaking the `-n` keying by the first file).
- [ ] NPL globals by symbol in a variables scope; NPL has no frames, so no locals.
- [ ] PLANC on `nd500x`: a line table from `plancc` (it knows the source line of every instruction it writes) through `ndlink` into the
      map; locals need debug information no tool writes today, so they are a later item.
- [ ] PLANC on `nd100x` under SINTRAN: the `:PROG` is loaded by the real BRF-LINKER at an address our tools do not choose; the map must
      be relocated by the load address (readable from the linker's output). Last, after the two above.
- Gate: F5 on a probe `.npl` stops at the first NPL line in `nd100x`, steps by NPL line and by instruction, shows the registers; the
  same for a PLANC program on `nd500x`.

## Phase 5: the MAC assembler comes into this repository (go-ahead given 2026-10-15)

Steps 1 to 3 of `docs/mac-c-move-plan.md` are done (pin `074744d`). TSS is not touched.

- [ ] `build.bat test` on Windows runs `mac_unit` as part of the whole (blocked by phase 0; the target alone passes on Windows today).
- [ ] `docs/PLAN.md` (the owner edits it) gets the line: "MAC assembler: `src/mac`, test `mac_unit` 756; BRF output is phase 7 of `docs/plan-npl-mac-editor.md`".
- Gate: `mac_unit` 732 passed in WSL and on Windows; the rest of `ctest` unchanged.

## Phase 6: TSS switches to the submodule (waits until nd-lang is public, owner 2026-10-15)

Steps 4 to 8 of `docs/mac-c-move-plan.md`. Not before nd-lang is public: TSS is public and a public clone cannot fetch a private
submodule. No TSS push from this machine until the owner says so.

- [ ] TSS branch: submodule `external/nd-lang` at the pin; thin `mac-c/Makefile` (`$(MAKE) -C ../external/nd-lang/src/mac
      BUILDDIR=$(abspath build)`), `check_coverage.sh` pointed at the submodule, `mac-c/README.md` rewritten, the seven docs updated,
      `README.md` says `--recurse-submodules`, `make build` stops clearly when the submodule is empty.
- [ ] Checks from a fresh `--recurse-submodules` clone: `make build`, `make check-encoding`, `make golden`, `make verify-repo`,
      `git status` clean (tracked `Build/` byte-equal).
- [ ] `release.yml`: `submodules: recursive`; run by `workflow_dispatch` on the branch; passes.
- [ ] Merge; afterwards every pin bump repeats the checks above.
- [ ] While there: the release text names `github.com/HackerCorpLabs/nd100x`; the owner says whether to change it in the same branch.

## Phase 7: BRF output in `src/mac` (NPL plan phase 8, Q-NPL3 b)

- [ ] `mac` writes BRF (the format `src/brf` already reads and `brfdump` prints) for the `)9ASSM` output; measured against the real
      MAC's BRF of the 622 equal probe texts from the oracle lane (`tools/npl/object-check.sh` keeps them).
- [ ] The TSS golden build is unchanged by it (phase 6 pin bump checks).
- Gate: 622 of 622 BRF equal on the host, no oracle boot.

## Phase 8: later, each its own go-ahead

- [ ] nd-lang public when PLANC, NPL and MAC are done (owner 2026-10-15); then the TSS token goes.
- [ ] Reverse NPL (`docs/npl/reverse-npl.md`, Q-NPL7 a): after phase 1.
- [ ] `MODULE`/`IMPORT`/`EXPORT` (Q-NPL6): only if a probe or the binary gives the syntax; the SINTRAN sources never use it.
- [ ] FMAC: oracle experiments feeding `(SYSTEM)FMAC-1408D:PROG` small inputs; not started, not planned in detail.

## Phase 9: one ND development extension; where it lives; WebAssembly at the very end (owner 2026-10-15)

Facts this rests on (read 2026-10-15):

- Naming standard `NAMING.md` ("Editor / tool plugin: host first, lowercase": `vscode-nd100-dev`, `ghidra-nd100`, `rz-nd100`). The org
  has `vscode-nd100-dev` (PUBLIC), `vscode-nd100-assembly` (PUBLIC, the older name; the extension's `package.json` still says publisher
  `hackercorplabs` and the repository URL `HackerCorpLabs/vscode-nd100-assembly`), and `vs-extension-nd110-uc` (PUBLIC, the microcode
  editor, a name outside the standard).
- Visibility: `nd-lang`, `nd100-pcc`, `nd100-tools`, `pcc-nd500` are PRIVATE; `nd100x`, `nd500x`, `libdap`, `libsymbols`,
  `nd100-definitions` are PUBLIC. A public extension repository cannot carry a private repository as a submodule for the public; it can
  carry a built file.
- `nd100x` has a WebAssembly front end (`src/frontend/nd100wasm`, Emscripten 4.0.8 in `~/repos/emsdk`) that links the debugger and
  `libdap`; `nd500x` has `BUILD_WASM`. `libdap` is in `nd100x` as a submodule. On Windows `nd100x` is built WITHOUT the debugger
  (`CMakeLists.txt`: "libdap/libsymbols not ported yet"), so native debugging today means the emulator runs in WSL or Linux.
- Our compilers and servers (`npl`, `planc-lsp`, `plancc`, `ndlink`, `mac`) include only `stdio`, `stdlib`, `string`,
  `ctype`, `fcntl`/`io.h` (binary mode); no threads, sockets or directory reading. `nd100-ld` and `nd100-as` likewise; the `pcc` driver
  (`cc/cc/cc.c`) forks its passes, the passes themselves do not.
- VS Code can run WASI programs inside an extension: `@vscode/wasm-wasi-core` 1.0.1 and `@vscode/wasm-wasi-lsp` 0.1.0-pre.1 are on
  npm (the "WebAssembly Execution Engine" extension; a language server over stdio). I have not run them in this session.

### Name

`vscode-nd-dev` follows the standard (host first, then the subject; the subject is now ND, not ND-100). The extension id becomes
`nd-dev`, display name "ND Development", publisher `retrocorelabs` (the current `hackercorplabs` must go in the same change). GitHub
keeps a redirect from `vscode-nd100-dev`; the `.git/config` of every clone gets the new URL. `vscode-nd100-assembly` is the older
repository with the same extension; it stays or is archived, the owner's call.

### Where the extension lives: three ways, best first

1. **Its own repository `vscode-nd-dev`, the tools as externals only when they are built into it.** The extension is a product of many
   repositories (nd-lang, nd100-tools, nd100-pcc, pcc-nd500, nd100x, nd500x, libdap, libsymbols, nd100-definitions), so it belongs to
   none of them. In the early phases it calls programs found on the PATH or named in settings (what `vscode-nd100-dev` does today, and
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

- **Step 1, PATH and settings (phases 3 to 4c).** Every tool is a setting with a PATH default (`nd-dev.tools.npl`, `.mac`, `.plancc`,
  `.ndlink`, `.nd100as`, `.nd100ld`, `.pcc`, `.nd100x`, `.nd500x`); the settings panel of `vscode-nd100-dev` shows them. This stays for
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

- [ ] Rename the repository and the extension (name, id, display name, publisher, URLs); fix the stale `hackercorplabs` publisher.
- [ ] Move the 70-line start code and the manifest entries of `vscode-npl` and `vscode` into the one extension; the grammars are
      generated by the compilers (D6) and come through `external/nd-lang`; the two folders in nd-lang stop being extensions.
- [ ] Step 1 settings and the task provider for `npl`, `mac`, `plancc`, `ndlink` with problem matchers for the modern message form.
- [ ] Step 2 per-platform packages (after phase 0 gives a Windows build of the servers).
- [ ] Step 3, in order: `npl` (compiler and `--lsp`) as WASI (the proof), then `mac`, `plancc`, `ndlink`, the `nd100-tools`, the `pcc` passes,
      then `nd100x` with an in-extension DAP channel, then `nd500x`.
- Gate for step 3: a fresh VS Code with only the `.vsix`, no tool on the PATH, compiles a probe `.npl`, assembles it, boots it in
  `nd100x` and stops at the first NPL line.

## Decisions still open (asked through the question tool, recorded here when answered)

- D1 (answered 2026-10-15): "working" is phases 3, 4, 4b and 4c: the full editor support, compiling and running from the editor, and
  DAP debugging with source and assembly stepping. Open: which of (a), (b), (c) of phase 4c carries the line table, and whether the
  `nd500x` map loader and the `nd100x` BPUN-plus-map check are done by this track.
- D2 (answered 2026-10-15): another session is building PLANC; this track does not touch `lint.c` or `emit.c`. The Windows server
  binary is built with a plain `gcc` line (like `src/mac`) until the PLANC track makes `build.bat test` pass.
- D3 (answered 2026-10-15): ONE extension, `vscode-nd100-dev` extended; the name, the home repository and the WebAssembly order are in phase 9 (name and home asked; WebAssembly is the last step, owner).