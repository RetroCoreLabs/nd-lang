# .snx - programs for sintranx, built by the nd-lang compilers

A `.snx` file is a program that sintranx (the modern SINTRAN III app, its own repository) loads and runs
as a program of a session or as a service. This page holds what is decided, what is still open, and what
nd-lang builds for it. The format belongs to sintranx; this page follows its decisions.

## Decided (owner, 2026-12-04, through the sintranx session)

- **A `.snx` program is a WebAssembly module.**
- **sintranx runs it in its own WebAssembly engine, written in C** (not WAMR, not wasm3). The engine can
  pause a program in the middle of a run; a small pool of worker threads runs programs in time slices, and
  a program that waits is set aside. Each program has its own memory and its own limits. The engine is
  checked against the official WebAssembly specification tests.
- **A program reaches SINTRAN through one door:** one imported host function that makes a monitor call,
  given the MON number and the address of an argument block in the program's own memory. sintranx checks
  every address, carries the call out on its kernel thread (ndmonlib), and writes the result back into the
  program's memory. Windows and the user interface use MON 175B through the same door.
- Before this, sintranx had no `.snx`: its own programs are C code compiled into sintranx
  (`SxNativeProgram`), calling MON 175B through an argument block.

## Not decided yet (goes to the owner before anyone builds it)

- the exact name and signature of the imported call function;
- the sections of the module: the version, the list of monitor calls the program needs, debug information;
- the version scheme.

Until then the compilers write plain WebAssembly, and the call door is kept behind ONE routine of the
runtime, so that the name and signature can change in one place.

## What nd-lang builds

One format for every language: a front end that reaches the IR (`docs/ir.md`) gets `.snx` for free.

1. **PLANC to `.snx`:** the C back end (`src/be-c`) and the runtime (`runtime/`, libplanc), compiled for
   `wasm32` (the WASI build of CI shows the tree builds for WebAssembly). Today libplanc binds a monitor call
   to ndmonlib in the same process (`runtime/planc_mon_ndmon.c`, `planc_mon_call`). For `.snx` the binding is
   a second implementation of that one routine that builds the argument block and calls the sintranx door;
   nothing else in the runtime knows which one is used.
2. **NPL and MAC:** their output is ND-100 code, not IR; a path to `.snx` for them is not planned yet.
3. **FORTRAN and COBOL:** only as new front ends to the IR, much later (owner, 2026-12-04: "maybe").
4. A test runs a `.snx` built from a tutorial program in sintranx and compares its output with the real
   compiler's program, as the other lanes do.

Nothing of steps 1 to 4 starts before the open points above are decided, except work that does not depend
on them (building the runtime for `wasm32` with the call door as one routine).
