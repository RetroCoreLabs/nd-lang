# The ND-100 target: from our text to a running program

Written 2026-10-12. Every statement here came out of a command that was run or a file that
was decoded; what was not measured is in section 8. Companion files: `brf-decoded.md` (real
BRF files, group by group), `emitter-patterns.md` (the instruction sequences),
`code-patterns.md`, `oracle-findings.md`, `nd100-vs-nd500.md`.

## 1. The question and the answer

How does a program made by our compiler get from text to a running ND-100 program together
with the real PLANC-100 runtime library?

The real chain: PLANC-100 writes BRF; the BRF-LINKER loads it with `PLANC-1BANK-F00` into a
`:PROG` file; SINTRAN runs it. Ours:

```
NAME.PLNC --planc --target 100--> NAME.s          src/planc/be-nd100, ND-100 layout in src/planc/fe
NAME.s    --nd100-as -u----------> NAME.o          the existing assembler, as it is
NAME.o    --aout2brf-------------> NAME.BRF        src/ndtools/brf, new, in this repository
NAME.BRF  --the REAL BRF-LINKER C01 with the REAL PLANC-1BANK-F00, under SINTRAN III in
            nd100x---------------> NAME:PROG       tools/oracle/planc100-oracle.sh NAME.BRF
@NAME                              the program runs
```

It ends in the same place as the real chain, and it was run (section 6): five programs
compiled by ours print what the same programs print when the real PLANC-100 F compiles
them, and the program file of one of them is the real one byte for byte.

No part writes binary from the compiler: the back end writes assembly text, the existing
assembler is called and not changed, and the one new tool converts between two object
formats. A `:PROG` writer of our own (`ndlink` for the ND-100) is not built; the real linker
is used.

## 2. What the real compiler puts into a BRF file

`brf-decoded.md`: a one-bank unit that is not a library is BEG, LONGF, then LF / LR / LNF /
AFL / AFR / REF / MAIN groups, END with a checksum, EOF. Names are up to 7 characters of a
six-bit code. A relative address counts the first word of the unit as 1 (measured on the
program file; the manual reads as 0).

## 3. What an nd100-as object holds

Read from the assembler's source (`aout16.c`, `nd100-defs.h`, `nd100.c`, `aslex.l` in the
nd100-as repository) and checked on objects (`nd100-dump -a`): a 16-bit a.out, magic 407,
low byte first; text and data words; one relocation word for every text and data word; a
symbol table (name, type, value) and a string table. The layout is written out in
`src/ndtools/brf/aout2brf.h`.

The test that settled it: the HELLO program typed in by hand in nd100-as syntax, with the
instruction words of the real object, assembled to 344 words that are the real program's
words 0 to 527 (octal) one for one, apart from the four words the linker fills in.

## 4. What nd100-as can and cannot express of PLANC-100's code

It can: every instruction of the first subset with the same word as the real compiler
(`lda`, `sta`, `ldx`, `ldt`, `ldd`, `std`, `stf`, `add`, `sub`, `mpy`, `jmp`, `jpl`, with
`,x`, `,b`, `i`; `saa`, `aaa`, `sat`, `sax`; `sha`; `swap cld sa dd` 144151; `copy sa dt`
146156; `rdiv st` 141660; the six `skp` forms); a word that holds an address in the unit
(a relocation of type "text"); a word that refers to an external name; global names; data
words and room for arrays (`.word`, `.space`).

It cannot, with the bytes:

### 4.1 A name that starts with a digit

Every routine of the library does: `5INIT` is `00 00 35 24 E2 54` in the real object. The
assembler's scanner takes a name only if it starts with a letter, `_` or `.` (`aslex.l`:
`L [a-zA-Z_]`, `MYID "."?{L}({L}|{D})*`); `5INIT` is read as a number followed by a name.

Way through: in our assembly text every external name has an underscore in front
(`_5INIT`), and `aout2brf` takes one leading underscore off every name it writes. It is one
rule for all names, the same one the a.out world has for C names; nothing is keyed on a
particular name.

### 4.2 Which name is the start of the program

BRF has the MAIN group for it. The a.out header has an entry field, but nd100-as always
writes 0 there and has no directive for it. Way through: the stab `N_MAIN` (2AH), which the
stabs format has for exactly this - `.stabs "MAIN",0x2a,0,0,0`. nd100-as writes it into the
symbol table as an entry of type 2AH; `aout2brf` writes MAIN for the global name it names
and ENTR for the others.

### 4.3 `SAD SHR 20`, word 154760

The real compiler's word for "shift A,D right 16 with the sign". nd100-as writes
`sad shr 16` as 154660: it keeps six bits of the count. The seventh bit is set in the real
word (ND's assemblers have SHR = 200, ND-06.014.2A line 8307, and take the count off it).
The reference manual gives the count six bits (line 4860), so both words should do the
same, but that was not measured on a machine. The back end writes `.word 0154760`: the real
word, and nothing assumed. Decision wanted, section 9.

### 4.4 `COPY CM2 SA DA`, word 146755

nd100-as has `cm2` as 1200 and writes 147355. The real word is 146755, which is
`copy cm1 ad1 sa da` in nd100-as (200 + 400). The back end writes that.

### 4.5 A unit with code and data in one area

A one-bank PLANC-100 unit is one area: data first, code after, and the code reaches the data
through address words. An a.out object has a text and a data segment that the assembler
numbers one after the other. The back end writes everything into `.text`, in the order the
real compiler has; `aout2brf` refuses an object with a data or bss segment.

### 4.6 What the object cannot carry at all

- A reference to an external name plus a number: BRF's REF has no place for the number.
  `aout2brf` refuses it. PLANC-100's code has none.
- The groups the compiler only writes because it works in one pass (AFR to fill in a word
  later, AFL for room): not needed. The assembler knows the finished word, and the loaded
  program is the same - that is what the image comparison of `src/ndtools/brf/brf.h`
  (`brf_load_image`) checks.
- Library units (LIBR), COMMON, two-bank groups: not looked at.

## 5. The converter, `aout2brf`

`src/ndtools/brf/aout2brf.c`; rules and reasons in `aout2brf.h`. One object gives one unit:
BEG, LONGF; text words without relocation as LNF groups; a word with a text relocation as
`LR word + 1` (section 2: the linker counts from 1, the assembler from 0); a word that refers
to an external as REF (the word must be 0); a global name in the text as ENTR, or MAIN if
the stab names it; END with the checksum; EOF. Everything else is refused with a message.
Unit tests (`src/ndtools/brf/tests/test_brf.c`, ctest `brf_unit`): the names, every group of the
real HELLO object, reading and writing real files back to the same bytes (HELLO, BE02,
N100A, and a library unit with 4-byte names), a damaged file, the converter's groups for a
small object, and each refusal.

## 6. The proof (2026-10-12)

`e2e_nd100` (`src/planc/be-nd100/tests/e2e_nd100.c`, ctest), with `ND100X` and `ND100_IMAGE` set;
one boot of SINTRAN, 148 seconds for 16 loaded probes (the run after the register memory
and the list rule of `byte-rules.md` were built):

```
ok    HELLO, N100G, N100K, N100A, N100B, N100C, N100D
               object and program file are the real compiler's, byte for byte; prints the same
open  BE01, BE02, BE03, BE04, GEN05, N100E, N100F, N100H, N100I
               runs and prints the right text; object differs, program file differs (D1)
open  RG09     object differs (BUGS.md nd100 D10)
e2e_nd100: 37 of 37 designed probes have the real compiler's object (not loaded: set E2E100_LOAD_ALL for that); 1 open
e2e_nd100: 7 of 16 probes match the real object and program file; 9 open (not counted as passed); 0 failed
```

Two runs of this test at the same time in one build directory wipe each other's work
directory (`run/`); every probe then fails with an empty note.

What each program printed, ours and the real one alike (`tests/oracle100/NAME.out`):

```
HELLO   HELLO, WORLD
N100A        307     293    2100      42      12     295      63      33   -1000     602
           24415      -7     993      14    1007    -150     -42DONE.
N100B      1   3   4   6   7   9  11  11  13  13  16  18  22
N100C       10    18     0     2    99    32
N100D   the line in tests/oracle100/N100D.out, from "    -288     306      29" on
```

How two program files are compared, and why: the same real object (HELLO, and N100A) was
loaded twice in one session under two names. The two files of each pair have the same 512
bytes of header and the same program words from address 0 to the upper address in the
header; they differ in 1309 and 810 bytes after the last program word, up to the end of
the file's last page - whatever the machine's memory held there. So header and program
words are compared, the rest is not. No header field differed between two links (no date,
no name in it).

## 7. What the back end covers

Top of `src/planc/be-nd100/emit100.c`. In short: the main program with INISTACK, module-level
data with the ND-100 sizes, stores into 16-bit data-elements, `+ - * /` and unary minus, IF
and DO / WHILE with the six relations, GO, OUTPUT of 16-bit integers, integer constants and
text; and, since the second round (`src/planc/be-nd100/emit100_routines.inc`, catalogue in
`routine-patterns.md`): routines with one-word parameters (value, WRITE, READ WRITE),
in-value, out-value, RETURN, ERRETURN, one-word locals, calls anywhere in an expression,
FOR over a range, and relations and divisions without sign. Everything else is refused
with a message that says what (`planc: the ND-100 back end does not compile this yet:
...`).

The layout switch: `planc_options.data_layout` picks a row of the table in
`src/planc/fe/layout.inc`; `planc --target 100` sets it. The ND-500 row gives what the code gave
before (unit suite 132 of 132 before and after).

## 7a. How the emitter lays a routine out (2026-10-12)

Read from `src/planc/be-nd100/emit100.c`. Why this method and not another is in
`docs/algorithms.md` sections 7.5 and 7.9.

An ND-100 instruction is one word and reaches 128 words back and 127 forward. A data-element,
a library routine or a constant that does not fit the instruction is reached through an
**address word** that must lie in that reach. So the emitter cannot write text as it goes: it
does not know yet where the address words will stand. It works in two steps.

**Step 1 - a list of lines.** `statement`, `eval`, `binary` and `cond_jump` walk the
intermediate form and append to an array of `item`:

| kind | is | words |
|---|---|---|
| `IT_INSN` | an instruction that needs nothing else | 1 |
| `IT_REF` | an instruction whose operand is an address word; it names the word's content | 1 |
| `IT_JUMP` | a jump to a label, short or long | 1 |
| `IT_FRAME` | a data word in the start-up lines of the main program: the highest number of frame words in use, known only when the body is done | 1 |
| `IT_LABEL` | a label | 0 |
| `IT_BREAK` | the place between two statements, where a list of address words may be put | 0 |

What an address word holds is a `content` (one or two `.word` operands as text).
`content_of` finds an equal one that is already there, so the address of one data-element is
one content however often it is used. The value of an expression is left in A; a value that
has to wait goes into a word of the frame (`temp_get`, `temp_put`), and the highest number in
use is what `IT_FRAME` prints.

**Step 2 - the layout loop** (`settle`, which calls `lay_out`):

```mermaid
flowchart TB
    A["every jump starts as short"]:::ours --> L["lay_out: walk the lines,<br/>give each its address"]:::ours
    L --> R{"line needs an address word<br/>(IT_REF, or a long jump)?"}:::run
    R -->|"an equal word is waiting"| U["use it"]:::ours
    R -->|"none"| N["add a waiting word,<br/>note the address of its first user"]:::ours
    L --> B{"at an IT_BREAK: would the oldest waiting word<br/>be out of reach at the next break?"}:::run
    B -->|"yes"| P["place all waiting words here,<br/>one jump round them"]:::ours
    B -->|"no"| L
    L --> T["end of the routine:<br/>place what still waits"]:::ours
    T --> J{"a short jump with its target<br/>more than 127 words away?"}:::run
    J -->|"yes: mark it long"| L
    J -->|"no"| K{"every address word<br/>in reach of its users?"}:::run
    K -->|"yes"| O["print_routine"]:::file
    K -->|"no"| X["refuse: a statement too long<br/>for the reach"]:::todo

    classDef file fill:#dbeafe,stroke:#2563eb,color:#0f172a
    classDef ours fill:#dcfce7,stroke:#16a34a,color:#0f172a
    classDef run  fill:#f1f5f9,stroke:#475569,color:#0f172a
    classDef todo fill:#f8fafc,stroke:#94a3b8,color:#475569,stroke-dasharray:5 4
```

The picture shows the loop: lay out, turn short jumps that do not reach into long ones, lay
out again, until no jump changes. A jump is only ever changed from short to long, so the loop
ends after at most as many rounds as there are jumps.

At a break the test is a count, not a second layout: the lines up to the next break, the
words that wait, two more words for every line in between that may add one, and one for the
jump round the list. That count can be too high, which only means a list is placed earlier
than it had to be.

**Limits.** A list is only placed between two statements, never inside one, so a single
statement longer than the reach is refused. The words of a list are written in the order of
first use; the real compiler places and orders its address words by a rule that is not
worked out (`emitter-patterns.md` section 10, `BUGS.md` D1), which is one of the two reasons
the bytes differ. The other is the register memory, which the emitter did not have when this
was written.

## 7b. Source lines for the debugger: `planc -g`

`planc --target 100 -g` writes the line entries that `ccom -g` writes (read off the text
of `nd100-nd-bsd-ccom -g` for a small C file): `.stabs "FILE",100,0,0,Lgso` with a label and
`.file "FILE"` at the top, and in front of the first line of every statement
`.stabn 68,0,LINE,Lgn` with its label `Lgn:`. The line is `ir_stmt.line`, the line the real
compiler numbers. Nothing else in the text changes: the entry is written when the lines are
printed, and the lines are not touched (src/planc/be-nd100/emit100.c, `item.dbgline`, `print_routine`).

What was measured (2026-10-20):

- `nd100-as -u` takes the text, and `nd100-ld -m` writes a `.srcmap` from the object
  (`AS1.PLNC:5 -> 000463`, ...). Line numbers above 255 come out right (300 and 70000
  tried).
- `aout2brf` stopped at the source-file stab (type 64H) and at the line stab (the line is in
  the high byte of the type word: line 5 is 544H). It now passes over the stabs 64H, 84H and
  44H by their low byte (src/ndtools/brf/aout2brf.c). The BRF file of the `-g` text is the BRF file of
  the plain text, byte for byte: `e2e_nd100` builds every probe both ways and compares
  (`g_object_same`).
- `-g` with `--target 500` writes `.stabd 0104,0,N` (N in octal) in front of each new source
  line, the form pcc-nd500 writes; with `--emit c` it writes `#line N "file"` in front of every
  C line (src/planc/be-nd500/emit.c, src/planc/be-c/emit_c.c).

The map of a program under SINTRAN: `aout2brf -S NAME.srcmap [-b BASE]` writes the rows nd100-ld -m
writes (`FILE:LINE -> ADDRESS`, `FUNC:NAME -> ADDRESS`; the line is the stab's name when it is a
number, else the high byte of its type, as in nd100-ld/src/map.c) from the stabs of the object, at
the unit's offsets plus BASE (`aout2brf_srcmap`). The BRF-LINKER loads the first unit at 0 and the
next at the `FREE: P` start it printed after the LOAD before (measured for one unit and the library
behind it, docs/measurements/nd100-debug-path-2026-11-21.md; src/ndtools/brf/loadlog.h reads it).
`planc-run --on 100` writes the map at 0 and checks the load log after the load; `--debug PORT`
starts nd100x with its debugger, which then stops the program on its source lines
(ctest `planc_dap_100`).

## 8. Not measured, not built

- The four first probes (N100A..D) are the real compiler's bytes since the register memory
  and the list rule were built (`byte-rules.md`); the corners of the list rule that no
  probe reached are `BUGS.md` nd100 D9.
- The frame of a routine is laid out per machine now (`src/planc/fe/lower.c`, "THE FRAME PER
  MACHINE"); of routines only one-word values are measured and built (D2).
- The eight zero words in front of the main program: written because the real compiler
  writes them; their use is not known (D3).
- Type rules that depend on sizes (FORCE, same type) now use the ND-100 sizes for
  `--target 100`; what PLANC-100 says there was not measured (D4).
- Arrays other than INTEGER and BYTES, records, sets, pointers to arrays on the ND-100:
  no place in the table, refused.
- A `:PROG` writer of our own, BPUN files, two-bank programs, EXPORT / IMPORT between
  units, the newer PLANC-100 I01.

## 9. For the owner to decide

1. `.word 0154760` for `SAD SHR 20` (4.3): keep writing the real compiler's word as a data
   word, or have nd100-as changed so that `sad shr 16` gives it (the assembler is not ours
   to change under the present decisions)?
2. The underscore rule for names (4.1) and the `N_MAIN` stab (4.2) are conventions of ours
   on top of the assembler. Both could go away with two small additions to nd100-as (names
   that start with a digit; a directive for the start address).
