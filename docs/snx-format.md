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

## Decided later the same day (owner, 2026-12-04)

- **The argument block of the door is the ND-500 CALL block** a PLANC program already builds: the count, then
  the addresses of the arguments, as offsets into the program's memory, in ND-500 byte order (a PLANC program
  compiled to C keeps its data in that order, `src/planc/runtime/planc_rt.h`). sintranx serves it with ndmonlib's
  ND-500 parameter path, through a reader over the program's memory plus a base offset. If this blocks
  another language or costs real time, a new block format is added behind a facade. In libplanc the door
  stays ONE routine.
- **REAL is a compile-time switch: ND-exact or PC (IEEE)**, in the host build and in `.snx`. Defaults: the
  host build ND-exact (it is compared with the real compilers), `.snx` PC. No monitor call passes a
  floating-point number (all 268 call YAMLs checked by the sintranx session); ND-format numbers in files
  need converters. The speed test runs the REAL-heavy programs both ways and says which mode each number
  used.
- **Our own small library over the door; WASI later, as a second layer.** Nothing of wasi-libc that a
  `.snx` uses may import a WASI function; every import of a built module is listed.
- **Speed test:** the same PLANC programs (arithmetic, sorting, text, files) as native host C, as `.snx`
  in snxwasm, and as ND-500 code on nd500x; timed only when the machine is quiet, with the load average
  beside every number, results in `docs/measurements/`. Until snxwasm runs programs, node checks the
  `.wasm` for correct output only.

## Decided (owner, 2026-12-04; the full text is Part B of `src/docs/snx-format.md` in the snxwasm repository)

- **The door:** import module `snx`, field `mon_call`, `(i32 base, i32 record) -> i32`. `base` is where the
  program's address 0 lies in `memory`; `record` is the program address of a call record of 32-bit
  big-endian words: 0 the header size in bytes (16 now; a larger one means newer fields follow), 1 the
  monitor call number, 2 W1 (the program's W1 in, the final W1 out), 3 flags written by the host (bit 0 =
  K); then, at record + header size, the ND-500 CALL block unchanged (the count, then at most 16 operand
  addresses). Result 0: done, K clear; above 0: done, K set, the SINTRAN error code (also in W1); below 0:
  the host stops the program by name and does not return (-1 call unknown, -2 record or address outside
  memory, -3 call not built). The record replaced a first three-number form the same day.
- **Start and end:** the module exports `_start` and its memory as `memory` (the wasi-sdk default). The
  program ends with monitor call 0 through the door; `_start` returning is the same.
- **Sections:** every sintranx part is a custom section `snx.<name>` right after the file header.
  `snx.version` is required, and a version newer than the loader knows is refused. `snx.name` carries the
  program name, the source language and the compiler version. No list of needed calls for now.
- **Debug information:** standard DWARF (`.debug_*` sections).
- **Memory:** 64 MiB by default; SYSTEM can change it in sintranx's settings.

sintranx runs .snx programs through the door (sintranx, snxwasm); the tests of this repository run them under
node (`tools/snx/run-snx.cjs`), a stand-in that serves monitor calls 0B and 2B only.

## What nd-lang builds

One format for every language: a front end that reaches the IR (`docs/ir.md`) gets `.snx` for free.

1. **PLANC to `.snx`:** the C back end (`src/planc/be-c`) and the runtime (`src/planc/runtime/`, libplanc), compiled for
   `wasm32` (the WASI build of CI shows the tree builds for WebAssembly). Today libplanc binds a monitor call
   to ndmonlib in the same process (`src/planc/runtime/planc_mon_ndmon.c`, through `src/planc/runtime/planc_mon_bind.h`). For `.snx` the binding is
   a second implementation of that one routine that builds the argument block and calls the sintranx door;
   nothing else in the runtime knows which one is used.
2. **NPL and MAC:** their output is ND-100 code, not IR; a path to `.snx` for them is not planned yet.
3. **FORTRAN and COBOL:** only as new front ends to the IR, much later (owner, 2026-12-04: "maybe").
4. A test runs a `.snx` built from a tutorial program in sintranx and compares its output with the real
   compiler's program, as the other lanes do.

Nothing of steps 1 to 4 starts before the open points above are decided, except work that does not depend
on them (building the runtime for `wasm32` with the call door as one routine).

### Built so far (2026-12-04)

- `src/planc/runtime/planc_mon_snx.c` is the second binding: it writes the call record and the ND-500 CALL block
  into PLANC memory, calls `snx.mon_call(base, record)`, and takes K and W1 back from the record. The door
  lives only in `snx_door()`. The program ends with monitor call 0 through the door.
- `SNX_DEBUG=1 tools/snx/build-snx.sh ...` builds a module to step in a debugger: `planc -g` (the PLANC line
  of each statement), `-g -O0`, the DWARF sections kept. The paths in them are short: the PLANC source as its
  file name alone, `runtime/...`, `prog.c`, `wasi-sdk/...`, and `.` as the compile folder, so a debugger
  started in the source's folder finds the source. The default build (-O2, no `-g`) is unchanged.
- `tools/snx/add-snx-sections.py`, run by `build-snx.sh`, writes `snx.version` (1) and `snx.name` (the
  program, `PLANC`, `nd-lang planc <git describe>`) right after the module header.
- The runtime formats its messages with its own `planc_format` (`src/planc/runtime/planc_fmt.c`), not `snprintf`:
  wasi-libc's `vfprintf` pulls in its stderr stream and with it the WASI calls fd_write, fd_seek and
  fd_close. A module built today imports only the door and exports its memory and `_start`.
- `tools/snx/build-snx.sh` builds a program (planc --emit c, wasi-sdk clang, `-DPLANC_SNX`, `--no-entry`). It needs
  0 errors and 0 warnings from planc (`planc --counts`); only a test program that shows the real compiler's
  warning may state an exact expected count, `SNX_EXPECT_WARNINGS` (docs/how-it-builds.md, "Error and warning counts").
- Test `snx_tutorial` (`tests/snx/gate.sh`): the tutorial programs as `.snx` under a stand-in host
  (`tools/snx/run-snx.cjs`, monitor calls 0B and 2B to device 1 only): 150 equal to the real compiler's
  program, 21 open in `tests/snx/SNX-OPEN` (BUGS.md W1 the stand-in's limits, W2 where the runtime's stop
  message goes). Step 4 proper - the run in sintranx itself - waits for snxwasm.
- The REAL switch: `-DPLANC_REAL_IEEE` makes a REAL an IEEE single and a REAL8 an IEEE double, computed
  by the host (`src/planc/runtime/planc_real_ieee.inc`); without it REAL is the ND-500's own, bit for bit
  (`src/planc/runtime/planc_real.c`). The compiler still writes REAL constants and start values as ND bits; the
  program turns them into IEEE numbers once (`planc_f_k`, `planc_d_k`, and the IR's `real_at` list for
  start values). OUTPUT and INPUT keep the routines read from the real #UTRE and #INRE, on the ND double:
  IEEE to ND is exact, ND to IEEE is rounded once to nearest even. The host build stays ND; a `.snx` is
  built IEEE unless `SNX_REAL=nd`. Gate `snx_tutorial` runs ND (comparable with the real compiler),
  `snx_tutorial_ieee` runs IEEE: the four REAL-printing tutorial programs print the PC's digits there
  (`tests/snx/SNX-OPEN-IEEE`, BUGS.md W3).
