# Known defects

Each entry names a real difference between this compiler and the specification or the real
PLANC-500 G compiler. An entry stays here until its cause is found and fixed. Tests that are
affected name the entry.

## B1 - What the real compiler drops after a malformed token is not understood

**Seen in:** message comparison for probes LEX02-05, LEX16, LEX25, LEX26, LEX31, LEX39, LEX47,
PRE01, PRE02, PRE04 (`tests/oracle/TEXT-OPEN`).

**What is right today:** the `ILLEGAL CHARACTER` message itself, its line, and that no second
message is given for the same token.

**What is wrong:** the messages that follow. Our front end drops the rest of the line together
with its line end and then gives up the whole statement. The measurements do not fit one rule:

| Probe | Source | Real compiler |
|---|---|---|
| LEX62 | `9B =: b` / `1 =: a` / `2 =: b` | no code for `1 =: a`; `2 =: b` is compiled |
| LEX04 | `78B =: a` / `ENDROUTINE` | the `ENDROUTINE` is honoured (no further message) |
| LEX67 | `9B =: b` / `0.5B =: b` / `ENDROUTINE` | the `ENDROUTINE` is lost: `MISPLACED STATEMENT "ENDMODULE"` |
| LEX02 | `INTEGER : abc_` / `PROGRAM : main` / `INISTACK stack` | `PROGRAM : main` is lost: `MISPLACED STATEMENT "INISTACK"` |
| LEX31 | `IF a=2THEN 5=:a ENDIF` / `OUTPUT(...)` | `EXPECTS "THEN" ILLEGAL SYNTAX "END OF STATEMENT"` on the OUTPUT line |
| LEX65, LEX66 | five or six bad lines in a row | four messages, then silence to the end of the file |
| PRE04 | a bad token in an include file | the rest of the include file is not read |

"The next line is joined to the statement and the statement is skipped" explains LEX62, LEX02,
LEX31 and LEX67 but not LEX04. "The bad token is simply left out" explains LEX62, LEX04 and LEX31
but not LEX67 and not LEX02.

**How to find the cause:** read the scanner and the error routine in the disassembly of the
real compiler (`nd500/planc-500-g00.asm`): find the place that prints `ILLEGAL CHARACTER` and
follow what it does to the input buffer and to the parser's state. More probes alone have not
settled it.

## B2 - Follow-on messages in a statement that already has an error

**Seen in:** message comparison for probes DCL16, DCL20, DCL24, DCL26, DCL27, LEX40, LEX44,
LEX54 (`tests/oracle/TEXT-OPEN`).

**What is right today:** whether the program is in error, and the line of the first error, for
every probe.

**What is wrong:** after the first error in a statement the real compiler often goes on and
reports more (`ILLEGAL DATA TYPE "GO"`, a second `EXPECTS ")"`), and in some places it gives
fewer messages than we do (no `EXPRESSION DOES NOT STORE A VALUE` for a type word standing
alone). Single cases that are understood but not built:

- `name (` is always read as an index list, also when the name is not an array (LEX54);
- in the declaration part of a routine, `unknown : ...` is read as a declaration with an unknown
  type (`NOT PREVIOUSLY DECLARED`, DCL24), after the first statement it is a syntax error (DCL16);
- `a , b` at statement level gives one warning, not two (LEX44).

**How to find the cause:** the same reading of the real compiler's parser as for B1, plus one
probe per case.

## B3 - Real literals come out wrong when the real compiler runs under nd500x

**Seen in:** probes LEX46, GEN01 and the REAL probes of `docs/be-nd500/code-patterns.md` 9.1.

**What happens:** PLANC-500 G, run in the nd500x emulator, turns `1.5` and `2.5` into the same
bytes (`40 D0 00 00`), compiles `1.0 =: r` to a store of zero, and the programs print `0.00`.

**Not known:** whether the fault is in the compiler or in the emulator's floating point (the
compiler converts the literal with the machine's own real arithmetic while it runs).

**Effect here:** the oracle cannot be used for REAL constants or REAL output until this is
settled. Nothing in this repository works around it: REAL literals are kept as text by the
front end and no back end converts them yet.

**How to find the cause:** compile the same line with the real compiler on the second lane
(real SINTRAN on nd100x with the ND-5000 CPU, PLAN.md phase 0) and compare the object bytes.
If they differ, it is an nd500x defect and belongs in that repository's bug list.

## B4 - Messages of the real compiler that the front end does not give

**Seen in:** probes written for the back end on 2026-10-11, in the form they had before they
were changed to compile (the cases are written down in
`docs/measurements/backend-2026-10-11.md` 1.13 to 1.16). None of them is in a probe of
`tests/oracle/MANIFEST` today, so no test is red for them; each needs a probe of its own in
`tests/oracle/dcl` or `exp` when it is built.

| Source | Real compiler | Ours |
|---|---|---|
| `MININDEX(a)` - one parameter | `EXPECTS "," ILLEGAL SYNTAX ")"` and `ILLEGAL SYNTAX ")"` | no message |
| `dset (tue) =: ls` as the first statement after the declarations of a routine | `EXPECTS ":" ILLEGAL SYNTAX "("`, two warnings, `ILLEGAL SYNTAX ")"` | no message |
| a parameter named like a component of a record type (`a`) | `IDENTIFIER ALREADY SPECIFIED/DECLARED "A"`, later `QUALIFIER REQUIRED FOR THIS RECORD COMPONENT "A"` | no message |
| `n FORCE INTEGER1` with `n` an INTEGER | warning `ILLEGAL DATA-ELEMENT TO BE CONVERTED` | no message from the front end; the compiler refuses it |
| `TYPE rset = INTEGER RANGE (10:20) SET`, a member list for it, `13 INSERT rs` | warning `OUT OF RANGE` (twice at the type) | no message from the front end; the compiler refuses such a set |

**Not known:** the rule behind each. The third says that component names and parameter names
share a scope in the real compiler; what else shares it is not measured. The last is one of the
places `OUT OF RANGE` comes from; the others (code-patterns 6.3, `CASE` on a value that can be
negative) are not built either.

## Compiler (ND-500 back end)

### C1 - After a store that cuts a value down, the real compiler goes on with the value that did not fit

**Seen in:** the end-to-end test `e2e_nd500`, probe `tests/oracle/be/BE08.PLNC`. The test fails
on this probe and stays red.

**The program:**

```text
INTEGER : w
INTEGER RANGE (0:255) : u1
INTEGER1 : b1
...
300 =: w
w =: u1
u1 =: w
OUTPUT(1,'I8',w)        real compiler: 300      ours: 44
300 =: w
w =: b1
b1 =: w
OUTPUT(1,'I8',w)        real compiler: 44       ours: 44
```

**What the real compiler emits** (`oracle-out/BE08/BE08.LIST`):

```text
  15B: W MOVE 454B,w
  26B: W1 := w
  34B: BY1 =: u1          the low byte, 44, goes into u1
  42B: W1 =: w            "u1 =: w": W1 is stored again - it still holds 300
 ...
 107B: W2 := w
 115B: BY2 =: b1
 123B: BY WCONV BY2,W3    for the INTEGER1 the register is widened by sign first
 127B: W3 =: w
```

It remembers that W1 holds `u1` (code-patterns.md 4.6) and, because a range from 0 up is used
as the wide register without a conversion, stores the whole register. `u1` itself holds 44: a
later statement that loads it from memory gets 44.

**What ours emits** (`nd500-dis` of our object):

```text
0000000D: 0C CE 01 2C          w1 := $0x12C
00000011: 20 C4 00 00 04 B4    w1 =: w
00000017: 0C C4 00 00 04 B4    w1 := w
0000001D: 1C C4 00 00 04 B8    by1 =: u1
00000023: 04 C4 00 00 04 B8    by1 := u1       loads the byte that was stored: 44
00000029: 20 C4 00 00 04 B4    w1 =: w
```

**Which one is right:** by the manual the value of `u1` is what was stored, 44; no instruction
of ours is wrong. The real compiler's answer comes from its remembering of register contents.

**Why it stays open:** giving the same answer means copying that remembering, and with it the
rule for when a register is taken to hold a variable. That rule is not worked out (code-patterns.md
section 13), and the back end was told not to copy it yet. Tried: taking the two statements out
of BE06 into this probe of their own, so that one known difference does not hide in a larger
probe; putting an `IF` between the store and the use (the real compiler still used the
register). Decision needed: copy the remembering for this case, or accept the difference and
take the probe out of the end-to-end list.

### C2 - The end-to-end test cannot run a program that uses MONITOR_CALL

**Seen in:** probe `tests/oracle/be/BE29.PLNC`. It is NOT in the list of `e2e_nd500`, so no test
is red for it; nothing in the gate runs a monitor call.

**What is right today:** the compiler writes for `MONITOR_CALL` what the real compiler writes -
a call of `#MON_P` with the number and every parameter as an address
(`docs/measurements/backend-2026-10-11.md` 1.19), checked as exact text in the unit test
`be_nd500.monitor_call`. Run by hand, our BE29 prints what the real one prints
(`ABCDEFFGHIJKLM       0`).

**What is missing:** `#MON_P` is not in `PLANC-LIB`. It is in `MON-CALL-LIB-A00:NRF` of the
SINTRAN III Monitor Call Package (ND-210913), and the name form needs that package's names file
`MON-CALL-NAMES-A:DATA` on user SYSTEM when the real compiler runs. Neither file is in the
SINTRAN root the oracle harness uses, the end-to-end test gives `ndlink` one library
(`NDLINK_PLANC_LIB`), and it runs `plancc` without `-I`, so the names file beside the probe is
not found either. `BE29.out` and the `.diag` files of BE29 to BE32 were made with the unchanged
harness on a copy of the SINTRAN root that has the package (how: the same section 1.19).

**The hand check:** `plancc -I tests/oracle/be tests/oracle/be/BE29.PLNC -o BE29.s`,
`nd500-as`, `ndlink -o BE29.DOM BE29.o -l MON-CALL-LIB-A00.NRF -l PLANC-LIB.NRF`, run under
nd500x, compare with `BE29.out`.

**Decision needed:** put the package's two files into the oracle's SINTRAN root and let the
end-to-end test link a second library and give `plancc` the probe's directory (a change to
`src/ndlink/tests/e2e_nd500.c` beyond its list of programs) - then BE29 goes into that list.

### C3 - nd500-as crashes on a name that starts with L in an expression

**Seen in:** the corpus program `tests/corpus/ndinsight/CHATVT.PLNC`, which imports
`lenMbrRoom(1:16)`. Our text for `n =: lenMbrRoom(slot)` is `w1 =: LENMBRROOM-4(r2)`.

**What happens:** `nd500-as` prints `Fatal:` and ends with a segmentation fault when a symbol
that is neither defined in the file nor declared with `.globl` starts with a capital `L` and has
`+` or `-` beside it. Two lines are enough:

```text
        .text
x:      w1 =: LEN-4(r2)
```

`XEN-4(r2)` and `LEN(r2)` assemble. With `.globl LEN` in the file, or `LEN:` defined anywhere
in it, `LEN-4(r2)` assembles too.

**What was done here:** the emitter declares every imported data-element and routine with
`.globl NAME` at the start of the module - a statement of fact about the name that the text did
not make before. For names that assembled before, the object is byte for byte the same with and
without the line; CHATVT now assembles.

**What stays open:** the fault is in the assembler (the pcc-nd500 repository), not found and not
fixed. Why a capital `L` matters was not looked up (`l` is a register of the machine). Whoever
writes assembly text by hand can still hit it.

### C4 - Three programs of the corpus are not compiled yet

`plancc -I tests/corpus/include --target 100` compiles 16 of the 19 programs of
`tests/corpus/MANIFEST`, and `nd500-as` takes the text of all 16. The other three are refused,
each with a message that names the construct; none is compiled wrongly:

| Program | Line | Source | Refused as |
|---|---|---|---|
| CHATMON | 480 | `inBuf(p + i) =: oneByte` (`BYTES : oneByte(0:0)`) | a store of a whole array or of text |
| CHATSV | 1978 | `inBuf(nameAt + i - 1) =: oneByte` | the same |
| SPLITB | 26, 52 | `IMPORT (BYTES : shrTxt)` without bounds, then `shrTxt(i)` | IMPORT of this kind of data-element; an array whose bounds are not known here |

**Not known:** what the real compiler emits for an array element stored into a one-byte BYTES,
and how it reaches an imported BYTES that has no bounds. Each needs a probe first. There is no
unit test yet that holds the corpus to "all 19 compile and assemble".

## ndlink - what the linker does not do

`ndlink` (`src/ndlink/`) stops with a message that carries the number below whenever it meets
one of these; it never guesses. Evidence and the measurements behind each entry:
`docs/ndlink/measurements.md`. "LM nnnn" is a line of the ND Linker manual ND-860289-2.

### N14 - The link information area is not written (three tests are red for it)

**Tests that fail, by design:** `ndlink_unit` case "link information size equals the real
TRAP2.DOM", and with `NDLINK_PLANC_LIB` set the two `ndlink_oracle` cases "link information".

**What is right today:** every other byte of the domain file - header, program segment, data
segment, trap area, file length - is the same as ND Linker B01 writes, and the domain runs.

**What is wrong:** the real linker writes the defined symbols to 202000H and their total size
to the header (D4H); `ndlink` writes size 0 and nothing. A domain without it cannot be
appended to or linked to by the real linker.

**Known:** the entry layout (appendix G), that the pointers are `18000000H` + file offset, that
the order is the exclusive-or of the name's bytes, ascending, and definition order within one
value, the flag byte. **Not known:** one bit of the byte after the name length, which differs
between two links for a symbol used the same way, and the 16 to 56 bytes the real linker
leaves after the end of the list. Both look like they come from how the linker keeps its table
in memory.

**How to find the cause:** read the symbol table routines of `LINKER-B01.DOM` (disassemble
it the way `nd500/planc-500-g00.asm` was made): the allocation of an entry, and what CLOSE
does to the list before it writes the size.

### N8 - A module that ends with the file, without END

The last module of the real `PLANC-LIB-F00` (LIB `FREE_P`) has no END group. The real linker
loads it and ends with the data address 4 bytes higher than the groups in the file explain;
with an END byte added to the file the 4 bytes are gone. Two small hand-made files without
END load as if END were there. The cause of the 4 bytes is not found, so `ndlink` stops.
**Effect:** a PLANC program that needs `FREE_P` cannot be linked with `ndlink`.
**How to find the cause:** trace the real linker's file reads under nd500x while it loads that
module (which bytes it is given after the last byte of the file).

### N15 - Fast load vector entry without a symbol

LM 8397 says such a module is always loaded in the first pass. ND Linker B01, with
`SPECIAL-LOAD ... LIBRARY`, did not load it (two forms tried). Plain `LOAD` not measured, nor
whether the entries after it are still read. `PLANC-LIB-F00` has no such entry.

### Points the manual leaves open, with no real file to settle them

- **N1 - MIS ADD / SUB / MUL / DIV** (LM 8412-8415): not said what the numeric field of the
  reference does, nor whether BP moves. None in PLANC-LIB, NC-LIB, CAT-LIB, COBOL-85-LIB,
  USLIB3, DEBUGGER-B.
- **N2 - REP with count 0** (LM 11005-11007, "is not repeated"): loaded once, or not at all?
- **N4 - LRF** (LM 8293): how many bytes the zero takes, and whether BP moves. (The older
  Loader Monitor manual ND-60.136.04A line 6861 says BP moves by the address length.)
- **N5 - a group that changes bytes still waiting for an undefined symbol** (ADI, a second
  REF, a load on top of them).
- **N6 - REF to a symbol defined by DDF, or DRF to one defined by DEF.**
- **N7 - a symbol defined twice.** The real linker has a "Redefinition ignored" warning
  (LM 7445); when it applies and which value stays is not measured.
- **N10 - BEG with a target machine or operating system byte** (LM 8174-8214): where they go
  in the domain header is not measured. PLANC-500 G writes neither.
- **N11 - SPECIAL-LOAD LIBRARY of a module that has no LIB group** (LM 7485, "only loads
  entries which are referred"): how the module is chosen is not measured.
- **N12 - bytes loaded above the place where the load address ends** (a module that moves PP
  or DP back): which size the real linker writes for the segment is not measured.
- **N13 - no main start address in any module**: the real linker writes such a domain
  (LM 9779); what it puts in the start address field is not measured.

### Parts not written

- **N3 - common blocks**: LIB in data mode with a size, DDF with a size in C, COBOL, FORTRAN,
  PASCAL (LM 8247, 8303-8311), and the common load address #CCLC.
- **N9 - debug information** (DBG groups, LM 8396). The debug area of the domain is empty.
- **N16 - nd500-as objects with bss, common symbols, or global symbols that are not text
  or data.** nd500-as puts bss after the data and adds the data size to its addresses;
  nd500-ld rounds between the two. No object with any of these has been taken apart, and
  our compiler writes none.
- **N17 - relocations in nd500-as objects that are one or two bytes long, or relative to
  their own place.** The format has them and nd500-ld handles them; every relocation in the
  objects looked at is four bytes and not relative.
- Not numbered, because nothing in an object file leads to them: segments other than
  number 1, free segments (`:SEG`), linking to other files, SET-TRAP-CONDITION, the
  compressed file layout, and the NRF writer of `docs/ndlink-design.md`.
