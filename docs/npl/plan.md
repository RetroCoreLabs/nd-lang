# NPL compiler - plan

**Next:** the todos are in `docs/plan-npl-mac-editor.md`; phase 1 there (this compiler) is done since 2026-10-31. This file keeps the reference material: language, oracle, output, test material, architecture, errors, the phase descriptions, risks and the owner questions. State on 2026-10-31 (`docs/npl/handoff-2026-10-31.md`): 1475 probes equal, `OPEN` empty, 0 different; all 45 SINTRAN units s3vs-4 equal (U38 joined 2026-10-31) and the 23 version J units with a real text; phase 5 (object check) done with 622 of 622 BRF equal, the table stages of phase 7b in. The messages and codes for the editor are in `docs/npl/diagnostics.md`; the server `src/npl/lsp` gives diagnostics only and the extension `vscode-npl` exists but does not carry the server yet (plan phases 3 and 4). Phase 8 (BRF output) is now planned in `src/mac` of this repository (plan phases 5 and 7).
The compiler is in `src/npl/compiler` (built by `CMakeLists.txt`, test `npl_unit_tests`); it was started on
the recommended answers to Q-NPL1 (this repository) and Q-NPL2 (text equality first). The owner
may reverse either; nothing else depends on them yet.

**Owner answers (2026-10-13):** the SINTRAN unit work goes on by probing the real compiler (no Ghidra
track for now, Q-NPL5 b); host assembly: add BRF output to `mac-c` in the TSS repository (Q-NPL3 b,
phase 8, not started); reverse NPL starts after the units match (Q-NPL7 a). Q-NPL1 (this repository)
and Q-NPL2 (text equality first) stand as built.

This file holds outstanding work only. Companion documents, written on the same day from the
same evidence: `language.md` (every construct with its source and status) and `architecture.md`
(what the lexer, parser, checker, emitter, listing and tests must do). Sources named here:
the manual `ND-60.047.03 NORD PL User's Guide` and the SINTRAN sources are in the NDInsight
repository (a sibling repository; paths inside it are given relative to its root); the real
compiler is `NPL-1896D.BPUN` there under `SINTRAN/XMSG/`.

## Summary

NPL is a small one-pass language whose output is MAC assembler text. The real compiler
`NPL-1896D` (banner `NORD PL NOVEMBER 1979`) is already dumped reentrant on the pack the ND-100
oracle boots, so the oracle lane of this repository runs it today with no install; it was run
on 2026-10-12 on a private copy of that pack. The recommended goal order is (a) our MAC text
equals the real compiler's MAC text, then (b) the object equals, which follows from (a) when
both texts go through the real MAC on the oracle lane. The compiler should be its own front end
and emitter in this repository (`src/npl/compiler/`), sharing the oracle harness, the nd100x lane, the
BRF tools and the test layout, and nothing of the PLANC front end or intermediate form.

## 1. Language

The full table is `language.md`. In short: everything the SINTRAN sources use is in the manual
(types, pointers, arrays, SYMBOL, DATA, BASE/ESAB, DISP/PSID, SUBR/RBUS, labels, the operator
chain statements, `"..."`, `.` chains, GO/FAR/CALL/EXIT/EXITA, IF/THEN/ELSE/FI with AND/OR,
relations including the absolute ones, BIT/NBIT, FOR/STEP/TO/DO/OD, DO/WHILE/OD, GOSW, MIN,
BONE/BZERO, shifts, `*` lines, the `@` commands including `@LIB`/`@ELIB`, `@MAC`). Six things
are partly or not documented and need probes: the exact written text of declarations (the run
gave `VAR=*;0` where the manual shows `VAR,0`), when `)KILL` is written, `@LIB` with a trailing
comma and without `@ELIB`, `P+1` (a constant with the P register, which the manual forbids and
the sources use), BASE without ESAB, and MODULE/IMPORT/EXPORT (messages in the binary, not in
the manual, not in the sources). The developer guide in NDInsight contradicts the manual in its
chapters 10, 12 and 14 (`language.md` section 10) and must not be used as a source.

## 2. Oracle

**Measured 2026-10-12** on a copy of `BIGDISK0-K-100.IMG` (the pack `tools/oracle/planc100-oracle.sh`
boots) under nd100x, as user NPC:

```
@LIST-REENTRANT
           START RESTART SEGMENT   NAME
              0B      1B    100B   QED
         177777B 177776B    107B   MAC
              0B      1B    110B   NPL
            752B    752B    111B   PLANC-100
             11B     11B    113B   FORTRAN-100
@NPL

NORD PL NOVEMBER 1979

@DEV 1,1,1
%
A:=5                 2 ERROR, ILL. STATEMENT
SUBR SU1             3 ERROR, ILL. STATEMENT
SU1: A:=VAR+3=:T                   SU1=*
                     SU1+0 ERROR, ILL. OPERATION  -VAR-
INTEGER VAR          VAR=*;0
EXIT                 EXIT
RBUS                 )FILL
@EOF                 - END OF COMPILATION
                     3 ERRORS DETECTED
                     )LINE
@
```

(the terminal echoed every line twice, once as input and once as the listing; the echo is left
out above). A second run with `SUBR S1` first gave `V=*;0`, `JAF ,0001 / EXIT / ,0001=*` for
`IF A=0 THEN EXIT FI`, `SHA ROT 2`, `MIN V`, `REXO ST DA`, `SAX 5`, and at RBUS `)FILL`,
`)KILL V`, `)KILL ,0001` (full text in `language.md` section 9). `@MAC` answers `- MAC -` and `@FMAC` answers `- MACF -` and asks `IMAGE-FILE :`.

So: nothing to install for the oracle. `ND-PLANC.IMG` does NOT hold NPL or MAC as files
(`ndtool -t` lists only `FMAC-1408D:PROG` and `DMAC-1915G:BPUN`); whether anything is reentrant
there was not measured. If an install is ever wanted there, the floppy files are on the oracle
pack as `(BPUN-FILES)NPL-1896D:BPUN` and `(BPUN-FILES)MAC-1415C:BPUN`, and the procedure is
`DUMP-REENTRANT` with start 0 / restart 1 for NPL and -1 / -3 for MAC (PD sheet ND-210400B,
`Installation/Software/ND-210400/ND-210400B/README.md` in NDInsight; not run live).

How to run it headless (phase 0 builds this as `tools/oracle/npl-oracle.sh`, a twin of
`planc100-oracle.sh` with the same boot, log in, fifo and PID handling):

1. put `NAME:NPL` on the pack copy with `ndtool -p --put` (CR LF, even parity);
2. `NPL`, wait for the banner line (there is no prompt character after it: wait for two seconds
   of silence after `1979`), then `@DEV NAME:NPL,"NAME:LIST","NAME:MAC"` (new files in double
   quotes, manual 8.2); the source must end with `@EOF`, which prints `- END OF COMPILATION`
   and `n ERRORS DETECTED` on the terminal and gives the `@` back; a source that ends with
   `@DEV 1` instead comes back to the terminal still inside NPL;
3. `MAC` prints `- MAC -` and takes commands without a prompt character; `)9ASSM NAME:MAC,,"NAME:BRF"`
   writes the BRF and prints ` **** 000000 DIAGNOSTICS **** ` (the count of its messages, measured
   2026-10-14 on 622 probe texts between `)9BEG` and `)9END` `)9EOF`); `)9ASSM NAME:MAC,"NAME:LST",`
   writes a listing that is only the source echoed; `)9TSS` gives the `@` back. `npl-oracle.sh` runs
   this with `ORACLE_MAC=1` (a listing after NPL) or `ORACLE_MAC=2` (MAC texts in, BRF out, no NPL);
4. take `NAME:MAC`, `NAME:LIST`, `NAME:BRF` off the copy with `ndtool -x -p` (text) and
   `ndtool -x` (BRF) into `oracle-out/npl/NAME/`; `run-probes-npl.sh` writes `NAME.mac`,
   `NAME.diag` (the terminal messages up to `ERRORS DETECTED`) and `NAME.brf` beside the probe.

The terminal mode above (`@DEV 1,1,1`) is the quick way to ask the compiler one statement; the
file mode is the one the tests use.

A second track, the owner's: the binary is loaded in Ghidra (2026-10-12, with bookmarks in
category `npl`: start and restart entries, the message pieces, the mnemonic table, the MODULE
messages, the SINTRAN error table copy). What it has given so far is in
`compiler-internals.md`: the reserved words with their codes (6-bit packed, five characters),
the `@` command table, the error reporter's format, the two automata of lexer and expression
parser, the mnemonic table keyed by register and operator, and the 64-word line image that
fixes the output columns. What is still open there is its section 6.

## 3. Output target

The real compiler writes MAC text. Our ND-100 assembler `nd100-as` (the `norsk_data` repository
in the WSL home) reads a different language: GNU-style directives (`.text .data .word .space
.globl .stabs .entry`, from `directives.c`), lower-case mnemonics, `,x` `,b` `i` suffixes, a
quoted label `"5INIT":` for a name starting with a digit (`aslex.l`), decimal numbers unless a
leading `0`. It has none of MAC's `)FILL`, `)KILL`, `(` literals, `NAME=*`, `*+n/`, `'...'`
strings, `"` conditionals, `%` comments, `)9BEG`-family BRF commands. **The two syntaxes share
nothing but the mnemonics; verified by reading `directives.c` and `aslex.l`.** A host MAC
assembler exists: `mac-c` in the TSS repository (C99, 732 unit tests, implements `)FILL`,
`)KILL`, literals, macros, `)9ASSM`, `)BPUN`) - but its own document says the BRF commands
`)9BEG )9END )9ENT )9EXT )9LIB )9EOF )9ASF )9ADS )9RT` are "intentionally not implemented"
(`docs/MAC-ASSEMBLER.md` section 5.2 there): it makes absolute output only. Not verified: whether
`mac-c` accepts the exact text NPL writes (column rules, `;` separators).

Two goals, kept apart:

- **(a) Text equality.** Our `NAME.MAC` equals the real `NAME.MAC`, compared as text after one
  normalisation (line ends, trailing blanks) that is measured first. Cheap, exact, and it is
  what the real chain compares: the SINTRAN build job feeds this text to MAC.
- **(b) Object equality.** The BRF (or the absolute memory image) from our text equals the one
  from the real text. With the real MAC on the oracle lane this is a second stage of the same
  script and costs nothing once (a) holds. On the host it needs either `mac-c` with BRF output
  added (a project in the TSS repository, not this one) or a translation of MAC text to
  `nd100-as` text plus `aout2brf` (a second emitter whose output can never be compared with the
  real text).

**Recommendation: (a) first, with (b) run on the oracle lane as a check of (a), and no host
assembler until (a) is done for the SINTRAN units.** Reason: every byte difference of (b) is a
text difference of (a) or a MAC fault, and (a) finds it on the line.

## 4. Test material

Two kinds, in this order.

**Hand-written probes** (as `tests/oracle` for PLANC): one construct per file, written from the
manual's own examples, which carry MAC text to expect (manual 2.4, 3.1.1, 3.1.2, 3.2.1 to
3.2.5). The manual's text is a claim until the probe ran: the run of 2026-10-12 already showed
`VAR=*;0` against the manual's `VAR,0`. First ten: a global and a local INTEGER with and
without a value; a SUBR with one entry and EXIT; `A:=B=:X` register copies; `IX+IY=:IZ`; an
array element with a register index; a BASE field; a DISP field with a chain; IF with a
relation and with a bit test; FOR with STEP and TO; CALL with a parameter list.

**The SINTRAN units.** The 45 files of `SINTRAN/NPL-SOURCE/NPL/` are the s3vs-4 generation
listing: each line carries a six-digit octal address column that must be stripped (`sed
's/^[0-7]\{6\} *//'`), and a line that starts with `"` followed by six digits is MAC's
conditional-assembly echo, not source (inference from the listing shape, to be confirmed by the
first compile). The 25 files of `SINTRAN/NPL-SOURCE-2/NPL-CLEAN/` have the column removed
already (and keep a leading `"` where it stood). Every unit starts with `@DEV (S-S-L)NAME:NPL`
or `@DEV (S-S-J)NAME` (a file on a user the pack has not got: the oracle script must drop or
rewrite that line) and ends with `@DEV 1`; none ends with `@EOF`, so the script appends it.

Measured per file (first set; `star` = `*` lines, `mac` = `@MAC` blocks, `lib` = `@LIB`):

| lines | file | star | mac | lib | SUBR | why first |
|---|---|---|---|---|---|---|
| 95 | XC-P2-N500.NPL | 4 | 0 | 0 | 3 | smallest unit with code; chains, BIT tests, `IF ... GO`, `P+1; EXIT` |
| 215 | IP-P2-DISK-LOGG.NPL | 22 | 0 | 0 | 2 | chains with BONE, pointer save of L, `X:=:B` |
| 228 | DP-P2-VARIABLES.NPL | 16 | 0 | 0 | 0 | declarations only: arrays with lists, `@ICR`, `@DEC`/`@OCT`, aliases |
| 252 | RP-P2-ACCRT.NPL | 12 | 0 | 0 | 2 | |
| 310 | RP-P2-MON-ADP.NPL | 21 | 0 | 9 | 1 | the first `@LIB` user |
| 324 | PH-P2-START-BASE.NPL | 5 | 0 | 0 | 0 | the base variables of the system |
| 333 | IP-P2-SCSI-OPDI.NPL | 18 | 0 | 0 | 1 | |
| 398 | XC-P2-1.NPL | 6 | 0 | 0 | 15 | many small subroutines |
| 433 | MP-P2-DISK-START.NPL | 16 | 0 | 0 | 9 | medium |
| 594 | MP-P2-2.NPL | 63 | 1 | 4 | 5 | `@MAC`, `@LIB OLD`, GOTAB, the level-14 stubs |
| 626 | MP-P2-HDLC-DRIV.NPL | 15 | 0 | 0 | 8 | medium, a driver |

The whole first set: 2 813 `*` lines in 52 946 (5 per cent), `@MAC` in 7 files, `@LIB` in
some. "How many compile without anything outside the language": **not measurable without
running them.** What can be said from the files: no unit is free of `*` lines, and `*` lines
are part of the language (passed through unchecked, manual 2.4); NPL resolves no global name
(only undefined LOCAL symbols are an error, manual 8.5.1), so a unit that calls entries of
other units still compiles - the SINTRAN generation compiled each unit alone and MAC linked
them. The expectation is therefore that every unit compiles at the NPL stage once its `@DEV`
line is handled; the unknowns are the `@LIB` flags (a module is included when its symbol is
undefined, and in the generation some were defined by earlier units) and the MODULE feature.
Phase 6 measures it: the gate counts units whose real text we equal.

## 5. Architecture

`architecture.md` has the detail. Lexer (5-character keys, number base state, carriage-return
mode, raw lines), parser (flat grammar, operator chains, commands handled in order, the
include-flag stack), symbol table (kinds, addressing attribute, scope, delayed names, DISP
arithmetic, kill at RBUS), register state (within one statement only: the primary register, the
sign-or-minus question, the X of a chain), emitter (the mnemonic table, the addressing forms,
the structural lines `NAME=*`, `)FILL`, `)KILL`, `)LINE`, generated labels for IF/FOR/WHILE),
listing and messages (the `label+n ERROR, ...` form).

Reused from this repository: the ND-100 oracle script and probe runner as templates, the nd100x
lane and pack, `brfdump`, the `nd100-diff` scripts, the test and build layout, the working
method (`docs/measurements`, `BUGS.md`, `OPEN` lists). Not reused: `src/planc/fe`, `src/planc/ir`,
`src/planc/be-nd100`, `src/planc/be-nd500` (file names in `architecture.md` section 8).

**The PLANC intermediate form: cost and gain.** `src/planc/ir/ir.h` describes values, statements and
routines for a language where the compiler chooses registers; the ND-100 back end then keeps a
register memory to leave loads out. NPL has neither: the programmer wrote the register, every
load is written, and a statement is already the instruction list. Putting NPL through the IR
would mean inventing IR nodes for operator chains, GOSW, X chains and BONE, and then defeating
the register memory so that nothing is left out - work that buys no text equality and risks
losing it. **Recommendation: no IR; tree to text in one pass, as the real compiler does.** The
one place an IR would pay, a second target, does not exist for NPL (it is the ND-100's own
assembler language).

## 6. Errors

How the real compiler reports: on the list device the message under the line, preceded by
asterisks (manual 8.5.1, not yet seen in a listing file); on the terminal `n ERROR, ...` before
the first label and `LABEL+n ERROR, ...` after one, with the offending element between dashes
(`SU1+0 ERROR, ILL. OPERATION  -VAR-`, measured). The message set: the manual's list of 27, the
pieces and subjects read from the binary (`language.md` section 9), and the MODULE family.

Plan to learn them, as for PLANC (`tests/oracle/*/NAME.diag`, `tests/oracle/TEXT-OPEN`): one
probe per message with the smallest source that provokes it; the probe runner keeps `NAME.diag`;
a unit test compares ours word for word; an `OPEN` list names each allowed difference with a
`BUGS.md` entry (letter `P`) and fails when it starts to match. The recovery after an error
(what of the statement is dropped, whether the next line is joined) gets its own probe family,
as `BUGS.md` B1 and B2 did; the disassembly of the error routine (bookmark at ram:5914) is the
second source.

## 7. Phases

Each phase has one exit gate: a test that must pass, measured, before the next phase starts. The
real compiler is the only oracle: a rule that is not in `docs/npl/text-format.md` with a probe
is not implemented.

2. **Lexer and parser.** Missing: `@XREF`, `@MODE`, `@FLO32/48`, floating numbers, `MODULE` words,
   `@LIB` with a comma, multi-line declarations (`@ICR`: under it the real compiler does not take a
   following `@CR` or `@EOF` line as a command and ends with `END OF FILE`, probe M08), strings in expressions, `DISP DV=n`, `FOR` without `TO`, `IF ... ELSE IF` forms
   from the units. Gate: the 44 units parse, or each failure is a named `BUGS.md` P entry.
3. **Emitter.** Missing: the forms the units use that no probe covers (found by phase 6 differences),
   the listing file (`NAME.LIST` as the real compiler writes it), `)KILL` of undefined names beyond
   `GO`. Gate: every probe of `tests/npl/probes` equal or in `OPEN` with a cause (now 240 of 241).
4. **Control statements and messages.** Missing: the messages the manual lists that no probe has
   made yet (`ILL. BASE`, `BUFFER FULL`, `IN COMMAND`, `TABLE FULL`, `TOO COMPLEX`, `UNDEFINED`,
   `IN I/O`, `IN OUTPUT`, `TABLE DESTROYED`); several errors in one statement.
5. **Object check.** `tools/npl/make-ours-mac.py` writes our MAC text and the golden text of every
   probe (not the OPEN ones) into two directories; `tools/npl/object-check.sh` assembles both sets
   with the real MAC on the oracle (`ORACLE_MAC=2`, 200 texts a boot) and compares the BRF files byte
   for byte, printing "N equal, M not equal". MAC takes a text with names it does not know (an
   undefined name is left to the loader), so every probe text assembles. Result of the run on
   2026-10-14 over all 622 equal probes (two sets, about three hours): **622 equal, 0 not equal** by
   `cmp` of the BRF files. The script's own gate also needs MAC to report 000000 DIAGNOSTICS and it
   passed for 612 of them; for 10 probes MAC itself answered with diagnostics or `NO SUCH PAGE` for
   both texts (E01-QQ-END E03-QTEXT-END E05-QQQ-END E08-LIB-NOELIB Q19-DATA-TWO-NM Q25-MAC-OPEN
   R18-QUOTE-VARS Y252-QEXPR-VWS Y253-QEXPR-VSW Y272-ICR-STAR-Q); their two BRF files are equal too,
   but that says less, because MAC did not accept the text. Phase 5 is done for the 622 probes.
6. **The SINTRAN units.** Method (works, `tools/npl/`): `clean-unit.py` and `add-prelude.py` make each
   of the 44 NPL units a source both compilers can read (`0.SIN-GEN` is MAC text, not NPL); the oracle
   compiles them in one boot (`npl-oracle.sh --batch`; 11 of the 44 end with `END OF FILE`: the real
   compiler then waits for a command and the oracle script types `@EOF;`, status 3); `compare-units.py` shows, per unit, the first differing line, the source statement behind it
   and the first differing console line. Equal now (text and console): all 45 units (2026-10-31; U38 was the last, made equal by the rules of the declaration mode 0 in `compiler-internals.md` 5g; U45 has no text in the one-boot batch and is equal when run alone; the gate in tests/npl/sintran/MATCH names all 45). The list of first differences below is history: every item in it is equal now. U35 and U23 were fixed by reading the compiler: a name met in a DATA list is entered at its first mention, and a WHILE that finds no DO empties the nesting list. The six that differ are being looked at one by one; they are NOT closed by the 2026-10-14 decision, which only covers what the real compiler does after its first error; for the 11 units that end with `END OF FILE` the real text file holds only whole 512 byte blocks (`text-format.md`
   section 9); our compiler reproduces that ending since 2026-10-13 (`@LIB` skip with no `@ELIB`, open `@MAC`). What the first differences showed and our
   compiler does not do yet (each is a measured real output, kept in the unit result files, not a guess):
   - the number in `LABEL+n` and `n IN SUBR`: the real count is larger than the source line distance by
     2 after `*"...` / `*"` pairs and differs by one near `RBUS`; the rule is not found (needs a probe
     with a `*"` line between label and error);
   - an unterminated `@MAC` block (U15, U24, U28): the rest of the file is copied, then
     `1120 ERROR, ILL. STATEMENT` and `END OF FILE`; the number counts something other than lines;
   - `SYMBOL a=1, b=2` over several lines, a `SYMBOL` list that continues after a comma, errors
     `ILL. ELEM -NAME-`; `INTEGER X=SYMBOLNAME` is `IN DECL`; `DOUBLE POINTER` in `DISP`;
   - zero stores to a global (`0=:G`), `A.NAME BZERO n=:X.NAME`, `X."NAME":=:L`, chains through
     variables inside conditions, `FOR COUNT DO` without `TO`, `IF ... ELSE IF` label numbers,
     `MIN "NAME"`, relations with `#` constants and omitted left sides (`><#90`), `D0<<=17`;
   - the names in error lines: the real compiler names the element it stopped at (`-5SYSR-`,
     `-4WSTA-`), ours names the register.
   A single session over all units in build order (`tools/npl/make-session.py`, `ORACLE_ALL_FILES=1`, measured
   2026-10-13) does not give a clean build either: it prints about 4200 messages (final count 10161) and ends with
   `END OF FILE` where the first unit with an unterminated `@LIB OLD` (U02) skips the rest of the text, so the
   units after it are not compiled. A real build needs the library marks and the symbols of the generation
   (`SYMBOLS/`, `BOUT-6.SYMB`), which are not worked out. The per-unit method above stays the working one.
   Gate: a list `tests/npl/sintran/MATCH` of units whose text and console are equal, that only grows.
7. **MODULE / IMPORT / EXPORT, @XREF, listing file.** After the binary or probes give the syntax.
7b. **Table refactor of `src/npl/compiler` (owner, 2026-10-14).** In, each stage gated by all probes and every unit in
   `tests/npl/sintran/MATCH` byte-equal: the columns of the line image (`COL_*`), the memory mnemonics (`MEM_MN`),
   the operand forms of a variable (`OPND_FORM`), the error messages (`ERR`, `error()`), the jump forms
   (`JUMP_FORM`), the relations (`REL_FORM`), the constant loads (`CONST_LOAD`), the statement words (`STMT_TABLE`),
   register widths and shifts. Still code, not tables: the choice of the element named in a message and the
   per-construct parsing rules (about 100 `measured:` branches); a table for those needs a grammar of the
   constructs first, which is phase 7c if the owner wants it.
8. **Host assembly (if wanted, Q-NPL3).** Either `mac` with BRF output (`src/mac` of this repository, since 2026-10-15) or
   nothing. Gate: the BRF of phase 5 made on the host equals the one from the oracle lane.

## 8. Risks and owner questions

Risks:

- The 1979 compiler is not the 1974 manual: declarations already differ in the written form.
  Every rule is a probe first; the manual gives the list of things to probe, not the answers.
- The manual is an OCR copy with damaged tables (Table 3.1, the complement operators, `(M1)`
  for `(M1`): a damaged cell is a probe, never a guess.
- The SINTRAN listings are not sources: the address column, the `"` echo lines and the `@DEV`
  user names must be handled, and the `@LIB` flag state of the generation must be rebuilt.
- MAC keys symbols on their LAST five characters, NPL on the FIRST five: whether the real
  compiler cuts names before writing them decides whether long names in the sources assemble
  as intended. Probe 9 of `language.md` section 11.
- The Ghidra MCP text of `get_disassembly` drops the `I` of an indirect jump (`JMP 0x2` for
  `JMP I *0x02`); read bytes before trusting a line (the owner is fixing the server).

Owner questions. Recommended option first, with the cost of each.

- **Q-NPL1 - Where does the compiler live?** (a) **This repository, `src/npl/compiler/`, own lexer,
  parser and emitter, sharing the oracle harness, the nd100x lane, `brfdump`, the test and
  build layout and the working method.** Cost: one more target in `CMakeLists.txt`, a `P` letter
  in `BUGS.md`, the risk of two workers in `tools/oracle` at once. (b) A separate repository.
  Cost: a copy of the oracle script that drifts, a second CMake and test layout, no shared
  `BUGS.md`; gain: nothing the folder boundary does not give. (c) Inside `src/planc/fe` as a second
  language of the PLANC front end. Cost: every PLANC rule table and lexer path grows a branch;
  the PLANC gates risk regressions; no gain, since nothing is shared (section 5).
- **Q-NPL2 - Text first or object first?** (a) **Text equality first; object equality as the
  second stage of the same oracle script.** Cost: none beyond phase 5. (b) Object first. Cost:
  a byte difference must be traced back to a line by hand; nothing is gained because the real
  chain itself compares text.
- **Q-NPL3 - A host assembler for the output?** (a) **None for now: the real MAC on the oracle
  lane assembles both texts.** Cost: an object check needs a boot (about 14 seconds). (b) Add
  BRF output to `mac-c` in the TSS repository. Cost: a project of its own in another
  repository; gain: a host object and a reusable MAC. (c) A second emitter writing `nd100-as`
  text plus `aout2brf`. Cost: two emitters to keep equal; that output can never be compared
  with the real text.
- **Q-NPL4 - Which source set is the first corpus?** (a) **The 45 units of `NPL-SOURCE/NPL`
  (s3vs-4), column stripped: more code, matches the symbol lists in the same folder.** (b) The
  25 of `NPL-SOURCE-2/NPL-CLEAN` (version J, 1985): cleaner files, half the lines, dated.
- **Q-NPL5 - The Ghidra track.** (a) **The owner reads the compiler (keyword table, output
   routine, error recovery) while phases 0 to 3 run on probes; findings go into
   `docs/npl/compiler-internals.md`.** (b) Probes only.
- **Q-NPL6 - MODULE / IMPORT / EXPORT.** (a) **Phase 7, after the syntax is known from the
   binary or a probe.** (b) Leave out for good: the SINTRAN sources never use it.
- **Q-NPL7 - Reverse NPL** (`reverse-npl.md`: words of a BPUN, :PROG or carved segment back to
   NPL source with the symbol lists, to recover the missing SINTRAN units). (a) **After phase 5,
   as a mode of the same program sharing the forward tables; the first experiment by hand on
   `XC-P2-N500` costs an afternoon and needs nothing built.** (b) A separate project now. Cost:
   two copies of the instruction tables that drift, and no measured forward rules to reverse.

## 9. Claims not verified, and what would verify each

| Claim | Where it comes from | What verifies it |
|---|---|---|
| The written form of every declaration (`VAR,0` or `VAR=*;0`, arrays, lists, aliases, BASE) | manual examples (OCR), one measured line | phase 1 probes |
| When `)KILL` is written and with which names | manual 3.1.5; the run showed `)FILL` alone | a probe with locals and labels, through the file mode |
| The MAC prompt character and how `)9ASSM` ends | manual 8.3 | phase 0, the first boot |
| `ND-PLANC.IMG` has no NPL reentrant | `ndtool -t` shows no file; `LIST-REENTRANT` not run there | boot a copy of it and `LIST-REENTRANT` |
| The listing form of a message (asterisks under the line) | manual 8.5.1 | a probe in file mode with a list file |
| Every SINTRAN unit compiles alone at the NPL stage | reasoning from manual 8.5.1 (only locals are checked) | phase 6 |
| A line starting with `"` and six digits in the listings is MAC's conditional echo, not source | the shape of `MP-P2-2.NPL` lines 2 and 3 | the first unit compiled: the real text with and without those lines |
| `@LIB` without `@ELIB` ends at the next `@LIB`; the trailing comma | the sources' usage counts | a probe with two `@LIB` and no `@ELIB` |
| `P+1` compiles (the manual says a constant is not allowed with P) | `XC-P2-N500.NPL` | a probe |
| `mac-c` accepts NPL's text | its README (732 tests on TSS text) | assemble a real `.mac` with it |
| Names are cut to five characters in the written text | manual 2.1.1 says the rest is comment | a probe with `LONGNAME1` and `LONGNAME2` |
| The reserved words are kept packed or hashed in the binary | `INTEG` not found as ASCII in the file | the owner's Ghidra reading |
| The SINTRAN error text table inside the binary is the compiler's own | its presence at ram:2006 | a cross-reference from the I/O error routine, in Ghidra |
| `SUBR SU1` after an error gives `ILL. STATEMENT` because of the error, not because of terminal mode | the run of 2026-10-12 | a probe with `SUBR` as the first line |
