# Plan: NPL compiler complete, a working VS Code extension, the MAC assembler in this repository

**Next:** nothing is open that does not need the owner or another repository: see the items still open in each phase (phase 2 7c at the very end, 4c the NPL debug leftovers, 6 TSS takes the submodule, 8). The rename and the WebAssembly work (old phase 9) are in `docs/plan-nd-dev-extension.md` since 2026-12-19.
The handoff of 2026-10-31 is `docs/npl/handoff-2026-10-31.md` (the compiler); the one of 2026-10-18, `docs/npl/handoff-2026-10-18.md`, still covers the server, the extension and `mac`.

This file holds outstanding work only. A finished todo is deleted; its facts go into `docs/npl/*.md` or the phase itself.
Each phase has a gate that is measured, never assumed. Reference material (the language, the oracle, the measured rules) stays in
`docs/npl/plan.md` sections 1 to 6, 8 and 9 and in `docs/npl/compiler-internals.md`; the facts behind phase 6 are in phase 6 below. Defects are the owner's, in `BUGS.md`; this file names them so the owner can enter them.

## Where it stands (each row dated)

| What | Result | How measured |
|---|---|---|
| NPL probes (`tests/npl/probes`) | 1475 equal, 0 open (2026-12-05) | `npl_unit_tests`, which compares every probe with the real compiler's golden text |
| NPL listings (`NAME.list` beside the probes) | 516 checked, all equal (2026-10-31) | `tools/npl/compare.sh` with `npl --list=FILE` |
| SINTRAN units s3vs-4 (`tests/npl/sintran/MATCH`) | all 45 equal (measured again 2026-12-22; from 2026-12-20, commit a5dbb4cde, to 2026-12-22 only 43 were: U37 and U42 lost the `LDX I` of a chain headed by a pointer declared in the SUBR, and no gate runs this check, so it was not seen; the two lines are now probes PK02 and PK15). U44 and U45 have their real texts from a boot of their own each: in the one-boot batch U44 ran out of pages and U45 gave no text | `tools/npl/compare-units.py` in WSL |
| SINTRAN units version J (`NPL-SOURCE-2/NPL-CLEAN`, J01..J25) | all 25 equal in text and console (J15 and J19 have an empty text on both sides), 2026-10-18 | `compj.sh` of the handoff (real texts from boots of their own) |
| Object check (phase 5 of the NPL plan) | 622 of 622 BRF equal | `tools/npl/object-check.sh`, 2026-10-14 |
| `cmake` in WSL, Debug | 67 of 67 ctest groups pass (2026-12-05, without `--nd100`) | `tools/run-gates.sh` |
| `build.bat test` on Windows | 27 tests, none failed (2026-10-15, tree `3f60441`) | MinGW gcc 16.2, `-O3` |
| NPL unit tests | 3051 checks, 0 failed (2026-12-05) | `npl_unit_tests` |
| `npl --lsp` (was `npl-lsp` until 2026-10-15) | diagnostics, document symbols, definition, hover, completion, references, rename, semantic tokens (read in `src/npl/lsp/npl_lsp.c` on 2026-12-05) | `src/npl/lsp/npl_lsp.c`, `tests/npl/test_lsp.c` |
| VS Code extension `vscode-npl` | `retrocorelabs.nd-lang` 0.5.0 (`vscode-npl/package.json`): NPL, MAC and PLANC; its test counts are in the state table of `docs/TODO.md` | `vscode-npl/tests/run-tests.js` |
| `mac` assembler (`src/mac`) | `mac_unit` 778 passed, 0 failed (2026-12-05) | `mac_unit_tests` |

## Phase 1: the NPL compiler is complete against the real compiler

Finished 2026-10-31 (facts in `docs/npl/compiler-internals.md`, "Measured 2026-10-31"). Left, only if a real source ever needs them: a `###` text closed by a later `#`
(element 3C, not measured), the tab in the listing (Y660), the sign path at 6200 for `TAD:=-1.5`.
Open (2026-12-22): probe SL28 (in `tests/npl/probes/OPEN`). Under `@ICR`, a label written after a `@CR` that has no `;`, before
the next `;`, is not listed in `)KILL` by the real compiler; ours lists it. The cause is not known: the next step is probes
for what else that waiting state changes (a declaration, a GO to the label) before any code (`docs/real-compiler-faults.md`, SL01..SL31).

## Phase 2: table refactor of `src/npl/compiler` (owner, 2026-10-14)

The eight table stages of `docs/npl/plan.md` phase 7b are in (checked 2026-10-18: `COL_*`, `MEM_MN`, `OPND_FORM`, `ERR`, `JUMP_FORM`,
`REL_FORM`, `CONST_LOAD`, `STMT_TABLE`, the register widths and `SHIFT_MN` are tables in `npl.c`, `expr.inc` and `stmt.inc`).

- Answered 2026-10-31 (owner): phase 7c goes to the very end, after everything else, and is not started before a fresh count
  shows it is not a huge job (count of 2026-10-31 in `docs/TODO.md`, step 9).
- Gate: the same numbers as phase 1 after every stage.

## Phase 3: the language server does what an editor needs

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
  editor). The commands were not run inside a VS Code here. On Windows `nd100x` has no debugger yet (phase 4c; `docs/plan-nd-dev-extension.md` section 6 facts).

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

## Phase 6: TSS switches to the submodule (waits until nd-lang is public, owner 2026-10-15)

- Note for the pin bump (moved here from the finished phase 5, MAC into this repository, 2026-12-19): `src/mac` has changed since the pin (`-B`, `-S` rows with FUNC and slashes, a drive letter in a path); the TSS golden build is unchanged
  by it, to be checked at the bump.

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

Finished 2026-10-18 (`docs/npl/brf-output.md`). Left, each only when a
real object shows it: argument-instruction forward references, `,B`/`,X` address operands, more than one `)9ASSM`, END/REF/ENTR groups.

## Phase 8: later, each its own go-ahead

- [ ] nd-lang public when PLANC, NPL and MAC are done (owner 2026-10-15); then the TSS token goes.
- [ ] Reverse NPL: see the section "Reverse NPL" below.
- [ ] ND's own NPL source against the L07 carve (state and method: `docs/measurements/nd-source-all-units-2026-12-26.md`,
  newest section last; 71,824 of 77,308 compared words equal on 2026-12-28 with our npl/mac). In priority order:
  1. [ ] **Proved NPL into the NDInsight kernel browser** (`SINTRAN/kernel-browser/index.html` in NDInsight, per
     version K05/L07/M06; handed to nd-lang by the NDInsight session 2026-12-28). Rules: proved only when ND's real
     NPL-1896D plus the real MAC rebuild the exact L07 disk words (our npl/mac do not count; name the tools); real
     NPL like ND's source; segments 130-141 get no NPL; a unit needing any macro rebuilt from L07 words is not
     proved; no NDInsight commit until Ronny says so. Nothing proved yet (segment 060 with the real tools: 319 of
     2048 words).
     a. [ ] Rebuild U24 MP-P2-PIOC-DRIV and U43 XC-P2-1 (739/739 and 572/573 with ours) with the real NPL-1896D and
        FMAC-1408D; compare with the L07 carve word by word.
     b. [ ] The same for U42 RP-P2-TAD, U11 IP-P2-SCSI-MAGTP, U22 MP-P2-PERF-DATA.
     c. [ ] Every unit that matches exactly and reads as real NPL: add it to the browser page, report to Ronny, wait.
     d. [ ] Ask Ronny whether U38 counts: its TAG-MACROS were rebuilt from ND's own comment lines, not image words.
  2. [ ] Names of equal value: when L07 shares one pool cell and when it gives one per name (22 places, no rule
     yet; the "@EOF chain" rule fits 20 and fails on U30's 0NX21).
  3. [ ] B50: how L07 got both `"NAME` and `"-NAME` regions (and both `@LIB CXCPU` versions). Measured 2026-12-28
     (`docs/measurements/nd-l07-build-2026-12-28`): FMAC-1408D, DMAC-1915F and DMAC-1915G (run on the L system
     of the lane-2 pack) all leave `"-NAME` out; no ND build file or NPL output on 1,145 floppies and 1,922 disc
     images; owner: no build disc exists. Open: ND's NPL wrote other text after each `*"`, or the object files
     were changed after the NPL run (both unmeasured); MACF-1985 (version J) is not in the archive.
- [ ] `MODULE`/`IMPORT`/`EXPORT` (Q-NPL6): only if a probe or the binary gives the syntax; the SINTRAN sources never use it.
- [ ] FMAC: oracle experiments feeding `(SYSTEM)FMAC-1408D:PROG` small inputs; not started, not planned in detail.

## Reverse NPL (owner 2026-12-19; design `docs/npl/reverse-npl.md`, Q-NPL7 a)

NPL source back from ND-100 machine code: SINTRAN kernel routines first, BPUN and :PROG later. The program is `npl-rev`
(`src/npl/reverse`); it reads the forward compiler's tables backwards (accessors in `src/npl/compiler/npl.h`) and every
result is proved by a round trip: the NPL text it writes, compiled again, gives the same MAC text, or it is refused by name.
A word with no NPL form is written as a `*` line. Steps in the order they depend on each other:

1. [ ] **The core, MAC text of the compiler -> NPL.** Built 2026-12-19 for local INTEGER/DOUBLE/TRIPLE variables
   (`NAME=*;0`, `=*;0;0`, `=*;0;0;0`, `=*` + value, `W=V`), the memory instructions of the MEM_MN table on them, SAx/AAx
   numbers, COPY/RADD/RSUB/RAND/RORA between registers, EXIT, user labels and GO, IF..THEN..FI and ELSE from the
   JUMP_FORM and REL_FORM tables. Test `npl_rev_unit` (`tests/npl/test_nplrev.c`) reverses the real compiler's MAC text
   of every error-free probe. Measured 2026-12-19: of 632 probes, 189 come back as all NPL, 153 with some `*` lines,
   290 refused (174 round trip, 74 compiler label, 42 structure). The refused kinds left, by what the probes show:
   arrays, pointers, globals and DISP fields written as `*` lines (their names are then missing from the compiler's
   `)KILL` list: 86 probes), CALL/JPL with data words (13), loops (DO/OD, FOR, WHILE: a compiler label that ends no
   IF), the zero-side SKP forms, text outside a SUBR, the text that ends inside a SUBR, blank lines from error paths.
   Done when: every one of these kinds has a rule from a forward table or a named probe, or is written down here as
   a form that cannot come back; the count of probes refused for a kind that has a rule is 0.
2. [_] **The surviving SINTRAN units as round trips, per routine.** `~/npl-work/units` (U01..U45) and `~/npl-work/junits`
   (J01..J25) in WSL. Built 2026-12-19: ctest `npl_rev_units` (`tests/npl/test_nplrev_units.c`, NOT RUN when the units are
   missing) reverses every routine on its own (the unit's globals and the routine's names given by `npl_reverse_ctx`),
   proves the same MAC text and measures closeness to the original statements; results and the ten least close routines
   in `docs/measurements/npl-reverse-sintran-units-2026-12-19.md`. 2026-12-20: the units read the kernel matcher's L07
   prelude (U and J units; K05/L07/M06 measured equal for J). Measured: of 735 routines 20 all NPL, 118 with `*` lines,
   338 refused, 259 not compiled, 0 failed; closeness 47.5 % of the 2474 statements of the routines that came back. The
   generated NPL per routine, with addresses from the matcher and the unit map: `npl-reverse-sintran-units-2026-12-19/
   generated-L07.json` (`tools/npl/reverse-units-json.py`). Rules: digit-first names, `,NAME` MAC words, outside
   declarations, other SUBRs' entries, DO/WHILE/OD, FOR V DO, OR chains, IF .. GO, CALL and globals through a literal,
   `SKP Dr cc` against zero. Left: the 160 compiler jumps and 49 false DO starts not read yet, the 59 `)KILL` round trips
   (names carried over RBUS), expression chains and pointers for closeness, names longer than five characters (not in
   the MAC text). Done when: every routine that compiles without errors comes back or is refused for a kind listed here
   as one that cannot come back.
3. [_] **Words, not MAC text: code and data told apart, names, DISP fields.** Built 2026-12-20:
   `tools/npl/disk-reverse.py` (ctest `npl_disk_reverse_unit`) writes a carved routine's words as MAC text with our
   `mac`'s own symbol table (all 65536 words proved; nd100-dis and `tools/npl-decomp/dis2mac.py` checked and not used:
   their text is not our `mac`'s), bounds from the sintran-browser's decoding, literal pool, labels and names by value
   from the symbol lists; `npl-rev --words` reads it without compiler marks (IF/ELSE/DO/WHILE from the jump shapes, any
   other label a user label, the rest `*` lines); the proof compiles and assembles the NPL at the routine's address and
   compares every word (`kernel-match.py` rule). Measured on L07 (`docs/measurements/npl-reverse-disk-2026-12-20.md`):
   50 routines with no source link and 20 linked, all 70 proved, 1 all NPL. Second round the same day: words before the
   entry that a jump reaches are code (PACK, UDDRV), TRA/TRR/MST/MCL registers by the sources' names, chains, register
   copies in the sources' form per pair, `JPL I *1; NAME`, `,X`, globals through a literal as variables: `*` lines
   59.7 % (50) and 55.3 % (20), closeness 44 of 365 statements (from 18). Third round: every browser label printed
   (QFIX in WDATA), addresses per NPL line in the JSON, a DO only when its end label is read inside the loop; the whole
   L07 browser file: 901 of 997 routines proved, 7 all NPL, `*` lines 52.3 %, 96 refused by name; the 20 linked all
   proved, closeness 47 of 365. Fourth round: LDATX..STDTX by the sources' names with outside definitions (the real
   MAC has none built in, measured; our mac unchanged), pool cells on the lines that read them (no address on RBUS),
   the 59 spans the browser did not list in full named in the measurement page. Fifth round: the words the browser's
   walk jumps over read from the carve (code when reached, else data): 41 of the 59 proved; whole L07 file 941 of 996
   not linked and 21 of 21 linked proved. Sixth round: gap words of other routines left out (a routine in pieces,
   `*+N/` between), far data operands outside the span: 943 of 996 and 21 of 21 proved, 43 of the 59. Seventh round:
   a word read outside the span keeps `*+d` with its value or one name as a comment (`% (SPOP`). Eighth round: the
   32 proof and 3 npl-rev refusals fixed by cause (DO end label, number folds, copy+1, OR body label, jump back behind
   a skip): 978 of 996 and 21 of 21 proved. New bar (owner 2026-12-20): a routine counts as made back only as real NPL
   statements with names, `*` only for what NPL cannot express, each justified; the word proof stays but is not enough.
   Method changed the same day: a words-to-NPL table mined from the SINTRAN units themselves
   (`tools/npl/decompile-corpus.py`, corpus from `test_nplrev_units.c` `NPLREV_UNITS_OUT`;
   `docs/measurements/npl-decompile-corpus-2026-12-20.md`). Table from 40 L units, tested on U41-U45 and the J units
   from their words only, names only from the symbol lists (the first 59 % numbers read the held-out source and are
   withdrawn): 10.2 % and 11.9 % of the source statements come back unchanged (22.2 % and 25.6 % with names masked),
   `*` share 20.6 % and 20.3 % (the real sources: 11.3 % and 10.1 %). Round 12: the proved words path (words_to_mac,
   npl-rev --words, recompile) first, the table only when it refuses; nplrev.c declares labelled data words as local
   INTEGERs (NAME=? in the head): 12.1 % and 12.7 % of statements equal, `*` share 39.5 % and 36.6 % (every such
   routine proved; the table's forms were not). Next: the list of the compiler's constructs as parse rules, X./B.
   loads and stores, STZ, calls, the U43 faults; no disk segment until the held-out units are close to the source.
   Left: 16
   routines the browser lists no word of, locals and labels (no name anywhere), constants by name (nothing in the words
   settles one), DISP fields (no layout data exists to choose from), a `JMP` whose label is not written and bit-field
   forms (32 refused), expressions, `MIN I (G`. Done when: the units of step 2, assembled by `src/mac` to
   words and fed back as words with their symbol list, give the same words after reverse and forward compile and
   assemble.
4. [ ] **Carved kernel images (K05, L07, M06).** Input from the NDInsight carved segments; every output line carries the
   code addresses it came from and is marked generated; output also as the JSON the kernel browser reads
   (`kind = generated`). Done when: one carved routine whose NPL source survives comes back word for word against its
   kernel words, and a routine with no source comes out with addresses on every line and a JSON file the browser opens.
5. [ ] **BPUN and :PROG input.** Read the file formats into words plus load address, then step 3. Done when: a BPUN made
   from one of the step 2 units comes back to the same words.

## Phase 9: one ND development extension (moved 2026-12-19)

Moved to `docs/plan-nd-dev-extension.md`: the facts, the name and the three homes are its section 6; the todos are
its section 4 steps 2 (rename), 8 (settings and task provider), 11 (remove `vscode/`), 12 (per-platform packages)
and 13 (WebAssembly, with its gate).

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
- D3 (answered 2026-10-15): ONE extension, `vscode-nd-dev` extended; the name, the home repository and the WebAssembly order are in `docs/plan-nd-dev-extension.md` sections 4 and 6, moved there from phase 9 on 2026-12-19 (name and home asked; WebAssembly is the last step, owner).