# The old PLAN.md, kept whole (archive of 2026-10-13)

This is `PLAN.md` as it stood before it was rewritten into one current plan with phases and todos
(the version in the commit `1f07b74`). It began as the plan of 2026-10-11 (phases 0 to 8) and was
added to by twenty worker rounds, so its numbers and its "Next" are old: read it as a record, not
as a status. The current plan is `PLAN.md`; the current state of every defect is `BUGS.md`.

What is in here that is not in `PLAN.md` any more, and where it went:

- the decisions of 2026-10-11 and "How PLANC errors work" (the design of the two-exit calls and
  the handler blocks, drives the intermediate form): a design record, only here and in
  `docs/ir.md`;
- "What exists already (sibling repositories)": only here, and in the skill file;
- "Monitor calls - one implementation for every target (ndmonlib)": the design and the answer
  to how one library serves the ND-500, the ND-100 and native programs; its steps 1, 3 and 4 are
  done (`docs/host/ndmonlib-review.md`, the submodule and `runtime/planc_mon_ndmon.c`, `build.bat`),
  steps 2, 5 and 6 are now phase 5 todos 6, 8 and 7 of `PLAN.md`;
- "The end goal" with the measurements of 2026-10-12 and "Requirement: the final files must
  match" with its status paragraphs and its ordered list of causes: the numbers are stale, the
  causes are in `BUGS.md` C5 to C13 and `docs/be-nd500/byte-differences.md`;
- phase 0 and 0b (the measurements before design): the open ones are todos of phase 1;
- the long state paragraph of the ND-100 phase of 2026-10-13: now `BUGS.md` D1 to D37.

The text below is the old file, unchanged.

---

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
loudly): everything with REAL (no trustworthy oracle, B3), `$DATE`, and making the same
bytes as the real compiler for every probe. **Same bytes on the ND-500 after round ten
(2026-10-12): 201 of 235 probes are the real compiler's object byte for byte, 34 are
named in `tests/bytes/OPEN`, 16 of them written differences held to their exact places.
Every corpus program PLANC-500 G compiles is in the test (13): `CHATSV`, `CHATLIB`,
`CHATARR`, `CHATCTST`, `CHATKT`, `CHATTST`, `CHATVT`, `KEYPROB`, `SPLITA` are the real
objects; `CHAT` (six instructions), `CHATMON`, `CHATUI` and `TESTUI` (one each) differ
in written differences and in nothing else.** What is left there, by the `BUGS.md` entry
of the first difference (the table with every probe is
`docs/be-nd500/byte-differences.md` sections 14.0, 15 and 16; round ten built routines
declared inside a routine and FOR without the loop instruction, and did nothing else of
its list, 16.6 there - the fence and the old code are still there): C10 6 (a whole-byte component of a
RECORD PACKED - `BE11`, `BE14`, and `PKR05` with a written difference beside it; NEW -
`BE18`; add in place inside USING - `USE06`; the register of a `GETBF` of an element of
an array of records - `PKR06`), C12 5 (FOR over a list and the list operators - `BE19`,
`BE41`, `BE42`; the descriptor words of an array pointer - `BE20`; the set operators of
`BE21`) and the written `CS08` and `FR04`, C15 1 (`FR06`, written), C8 4 (`BE24`, `BE29` old code; `PKU07`; `GEN22`, one written difference
of the kind of `PT01` not yet held to places), `PL01` (written, with `W2 LADDR q` open
beside it) and 11 written ones, C9 1 (`BE22`)
and the written `FL04`, C13 1 (`SC03`), A2 1 (`PKU08`, written). Owner's
decisions waiting: whether any of the masks of the chat programs is to be given up
(`docs/be-nd500/byte-differences.md` 13.5 and 14.6); **and whether the limit of a FOR
that is a data-element is to be copied at the start of the loop, as the manual says, where
both real compilers read it at every round (`BUGS.md` C15, probe `be/FR06`: the real
program prints 1 1 1 4, the manual gives 3 5 4 4, ours 1 5 4 4).**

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
- Packing by bits (`BUGS.md` A2): the layout is built for both machines, the code for the
  ND-500 and the native program. Still to build on the ND-500, each measured on PLANC-500 G
  (`docs/measurements/packed-2026-10-13.md` section 11): `++`, `--`, `:=:` on a component of
  some bits, a component as a WRITE parameter and as a FOR variable (probes `PKU01`, `PKU02`,
  `PKU04`, `PKU05`), a row of bits inside a record and with two dimensions (`PKU10`,
  `PKU11`); a module data-element declared `= other` needs bounds in the lowering before
  `PKA01` can run. Not measured: a component in `MONITOR_CALL`. The ND-100: `BUGS.md` A21
  and A20 say what is measured, built and still refused there; the ranges with a sign bit
  (`pack_width`, ND-500 only today) are measured right on PLANC-100 F too (probe PKN4) and
  can be let through. Owner's call: `BUGS.md` A19 (ranges the real
  compiler gives too few bits).
- Arithmetic between constants at compile time (`BUGS.md` A17, A16): both real compilers do
  it, in 32 bits; `docs/measurements/constants-2026-10-12.md`.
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
- `$*` inline assembly (`BUGS.md` A1): a line fails the compile by name. What an inline
  assembler needs per back end: `docs/measurements/commands-2026-10-12.md`, last section.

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
State (2026-10-12): the chain runs - `plancc --target 100` -> `nd100-as -u` -> `aout2brf`
(`src/brf`) -> the real BRF-LINKER with the real `PLANC-1BANK-F00` under nd100x. Gate: ctest
`e2e_nd100` (needs `ND100X`, `ND100_IMAGE`): the probes on its must list are the real
compiler's object and program file byte for byte; the probes on its open list run and
print the right text and differ in their bytes (`BUGS.md` nd100 D1). Design: `docs/be-nd100/design.md`. Outstanding, in this order:
- Register memory, the comparisons with 0 and the placing of address words as PLANC-100 F
  has them, until the four open probes match byte for byte (D1).
- 32-bit values, what is left (D20; what is built is in `src/be-nd100/emit100_long.inc`
  and `docs/be-nd100/long-patterns.md`): AND, OR, XOR, NOT, shifts, ABS and `**` on
  32-bit values (KEYPROB stops at `(termType AND bitVdu) = 0`), a 32-bit FOR variable, a
  WRITE parameter that is an element or a component (measured, probe LS). Each: a probe
  on PLANC-100 first.
- **The chat client and server for the ND-100, next (2026-10-13).** Four of the twelve
  chat sources are the real PLANC-100 F object word for word and on the gate's list
  (CHATLIB, CHATARR, CHATKT, CHATVT); the real objects and program files of all are in
  `tests/nd100-golden`, and the real chain loads client and server on the oracle's
  pack. What stops the two programs, in this order (`BUGS.md` nd100 D23): `MONITOR_CALL`
  (D28: measured, probe MC1 - the server stops at its first one, with BYTES as an
  operand, which is not measured yet), then `ON ROUTINEERROR` handlers (D27: measured,
  probe HN1 - the client stops there; a handler inside a handler, and `OUTPUT` and
  `MONITOR_CALL` under a handler are still to be measured), then every next stopper,
  then the comparison with the real objects and the load as `CHATCC:MODE` and
  `CHATSV:MODE` do it (`ORACLE_LIBS` of `tools/oracle/planc100-oracle.sh`). The patterns:
  `docs/be-nd100/handler-patterns.md`.
- The chat library module against the real object (D21): the multiplication by a power
  of two as a shift first (which constants, which instruction, division too), then
  every difference after it, until CHATLIB is on the gate's list. Not started.
- Routines, the rest (D2; what is built is in `docs/be-nd100/routine-patterns.md`):
  routines inside routines; STANDARD. Each: a probe on PLANC-100 first. (ON ROUTINEERROR
  handlers are measured: D27, the first item above.)
- Arrays, what is left (D13; what is built is in `docs/be-nd100/data-patterns.md`): an
  array declared inside a routine (measured, probe DA5); a part of an array as an
  argument (CHATTST stops there: `askSize(tx(0:9))`); BYTES with a negative odd lowest
  index; BYTES with an odd lowest index inside a record or a routine (not measured).
- Records, what is left (D15; what is built is in `docs/be-nd100/record-patterns.md`):
  arrays of records, arrays and BYTES inside a record (measured, probe DR4, section 3 of
  the document), a record stored into a record in the pairings no probe had, the address
  of an element with an index that is no constant. `IND(p).component` is refused by the
  front end (D16: not started; it needs a probe of `IND(r).pointer-component` on both
  real compilers before the parser is changed, see the note in `BUGS.md`).
- Next by need, over `tests/oracle100` (2026-10-13: 224 of 253 probes compile with
  `plancc --target 100`; the first refusal of each other one): a handler, a routine
  inside a routine or a FOR over a list (3), a packed data-element whose layout is not
  measured (3, A2), an array declared inside a routine (2), a statement that is not a
  store or a call (2), a store of a whole array (2), and one each of the kinds
  `BUGS.md` nd100 D13 to D20 name.
- Measure and add to the ND-100 row of `src/fe/layout.inc`: sets, array pointers,
  `RECORD PACKED` (A2), arrays of REAL.
- The front end still makes the jump at the end of an IF without ELSE and of a FOR without
  EXITWHILE, marked `slot = 1`; both ND back ends leave it out now, so the mark and the jump
  can go from `lower.c` (D7).
- Modules: EXPORT and IMPORT of data-elements, arrays and routines and a module without
  a main program are built (`docs/be-nd100/module-patterns.md`). Left: a component or
  ADDR of an imported record (D17, the front end), `IMPORT` of an array without bounds
  as the real error (D18, the front end), a text into a BYTES parameter (D19, the front
  end), an exported array of records with index 0 away from the first element (not
  measured). Two-bank code.
- CASE, FOR over a list of values and routines inside routines: not measured and not
  built (the chat client and server have no CASE). Handlers and MONITOR_CALL are
  measured and not built: the first item of this list.
- Decisions waiting: `SAD SHR 20` as a data word (D5); whether nd100-as gets names that
  start with a digit and a start-address directive (`design.md` 9).
- A `:PROG` and BPUN writer of our own (phase 4, second milestone); today the real linker
  makes the program file.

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

## Monitor calls - one implementation for every target (ndmonlib)

Ronny asked how one implementation of the SINTRAN monitor calls can serve the ND-500, the
ND-100 and native host programs, and on 2026-10-12 said to put the answer into the plan and the
to-do list ("great add details for this to the plan and todo").

**The answer: extend ndmonlib; nothing new is built beside it.** ndmonlib is the sibling
repository `RetroCoreLabs/ndmonlib`. nd500x and nd100x both carry it as a submodule under
`external/ndmonlib`; Ronny confirmed the stand-alone checkout and the submodule copy are the
same.

What was checked in the sibling repositories (2026-10-12):

- nd500x reaches the library through one file, `src/cpu/nd500_mon_sintran.c`; a stub replaces
  it when the library is switched off. That file is the ND-500 binding.
- The library never touches program memory itself. It reads and writes bytes, halfwords and
  words through functions the binding hands it, gets the addresses of the call's operands, and
  ends a call through a function that sets the K flag.
- Where it fills a buffer itself it writes high byte first with its own helpers
  (`src/support/mon_file_table.c`). A text search found no place where a buffer is read through
  a host 16- or 32-bit pointer and no use of host byte-order macros. That is a search, not a
  reading of every handler.
- Its README counts 234 registered calls, 62 done and 172 stubs. Not counted against the files.
- nd100x has the submodule and names it in its build file. Whether it has a working ND-100
  binding was not looked at.
- nd500x builds on Windows with MinGW GCC from w64devkit, CMake and Ninja (`build.bat`); its
  README says MSVC is untested. The same tool chain is the Windows tool chain for new-planc.

**How a native program (Windows, Linux, macOS; x86 or ARM) uses it.** The host is
little-endian or big-endian, 32- or 64-bit; the ND-500 is big-endian with 4-byte addresses. So:

- all PLANC data of a native program lies in one byte array in ND-500 order, and a PLANC address
  is an offset into it (already the rule for the host back end, phase 5);
- the host binding gives ndmonlib functions that load and store values in that array byte by
  byte, so the result does not depend on the host's byte order or pointer size, and the handlers
  run unchanged;
- compiled C calls one runtime function with the call number and the addresses of the operands,
  as PLANC-500 G passes every operand of `MONITOR_CALL` as an address
  (`docs/measurements/backend-2026-10-11.md` 1.18); the binding hands them on;
- the function that ends a call sets a status the generated C tests after the call, the same
  place the ND-500 code has `IF K RET`;
- a native build has ND-500 sizes, so it uses the ND-500 form of the interface. An ND-100 form
  (16-bit words, parameters in registers, skip return) is needed for nd100x, and for a native
  build only if one with ND-100 sizes is ever made.

**The oracle.** What a call really does is settled by real SINTRAN (SINTRAN III on nd100x with
the ND-5000 attached, phase 0), not by a second emulation agreeing with the first. A handler
counts as done when it has been checked against that lane. Calls that only mean something inside
the real monitor (RT programs, segments, reservations, XMSG) stop the program with the call's
name; they never give back a made-up value.

To do, in order:

1. Read every handler of ndmonlib once for anything that depends on the host (byte order, word
   size, a host pointer kept in program memory) and write the result down. The text search above
   is not enough.
2. Find out whether nd100x has a working ND-100 binding, and whether the library's call context
   can carry parameters in registers and a skip return; if not, write the change needed as an
   issue for ndmonlib (the design: handlers see typed parameters and one way to end a call; a
   small table of functions per target holds everything that differs; a per-call table says
   where each parameter is on each target).
3. Take ndmonlib into new-planc as a submodule and write the host binding in `runtime/`; the
   host runtime's own code for the four calls the probes use (0, 2, 11B, 32B) goes away.
4. Correct two places where MSVC was assumed without reason: the instructions the host back end
   was built under ("must compile on Windows (MSVC)") and the MSVC branch of the root
   `CMakeLists.txt`. The Windows tool chain is MinGW GCC (w64devkit) with CMake and Ninja, as in
   nd500x; add a `build.bat` of the same kind.
5. Build and run the host path on Windows with that tool chain, and on an ARM host.
6. List the monitor calls the corpus and the tutorial programs use, in the order of how often;
   fill in the missing handlers in ndmonlib in that order, each checked against real SINTRAN.

## Decisions waiting for Ronny

On the image `ND-PLANC.IMG` (`docs/image/contents.md`), built 2026-10-12:
1. The ND-500 side does not come up by itself after a boot: user SYSTEM must give
   `START-SWAPPER` first. Leave it a manual step, or add a start-up job, or change the access
   bits on `CONTROL-STORE:DATA` and `SWAP-FILE:DATA` - each is a change to the base system.
2. `PLANC-100-B-I01:PROG` does not start (no output). Keep it on the image or not.
3. The domains sit on SYSTEM as on the base pack; move them to `DOMAIN-USER` or not.

On the assembler `nd100-as` (`docs/be-nd100/nd100-as-changes.md`), changed 2026-10-12 in its own
repository, not committed, not installed:
4. Review, commit and install it. Until then the ND-100 back end keeps the underscore rule,
   the start-address stab and the two instruction words written as data (BUGS D5, D6).
5. `banc` has the same word as `band` in its table; the manual says 177000B. Not changed.

## Outstanding on the image

- Link one program each with the XMSG, the screen and the two-bank libraries on the image;
  today they are checked by sum only.
- Use the image as the pack for both oracle scripts in place of two packs.

## The end goal: the chat client and server (Ronny, 2026-10-12)

The chat system in the NDInsight repository (`SINTRAN/XMSG/SINTRAN-CHAT`, PLANC, about 15 000
lines) is to be compiled by this compiler and to run without fault on the host, on the emulated
ND-5000 and on a real ND-5000. Order of work, as Ronny gave it:

1. The ND-100 target first: our output in the real ND-100 formats (BRF objects, `:PROG` and
   BPUN program files), so that it lines up with what PLANC-100 and the BRF linker make.
2. Then a `:DOM` of the chat client.
3. Then the server. Open: whether, and how, an ND-100 RT program can run as a background / RT
   program on the ND-5000. To be found out from the manuals and the real system, not assumed.
4. Later, and not before the steps above: XMSG. A new library `ndlibxmsg`, learning from the
   XMSG code in C# in the RetroIO repository. A large piece of work.
5. ndmonlib will need more for RT programs. On Linux and Windows an RT program is a daemon or a
   service: it runs in the background and other programs talk to it.

Measured on 2026-10-12 (sources copied to a scratch folder, nothing kept in this repository):
- all 12 chat sources through the linter, our compiler, `nd500-as` and `ndlink`, and through the
  real PLANC-500 G: 11 are clean with both; the fragment CHATXMS is in error with both, first on
  the same line with the same first message, NOT PREVIOUSLY DECLARED "XRADDR" (since
  2026-10-12; what the real compiler says after it is `BUGS.md` B2, probe TYN09);
- the server (CHATSV + CHATLIB) links for the ND-500 with `XMP-500-B02.NRF`, the Monitor Call
  library and PLANC-LIB, from our objects and from the real compiler's;
- the client links too, with `INTERF.NRF` and `COBOL-85-LIB.NRF` (the VTM modules) added: no
  undefined name, from our objects and from the real compiler's, with `ndlink` and with the
  real ND Linker; `ndlink` fed the real objects writes the real linker's file, every byte,
  link information included. The test `ndlink_chat` holds this;
- our code is 27 to 31 per cent bigger than the real compiler's; our data area for the server
  is 640 bytes bigger, which is not explained yet;
- under the standalone nd500x client and server, real and ours, stop at their first monitor
  call, 513B (XMSG from the ND-500), which nd500x and ndmonlib do not have;
- on real SINTRAN (VSX/500 L with XMSG M00, emulated ND-100 and ND-5000) our server and our
  client run: the client joins, says lines, `/who`, `/list`, `/nick`, `/topic`, `/exit`, with
  the same screen text as the real chain's pair. Most commands, two clients and a server
  without a terminal are not tried.

**Where the two programs stand, step by step, and what is left in which order:**
`docs/chat/status.md` (what goes into what, real chain against ours at compile, link, place
and run, the monitor call table, the list of what stands between today and "runs without
fault" with an owner for each item).

## Requirement: the final files must match (Ronny, 2026-10-12)

"Correct first, identical later" is over. For the same source:
- the `:PROG` file made from our ND-100 output must match the one made by the real PLANC-100 and
  the real BRF-LINKER;
- the `:DOM` file made by our compiler, `nd500-as` and `ndlink` must match the one made by the
  real PLANC-500 G and the real ND Linker.
Every difference is analysed, root-caused, fixed and validated, and the comparison is in the
unit tests (`bytes_nd500`, and its ND-100 twin), with a named list of what does not match yet.

`ndlink` fed the REAL compiler's object gives the real file, every byte: 205 probes, the 43
links of `tests/ndlink/order` (several modules, names left undefined, no main program,
libraries written by hand) and the two chat programs are held by `ndlink_oracle` and
`ndlink_chat`; three domains made on a REAL SINTRAN are held too, but for their LINKLOCK
(`tests/ndlink/sintran`). The link information is written the real linker's way
(`docs/ndlink/link-information-format.md`). The whole domain from OUR whole chain is the
real file for every probe of `tests/bytes/MATCH` and every link of `tests/bytes/DOMAINS`
but the chat client, which is held to the exact places of its six written differences
(`domains_nd500`). No list can hide a case: every real domain file in the folders must be
named by a live line, or the tests fail for it by name.
Outstanding for the linker, each in `BUGS.md` under its number:
- **for the owner to decide:** which two segment numbers `ndlink` writes by default (N14:
  2 and 3 as under nd500x, or 0 and 1 as measured on real SINTRAN), and whether a
  reference with a numeric field of 1 to 3 bytes follows the manual or ND Linker B01 (N19);
- N8: a module without END in a file that has no fast load vector;
- N1, N2, N5 to N7, N10 to N12: not measured with hand-made files yet (none of the 231
  objects and 13 libraries at hand holds such a group, where a count can tell);
- N18 and A11, what is left: plain outside names, module boundaries in one object, an
  exported stack array; a later APPEND session on a domain with undefined names; a name of
  19 letters or more in the printed list.
With OUR compiler's
object, `bytes_nd500` (2026-10-12, after round six): 153 of 205
probes have the real program and data bytes, start address and exported names; 52 are named
in `tests/bytes/OPEN`, each with the cause of its first difference as it is today. The two
chat programs: both data areas have the real order and length; the client's program is
17 409 bytes against 17 399 and differs in 7 places - 5 of them masks that are written
differences, at the lines `docs/be-nd500/byte-differences.md` 12.5 names; the server's has
the real length, 24 771 bytes, and differs in 3 places, all the fill of a BYTES in one
routine.
Screen libraries for the chat client exist for the ND-500
(`docs/be-nd500/vtm-library-search.md`). A domain without link information runs on real SINTRAN
(`docs/ndlink/link-information-on-real-sintran.md`).

Outstanding for the same bytes on the ND-500, in the order to take them
(`docs/be-nd500/byte-differences.md` has the evidence for each):
1. C10 (19) - FIRST the fill of a BYTES ("value =: bytes", SFILL): it is all that keeps
   the chat server from matching. What PLANC-500 G writes is read in `BE33` (section
   12.4); it needs temporaries of their true size at the frame counter - a byte temporary
   is one byte in the real frame and a whole word in ours (section 12.1). Then text into
   BYTES of the frame and text moves in the register memory
   (BE14, BE27, GEN35); a part of an array in a call the old code writes; an array
   inside a record behind a pointer and a component of an element of an array of records,
   `BY RLADDR` (GEN22, BE35, AL01 - needs a form of its own in the intermediate form);
   shift counts (BE37, HST05, BE38, BE39); the add in place on a component (BE18, USE06);
   `x + 0` as an operand (NW02); BE11, BE26.
2. C9 (7) - a call inside a parameter or the value of an OUTPUT: move FREES as the real
   compiler does (BE01, DCL30, BE28, and the last two places of the chat client that are
   no written difference: its line 5715); GEN03 (maybe the unused string descriptor of
   section 12.4), USE01, BE22; the words the set operators, NEW of an array and a routine
   inside a routine make (the front end does not say which they are yet: `note_hidden` in
   `src/fe/lower.c`). FL04 is a written difference that stays.
3. C8 (12) - the narrow in-value cut at the call, on every way of calling (BE06); STANDARD
   calls and MONITOR_CALL into `regs.inc` (BE24, BE29); BE16. Written differences that
   stay: RM07, PT01, PL01, NW01, BE40, CS09. **For the owner to decide:** the three masks
   behind the out-value of the imported BYTE routine `MON1` and the two in front of a CASE
   jump keep the chat client from matching; section 11.6 says what the choice is and
   section 12.5 names the five lines.
4. C12 (11) - a routine inside a routine before the entry of its outer routine (GEN07, BE15);
   a call while a handler is in force (BE13); FOR over a list and the list operators into
   `regs.inc` (BE19, BE41, BE42); the FOR ends without `LOOPI` (FR01, FR02, and BE21 for an
   enumeration); a CASE selector of two or four bytes. CS08 is a written difference.
5. C11 - the index arithmetic of a two-dimensional array between constants (BE10); arithmetic
   between constants for the ND-100 (A17: measure PLANC-100 F first).
6. C13 - a set type of more than 256 members (SC03; both compilers warn).


# PLAN.md as it stood on 2026-10-14 before the rewrite into phases A to J

# new-planc - plan

**Next:** the host side of Q21 (phase 2 todo 9: the host copies BE08, RM07, PT01, PL01, FL04, CS08), the tutorial gate for the host (phase 8 todo 1 (b)), and B3 (REAL, the last open tutorial program: settle on the second lane whether the emulator or the compiler is at fault); then the ND-100 constructs that are measured and not built (phase 4 todo 2); the owner answers Q3 to Q20.

**HOLD (owner, 2026-10-12): no XMSG development** (`ndlibxmsg`, `ndxmsgd`, the XMP routines, XMSG rules, Q19, Q20) until the
owner says he is very involved. What is in the tree stays as it is. Runs of the chat on real SINTRAN are not development.

This file holds outstanding work only. Finished items are deleted, never ticked. Detail lives in `BUGS.md` (defects, by
number) and in the documents each todo names. The first plan (2026-10-11), the design records and the long measurements
that stood here are in `docs/plan-archive-2026-10-13.md`; the decisions already taken are in the skill file ("Decided -
do not reopen").

Goal: a new PLANC compiler in C - one front end for compiler, linter and language server; back ends for the ND-500, the
ND-100 (assembly text) and the host (C with `libplanc` on `external/ndmonlib`); a linker `ndlink` and an a.out to BRF
converter. The real compilers and linkers under nd500x and nd100x are the oracles. Requirement (owner, 2026-10-12): our
final `:DOM` and `:PROG` are byte for byte the real chain's, compared in the unit tests. End goal (owner): the chat
client and server (NDInsight repository, `SINTRAN/XMSG/SINTRAN-CHAT`) compiled by ours run without fault on the host, on
the emulated ND-5000 and on a real ND-5000.

## Where it stands

Rows that say 2026-10-13 were measured by the coordinator of that day in an own build folder (Debug with
`-fsanitize=address,undefined`), library variables set, nothing skipped. `e2e_nd100` and `e2e_chat_host` were
NOT run that day; their rows are older. The other rows are as the earlier rounds left them:

Measured in this round (machine date 2026-10-12; the other documents of the round carry 2026-10-13), in a Debug build
with `-fsanitize=address,undefined`. Every gate that was run passed except the one case named in the unit row. The host
gates were not run; those rows are taken from the files named. The ND-100 rows are from the ND-100 worker's own runs of
the same day (`e2e_nd100`, `planc_unit_tests`, `brf_unit`).

| What | Number | Gate (measured unless it says otherwise) |
|---|---|---|
| Unit suite | 190 of 190 cases (2026-10-14, after card T14; before that 183 on 2026-10-13, after card T7; own build, Debug with sanitizers; 594 message texts word for word, 42 open) | `planc_unit_tests` (ctest `unit`); `brf_unit` passed |
| Message texts of the real compiler, word for word | 518 of 559 probes; 41 open (B1 11, B2 28, B5 2) (round fifteen, unit suite: 514 of 555, and round thirteen of the ND-100 worker: four more, `INI10`, `IND01` to `IND03`; and 24 probes of PLANC-100 F in `tests/oracle100-fe`) | `planc_unit_tests`, case "message texts"; `tests/oracle/TEXT-OPEN` |
| ND-500 object bytes | 342 of 342 probes are the real object (2026-10-14, after card T14; `BE22` since the assembler fix of C16). No written difference is left | `bytes_nd500`; `bytes_nd500_lengths` passed |
| ND-500 whole domain file from our chain | 351 are the real file; 1 refused by our compiler (2026-10-14, after card T14) | `domains_nd500` |
| ND-500 programs run | `e2e_nd500` 327 of 327 programs print what the real build prints; `e2e_host` 157 of 157 natively, about 70 seconds (2026-10-14, after card T14). The tutorial: 130 of the 131 programs that have a real output print the same; 1 is open by name (`ch16/T1601`, REAL, B3) | `e2e_nd500`, `e2e_host`, `tutorial_nd500` |
| Corpus programs PLANC-500 G compiles (13) | 9 are the real objects (`CHATSV` `CHATLIB` `CHATARR` `CHATCTST` `CHATKT` `CHATTST` `CHATVT` `KEYPROB` `SPLITA`); 4 differ only in written differences (`CHAT` 16 places, `CHATMON` 2, `CHATUI` 4, `TESTUI` 1) | `bytes_nd500` |
| ndlink fed the real objects | the real file, every byte: 204 + 1 probes, 154 of 154 links, 3 domains made on real SINTRAN but for the LINKLOCK; chat client and server whole (2026-10-13, after card T7) | `ndlink_oracle` (74 unit cases in `ndlink_unit`), `ndlink_chat` 2 of 2 |
| Tools and host runtime | 49 cases (lint, language server); 160 + 72 checks (runtime, ndmonlib binding); new, 2026-10-12: 37 (monitor call routines), 32 (host handlers), 195 (ndlibxmsg), 76 (screen library), 25 (terminal module, POSIX) | `tools_unit`, `host_unit`, `host_unit_mon`, `host_unit_monlib`, `host_unit_monx`, `host_unit_xmsg`, `host_unit_screen`, `host_unit_term` |
| ND-100 gate | 2026-10-13, the tree of card T5 (the program itself, 15 minutes, without `E2E100_LOAD_ALL`): 186 of 186 probes match the real object and program file, 222 of 222 designed probes have the real object, 0 failed; 3 open, the written differences `RC03` (D12), `KGJ` (D25), `ELA` (D26). Not run on the tree of card T7 | `e2e_nd100` |
| Chat sources the real object, ND-100 | 11 of 12 (`CHATLIB` `CHATARR` `CHATKT` `CHATVT` `CHATSV` `CHATMON` `CHATTST` `CHATUI` `KEYPROB` `CHATCTST` `CHAT`); seven of them are loaded by the real BRF-LINKER from our objects and give the real `:PROG` (`CHAT:PROG` md5 5819a6d0..., 108 544 bytes); `CHATXMS` is a fragment. Server and client run on real SINTRAN from our files and the real ones: four pairs, the same screen text (`docs/chat/status.md` 11c) | `e2e_nd100` (`must`, `object_only`); the runs: `tools/oracle/chat100-run` |
| Host gate | 2026-10-12, own build, Debug with sanitizers: 140 of 140 programs natively, 58.5, 66 and 71.5 seconds in three runs (the 512 seconds of H5 were not seen again; cause not found) | `e2e_host` |
| Chat sources, ND-500 / host | ND-500: server and 8 others the real object, client 16 stated places (`docs/chat/status.md` sections 9 and 10, 2026-10-12, not measured today). Host (2026-10-12): server and client linked and run together; the client's console stream equals the real ND-500 client's token for token (1410 and 1408 tokens) but for two named cursor positions (H7) | `e2e_chat_host` 11 checks, 10 seconds |

## Decisions waiting for the owner

- **Q1 - The masks of the chat programs.** The real compiler leaves out a cut that ours writes (`W1 AND 377B` behind the
  out-value of the BYTE routine `MON1`, `W2 AND 377B` in front of two CASE jumps, one in front of `CALL MON2`: six
  instructions in `CHAT`, one each in `CHATMON`, `CHATUI`, `TESTUI`). (a) Follow the manual: four corpus programs stay
  written differences, the client domain is not the real file. (b) Follow the real bytes: all match, ours copies a fault
  of the real compiler there. `BUGS.md` C8; `docs/be-nd500/byte-differences.md` 13.5, 14.6. Blocks: phase 2 todo 9,
  phase 6 todo 9.
- **Q2 - The limit of a FOR (C15, probe `be/FR06`).** Both real compilers read a data-element limit at every round
  (prints 1 1 1 4); the manual works it out once (3 5 4 4); ours prints 1 5 4 4. (a) Keep the real code for the plain
  case. (b) Copy the limit as the manual says: takes the real bytes from most loops, the chat server among them. Blocks:
  `FR06` and every loop with a call in its body.
- **Q3 - Packed ranges the real compiler lays out too narrow (A19).** (-1:1) gets 1 bit and reads back -1 after storing
  1. (a) The real width: the real record layout, values read back wrong. (b) The width the values need: values right,
  not the real layout. Today every such record is refused. `BUGS.md` A19; `docs/measurements/packed-2026-10-13.md` 9.
  Blocks: `PKR02`; the sign-bit rule on the ND-100 (A21).
- **Q4 - `INTEGER1 ARRAY PACKED` on the ND-100 (A20).** PLANC-100 F reads an element without its sign (254 for -2). (a)
  Copy it. (b) Follow the manual: needs a sign-widening instruction, none measured. Refused today.
- **Q5 - The two segment numbers `ndlink` writes by default (N14).** 2 and 3 as under nd500x (golden domains stay) or 0
  and 1 as on real SINTRAN (golden domains made again). Blocks: phase 3 todo 1.
- **Q6 - REF, DRF, LRF with a numeric field of 1 to 3 bytes (N19).** Follow the manual (as now) or ND Linker B01, which
  does not add the number. `tests/ndlink/order/N4B.NRF`.
- **Q7 - The fixed `nd100-as`.** Review, commit, install (`docs/be-nd100/nd100-as-changes.md`). Until then the ND-100
  back end keeps the underscore rule, the start-address stab and two words as data (D5, D6). Blocks: phase 4 todo 5.
- **Q8 - The word of `banc`.** Its table entry equals `band`; the manual says 177000B. Not changed.
- **Q9 - The ND-500 side after a boot of `ND-PLANC.IMG`.** User SYSTEM must give `START-SWAPPER` first. Leave it manual,
  add a start-up job, or change the access bits of `CONTROL-STORE:DATA` and `SWAP-FILE:DATA` (`docs/image/contents.md`
  6).
- **Q10 - `PLANC-100-B-I01:PROG`** does not start. Keep it on the image or not.
- **Q11 - The domains on the image** sit on SYSTEM as on the base pack. Move them to `DOMAIN-USER` or not.
- **Q12 - Inline assembly (`$*`) on the host.** Refuse for good, or carry out ND-500 instructions in a small interpreter
  over the runtime's memory (`docs/measurements/commands-2026-10-12.md`, last section; A1).
- **Q13 - `docs/frontend-design.md` promises a full-fidelity tree and `planc_root`.** Neither exists. Change the page or
  build them (`docs/algorithms.md` 15 item 8).
- **Q14 - `docs/ir.md` section 10:** the host value of `$TARGET-MACHINE` and the option name for checked arithmetic.
- **Q15 - The choices `ndlink` made on its own** (`docs/ndlink/measurements.md` 1): own NRF reader instead of `libnrf`,
  VERSION and REVISION as B and 1, LINKLOCK 0, the sparse domain layout. Confirm or change.
- **Q16 - Which Norsk Data files may stay in this repository.** `nd500/planc-500-g00.dom` (1 MB, the real compiler), its
  disassembly, and the real objects, listings and domains under `tests/` are committed. It is not verified whether the
  repository is public. Blocks: phase 10 todo 3.
- **Q17 - ANSWERED by the owner, 2026-10-13: grow the present AST** with trivia, ranges, error nodes and use lists (one
  tree, one parser; `docs/tools/editor-plan.md` 3). Phase 1 todos 16 and 17 may start as cards. Q13 is still open.
- **Q-NPL - ANSWERED by the owner, 2026-10-13:** the NPL compiler lives in THIS repository (own `src/npl`, sharing only the
  oracle harness, the `nd100x` lane and the BRF tools) and writes MAC text first (our text equals the real NPL
  compiler's). The owner has a C version of the MAC assembler (`mac-c`, in the TSS repository); look at it, read-only.
- **Q1 and Q2 - ANSWERED by the owner, 2026-10-13, by a NEW RULE: always copy the real compiler** and document
  the difference with the manual, only when 100 percent sure, with new unit tests for both sides (a unit case for ours,
  the probe with real object and printed output for the oracle). Analyses: `docs/analysis-q1-masks.md`,
  `docs/analysis-q2-for-limit.md`. So: Q1 = no mask where the real compiler writes none (card Q1B running); Q2 =
  option A (the real rule: a plain variable limit read every round, anything else once; C18 fixed) as card Q2A. The
  older written differences (BE08, RM07, PT01, PL01, NW01, CS08, CS09, FL04, BE40, BE06, TS05, PKU08, PKR05, GEN22,
  FR04, FR06, ND-100 D12, D25, D26) are to be reviewed against the new rule, one card each (skill file).
- **Q18 - How PLANC debugging reaches the machines** (`docs/tools/editor-plan.md` 5.2). Host: gdb or lldb on the generated
  C with `#line` (cheap). ND-500 and ND-100: the owner's idea is the emulator with the monitor layer (`nd500x
  --monitor`, later `nd100x` with ndmonlib). Choose whether VS Code talks to the emulator's own DAP server directly
  (needs a debug map from our back ends, read by the emulator side) or to an adapter of ours in front of it. Blocks:
  phase 1 todos 21 and 22.
- **Q19 - Host handlers for monitor calls ndmonlib has only a stub for** (`runtime/planc_monx.c`: 36B, 66B, 214B, 267B,
  307B). The decision of 2026-10-12 says ndmonlib is the one implementation and the host runtime has no code of its own
  for any call. The chat cannot run on the host without these five. (a) Keep the handlers as an optional object until
  ndmonlib has the calls, then delete them (what is done now). (b) Wait: the chat runs on the host when ndmonlib's owner
  has the five calls (`docs/host/ndmonlib-review.md` N10, N11). Blocks: phase 6 todo 6.
- **Q21 - ANSWERED by the owner, 2026-10-14: the host prints 300 too** (what the real ND-500 program prints), after the
  root cause was shown: it is in the real compiler's object, not in the emulator - for `u1 =: w` PLANC-500 G wrote
  `W1 =: w` with W1 still holding 300 (probe `BE08` lines 9 and 10: `W1 := w; BY1 =: u1; W1 =: w`), so a real ND-500
  prints 300 too. To do: the C back end gets the behaviour for the six shapes (BE08, RM07, PT01, PL01, FL04, CS08), one
  card each, and they go onto the host run list. The text below is the question as it was asked.
- **Q21 (as asked) - Must a host program print what the real ND-500 program prints where that comes from the real compiler's
  register memory?** Example `be/BE08`: `300 =: w; w =: u1; u1 =: w` with `u1` an `INTEGER RANGE (0:255)`. The real
  ND-500 program and ours for the ND-500 print 300 (card R1). Ours for the host prints 44, the manual's value: the C back
  end has no register memory and cannot know "the register still holds `u1`". (a) Leave the host on the manual's value in
  these shapes and keep them out of `e2e_host` by name. (b) Give the C back end the same register memory, so that the
  host prints 300: much work, and every rule of `regs.inc` then lives twice. Where the real value shows inside ONE
  expression (card R2, `PKU08`) the host already copies it. Blocks: phase 2 todo 9.
- **Q20 - Who starts the message system on the host.** `ndxmsgd` is started by hand, once, before the chat programs (as
  START-XMSG is on SINTRAN); without it the programs get 16933 and say so. (a) Keep that. (b) The first program that
  needs XMSG starts `ndxmsgd` itself and it ends when the last program has gone (needs a way to start a process on
  Windows and on POSIX, and a lock so that two programs do not start two). `docs/host/ndlibxmsg.md`.

## Phases

Status words: not started / in progress / blocked on Qn / waiting for a machine. A todo names its owner kind in
brackets.

### 1. Front end, linter, language server, VS Code

Purpose: one front end that gives the real compiler's messages and positions, used by compiler, `planc-lint` and
`planc-lsp`. Status: in progress, no worker on it. Exit gate: "message texts" 536 of 536 (every open probe gone or named
by a real BUGS entry); the language server and the extension run in an editor.

1. [front end] B1: what the real compiler drops after a malformed token (11 probes of `TEXT-OPEN`). Read the scanner and
   the error routine in `nd500/planc-500-g00.asm`; more probes alone did not settle it.
2. [front end] B2: the follow-on messages of a statement that already has an error (28 probes). One probe and one rule
   per case, in the order of the list in `BUGS.md` B2. The error recovery of the parser for the editor belongs here: the
   linter and the language server want more messages than the compiler gives.
3. [front end] B5: the second `OUT OF RANGE` warning for a set type of more than 256 members (also C13 e) and for a CASE
   selector that is an operation on a range.
4. [front end] B4, the open part: a set constant first in an inner block for PLANC-100, and whether the real compiler
   takes a declaration at the start of an inner block (probe on both compilers).
5. [front end] Programs the real compiler refuses and ours takes: B7 (a routine behind a statement) and B8 (17 mistakes
   the old linter saw the real compiler reject). Probe each on PLANC-500 G, give the same message, move the rule from
   the lint list into the front end.
6. [front end] B6: `$DATE`. Build it (the real compiler gives a text with a four-digit year) and a way to fix the date,
   or the byte comparison cannot hold a program that uses it.
7. [front end] The special cases built by likeness (A14, eight places in `BUGS.md`), A6 (other predeclared names after a
   new declaration), A3 (a set whose range starts at 1: `NOT`, `ABS`, set operators, set constants not measured). One
   probe per case, then built or refused by name.
8. [front end] The lexer leftovers (the list at the end of `docs/measurements/lexer-2026-10-11.md`: `%%` outside a
   string, `$` and blank, `$` and an unknown word, control characters, `#` at a line end, reserved words over 10
   characters) and the checks nobody ran: `docs/ir.md` section 10 (the descriptor layout of a two-dimensional array
   parameter, the `REFERENCE` modifier, the order of `FOR x IN set`). REAL numbers (B3): phase 5 todo 4.
9. [back ends] A1: the inline assembler. The real compilers translate a `$*` line (probes `ASM1`, `ASM3`, `CH11`); ours
   fails the compile by name. What each back end needs: last section of `docs/measurements/commands-2026-10-12.md`. Give
   the real messages `OPERATION   NOT RECOGNIZED` (PLANC-500 G, `ASM4`) and `ILL. REFERENCE(S)` (PLANC-100 F, `CH17`).
   The host part waits for Q12.
10. [front end, tools] The include-name mapping. Today `(user)` is dropped and the name is looked up in the directory of
    the file and in `-I` folders (`docs/tools/lint-rules.md`); the real compilers look in the named user's directory,
    then SYSTEM. Decide the mapping and test it on the 12 chat sources.
11. [tools] `planc-lint`: the rules of the old `planc-lint.py` not reproduced - 6 that need the uses of a name
    (`docs/tools/needed-from-front-end.md` section 3, last three rows), 10 about one project; and algorithms 15 item 9
    (rules that guess from tokens).
12. [tools] `planc-lsp`: run it in VS Code and one more editor (never done: the server was run once from a script); find
    all references, rename, completion, tokens that tell a routine from a type (`docs/tools/lsp-notes.md` sections 2 and
    4); keep the last result per document version (algorithms 15 item 10). Compile the Windows branch of `main.c`
    (`_setmode`).
13. [tools] The extension in `vscode/`: tested in an editor, the settings, the `.vsix`, install steps.
14. [tools] The WebAssembly build of the front end for the editor (emsdk exists on the WSL side): not started.
15. [front end] The language rule tables in `docs/spec/` hold 197 "doubtful point" rows (`D-`) and the `X-` rows: probe
    each on the real compiler, settle it in the table, keep the probe.

The editor todos 16 to 23 follow `docs/tools/editor-plan.md` (the plan, the VS Code feature table, the order and the
exit gate of each step). They replace todos 12 and 13 in part; do 12 and 13 first as step 1.

16. [front end] A better syntax tree, step one: trivia (comments and blanks) on tokens, start and end offsets on every
    node, error nodes that hold the swallowed tokens, and a round trip test (the tree written back is the source) over
    every source file in the repository. The compiler's output must not change: the unit suite, message texts and the
    byte tests are the proof. Waits for Q17.
17. [front end] The tree, steps two and three: parser recovery for the editor behind an option the compiler does not set,
    the use list of every declaration, and a public read-only API (`planc_root`, node kind, children, range, text).
    A set of broken files must give a tree and no crash under the sanitizers. Waits for Q17.
18. [tools] Features that need no new tree: folding, snippets, tasks for host, ND-500 and ND-100 with a problem matcher,
    document links for include files, the settings (target, include folders, tool paths, chained errors, lint rules).
19. [tools] Features that need the tree: find references, rename, completion, signature help, selection range,
    formatting, quick fixes, inlay hints. One unit test per feature that sends the LSP messages.
20. [tools] User documentation for the extension in `docs/plugin/` and its README: install, writing, reading, errors,
    build, run and debug, settings, troubleshooting, and a feature table per target that a test keeps in step with the
    server's capability list. Screenshots are taken by a person, not by me.
21. [back ends, tools] Host debugging: `#line` lines in the generated C, a launch configuration for gdb or lldb, a test
    that stops on a PLANC line without the editor. Waits for Q18 only for the later targets.
22. [back ends, tools] A debug map from the ND-500 back end (line to address, locals, globals, types) and the path that
    lets VS Code stop on a source line under `nd500x --monitor`. Then the ND-100 the same way, after nd100x has ndmonlib
    (phase 9). Waits for Q18. Do not start before the object matches the real one for the program in question.
23. [tools] The WebAssembly build for VS Code for the Web (todo 14), after todo 16.

### 2. ND-500 back end: same bytes

Purpose: the object and the `:DOM` of every program are the real ones. Status: in progress (fifteen rounds done, the next
worker starts round sixteen). Exit gate: `bytes_nd500` 258 of 258 match or the open ones are written differences held to
exact places and named in `BUGS.md` (237 match, 21 are written differences, round fifteen); `domains_nd500` the same. The
fence of the old code paths is gone (round fifteen: a statement or an expression the register memory does not write stops
the compile by name).

1. [back end] Read the real routine that writes the entry of a local subroutine (a handler, the body of a FOR over a list)
   in `nd500/planc-500-g00.asm` and say in `regs.inc` (`val_sub`) which of the three tables it clears and why: round fifteen
   MOVED the old code's behaviour into the register memory and pinned it with the listings of `FL01` to `FL03`, `BE16`,
   `HST02`; the addresses in the comment are those of earlier rounds and were not read again.
2. [back end] Measure, then build or refuse by a probe: a component of some bits in `MONITOR_CALL`; an array passed to a
   STANDARD routine (the REAL program traps with `No data capability`, round fourteen: find out whether any array can be
   passed there).
3. [back end] Packed uses still refused (A2, A18): `++`, `--`, `:=:`, a WRITE or READ WRITE parameter and a FOR variable are
   built (round fifteen) for a component of a record of the module only - left, each stops the compile by name: the same in
   a local record, behind a pointer, in an element of an array of records; a FOR variable
   with a sign, an enumeration or `REVERSE`; `++` on a one-bit component. A row of bits inside a record and with two
   dimensions (`PKU10`, `PKU11`: measured, not built); a data-element declared `= other` over a row of bits (`PKA01`; no
   entry of its own yet, the lowering gives it no bounds); a row of bits declared in a routine (not measured); an
   equivalence of some bits (not measured).
4. [back end] The addresses `addr_known` does not name stop the compile by name; no probe reaches them. Probe the forms that
   would (an address of a component of a record inside a record that is a local) or leave them named.
5. [back end] Measure, then build or refuse: the four "not verified" items of `docs/be-nd500/byte-differences.md` 16.6;
   a jump over more than 32767 bytes (C7); the index of a two-dimensional array with one constant index (C11); the
   limits of the back end that stop the compile (`abort()` in `src/be-nd500/packed.inc`, text not given back, C14).
6. [back end, owner decision] The four corpus programs held to places (`CHAT`, `CHATMON`, `CHATUI`, `TESTUI`): after Q1
   either remove the masks or keep the written differences. The loops of Q2 likewise.
7. [sibling repository, assembler] `nd500-as`: C3 (crash on a name that starts with L in an expression), C5 (odd
    lengths rounded to even), C6 (names that start with L dropped without `-L`), the `:b` distance crash (C7), C16 (a BY
    instruction takes no halfword literal; located in `optable.c`: `max_size()` gives a constant the ceiling of the
    instruction's data type, `BUGS.md` C16). Ours works round all five; the fix belongs in pcc-nd500.

8. [back end] The old written differences, one card each under the owner's rule "copy the real compiler" (probe the edges
   on the real compiler first, then copy, then write the difference with the manual): ALL DONE - `BE08`, `CS09` (card
   R1), `PKU08`, `PKU01` (R2), `FR04` (R3), `CS08` (R4), `RM07` (R5), `PT01`, `GEN22`, `PL01` (R6), `FL04` (R7), `PKR05`
   (R8); sections 26 to 33 of `docs/be-nd500/byte-differences.md`. What `tests/bytes/OPEN` still holds: `BE22` only,
   one place of the assembler (C16, todo 7). Found on the way, built the same day: C19 (`++` on a plain data-element
   whose value is used, section 34) and C20 (R stored into a frame word behind two pointers, section 35).
10. [back end, front end] THE TUTORIAL PROGRAMS OURS REFUSES: 1 program left, `ch16/T1601` (REAL, B3), held by the
   gate `tutorial_nd500` through `tests/tutorial/OPEN` (130 of 131 pass, 2026-10-14). Parts still refused by name
   from the cards of 2026-10-14: INPUT on the host (T1), INPUT into a parameter or a component, a row of BYTES as a
   parameter (T15), FOR over a set IN REVERSE (T9), every inline assembly form but Wn/Hn/BYn with := =: + - (A1),
   `$DATE` on the ND-100 (B6).
   The gate has found WRONG CODE three times where ours compiled without a message (`BUGS.md` T16 and section 36 of
   `docs/be-nd500/byte-differences.md`: NEW under a handler, `++` on a pointer, FOR with a pointer over an array).
   So a construct no probe and no tutorial program uses is not known to be right: phase 8 todo 1 (b), the same
   gate for the host, and more programs, are worth more than more unit cases.
9. [back end, host] The host side of the copied differences waits for Q21.

### 3. ndlink

Purpose: the real linker's `:DOM` byte for byte, from the real and from our objects. Status: in progress, no worker on
it; the ND-500 side is complete for every file at hand. Exit gate: `ndlink_oracle`, `ndlink_chat`, `domains_nd500` green
and every open N entry measured or named.

1. [linker, owner decision] N14 after Q5: set the default; if it is 0 and 1, make the golden domains again on real
   SINTRAN (`tests/ndlink/sintran/LIST` says how). Also: the size of the linker's table segment (error 452H is not
   reproduced) and a second domain opened in one run (is the table cleared?).
2. [linker, owner decision] N19 after Q6.
3. [linker] N8: a module without END in a file that has no fast load vector; a last group that is REP or MIS.
4. [linker] Measure with hand-made files on the real linker, each its own probe: N1 (MIS arithmetic), N2 (REP with count
   0), N5, N6, N7, N10, N11, N12. No real object holds any of them, so a count cannot tell.
5. [linker] N18 and A11, what is left: a plain outside name (`REF_ANY`), an object without the order marks, module
   boundaries inside one object (names that start with byte 1EH), an exported stack array, a later `APPEND-DOMAIN`
   session on a domain with undefined names, a printed name of 19 letters or more.
6. [linker] Written never: common blocks (N3), debug information (N9), routine vectors, SAVE-ENTRIES, DELETE-ENTRIES,
   segments linked to, `SET-TRAP-CONDITION`, the compressed layout, N16 and N17 (object kinds our compiler does not
   write). Build in the order a real program needs them.
7. [linker, documents] Not built: the `a.out .o` to NRF converter (`--emit-nrf`, so the real linker can link our
   objects: the second oracle), the format-neutral link model of design section 2, and the newcomer page "how a link
   happens" (`docs/ndlink-design.md` 2, 6, 8). Build them or change the page. The converter is planned in this repository,
   not in `nd500-as` (my evaluation of 2026-10-13, NOT decided by the owner; reason in the skill file). It must write the
   order and the REF/DRF kinds that the compiler's marks carry (`docs/ndlink/aout-object-order.md`).
8. [linker] Build `ndlink` and its tests on Windows (MinGW) and macOS: never done.
9. [linker] The ND-100: a.out16 and BRF readers, an a.out16 to BRF converter in this repository (not in `nd100-as`),
   a `:PROG` and BPUN writer (second milestone; the real BRF-LINKER makes the file today). After phase 4 exits.

### 4. ND-100 back end

Purpose: same bytes for the ND-100 and the chat client and server. Status: **in progress**. Round thirteen (2026-10-12): a routine inside
a routine (19 probes the real object; the waiting words of an inner routine move everything declared
behind it, `routine-patterns.md` section 10), INISTACK in a routine, the call of a routine through a
pointer without an out-value, ASSERT and `ON ASSERTFALSE`, RETURN in a handler, `IND(p).component` and
the component of what a pointer component points at (D16 closed, a parser change measured on both real
compilers), the layout of sets, pointers to arrays and REAL arrays, and the message
`INVALID ARRAY FOR INISTACK INVOCATION`; STANDARD routines and `ON OVERFLOW` are measured and not built.
Round twelve (2026-10-12): the
edges of the round-eleven rules are measured with 189 probes in scans of one number (D43, `byte-rules.md` section 7; the reach
of a written word is 127 words, a jump that uses an older word still puts a word on the list, a BYTES element on the left of a
relation, `element OP call` for every operator); the jump to the next label is gone from the front end (D7 closed); a routine
behind the main program, an enumeration CASE without ELSE and with a data-element of the module as selector, an INTEGER4 as an
INTEGER WRITE parameter and the constant 0 beside INTEGER2 are measured and built or closed (D2 in part, D41, D4, D30); a
routine inside a routine is measured and not built. Round eleven (2026-10-12):
`CHAT` is the real object (D42 closed: five rules of the lists and the register memory, `byte-rules.md` section 6), loaded
with the real BRF-LINKER from our objects it is the real `CHAT:PROG`, `CHATCTST` is loaded with it too, and server and
client run on real SINTRAN from our files and the real ones (`docs/chat/status.md` 11c); D39 and D40 closed. Round ten (2026-10-12):
arrays and BYTES declared in a routine or in the main program are built (D13 closed; one frame word each, the elements
behind the waiting words, and the ORDER of the elements is a hash of the name: `data-patterns.md` 2.15), CASE is one
jump through a table (D41, `case-patterns.md`), `a + v` with v in X is `RADD SX DA`, `x - k` with the named constant k
in T is `RSUB ST DA`; the points of D38 were measured and are the real object (a call exactly 127 and 128 words from its
word in both counts, named constants at an index, as a start value and as a monitor call operand, 32-bit AND with the
constant on the left). `CHATCTST` is the real object.
Round nine (2026-10-13) made the chat server, the monitor program, the test program, the user interface and the key
probe the real object and program file (`CHATSV` also the whole `:PROG`, md5 041d50be...). Exit gate: `e2e_nd100` with
every chat source on a list as the real object and the `:PROG` of client and server equal to the real ones - reached for
the eleven sources that are not a fragment. Todos in the order to take them; detail in `BUGS.md` D1 to D43 and
`docs/be-nd100/`.

1. [back end, machine] Run the chat on the ND-100 beyond one client: two clients, a client that leaves, the server started
   without a terminal. Needs a second terminal on the nd100x lane (`tools/oracle/chat100-run`).
2. [back end, front end] What is measured and not built: D2 (STANDARD routines, probes `NS1` to `NS3`,
   `routine-patterns.md` section 13; a pointer call through a local or a parameter; the refusals of an inner
   routine), D13 (arrays of 32-bit elements and records in a routine; NB4 and NB5 are built, round fourteen),
   D41 (a selector that is worked out, and the refusals of its entry), D15 (arrays of records, arrays and
   BYTES inside a record: probe `DR4`, the code is in `record-patterns.md` 3.1 to 3.3), D17, D18 and D19
   (front end), D20 (NOT, shifts, ABS, `**` on 32-bit values; a 32-bit FOR variable; a WRITE parameter that
   is an element: probe `LS`), D31 (`ON OVERFLOW`: the test behind each operator is measured,
   `handler-patterns.md` 1.8), D32 (a value that waits inside a handler; kept as it is), D33 (probe `WO3`),
   D34, D35, D38 (what is left: the 127/128-word distance of the address of a data-element with comparisons
   with 0 in between; probes `EH00` to `EH29` match but the scan was not shown to cross the edge).
3. [back end, owner decision] Packing: A21 leftovers (a row of bits in a routine, a bit as an AND/OR operand, an element
   stored with an index through X, and the unmeasured list), A20 (Q4), A19 (Q3; the sign-bit rule can be switched on for
   the ND-100 layout, measured in `PKN4`).
4. [back end] D9 (one list corner: a word left out of a list that the next instruction measures 127 back),
   D3 (the eight zero words: read `5INIT` from the loaded program, not from the dump of the library, see D3).
   D29 is measured and closed. The layout row of the table is measured for sets, pointers to arrays and REAL
   arrays (probes `LY1` to `LY5`); an array of array pointers is not.
5. [assembler, owner decision] After Q7: drop the underscore rule, the start-address stab and the two data words (D5,
   D6; `design.md` 9).
6. [back end] Two-bank code; `$*` (todo 9 of phase 1); PLANC-100 I01 as a second sample (it is on the image).
7. [kept as they are] `D12`, `D25`, `D26`: written differences open for good (probes `RC03`, `KGJ`, `ELA`); D32 the
    same if it is ever built. Nothing to do.

### 5. Host back end, `libplanc` and ndmonlib

Purpose: the same program runs natively (Linux, Windows, macOS) with the same output as on the ND-500, monitor calls
through ndmonlib. Status: in progress; the chat server and client run on the host (2026-10-12, `docs/host/chat-on-host.md`). Exit gate: `e2e_host` green in a few
minutes; the corpus programs and the tutorial run natively.

1. [runtime] H5: the gate took 512 seconds once and 58 to 72 seconds in three runs of 2026-10-12 (build directory on the
   Linux disk). Find what made the 512 (link time on a Windows disk seen from WSL, or the library).
2. [runtime, ndmonlib] H1: seven monitor calls are refused (22B, 24B, 122B, 162B, 214B, 313B, 327B). Settle each on real
   SINTRAN: which side is wrong, the ndmonlib handler or `#MON_P` (`docs/host/ndmonlib-review.md` 6). Then A15: a test
   that makes each of the seven. 214B has a host handler in programs that link `planc_monx.o` (Q19).
3. [runtime] A10 (`OUTPUT` to a device other than 1 stops), A9 (text layout against the real number reader), H2 (`#FATA`
   prints `(HOST)` for the address; two bytes before the text not worked out).
4. [runtime, a machine] B3: REAL. Compile `LEX46` and `GEN01` with the real compiler on real SINTRAN (the image exists)
   and compare the object with the one made under nd500x. If they differ the fault is nd500x's and goes to its list.
   Then build REAL for the host and the `F`, `E`, `D` formats.
5. [ndmonlib] The items for its owner (`docs/host/ndmonlib-review.md` 8): N1 clock callback, N2 one start function, N3
   terminal state, N4 scratch files, N5 environment names, N6 "C11 and POSIX", N7 the seven calls, N8 D5 to D15, N9 a
   result code for "made, not carried out", N10 what the chat needs (512B and 513B first, then 36B, 66B, 267B, 307B -
   host handlers exist, Q19 - 104B and the in-progress ones), N11 1B with no-wait on.
6. [ndmonlib] Find out whether nd100x has a working ND-100 binding and whether the call context can carry parameters in
   registers and a skip return; if not, write the change as an issue (the old plan step 2).
7. [runtime] List the monitor calls the corpus and the tutorial programs use, most used first; fill the missing handlers
   in that order, each checked against real SINTRAN (step 6 of the old plan).
8. [runtime, a machine] Windows and macOS. Done 2026-10-12 (`docs/host/windows-macos.md`): the host targets build with
   w64devkit and the six host unit programs pass. `build.bat` release and debug build the whole tree (H10, H11 fixed 2026-10-12); `e2e_host` passes on
   Windows. Open: H13 (`lsp.include_files_are_found` on Windows); a console on Windows; macOS (no machine);
   an ARM host; a big-endian host.
9. [runtime, design] RT programs on a host: the chat server now runs as an ordinary process beside `ndxmsgd` (Q20, `docs/host/ndlibxmsg.md`); a
   daemon (Linux) or a service (Windows), and what ndmonlib needs for RT descriptions, segments, reservations (30B, 100B ...),
   is still not designed.
11. [runtime, owner decision] Q12 and Q14 (the host `$TARGET-MACHINE` value).
12. [front end, runtime, a machine] Checked arithmetic is an opt-in mode of the intermediate form (default
    PLANC-500 programs have no traps; integers wrap, `/0` saturates). Measure how the real compiler emits
    it when traps are on (`SET-TRAP-CONDITION` through the real linker on real SINTRAN), then build it; the
    host must emit `OVERFLOW` as a check because ARM does not trap (`docs/measurements/nd500-traps-2026-10-11.md`).

### 6. The chat client and server on three machines

Status: host - both run (2026-10-12): the client's console stream equals the real ND-500 client's but for two cursor positions, H7 (`docs/host/chat-on-host.md`; the script of 5.5 only); emulated ND-5000 - both run on real SINTRAN under nd100x, stop at monitor call 513B under
nd500x; real ND-5000 - waiting for a machine. Mixed pair on one emulated machine (ND-500 client, ND-100 server, through
XMSG): measured 2026-10-12, all four pairs of real and ours show the same screen text as the control (real client with real
server; 30 lines as a set each) - the ND-100 server files are the same bytes, so only the client differs
(`docs/chat/status.md` section 12, `tools/oracle/chat100-run/mixed-run.sh`). Exit gate: both programs, compiled by ours, run without fault on each
machine, and a script drives a session on each. Detail: `docs/chat/status.md` section 10.

1. [SINTRAN set-up] On real SINTRAN with the emulated ND-5000: type the rest of the client's commands (`/join`,
   `/leave`, `/tell`, `/map`, `/w`, `/close`, a bare `/topic`, ctrl-W, function keys, paging back, a long line, a second
   window, the configuration file, a refused name), two clients on one server, a client as another user, a second
   machine and the trunk port, terminal types other than 6, runs past a clock hour. Any fault goes to the compiler with
   its source line. Record the monitor calls and their order.
2. [SINTRAN set-up] Find how the server runs without a terminal on the ND-500, and whether an ND-100 RT program can run
   as a background or RT program on the ND-5000. From the manuals and the real system.
3. [ndmonlib, nd500x] XMSG for an ND-500 program under nd500x: monitor calls 513B and 512B. Nothing of either program
   runs before it.
4. [ndmonlib] The stubs the client refers to (36B, 66B, 267B, 307B; 267B for the server) and what VTM refers to (104B,
   144B, 263B, 511B, 71B, 72B, 214B).
5. [nd500x, ndmonlib] Then see whether VTM finds its terminal table (`DDBTABLES-E`) and draws under nd500x.
6. [runtime] Host: the rest of the client's commands, two clients, a tty (raw mode, the keys of VTM), a long run, a second
   machine (`docs/host/chat-on-host.md` 5); H7 (the stray cursor position) and H9 (the guessed rules of `ndlibxmsg`);
   Q19 and Q20.
7. [back end] ND-100: phase 4 todos 1 and 2. The ND-100 loads and runs client and server only after those.
8. [a machine] A real ND-5000: nothing done.
9. [owner decision] The six masks of the client: Q1. Then the client's whole domain is the real file (`domains_nd500`).
10. [linker, SINTRAN set-up] Link one program each with the XMSG, the screen and the two-bank libraries on the image
    (phase 7 todo 2).

### 7. The ND-PLANC image and the oracle harness

Purpose: one pack and one set of commands that reproduce every measurement. Status: in progress. Exit gate: one command
runs every gate, from a clean machine after one documented set-up.

1. [SINTRAN set-up, owner decision] Q9, Q10, Q11 (`docs/image/contents.md` section 6).
2. [SINTRAN set-up] Link one program each with the XMSG, the screen and the two-bank libraries on the image; today those
   libraries are checked by sum only.
3. [harness] Use the image as the pack for both oracle scripts in place of two packs.
4. [harness] One command that runs every gate and says NOT RUN by name when a variable is missing. Needed by each:
   `e2e_nd500`: `NDLINK_PLANC_LIB`, `NDLINK_MON_LIB`, `ND500X`, `SINTRAN_ROOT`; `ndlink_oracle`: the first two;
   `ndlink_chat`: those and `NDLINK_XMP_LIB`, `NDLINK_SCREEN_LIB`, `NDLINK_VTM_LIB`; `e2e_nd100`: `ND100X`,
   `ND100_IMAGE`, `nd100-as`, `ndtool`; `bytes_nd500`, `domains_nd500`, `e2e_host`, unit tests: none.
5. [harness] The speed of the ND-100 gate (2.2 seconds an object, 8 to 10 minutes; `E2E100_LOAD_ALL` boots more than
   once) and the host gate (phase 5 todo 1).
### 8. Tutorial and documentation

Purpose: a graded PLANC tutorial and documents that match the code. Status: tutorial written (16 chapters, 174 programs,
each compiled by the real compiler); checking against ours not started.

1. [tutorial] The gate `tutorial_nd500` (2026-10-13) runs every tutorial program that has a real output through ours
   for the ND-500 and compares what it prints: 130 of 131 the same (2026-10-14), 1 open (`ch16/T1601`, B3). What is
   left: (a) the 43 programs WITHOUT a real output are not compared by a gate - compare our messages with their `.diag`
   files (the three of T14 now give the real messages; the rest not checked); (b) the same gate for the host back end;
   (c) the open program: phase 2 todo 10.
2. [tutorial] The thin parts (`docs/tutorial/index.md`, "To come"): REAL (B3), files and monitor calls on real SINTRAN,
   inline assembly, what differs on the ND-100, and what is not covered at all (routine families and `ALIAS`, `INLINE`,
   `STANDARD`, `SPECIAL`, `REFERENCE`, nested modules, `BITS`, equivalence, `REAL PRECISION`, files, listing and library
   commands).
3. [tutorial] `docs/tutorial/new-findings.md`: every compiler fault found there is a BUGS entry or closed; the findings
   about the real compiler stay as they are.
4. [documents] Publish the tutorial and the compiler pages as the project's site on GitHub Pages
   (`retrocorelabs.github.io/<repo>/`; the `github-pages-docs` skill).
5. [documents] `docs/algorithms.md` 15, what is still worth doing: 1 scan on demand, 2 hash table for names, 3 one
   constant evaluator, 7 a dump of the tree and the intermediate form, 9 and 10 (phase 1), 8 (Q13). Items 4, 5, 6 and 11
   are done. Refresh its numbers.
6. [documents] `docs/how-it-builds.md` still draws the ND-100 back end as not built; redraw all paths as they are today.
   Keep documents generated from templates (`tools/oracle/doc-templates`, `gendoc100.py`) in step with the listings: run
   the generator after every probe round; add a check that fails when they differ.
7. [documents] Comment texts of `docs/comment-audit-2026-10-12.md` section 7 that are not in the code (checked today: 16
   of 47 present, 7 partly, 24 missing). Partly: P1 P2 P10 P18 P19 P20 F5. Missing: P4 P5 P6 P13 P14 P15 P16 P17 P26 P27
   P28 P29 P30 F2 F6 F7 F8 F9 F10 F12 F13 F14 F15 F16 (F15 is out of date: ERRETURN is built, write the new text). Then
   section 8 of the audit: places where ours does something else than the real compiler with no entry, limits with a
   number nobody chose, tests that are missing, documents that disagree.

### 9. Later

Status: not started; each waits for the phases it names.

1. [nd100x] nd100x with ndmonlib and a `--monitor` mode, after PLANC is validated on the ND-500 and the host.
2. [back end] IR to LLVM IR text for the host, as an exporter. A 68000 target: the intermediate form stays able to carry
   it; no PLANC-MC compiler is on disk to compare with, so nothing is built.
4. [linker] A `:PROG` and BPUN writer of our own (phase 3 todo 9).

### 10. Repository hygiene

Purpose: nothing needed to repeat a measurement exists only on one machine. Status: not started.

Committed: sources, probes with their real outputs, the real objects, listings and packed domains (`tests/bytes/golden`,
`tests/nd100-golden`, `tests/ndlink/*`), `tests/corpus`, `tools/`, and `nd500/planc-500-g00.dom` with its disassembly.
Only in the WSL home: `ND500USERS` (the owner's SINTRAN root, never written), `npc-oracle-root` (a private copy with the
libraries), `npc-vtm-search` (holds `INTERF.NRF`), `npc-nd100-oracle`, `npc-chat` (253 MB: objects, domains, private
root, run logs, scripts of the chat measurement), `npc-linkinfo` (195 MB), `npc-n14`, `npc-n18`, `npc-ndl-r4`, a dozen
round and work folders, `nd-planc-image` (made by `tools/image`); inside the checkout `oracle-out` (2.4 GB, ignored,
made by the harness).

1. [harness] A script that makes the private SINTRAN root from named sources (the libraries and where each comes from:
   `docs/be-nd500/vtm-library-search.md`) so a new machine needs one command, not a story.
2. [harness] Move the scripts of the chat measurement (`npc-chat/scripts`, `sin/*.sh`, `tn.py`, `decode.py`) into
   `tools/`; the data stays outside and is made again by them.
3. [owner decision] Q16: which Norsk Data files stay committed; then remove or keep.
4. [documents] The one-time set-up of a new machine: the skill file names pieces; write one page and point to it from
   `README.md`.
5. [harness] Delete the round folders that nothing refers to, after todo 1 and 2.

## Rules for this repository

- No machine-specific paths in any file here. Sibling repositories are named, not located.
- A test that fails names a real defect or goes into BUGS.md. No tolerated-failure counts.
- COPY THE REAL COMPILER (owner, 2026-10-13; this replaced "the spec is the manuals" and "where the real compiler's
  result comes from a fault of its own, ours follows the manual"). Ours does what the real compiler does, proved by a
  probe run on it; the difference with the manual is written down with the manual sentence, the probe, real, manual
  and ours; a unit case for ours and the probe's real object and output for the oracle. Not sure: refused by name
  with an open `BUGS.md` entry. All twelve old written differences of the ND-500 were copied on 2026-10-13
  (`docs/be-nd500/byte-differences.md` 26 to 33); the ND-100 ones (D12, D25, D26) are still to be reviewed.
- Where an update goes: a finished todo is deleted here and its facts go into `docs/`; a new defect is a `BUGS.md` entry
  by its section letter; a new measurement is a file in `docs/measurements/` with its evidence; a decision for the owner
  is a Q here with its evidence; the "Where it stands" table is renewed from the gates only.
