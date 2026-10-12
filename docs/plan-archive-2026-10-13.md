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
