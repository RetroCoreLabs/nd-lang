# nd-lang

A new compiler for Norsk Data's PLANC language, written in C, that runs on Linux, macOS and
Windows and produces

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
| `docs/PLAN.md` | what is outstanding, in order; "Next" at the top |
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
runtime/       libplanc for the host
tools/         oracle harness, scripts
tests/         unit tests and the corpus
docs/          design documents, measurements, the tutorials (docs/tutorial for PLANC, docs/tutorial-npl for NPL)
vscode/        the VS Code extension
```

## Rules

- No machine-specific paths in any file here. Sibling repositories are named, not located.
- A failing test names a real defect or goes into `docs/BUGS.md`. No tolerated-failure counts.
- Comments cite the manual line they rely on.
