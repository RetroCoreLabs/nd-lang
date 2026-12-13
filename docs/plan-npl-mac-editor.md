# Plan: NPL compiler complete, a working VS Code extension, the MAC assembler in this repository

**Next:** nothing is open that does not need the owner or another repository: see the items still open in each phase (phase 2 7c at the very end, 4c the NPL debug leftovers, 6 TSS takes the submodule, 8, 9 rename and the rest of the WebAssembly work).
The handoff of 2026-10-31 is `docs/npl/handoff-2026-10-31.md` (the compiler); the one of 2026-10-18, `docs/npl/handoff-2026-10-18.md`, still covers the server, the extension and `mac`.

This file holds outstanding work only. A finished todo is deleted; its facts go into `docs/npl/*.md` or the phase itself.
Each phase has a gate that is measured, never assumed. Reference material (the language, the oracle, the measured rules) stays in
`docs/npl/plan.md` sections 1 to 6, 8 and 9 and in `docs/npl/compiler-internals.md`; the facts behind phase 6 are in phase 6 below. Defects are the owner's, in `BUGS.md`; this file names them so the owner can enter them.

## Where it stands (each row dated)

| What | Result | How measured |
|---|---|---|
| NPL probes (`tests/npl/probes`) | 1475 equal, 0 open (2026-12-05) | `npl_unit_tests`, which compares every probe with the real compiler's golden text |
| NPL listings (`NAME.list` beside the probes) | 516 checked, all equal (2026-10-31) | `tools/npl/compare.sh` with `npl --list=FILE` |
| SINTRAN units s3vs-4 (`tests/npl/sintran/MATCH`) | all 45 equal (U38 joined 2026-10-31). U44 and U45 have their real texts from a boot of their own each: in the one-boot batch U44 ran out of pages and U45 gave no text | `tools/npl/compare-units.py` in WSL |
| SINTRAN units version J (`NPL-SOURCE-2/NPL-CLEAN`, J01..J25) | all 25 equal in text and console (J15 and J19 have an empty text on both sides), 2026-10-18 | `compj.sh` of the handoff (real texts from boots of their own) |
| Object check (phase 5 of the NPL plan) | 622 of 622 BRF equal | `tools/npl/object-check.sh`, 2026-10-14 |
| `cmake` in WSL, Debug | 67 of 67 ctest groups pass (2026-12-05, without `--nd100`) | `tools/run-gates.sh` |
| `build.bat test` on Windows | 27 tests, none failed (2026-10-15, tree `3f60441`) | MinGW gcc 16.2, `-O3` |
| NPL unit tests | 3051 checks, 0 failed (2026-12-05) | `npl_unit_tests` |
| `npl --lsp` (was `npl-lsp` until 2026-10-15) | diagnostics, document symbols, definition, hover, completion, references, rename, semantic tokens (read in `src/npl/lsp/npl_lsp.c` on 2026-12-05) | `src/npl/lsp/npl_lsp.c`, `tests/npl/test_lsp.c` |
| VS Code extension `vscode-npl` | `retrocorelabs.nd-lang` 0.5.0 (`vscode-npl/package.json`): NPL, MAC and PLANC; its test counts are in the state table of `docs/TODO.md` | `vscode-npl/tests/run-tests.js` |
| `mac` assembler (`src/mac`) | `mac_unit` 778 passed, 0 failed (2026-12-05) | `mac_unit_tests` |

## Phase 1: the NPL compiler is complete against the real compiler

"Complete" means: every probe equal, every SINTRAN unit with a real text equal, and every construct the corpus uses understood from a
probe. Nothing is implemented from the manual alone (`copy-the-real-compiler` rule).

**Done 2026-10-31:** every probe equal (`OPEN` empty), all 45 U units and the 23 J units with a real text equal; the rules are in
`docs/npl/compiler-internals.md`, "Measured 2026-10-31". Left, only if a real source ever needs them: a `###` text closed by a later `#`
(element 3C, not measured), the tab in the listing (Y660), the sign path at 6200 for `TAD:=-1.5`.
- Gate: `tests/npl/probes/OPEN` is empty or every line in it is a `BUGS.md` entry; `MATCH` names every equal unit (all 45 U units
  since 2026-10-31); the listing test passes.

## Phase 2: table refactor of `src/npl/compiler` (owner, 2026-10-14)

The eight table stages of `docs/npl/plan.md` phase 7b are in (checked 2026-10-18: `COL_*`, `MEM_MN`, `OPND_FORM`, `ERR`, `JUMP_FORM`,
`REL_FORM`, `CONST_LOAD`, `STMT_TABLE`, the register widths and `SHIFT_MN` are tables in `npl.c`, `expr.inc` and `stmt.inc`).

- Answered 2026-10-31 (owner): phase 7c goes to the very end, after everything else, and is not started before a fresh count
  shows it is not a huge job (count of 2026-10-31 in `docs/TODO.md`, step 9).
- Gate: the same numbers as phase 1 after every stage.

## Phase 3: the language server does what an editor needs

Done 2026-10-18 (tests in `tests/npl/test_lsp.c`, `tests/npl/test_npl.c` and `vscode-npl/tests`): the compiler exports the names it
entered (`npl_sym`, `npl --lsp` answers `documentSymbol`, `definition`, `hover`, `completion` from them; about 25 ms for a 5000 line unit), the
colouring of every probe is compared with `npl --tokens`, the modern message form is in the extension README.

- [ ] A colouring grammar for MAC text generated from `mac --grammar` (done: `mac --grammar`, the `)` commands as one dispatch
      table, test [20] in `mac_unit`; the whole TSS build with the table: 53 of 53 files equal to the old if-chain). Left: write
      the generator (like `vscode-npl/scripts/gen-grammar.js`) and the `.mac` language of the extension.

## Phase 4: the VS Code extension works out of the box

`vscode-npl` 0.2.0 (2026-10-18): the package carries `bin/<platform>/npl`, `npl.serverPath` is empty by default, `scripts/package.js` builds with
CMake and runs `vsce package --target`, `CHANGELOG.md`, `npm test` (headless, 201 checks). Packages made here: `win32-x64` and
`linux-x64` (the Linux program is built in WSL and is dynamically linked to glibc).

- [ ] `darwin-arm64` (and `darwin-x64`, `linux-arm64`) packages: the program must be built on those machines (`--npl`).
- [ ] Attach the `.vsix` files to an nd-lang release once the repository is public.
- Gate: on this machine `code --install-extension` of the packaged `.vsix`, open `tests/npl/probes/Y237*.npl`, the diagnostics the
  test expects show in the Problems view (the owner looks; nothing drives his editor). Not done: it changes the extensions in his VS Code.
  Tests with `@vscode/test-electron` were not written: they start a VS Code window; the headless tests above start none.

## Phase 4b: compile, assemble and run from the editor (owner 2026-10-15: part of "working")

What exists today, read from the tools (nothing here is assumed):

| Tool | Writes | Debug information it can give |
|---|---|---|
| `npl IN.npl OUT.mac OUT.diag OUT.map` | MAC text, messages (classic, modern, json) | `OUT.map`: one NPL line number per MAC line |
| `mac -b FILE -e ENTRY -L LIST -o IMG` (`src/mac`) | bootable BPUN, memory image, symbol list | `-L`: one row per source line, `file:line address words statement` |
| `plancc --target 500` + `ndlink` | `:DOM` (the real linker's link information, `src/ndtools/ndlink/linkinfo.c`) | the symbol table of the domain; no line table |
| `plancc --target 100` + `nd100-as` + `aout2brf` | a.out, then BRF for the real BRF-LINKER under SINTRAN | the a.out symbol table; no line table |
| `nd100x --boot=bpun --image=X --debugger` | runs a bare ND-100 from a tape image | DAP on port 4711 (`src/debugger/debugger.c`): launch, attach, source and instruction breakpoints, stack, scopes, step with granularity, source, disassemble, read memory; symbols from a.out, STABS, or a map file in the `libsymbols` form `file:line -> address` (octal 6 digits or hex) |
| `nd500x --monitor ... --dap 4711` | runs a `:DOM` under the SINTRAN shell | DAP (`src/debugger/dap_adapter.c`): the same set plus data breakpoints, set variable, symbol list, console; symbols from an a.out only (`ndlib_symbols_load`), nothing from a `:DOM` or a map file |
| `vscode-npl`, `vscode` (PLANC) | colouring and diagnostics | no `debuggers`, `tasks` or `commands` contribution yet |

Done 2026-10-18 (`vscode-npl` 0.2.0, `src/tasks.ts`, tested headless): the commands NPL: compile, NPL: assemble and NPL: run on a `.npl` or a
`.mac` file, the task type `npl`, the problem matcher `$npl`, the settings `npl.entry`, `npl.tools.mac`, `npl.tools.nd100x`; `mac` ships inside the
package, `nd100x` does not. The chain compile, assemble was run with the real programs on Windows and in WSL; `nd100x --boot=bpun --image=ex.bpun`
(WSL) loads and runs the tape until it is stopped.

- Gate: a probe `.npl` goes from source to a running `nd100x` with the three commands from the editor (the owner looks; nothing drives his
  editor). The commands were not run inside a VS Code here. On Windows `nd100x` has no debugger yet (phase 4c, phase 9 facts).

### What `vscode-nd-dev` already has (read 2026-10-15, `RetroCoreLabs/vscode-nd-dev`, 7 commits, last 2026-09-08)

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

Way (a) was chosen by the owner on 2026-10-18: one map file, read by the emulators; the extension only starts the emulator and hands VS Code the
port, no adapter code of our own. Done for NPL on `nd100x` (`vscode-npl` 0.2.0, debug type `npl`, `tests/dap-test.js`, 13 checks in a whole session
without VS Code: stop at the entry on NPL line 2 with the frame named S, a breakpoint on NPL line 4 hit with A = 1, the registers). The map is the
`.srcmap` of `mac -S` (NPL lines through the line map of `npl`, and `FUNC:` rows for the labels, which name the frames).

What it needs from `nd100x`: a build WITH the debugger (the Windows build has none; Linux and WSL work) and the two branches that wait for the owner's
review, `dap-map-only-source` (`76cb227`, `e31ad7c`: the frame carries its source line when the map has no C debug information) and
`dap-disasm-source-line` (`b9bc216`, on top; libdap `aa33549`: each disassembled instruction carries its source line). The `nd100x` in `/usr/local/bin` of
the WSL here (2026-10-12) lacks them: its frames are `<unknown>`. A source map names a file with the path `npl` was given and the debugger reads the
rows by the first colon, so a Windows drive letter in a row breaks it (libsymbols `mapfile.c`: the filename is cut at the first `:`); a session across
Windows and WSL therefore does not work, and VS Code Remote - WSL is the way on a Windows machine.

- [ ] Source line per instruction in the VS Code Disassembly view (the branches above carry it in the response).
- [ ] A load address for a bare NPL program (`mac` location before the NPL text, without breaking the `-n` keying by the first file): the program sits at 0.
- [ ] NPL globals by symbol in a variables scope; NPL has no frames, so no locals.
- PLANC on `nd500x` and on `nd100x` under SINTRAN is done (F5 in the extension; ctest `planc_dap_500`, `planc_dap_100`;
  the ND-100 map at the BRF-LINKER's load address: `docs/be-nd100/design.md` 7b).
- [ ] Ask the owner of libsymbols to read a drive letter in a row (cut at the last `:` before ` ->`), so Windows paths work; until then the paths are
      POSIX paths.
- Gate: F5 on a probe `.npl` stops at the first NPL line in `nd100x`, steps by NPL line and by instruction, shows the registers (the owner looks; nothing
  drives his editor); the same for a PLANC program on `nd500x`.

## Phase 5: the MAC assembler comes into this repository (go-ahead given 2026-10-15)

Done 2026-10-18: the assembler moved from TSS `mac-c/` to `src/mac` with its 27 commits of history (pin `074744d`, TSS is not touched), `mac_unit` 766 passed in WSL (also with the sanitizers) and with
MinGW on Windows, run by `build.bat test` as part of the whole.

Done 2026-10-31: the line is in `docs/PLAN.md` (`mac_unit` 770, `mac_brf` 622 of 622).
- Note for the pin bump of phase 6: `src/mac` has changed since the pin (`-B`, `-S` rows with FUNC and slashes, a drive letter in a path); the TSS golden build is unchanged
  by it, to be checked at the bump.

## Phase 6: TSS switches to the submodule (waits until nd-lang is public, owner 2026-10-15)

Not before nd-lang is public: TSS is public and a public clone cannot fetch a private
submodule. No TSS push from this machine until the owner says so.

Facts for this phase (read from TSS, 2026-10-15; owner decisions of that day):
- Rule: TSS must build and pass at every commit anyone can check out; TSS switches only when the new place is proved equal. Until
  then two copies exist, and the assembler is changed in neither.
- Split: the assembler (`src/`, `tests/test_mac.c`, the make goals `tools`, `mac`, `test_mac`, `test`, `clean`) is here; TSS keeps
  `mac-c/scripts/` (build, verify with `check_coverage.sh`, attic), `mac-c/README.md`, the artifact goals (`tss`, `drum`, `minit`,
  `tdump`, `artifacts`, `all`), `Build/`, `reference/`, `src/*.SYMB`. TSS keeps the folder name `mac-c/` as the thin wrapper.
- TSS names the folder in: the root `Makefile`, `.github/workflows/release.yml` (`make build`, `make check-encoding`,
  `compare_asymb.sh`), `docs.yml` (publishes `mac-c/README.md`), `.gitignore` (`mac-c/build/`), `scripts/verify/verify_repo.sh`,
  and seven docs that name `mac-c/src`: `CLAUDE.md`, `docs/MAC-ASSEMBLER.md`, `docs/PROJECT-DESCRIPTION.md`,
  `docs/TSS-ARCHITECTURE.md`, `docs/TSS-BRINGUP.md`, `docs/TSS-COMMAND-VALIDATION.md`, `mac-c/README.md`.
- The thin Makefile makes the artifact goals depend on a phony `mac` goal that always recurses (the TSS "stale assembler" trap),
  and the binaries stay `mac-c/build/mac` and `mac-c/build/test_mac`. TSS is python-free by decision.
- TSS is public, nd-lang private; until nd-lang is public the release workflow needs a read token for the submodule. TSS uses an
  SSH remote and this machine has no SSH key; the https URL works with the `gh` credentials. `CLAUDE.md` and the root `Makefile`
  of TSS say "732 assertions", true at the pin.
- Not tested yet: a fresh `--recurse-submodules` clone fetching a private nd-lang; `actions/checkout` with a token fetching a
  private submodule from a public repository.

- [ ] TSS branch: submodule `external/nd-lang` at the pin; thin `mac-c/Makefile` (`$(MAKE) -C ../external/nd-lang/src/mac
      BUILDDIR=$(abspath build)`), `check_coverage.sh` pointed at the submodule, `mac-c/README.md` rewritten, the seven docs updated,
      `README.md` says `--recurse-submodules`, `make build` stops clearly when the submodule is empty.
- [ ] Checks from a fresh `--recurse-submodules` clone: `make build`, `make check-encoding`, `make golden`, `make verify-repo`,
      `git status` clean (tracked `Build/` byte-equal).
- [ ] `release.yml`: `submodules: recursive`; run by `workflow_dispatch` on the branch; passes.
- [ ] Merge; afterwards every pin bump repeats the checks above.
- [ ] While there: the release text names `github.com/HackerCorpLabs/nd100x`; the owner says whether to change it in the same branch.

## Phase 7: BRF output in `src/mac` (NPL plan phase 8, Q-NPL3 b)

Done 2026-10-18: `mac -B FILE`, 622 of 622 objects of the real MAC equal (ctest `mac_brf`, `tools/npl/brf-check.sh`, `docs/npl/brf-output.md`). Left, each only when a
real object shows it: argument-instruction forward references, `,B`/`,X` address operands, more than one `)9ASSM`, END/REF/ENTR groups.

## Phase 8: later, each its own go-ahead

- [ ] nd-lang public when PLANC, NPL and MAC are done (owner 2026-10-15); then the TSS token goes.
- [ ] Reverse NPL (`docs/npl/reverse-npl.md`, Q-NPL7 a): after phase 1.
- [ ] `MODULE`/`IMPORT`/`EXPORT` (Q-NPL6): only if a probe or the binary gives the syntax; the SINTRAN sources never use it.
- [ ] FMAC: oracle experiments feeding `(SYSTEM)FMAC-1408D:PROG` small inputs; not started, not planned in detail.

## Phase 9: one ND development extension; where it lives; WebAssembly at the very end (owner 2026-10-15)

Facts this rests on (read 2026-10-15):

- Naming standard `NAMING.md` ("Editor / tool plugin: host first, lowercase": `vscode-nd-dev`, `ghidra-nd100`, `rz-nd100`). The org
  has `vscode-nd-dev` (PUBLIC; it was `vscode-nd100-dev` when read), `vscode-nd100-assembly` (PUBLIC, the older name; the extension's `package.json` still says publisher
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

- **Step 1, PATH and settings (phases 3 to 4c).** Every tool is a setting with a PATH default (`nd-dev.tools.npl`, `.mac`, `.plancc`,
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

- [ ] Rename the repository to `nd-lang` (owner, later) and the folder `vscode-npl` with it. The extension is already `retrocorelabs.nd-lang` ("ND Languages", 0.2.0);
      the publisher was already `retrocorelabs`. Add PLANC to it (next item).
- [ ] Remove `vscode/` (the old separate PLANC extension). Its start code moved into `vscode-npl` on 2026-11-02 (`src/planc.ts`, extension
      0.5.0: `planc --lsp`, run on PC / ND-500 / ND-100 / all three, the three views beside the file, the settings window). Waits for the
      owner to see 0.5.0 work (docs/TODO.md B1).
- [ ] Step 1 settings and the task provider for `npl`, `mac`, `plancc`, `ndlink` with problem matchers for the modern message form.
- [ ] Step 2 per-platform packages. Done for win32-x64 (2026-11-02, `scripts/package.js`): `npl`, `mac`, `planc`, `planc-run` and the PLANC
      runtime (`planc_rt.h`, `libplanc.a`) under `bin/` and `runtime/`. Not done: linux-x64 and darwin packages built on those platforms.
- [ ] Step 3, in order (updated 2026-11-02; the owner: "we will start it later"). Done 2026-10-18: `npl` (compiler and `--lsp`) built as one WASI module with Emscripten 4.0.8 (`vscode-npl/scripts/build-wasm.sh`,
      188 KB, imports only `wasi_snapshot_preview1`): `vscode-npl/tests/wasi-test.js` runs it with `node:wasi` (the stand-in for the engine in VS Code):
      the MAC text and the console text of 100 probes are byte-equal to the real compiler's (`npl -` reads standard input, writes the
      MAC text to standard output and the messages to standard error), and `--lsp` answers initialize, documentSymbol and publishes the
      diagnostics over standard input and output. Two things that were needed: a 4 MB stack (the default 64 KB overflows) and a stub
      for `env.emscripten_notify_memory_growth`.

      Read 2026-11-02 for the order below: a search of `src/planc/fe`, `src/planc/be-nd500`, `src/planc/be-nd100`, `src/planc/be-c`, `src/planc/lsp`, `src/planc/lint`, `src/planc/ir`,
      `src/ndtools/brf`, `src/ndtools/ndlink` and `src/npl/lsp` for calls that start a process, a thread or a socket found none (the one hit, in
      `src/npl/compiler/main.c`, is a comment). Emscripten 4.0.8 is still in `~/repos/emsdk` in WSL; no WASM build of planc has been tried.
      `planc-run` (`src/planc/run/planc_run.c`) starts other programs (planc, gcc, nd500-as, ndlink, nd500x, nd100-as, aout2brf and the shell
      script `tools/oracle/planc100-oracle.sh`), so it cannot become one WASI program: in WASM its chain must be driven by the extension,
      one tool after another, the way the `pcc` passes must be.

      The order, the quickest value first:
      1. `npl` from the extension: run `npl.wasm` with `@vscode/wasm-wasi-core` and its `--lsp` with `@vscode/wasm-wasi-lsp`, in
         place of `bin/<platform>/npl` (a setting still overrides). Needs a VS Code to test (`npm run test:vscode`).
      2. `planc` as WASI (compiler, `--lint`, `--lsp`): the editor's errors and the three views beside the file (show ND-500
         assembly, ND-100 assembly, C code) then need no native program. planc writes its output only with `-o FILE`; either mount
         a temporary folder into the WASI file system or give planc a standard-output mode as `npl -` has.
      3. `mac` (it reads and writes files: the same standard I/O mode or a mounted folder): the NPL MAC view and listing.
      4. The ND-500 run without WSL: `nd500-as` (repository pcc-nd500), `ndlink` (here), `nd500x` (`BUILD_WASM` exists) as WASI or
         browser builds, driven step by step from the extension instead of `planc-run`; the SINTRAN folder and PLANC-LIB stay files
         the user names.
      5. The ND-100 run without WSL: `nd100-as`, `aout2brf`, `nd100x` (its WebAssembly front end exists), and the work of
         `planc100-oracle.sh` (boot SINTRAN, type the BRF-LINKER commands, read the output) moved into the extension.
      6. `nd100x` debugging with an in-extension DAP channel (gives Windows a debugger without WSL), then `nd500x` the same.
      What stays native: run on PC builds C with the user's C compiler; a WASM planc makes the C, it cannot build it.
- Gate for step 3: a fresh VS Code with only the `.vsix`, no tool on the PATH, compiles a probe `.npl`, assembles it, boots it in
  `nd100x` and stops at the first NPL line.

## Phase 10: NPL training documentation for new developers (owner, 2026-10-18)

Done 2026-10-18: `docs/tutorial-npl` has an index and 17 chapters (hello to real numbers), 65 examples in `tests/npl/tutorial` run on the real compiler, and the
test `npl_tutorial` (`tests/npl/tutorial/check.js`) checks every block against its file and our `npl` against the real compiler on all examples. The FOR and
GOSW claims were measured in `nd100x` under the debugger (not part of the automatic check).

- [ ] Chapters for what is still left out: `@LIB` and `@ELIB`, the real-time and BRF commands.
- [ ] Read by someone who has never seen NPL; fix what confuses them.

## Phase 11: editor polish, from using the live views (owner, 2026-10-18)

- [ ] Octal bytes next to the words in the listing, and a command that shows the listing of a MAC file (not only of NPL).
- [ ] Hover texts that are missing: the built-in symbols LDR, STR and 2OR3 (not in the ND-100 manual), the commands )9TSS and )8DUMP (not in the MAC
  manual). Six symbols (AD1, CLD, BAC, GEQ, LSS, JAN) have octal values in the ND-100 manual that disagree between its own tables; the file
  `vscode-npl/data/mac-symbols.json` lists them under "mismatch" with the sections. Our `mac` has the values of the real MAC.
- [ ] A quick fix for NPL016 (FI or OD missing at the end of a routine) needs to know whether an IF or a DO is open; not done.

## Decisions still open (asked through the question tool, recorded here when answered)

- D1 (answered 2026-10-18): way (a), one map file read by the emulators (phase 4c).
- D2 (answered 2026-10-15): another session is building PLANC; this track does not touch `lint.c` or `emit.c`. The Windows server
  binary is built with a plain `gcc` line (like `src/mac`) until the PLANC track makes `build.bat test` pass.
- D3 (answered 2026-10-15): ONE extension, `vscode-nd-dev` extended; the name, the home repository and the WebAssembly order are in phase 9 (name and home asked; WebAssembly is the last step, owner).