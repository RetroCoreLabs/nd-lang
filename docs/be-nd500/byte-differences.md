# ND-500: our bytes against the bytes of PLANC-500 G

Measured 2026-10-12 with the test `bytes_nd500` (`tests/bytes/bytes_nd500.c`). Until that day the
rule was "correct first, the same bytes later". The rule now is: the same bytes. This file says
where the two compilers still part ways, why, and what was done about each cause.

Evidence is named as elsewhere: `CP n.n` is a section of `code-patterns.md`, a probe name with a
line (`GEN30 line 8`) is a source line of that probe as the real listing in `tests/bytes/golden`
numbers it, an address like `0801BFD5` is a place in the real compiler
(`nd500/planc-500-g00.asm`).

## 1. The comparison

For every probe: the real compiler's object (`tests/bytes/golden/NAME.NRF`, written by the oracle,
never edited) and our object (`plancc`, then `nd500-as -L`) are each loaded alone by the loader of
`ndlink`. That gives the program bytes and the data bytes of the file as they lie in a domain. The
two sides are compared byte for byte; an address field is compared by what it points at (an offset
in the file's own program or data area, or a symbol outside the file by name and added number),
because NRF and the assembler's object format write such a field in different ways. The start
address and the names the file defines for other files are compared too. The rules, and why they
are exact, stand at the head of `tests/bytes/bytes_nd500.c`; the loader tells the test where the
fields are (`ndl_watch_fields` in `src/ndlink/link.h`).

A probe matches completely or it is open. `tests/bytes/MATCH` holds the probes that must match,
`tests/bytes/OPEN` the others, each with the cause of its first difference as a `BUGS.md` number.
The test fails when a probe of MATCH stops matching and when a probe of OPEN starts to match. No
number of differences is allowed anywhere.

`BYTES_DETAIL=all` (or one probe name) prints for every open probe the area, the offset, the bytes
of both sides, the instructions of both sides at that place and the source line.

**The final domain file.** `ndlink` fed with the real compiler's object writes the real domain
byte for byte except the link information (`BUGS.md` N14). The test uses that same loader, so a
probe that matches here gives the real program segment and data segment (the library modules that
follow are loaded at the same addresses because the lengths are equal) and the real header (it
holds the two sizes, the start address and the trap area address, which all follow from what is
compared). The link information is written for no object and stays open under N14. The real
domains are 6 MB each and are not kept as golden files.

## 2. Where it stands

132 probes: the 129 of the ND-500 run list, the new probe `be/BE43`, and the two big corpus
programs `CHATSV` and `CHAT` (their real objects were made earlier with the include files in the
SINTRAN user directory; only the objects are kept, their listings are 1.3 MB each).

| | probes |
|---|---|
| match byte for byte | 32 |
| open | 100 |

Before the fixes of this round one probe matched (`GEN04`, the smallest program).

## 3. What was fixed, and how many probes each fix turned green

A probe turns green only when its last difference is gone, so the counts are what the test showed
after each step, in the order the steps were taken.

| Fix | Where | Probes matching after it |
|---|---|---|
| start | | 1 |
| String literals and descriptors lie behind the data-elements, statement by statement: all characters of a statement, zero bytes to a multiple of four, then its descriptors (CP 1.4) | `emit.c`: `pool_text`, `pool_desc`, `pool_flush` | 1 (80 probes had their first difference in the data area before, 11 after) |
| `.align 4` was sixteen bytes, not four (section 5) | `emit.c`: `pool_flush`, `emit_data` | 1 |
| A constant or a same-size data-element is stored with one instruction: `X STZ`, `X SET1`, `X MOVE` (CP 4.1) - statements, call parameters, the device and value of OUTPUT | `emit.c`: `move_to` | 31 |
| The object says where its code and data end, and the loader takes that length (the assembler rounds both to an even length) | `emit.c`: `nd500_emit`; `link.c`: `aout_true_length` | 31, now without any allowance for a pad byte |
| Exported and imported names are cut to ten characters, an ALIAS is written in full | `emit.c`: `link_name`; `lower.c`: `alias_of` | 31 |
| The assembler is called with `-L` (section 5) | both test programs | 32 (`BE43`) |
| `a + 1 =: a`, `a - 1 =: a`, `a + x =: a` are `X INCR`, `X DECR`, `X ADD2` (CP 4.2) | `emit.c`: `gen_effect` | 32 |
| `a = 0` and `a >< 0` on a word are `W TEST a` | `emit.c`: `gen_jump` | 32 |
| No second `RET` after a closing `RETURN` | `emit.c`: `emit_unit` | 32 |

The last three took the first difference away in 13 probes; each of those has a later one.

## 4. The causes that are open

Counted by the FIRST difference of each open probe. Most probes have more than one cause, so a
cause further down the table also blocks probes counted further up.

| BUGS.md | Cause | Real compiler | Ours | Shown by | First difference in |
|---|---|---|---|---|---|
| C9 | Part results kept in the frame | works an expression out in registers; the stack demand in `INIT`/`ENTS` is the frame alone (`INIT ..,24B,..`) | keeps part results, call parameters that need code and the value of OUTPUT in temporaries of the frame, so the stack demand is 4 to 8 bytes more and loads and stores differ | `DCL04` line 8: real `R := B.10B; W SET1 R.24B; BY BMOVE ..; H WCONV t1,R.44B`, ours `H WCONV t1,W1; W1 =: B.24B; .. W MOVE B.24B,R.44B` | 39 |
| C8 | Register memory and register choice | remembers what W1..W4 and R hold, leaves loads out, stores a remembered constant again, and picks the register for a new value by "least lately used" (section 6) | always register 1, always loads | `GEN33` line 11: `W2 := g; W2 + 4B; W2 =: h`, ours the same in W1. `LEX22` line 8: `W1 =: R.44B` where ours moves `b` from memory | 18 |
| C7 | Jump forms and distances | the one-byte form when the distance fits (`C6 dd`), else the two-byte form; a backward conditional jump that is too far is turned round over a `GO` (CP 6.2) | always the two-byte form of a conditional jump and the four-byte `GO`; the assembler does not choose | `GEN15` line 6: real `IF >< GO` `C6 09`, ours `C7 00 0F` | 14 |
| C13 | Data area: three separate things | (a) a constant without a name (a set in a statement) lies with the literals of the routine that uses it; (b) the order of literals and descriptors in routines with handlers, text in the frame and array pointers; (c) a predeclared data-element (`INTEGER : later?`) lies where it is declared in full | (a) puts it among the data-elements; (b) another order; (c) lays it out at the predeclaration (the front end's layout) | (a) `BE22` line 77; (b) `BE14`, `CHATSV` (first routine with a descriptor of a module array); (c) `DCL10` line 5 | 14 |
| C10 | Instruction forms not written yet | a VAR parameter is read through `IND(B.x)`; a record component of a module record is reached through `R := address` (`W MOVE 5B,R.4B`); `W MOVE R.4B,g`; a narrow constant is cut at compile time (`300 =: r` is `BY MOVE 54B`); a narrow out-value is loaded narrow (`H1 := 7B`) | loads R and then the component; absolute address; load and store; register 1 in word size | `GEN34` line 6, `GEN22` line 17, `GEN08` line 18, `DCL38` line 12, `BE40` line 20 | 7 |
| C11 | Arithmetic on constants at compile time | `m1(5) * 2 =: a` (macro `5 + 1`) is `W MOVE 14B,a` | loads 5, adds 1, multiplies | `MAC06` line 9 | 4 |
| C12 | Shape of FOR, USING, CASE, handlers | FOR and USING set-up goes through a register (`W1 := B.30B; W1 =: B.44B`); CASE over a dense range is a jump table (`JUMPG table(W1)`); a handler or nested routine lies BEFORE the entry instruction of its routine | `W MOVE`; a chain of compares; after the entry | `GEN35` line 7, `GEN16` line 9, `GEN07` | 4 |

`tests/bytes/OPEN` has the probe-by-probe list. Two entries are less sure than the rest: for
`HST02` and `HST05` the first difference is the address in a `CALL` of a routine further on - the
code between has another length; which cause makes it so was not sorted and they stand under C7.

## 5. What `nd500-as` does that mattered

Nothing in the assembler was changed (another repository). Each point is a finding for its owner.

1. **`.align n` aligns to 2 to the power n.** Measured: a byte, `.align 2`, a byte gives
   `01 00 00 00 02`; with `.align 4` fifteen zero bytes lie between the two. Our emitter wrote
   `.align 4` and meant four bytes. Fixed in `emit.c` (`.align 2`).
2. **Text and data are rounded up to an even length** with a zero byte (`pass2.c`, `mk_header`).
   The real compiler's areas are often odd. The object now carries the labels `planc_text_end`
   and `planc_data_end` and `ndlink` loads the true length (`BUGS.md` C5).
3. **A symbol whose name starts with a capital `L` is left out of the symbol table - a global one
   too** - unless the assembler is called with `-L` (`symtab.c`: `name[0] == 'L' && !savelabels`).
   Measured with three lines: `.globl LAB` / `LAB:` is missing from the object, `XAB` and `lab`
   are there; with `-L` all three are. An exported PLANC name that starts with L was therefore
   not defined for any other object, with no message (found with `BE43`: `LONGDATANA`). The tests
   now call `nd500-as -L` (`BUGS.md` C6). The crash of `BUGS.md` C3 is about the same letter.
4. **It does not choose between the short and the long form of a jump** (CP 10). Every byte
   sequence the real compiler emitted in the probes can be written (`:b`, `:h`), but the compiler
   has to know the length of every instruction it writes to choose. That is `BUGS.md` C7.

No instruction or operand form of the real compiler was found in this round that `nd500-as`
cannot express.

## 6. The register memory of the real compiler

### Measured (CP 4.6, and the probes of this round)

- A value just stored from a register is known to be in that register: `a + 1 =: b`, then
  `b =: c` is only `W1 =: c` (`GEN30` line 8); `2+a =: b`, then `OUTPUT(1,'I8',b)` passes `W1`
  (`LEX22` line 8, `EXP01`).
- A constant stored into a data-element is remembered as that constant: `0 =: a`, then
  `OUTPUT(1,'I8',a)` is `W STZ R.44B` (`LEX38` line 10).
- The in-value of a routine is in W1 at its entry and is used from there: `@ + 1 RETURN` is
  `W1 + 1B; RET` (`GEN09` line 8), `@ =: x` with a byte in-value converts out of the register
  (`BE03` line 8).
- New values go to the registers in turn: W2 after W1 (`GEN33` line 11, `GEN11` line 7, `TRAP1`
  line 10, `GEN13` in H size).
- After an `IF ... ENDIF` and after a label values are loaded again (`GEN30` lines 12, 14).

### Read in the real compiler's code

The names are those of the domain's link information (`GIREG`, `GFREG`, `GENOP`, `GENLDEF` ...).

- `GIREG`, `0801BFD5` - "give an integer register". It reads a counter at `0800B6E0`, then looks
  at entries 4 to 7 of three tables of words: `0800B750` (not zero: the register is in use and
  may not be taken), `0800B720` (the value the counter had when the register was last given out
  or used) and `0800B6F0` (what the register holds). It takes the register that is not in use
  and has the SMALLEST stamp - the least lately used one; of equal stamps the lowest number
  (`0801BFF7`-`0801C017`). It calls `0801C087` with the register, which goes through what
  `0800B6F0` says the register holds (so that this is forgotten or saved), writes the counter
  into the register's stamp (`0801C029`) and returns the number.
- `GFREG`, `0801C037`, is the same routine for entries 8 to 11 - the four floating registers.
- So entries 4..7 are W1..W4, and "W1 and W2 in turn" is this rule: a register that was just
  used has the newest stamp and is taken last.
- The stamp of a register is also set at `080146B1`, `08019D37` and `0801A70F`; the counter
  itself is changed at `08012B19`, `0801C644`, `0801C767` and `0801C888`.
- What a register holds is cleared (`W STZ 0800B6F0(Wn)`) at more than 25 places; `080135BC`
  clears all three tables in one loop.

### Not known

- What makes the counter go up (once a statement, once an operand, once an instruction).
- Which of the clearing places belongs to which construct: a label (`GENLDEF`, `0801A0F9`), a
  jump (`GENJUMP`, `08019AE2`), a call, a store through a pointer or into an array element.
- When a register counts as in use (`0800B750`), and what `0801C087` does with a value that is
  still needed (it is long, and only its head was read).
- How a remembered constant in a data-element is recorded (it is not one of the three tables).

### What was done

Nothing of it is built. The mechanism is found, but not enough of it to build it without
guessing, and a guessed rule is not allowed. When it is built it must only ever leave out work
whose result is already there: where the real compiler's own memory is at fault (probe `BE08`),
ours follows the manual and the case stays a written difference (`BUGS.md` C8).

## 7. The 640 bytes

The note that our data area of the chat server was 640 bytes bigger than the real one could not be
found in any document, so the number itself was not re-measured. What was measured now, for
`tests/corpus/ndinsight/CHATSV.PLNC` with its include files: the real data area is 17 040 bytes
and ours is 17 040 bytes. The first 11 900 bytes - every data-element of the module - are the same
on both sides. The cause of the bigger area was the `.align 4` of section 5: every string literal
was followed by zero bytes up to a multiple of SIXTEEN. Put back into today's text (165 such
places in CHATSV) it makes the data 17 848 bytes, 808 more.

The data areas still part ways at byte 11 900, where the literals start: the real compiler's first
entry there is a descriptor of a module array, ours is the text of a literal (`BUGS.md` C13 b).
The code is 24 771 bytes in the real object and 30 530 in ours (23 per cent more).
