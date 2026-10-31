# nd-lang

Compilers and tools for the languages of Norsk Data's SINTRAN III, written in C, running on Linux,
macOS and Windows:

- **NPL** (NORD PL), a compiler whose MAC text is byte-equal to the real NPL-1896D;
- **MAC**, the ND-100 assembler, with BRF object output equal to the real MAC;
- **PLANC**, a new compiler (below).

## Status (2026-10-31)

| Language | State |
|---|---|
| NPL | done: 1475 of 1475 probes, all 45 SINTRAN units s3vs-4 and the 23 version J units with a real text equal to the real compiler (`docs/npl/handoff-2026-10-31.md`) |
| MAC | done for every form measured: `mac_unit` 766, 622 of 622 BRF objects equal to the real MAC (`docs/plan-npl-mac-editor.md` phases 5 and 7) |
| PLANC | in progress: ND-500 and ND-100 back ends, host, linker, messages (`docs/PLAN.md`) |

## PLANC

The PLANC compiler produces

- native programs for the host, with a runtime library (`libplanc`) that provides the PLANC
  runtime routines and the SINTRAN monitor calls on the host OS;
- ND-500/ND-5000 and ND-100 assembly for the existing `nd500-as` / `nd100-as`, linked by
  `ndlink` (in this repository) with the real ND runtime libraries into SINTRAN `:DOM` / `:PROG`
  files;
- a linter and an LSP server (also as WebAssembly) for a VS Code extension, from the same front
  end.

The language is taken from the Norsk Data manuals. The original compilers (PLANC-500 G, PLANC-100
I01) run in emulators and serve as *oracles* for comparison, never as the specification.

## Where to start

| | |
|---|---|
| `docs/TODO.md` | the order to get NPL, MAC and PLANC done, step by step |
| `docs/PLAN.md` | PLANC: what is outstanding, in order; "Next" at the top |
| `docs/plan-npl-mac-editor.md` | NPL, MAC and the editor extension: what is outstanding |
| `docs/npl/` | NPL: the language, the real compiler read in Ghidra, the text format, the handoff |
| `docs/tutorial-npl/` | NPL tutorial for new developers |
| `docs/setup-new-machine.md` | what a new machine needs, and the one command that runs every gate (`tools/run-gates.sh`) |
| `docs/ir.md` | the IR - the contract between front end and back ends |
| `docs/frontend-design.md` | lexer, parser, binder, checker, the C API for lint/LSP |
| `docs/ndlink-design.md` | the host linker for SINTRAN objects, and the NRF format in one page |
| `docs/measurements/` | things measured on the real tools, with the evidence |
| `tools/oracle/` | the harness that runs a `.PLNC` through the real compiler and linker |
| `tests/oracle/` | the corpus: programs with their expected diagnostics and output |

## Layout

```
src/fe/        front-end library (libplancfe)
src/ir/        IR data structures, printer, parser (textual form)
src/be-c/      IR -> C
src/be-nd500/  IR -> ND-500 assembly text
src/be-nd100/  IR -> ND-100 assembly text
src/ndlink/    the linker
src/driver/    the planc command
src/lint/      PLANC linter
src/lsp/       PLANC language server
src/npl/       the NPL compiler (the npl command)
src/npl_lsp/   the NPL language server (npl --lsp)
src/mac/       the MAC assembler (the mac command, BRF output with -B)
src/brf/       BRF object tools
runtime/       libplanc for the host
tools/         oracle harness, scripts
tests/         unit tests and the corpus
docs/          design documents, measurements, the tutorials (docs/tutorial for PLANC, docs/tutorial-npl for NPL)
vscode/        the VS Code extension for PLANC
vscode-npl/    the VS Code extension for NPL and MAC
```

## Rules

- No machine-specific paths in any file here. Sibling repositories are named, not located.
- A failing test names a real defect or goes into `docs/BUGS.md`. No tolerated-failure counts.
- Comments cite the manual line they rely on.
