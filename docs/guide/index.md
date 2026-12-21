# Start here

This is the user guide of nd-lang: how to build the tools, and how to write, compile, link and run a program in each
language on the PC, on the ND-500 and on the ND-100. The design documents, plans and measurements are elsewhere; this
guide links to them where they hold the evidence.

Every command line in this guide was run on 2026-12-12 on a Debug build of this tree under WSL (Ubuntu), with
`nd500x`, `nd100x`, `nd500-as`, `nd100-as`, `ndtool` and a private SINTRAN root on the machine. A command that could not
be run is marked **not run here**, with what it needs.

## 1. Build

```bash
git clone --recurse-submodules https://github.com/RetroCoreLabs/nd-lang.git
cd nd-lang
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j8
build/planc_unit_tests
```

The programs land here (paths inside the build folder):

| Program | Path | Guide |
|---|---|---|
| `planc` | `build/planc` | [planc](tool-planc.md) (also `--lint`, `--lsp`: [lint and language servers](tool-lint-lsp.md)) |
| `planc-run` | `build/src/planc/run/planc-run` | [planc-run](tool-planc-run.md) |
| `npl` | `build/npl` | [npl](tool-npl.md) |
| `mac` | `build/src/mac/mac` | [mac](tool-mac.md) |
| `ndlink` | `build/src/ndtools/ndlink/ndlink` | [ndlink](tool-ndlink.md) |
| `aout2brf`, `brfdump` | `build/src/ndtools/brf/` | [aout2brf and brfdump](tool-brf.md) |
| `sintran-browser` | `build/src/sintran-browser/sintran-browser` | [sintran-browser](tool-sintran-browser.md) |

A build on the Windows drive from WSL is slow: on 2026-12-12 the configure step alone took several minutes. Build on
the Linux disk when you can ([setup-new-machine.md](../setup-new-machine.md) section 1 has the measured times).
Windows without WSL: `build.bat` (MinGW from w64devkit, CMake, Ninja), output in `build\win\`.

The same with `make`, on Ubuntu, macOS and Windows (the `make` of w64devkit or MSYS2): `make` builds in `build/`
(it runs the CMake set-up first when the folder has none), `make test` runs the tests, `make release` builds in
`build-release/`, `make install PREFIX=<folder>` installs, and `make help` lists every target and option
([setup-new-machine.md](../setup-new-machine.md), "Building with make"). Release archives for Linux and Windows are made by GitHub (macOS is switched off in the workflow since 2026-12-22, no free macOS runner) on every pushed `v*` tag ("Making a release" on the same page).

## 2. What you need beside this repository

| For | You need | Where it is described |
|---|---|---|
| PLANC on the PC | a C compiler (gcc) | nothing more |
| PLANC on the ND-500 | `nd500-as` (pcc-nd500), `nd500x`, a SINTRAN root with the real `PLANC-LIB.NRF` | [setup-new-machine.md](../setup-new-machine.md) section 3 |
| PLANC on the ND-100 | `nd100-as`, `nd100x`, a pack image with SINTRAN, BRF-LINKER and PLANC-1BANK, `ndtool` | the same |
| NPL / MAC | nothing; `nd100x` only to run or debug the result | [npl](tool-npl.md), [mac](tool-mac.md) |
| the real compilers (oracles) | the emulators and Norsk Data files that are not in this repository | [the oracle scripts](tool-oracle.md) |

## 3. Your first program, three ways

```bash
build/src/planc/run/planc-run --on host tests/tutorial/ch01/T0101.PLNC
# Hello, world!
```

ND-500 and ND-100 need the tools of section 2, given by environment variables:

```bash
export ND500X=~/repos/nd500x/build/bin/nd500x SINTRAN_ROOT=~/npc-oracle-root
export NDLINK_PLANC_LIB=$SINTRAN_ROOT/SYSTEM/PLANC-LIB.NRF
build/src/planc/run/planc-run --on 500 tests/tutorial/ch01/T0101.PLNC

export ND100X=~/repos/nd100x/build/bin/nd100x ND100_IMAGE=~/repos/nd100x/BIGDISK0-K-100.IMG
build/src/planc/run/planc-run --on 100 tests/tutorial/ch01/T0101.PLNC
```

Both printed `Hello, world!`. The ND-100 run took 5 seconds (it runs in nd100x's shell mode, no SINTRAN boot; see
[planc-run](tool-planc-run.md)).

## 4. The languages

| Language | Guide | Tutorial | Reference |
|---|---|---|---|
| PLANC | [PLANC guide](lang-planc.md) | [21 chapters](../tutorial/index.md) | [docs/spec/](../spec/declarations.md) |
| NPL (NORD PL) | [NPL guide](lang-npl.md) | [17 chapters](../tutorial-npl/index.md) | [npl/language.md](../npl/language.md) |
| MAC (ND-100 assembler) | [MAC guide](lang-mac.md) | chapter 12 of the NPL tutorial | the MAC manual ND-60.096.01 (not in this repository) |
| ND-100 assembly (`nd100-as`) | [ND-100 assembly guide](lang-nd100-asm.md) | - | [be-nd100/design.md](../be-nd100/design.md) |
| ND-500 assembly (`nd500-as`) | [ND-500 assembly guide](lang-nd500-asm.md) | - | [how-it-builds.md](../how-it-builds.md) section 2 |

## 5. The tools

| Tool | Guide |
|---|---|
| `planc` - the PLANC compiler | [tool-planc.md](tool-planc.md) |
| `planc-run` - compile and run one PLANC program | [tool-planc-run.md](tool-planc-run.md) |
| `npl` - the NPL compiler | [tool-npl.md](tool-npl.md) |
| `mac` - the MAC assembler | [tool-mac.md](tool-mac.md) |
| `ndlink` - the ND-500 linker | [tool-ndlink.md](tool-ndlink.md) |
| `aout2brf`, `brfdump` - ND-100 objects | [tool-brf.md](tool-brf.md) |
| `sintran-browser` - data for the SINTRAN kernel browser page | [tool-sintran-browser.md](tool-sintran-browser.md) |
| `planc --lint`, `planc --lsp`, `npl --lsp` | [tool-lint-lsp.md](tool-lint-lsp.md) |
| the VS Code extension "ND Languages" | [tool-vscode.md](tool-vscode.md) |
| the debuggers (ND-100, ND-500, PC, crash dumps) | [tool-debugger.md](tool-debugger.md) |
| the oracle scripts (the real compilers in the emulators) | [tool-oracle.md](tool-oracle.md) |

## 6. Where the rest lives

- From source to running program, every path in pictures: [how-it-builds.md](../how-it-builds.md).
- Odd things the real compilers do: [real-compiler-faults.md](../real-compiler-faults.md).
- Our own open defects: [BUGS.md](../BUGS.md). What is outstanding: [TODO.md](../TODO.md), [PLAN.md](../PLAN.md).
- Things measured on the real tools: [measurements/](../measurements/).
