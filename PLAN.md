# new-planc - plan

**Next:** type checking as the real compiler does it and the front-end messages still missing
(`BUGS.md` B4), then the last refused constructs; in parallel the linter, language server and
VS Code extension. After that: the host back end with `libplanc` (phase 5), the ND-100 back
end (phase 6), the tutorial (phase 7).

Where things stand (2026-10-12): the whole chain works for the ND-500 - `plancc` (front end,
intermediate form, ND-500 emitter) -> `nd500-as` -> `ndlink` with the real PLANC library ->
a domain that runs under nd500x. 116 of 117 probe programs print what the same program prints
when built by PLANC-500 G and the ND Linker (the one red probe is `BUGS.md` C1 and waits for a
decision); 222 probes give the real compiler's messages word for word and 21 are named in
`tests/oracle/TEXT-OPEN`; 18 of the 19 corpus programs compile and assemble and the 19th gets
the same error the real compiler gives it. Open defects: `BUGS.md`. Not done (each fails
loudly): everything with REAL (no trustworthy oracle, B3), `$DATE`, the link information area
of a domain (N14), and making the same bytes as the real compiler (it remembers register
contents across statements; ours always loads).

The run-and-compare test needs four variables or it says NOT RUN: `NDLINK_PLANC_LIB`,
`NDLINK_MON_LIB`, `ND500X`, `SINTRAN_ROOT` (see `src/ndlink/tests/e2e_nd500.c`).

Build and test: `cmake -S . -B build && cmake --build build && ctest --test-dir build`.

Design documents (read before implementing anything): `docs/ir.md`, `docs/frontend-design.md`,
`docs/ndlink-design.md`. Each lists its open items; an open item is answered by a measurement
through `tools/oracle/` or by Ronny, never by a guess in code.

This file holds outstanding work only. Finished items are deleted, not ticked.

## Goal

A new PLANC compiler, written in C, that

- runs on Linux, macOS and Windows;
- compiles PLANC to a native host binary with a runtime library (`libplanc`) that provides the
  PLANC-LIB routines and the SINTRAN monitor calls on the host OS;
- compiles the same source to ND-500/ND-5000 and ND-100 assembly text, assembled by the existing
  `nd500-as` / `nd100-as`, and linked by a new `ndlink` into a SINTRAN `:DOM` / `:PROG` together
  with the real `PLANC-LIB` libraries, so the output has ND's own calling convention;
- has one front end shared by the compiler, a linter and an LSP server (also built to
  WebAssembly) for a VS Code extension.

## Decisions taken (2026-10-11)

| Question | Decision |
|---|---|
| Language of the compiler | C |
| Source of truth | the PLANC manuals (ND-60.117.5, ND-860117-6, ND-20034-1, ND-10309B). The real compilers are oracles, never the spec |
| How much of the real compiler to reverse | targeted: `PLANC-LIB.NRF` in full; the `GEN*` code-generation interface in the PLANC-500 disassembly (ND's own IR); the `N500*`/`DISNRF` emission path only where the NRF spec and `nrfdump` leave questions; the PLANC-100 PROG as a second sample. Not the whole front end |
| Front end | one C library: lexer, error-tolerant parser with exact positions, AST, semantic pass, IR. Used by compiler, `planc-lint`, `planc-lsp`. Also built to WebAssembly |
| IR | the contract between front end and back ends. Carries two-exit calls, checked arithmetic, array descriptors (origo + bounds per dimension), PLANC's stack model, and per-target layout facts |
| Back ends, in order | 1. ND-500 assembly text (`nd500-as` syntax) - checked per statement against the real compiler's `$OBLIST`; 2. C text for the host; 3. ND-100 assembly text; later: IR -> LLVM IR text for the host. 68k: IR kept able, not built (no PLANC-MC compiler on disk to compare with) |
| LLVM back end for ND-500 | a separate future project, not on this one's path |
| Object route for ND targets | assembly text, never direct binary |
| Linker | new `ndlink` in this repo: one format-neutral core, readers for a.out / a.out16 / NRF / BRF, writers for `:DOM` / `:PROG`. Existing `nd500-ld` / `nd100-ld` untouched. First milestone: ND-500 - a.out + NRF in, `:DOM` out, byte-compared with the real ND Linker B01 |
| NRF writer | yes, but as an `a.out .o -> NRF` converter inside `ndlink` in this repo, so our objects can also go through the real ND Linker (second oracle). The existing assemblers are called, never modified |
| Repo | this one holds everything new: compiler, runtime, ndlink, lint, LSP, VS Code extension. `libnrf`/`libdom`/`libdesc` already exist in pcc-nd500 and are used from there |

## What exists already (sibling repositories, not located here)

- `pcc-nd500` (in `~/repos/ragge` on the WSL side): `nd500-cc`, `nd500-as`, `nd500-ld`,
  `nd500-dis`, `nd500-dump -N`, `nd500-opcodes`; `src/lib/nrf` (reads NRF, no symbol resolution,
  no writer), `src/lib/dom` (reads DOM, no writer), `src/lib/desc`. All a.out in/out.
- `nd100-tools` and `norsk_data/nd100-as`: `nd100-as`, `nd100-ld` (a.out16, nd-bsd / bare metal).
- `nd500x`: the ND-500 emulator, runs the real PLANC-500 G, ND Linker B01, NC/CAT-500.
  `tools/nrfdump.py`, `tools/nrfcheck.py`, `test/nrf_validate.c`.
- `nd100x`: the ND-100 emulator, runs PLANC-100 I01 and BRF-LINKER.
- NDInsight: the manuals, `SINTRAN/File-Formats/NRF-FILE-FORMAT.md`, `nrf-format.json`,
  `SINTRAN/XMSG/tools/planc-lint.py` (2 900 lines of regex rules - a test oracle for the new
  front end, not a base), `tools/ghidra-planc` (68k PLANC frame facts).
- Specs: NRF = ND-860289-2 Appendix D; DOM = Appendix E; BRF = ND-60.066.04;
  per-CPU frames and return conventions = ND-60.117.5 Appendix D 0.2-0.4 and Appendix C.

## How PLANC errors work (drives the IR)

Not exceptions. Two mechanisms, ND-60.117.5 6.8 and the user guide `ERRETURN`/`ON`:

1. a two-exit call: `expr ERRETURN` leaves through the error exit with `ERRCODE` set; the
   caller's nearest textually-preceding `ON ROUTINEERROR` handles it, else the error exit is
   taken again one level up. Decided at compile time by text order.
2. a handler block `ON ... DO ... ENDON` runs like a local subroutine; `ENDON` returns to just
   after the statement that raised the condition. It cannot repair the out-value.

Conditions: `ROUTINEERROR` (software), `ASSERTFALSE` (software, default handler `#FATA`/`5FATA`),
`OVERFLOW` (hardware only), `POINTERERROR` (only `NEW ... IN`), `RANGEERROR` and `STACKERROR`
(not implemented by ND). Per CPU: ND-100 skip return via `5LEAV`/`5ERET`; ND-500 K status bit and
`IF K RET` after every call; MC68000 return to LINK+2 vs LINK. Host: status return plus a jump;
`OVERFLOW` must be emitted as a check because x86 traps and ARM does not.

## Phases - outstanding work

### 0. Measurements before design
- Done: `docs/measurements/nd500-traps-2026-10-11.md` - default PLANC-500 programs have no traps
  enabled; integers wrap, `/0` saturates with the dividend's sign, `ON OVERFLOW` is dead code.
  Checked arithmetic is an opt-in IR mode; the host back end must emit ND's divide-by-zero result.
- Done: `tools/oracle/planc500-oracle.sh` - one command compiles (LIST ON + OPTION OBLIST ON),
  links with ND Linker B01 and runs a `.PLNC` under nd500x; captures diagnostics, the code
  listing, NRF, DOM and program output. Verified on the three trap programs.
- Second oracle lane (option, not built): real SINTRAN III on nd100x with the ND-5000 image -
  `nd100x --config ND5000.ini` in the nd100x repo (SMD pack `ND5000.IMG`, octobus + one ND-5000
  CPU, telnet on port 9000), log in over telnet, `@ND-500` / `DEFINE-SWAP-FILE` / `PLACE-DOMAIN` /
  `RUN`, files in and out with `ndtool`. Gives the real monitor's answer for reported traps (the
  "mother" case the standalone lane cannot measure). Whether PLANC-500 and the linker are on that
  pack is not verified yet.
- Same harness for PLANC-100 under nd100x (compile with `PROG-FILE`, or BRF + BRF-LINKER).

### 0b. Measurements still owed to the designs (each one small, through the oracle harness)
- `REFERENCE` routine modifier: `$OBLIST` of AP 2645 vs a plain routine (`docs/ir.md` 10).
- Array descriptor byte layout for a two-dimensional array parameter (`$OBLIST`).
- SET iteration order in `FOR x IN set`.
- Lexer leftovers, listed at the end of `docs/measurements/lexer-2026-10-11.md`: `%%` outside a
  string, `$` + blank at line start, `$` + unknown word, control characters in the source, `#`
  at a line end, reserved words longer than 10 characters.
- `:=:` semantics (probe LEX42 left a = 3, b = 3 from a = 3, b = 4) - read RM ch. 5, then probe.
- Reals print as `0.00` with `'F12.2'` (probe LEX46): find the right format or the fault.
- How the compiler emits checked arithmetic when traps are enabled (`ENTT` handler vs `IF O`
  tests) - needs the nd100x + ND-5000 lane or `SET-TRAP-CONDITION` through the real linker.

### 1. Language specification table
- One table of every syntax and semantic rule from ND-60.117.5, with section and line citation,
  including the per-CPU rules. Start from the `planc` skill's rule list. This is the test plan for
  the front end.
- Test corpus: every program in the three manuals, the CLIENT/SERVER programs, PLANC sources
  found on the disk images. Each with expected diagnostics from the real compiler.

### 2. Front end library
- Preprocessor on top of the lexer's directive tokens: `$INCLUDE`, `MACRO`/`ENDMACRO`,
  `$IF/$ELSIF/$ELSE/$ENDIF`, `$TARGET-MACHINE`, `$CPU-EXTENSION`.
- Decision for Ronny (queued): after four chained `ILLEGAL CHARACTER` errors PLANC-500 G goes
  silent to the end of the file (looks like a fault). Ours keeps reporting. Copy the fault or not?
- Error-tolerant parser, exact positions, declare-before-use and `?` predeclaration.
- Semantic pass: types, INTEGER RANGE sizing, MODULE/EXPORT/IMPORT, records with routines, SET,
  arrays, BYTES, in-value/out-value, same error texts as the real compiler.
- IR.
- `planc-lint` CLI; every rule in `planc-lint.py` reproduced as a test.
- Milestone: whole corpus parses with zero errors; bad programs give the same diagnostics as
  PLANC-500 G.

### 3. ND-500 back end
- IR -> `nd500-as` text following ND-60.117.5 App. D 0.3 and the user guide "Data/runtime
  organization on the ND-500(0)" (ENTS/ENTM/INIT, CALL/CALLG, IF K RET, I1/A1/D1 results,
  array descriptors, packing bit 31 -> 0).
- Compare with `$OBLIST` output per statement.
- `$*` inline assembly pass-through.

### 4. ndlink (this repo) and NRF writer (pcc-nd500)
- Core link model and fixup language rich enough for NRF's loader program (REP, MIS arithmetic,
  compound groups).
- Readers: a.out (ND-500), NRF with symbol resolution. Writer: `:DOM` (Appendix E).
- Oracle: same inputs through ND Linker B01 under nd500x; byte-compare segments.
- `a.out .o -> NRF` converter (in ndlink), so the real ND Linker can link our objects too.
- Documentation written in the code first (every record type and layout rule cites the manual
  line), newcomer page "how a link happens" generated from it.
- Second milestone: a.out16 and BRF readers, `:PROG` writer, oracle BRF-LINKER under nd100x.

### 5. Host back end and runtime
- IR -> C text; host `cc`.
- `libplanc`: PLANC-LIB routines (I/O, OUTPUT/INPUT formatting, conversions, INISTACK, error
  path, `#FATA`), checked from the disassembled `PLANC-LIB.NRF`; MON layer mapping SINTRAN
  monitor-call numbers to POSIX / Win32, scoped by what the corpus calls.
- Milestone: corpus programs give the same output on Linux as under nd500x.

### 6. ND-100 back end
- IR -> `nd100-as` text following App. D 0.2 (B-register frames, 5INIT/5ENTR/5LEAV/5ERET,
  16-bit word, packing bit 15 -> 0, two-bank).

### 7. PLANC, step by step - a tutorial written alongside the compiler
- A graded introduction to PLANC programming: starts with hello world and adds one idea per
  chapter until the whole language is covered (types, arrays and BYTES, records and pointers,
  routines with in-/out-values, modules and EXPORT/IMPORT, SET, ON/ERRETURN error handling,
  INISTACK and NEW, monitor calls, inline assembly per CPU, the `$` directives).
- Every chapter's programs are real files in the test corpus, compiled by the real compiler
  through the oracle harness and by ours, so the tutorial can never drift from what the compiler
  accepts. Each program's expected output is recorded next to it.
- Everything learned while building the compiler, runtime and linker - the measured facts
  (e.g. `docs/measurements/`), the per-CPU differences, the traps that bit us - goes into the
  tutorial as it is learned, not afterwards.
- Published as the project's documentation site together with the compiler and linker pages.

### 8. Tooling
- `planc-lsp` in C on the front-end library; WebAssembly build.
- VS Code extension: TextMate grammar + LSP client.
- Later: IR -> LLVM IR text for the host.

## Rules for this repository

- No machine-specific paths in any file here. Sibling repositories are named, not located.
- A test that fails names a real defect or goes into BUGS.md. No tolerated-failure counts.
- The spec is the manuals. Agreeing with the real compiler is a regression check, not proof.

## Decided by Ronny on 2026-10-12 - still to be built

1. **Probe BE08 (BUGS.md C1): follow the manual.** Ours keeps giving 44. The real compiler gives
   300 because of a fault in its register memory: after BY1 =: u1 it stores the whole of W1
   again without cutting it to one byte (for INTEGER1 it widens the byte first and gets 44).
   To do: take BE08 out of the run-and-compare list, keep the probe and its listing as a
   documented difference from PLANC-500 G, close C1.
2. **Chained ILLEGAL CHARACTER errors.** The compiler gives up the way the real one does by
   default (silence after the fourth with no good statement between), with the limit settable;
   the linter and the language server keep reporting. To do: an option in planc_options, the
   compiler driver sets it, lint and LSP do not.

## Monitor calls - design given, no go-ahead yet

Ronny asked how one implementation of the SINTRAN monitor calls can serve the ND-500, the
ND-100 and native host programs. The design given (in the conversation of 2026-10-12): handlers
in ndmonlib see only typed parameters and one way to end a call; a small table of functions per
target (fetch and store a parameter, read and write program memory, finish the call) holds
everything that differs; a per-call table says where each parameter is on each target. The
ND-500 call form becomes one of three bindings. No decision yet on whether new-planc takes
ndmonlib as a submodule for the host runtime; until then the host runtime keeps its own code
for the calls the probes use.

## Decisions waiting for Ronny

1. Whether libplanc binds to ndmonlib (see above).
