# nd-lang

![Platforms](https://img.shields.io/badge/platforms-Linux%20%7C%20Windows%20%7C%20macOS-blue)
[![licence](https://img.shields.io/badge/licence-MIT-green)](LICENSE)

Compilers, an assembler, a linker and editor tools for the languages of Norsk Data's SINTRAN III, made to run on a
PC: NPL, MAC and PLANC.

[What is in it](#what-is-in-it) · [Status](#status) · [Quick start](#quick-start) · [Building](#building) · [Testing](#testing) · [Documentation](#documentation)

## What is in it

| Program | What it does | Source |
|---|---|---|
| **npl** | Compiles NPL (NORD PL), the language SINTRAN III is written in, to MAC assembly text. `npl --lsp` is its language server | `src/npl/compiler`, `src/npl/lsp` |
| **mac** | The ND-100 MAC assembler; `mac -B` writes BRF object files | `src/mac` |
| **planc** | Compiles PLANC, ND's high-level systems language, for the ND-500, the ND-100 or the PC (`--target 100\|500`, `--emit c`). `--lint` and `--lsp` give its messages to an editor | `src/planc/driver`, `src/planc/fe`, `src/planc/be-*`, `src/planc/lint`, `src/planc/lsp` |
| **ndlink** | Links ND-500 objects (NRF and `nd500-as` objects) with the real ND libraries into `:DOM` domain files; ND-100 BRF objects and `:PROG` files are not built (`docs/how-it-builds.md` section 4) | `src/ndtools/ndlink` |
| **planc-run** | Compiles and runs one PLANC program on the PC, the ND-500 or the ND-100 (`--on host\|500\|100`) | `src/planc/run` |
| **aout2brf**, **brfdump** | Turn an `nd100-as` object into BRF; print a BRF file | `src/ndtools/brf` |
| **ND Languages** (VS Code) | Write NPL, MAC and PLANC in VS Code: errors as you type, run on the PC, the ND-500 or the ND-100, debug | [README](vscode-npl/README.md) |

The real ND compilers ran only on ND machines. Here they run inside the emulators `nd100x` and `nd500x` (sibling
repositories) and are the reference: our output is compared with theirs byte for byte. Every odd thing the real tools
do is written down in `docs/real-compiler-faults.md`. The languages share one repository because they share the object
formats, the linker, the test harness and the editor extension.

What you can do with it:

- Compile SINTRAN III's own NPL sources and get the same MAC text as the real NPL-1896D.
- Assemble ND-100 MAC into BRF objects equal to the real MAC's.
- Compile a PLANC program for the ND-500 or the ND-100, link it with the real ND libraries into a SINTRAN program file,
  and run it under the emulators.
- Run a PLANC program natively on Linux, Windows or macOS: PLANC to C, built with the runtime library `libplanc`
  (`src/planc/runtime/`), which gives the SINTRAN monitor calls on the host through `ndmonlib` (submodule `external/ndmonlib`).
  `src/planc/runtime/ndlibscreen` gives the ND screen routines on a VT100 terminal.
- Learn PLANC (`docs/tutorial/`, 21 chapters) or NPL (`docs/tutorial-npl/`, 17 chapters); every example is a test
  program checked against the real tools.

## Status

Release 0.1.0 is the first tagged release ([Releases](#releases)). The VS Code extension is version 0.5.0.

Measured 2026-12-13 with `tools/run-gates.sh --nd100` on a Debug build of the working tree, NPL, MAC and VS Code rows 2026-12-13 by `ctest` and `node vscode-npl/tests/run-tests.js` (`docs/PLAN.md` "Where it stands" has every gate):

| Part | State |
|---|---|
| NPL | MAC text equal to the real NPL-1896D for 1475 of 1475 test programs (2026-12-13); all 45 SINTRAN units s3vs-4 and the 23 version J units (2026-10-31, `docs/npl/handoff-2026-10-31.md`) |
| MAC | `mac_unit` 778 passed; 622 of 622 BRF objects equal to the real MAC (2026-12-13) |
| PLANC | in progress: `planc_unit_tests` 254 of 254; 766 of 766 programs run on nd500x print what the real build prints; 457 of 457 run natively; 996 whole `:DOM` files equal to the real ones; 789 of 789 ND-100 probes equal; no gate failed (2026-12-13) |
| ndlink | writes the real ND Linker's `:DOM` file, every byte: 236 + 75 probes and 846 links (2026-12-13) |
| VS Code extension | 1205 checks, 0 failed (2026-12-13; the parts that need an emulator not run) |

The end goal: the chat client and server from SINTRAN's XMSG examples, compiled by ours, run on the PC, the emulated
ND-5000 and a real ND-5000 (`docs/chat/status.md`). XMSG work is on hold until the owner takes part. The order of the
work is in `docs/TODO.md`.

## Prerequisites

| # | What | Needed for | Check |
|---|---|---|---|
| P1 | a C99 compiler (gcc; on Windows MinGW from w64devkit, no other Windows compiler is supported) | everything | `gcc --version` |
| P2 | CMake 3.16 or newer (and Ninja on Windows) | the build | `cmake --version` |
| P3 | the submodule `external/ndmonlib` | the PC runtime | `git submodule status` |
| P4 | node | the grammar and tutorial tests, the VS Code extension; without it those tests say NOT RUN | `node --version` |
| P5 | `nd500x`, `nd100x`, `nd500-as`, `nd100-as` and real Norsk Data files (not in this repository) | the tests that compare with the real tools, running on the ND-500 / ND-100 | `docs/setup-new-machine.md` |
| P6 | the WASI SDK, version 25 (C to WebAssembly), with `WASI_SDK` set to its folder | the `.snx` tests (`snx_tutorial`, `snx_tutorial_ieee`, `snx_counts`) and `tools/snx/build-snx.sh`; without it those tests say NOT RUN | `$WASI_SDK/bin/clang --version` |

### Installing the WASI SDK (P6) on Linux or WSL

The same version GitHub's build uses (`.github/workflows/build.yml`). It goes in your home folder; no `sudo`.

1. Download and unpack it:

       cd ~
       curl -sSL -o wasi-sdk-25.tgz https://github.com/WebAssembly/wasi-sdk/releases/download/wasi-sdk-25/wasi-sdk-25.0-x86_64-linux.tar.gz
       tar -xzf wasi-sdk-25.tgz
       mv wasi-sdk-25.0-x86_64-linux wasi-sdk-25
       rm wasi-sdk-25.tgz

2. Tell the build where it is, now and in every new shell:

       echo 'export WASI_SDK="$HOME/wasi-sdk-25"' >> ~/.bashrc
       export WASI_SDK="$HOME/wasi-sdk-25"

3. Check it: `$WASI_SDK/bin/clang --version` prints a clang version line with `wasi-sdk` in it.
4. Run the three tests in the build folder: `ctest -R snx </dev/null`. They should now pass instead of saying NOT RUN.

## Quick start

```bash
git clone --recurse-submodules https://github.com/RetroCoreLabs/nd-lang.git
cd nd-lang
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j8
build/planc_unit_tests
build/src/planc/run/planc-run --on host tests/tutorial/ch01/T0101.PLNC
```

## Compiler messages

`planc`, `planc --lint` and the language server give plain English messages by default, each with
a code, the source line, a marker under the place and, where one is known, a help line:

```
ASSIGN.PLNC:3:3: error[C004]: 'B' is not declared
 3 |   B := 1
   |   ^
help: declare it before it is used, for example 'INTEGER : B'
ASSIGN.PLNC:3:5: error[C003]: PLANC assigns with 'value =: name', not with ':='
 3 |   B := 1
   |     ^~
help: write '1 =: B'
```

Messages that only follow from an earlier one in the same statement are left out. `planc --explain C004`
prints the long help of a code. `--messages nd` (the compiler and `planc --lint`; `planc.messages` in VS
Code) gives the real PLANC-500 G texts instead, every message, one line each, as the real compiler prints
them - that is the form every comparison with the real compilers uses. The codes, both texts and the rules
for leaving messages out: [docs/tools/message-codes.md](docs/tools/message-codes.md).

## Building

Linux, WSL and macOS use CMake as above. Windows:

    git submodule update --init --recursive external/ndmonlib
    build.bat            (build.bat debug, build.bat test, build.bat clean)

What a new machine needs: `docs/setup-new-machine.md`.

## Testing

- `build/planc_unit_tests` and `build/npl_unit_tests` need nothing outside the repository.
- Run `ctest` with `</dev/null` (an old `nd500-as` waits on its input).
- Every test group at once: `tools/run-gates.sh [--nd100] [BUILD_DIR]`. Exit 0 all passed, 1 a failure, 2 something
  NOT RUN, 3 the build failed. The groups that run the real compilers need the emulators and Norsk Data files in P5;
  they say NOT RUN, never passed, when a file is missing.
- The VS Code extension: `node tests/run-tests.js` in `vscode-npl/`.

## Repository layout

```
src/planc/fe/         PLANC front end (library plancfe), shared by compiler, linter and language server
src/planc/ir/         PLANC intermediate form: data structures, printer, parser
src/planc/be-c/       PLANC back end: IR -> C for the PC
src/planc/be-nd500/   PLANC back end: IR -> ND-500 assembly text for nd500-as
src/planc/be-nd100/   PLANC back end: IR -> ND-100 assembly text for nd100-as
src/planc/driver/     the planc command
src/planc/lint/       PLANC linter
src/planc/lsp/        PLANC language server (planc --lsp)
src/planc/run/        planc-run
src/planc/runtime/    libplanc for the PC, ndlibscreen (screen routines), ndlibxmsg (on hold)
src/ndtools/ndlink/   the linker
src/ndtools/brf/      BRF object tools
src/npl/compiler/     the NPL compiler
src/npl/lsp/          the NPL language server (npl --lsp)
src/mac/              the MAC assembler (source and history from the TSS repository)
nd500/, nd100/ the real PLANC-500 G and PLANC-100 F programs, used as the reference
tools/         oracle scripts, the test runner, NPL and disk-image tools
tests/         unit tests, test programs with the real tools' expected output, tutorial programs
docs/          design documents, plans, measurements, tutorials
vscode-npl/    the VS Code extension "ND Languages" (NPL, MAC, PLANC)
vscode/        the older PLANC-only extension, to be removed
```

## About Norsk Data and its languages

Norsk Data was Norway's computer maker. Its ND-100, a 16-bit minicomputer first shipped in 1975 and sold into the early
1990s, ran **SINTRAN III**, Norsk Data's own operating system; the larger ND-500 and ND-5000 work together with an
ND-100. SINTRAN III is written in **NPL**, a language close to the machine that compiles to **MAC** assembly. **PLANC**
is ND's high-level systems language, with compilers for both the ND-100 and the ND-500.

## Releases

`.github/workflows/build.yml` builds and tests every program on each push to `master`; a pushed `v*` tag also
publishes a GitHub Release with these files:

| File | Platform | How it is built |
|---|---|---|
| `nd-lang-linux-x64.tar.gz` | Linux x64, glibc 2.35 or newer | `ubuntu-22.04`, gcc, CMake Release |
| `nd-lang-windows-x64.zip` | Windows x64 | `windows-latest`, MinGW-w64 gcc from MSYS2, CMake Release |
| `nd-lang-<platform>-<version>.vsix` | the VS Code extension for linux-x64 and win32-x64, with that platform's programs inside | `vscode-npl/scripts/package.js` from the programs above |
| `SHA256SUMS.txt` | all of the above | `sha256sum` over every file |

The macOS build is switched off in the workflow since 2026-12-22: GitHub had no free macOS arm64 runner, so the job
was cancelled before it started. `build.yml` says how to switch it on again; macOS still builds by hand with CMake.

Each archive holds `bin/` (planc, npl, mac, ndlink, planc-run, aout2brf, brfdump) and `runtime/` (`planc_rt.h`,
`libplanc.a`). A `planc-run` from a release is given its tools on the command line: `--planc`, `--runtime`, `--lib`
and `--cc` (the defaults are the folders of the machine that built it).

To cut a release:

```bash
git tag -a v0.1.0 -m "nd-lang 0.1.0"
git push origin v0.1.0
```

If any build or test job fails, the release is not published.

## Documentation

**New here? Start with the user guide: [docs/guide/index.md](docs/guide/index.md)** - building, then one page per
language (PLANC, NPL, MAC, ND-100 and ND-500 assembly) and one per tool, every command checked by running it.

| | |
|---|---|
| `docs/guide/` | the user guide: languages, tools, things that surprise people |
| `docs/TODO.md` | the one order of all the work (NPL, MAC, PLANC, editor), "Next" at the top |
| `docs/PLAN.md` | PLANC: what is outstanding, row by row |
| `docs/plan-npl-mac-editor.md` | NPL, MAC and the editor extension: what is outstanding |
| `docs/BUGS.md` | open defects, by number |
| `docs/real-compiler-faults.md` | faults and oddities of the real ND compilers and libraries |
| `docs/how-it-builds.md` | from source to a running program, every path, in pictures |
| `docs/ir.md` | the PLANC intermediate form - the contract between front end and back ends |
| `docs/frontend-design.md` | PLANC lexer, parser, binder, checker, the C API for lint and LSP |
| `docs/spec/` | the PLANC language, taken from the Norsk Data manuals |
| `docs/be-nd500/`, `docs/be-nd100/`, `docs/host/` | the three PLANC back ends |
| `docs/ndlink-design.md`, `docs/ndlink/` | the linker and the NRF format |
| `docs/npl/` | NPL: the language, the real compiler read in Ghidra, the text format, the handoff |
| `docs/tools/` | linter rules, language server notes, editor plan |
| `docs/image/`, `tools/image/` | ND-PLANC.IMG: a SINTRAN pack with both real PLANC tool chains, built by script |
| `docs/measurements/` | things measured on the real tools, with the evidence |
| `tools/oracle/` | scripts that run a source through the real compilers and linkers in the emulators |

## Contributing

- No machine-specific paths in any file here. Sibling repositories are named, not located.
- A failing test names a real defect or goes into `docs/BUGS.md`. No tolerated-failure counts.
- Where the real compiler differs from the manual, ours copies the real compiler and the difference is written down.
- Comments cite the manual line they rely on.

## Licence

MIT. See [LICENSE](LICENSE). The exception is the `toolchain/` folder (the ND-100 and ND-500
assemblers, linkers and C compilers): each tool there keeps its own licence (BSD, the Caldera
licence of PCC, and for the ND-500 compiler, assembler and linker the ACE/NDIX origin note);
see [toolchain/README.md](toolchain/README.md).
