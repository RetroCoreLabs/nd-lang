# new-planc - plan

**Next:** the tutorial programs ours refuses, one card per kind (phase 2 todo 10: 25 of 134 programs, each refused by name), with the test that keeps the list (phase 8 todo 1); then the ND-100 constructs that are measured and not built (phase 4 todo 2); the owner answers Q3 to Q21.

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
| Unit suite | 173 of 173 cases (2026-10-13, after card R8; own build, Debug with sanitizers; 565 message texts word for word, 42 open) | `planc_unit_tests` (ctest `unit`); `brf_unit` passed |
| Message texts of the real compiler, word for word | 518 of 559 probes; 41 open (B1 11, B2 28, B5 2) (round fifteen, unit suite: 514 of 555, and round thirteen of the ND-100 worker: four more, `INI10`, `IND01` to `IND03`; and 24 probes of PLANC-100 F in `tests/oracle100-fe`) | `planc_unit_tests`, case "message texts"; `tests/oracle/TEXT-OPEN` |
| ND-500 object bytes | 310 of 312 probes are the real object (2026-10-13, after card R8); 2 open: `BE22` (one place of the assembler, C16) and `PL04` (C20). No written difference is left: the twelve old ones are copied from the real compiler (cards R1 to R8) | `bytes_nd500`; `bytes_nd500_lengths` passed |
| ND-500 whole domain file from our chain | 319 are the real file; 1 refused by our compiler (2026-10-13, after card R8) | `domains_nd500` |
| ND-500 programs run | `e2e_nd500` 298 of 298 programs print what the real build prints; `e2e_host` 146 of 146 natively, 61 seconds (2026-10-13, after card R8) | `e2e_nd500`, `e2e_host` |
| Corpus programs PLANC-500 G compiles (13) | 9 are the real objects (`CHATSV` `CHATLIB` `CHATARR` `CHATCTST` `CHATKT` `CHATTST` `CHATVT` `KEYPROB` `SPLITA`); 4 differ only in written differences (`CHAT` 16 places, `CHATMON` 2, `CHATUI` 4, `TESTUI` 1) | `bytes_nd500` |
| ndlink fed the real objects | the real file, every byte: 204 + 1 probes, 139 of 139 links, 3 domains made on real SINTRAN but for the LINKLOCK; chat client and server whole (2026-10-13, after card R8) | `ndlink_oracle` (74 unit cases in `ndlink_unit`), `ndlink_chat` 2 of 2 |
| Tools and host runtime | 49 cases (lint, language server); 160 + 72 checks (runtime, ndmonlib binding); new, 2026-10-12: 37 (monitor call routines), 32 (host handlers), 195 (ndlibxmsg), 76 (screen library), 25 (terminal module, POSIX) | `tools_unit`, `host_unit`, `host_unit_mon`, `host_unit_monlib`, `host_unit_monx`, `host_unit_xmsg`, `host_unit_screen`, `host_unit_term` |
| ND-100 gate | **Round thirteen (own build, Debug with sanitizers), `E2E100_LOAD_ALL` (about 30 minutes, the binary run by hand: ctest stops it at 900 s): 406 of 409 probes are the real object and `:PROG`, 0 failed; the 3 open are the written differences `RC03`, `KGJ`, `ELA`.** 46 new probes on the gate (a routine inside a routine, INISTACK in a routine, pointer calls, `IND(p).component`, layout, ASSERT, RETURN in a handler, BYTES with a negative lowest index); the sweep of every golden object: 417 the same, 3 differ (the written ones), 10 refused (the earlier eight and `NB4`, `NB5`). Round twelve: 360 of 363 probes, 0 failed. 53 new probes on the gate (the edges of D43, D2 in part, D4, D30, D41); the sweep of every golden object: 370 the same, 3 differ (the written ones), 8 refused (the same eight). Round eleven, measured with `E2E100_LOAD_ALL` (about 25 minutes): 304 of 307 probes are the real object and `:PROG`, 0 failed; 3 written differences open (`RC03` D12, `KGJ` D25, `ELA` D26). 20 new probes on the gate (`CHAT` and `CHATCTST` loaded with their libraries, `LA1`, `LVT`, `LVU`, `LVV`, `DQ1` to `DQ14`); the sweep of every golden object (`tools/oracle/nd100-diff/sweep.sh`): 313 the same, 3 differ (the written ones), 8 refused (`BE05` `HN6` `HN7` `LS` `MR1` `TM2` `TM3` `WO3`) | `e2e_nd100`; `BUGS.md` D39, D40, D42 closed, D43 |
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
- **Q21 - Must a host program print what the real ND-500 program prints where that comes from the real compiler's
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
10. [back end, front end] THE TUTORIAL PROGRAMS OURS REFUSES: 24 programs, each refused by name and held by the gate
   `tutorial_nd500` through `tests/tutorial/OPEN`. One card per `BUGS.md` entry, probe first, in this order (most
   programs first): T6 a text stored into a part of a BYTES or into a BYTES component (4 programs); T5 start values
   of an array of arrays, an array of BYTES, a record with a text and a record inside, an array of records (4); T1
   the value of OUTPUT and INPUT (3); T2 SUCC; T3 FOR IN REVERSE over a list; T4 FORCE to an enumeration; T7 a whole
   array stored into an array that is not BYTES; T8 two BYTES compared; T9 FOR over the members of a set that is a
   data-element; T10 a record stored into an element of an array of records; T11 a routine named by an operator;
   T12 the address of a component of a record of the module; T13 a double quote in a macro parameter; then B6
   (`$DATE`), A1 (inline assembly), B3 (REAL). T14: three programs the real compiler refuses and ours takes.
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
   for the ND-500 and compares what it prints: 107 of 131 the same, 24 open, each a line of `tests/tutorial/OPEN` with
   its `BUGS.md` entry (T1 to T13, B3, B6, A1). What is left: (a) the 43 programs WITHOUT a real output are not looked
   at - compare our messages with their `.diag` files (three are known wrong: T14); (b) the same gate for the host
   back end; (c) the 24 open programs themselves: phase 2 todo 10.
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
