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
never edited) and our object (`planc`, then `nd500-as -L`) are each loaded alone by the loader of
`ndlink`. That gives the program bytes and the data bytes of the file as they lie in a domain. The
two sides are compared byte for byte; an address field is compared by what it points at (an offset
in the file's own program or data area, or a symbol outside the file by name and added number),
because NRF and the assembler's object format write such a field in different ways. The start
address and the names the file defines for other files are compared too. The rules, and why they
are exact, stand at the head of `tests/bytes/bytes_nd500.c`; the loader tells the test where the
fields are (`ndl_watch_fields` in `src/ndtools/ndlink/link.h`).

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

**After round two: 144 probes** (twelve new: `be/JMP01`-`JMP05` for the jump sizes, `be/RM01`-`RM07`
for the register memory), **66 match byte for byte, 78 are open.** What turned them green, in the
order it was built:

| Step | Where | Probes matching after it |
|---|---|---|
| start of round two | | 32 of 132 |
| the register memory (section 6), with the jump sizes (section 8) already in | `src/planc/be-nd500/regs.inc`, `jumps.c` | 48, and `RM01`-`RM06` as they were added: 54 of 144 |
| no `GO` to the label that follows directly (end of IF without ELSE, behind the loop instruction of FOR; `BUGS.md` D7) | `regs.inc`, `val_statement` | 63 |
| `a > 0` and `a < 0` on a word are `W TEST a` too (`GEN14` line 14, `JMP05` line 53) | `regs.inc`, `val_jump` | 66 |

**After round three: 160 probes** (sixteen new: `be/KF01`-`KF09` for arithmetic between
constants, `be/PT01`, `PT02` for pointers, records and array elements, `be/RM08`-`RM10` for the
questions round two left, `be/FR01`, `FR02` for FOR), **111 match byte for byte, 49 are open.**
In the order it was built:

| Step | Where | Probes matching after it |
|---|---|---|
| start of round three | | 66 of 144 |
| no `R := B.10B` before a call with only WRITE parameters; a relation as a value is a word of the frame used as storage; `:=:` in the register `GIREG` gives; a constant that does not fit is cut when it is compiled | `regs.inc` | 74 |
| arithmetic between constants is worked out when the program is compiled (9.6) | `src/planc/fe/lower.c`, `fold_constants` | 83, and `KF01`-`KF09` as they were added: 92 of 153 |
| array elements, record components through R and through pointers, `IND`, the store rule of `GSTOR` and `0801C234`, compares, FOR start values and their order, the pointer of a USING (9.2 to 9.5) | `regs.inc`; `lower.c` and `ir.h` (`ir_expr.shape`) | 104 |
| new probes `PT02`, `RM08`-`RM10`; a compared part result gives its register back with its stamp | `regs.inc`, `compared` | 108 of 160 |
| the divide without sign in the registers `GIREG` gives; a failed ASSERT's call; a constant for a STANDARD routine with one MOVE; an address as in-value straight into W1; narrow constants of operations | `regs.inc`, `emit.c` | 110 |
| `ADDR(x).c`: `R := address` as a constant | `regs.inc`, `asm_place` | 111 |

**After round four: 186 probes** (`dcl/DCL11`, and twenty-one new of this round - `be/SC01`-`SC04`,
`be/CS01`-`CS04`, `CS07`, `CS08`, `be/FR03`, `be/IP01`, `be/NW01`, `NW02`, `be/CP01`,
`be/PL01`, `dcl/AL01`, `dcl/DL01`, `dcl/FB01` - and the probes of the worker who builds
PACKED), **132 match byte for byte, 54 are open.** In the order it was built (section 10):

| Step | Where | Probes matching after it |
|---|---|---|
| start of round four | | 111 of 160 |
| data-elements written by their place (`DCL10`); set constants among the literals of the routine; one member of a set through the register memory (`DCL38`, `SC01`, `SC02`) | `emit.c`, `regs.inc`, `lower.c` | 115 |
| a register loaded with a constant is not empty (`SC04`) | `regs.inc`, `load_value` | 116 |
| data-elements declared behind a routine lie behind its literals (`DL01`; the data areas of both chat programs) | `emit.c`, `emit_data`; `ir.h` | 117 |
| CASE as a jump through a table; a set constant first in an inner block (`GEN16`, `CS02`-`CS04`, `CS07`, `FB01`) | `lower.c`, `regs.inc`, `parse.c` | 123 |
| the selector of a CASE through a register (`CS01`); a MOVE forgets "last stored with 0" (`FR03`); no RET behind a CASE no way leads out of, `FOR i IN 3:1` (`BE09`) | `lower.c`, `regs.inc` | 126 |
| imported names overlap only a name with the same loader name; a narrowing store leaves no name in the register; parameters worked out in their turn; SUB2, MUL2, DIV2 (`IP01`); the limit of a FOR through a register | `regs.inc`, `lower.c` | 129, and with the PACKED worker's probes 131 of 185 |
| a data-element of the module declared twice: the name goes on meaning the first one (`DCL11`, which had ended the compiler with a signal; `BUGS.md` C14) | `lower.c`, `lower_data` | 132 of 186 |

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

Counted by the FIRST difference of each open probe as it is after round three (2026-10-12):
every one of the 49 was read again, our instructions against the real ones in order, and its
line in `tests/bytes/OPEN` says what differs there. Most probes have more than one cause, so
a cause further down also blocks probes counted further up.

| BUGS.md | Cause | First difference in | Probes |
|---|---|---|---|
| C10 | Instruction forms not written yet: an array inside a record reached through a pointer (`LADDR` into a word of the frame); an add in place on a component; shift counts; a part of an array, a record passed on, the descriptor of a local array as parameters; a halfword at an odd place; the fill of BYTES | 14 | `GEN22`, `BE35`, `BE18`, `USE06`, `BE37`, `HST05`, `BE38`, `BE39`, `BE23`, `GEN08`, `BE26`, `GEN35`, `BE11`, `BE33` |
| C12 | Shapes: CASE as a jump table; a routine inside a routine before the entry of its outer routine; a call while a handler is in force; FOR over a list of records and the list operators; FOR that ends with an add and a compare | 11 | `GEN16`, `BE09`, `GEN07`, `BE15`, `BE13`, `BE19`, `BE41`, `BE42`, `BE20`, `FR01`, `FR02` |
| C13 | Data area: set constants without a name, the order of literals and descriptors, a predeclared data-element | 11 | `BE12`, `BE14`, `BE17`, `BE21`, `BE22`, `BE27`, `DCL10`, `DCL38`, `USE01`, `CHATSV`, `CHAT` |
| C8 | Register memory: two written differences that stay (`RM07`, `PT01`); three places where ours clears the rest of a register and the real compiler does not (`BE06`, `BE36`, `BE40` - not settled); statements the old code still writes in register 1 (`BE16`, `BE24`, `BE29`) | 8 | |
| C9 | A call inside the value of an OUTPUT (FREES is moved up and back); `GEN03` (8 bytes of stack demand, cause not found) | 4 | `BE01`, `DCL30`, `BE28`, `GEN03` |
| C11 | The index of a two-dimensional array with constant indexes | 1 | `BE10` |
| C7 | Jumps | 0 | |

Less sure than the rest: the eleven C13 lines and `BE20`, `BE12`, `BE28` were sorted from the
first difference alone, without reading the whole routine.

**After round four** (2026-10-12; 54 open of 186 - the table above is the state before it).
The eleven C13 probes were read in order: three were set constants (`BE21`, `BE22`, `DCL38`),
two were layout (`DCL10`, `USE01`), two were the order of data-elements and literals (the
chat programs), and four were not data causes at all - the data differed because the CODE
keeps a descriptor in the data area where the real compiler builds it by instructions
(`BE12`, `BE14`, `BE17`, `BE27`: now under C10).

| BUGS.md | Cause | Probes |
|---|---|---|
| C10 (22) | a whole array or a part of one as a parameter - the descriptor built in the parameter block (`BE12`, `BE17`, `CP01`, `BE23`, `GEN08`, `GEN35`); text into BYTES of the frame, a text move through a descriptor, SFILL (`BE14`, `BE27`, `BE33`); an array inside a record behind a pointer, a component of an element of an array of records (`GEN22`, `BE35`, `AL01`); add in place on a component (`BE18`, `USE06`); shift counts (`BE37`, `BE38`, `BE39`, `HST05`); a record parameter passed on (`BE26`); a halfword at an odd place (`BE11`); `x + 0` as an operand (`NW02`); `PKR06` (the PACKED worker's) | |
| C12 (11) | a routine inside a routine before the entry of its outer routine (`GEN07`, `BE15`); a call while a handler is in force (`BE13`); FOR over a list and the list operators (`BE19`, `BE41`, `BE42`); FOR that ends with an add and a compare - a limit of another size, a variable of a range type or of an enumeration (`FR01`, `FR02`, `BE21`); `BE20`; `CS08` (a written difference) | |
| C8 (11) | written differences that stay: `RM07`, `PT01`, `PL01`, `NW01`, `BE40`, and the mask in front of a CASE jump (`CHAT`); the narrow in-value to be cut at the call (`BE06`); the narrow divide (`BE36`, the owner's to decide); statements the old code writes in register 1 (`BE16`, `BE24`, `BE29`) | |
| C9 (7) | a call inside the value of an OUTPUT (`BE01`, `BE28`, `DCL30`); stack demand (`GEN03`, `USE01`, `BE22`, `CHATSV`) | |
| C13 (2) | a set type of more than 256 members (`SC03`, warned about by both compilers); `PKA02` (the PACKED worker's) | |
| C11 (1) | the index of a two-dimensional array with constant indexes (`BE10`) | |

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
- The tables have twelve entries each (`0800B6F0`..`0800B71F`, `0800B720`..`0800B74F`,
  `0800B750`..`0800B77F`). Entry 0 is "the data-element last given the value 0", entry 1 "the
  data-element last given the value 1" (see GSTOR below), entry 2 was not seen in use, entry 3
  is the register R (`R :=` is written for register number 3 at `0801A6A1`), 4..7 are W1..W4,
  8..11 the floating registers.

Second reading, 2026-10-12. Every place that touches the tables was listed by a search and
then read from the `ents` of its routine; what was only inferred says so.

**The tree node.** The code generator works on nodes of 1E (hex) bytes (`CTREENODE`,
`08012949`, copies 1E bytes of one node over another and keeps the word at 0):

| Offset | Content |
|---|---|
| 0 | link |
| 4 | a word of bit fields; the two used here are KIND (`GETBF .4,18,4`) and CLASS (`GETBF .4,1C,4`). CLASS is not zero only in a symbol or type entry (8, 9, A, C, 5, 6 are type classes read by `0801A533`); a tree node has CLASS 0 |
| 5 | bits; bit 2 = "a plain operand that can stand in an instruction" (read at `080161D2`, `0801629E`) |
| 6 | the symbol the operand is (a data-element, a temporary of the frame, a constant); 0 when the value exists only in a register |
| A | the type entry (its size in bytes at offset 24) |
| E, 12, 16 | left, right and third operand |

KIND 0 with nothing at E is a leaf: a symbol at offset 6, or (offset 6 zero) a value that lives
in a register. KIND 7 goes through the operand at E (a pointer), KIND 8 has an index at 12,
KIND 6 is an address made by `SAVRG`, KIND C a store whose value goes nowhere (`08016127`).
The symbol kind is `GETBF sym.4,0,7`: 2 is a constant with its value at offset 18
(`08014527`), 4 a data-element; `GETBF sym.24,1E,2` = 1 is a place in the frame with its
offset at 20.

**The stamp is a code position.** `0800B6E0` is raised together with the location counter
`0800B6D8` by the three routines that write object bytes (`XBRF` `0801C624`-`0801C644`,
`XXBRF` `0801C767`, `XDRI` `0801C888`), by the table `0800B874` indexed with the control
number: control 88+n (hex) adds n, so the counter is the number of bytes written. `GENBEG`
(`08012B19`) sets it to 0 once for a module. Only the order of stamps matters. Two registers
have the same stamp only when no byte was written between, and a cleared stamp is 0.

**"Is it in a register" - `0801A4E8`.** The key of an operand is its symbol (offset 6) when it
is a leaf with a symbol, else the node itself. Entries 4 to 11 of `0800B6F0` are compared with
the key and with the node (`0801A519`, `0801A522`); the first that fits is the answer, 0 for
none. So "what a register holds" is one pointer: a symbol (a data-element, a temporary, a
constant) or a tree node (the result of an operation).

**Load into a register - `0801A5D7`** (operand, wanted register or 0):
1. Already in a register, and none or that one is wanted: nothing is written, the register's
   stamp is set to the counter (`0801A70F`) and the register is the answer. A use renews the
   stamp.
2. Else the register is the wanted one, or `GFREG` for type numbers 3 and 4 and `GIREG` for
   the rest (`0801A60F`-`0801A622`). The type number comes from `0801A533` (size 1, 2, 4 gives
   0, 1, 2 by the table `0800B780`).
3. The load is written by `ASSM` with the operation `0800B028`(type) + register (04 BY, 08 H,
   0C W), or 18 (`R :=`) for register 3.
4. `0800B6F0`(register) becomes the symbol for a leaf with a symbol (`0801A6F1`), else the
   node, and the node is turned into a register value (KIND 0, offsets 6, E, 16 zero,
   `0801A6FB`-`0801A708`). The stamp is set AFTER the load is written (`0801A70F`).

**Give a register - `GIREG`** is as above; it calls `SAVRG` for the register it picked and
stamps it BEFORE anything is written with it (`0801C029`).

**`SAVRG`, `0801C087`** (register): always ends with entry and stamp of the register zero
(`0801C1EF`, `0801C1F7`; an empty register only loses its stamp). Before that, when the
register holds a tree node with no symbol (offset 6 zero, CLASS 0, KIND not C) - a part result
that is still waiting - it writes a store of the register into a new temporary of the frame
(`0801C1FE` gets the temporary and forgets every register that still names it; the store is
`0800B040`(type) + register, written at `0801C1C9`), marks the temporary as taken (bit 12 of
its offset 8), and turns the node into a leaf with that temporary as its symbol
(`0801C1D8`-`0801C1E8`). So a part result goes to the frame ONLY when its register is needed
for something else or a call comes. A register that holds a symbol is just forgotten. (A
text value whose address is in W1 gets a block move, `0801C13F`-`0801C1A3`; not followed.)

**An operand in an instruction - `ASSM`, `0801AF75`** (operand, operation):
- The operand is in a register and the operation is not one that writes to its operand
  (tables `0800B0C8`, `0800B0E0`): the register is written in place of the operand (operand
  byte D0 + register, `0801B0E6`), and when the operation is a load into that same register
  NOTHING is written (`0801B0D3`-`0801B0E3`). Afterwards the entry is cleared if it held a
  tree node (a part result is used once, `0801B114`-`0801B123`); a symbol stays.
- The same search is made for a symbol handed over directly (`0801B0C4`-`0801B0CA`), but not
  when the operation is a store, a clear or an address operation (tables `0800B040`,
  `0800B058`, `0800B0C8`, `0801B086`-`0801B0AC`): a destination is always written as storage.
- With an operation that writes to its operand and the operand in a register, `SAVRG` is
  called for that register first (`0801AFEF`-`0801AFF7`).

**An operation - `GADD` `08016660` and its like.** Read in full: `GADD`. For `+` the operands
change places when the RIGHT one is in a register (`08016683`-`08016693`); the left is loaded
by `0801A5D7` with no wanted register; `Wn + right` is written by `ASSM` with the operation
`0800B1C8`(type) + register; then the entry of the register is the operation's node
(`080166C3`) and the node becomes a register value. The stamp is NOT set again after the
operation - it is the one of the load. Inferred from their last table write only (each ends
with "entry := the node"): `GSUB`, `GMULT`, `GDIV`, `GUMIN`, `GMOD`, `GABS`, `GENCNV`, `IAND`,
`IOR`, `IXOR`, `GNOT`, `GSHIFT`, `GSUCC`, `GSIZE`, `GINDEX`, `GENBOOL`. `GMOD` and `GDIV` call
`GIREG` for more registers (`08016AD1`-`08016AFC`, `0801695D`).

**A store - `GSTOR`, `08015FE1`** (source at E, destination at 12):
1. Same symbol and same operand on both sides: nothing (`08015FFC`-`08016016`).
2. The register that holds the DESTINATION (the first one `0801A4E8` finds) is forgotten,
   entry and stamp (`08016155`-`0801616D`).
3. Source is the constant 0, or its key is in entry 0, and the destination is a plain
   operand: `X STZ destination` (`080161AF`-`080161EA`). The same with 1 and entry 1:
   `X SET1` (`0801621D`-`08016259`).
4. Else, when the source is NOT in a register, the destination is a plain operand and the
   sizes allow it: one `MOVE`/conversion from the table `0800B478`(destination type * 6 +
   source type) (`0801627F`-`080162EA`). Then every register that holds the destination, and
   entry 0, 1 and 3 if they name it, are forgotten (`080162F1`-`08016353`). Nothing new is
   remembered.
5. Else the source is brought into a register (`0801A5D7`; W1 or the first floating register
   is forced when the store's value is wanted and goes nowhere else, `0801639A`-`080163F6`),
   the register is marked in use while the destination operand is written
   (`08016435`-`08016457`), and `Xn =: destination` is written.
6. The end, for 3 and 5 (`0801645D`-`080164CE`): when the destination is a leaf with a
   symbol, the entry (0, 1 or the register) becomes the DESTINATION symbol (`080164A6`) and
   every other entry 0..11 that holds the same symbol is cleared. So after `a + 1 =: b` W1
   holds `b`, not the sum; after `0 =: a` entry 0 holds `a` - one data-element only, the last
   one. When the destination is not such a leaf (an array element, through a pointer) the
   entry keeps what the load put there: the source symbol or the node.
7. A store whose destination is KIND C: the entry is cleared (`080164DB`-`080164FF`).

**A new statement - `GENSTAT`, `08014319`:** every temporary of the frame is given back
(bit 12 cleared along the list at `08008F38`), and every entry 0..11 that holds a tree node
is cleared; entries that hold a symbol stay, and no stamp is touched (`08014348`-`08014368`).

**A jump and a label.**
- The routine at `08014568` keeps the entries for a label: the first jump to a label copies
  all twelve entries into a record hung on the label (offset 1C of the label, the entries
  from offset 8 of the record); every later jump clears those of the record that differ from
  the entries now (`08014598`-`080145A3`). Labels with bit 8 or bit 1 of their byte 9 get no
  record. It is called for an unconditional jump (`GENJUMP`, `08019B79`) and for the jump of
  a relation (`GENRLOP`, `08018DE1`) and from nowhere else.
- `GENJUMP` also notes the position behind the jump in `0800B6DC` (`08019BA1`).
- A label is defined (`GENLDEF`, `0801A0F9`): no record (no jump to it yet - a label jumped
  to from behind, a loop head) - all three tables are cleared (`0801A188`-`0801A19E`). With a
  record: every "in use" mark is cleared and every entry that differs from the record is
  cleared with its stamp (`0801A11D`-`0801A144`); and when the label stands right behind an
  unconditional jump (`0800B6D8` = `0800B6DC`, so it is not reached from above) the entries
  are taken from the record whole and each one that is not zero is stamped with the position
  (`0801A148`-`0801A182`).
- `GENRLOP` forgets, after the compare is written, a register that held an operand with no
  symbol (`08018CFE`-`08018D34`).

**A call - `GCALL`, `08019D12`:** `SAVRG` for every register 4..11 (a waiting part result goes
to the frame, everything else is forgotten), then W1 is stamped (`08019D37`). Entry 3 (R) and
entries 0 and 1 are not touched here.

**All other clearing places.**

| Where | Routine | What |
|---|---|---|
| `080135BC` | `GENTER`, entry of a routine | all three tables, 0..11 |
| `08013F4A` | `GENLOCENTE` | entries and stamps, 0..11 |
| `08013CDE`, `080140DB` | `GENERET`, `LOCNRET` | the value is loaded into W1 (wanted register 4), then entry 4 is cleared |
| `08014456` | `GENON`, start of a handler | W1 is stored into ERRCODE and entry 4 becomes the ERRCODE symbol `080115B0` |
| `0801430E` | `EXPANDING` | every tree node entry: saved by `SAVRG` or cleared, by its parameter |
| `08019BFB` | `GENJPL` (a jump through a table) | entries and stamps, 0..11 |
| `08019C9A`, `08019D01` | `GENFOR`, `GENFEND` | entries and stamps, 0..11 |
| `08018E70` | `GENLOOP` | the entry that holds the data-element of the loop (inferred from the compare at `08018E67`) |
| `080146BD`-`0801472A` | the routine at `080145D8` (base of a component) | R: entry 3 holds the pointer symbol R was loaded from; the same pointer again writes no `R :=`; a pointer that is in W1..W4 is used from there and the stamp of that register renewed (`080146B1`) |

**In use (`0800B750`).** Set and cleared in pairs around the writing of another operand:
`GSTOR` `08016435`/`08016457` (the value register while the destination is written),
`GENRLOP` `08018C0F`/`08018CF8` (read), `0801853F`/`080185D3` (address only). Read only as
addresses, not followed: `GENDELOP` `0801550D`/`08015639`, `08015BB3`/`08015BFC`; `GENARRP`
`0801737E`/`08017456`; `GENNEW` `08017927`/`08017F28`; `BITSET` `080191F8`/`0801933A`;
`0801BD83`/`0801BD9D`. `GENLDEF` clears all of them.

### Not known

(Answered in round three, see section 9: the constant question - no, `RM08`; R and entries 0
and 1 at a call - forgotten, `RM10`; `GENRLOP`, the operand routines, `GENARRP`, `GINDEX` and
the store's test routine were read. Still not read: `GENNEW`, `GLIST`, `BITSET`, `GSWAP`,
`GDIV`, `GMOD`, the rest of `PACKS` and of `GENDELOP`.)

- Whether two uses of the same constant meet in ONE constant symbol (then `W1 := 5` makes a
  later 5 come out of W1). `GENCONST` (`08012C4E`) was not read. A probe settles it.
- How the in-value of a routine is known to be in W1 (`GENTER` clears the tables and writes
  no entry itself; the place that does was not found).
- What is in entry 4 after a call returns a value (the caller of `GCALL` was not read), and
  whether R (entry 3) is forgotten at a call - `GCALL` does not do it; the listings load R
  again before every call.
- `GENDELOP` (`080148E0`, `08014DF4`), `GENARRP`, `GENNEW`, `GLIST`, `PACKS`, `BITSET`,
  `GSWAP`, the three operand routines `0801A71B`, `0801AAFE`, `0801ACCE` (through a pointer,
  indexed) and all of `GENRLOP` before its end were not read; their table writes are known by
  address only.
- Why `0801A5D7` leaves out `SAVRG` for a wanted register when the operand is indexed or
  goes through a pointer held in ANOTHER register (`0801A656`-`0801A693`).
- The text-value case of `SAVRG` and `GSTOR` (`0801C13F`, `080160CB`).

### Measured in round two: the probes `be/RM01` to `be/RM07`

Each probe varies one thing; the listings are in `tests/bytes/golden`.

| Probe | What was varied | What the real compiler wrote | Rule it settles |
|---|---|---|---|
| `RM01` | `a+1 =: b; b =: c; c =: d; b =: e` | `W1 =: c`, `W1 =: d`, then `W MOVE b,e` | a register holds ONE data-element: the one last stored from it |
| `RM02` | `5 =: b` while W1 holds b, then a new value | the new value goes to W1 again, `b =: e` is a `W MOVE` | a store into a data-element forgets the register that held it AND clears its stamp |
| `RM03` | a store of a held data-element in THEN, in ELSE, after ENDIF | `W1 =: c` in THEN, `W1 =: d` in ELSE, `W MOVE` after ENDIF | a jump hands its label what the registers hold; a label behind a `GO` takes that; a label that code also falls into keeps only what is the same |
| `RM04` | the same inside and after `DO WHILE` | `W MOVE` everywhere | nothing is known at a label that is only reached from further down |
| `RM05` | a call between, and `0 =: g` before it | `W MOVE b,c`, `W MOVE g,d`; the next value goes to W2 | a call forgets every register and "last stored with 0"; W1 is stamped at the call |
| `RM06` | four values in W1..W4, then `b =: f`, then a fifth | `W1 =: f`, the fifth value goes to W2 | using a register as the source of a store renews its stamp |
| `RM07` | `0 =: d; ++ d; d =: e` and `7 =: f; f + 1 =: f; f =: g` | `W STZ e` (!), `W MOVE f,g` | only the constants 0 and 1 are remembered; `INCR` does not forget them - a FAULT: the real program prints 19, the manual gives 20 |

Also measured on probes that were there: `LEX13`, `DCL67` - after `1 =: a`, `OUTPUT(1,'I8',a)`
passes `a` with a `W MOVE`: the device `1` (`W SET1 R.24B:S`) came between, and a `SET1` into a
parameter slot leaves entry 1 naming the constant, not `a`. With `0 =: a` the same statement
passes `a` with `W STZ` (`LEX38`).

### What is built (round two)

The mechanism is in `src/planc/be-nd500/regs.inc` (part of `emit.c`), with a comment block at each
rule that names the address it was read at and the probe that shows it:

| Real compiler | Ours | What it does |
|---|---|---|
| the three tables, entries 0, 1, 3, 4..7 | `struct regmem` | what each register holds, its stamp, in use |
| counter `0800B6E0` (bytes written) | `emitter.pos` (instructions written) | only the order is used, and that is the same |
| `GIREG` `0801BFD5` | `giveout` | smallest stamp of those not in use, lowest number on a tie |
| `SAVRG` `0801C087` | `savrg` | a part result goes into a frame temporary, a data-element is forgotten |
| load `0801A5D7` | `load_value` | no load when the value is in a register; the stamp is renewed |
| `ASSM` `0801AF75` | `src_text`, `consume` | a source operand in a register is written as the register |
| `GADD` `08016660` | `val_binary` | operands change places when the right one is in a register |
| `GSTOR` `08015FE1` | `val_store`, `param_store` | rules a to e, and what a store forgets |
| `GCALL` `08019D12` | `call_clobber`, `call_done` | part results into the frame before a call, everything forgotten |
| `08014568`, `GENLDEF` `0801A0F9` | `jump_note`, `label_define` | what is known at a label |
| `GENSTAT` `08014319` | `statement_begin` | part results and their temporaries end with the statement |
| `GENTER`, `GENERET`, `GENON`, `GENLOOP` | `routine_begin`, `val_statement`, `gen_statement` | entry, RETURN, handler entry, loop index |

It writes: stores into data-elements, `+ - * / MOD ** AND OR XOR`, `-x`, `ABS`, `NOT`, `SHIFT`,
widening and narrowing, relations in `IF`/`WHILE`, calls of ordinary routines with their
parameters and in-value, `OUTPUT`, `RETURN`, labels and jumps. Array elements, storage behind
pointers, sets, text, lists, routine pointers, `STANDARD` and nested routines are still written
by the old code, between two fences (`fence`, `gen_statement` in `emit.c`): before it every
part result is saved and everything is forgotten, after it everything is forgotten again.

Where ours is NOT the real compiler, on purpose (it must never change what a program
computes):

- `RM07`: every write to a data-element forgets "last stored with 0 / 1" (`write_note`); the
  real compiler does not for `INCR`. `RM07` is on the open list as a written difference.
- `BE08`: a register counts as a narrow data-element widened only while the rest of it is
  known to be zero (`zext`, `make_clean`); the real compiler takes the whole register.
- A label that is reached both from above and from further down is cleared (`back`); what
  the real compiler does there is not measured.
- Entry 1 is forgotten at a call. For entry 0 and R that is measured (`RM05`, `GEN05`), for
  entry 1 it is not; a routine that is called may store into any data-element.

Round two listed as not built: a constant looked up in a register (measured since: the real
compiler does not do it either, `RM08`) and `X COMP2 Wn,operand` (measured since: it is
`Wn COMP operand`, built, `RM09`). What is left is the forms the old code writes.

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

## 8. Jump sizes

Measured and built 2026-10-12. `BUGS.md` C7.

### The rule

Every jump (`GO`, `IF rel GO`, `LOOPI`, `LOOPD`) has a form with a one-byte distance and one with
a two-byte distance. PLANC-500 G does not pick "the short one when the distance fits":

| Jump | One-byte form when | Two-byte form from |
|---|---|---|
| forward | the label comes within 127 bytes of the start of the jump, counted while this jump and every jump after it still have the two-byte form. A plain IF over n bytes: n up to 124, distance 126 | n = 125 - a distance of 127, which would fit in a byte |
| backward | the label lies at most 127 bytes before the start of the jump: distance down to -127 | -128, which would fit in a byte |
| `LOOPI`, `LOOPD` | the same as a backward jump; the distance counts from the first byte of the loop instruction | -128 |

Order matters. The jumps are decided one after the other in the order they stand, each one when
127 bytes of code have been made behind it or when the routine ends. A jump inside a forward jump
is still in the two-byte form when the outer one is decided, so an outer jump can end up in the
two-byte form with a distance of 127 (probe JMP03, routine `n128`). Nothing is widened in rounds
and nothing is ever made longer again: a jump starts long and may be made short once.

The four-byte `GO` (`C2`) is never written; the long form of `GO` is `C1` with two bytes.

A forward jump in the two-byte form is written with the distance 1 and corrected later in the
object (`FMO`, then `ADI` with two bytes: GEN27, `C7 00 01` plus `00 91`). That is why the real
listing prints `IF >< GO 1B` for such a jump. The size is final when the jump is written; only
the distance comes later. (Section 6.2 of `code-patterns.md` said no patch group touches a jump;
that holds for the size.)

### Where it is in the real compiler

The code is not written to the object when it is made. Its pieces go into a list, and the list
is two windows of at most 127 bytes each:

| Address | What |
|---|---|
| `0800B6C4`, `0800B6C8`, `0800B6CC` | list pointers: first piece of the behind window, first piece of the ahead window (the middle), the piece made last |
| `0800B6D0`, `0800B6D4`, `0800B6D8` | the byte positions of the same three places |
| `0800B874` | table: the length of a piece by its kind. `89`..`8F` are 1..7 bytes, an address piece 4, a jump mark `E0`, a label mark `E8` and a decided long jump `F0` are 0. (Read from the data part of the domain, at file offset 27000 hex + B874 hex.) |
| `0801C521`, `0801C68B`, `0801C7AE` | put a piece at the end, add its length to `0800B6D8` (and to the counter `0800B6E0` of the register memory, section 6), then call `0801CED3` while the ahead window is longer than 127 bytes (`W1 COMP 177B; IF <= GO` at `0801C67C`) |
| `0801CED3` | moves ONE piece from the ahead window to the behind window. First it writes pieces out of the behind window while that is longer than 127 bytes (`0801CED9`-`0801CEF1`, through `0801C9E4`). A label mark at the middle: the short jumps to it that wait in the behind window get their distance (`0801CF08`-`0801CF65`). A jump mark at the middle: (a) the label is looked for among the pieces ahead, the last piece left out (`0801CF71`-`0801CFE8`) - found: one-byte form, `0800B6D8` goes down by one (`0801CF97`); (b) else it is looked for in the behind window (`0801CFEA`-`0801D089`) - found: one-byte form, distance filled in; (c) else the mark becomes `F0`, the two-byte form for good (`0801D08C`) |
| `0801C9E4` | writes the oldest piece out. A long jump whose label is already placed gets its distance here (`0801CA1F`-`0801CA62`); one whose label is not yet placed is put on the label's list to be corrected later (`0801CA67` on) |
| `0801C968` | empties both windows: every piece goes through `0801CED3` with no test of the 127 bytes, then out. Called from two places of the code generator (`08013D3F`, `08014157`, each right after a piece of kind `70` is made) and twice from the main program. That those two places are the end of a routine and of a module was not read; the probes show that the windows are not emptied between a jump and its label |
| `08019AE2` (`GENJUMP`) | makes a `GO`: a jump mark `E0` with the label, a one-byte piece (the opcode), a two-byte piece (the distance) - always the long form first |

### The probes

`tests/oracle/be/JMP01` to `JMP05`, real listings in `tests/bytes/golden`. The statements between
a jump and its label are `c =: b` (7 bytes), `++ b` (6) and `40 =: b` (8), so that every length
can be made.

| Probe | What | Real result |
|---|---|---|
| JMP01 | `IF a = 1 THEN` n bytes `ENDIF`, n = 123, 124, 125, 126 | distances 125, 126 one-byte; 128, 129 two-byte |
| JMP02 | a label, n bytes, `IF a = 1 THEN GO label ENDIF`, n = 117..120 | the `GO` back: -126, -127 one-byte; -128, -129 two-byte |
| JMP03 | an IF inside an IF, outer distance with both jumps long = 127, 128, 129 | one-byte (125); two-byte with final distance 127; two-byte |
| JMP03 | `IF .. THEN 2 =: b ELSE` n bytes `ENDIF`, n = 124, 125 | the `GO` over the ELSE part: 126 one-byte, 128 two-byte |
| JMP04 | `FOR a IN 1:2 DO` n bytes `ENDFOR`, n = 119..128; the same with `REVERSE` | `W LOOPI` and `W LOOPD`: -119..-127 one-byte, -128 two-byte |
| JMP05 | an IF over two calls and 110 / 111 bytes | 126 one-byte, 128 two-byte: a `CALL` between changes nothing |
| JMP05 | `DO WHILE a < 0` n bytes `ENDDO`, n = 118, 119, 121, 122 | jump out 122, 123, 126 one-byte, 128 two-byte; `GO` back -126, -127 one-byte, -129, -131 two-byte |

The method was also run, as written above, over the 491 jumps of the 132 real listings that
were there before these probes; it gives the real form for every one of them.

### How it is built

`src/planc/be-nd500/jumps.c`, a pass over the finished assembly text, called once at the end of
`nd500_emit` (`emit.c`). It works out the length in bytes of every instruction line - opcode
length and the data type of each operand from tables in which every row was assembled with
`nd500-as`, operand lengths from the way the operand is written - and then runs the two windows
over the lines exactly as above: add a line, move lines through the middle while the ahead
window is longer than 127 bytes, decide a jump when it is at the middle, empty the windows at the
end. Then it writes `:b` or `:h` on every jump. A line it cannot size stops the compiler with
the line in the message.

Tests: `tests/unit/test_jumps_nd500.c` builds the instructions of the JMP probes and expects the
real forms; `tests/bytes/lengths_nd500.c` (ctest `bytes_nd500_lengths`) compiles every probe of
the two lists and compares the offset the pass counts for every label with the value `nd500-as`
gave it.

### What is left

- The JMP probes do not match yet, for another cause: ours writes a `GO` at the end of an IF
  without ELSE (`BUGS.md` D7) and behind the `LOOPI` of a FOR (C12), which the real compiler does
  not have. With those in the text the distances differ, so the pass - rightly, for our text -
  picks other forms.
- A jump over more than 32767 bytes: not measured, refused.
- What the first lines of `GENJUMP` do (`08019AEA`-`08019B0D`: when the piece made last is of
  kind `3A` and two bits of the label are clear, that piece is taken out and put back behind the
  jump as kind `FA`) was not worked out. No probe showed an effect on the bytes.
- Where the two windows are emptied (`0801C968`, called at `08013D3F` and `08014157`): by the
  name list of the domain the first address lies in `GENDROUTIN` (`08013D0D`, the end of a
  routine) and the second in `GENLEND` (`08014139`). What `GENLEND` ends was not read. It is
  not the end of a handler or of the body of a FOR over a list: the real `GO` around those is in
  the one-byte form (`BE13` at 136B, 314B, 340B; `BE09` at 1451B), which it could not be if the
  windows were emptied before its label is placed. For the bytes it cannot matter whether the
  windows are emptied at the end of a routine or only at the end of the file: a jump is decided
  from the jumps BEHIND it that are still long, and its label always lies in its own routine
  (the note at the head of `jumps.c`).

## 9. Round three: places that need a register, the store rule, compares, constants

Read 2026-10-12 in `nd500/planc-500-g00.asm`, then measured with the probes `be/PT01`, `PT02`,
`RM08`-`RM10`, `FR01`, `FR02`, `KF01`-`KF09` (listings in `tests/bytes/golden`). Everything
below is built in `src/planc/be-nd500/regs.inc` unless it says otherwise; the comment block at each
rule there names the same addresses and probes.

### 9.1 Corrections to section 6

- Bit 2 of byte 5 of a node (bit 11 hex of the word at offset 4) is NOT "a plain operand". It
  is set on the DESTINATION of every store the parser builds (`0801159D`, in the routine at
  `0801157F`; callers `080097DA`, `08009EC5`, `0800D4F2`, `0800D5B8` and `STORC` `0800E3FD`) and
  on a relation whose value is wanted (`0801184B`). `GSTOR` needs it for STZ, SET1 and MOVE; one
  store is built without it (`08012352`) and is always load and store.
- `GINDEX` (`08019362`) does not index: it reads one word of an array descriptor into a
  register (`MININDEX`, `MAXINDEX`). `GENARRP` (`080171C4`) builds a descriptor in the frame.
  `0801A71B` is "the address of an operand" (`Xn LADDR`), `0801AAFE` "through a pointer",
  `0801ACCE` "indexed". `ASSM` picks one by the KIND of the node (table `0800C254`).
- The FOR head is not in the code generator. The parser (`0800DB70`) builds it from ordinary
  stores and relations; `GENFOR`/`GENFEND`/`GENJPL` only make the body of a FOR over a list
  (`ENTD; L =: slot`, `JUMPG slot`, `CALL label`).

### 9.2 The operand of an array element, a component, IND

| Source | Operand | Read at | Probe |
|---|---|---|---|
| `a(i)`, array of the module | index into a register (the one it is in, else `GIREG`), then `a(Wn)` | `0801AE18`, `0801AE4E` | `PT02` 27-30 |
| `a(3)` | the constant is loaded too: `W1 := 3B; W MOVE a(W1),x` | no test for a constant in `0801ACCE` | `DCL15` 8, `RM08` 10 |
| array in the frame | `B.d(Wn)` | `0801A3A0` | `PT02` 14-16 |
| array parameter (descriptor in the frame) | `IND(B.d)(Wn)` | `0801A419` | `GEN08` 12 |
| array pointer of the module | `W MOVE ap,B.t`, then `IND(B.t)(Wn)`; the address before the index | `0801AD6D`-`0801AE04` | `BE20` |
| array inside a module record | `Wm LADDR R.off; Wm =: B.t`, then `IND(B.t)(Wn)` | `0801A915`-`0801A987` | `GEN22` 21 |
| `rec.x`, record of the module | `R := address of rec` unless R holds it (entry 3), then `R.off` | `080145D8`: `080146C9`-`080146F5` | `PT02` 22-24 |
| `p.x`, p held in W1..W4 | `Wn.off`, stamp renewed; with offset 0 and p in the frame `IND(B.p)` | `080146A1`, `0801B565`-`0801B61E` | `USE02` 17, `GEN22` 25 |
| `p.x`, p not in a register | `R := p` unless R holds p, then `R.off` | `080146D2` | `BE26` |
| `IND(p)`, VAR parameter, p in the frame | `IND(B.p)` always | `0801AB95` | `GEN34` 6 |
| `IND(p)`, p of the module | `R := p` (`R := Wn` when a register holds p), `R.0B`; R is forgotten | `0801AC08`-`0801AC5F` | `PT01` 10, 14 |

An index or pointer that is an operation is worked out where the place stands in the statement
(the tree walker, `080116EF`), not where the operand is written; a data-element loaded as an
index stays known in its register, a part result is used up (`0801AF19`). A lower bound is
never subtracted by code: it is in the address.

### 9.3 When a store is ONE instruction (GSTOR, `08015FE1`, and its test routine `0801C234`)

In this order: same data-element on both sides - nothing; `X STZ` / `X SET1` when the source is
the constant 0 / 1 or the data-element entry 0 / 1 names, into ANY kind of place
(`080161A2`, `08016210`); `X MOVE` when all of these hold (`0801627F`-`080162EA`), else the
source comes into a register and `Xn =: place` is written:

- the source is not in a register and is not an address node (KIND 6);
- the source is at least as wide as the place, or its type has a sign (then the instruction is
  a conversion: table `0800B478`);
- `0801C234`: the source is a leaf (a constant, a data-element, a component) or an element
  whose array and index are leaves; the destination is a leaf, a component whose record is a
  leaf or ONE pointer that is a leaf, or such an element;
- not two elements (`0801C31B`); not two operands "with a base" (offset E set: components, the
  word a relation leaves its value in, and every parameter slot, `0801C368`); not an element of
  an array inside a record as destination (`0801C377`).

For a MOVE the destination's index and base are loaded before the source is written
(`0801C38A`-`0801C3FD`; `PT02` line 27: `W4 := i; R := r1; W MOVE R.0B,ia(W4)`). A parameter
goes through the same routine (`STORC` `0800E3CC`, then the walker, then `GSTOR`, its only
caller).

What this explains, each measured: `W MOVE B.24B,f` for `a = b =: f` but `W2 := B.24B;
W2 =: R.44B` for `OUTPUT(1,'B8',a < b)` (`GEN14` 7, `BE07` 91); `R := rec; W1 := R.4B;
R := B.10B; W1 =: R.44B` for a component as a parameter (`DCL13` 10); no MOVE into or out of
`IND(B.24B)(W2)` (`GEN08` 12, 27) and into `IND(p)` (`PT01` 10).

### 9.4 Compares (GENRLOP, `08018193`)

- right operand the constant 0, in a word: `W TEST left` for ALL six relations
  (`08018C2E`-`08018C7E`; `RM09` 14-16); a narrow left operand is widened first - `BY WCONV
  b1,W2; W TEST W2`, for a value that is never negative `BY2 := u1; W TEST W2` (`RM09` 17-20;
  done in `src/planc/fe/lower.c`, `relation`);
- else the left operand is in a register: `Xn COMP right` (`08018C87`; `RM09` 10) - also for a
  data-element a register holds, so `X COMP2 Wn,operand` is never written;
- else `X COMP2 left,right`, the right one as its register if a register holds it (`RM09` 12).
- A relation as a value: `X STZ temp` at the start, `X SET1 temp` at the end, both written
  directly (`080181BD`, `08018E0F`), the label without `GENLDEF`; entries 0 and 1 are not
  touched. `GENBOOL` (`08018FD8`) returns at once for it.

### 9.5 FOR

Built by the parser from stores and relations (9.1). Measured (`FR01`, `FR02`, `GEN18`, `GEN35`):

- the start value is stored FIRST, then the limit is worked out (`FR01` 21, at 331B to 356B).
  `src/planc/fe/layout.inc` had this the other way round for the ND-500, from a reading of the
  listing's text order; with a limit that reads the control variable the program computed
  something else. Corrected (`for_start_first`).
- a constant start value keeps the size it has by itself: `BY WCONV 2B,i`; `BY1 := 310B;
  W1 =: i` for 128..255; `H WCONV 1750B,i`; `H1 := 116100B; W1 =: i` for 32768..65535;
  `W MOVE` beyond; `BY HCONV 5B,h1`; 0 and 1 are STZ and SET1. The same for the values of a list.
- the limit is used as it stands when it is a constant or a data-element (a parameter and a
  local too: `FR01` 9, 10); an operation, and a word of a descriptor (`MAXINDEX`), goes into a
  word of the frame through a register, and the compare before the loop finds it there
  (`W COMP2 i,W1`).
- a control variable of a range type (`INTEGER RANGE (0:255)`) gets no `LOOPI`: `BY1 := u1;
  W1 + 1B; BY1 =: u1; H1 COMP 7B` and a jump back (`FR02`). NOT built.

### 9.6 Arithmetic between constants (`src/planc/fe/lower.c`, `fold_constants`)

PLANC-500 G works out every operator whose operands are all constants, at compile time, in 32
bits: the table with every measured result is the comment block at `fold_constants`; the probes
are `KF01`-`KF09`, all of which match byte for byte and are in the run-and-compare list. It
never gives a message, not for a divide by zero either. `x + 0` with the 0 on the right writes
no add (`regs.inc`, `eval`).

### 9.7 What was asked of round two's "not known" list, and the answers

| Question | Answer | Probe |
|---|---|---|
| Is a constant that is already in a register used from there? | No. Every use loads it again: `5 =: a =: b` is `W1 := 5B`, the next `5 =: c =: d` is `W2 := 5B`; `ia(3)` twice loads `3B` twice | `RM08` |
| `X COMP2 Wn,operand`? | Never: `Wn COMP operand` (9.4) | `RM09` 10 |
| Are entries 0, 1 and R forgotten at a call? | Yes, all three (entry 1 was not measured before): `1 =: b; p(3); b =: d` is `W MOVE b,d` | `RM10` 19 |
| A narrow part result that must wait in the frame | is stored in its own size: `BY2 =: B.24B:S` | `RM10` 25 |
| `W1 := Wn` for an in-value held in another register | yes: `W1 := W3` | `RM10` 23 |

### 9.8 Where PLANC-500 G's register memory changes what a program computes (not copied)

| Probe | Source | Real program | Manual | Cause |
|---|---|---|---|---|
| `BE08` | `w =: u1; u1 =: w` with u1 a `(0:255)` and w = 300 | 300 | 44 | the whole register is taken for the narrow data-element |
| `RM07` | `0 =: d; ++ d; d =: e` | e = 0 (prints 19) | 1 (20) | `INCR` does not forget "last stored with 0" |
| `PT01` (new) | `ADDR a =: p; c + 1 =: a; 7 =: IND(p); a =: d` | d = 4 (prints 4, 4) | 7 (7, 9) | a store through a pointer forgets nothing: the register that held `a` is stored again (`W2 =: d` at 64B). `PACKS` only clears entries that name the component itself (`0801B831`) |

Ours follows the manual in all three (`write_note`, `zext`, `store_note` in `regs.inc`); the
three probes are written differences in `tests/bytes/OPEN` and are in no run-and-compare list.

## 10. Round four: the data area, CASE, sets, and what stands between the chat programs and a match

2026-10-12. New probes (listings in `tests/bytes/golden`): `be/SC01`-`SC04` (set constants,
one member of a set), `dcl/AL01` (alignment), `dcl/DL01` (data-elements behind routines),
`dcl/FB01` (a set constant first in a block), `be/CS01`-`CS08` (CASE), `be/FR03` (FOR start
values), `be/IP01` (in-place operations), `be/NW01`, `NW02` (narrow values, `x + 0`),
`be/CP01` (compares), `be/PL01` (a pointer stored through a pointer). Everything below is
built unless it says "not built"; the comment block at each rule names the same evidence.

### 10.1 The data area has ONE counter, and the literals of a routine are written at its end

Read in the listings in the order the groups were written (`FMO` / `ADI` are corrections of
an address that was not known when the instruction was written):

- Every literal of a routine - text, descriptor, set constant, CASE table - is kept in one
  list in the order the code uses them, and the list is written into the data area when the
  routine ends (`SC02` main program: the text `'I4'` at 2304B, its descriptor, the set
  constant of line 15, the text `'I5'`, its descriptor, each followed by the correction of
  the instruction that names it). The list is written by `08014234`, called from
  `GENDROUTIN` (`08013D54`), `GENLEND` and `08006D8B` (read by a helper, not by the
  author).
- So a data-element declared BEHIND a routine lies behind that routine's literals (`DL01`:
  `a` 2264B, literals of `p` 2270B, `k1` 2310B, `t1` 2311B, literals of `q` 2314B, `c`
  2350B, `k2` 2354B, `h1` 2356B, literals of the main program 2360B). This was the first
  difference of both chat programs. Built: `emit_data` in `emit.c`, `ir_var.after` and
  `ir_var.align`.
- A set constant in a statement is such a literal, also when it is one word: four bytes on
  a multiple of four, one copy each time the source writes it (`SC01`, `SC02`, `DCL38`
  line 15). It is never a constant in the instruction; the empty set is a word of zeros
  that is moved. Built: `hidden_var` in `lower.c`, `pool_const` in `emit.c`.
- A text is written where the counter stands, with no zero bytes in front; a descriptor, a
  set constant and a table start on a multiple of four.
- Layout rules found on the way: an ARRAY OF RECORDS of the module starts on a multiple of
  four, one record alone does not (`AL01`; `place()` in `layout.inc`); a predeclared
  data-element lies where it is declared in full - the front end had that right and the
  emitter wrote the data-elements in list order (`DCL10`; `emit_data`).

Not measured: the order inside ONE statement that has both a text and a set constant; an
array of records as a component or as a local.

### 10.2 CASE (parser `08009752`-`08009B26`, read by a helper; the forms below read by the author in the listings)

| Selector | Code | Probe |
|---|---|---|
| enumeration | `Wn := sel; JUMPG table(Wn)` | `GEN16` 38, `CS07` |
| one-byte number, a data-element | `BY COMP2 sel,limit; IF >> GO other; BYn := sel; JUMPG table(Wn)` | `CS02` 9 (62B-77B) |
| one-byte number, worked out | `.. BYn := value; BYn =: B.t; BYn COMP limit; IF >> GO other; JUMPG table(Wn)` | `CS01` 71 (673B-723B) |

- The limit (the highest value that has a group) is one BYTE in the data area. Behind it
  zero bytes to a multiple of four, then one program address per value from 0 up; a value
  without a group has the address of the ELSE group or of the end. An enumeration has no
  limit and one entry per value of the type.
- The limit and the table are literals of the routine and lie where the ENDCASE stands in
  the order of the statements (`CS03`: the table of an inner CASE in front of the outer
  one, behind the literals of the groups).
- Every group ends with `GO end`, the last one too (`GO 2B`), also behind a `RETURN`.
- Each group starts with nothing known in the registers. The end takes what the groups
  left and what the registers held at the `IF >> GO`.
- The register is the one the ordinary load gives.

Built: `IRS_CASE` in `ir.h`, `lower_case` in `lower.c`, `val_statement` in `regs.inc`. The
host back end leaves the statement out and runs the compares that follow it.
Not built (the compares are written, correct code): a selector of two or four bytes that is
no enumeration - the real compiler warns `OUT OF RANGE` there and compares the limit
another way (`CS05`).

### 10.3 "The code here cannot be reached" - when ENDROUTINE writes no RET

The real parser keeps a word for it (`08008E88`): `RETURN` sets it (`0800E789`,
`0800F2C8`); an IF never leaves it set (it ANDs in the word as it was in front of the IF,
`08009641`-`08009732`); a CASE ANDs it over the ends of all its groups
(`080099AF`-`08009AA1`); `ENDROUTINE` writes no RET while it is set (`080078A5`). Read by
the author. Built for a CASE with an ELSE group (`case_never_falls_out` in `lower.c`,
`ir_routine.end_unreached`; probe `BE09` line 32). A CASE without ELSE is section 10.6.

### 10.4 One member of a set, and three rules of the register memory

- `member IN set`, `INSERT`, `REMOVE`: the member goes into the register the load gives and
  the bit is `set(Wn)`; a constant number is loaded in the size the number has by itself
  (`BY2 := 5B`, `H1 := 442B`), a constant of an enumeration as a word; a data-element loaded
  as the member stays known in its register (`SC03` 20-23, 33, 34; `DCL38` 14, 17; `BE21`).
  Built: `bit_operand` in `regs.inc`.
- **A register that was loaded with a constant is not empty.** The load routine writes the
  constant's symbol into the entry (`0801A6F1`); nothing ever finds it, but at a label the
  entry differs from "empty", so the register loses its stamp and is given out first
  (`SC04` 35-36). Built: `WH_CONST` in `load_value`.
- **A MOVE into a place no register holds forgets "last stored with 0".** The loop at
  `080162F1`-`08016338` (read by the author) clears entry i when "the register that holds
  the destination" equals i - and that answer is 0 when no register holds it. `0 =: n;
  5 =: s; n =: t` is `W MOVE n,t` (`FR03` 14-16). Built: `val_store`, rule d.
- **A wider data-element stored into a narrower place leaves no name in the register.**
  `len =: ob(1); len =: n2` is `W2 := len; BY2 =: ob(W3); W MOVE len,n2`. Built: `val_store`.
- A limit of a FOR and a selector of a CASE that are worked out go into their word of the
  frame through a register, also when they are only an array element (`CS01` 71; the chat
  server at 2461B). Built: `shape` 2 on the store.
- `FOR i IN 3:1 DO` with constant bounds is a plain `GO` past the loop (`BE09` 180). Built.
- `a - x =: a`, `a * x =: a`, `a / x =: a` are `X SUB2`, `W MUL2`, `W DIV2` on the place
  (`IP01`). Built: `in_place_form`.
- A parameter value with no call in it is worked out where its turn comes, behind the
  parameters before it (the chat server at 1003B). Built: `val_call`.

### 10.5 What was asked of round three's "not verified" list

| Question | Answer | Probe |
|---|---|---|
| Which pairs cannot both stand as storage in a compare? | As the store rule says: two elements, two components, `IND(p)`, an element through a descriptor on the right. One order differs: element against component - the real compiler sets up the RIGHT operand's register first (`R := r1; W2 := i; W COMP2 ia(W2),R.4B`). Not built | `CP01` |
| Where does `x + 0` disappear? | In `ASSM` (`0801B276`-`0801B28C`): an add whose operand is the constant 0 writes nothing. `GADD` has no test, so the left operand is always loaded first: `IF a + 0 < b` is `W2 := a; W2 COMP b`. Ours keeps `a` as storage there. Not built (the `noplain` shape of round three covers the store and the conversion only) | `NW02` |
| Can a store through a pointer change a data-element the routine uses as a pointer? | Yes - `ADDR r2 =: IND(qq)` with `qq` pointing at `q`. OURS WAS WRONG there (it read `q.f1` through the old register and printed 4 where the manual gives 6); fixed: a store of a POINTER through a pointer forgets the routine's pointers too (`holds_ptr`, `store_note`). The real compiler has the same fault | `PL01` |
| BE06: a narrow in-value used as the whole W1 | The real code is right: every caller loads W1 narrow (`W2 := big; BY1 := BY2`). To match, ours must cut at the call. Not built | `NW01` |
| BE36: the whole register after a narrow divide | Under nd500x the H remainder of `DIV4` clears the rest of the register. The machine's manual says so for loads and logical operations only. Not decided | `NW01` |
| BE40: the out-value of a narrow routine used as the whole W1 | The real program is wrong when the value does not fit (section 10.6) | `NW01` |

### 10.6 Where PLANC-500 G changes what a program computes (found in round four; not copied)

| Probe | Source | Real program | Manual | Cause |
|---|---|---|---|---|
| `PL01` | `ADDR r1 =: q; q.f1 + q.f2 =: c; ADDR r2 =: IND(qq); q.f1 + q.f2 =: d` (`qq` points at `q`) | 4 and 4; and 6 and 6 for an `INTEGER POINTER POINTER` | 4 and 6; 6 and 7 | the register that held `q` is used after `q` was changed through `qq` (`W1 := W2.0B` at 474B) |
| `NW01` | `ROUTINE VOID,wide (INTEGER) : fw(a)` with `a RETURN`, `wide` = `INTEGER RANGE (0:65535)`; `fw(70000) =: w`; `fb(255)` with `a + 1 RETURN` of a `(0:255)` | 70000; 256 | 4464; 0 | the routine returns the whole register and the caller takes the whole register |
| `CS08` | a routine whose last statement is a CASE without ELSE in which every group ends with RETURN; called with a value that has no group | prints 1 and stops | 1 0 11 12 13 14 11 12 13 14 | no RET is written for the ENDROUTINE (10.3), so the value without a group runs on into the code of the next routine |
| the chat client at 2146B (no probe yet) | `CASE` on a selector worked out in a word and stored into a one-byte word of the frame | `BY2 =: B.t; BY2 COMP limit; IF >> GO; JUMPG table(W2)` - the compare sees one byte, the jump uses the whole register | the value of a one-byte data-element is its byte | of the kind of `BE08`. Ours clears the rest of the register in front of the `JUMPG`. Not measured with a program that goes wrong |

Ours follows the manual in all four. `PL01`, `NW01` and `CS08` are written differences in
`tests/bytes/OPEN` and in no run-and-compare list; `tests/unit/test_be_nd500.c` holds the
text ours writes for `PL01`.

### 10.7 The chat programs

Counted with the instruction lists of both objects laid side by side (jump distances and
addresses left out of the comparison); a "place" is one run of differing instructions.

| | CHAT | CHATSV |
|---|---|---|
| data area | the real order and length (39 736 bytes); its first difference is an address in a CASE table | the same, all 17 040 bytes |
| program bytes, real / ours | 17 399 / 17 471 | 24 771 / 24 791 |
| first program difference | 2146B: the mask in front of `JUMPG` (10.6, last row) | 3223B: a stack demand (`ENTS 54B` against `44B`) |
| differing places | 79 | 93 (231 regions were counted at the start of the round, with another tool) |

No bit instruction (`GETBF`, `PUTBF`, `BI`) stands in either real object, so PACKED is not
in the way. By cause, from a helper's reading of every second (CHAT) and every fifth
(CHATSV) region at the START of the round - the causes marked "built" are gone since:

| Cause | CHAT | CHATSV | State |
|---|---|---|---|
| data-elements behind routines among the literals (C13) | first difference | first difference | built |
| register choice after a store into an array of the module while a register held an imported name; a narrowing store (C8) | 13 | 23 | built (`may_alias`, the narrowing rule) - what is left was not counted again |
| a part of an array as a parameter, `buf(0:n-1)` (C10) | 16 | 4 | not built |
| FOR limit that is an array element (C12) | 0 | 8 | built |
| FOR limit that is a data-element compared as storage (C8) | 1 | 3 | built (follows from the narrowing rule) |
| a parameter value that needs code, worked out in place (C9) | 6 | 3 | built for values without a call |
| frame size / another word of the frame (C9) | 6 | 1 | follows from other rows |
| the address of an array or element as a parameter (C10) | 4 | 1 | not built |
| subtract in place (C10) | 3 | 1 | built |
| mask after a narrow out-value (`BE40` kind, C8) | 2 | 0 | written difference |
| MONITOR_CALL frame word (`BE29`, C8) | 2 | 0 | not built |
| CASE jump table (C12) | 1 (43 CASE statements in the source) | 0 | built |
| a call inside a parameter (`BE01` kind, C9) | 1 | 0 | not built |

The order for the round after this one, by what blocks most: (1) a part of an array and a
whole array as a parameter - the descriptor built in the parameter block in the order of
the parameters (`BE23`, `GEN08`, `BE12`, `BE17`, `CP01`); (2) the stack demand, which
follows from part results the old code keeps in the frame; (3) the narrow in-value cut at
the call (`BE06`) and the owner's decision on `BE36`, `BE40` and the CASE selector mask;
(4) text moves and SFILL in the register memory (`BE14`, `BE33`); (5) MONITOR_CALL and
STANDARD routines (`BE29`, `BE24`); (6) a call inside a parameter or an OUTPUT value
(`BE01`, `BE28`, `DCL30`).

## 11. Round five: arrays as parameters, two rules of the register memory, the narrow divide, the frame

2026-10-12. New probes (listings in `tests/bytes/golden`): `be/RM11`, `RM12` (register
memory), `be/AP01`-`AP03` (arrays, parts of arrays and the address of an element as
parameters), `be/FL01` (words of the frame), `be/CS09` (a CASE selector that does not fit).
The listings of the two chat programs are now in `tests/bytes/golden` too (`CHAT.LIST`,
`CHATSV.LIST`, copied from the oracle's work directory; they belong to the two objects
that were there - checked byte for byte). Everything below is built unless it says "not
built"; the comment block at each rule names the same evidence.

**After round five: 199 probes, 147 match byte for byte, 52 are open** (133 of 188 at the
start). In the order it was built:

| Step | Where | Probes matching after it | Places that differ: CHAT / CHATSV |
|---|---|---|---|
| start of round five | | 133 of 188 | 79 / 92 (17 471 and 24 791 bytes; real 17 399 and 24 771) |
| the right operand of a compare keeps the stamp of its register (11.1); the rest of the register is zero after a narrow `DIV4` (11.3); arrays, parts of arrays and the address of an element as parameters (11.2) | `regs.inc` | 136, and `BE12`, `BE17`, `GEN08`, `BE36`, `PKA02`, the new `RM11`, `AP01`-`AP03`: 144 of 196 | 30 / 40 (17 408 / 24 772) |
| a RETURN without a value leaves W1 as it is (11.1) | `regs.inc` | 145 with the new `RM12` | 28 / 33 (17 407 / 24 769) |
| the text of OUTPUT that is a part of an array; the right operand of `X COMP2` is set up first (11.1) | `regs.inc` | 147 of 199 (`BE23`, `CP01`) | 28 / 33 |

### 11.1 Three rules of the register memory, each read in the real compiler

- **The right operand of a compare keeps the stamp of its register.** `GENRLOP` clears
  the LEFT register by the number it kept from the load (`08018CF6`-`08018D0F`, entry and
  stamp). For the right operand it asks "which register holds this node" after the
  compare is written (`0801A4E8`, called at `08018D1A`) - and `ASSM` has by then cleared
  the entry of a part result it wrote as a register (`0801B112`-`0801B123`, the entry
  only), so the answer is "none" and the stamp stays. Round three had read `08018D2E` as
  "the right one loses its stamp too"; that place is never reached for a part result.
  Probe `RM11` line 13: `W1 := a; W1 - b; W2 := c; W2 + 1B; W1 COMP W2`, then the next
  statement takes W1 for its value and W3 and W4 for its indexes. Most register choices
  of the chat server that differed at the start of the round were this rule.
- **A RETURN without a value leaves what W1 holds.** Its routine (`08013C39`) touches no
  table; only `GENERET` (`08013CBA`, a RETURN with a value) loads W1 and clears its entry
  (`08013CDE`). So behind `IF .. THEN RETURN ENDIF` a data-element W1 held at the jump is
  still held. Probe `RM12` line 15: `W1 COMP cur` where ours wrote `W COMP2 w,cur`.
- **The right operand of `X COMP2` is set up first** - the index of an element, R for a
  component - as the destination of a MOVE is set up before its source (`0801C38A`). Probe
  `CP01` lines 68 and 69. This was round four's open question 10.5, first row.

### 11.2 Arrays as parameters (GENARRP `080171C4`; read only as far as its temporary, `080172D3`)

Each in the turn of its parameter, behind the stores of the parameters before it:

| Argument | Code | Probe |
|---|---|---|
| a WHOLE array of the module, lowest index 0; a text; an array parameter passed on | `BY BMOVE descriptor,R.x,14B` (a descriptor in the data area, or the one in the frame) | `AP02` 29, 32 |
| a WHOLE array of the module with another lowest index (1, 2, -2 measured) | `Wn := address for index 0; R := B.10B; Wn =: R.x`, then the two bounds as any constant into a parameter (`W SET1`, `W MOVE k`) - no descriptor in the data area | `AP02` 28, 30, 31, 33; `BE12` 53 |
| a local array | the same with `Wn LADDR B.d` | `BE12` 49, `GEN35` |
| a PART, `a(lo:hi)` | a bound that is an operation is worked out into a register (lo before hi); `hi -> B.t+10B`, then `lo -> B.t+4`: `W STZ` for the constant 0, else `W MOVE` of the constant (1 too), the data-element or the register; `Wn := address for index 0 of the whole array; Wn =: B.t` (`Wn := B.d` for an array parameter); `R := B.10B`; `BY BMOVE B.t,R.x,14B` | `AP01`, `AP03` 36, `BE23`, `GEN08` |
| the text of OUTPUT that is a part of an array | the same, behind the format | `BE23` 41 |
| `ADDR(a(i))` as a value | index a constant or a data-element: it is loaded into the register of the result and `Xn LADDR a(Wn)` is written with that one register (X = the size of an element); index an operation: `Wm LADDR a(Wn)` with a new register | `AP02` 34-40 |

Why the lowest index 0 makes a whole array a descriptor in the data area was not read.

**The three words `B.t`** are a temporary of their own kind: made behind every word of
the frame used so far (never over a free one-word temporary), used again by the next
descriptor once its `BY BMOVE` is written, and never taken by a one-word temporary (probe
`AP03`, the routines `first`, `second`, `both`). Built: `desc_take` in `regs.inc`.

Not built: a part whose bound has a call in it, and a part in a call the old code writes
(STANDARD, MONITOR_CALL, a routine pointer, a routine inside a routine); `ADDR` of an
element of a local array or of an array of records (`BY RLADDR`, `AL01`).

### 11.3 The narrow divide (`BE36`): what the authority says

The question: after `Hn DIV4 a,b,c` (and `BYn DIV4`) PLANC-500 G uses the whole register n
for the remainder. Is the rest of the register zero? The emulator is not the authority.

- **ND-500 Reference Manual, ND-05.009.4** (the NDInsight repository,
  `Reference-Manuals/ND-05.009.4 EN ND-500 Reference Manual.md`). Section 7.4, "Data in
  registers" (line 2718), in our words: a BI, BY or H value loaded into an integer register
  fills the rest of the register with zeros, not with copies of the sign. The same is said one by one for load (line 4183),
  store into a register (4301), negate (4636), invert (4680), abs (4758), and / or / xor
  (5006, 5046, 5087) and get bit field (5404). The DIV4 section, 11.14 (lines 6316-6331),
  says only that the remainder goes to the named register. The sections on `+ - *
  /`, ADD2 to DIV3, MUL4, UMUL and UDIV say nothing about the upper part. So the manual
  gives the rule in general and for loads, and is silent for DIV4 itself.
- **The ND-5000 microcode, MICRO-5800-B30** (the ND5000UC repository,
  `microcode/MICRO-5800-B30.md`). `DIV4BY` `002553` and `DIV4HW` `002557` read the
  operands and go to `DIV4_COMM` `027474`, which calls the divide loop and then writes:
  `027476` the quotient to the operand c (`ALU,A TYP,DR A,SC3 .. D,ALU,REG37 .. WRITE`),
  `027500` the remainder to the register (`ALU,XOR TYP,DR A,SC14 B,SC1 D,ALU,REG37`, SC14
  being zero from `027475`). That is ONE pass through the ALU with the type of the
  instruction (`TYP,DR`) - the same form the load `LOADT` `000206` writes its register
  with (`ALU,A TYP,DR .. D,ALU,REG37`). There is no word behind it that masks or fills.
- **ND-5000 Microprogram Guide, ND-05.022.1** (the ND5000UC repository, `manual/`),
  section 5.5 (line 836): "when a BY/HW result is sent back to an operand of the
  macroinstruction, it must first pass through the ALU, with a proper type
  specification, to cut it down."

Read together: the remainder of a narrow DIV4 reaches the register by the same typed word
as a load, and a load is the case the manual gives as zero-filled. **Settled: zero.** Ours
drops the mask (`regs.inc`, the block at the DIV4) and `BE36` matches. What is NOT there:
a sentence that says "DIV4 clears the upper part" in so many words; and for the older
ND-500 (microcode `CONT-STORE-10611`, the remainder written at `001375` in one typed
pass too) no document was found that says what that hardware puts above the type width.
The manual lines 2718, 4183, 4301 and 6316-6331, the Guide line 836 and the microwords 000206 and 027474-027500 were read by the author; the other manual lines and the rest of the
microcode (the divide loop, the other instructions' words) by a helper only.

### 11.4 The CASE selector (the chat client at 2146B)

How a one-byte selector gets into the register of the `JUMPG`, per shape:

| Shape | Real code | Can it go wrong? |
|---|---|---|
| a data-element, read from memory | `BY COMP2 sel,limit; IF >> GO; BYn := sel; JUMPG table(Wn)` | no: a byte load clears the rest of the register (ND-05.009.4 line 4183) |
| an element or another place that is loaded | `BYn := value; BYn =: B.t; BYn COMP limit; ..; JUMPG table(Wn)` (`CS01` 71) | no, the same |
| a selector that was just STORED from a word, with no call between ("x - k =: sel; CASE sel") | `Wn := x; Wn - k; BYn =: sel; BYn COMP limit; IF >> GO; JUMPG table(Wn)` | **yes**: the compare sees one byte, the jump the whole register |

Measured with probe `CS09` (`a - 43 =: u` with a = 300, u an `INTEGER RANGE (0:255)`): the
real program prints 257 for `p(u)` (the fault of `BE08`), 21 for the CASE behind the call
(u is read from memory there) and then, at the second CASE, jumps through the word 257
of a table of three and stops at address 0. The manual's values are 1 21 31 7. So this one
shape is a written difference: ours clears the rest of the register (`W1 AND 377B`), and
in the two shapes where the real code is right ours has the real bytes already (`CS01` to
`CS04`, `CS07` match). The out-value of a narrow routine as a selector is the case of
`BE40`. In the chat client the two places are `code - XRXXX =: xmxOffset; CASE xmxOffset`
(lines 1934 and 1964 of its listing).

### 11.5 The words of the frame (probe `FL01`; measured, NOT built)

PLANC-500 G has ONE pool of one-word temporaries: a request takes the lowest free word,
else a new one behind everything used so far. A part result that waits over a call takes
one and gives it back at the end of the statement. **The limit of a FOR that is worked
out and the return address of a handler (`L =: B.x`) take a word from the same pool and
never give it back.** Seen in `FL01`:

| Routine | What takes which word (octal) |
|---|---|
| `forfor` | limit of the first FOR `B.44B`, of the second `B.50B` |
| `tempfor` | a part result `B.44B`; then the limit of the FOR takes the free `B.44B`; a part result behind the loop `B.50B` |
| `fortemp` | limit `B.44B`; part results inside and behind the loop both `B.50B` |
| `hand` | part result `B.44B`; first handler `L =: B.44B`; part result `B.50B`; second handler `L =: B.50B`; limit `B.54B`; part result `B.60B` |

In the chat client the number of a MONITOR_CALL is such a temporary too (27450B: `W MOVE
307B,B.40B`, and the next handler's `L =: B.40B`). Ours gives the limit of a FOR and the
return address of a handler words of their own in front of all temporaries (the front
end's frame), so the words lie in another order and the stack demand is 4 to 12 bytes
bigger. To build it the back end must place those words itself, in the order the
statements come: the front end has to say which words of the frame it made by itself
(`frame_alloc` in `src/planc/fe/lower.c` has twelve callers, `src/planc/fe/packed.inc` one) and at which statement. This is
the cause of 16 of the 28 places left in the chat client and 8 of the 33 in the server.

### 11.6 The chat programs after round five

Counted as in 10.7 (`CHAT.real.dis` against `CHAT.ours.dis`, jump distances and call
targets left out; a place is one run of differing instructions). Every place was read.

| Cause | CHAT | CHATSV | State |
|---|---|---|---|
| words of the frame and stack demands: FOR limit, handler return address, MONITOR_CALL number (11.5; C9) | 16 | 8 | measured (`FL01`), not built |
| register choice (C8) | 5 | 16 | cause not found; not looked into after the three rules of 11.1 |
| the routine with the fill of a BYTES - SFILL and its stack demand (`BE33`; C10) | 0 | 3 | old code, not built |
| stack demand of the main program (INIT; C9) | 0 | 2 | follows from the first row (not checked) |
| an index that is an operation worked out at another place ("a(s) =: b(at + 1)"; C8) | 0 | 2 | not looked into |
| ours stores a register it knows, the real compiler moves from memory ("broadcast(length, i, i)"; C8) | 0 | 2 | not looked into |
| mask behind the out-value of the imported BYTE routine `MON1` (`BE40`; C8) | 3 | 0 | written difference |
| mask in front of the `JUMPG` of a CASE (11.4; C8) | 2 | 0 | written difference (`CS09`) |
| a call inside a parameter: FREES moved up (`BE01`; C9) | 2 | 0 | not built |
| **all** | **28** | **33** | program bytes 17 407 / 17 399 and 24 769 / 24 771 |

**What stands between the chat client and a match that is not a matter of building:** the
five masks. Three of them are behind `MON1(dev) =: c` - `MON1` is imported as a routine
that gives a BYTE, the real compiler takes the whole W1, ours clears the rest first
because a routine may leave more than a byte there (`NW01`). Two are the CASE of 11.4.
With the owner's rule (ours follows the manual where the real program's result is not
the manual's) the client cannot match in those five places. One way out for the three:
make it the CALLED routine's duty to give back a clean register (ours would cut in the
RETURN of a narrow routine where the value could be too big, and never at the call) -
then every program compiled by ours alone still computes what the manual says, the
callers have the real bytes, and only a routine compiled by the REAL compiler that
returns too big a value would be taken as it comes, exactly as the real caller takes it.
That is a decision about what "follows the manual" means across two compilers, and it is
the owner's.

### 11.7 What was asked and not done in round five

- The narrow in-value cut at the call (`BE06`, `NW01`): not built.
- C12 (a nested routine before its outer routine's entry, a call under a handler, FOR over
  a list, FOR without `LOOPI`), C10's other forms, `BE16`, `BE24`, `BE29`, a call inside
  an OUTPUT value, `GEN03`, `BE10`, `x + 0` in ASSM: not touched.
- Not verified by round four and still not: the order inside one statement that has both
  a text and a set constant; an array of records as a component or as a local; whether a
  CASE value without a group can reach the end with a register the selector was loaded
  into.
- `e2e_nd500` still writes one domain name (`NDLE2E`) into the SINTRAN user directory.
  (Done in round six: the name is `NDLE` and the process number of the run.)

## 12. Round six: the words of the frame, four rules of the register memory, and what is left in the chat programs

2026-10-12. New probes (listings in `tests/bytes/golden`): `be/FL02`, `FL03`, `FL04` (words
of the frame), `be/RM13`, `RM14`, `RM15` (register memory). Everything below is built unless
it says "not built"; the comment block at each rule names the same evidence.

**After round six: 205 probes, 153 match byte for byte, 52 are open** (147 of 199 at the
start; `FL01` and the five new probes `FL02`, `FL03`, `RM13`, `RM14`, `RM15` match, `FL04`
is a written difference). In the order it was built - the places are counted with one tool
all the way down (both instruction lists side by side, jump distances and call targets
left out), which finds 34 where round five's count had 33 for the server:

| Step | Where | Probes matching after it | Places that differ: CHAT / CHATSV |
|---|---|---|---|
| start of round six | | 147 of 199 | 28 / 34 (17 407 and 24 769 bytes; real 17 399 and 24 771) |
| the words the front end made are placed by the back end: FOR limit, CASE selector, handler return address, FOR over a list (12.1) | `ir.h`, `lower.c`, `emit.c`, `regs.inc` | 150 of 201 (`FL01`, `FL02`, `FL03`) | 15 / 24 |
| the limit byte of a CASE stands where the data counter stands; the first value in a handler goes to W1 (12.2) | `regs.inc`, `emit.c` | (needed for `FL02`, `FL03`) | 15 / 24 |
| a register stored into a parameter slot names that slot (12.2); the descriptors of a MONITOR_CALL are descriptor temporaries (12.1) | `regs.inc`, `emit.c` | 151 (`RM13`) | 10 / 20 (17 409 / 24 771) |
| a tested BOOLEAN part result gives its register back with its stamp (12.2) | `regs.inc` | 152 (`RM14`) | 7 / 6 |
| a wider element is loaded before the index of the destination; a wanted register is not emptied first for an indexed operand (12.2) | `regs.inc` | 153 of 205 (`RM15`) | 7 / 3 |

### 12.1 The temporaries of a frame - read in the real compiler (`0800B6D1`), then measured

Read by the author, from the `ents` of each routine:

- **One routine hands out every temporary, `0800B6D1`** (parameter: a type). It goes along
  the list `08008F38` and takes the first temporary that is not marked "taken" (bit 18 of
  the word at offset 8: `BY1 := R.9; BY1 AND 4`) and whose type has the SIZE of the wanted
  type (`W COMP2 R.24,W2` at `0800B6F7`). With none it makes a new one, puts it at the END
  of the list (`08021103`, the library's append) and gives it its place with `08009570` -
  the routine that places every local: the frame counter `08008E48`, moved up to the
  alignment of the type, then by its size. So temporaries and locals share one counter,
  a free temporary is only used again for a value of the same size, and the order of the
  list is the order of the offsets.
- **A new statement frees them all**: `GENSTAT` clears bit 18 along the whole list
  (`08014328`-`08014340`), unless the word `08008E34` is 3 (what that state is was not
  read).
- **The parser takes some out of the list for good**: right behind the call of `0800B6D1`
  it calls the library's remove (`08021122`) with the list head at `08009E5E`, `0800A110`,
  `0800D031`, `08011F98` and behind `080121F0`. Such a temporary is never freed by
  `GENSTAT` and never taken again. Which construct each of the five places is was NOT
  read; the probes say which constructs behave that way.
- `SAVRG`'s temporary comes through `0801C1FE`, which calls the same routine and then
  forgets every register that still names the temporary.

Measured (`FL01` of round five, `FL02`, `FL03`):

| What | Which word | Probe |
|---|---|---|
| a part result that waits over a call | the lowest free one of its size; free again at the next statement | `FL01` |
| the limit of a FOR that is worked out | the lowest free word, at the statement that stores it (behind the store of the start value, so a part result of the START value has given its word back by then); never free again | `FL01`; `FL02` "forst": `W1 =: B.44B` for the start value, then the limit `W2 =: B.44B` |
| the return address of a handler | the lowest free word, where the handler starts; never free again | `FL01` "hand" |
| the limit of a FOR inside a handler | the lowest free word of the whole routine - there is no fence around a handler | `FL02` "hlimit": `L =: B.44B`, limit `B.50B`, both words that part results in front of the handler had |
| the selector of a CASE that is worked out (one byte) | a temporary of ONE BYTE: a new one behind the words made so far (a free word is not taken for it, and it takes none) | `FL02` "casesel": part result `B.44B`, `BY2 =: B.50B`, later limit `B.44B`; stack demand 54B |
| the return address of a FOR over a list | NOT from the free ones: a new word behind everything made so far, made where the body starts (behind the values of the list) | `FL02` "lst": part result `B.50B`, `L =: B.54B`, later limit `B.50B`; `FL03` "lstp" |
| the body of a FOR over a list | uses the same temporaries as the code around it | `FL02` "lst": `W1 =: B.50B` in front, inside and behind |
| the descriptors of a MONITOR_CALL | each a temporary of three words (two of one call: one behind the other); a one-word value never takes those words | the chat client at 6445B: `BY BMOVE ..,B.50B`, `BY BMOVE ..,B.64B`, and the limit of the next FOR in `B.100B` |

How it is built. The front end keeps laying out its frame as before, and now also writes
down which words of it it made by itself, of which kind, and the first statement that uses
each (`ir_hidden` in `src/planc/ir/ir.h`, `note_hidden` in `src/planc/fe/lower.c`). Nothing else in the
intermediate form changed. Proof on one snapshot of the tree, built twice - as it is, and
with `note_hidden` made empty: of the 218 probes of `tests/oracle100` 190 give the same
ND-100 text and 28 are refused with the same message; of 580 sources (every probe of
`tests/oracle`, `tests/host/probes` and the corpus) 327 give the same host C text and 253
are refused with the same message; none differs. The ND-500 back end (`emit.c`, "THE WORDS OF THE FRAME
THE FRONT END MADE") takes the words of the list that lie at the top of the front end's
frame, starts its temporaries where the lowest of them lies, and gives each word its
temporary at its statement. While a body is written a temporary has an offset from
`40000000` hex up and a word of the list the offset the front end gave it; the true offsets
are put in when the body is done (`frame_rewrite`). `temp_take` asks for a size.

Not built, and why:
- **A narrow temporary is a whole word in ours.** The real one is one byte at the frame
  counter (`BE33`: the BYTES `loc` at `B.24B`, a byte temporary at `B.25B`, later ones at
  `B.40B`, `B.41B`, `B.42B`). One narrow temporary behind words has the real offset; two
  in a row, or one behind a narrow local, have not.
- **Words the front end makes for the set operators, for NEW of an array and for a routine
  inside a routine** are not in the list (not measured): a word of the list with one of
  those above it stays where the front end put it.
- **The fill of a BYTES** (12.4).
- Whether the byte of a CASE selector is ever used again (`FL03` "casen" made no byte part
  result): ours never uses it again.

### 12.2 Six rules, each read in the real compiler or measured with a probe

- **A register stored into a parameter slot names that slot afterwards.** The store ends
  by writing the DESTINATION into the entry (`GSTOR` `080164A6`, read in round two), and a
  parameter slot is such a destination. Probe `RM13` line 20, "a + 1 =: b; p3(b, b, b - 1)":
  `W1 =: R.24B; W MOVE b,R.30B; W2 := b; W2 - 1B; W2 =: R.34B` - ours had stored W1 twice
  and worked `b - 1` out in W1. This was the cause "ours stores a register it knows, the
  real compiler moves from memory" of round five, and several "register choices".
- **A BOOLEAN part result that was tested gives its register back with its stamp**, like
  the left operand of every compare. Measured only (probe `RM14`: `CALL ok; IF K RET;
  W TEST W1; IF = GO; W1 := c; W1 + 1B` in the THEN part, the ELSE part and behind NOT);
  which routine writes the test was not read. This was most of the "register choices
  whose cause is not found" of round five: in the chat server 14 places.
- **A wanted register is not emptied first for an indexed operand.** Read in the load
  routine (`0801A5D7`): for a wanted register it calls no `GIREG`, so nothing stamps it or
  marks it in use; it calls `SAVRG` for it for a symbol and for every node that is not
  indexed (KIND 8) and not through a pointer (KIND 7), and for those two only when the
  index or the pointer is in that very register (`0801A64F`-`0801A685`); the stamp is
  written after the load (`0801A70F`). So the index takes the register with the lowest
  stamp, which may be the wanted one. Probe `RM15` line 17, "wa(j) RETURN": `W1 := j;
  W1 := wa(W1)`; line 22, "v(1) RETURN": `W1 := 1B; W1 := IND(B.24B)(W1)`. (`BE12` line 31,
  "b(k) RETURN" of a BYTE element, is `W2 := k; BY1 := IND(B.24B)(W2)`: the value is a
  conversion there, loaded with no wanted register.) This answers round two's question
  about `0801A656`-`0801A693`.
- **A wider element or component stored into a narrower place is loaded before the index
  of the destination is worked out** - the cut is a node on the source side and the walker
  goes source first. Probe `RM15` line 28, "wa(i) =: ob(at + 1)": `W3 := i; W2 := wa(W3);
  W1 + 1B; BY2 =: ob(W1)`; line 30, a byte element as source, has the other order. This was
  round five's "an index that is an operation worked out at another place".
- **The first new value in a handler goes to W1.** `GENON` writes `W1 =: ERRCODE` through
  `ASSM` (`0801444D`) and then the entry (`08014456`) and never touches the stamps, which
  the entry of the local subroutine has just cleared. Probe `FL02` "hlimit" line 17.
- **The limit byte of a CASE stands where the data counter stands**; the zero bytes to a
  multiple of four come behind it, in front of the table. Probes `FL02` "casesel" (limit
  at 3127B, table at 3130B) and `FL03` "casen" (3125B and 3130B).

### 12.3 A new place where PLANC-500 G changes what a program computes (not copied)

| Probe | Source | Real program | Ours | Cause |
|---|---|---|---|---|
| `FL04` | a handler `f(m) + f(m + 2) =: t`, then under it `f(m + 10) + bad(7) =: s`, where `bad(7)` leaves through its error exit | s = 14 | s = 24 | the handler's own part result and the part result of the statement it is called from get the SAME word of the frame (`B.44B`): the one pool has no fence, and the handler overwrites `f(m + 10)` = 14 with its own `f(m)` = 4 |

What the manual says the value of `bad(7)` is after its error exit was not looked up, so
24 is not "the manual's value" for the whole sum; what is certain is that the part result
`f(m + 10)` is 14 and the real program adds 4 in its place. Ours keeps the part results of
the code BEHIND a handler out of the words the handler used for part results (`emit.c`,
"A HANDLER MAY USE THE TEMPORARIES THE CODE IN FRONT OF IT USED"). A handler body without
a part result that waits - every one in the chat programs - gives the real frame.
`FL04` is a written difference in `tests/bytes/OPEN` and in no run-and-compare list.

### 12.4 The fill of a BYTES - read in `BE33`, not built

"value =: bytes" is the last thing that differs in the chat server (one routine, three
places: "inBuf(nameAt + i - 1) =: oneByte" at 3241B, and its stack demand). What
PLANC-500 G writes, from the listing of `BE33` in address order:

1. A value that is no plain data-element is loaded (`GIREG`'s register, its index before
   it) and stored into a temporary of the VALUE's size that is never used again: a byte
   at `B.25B` right behind the byte local at `B.24B`, later ones at `B.40B`, `B.41B`,
   `B.42B` (lines 21, 23, 25, 27). The register then holds that temporary. A plain BYTE
   data-element gets no temporary (line 32: `W2 CLR; BY3 := by; BY3 SFILL`).
2. Room for a string descriptor of two words (length, address) is made at the first fill
   of a routine and used again by the next one, whether the fill needs it or not: for a
   BYTES of the frame it is built there (`W3 LADDR B.44B; W3 =: B.54B; W MOVE 1B,B.50B;
   IF < GO` past the fill), for a BYTES of the module the descriptor is data and the two
   words stay unused. (That may be the 8 bytes of `GEN03` nothing uses; not checked.)
3. `W2 CLR` - the fill starts at the element I2 names. A value that was in W2 is loaded
   again from its temporary into the next register (`BY1 := B.41B`, line 25); in another
   register it is used from there (`BY1 SFILL`, line 21).
4. A value of another size (line 29, "ia(2) =: one") is stored as a word (`W2 =: B.44B`),
   then its low byte goes into a second temporary (`BY2 =: B.50B`) and is loaded from
   there (`BY4 := B.50B; BY4 SFILL`).

To build it the back end needs temporaries of their true size at the frame counter
(12.1, first "not built"), so it was left: `BE33`, and the chat server's three places.

### 12.5 The chat programs after round six

| Cause | CHAT | CHATSV | State |
|---|---|---|---|
| mask in front of the `JUMPG` of a CASE (11.4; C8) | 2 | 0 | written difference (`CS09`): can never match under the present rule |
| mask behind the out-value of the imported BYTE routine `MON1` (`BE40`; C8) | 3 | 0 | written difference: can never match under the present rule |
| a call inside a parameter: FREES moved up (`BE01`; C9) | 2 | 0 | not built |
| the fill of a BYTES and its stack demand (12.4; C10) | 0 | 3 | read, not built |
| **all** | **7** | **3** | program bytes 17 409 / 17 399 and 24 771 / 24 771 |

**The places that can never match under the present rule, exactly** (listing line, and in
brackets the line of `CHAT.PLNC` itself; each is one instruction of four bytes that ours
has and the real object has not):

| Program address (real) | Line | Source | Ours has |
|---|---|---|---|
| 2146B | 1935 (1250) | `code - XRXXX =: xmxOffset` (line 1934), `CASE xmxOffset` | `W2 AND 377B` in front of the `JUMPG` |
| 2774B | 1965 (1280) | `code - XMXKXXX =: xmxOffset` (line 1964), `CASE xmxOffset` | `W2 AND 377B` in front of the `JUMPG` |
| 4740B | 2070 (1385) | `MON1(dev) =: c` | `W1 AND 377B` behind the call |
| 37137B | 6554 (5869) | `MON1(1) =: drained` | `W1 AND 377B` behind the call |
| 37511B | 6619 (5934) | `MON1(1) =: drained` | `W1 AND 377B` behind the call |

CHAT: 5 places. CHATSV: none - when the fill of a BYTES is built the server can match
byte for byte. The two other places of the client are one statement, line 5715 (5030),
`trStrip(inBuf, readLength, cmKind(inBuf)) =: readLength`.

### 12.6 What was asked and not done in round six

- The fill of a BYTES (12.4) and narrow temporaries of their true size (12.1).
- A call inside a parameter or an OUTPUT value with FREES moved up (`BE01`, `BE28`,
  `DCL30`, the chat client's line 5715); the narrow in-value cut at the call (`BE06`).
- C12 (a nested routine before its outer routine's entry, a call under a handler, FOR
  over a list in the register memory, FOR without `LOOPI`), C10's other forms, `BE16`,
  `BE24`, `BE29`, `GEN03`, `USE01`, `BE22`, `BE10`, `x + 0` in ASSM: not touched.
- Not verified, as before: the order inside one statement that has both a text and a set
  constant; an array of records as a component or as a local; whether a CASE value
  without a group can reach the end with a register the selector was loaded into; why
  lowest index 0 makes a whole array a data descriptor; `ADDR(a(i))` when a register
  already holds the index.
- Verified now: our `CS09` program was run under nd500x and prints 1 21 31 7, the
  manual's values (the real one prints 257 and 21 and stops at address 0).
- Two descriptor temporaries that live at the same time: seen now (the MONITOR_CALL of
  the chat client, 12.1) - two temporaries, the second behind the first.

## 13. Round seven: temporaries of true size, the fill of a BYTES, a call inside a parameter, the narrow in-value, and written differences held to exact places

2026-10-12. New probes (listings in `tests/bytes/golden`): `be/TS01`, `TS02`, `TS03`
(temporaries and the fill), `TS04` (a call inside a parameter), `TS05` (a narrow in-value;
a written difference). Everything below is built unless it says "not built"; the comment
block at each rule names the same evidence.

**After round seven: 210 probes, 162 match byte for byte, 48 are open** (153 of 205 at the
start). **The chat server is the real compiler's object, byte for byte** - the first whole
chat program. The chat client differs in six instructions of four bytes that are written
differences (13.5) and in nothing else, and the test holds it to exactly those places
(13.6).

| Step | Where | Probes matching after it | Places that differ: CHAT / CHATSV |
|---|---|---|---|
| start of round seven | | 153 of 205 | 7 / 3 |
| a temporary lies at the frame counter in its true size (13.1) | `emit.c`, `regs.inc`, `ir.h`, `lower.c` | 153 | 7 / 3 |
| the fill of a BYTES (13.2); the stamp of W1 behind an OUTPUT the old code writes | `regs.inc`, `emit.c` | 155 (`CHATSV`, `BE33`; `TS01` to `TS03` wait for the next step) | 7 / 0 |
| a call inside the value of a parameter or of OUTPUT: FREES moved up (13.3) | `regs.inc` | 162 (`TS01` to `TS04`, `DCL30`, `BE01`, `BE28`) | 5 / 0 |
| a narrow in-value is cut by the caller (13.4) | `regs.inc`, `emit.c` | 162 (`BE06` and `NW01` are down to written differences) | 6 / 0 |

### 13.1 A temporary lies at the frame counter, in its true size

Read by the author (the alignment; the rest of `0800B6D1` was read in round six):

- A new temporary is placed by the routine that places every local, `08009570`, called
  from `0800B6D1` at `0800B787`. With the word `08008E14` zero (the usual state) it calls
  `0800CE90` with the symbol, 0 and the frame counter `08008E48`. That routine takes the
  SIZE of the symbol's type (for an array of one dimension the size of an element, 1 for
  an element of kind 6), makes it 4 when it is more than 2, returns 0 when it is less
  than 1, and else answers how many bytes are missing from the counter to the next
  multiple of it (`0800CEF8`-`0800CF21`). The counter is moved up by that
  (`080095CA`-`080095D0`), the place is written into the symbol (`08009600`), and the
  caller moves the counter on by the size (`0800B790`). So: one byte lies anywhere, two
  bytes on an even place, everything bigger on a multiple of four.
- With `08008E14` not zero the routine `080093F9` is used instead, which aligns on that
  word's value. What sets it was NOT read (no probe has another alignment).

Measured (`TS01`, `TS02`, `TS03`; the stack demand of each routine is the counter at the
end, moved up to a multiple of four):

| What | Where it lies | Probe |
|---|---|---|
| a byte behind a BYTE local, or behind the two bytes of a local BYTES | right behind it, on an odd place too | `TS02` "bytloc" (local `B.44B`, selector `B.45B`), `TS03` "regs" (`B.36B`), `BE33` (`B.25B`) |
| two selector bytes of two CASE statements | one behind the other, `B.40B` and `B.41B`: the second does not take the first one's byte | `TS02` "twosel" |
| a word behind a byte | on the next multiple of four | `TS02` "twosel" (`B.44B`), "bytloc" (`B.50B`) |
| a halfword part result that waits over a call | `H1 =: B.44B`, two bytes; free again at the next statement and taken again by the next halfword; a word made later lies at `B.50B` | `TS01` "halves" |
| a byte part result (the low byte of a wider value that was in W2) | `BY2 =: B.46B`, right behind a halfword at `B.44B`; taken again by the next such byte | `TS01` "hhww" |

How it is built: `temp_new` in `emit.c` is the one place a temporary is made. The
temporaries of a routine are a list in the order they were made, each with its size and
its offset from where the locals end TO THE BYTE; `temp_take` takes the first free one
of the wanted size, else a new one. The front end now also says how far the frame
reached just before each word it made by itself (`ir_hidden.before`), because the bytes
it left free in front of such a word are not part of what lies below it. Proof that
this changes nothing for the other targets: 13.8.

### 13.2 The fill of a BYTES ("value =: bytes")

What PLANC-500 G writes, from the listings of `BE33`, `TS01` and `TS03` in address order
(the routine of the real compiler that writes it was NOT read):

1. The value. A constant or a BYTE data-element: nothing yet. A data-element of two or
   four bytes is loaded into a register (`H1 := hh`, `W1 := n`). Anything else is worked
   out into a register and stored into a temporary of ITS size that is new for this fill
   and never used again (`BY2 =: B.41B`, `H1 =: B.30B`, `W1 =: B.30B`; `TS01` "hhww": the
   word of line 41 at `B.50B` is not used again by line 42, which gets `B.54B`).
2. Room for a string descriptor - a temporary of eight bytes, the first free one of that
   size, else a new one - whether the fill uses it or not: `TS01` "plain" and "konst"
   have a stack demand of 40B for one fill of a plain value. For BYTES of the frame the
   descriptor is built there and a jump goes past the fill (`W3 LADDR B.34B; W3 =:
   B.54B; W MOVE 1B,B.50B; IF < GO`); for BYTES of the module it is data.
   (This is NOT the 8 bytes of `GEN03`: that probe has no fill.)
3. `W2 CLR`. What W2 held goes through SAVRG: the low byte of a wider value is a part
   result and is stored into a byte temporary that is free again at the next statement
   (`BY2 =: B.46B`), a data-element is forgotten.
4. The value is loaded if no register has it (`BY3 := B.46B`, `BY1 := by`, `BY3 :=
   110B`) - GIREG's register, never W2 - and `BYn SFILL descriptor` is written.
5. Behind the fill W1 to W4 are forgotten with their stamps: `TS03` "regs" and "regm"
   (four values take W1, W2, W3, W4 in that order), "known" (`g + 1 =: s; by =: one; s =:
   g` is `W MOVE s,g`, and `BY3 := by` while W1 still holds s: the forgetting comes
   behind the load).

Built as `val_fill` in `regs.inc`. A constant outside 0 to 255 is not measured and stays
the old code's. One more rule was needed for `BE33`: an OUTPUT the old code writes (the
text of a BYTES of the frame) ends with its CALL, so W1 has the stamp a call gives it
(`gen_statement` in `emit.c`; `BE33` lines 13 and 14).

### 13.3 A call inside the value of a parameter: FREES is moved up around it

Measured with `TS04` (and `BE01` lines 46, 53, 55, `BE28` line 51, `DCL30`, the chat
client's line 5715); the routine of the real compiler that writes the two `ADD2` was NOT
read - `GCALL` (`08019D12`) itself only sends W1 to W4 through SAVRG, stamps W1 and
writes the CALL (direct, or `CALLG` through a pointer, and for a STANDARD routine the
count and one address per parameter).

- The parameters are filled in the order written. A call met while the value of a
  parameter is worked out, when parameters in front of it have been stored, is written
  between `W ADD2 B.10B,offset` and `W ADD2 B.10B,-offset`, where `offset` is the offset
  of the slot whose value is being worked out (30B for the second word parameter, 34B
  for the third, 30B behind a BYTE slot at 24B, 40B behind a descriptor, 44B for the
  value of OUTPUT). R is loaded again behind each of the two.
- Each call of the value has its own pair (`s2(1, f(2) + f(3))`: up, call, down, up,
  call, down - and the first result is saved at the second CALL as any part result:
  `W1 =: B.24B`); a call inside a parameter of that call the same way again (`s2(1,
  s2(2, f(3)))`). What stands behind the call in the value (`f(2) + 1`, `n + f(2)`,
  `ia(f(2))`) is written behind the second `ADD2`.
- A call in the value of the FIRST parameter that is stored has nothing to step over:
  no pair (`s3(f(1), n, f(3))` has one pair, for the third).
- An inner call with a constant in-value: `W ADD2 B.10B,30B; W1 := 4B; CALL` (`BE01`
  line 53); under a handler the second `ADD2` stands behind the handler's call (`BE28`).
- An in-value that is a call and a parameter that is a call (`f(1) inv(f(2))`): the
  in-value first, saved at the next CALL, no pair (nothing is stored yet).

Built in `val_call` and `val_output` (`regs.inc`; `wrap_expr` says which values go this
way). Not measured and left as before (the value is worked out in front of the block): a
WRITE parameter in front of the call, an inner call with an in-value that is worked out
or with a WRITE parameter, a call inside a routine declared in a routine, a slot that
does not lie on a multiple of four, every call the old code writes.

### 13.4 A narrow in-value is cut by the caller

Measured (`NW01` lines 34 to 38, `BE06`, `TS05`): the routine with a narrow in-value that
is never negative takes the whole of W1 (`H1 + 1750B` right behind `BY1 =: B.24B`), and
the caller brings the value in narrow - a data-element of that size with a narrow load
(`BY1 := u1`), a wider data-element or a part result in another register through that
register (`W2 := big; BY1 := BY2`), a constant cut at compile time (`BY1 := 54B` for
300). Built on both sides (`val_call` and `routine_begin` in `regs.inc`, `gen_call` in
`emit.c` for the calls the old code writes). Until this round ours passed the wide
register and cleared the rest in the routine - right between two routines of ours and
WRONG when ours called a routine the real compiler made (a library) with a wide value.

One refinement of the register memory came with it: `Wn AND constant` in a word leaves
the register zero above the bytes of the constant (`val_binary`), so `value AND 127 =:
b; b MON2(dev)` (the chat server at 466B) needs no second mask.

### 13.5 Where PLANC-500 G changes what a program computes (found in round seven; not copied)

| Probe | Source | Real program | The manual, and ours | Cause |
|---|---|---|---|---|
| `TS05` "first" | `m same` with m = 300, `same` taking an in-value of `INTEGER RANGE (0:255)`, as the first value of a routine | 300 | 44 | GIREG gives W1 for m, so no load into W1 is written and nothing cuts the value: `W1 := m; CALL` |
| `TS05` "oper" | `(m + 1) same` | 301 | 45 | the same: the sum is worked out in W1 |
| `TS05` "held" | `m =: b; b same` with a BYTE b | 300 | 44 | after `BY1 =: b` W1 counts as holding b (the case of `BE08`), so the whole word goes in |

Ours clears the rest of W1 in front of the CALL (`W1 AND 377B`) unless it is known to be
zero. `TS05` is a written difference in `tests/bytes/OPEN` with its three places and is
in no run-and-compare list; our program was run under nd500x and prints 44 45 51 44.
**The chat client has one such place**, which makes its written differences six:

| Program address (real) | Line | Source | Ours has |
|---|---|---|---|
| 2146B | 1935 (1250) | `code - XRXXX =: xmxOffset`, `CASE xmxOffset` | `W2 AND 377B` in front of the `JUMPG` |
| 2774B | 1965 (1280) | `code - XMXKXXX =: xmxOffset`, `CASE xmxOffset` | `W2 AND 377B` in front of the `JUMPG` |
| 4740B | 2070 (1385) | `MON1(dev) =: c` | `W1 AND 377B` behind the call |
| 6215B | 2327 (1642) | `carriageRet =: b; b MON2(dev)` | `W1 AND 377B` in front of `CALL MON2` - NEW in round seven |
| 37137B | 6554 (5869) | `MON1(1) =: drained` | `W1 AND 377B` behind the call |
| 37511B | 6619 (5934) | `MON1(1) =: drained` | `W1 AND 377B` behind the call |

The sixth was hidden until now: ours wrote the same bytes as the real compiler there
(the whole word of `carriageRet` went to `MON2`), which was the fault of `BE08` copied
without knowing. With the value 13 the program does the same either way. Whether to
keep any of the six is the owner's decision.

### 13.6 A written difference is held to exact places

`tests/bytes/bytes_nd500.c`, "the exact places of a written difference". The line of a
probe in `tests/bytes/OPEN` may end with `[places: P2146B -/E5CE00FF C8; P2124B 99/9D C8;
D2340B >P110B/>P110B C12]`: per place the area and the offset in the REAL object, the
real bytes and ours in hexadecimal (`-` for none), and the `BUGS.md` entry. The two
objects are laid over each other with the stated places taken out; every stated place
must be there exactly, every other byte must be equal, and every address field must
point at the same thing counted through the places (so the CASE tables of the chat
client, which point behind the masks, are checked and not stated). A jump over a place
has another distance: that byte is a place of its own. An address field that points
somewhere else on purpose is stated by its targets (`>P110B/>P110B`, `CS08`). One byte
that is not stated, or a stated place that is no longer there, FAILS the test; there is
no count that is allowed. Such a probe is printed as `written` and counted with the
open ones.

Held this way now: `CHAT` (16 places: the six instructions and ten jump distances),
`RM07` (1), `PT01` (4), `CS08` (2), `CS09` (3), `FL04` (3), `PKU08` (3), `BE40` (1),
`BE06` (2), `NW01` (5), `TS05` (3). NOT held this way, and why: `PL01` (its written
difference stands beside open ones - `W2 LADDR q` where ours writes `W2 := address`, and
register choices that follow), `PKR05` (a written difference, A18, beside an open form,
C10). Those two are open as a whole, as before.

### 13.7 What was asked and not done in round seven

- C12 (a nested routine before its outer routine's entry, a call under a handler, FOR
  over a list, FOR without `LOOPI`), C10's other forms, `BE16`, `BE24`, `BE29`, `GEN03`,
  `USE01`, `BE22`, `BE10`, `x + 0` in ASSM, `SC03`: not touched.
- The frame words of the set operators, of NEW of an array and of a routine inside a
  routine are still not in the front end's list; unit cases for the two limits of the
  back end that round six added; the routine that writes the test of a BOOLEAN part
  result (`RM14`): not done.
- Not verified, as before: the order inside one statement with both a text and a set
  constant; an array of records as a component or as a local; a CASE value without a
  group reaching the end; why lowest index 0 makes a whole array a data descriptor;
  `ADDR(a(i))` with a held index.
- Seen and not followed: `PL01` has `W2 LADDR q` for `ADDR q` of a POINTER data-element
  where `ADDR r1` of a record is `W1 := address` - the rule between the two forms is
  not measured.
- Answered: the byte of a CASE selector is not taken again by the next selector of the
  routine (`TS02` "twosel"); a narrow part result is saved in its own size (`TS01`).

### 13.8 The proof for the other targets

The change in `src/planc/fe/lower.c` (two fields of the lowering, one line in `frame_alloc`,
one in `note_hidden`) and `src/planc/ir/ir.h` (`ir_hidden.before`) was tried on ONE snapshot of
the tree, built twice - as it is, and with those lines taken out: the ND-100 text
(`--target 100`) and the host C text (`--emit c`) of every probe of `tests/oracle100`,
`tests/oracle`, `tests/host/probes` and the corpus were compared file by file: 825
sources; the ND-100 text is the same for all 825 (428 give a text, 397 are refused with
the same message), the host C text is the same for all 825 (568 give a text, 257 are
refused with the same message); none differs. (The ND-500 text differs for 302 of them:
the change is for that target.)

## 14. Round eight: text moves, SHIFT, the constant 0, the end of a handler, and what the corpus programs showed

2026-10-12. New probes (listings in `tests/bytes/golden`): `be/TM01` (text moves), `be/SH01`
(SHIFT), `be/IP02` (operations in place), `be/NW03` (the constant 0; a constant with a
name), `be/CO01` (forms first met in the corpus programs), `be/RM16` (a register stored
into a place that needs a register). Everything below is built unless it says "not
built"; the comment block at each rule names the same evidence.

**After round eight: 227 probes, 185 match byte for byte, 42 are open** (162 of 210 at the
start), 14 of the open ones written differences held to their exact places. All 13 corpus
programs that PLANC-500 G compiles are in the test (14.5).

| Step | Where | Probes matching after it |
|---|---|---|
| start of round eight | | 162 of 210 |
| the text move in the register memory; the text of OUTPUT that is a whole BYTES with another lowest index (14.1) | `regs.inc`, `val_text_move`, `val_output` | 163 of 214 with the new `TM01` (`GEN03`, `GEN35`; the four new probes wait for the next steps) |
| SHIFT (14.2) | `regs.inc`, `eval` | 164 and the new `SH01` (`BE37`, `BE38`, `BE39`, `HST05`) |
| add and subtract in place with a component as the operand (14.3) | `regs.inc`, `in_place_form` | `IP02` |
| `x + 0`: the left operand is loaded; the constant 0 beside a narrow value makes a word operation (14.3) | `regs.inc`, `eval`, `val_binary`; `src/planc/fe/lower.c`, `binary` | 172 (`NW02`, `NW03`) |
| the end of a handler forgets nothing by itself (14.4) | `emit.c`, `gen_statement` | 173 (`BE16`) |
| inside a later handler the earlier handler is in force (14.4) | `src/planc/fe/lower.c`, `N_ON` | 174 (`BE13`) |
| eleven corpus programs come into the test | `tests/bytes` | 180 of 225: five match at once, six do not |
| a register stored into an element or a component; MININDEX / MAXINDEX beside constants; the address of an element of an array parameter; a relation with calls as a parameter (14.5) | `regs.inc`; `src/planc/fe/lower.c`, `fold_measured` | 185 of 227 (`CHATLIB`, `KEYPROB`, `CHATTST`, the new `CO01`, `RM16`); `CHATMON`, `CHATUI`, `TESTUI` are down to one written difference each |

### 14.0 The open probes, sorted again by today's first difference

Every one of the 37 that were open and not held to places at the start was read again,
our instruction list against the real one in order (jump distances and call targets left
out). Twelve of them match now; `PL01` and `PKR05` are the two with a written difference
beside open ones. The 42 open lines of today:

| BUGS.md | Cause | Probes |
|---|---|---|
| C10 (10) | a component of an element of an array of records: `BY RLADDR array(Wn)`, then `R.offset` (`AL01`, `GEN22`, `PKR06`); an array inside a record behind a pointer: `LADDR` into a word of the frame (`BE35`); a whole-byte component of a RECORD PACKED is loaded before it is converted, and stored through a register (`BE11`, `BE14`); NEW through a word of the frame (`BE18`); a record parameter passed on, the copy of a record (`BE26`, `BE27`); add in place inside USING (`USE06`) | |
| C10 + A18 (1) | `PKR05`: the written difference (a halfword read one byte in front of an 8-bit component) and beside it `BY RLADDR R.4B` for a record inside a record | |
| C12 (9) | a routine inside a routine lies before the entry of its outer routine (`GEN07`, `BE15`); FOR over a list and the list operators (`BE19`, `BE41`, `BE42`); FOR that ends with an add and a compare (`FR01`, `FR02`, `BE21`); the descriptor words of an array pointer (`BE20`) | |
| C12, written (1) | `CS08` | |
| C8 (3) | STANDARD routines and MONITOR_CALL through the old code (`BE24`, `BE29`); a value of an enumeration found in the register behind a store into a component of some bits (`PKU07`) | |
| C8, written with open beside it (1) | `PL01`: `W2 LADDR q` for `ADDR q` of a pointer, and register choices that follow | |
| C8, written (11) | `CHAT`, `CHATMON`, `CHATUI`, `TESTUI`, `RM07`, `PT01`, `BE06`, `BE40`, `NW01`, `CS09`, `TS05` | |
| C9 (2) | stack demand: `USE01` (three USING blocks), `BE22` (part results of the set operators) | |
| C9, written (1) | `FL04` | |
| C11 (1) | `BE10`: the index of a two-dimensional array with constant indexes is one constant | |
| C13 (1) | `SC03`: a set type of more than 256 members | |
| A2, written (1) | `PKU08` | |

### 14.1 The text move ("text =: bytes"), from the listings of `TM01`, `GEN03`, `GEN35`, `BE14`

The routine of the real compiler that writes it was NOT read. In the order written:

1. The source: a string literal, and BYTES of the module with lowest index 0, have their
   descriptor as data. Every other source takes a temporary of eight bytes and its
   descriptor is built there: BYTES of the frame with lowest index 0 `Wn LADDR first byte;
   Wn =: B.d+4`; with another lowest index `Wn LADDR place of index 0; W ADD3 Wn,lowest,
   B.d+4`; BYTES of the module with another lowest index `W ADD3 address for index
   0,lowest,B.d+4`; then `W MOVE length,B.d`.
2. The target ALWAYS takes a temporary of eight bytes, also when its descriptor is data
   and the bytes stay unused. **These are the 8 bytes of `GEN03`** that rounds four to
   seven could not place (and of the linker worker's `LK05`). A target that is built gets
   `IF < GO` past the move behind its `W MOVE length,B.d`; a source gets none.
3. `W1 CLR; W2 CLR; BY SMOVE source,target`.
4. Behind the move W1 to W4 are forgotten with their stamps (`TM01` "regs", "regm",
   "known").

A whole BYTES of the module with another lowest index as the text of OUTPUT has no data
descriptor either: `Wn := address for index 0; Wn =: R.44B; lowest -> R.50B; highest ->
R.54B` (`TM01` line 66; the rule of `AP02` for a parameter).

### 14.2 SHIFT (`BE37`, `BE38`, `BE39`, `HST05`, `SH01`; GSHIFT was not read)

Value and count are worked out in the order written, as the operands of every operation.
A count NARROWER than the value is first made as wide as the value, like the narrower
operand of any operation - by sign with `X YCONV count,Wn`, a count that is never
negative with a narrow load - and that is code, so it stands in front of the load of a
value that is a data-element (`h1 SHIFT b2`: `BY HCONV b2,H2; H3 := h1; H SHA H3,BY2`).
The count operand of the instruction is a byte: a data-element of ONE byte that no
register holds stands in the instruction (`BY SHA BY2,b2`), a register that holds the
count is named by its low byte, everything else (a wider data-element, an element) is
loaded in its own size. A constant value is loaded in the size of the shift, written with
sign (`BY1 := -6B` for 250).

### 14.3 The constant 0, and operations in place

- **`x + 0`.** Round four had read where the add disappears (`ASSM` `0801B276`); built now:
  the left operand is loaded as for every add and the register holds the result, a part
  result (`IF a + 0 < b` is `W2 := a; W2 COMP b`). `Wn + 0B` after a change of places is
  not written either (`0 + h1`).
- **The constant 0 beside a value of one or two bytes makes the operation a WORD**
  (`NW03` "zero"): `h1 + 0 =: h1` is `H WCONV h1,W1; H1 =: h1`, and `h1 - 0`, `h1 * 0`,
  `h1 OR 0`, `0 + h1`, `IF h1 + 0 < h2` all widen first - where `h1 - 2 =: h1` is
  `H SUB2 h1,2B`. It is the same fact as "a narrow value compared with 0 is widened
  first" (9.4). It changes results: `h1 + 0 + h2` with two INTEGER2 of 30000 is 60000.
  Built in the front end (`binary`) for the ND-500 layout, which the host program
  follows; not for the ND-100 layout (PLANC-100 F was not asked). AND, XOR, `/`, MOD
  with 0 were not measured and are as before.
- **In place** (`IP02`): the operand of `X ADD2` / `X SUB2` may be a component of a
  record of the module or behind a pointer (`W ADD2 t,R.0B`); an operand that is an
  element or `IND` is not done in place; a PLACE that is a component, an element or
  `IND` is never done in place - except inside USING (`USE06`), which the intermediate
  form cannot tell apart. Not built for USING.
- **A constant with a name is not found in a register either** (`NW03` "named": `five =:
  a =: b; five =: c =: d` loads `5B` twice; `IF c3 = blue` behind `blue =: c1 =: c2` is
  `W COMP2 c3,2B`). So `PKU07` is something else: behind a store into a component of some
  bits the register still holds the value of the enumeration. Not built.

### 14.4 Handlers

- **The end of a handler forgets nothing by itself.** The routine that writes `CLRK;
  JUMPG B.x` without a value (it ends at `080140BD`, in front of `LOCNRET` `080140BE`)
  touches none of the three tables in the part that was read (`08014053`-`080140BD`); the
  label behind it is `GENLDEF`, which clears an entry that differs from the label's
  record with its stamp and leaves the others. So the registers the handler body used
  for part results keep their stamps and are given out last behind the handler (`BE16`
  "tmp": W2, W3, W4, then W1). This was the "register choice inside the body of a FOR
  over a list" of the earlier tables - it was never about the FOR.
- **Inside a later handler the earlier handler is in force** (`BE13` line 66: `CALL p;
  IF -K GO; CALL first handler`). RM 7549 says the same: a condition is caught only
  by code after the ON - ENDON group, and of several handlers the nearest one before the place
  where it happens runs. **Ours was wrong
  here against the manual**: no handler was in force inside any handler body, so a call
  that failed inside a second handler left the routine. Fixed for the ND-500 and the host
  (`lower.c`, `N_ON`); the ND-100 layout is as before (not measured on PLANC-100 F).

### 14.5 The corpus programs in the byte test

`tests/unit/test_corpus.c` has 20 sources. Each was compiled with the real PLANC-500 G in
a private copy of a SINTRAN root that holds the include files (`nd500x --monitor`, the
compiler's `LIST ON`, `OPTION OBLIST ON`); object and listing are in `tests/bytes/golden`.

| Program | Real compiler | In `tests/bytes` |
|---|---|---|
| `CHATSV`, `CHATLIB`, `CHATARR`, `CHATCTST`, `CHATKT`, `CHATTST`, `CHATVT`, `KEYPROB`, `SPLITA` | 0 diagnostics | MATCH: the real object byte for byte |
| `CHAT` | 0 diagnostics | written: six instructions (13.5) |
| `CHATMON` | 0 diagnostics | written: `W1 AND 377B` at 3102B, "MON1(ownTerminal) =: rawCh; rawCh =: ch" |
| `CHATUI` | 0 diagnostics | written: `W1 AND 377B` at 6060B, "MON1(1) =: drained" |
| `TESTUI` | 0 diagnostics | written: `W1 AND 377B` at 6310B, "MON1(1) =: ch" |
| `HELLOP` | `ILLEGAL SYNTAX "INISTACK"` (written for PLANC-100) | no real object |
| `ECHOPL`, `ECHOSH`, `ECHOUD`, `FINGER` | no object (the log ends with `ILLEGAL MODULE TERMINATION`) | no real object |
| `SPLITB` | `ARRAY BOUNDS MISSING` | no real object (the corpus test expects that message) |
| `CHATXMS` | a fragment, refused | no real object |

Five matched the moment they came in. The other six showed five things no probe had;
each was then isolated in a probe before it was built:

| Found in | What | Probe | Built |
|---|---|---|---|
| `KEYPROB` 563B | a register that is stored into an array element, a component or through a pointer no longer holds its data-element in the next statement (`f(v) =: st; st =: oa(n); st =: g` is `W1 =: st; W2 := n; W1 =: oa(W2); W MOVE st,g`). Round two had read the end of `GSTOR` as "the entry keeps what the load put there"; round four had found the same for a narrowing store and taken the narrowing for the cause | `RM16`; `CO01` "hold1" to "hold4" | `val_store` |
| `CHATUI` 2747B, `CHATTST` 11031B | MININDEX / MAXINDEX of an array data-element is a constant like any other in arithmetic between constants (`3 + MAXINDEX(ia, 1) + 1` is `W MOVE 11B`) | `CO01` "bnd" | `lower.c`, `fold_measured` (not for the ND-100 layout) |
| `CHATLIB` 1733B (routine xrAddrOf; the two bytes the linker worker saw at 64A2H and 64A6H of the chat server's domain) | `ADDR(buf(0))` of an array parameter: `W1 := 0B; BY1 LADDR IND(B.24B)(W1)` - the rule of `AP02` holds for a descriptor in the frame too | `CO01` "adr", "adn", "adw" | `addr_elem_is_plain`, `eval` |
| `CHATTST` 22404B | a relation as the value of a parameter with calls in it: each call between its two `ADD2`, and the `W STZ` of the relation BEHIND the calls (so the saved first result has the lower word) | `CO01` "relp" | `wrap_expr`, `eval`, `val_jump` |
| `CHATMON`, `CHATUI`, `TESTUI` | the mask behind the out-value of the imported BYTE routine `MON1` | (`BE40`, `NW01`) | written differences |

With `CHATLIB` fixed the DOMAIN of the chat server from our whole chain is the real file
(`domains_nd500`). Three corpus domains are open there for the linker (`CHATARR`: header
sizes of a domain closed with 304 undefined names; `CHATCTST`, `CHATVT`: one bit in three
entries of the link information) - their objects are the real ones.

### 14.6 Where PLANC-500 G changes what a program computes: the new written differences

No new KIND of case was found in this round. Three more PLACES of the known kind (the
out-value of a narrow routine used as the whole register, `NW01` / `BE40`: a routine of
type BYTE that returns more than a byte is taken as it comes; the manual gives the value
of the type):

| Program | Address (real) | Listing line | Source | Ours has |
|---|---|---|---|---|
| `CHATMON` | 3102B | 1169 | `MON1(ownTerminal) =: rawCh; rawCh =: ch` | `W1 AND 377B` between `BY1 =: rawCh` and `W1 =: ch` |
| `CHATUI` | 6060B | 1011 | `MON1(1) =: drained` | `W1 AND 377B` behind the call |
| `TESTUI` | 6310B | 984 | `MON1(1) =: ch` | `W1 AND 377B` behind the call |

And one place where OURS computed something the manual does not give, found by reading
the real object and fixed: the handler in force inside a later handler (14.4).

### 14.7 The proof for the other targets

The three changes in `src/planc/fe/lower.c` (`binary`: the constant 0; `fold_measured`:
MININDEX / MAXINDEX; `N_ON`: the handler in force inside a handler) are each switched
off for the ND-100 layout. Tried on ONE snapshot of the tree, built twice - as it is, and
with the three changes taken out: 844 sources (every probe of `tests/oracle`,
`tests/oracle100`, `tests/host/probes` and the corpus); the ND-100 text (`--target 100`)
is the same for all 844; the host C text (`--emit c`) is the same for 836 and differs for
8 - `BE13`, `CO01`, `KF09`, `NW02`, `NW03`, `SH2`, `CHATTST`, `CHATUI` - which is the
purpose: the host program follows PLANC-500 G, and `e2e_host` holds its results against
the real ones.

### 14.8 What was asked and not done in round eight

- C10: `BY RLADDR` for a component of an element of an array of records, an array inside a
  record behind a pointer, whole-byte components of a RECORD PACKED, NEW, DISPOSE, sets
  of more than one word, routine pointers, STANDARD routines and MONITOR_CALL in the
  register memory (`BE24`, `BE29`): not touched.
- C12: a routine inside a routine before its outer routine's entry, FOR over a list and
  the list operators, FOR without `LOOPI`, the remaining CASE shapes: read only (the real
  forms are in `tests/bytes/OPEN` and `BUGS.md` C12), not built.
- `BE10`, `SC03`, `USE01`, `BE22`, the open parts of `PL01` and `PKR05`: not touched.
- The "not verified" points of rounds four to seven (task 5 of the round): none was taken
  up, except that the 8 bytes of `GEN03` are found (14.1). Still open as listed in 13.7:
  what sets the word `08008E14`; the routines that write the fill of a BYTES, the text
  move and the two `ADD2`; a fill with a constant outside 0 to 255; the FREES forms `TS04`
  does not show; `W2 LADDR q` against `W1 := address`; `ADDR(a(i))` with a held index; why
  lowest index 0 makes a whole array a data descriptor; the routine behind the BOOLEAN
  test rule; the frame words of the set operators, NEW of an array and a nested routine;
  unit cases for the two newest limits of the back end; the order inside one statement
  with both a text and a set constant; an array of records as a component or as a local.
- New and not verified: the fill of a BYTES whose lowest index is not 0 (`val_fill` writes
  `LADDR; =:` for every BYTES of the frame, where the text move of 14.1 has `W ADD3`);
  whether the `X STZ` of a relation that is a value stands behind an operand that is an
  operation WITHOUT a call (kept in front, as before); a constant index into an array of
  records that is a parameter under `ADDR`; the start of the routine that ends at
  `080140BD`; the constant 0 beside a narrow value for AND, XOR, `/` and MOD.

## 15. Round nine: records - the base of a component, BY RLADDR, the block move, addresses

2026-10-12. New probes (listings in `tests/bytes/golden`): `be/RC01` (a component of an
element of an array of records, a record inside a record, an array inside a record with
index 0 in front of the record, the address of an element), `be/RC02` (a record stored
into a record in twelve shapes, a record as a parameter in seven, two levels of records),
`be/RC03` (the index for a record inside an element; a copy and a remembered register).
Everything below is built unless it says "not built"; the comment block at each rule
names the same evidence.

**After round nine: 230 probes, 193 match byte for byte, 37 are open** (185 of 227 at the
start), 14 of the open ones written differences held to their exact places. Of round
nine's seven tasks only the first was done; section 15.6 says what was not.

| Step | Where | Probes matching after it |
|---|---|---|
| start of round nine | | 185 of 227 |
| a component through `BY RLADDR`; an array inside any record through `LADDR` and a word of the frame; a record into a record; an address loaded where it is needed | `regs.inc` (`is_rladdr`, `asm_place`, `val_copy`, `addr_load`), `jumps.c`; `src/planc/fe/lower.c` (`record_through`), `src/planc/ir/ir.h` | 190 of 230 with the new `RC01`, `RC02`, `RC03` (`AL01`, `USE01`) |
| a store through a record pointer leaves a plain local alone; a register stored into a component of a local record forgets it; a record address held as a pointer gets a register of its own; an address as in-value waits for its turn; the address of a record inside a record behind a pointer | `regs.inc`, `lower.c` | 193 (`BE26`, `BE27`, `BE35`) |

### 15.1 The base of a component - routine `080145D8`, read in full

Called with the node of a component (a leaf whose symbol is the component, its record at
offset E); gives back the base - 2 for B, 3 for R, 4 to 7 for W1 to W4 - and the offset.

| The record is | What is done | Read at |
|---|---|---|
| a leaf with a place in the frame, of a record type | `B.offset` (the two offsets added), nothing written | `0801462F`-`08014657` |
| a leaf (a data-element of the module), or one pointer that is a leaf | the KEY is that data-element. A register W1 to W4 holds it (`0801A4E8`): `Wn.offset`, the stamp renewed. Else entry 3 holds it: `R.offset`, nothing written. Else SAVRG for R, the address of the record into R through `0801A71B` with the operation 18 hex, entry 3 := the key | `08014658`-`08014706` |
| anything else - an indexed node, a component (its own base at offset E is set), a pointer that is worked out | the key is 0: SAVRG for R, the address into R through `0801A71B` with 18 hex, entry 3 := 0 | `08014689`, `080146D2`, `08014709`-`08014732` |

`0801A71B` with the operation 18 hex takes the `BY RLADDR` opcode from the table
`0800B0E0` and register 3 (`0801A85F`-`0801A870`), then by the kind of the node: through
a pointer - `R := pointer` by ASSM (`0801AA0F`); indexed - the indexed operand routine
`0801ACCE` with that opcode (`0801AA2E`); a leaf - "which register holds this node"
(`0801A4E8`), SAVRG for that register, then `0801ACCE` (`0801AACF`-`0801AAF6`).
`0801A4E8` (read in full) takes the SYMBOL as the key only for a leaf WITHOUT a base
(`0801A505`); a component is looked up by its node.

So (probes in brackets):

- **a component of an element of an array of records**: the index times the size of a
  record in a register, `BY RLADDR array(Wn)`, then `R.offset` (`RC01` 22 to 32, `GEN22`
  31, 32, `BE35` 35 to 39);
- **a record inside a record**: R := the outer record as for any component, then
  `BY RLADDR R.offset`, one per level (`RC01` 41 to 45, `RC02` 65 to 67); in a local
  record `BY RLADDR B.offset` (`RC01` 66);
- **R keeps nothing through BY RLADDR, and the outer record is loaded again every time**:
  `r1.cin.ia + r1.ca` is `R := r1; BY RLADDR R.10B; W3 := R.0B; R := r1; W3 + R.0B`
  (`RC01` 45), and `q.cin.ib` behind `q.ca` loads `R := B.24B` again although R held q
  (lines 56, 57) - the SAVRG for R comes before the outer record is looked at.

### 15.2 An array inside a record (`0801A915`-`0801A987`)

For every record the array is written as the component it is, its address is taken with
`Wm LADDR` into the register GIREG gives and stored into a word of the frame that is
free again at once, and the element is `IND(B.t)(Wn)`:

| The record | Code | Probe |
|---|---|---|
| of the module | `R := address; W1 LADDR R.10B; W1 =: B.24B` | `GEN22` 21 |
| a local | `W2 LADDR B.24B; W2 =: B.204B` | `BE35` 31 |
| a record parameter | `R := B.24B; W2 LADDR R.30B; W2 =: B.40B` (R is kept for the next statement) | `BE35` 19, `RC01` 55 to 58 |
| behind a pointer a register holds | `W4 LADDR W2.0B` | `BE35` 59 |
| an element of an array of records | `W4 := 100B; BY RLADDR ra(W4); W3 LADDR R.37777777774B` - the register of the LADDR is given out BEFORE the index of the element | `RC01` 51 |
| index 0 in front of the record | the offset below zero as it is, in the four-byte form | `RC01` 48 |

What the record's address needs is worked out first, then the index (`RC02` 68).

### 15.3 A record stored into a record - the block move `08015478`, read in full

GSTOR sends a store whose source has a record type there (`08016094`). It takes the
smaller of the two sizes, asks the store test `0801C234` - the one that says whether a
store may be one MOVE - unless the destination is indexed, and when the answer is no:
GIREG, the ADDRESS of the destination into that register through `0801A71B`, the register
in use, and the destination is written `Wn.0B`. Then the source by ASSM with `BY BMOVE`,
the destination, the length. Nothing is forgotten.

| Source | Destination | Code (`RC02`, routine "cops") |
|---|---|---|
| module | local | `BY BMOVE r1,B.24B,21B` |
| `IND(rp)` | local | `BY1 LADDR B.24B; R := rp; BY BMOVE R.0B,W1.0B,21B` |
| local | `IND(rp)` | `W2 := rp; BY BMOVE B.45B,W2.0B,21B` |
| `IND(rp)` | module | `W4 := address; R := rp; BY BMOVE R.0B,W4.0B,21B` |
| element | local | `W1 := i; W1 * 21B; BY BMOVE ra(W1),B.24B,21B` |
| local | element | `W2 := i; W2 * 21B; BY3 LADDR ra(W2); BY BMOVE B.24B,W3.0B,21B` |
| element | element | `W1 := 63B; BY4 LADDR ra(W1); W2 := 42B; BY BMOVE ra(W2),W4.0B,21B` |
| a record inside a record | module | `R := address of w1; BY BMOVE R.4B,r2,21B` |
| module | a record inside a record | `BY BMOVE r1,R.4B,21B` |
| a record parameter | local | `BY1 LADDR B.30B; BY BMOVE IND(B.24B),W1.0B,21B` |
| what a call gave back | local / module | `BY2 LADDR B.41B; R := W1; BY BMOVE R.0B,W2.0B` / `W2 := address` (`BE26`, `BE27`) |

Ours forgets what the copy wrote (`block_note`); PLANC-500 G does not, and no case was
found where that changes a result (`RC03`, routine "stale": a component of a local record
is not remembered after a store anyway).

### 15.4 An address is loaded by the instruction that needs it

"ADDR place" and a record as a parameter, in-value or out-value are address nodes: never
moved (GSTOR `0801627F`), and brought into a register only when the store, the parameter
or RETURN is written - in the register that is given out THEN. By then the store has
forgotten the register that held the destination, so that one is the first to be taken:
`ADDR(ra(2)) =: rp; i =: x; ADDR(ra(i)) =: rp; ADDR(ra(i + 1)) =: rp` puts the address
into W1 three times (`RC01` 35 to 38); worked out where it stands it would be W1, W3,
W4. The forms: `Wn := address` (a data-element of the module), `Wn LADDR B.d` and for a
whole record `BYn LADDR B.d` (`RC02` 49, 70), `R := outer; BYn LADDR R.offset` (a record
inside a record, `RC02` 59), `BYn LADDR Wm.offset` (the same behind a pointer in a
register, `BE27` 44), `BYn LADDR array(Wm)` (an element of an array of records).
A pointer or the word of a record parameter that stands for its record is loaded and
stored too (`W2 := B.24B; R := B.10B; W2 =: R.24B`, `RC02` 47), into a register of its own
also when a register holds the pointer (`W3 := W2`, `BE26` 56).

To say these the intermediate form has two new marks, read by the ND-500 back end only
(`src/planc/ir/ir.h`): `ir_expr.rec_addr` (the value is the address of a record the source
named as a record) and `shape` 3 on `IRX_AT` (an element of an array inside a record
behind an address, said a second way in `c`); and for the ND-500 layout a record inside a
record is lowered as "the component of the record at ADDR(outer.inner)".

### 15.5 Smaller rules found on the way

- A constant index into an array of records is multiplied by the size of a record when
  the program is compiled (`W3 := 100B`, `GEN22` 32).
- A place that is a component of a LOCAL record is never added to in place (`RC03` 29,
  33), and a register stored into it does not hold it afterwards (`BE35` 33, 34).
- A store through a record pointer or into an array inside a record behind one cannot
  change a plain local or parameter: ours keeps those in their registers now (`BE35` 22,
  23). A component of a local record is still forgotten.
- A component of a record inside an element of an array of records, loaded into a
  register with a CONSTANT index: index and value share one register (`W1 := 30B;
  BY RLADDR ra(W1); BY RLADDR R.4B; W1 := R.0B`, `RC03` 19, 20), where the component of
  the element itself has two (`RC03` 21). Built as measured; the place in `0801A71B`
  that does it (`0801AACF`-`0801AAEB`) was read, why the register of the load counts as
  holding the inner record was not found.

### 15.6 Where PLANC-500 G changes what a program computes (round nine)

No new KIND. One more PLACE of the kind of `PT01` (a store through a pointer forgets
nothing): `GEN22` lines 30 and 31, "9 =: IND(ip); ra(i).a =: x" - `W4 * 40B` with the `i`
that was loaded three statements before. Ours loads `i` again. It is the only thing left
in `GEN22`; the probe is open under C8 and its exact places are not stated yet.

### 15.7 What was asked and not done in round nine

- Task 1, the rest of the C10 group: `BE11`, `BE14` and the open part of `PKR05` (a
  whole-byte component of a RECORD PACKED through a register - the intermediate form
  must say PACKED); `BE18` (NEW through a word of the frame); `USE06` (add in place
  inside USING; and "USING pointer" as one `W MOVE`, seen at line 17 and not measured
  further); `PKR06` (the register of a `GETBF` of an element of an array of records is
  given out behind the index; `packed.inc`). `GEN22` and `PL01`, `PKR05` are not held to
  exact places.
- Tasks 2 to 6 were NOT touched: C12 (nested routines, FOR over a list and the list
  operators, FOR without `LOOPI`, array pointer descriptors), the old code paths
  (STANDARD routines, MONITOR_CALL, sets, routine pointers), `PKU07`, `BE22`, `BE10`,
  `SC03`, the open parts of `PL01`, and every point of the "not verified" lists of 14.8
  and before. (`USE01`, listed under stack demand, matches since the record forms are
  built; which of them took its extra word of the frame away was not read.)
- What still goes through the old code (`eval_old` and the fence in `gen_statement`):
  calls of STANDARD routines, calls through a routine pointer, calls of a routine
  declared inside a routine, MONITOR_CALL, NEW and DISPOSE, the list operators and FOR
  over a list, the set operators on sets of more than one word and a set membership
  stored as a value, an OUTPUT whose text is BYTES of the frame, a call with a WRITE
  parameter that is no data-element or with a part of an array whose bound has a call
  in it, `:=:` on a place that needs a register, an array pointer stored into another,
  the fill of a BYTES with a constant outside 0 to 255, and the addresses `addr_known`
  does not name (through a pointer, of a component that is no record, of an element of
  a local array of two or four bytes, of an array of records that is a parameter).
- Not verified: the last row of 15.5; an index inside the LADDR of an array in a record
  inside an element; a record address held as a pointer when a register is asked for by
  number; `ADDR(a(i))` of a local array of two or four bytes; the destination of a block
  move that is a record inside a record and must go through a register (written as
  `BYn LADDR R.offset` by the reading of `0801A71B`, no probe).

### 15.8 The proof for the other targets

The changes in `src/planc/fe/lower.c` (`record_where`, `record_through`, `record_block`,
`record_address`, `field_place`, `field_elem_place`, the constant index) are each taken
for the ND-500 layout only (`data_layout != 100`); `src/planc/ir/ir.h` got one field
(`rec_addr`) and words in the comment of `shape`. Tried on ONE snapshot of the tree,
built twice - as it is, and with every one of those places switched off: 852 sources
(every probe of `tests/oracle`, `tests/oracle100`, `tests/host/probes`,
`tests/ndlink/order` and the corpus). The ND-100 text (`--target 100`) is the same for
all 852 (444 give a text, 408 are refused with the same message). The host C text
(`--emit c`) is the same for 836 and differs for 16 - `ECHOPL`, `ECHOSH`, `ECHOUD`,
`FINGER`, `BE11` (two files of that name, in `tests/oracle` and `tests/oracle100`), `BE27`,
`BE35`, `PKR05`, `PKR06`, `RC01`, `RC02`, `RC03`, `AL01`,
`USE01`, `GEN22` - the programs with a record inside a record or a constant index into an
array of records: the same storage reached by the other form, which `e2e_host` holds
against what the real programs print.

## 16. Round ten: routines inside a routine, FOR without the loop instruction, and a limit the manual has worked out once

2026-10-12. New probes (listings in `tests/bytes/golden`): `be/NR01` (routines declared
inside a routine: their temporaries, values that are worked out as their parameters, a
FOR inside one), `be/NR02` (a WRITE parameter, an array parameter, an error exit under a
handler), `be/FR05` (FOR over a control variable that is never negative, of an
enumeration, with a limit of another size - sixteen loops), `be/FR04` (an enumeration IN
REVERSE: a written difference), `be/FR06` (a loop that changes its own limit: a written
difference and an open decision). Everything below is built unless it says "not built".

**After round ten: 235 probes, 201 match byte for byte, 34 are open** (193 of 230 at the
start), 16 of the open ones written differences held to their exact places. Of the
round's six tasks the first was done in part (nested routines, FOR without `LOOPI`); 16.6
says what was not.

| Step | Where | Probes matching after it |
|---|---|---|
| start of round ten | | 193 of 230 |
| two constant indexes of a two-dimensional array are one constant | `src/planc/fe/lower.c`, `element` | (`BE10` waits for the next step) |
| `:=:` on a place that needs a register | `regs.inc`, `eval` `IRX_CHANGE` | 194 (`BE10`) |
| a routine declared inside a routine: its code in front of the entry of the routine around it, written by the register memory; its calls; no second `CLRK; JUMPG` behind a closing RETURN | `emit.c` (`nested_statement`, `emit_unit`), `regs.inc` (`val_call`) | 196 (`GEN07`, `BE15`), and the new `NR02` |
| such a routine has a pool of temporaries of its own, right behind its locals | `emit.c` (`frame_plan`, `frame_rewrite_text`) | 198 of 232 (`NR01`) |
| FOR that ends with an add and a compare; the start value from a narrower data-element with sign | `src/planc/fe/lower.c` (`lower_for_range`, `for_keeps`), `src/planc/ir/ir.h` (shape 4 on `IRX_STORE`), `regs.inc` (`val_store`) | 201 of 235 (`FR01`, `FR02`, the new `FR05`); `BE21` has only set operators left; `FR04` and `FR06` are written |

### 16.1 A routine declared inside a routine (`GEN07`, `BE15`, `NR01`, `NR02`; the routines of PLANC-500 G that write it were NOT read)

In the order of the object:

1. **The code lies in front of the entry instruction of the routine around it**, in the
   order declared, with no jump around it: `ENTD; L =: B.slot` ... of each, then the
   `ENTS` (or `INIT`) the callers of the outer routine go to (`GEN07`: 0B, 20B, `ENTS` at
   33B). A statement can never stand in front of such a routine: PLANC-500 G answers
   `ILLEGAL SYNTAX "ROUTINE"` to a routine declared behind a statement (a throw-away
   probe of this round; **our front end takes that source - not looked at further**).
2. **Its statements are written like any others**, with the register memory starting
   empty: `q + x =: y; y + p RETURN` is `W1 := B.44B; W1 + B.34B; W1 =: B.54B;
   W1 + B.24B; CLRK; JUMPG B.40B`. "value RETURN" loads W1; an ENDROUTINE right behind a
   RETURN writes nothing.
3. **A call**: each parameter straight into its word of this frame with the instruction a
   store of it would be (`W SET1 B.74B`, `W MOVE 12B,B.74B`, `W1 =: B.44B` for a value
   that was worked out, `W MOVE B.24B,B.44B`), no `R := B.10B`; `CALL entry,0B`;
   `IF K RET`, or inside such a routine `IF -K GO over; JUMPG B.slot`. A WRITE parameter
   is copied back with `W MOVE B.x,place`, an array parameter is `BY BMOVE descriptor,
   B.x,14B` (`NR02`). A call of an ordinary routine from inside (`NR01` "na") is the
   ordinary call.
4. **The temporaries.** Each such routine has a pool of its own, at the frame counter as
   it stands behind the routine's own locals - in front of the return address of the next
   routine declared. A free temporary of one routine is not used by the next or by the
   body: `NR01` "tmp" has the part results at B.54B (na), B.100B (nb) and B.104B (body,
   twice). The front end's frame has no room there, so the back end moves every word the
   front end placed behind such a pool up by its size (`frame_plan`; the words of the
   list of such a routine - the limit of a FOR in "acc" - come from its pool).

### 16.2 FOR that ends with an add and a compare (`FR01`, `FR02`, `BE21`, `FR05`)

`X LOOPI` / `X LOOPD` is written only for a control variable WITH sign whose limit is a
constant, a data-element of the variable's own size, or a word that was worked out
(`FR05` lines 16 and 24: a range (-100:100), `FOR b1 IN 1:b2`). The other forms:

| Control variable, limit | End of a round | Probe |
|---|---|---|
| an enumeration | `W INCR d; W COMP2 d,6B; IF <<= GO` | `BE21` 20, `FR05` 21 |
| four bytes, a narrower data-element | `W INCR i; H WCONV h1,W1; W COMP2 i,W1; IF <= GO` (`BY1 := u2` for one that is never negative) | `FR01` 22, `FR05` 22, 23 |
| one or two bytes with sign, a data-element of another size | `H WCONV h1,W1; W1 + 1B; H1 =: h1; BY HCONV b2,H2; H1 COMP H2`; with a wider limit `BY WCONV b1,W1; W1 + 1B; BY1 =: b1; BY WCONV BY1,W2; W2 COMP n` | `FR05` 25, 26 |
| one byte, never negative | `BY1 := u1; W1 + 1B; BY1 =: u1; H1 COMP 7B; IF <= GO` | `FR02` 24, 25 |
| two bytes, never negative | `H1 := v1; W1 + 1B; H1 =: v1; W1 COMP 7B` | `FR05` 15, 17 |
| the same with a data-element as limit | `.. BY2 := u2; H1 COMP H2` / `.. H2 := v2; W1 COMP W2`; in front of the first round `BY1 := u1; BY2 := u2; H1 COMP H2; IF > GO` | `FR05` 18, 19 |
| the same IN REVERSE | `BY1 := u1; W1 - 1B; BY1 =: u1; H1 COMP 5B; IF >= GO` | `FR05` 20 |
| one byte, never negative, a limit that is worked out | the limit in a WORD (`W1 =: B.24B`), then `BY1 := u1; W1 + 1B; BY1 =: u1; H WCONV H1,W2; W2 COMP B.24B` | `FR05` 28 |

For a variable that is never negative the compare is made with THE REGISTER AS THE ADD
LEFT IT, not with the byte that was stored - that is what ends `FOR u1 IN 0:255` (255 + 1
is 256 in the register). The intermediate form says it with a store whose value is its
uncut source (`ir.h`, shape 4 on `IRX_STORE`); the host back end has always given the
source as the value of a store, so it runs the same loop.
The start value: a narrower data-element with sign is one conversion into the variable
(`H WCONV h1,i`, `FR05` 27 and 29), a value of an enumeration a plain `W MOVE 2B,c`
(`FR04` 16).

### 16.3 Where PLANC-500 G changes what a program computes (round ten)

Two new kinds. Both are in `tests/bytes/OPEN` with their exact places.

| Probe | Source | The real program | The manual | Ours |
|---|---|---|---|---|
| `be/FR04` | `FOR c IN REVERSE red:blue` (an enumeration, down to its first value), with `WHILE s < 12` in the body | prints 3 5 **12**: the round ends with `W DECR c; W TEST c; IF >>= GO`, a compare without sign, and below the first value comes -1, the largest number without sign - the loop only ends through the WHILE (without it, never: the first version of `FR05` did not come back) | RM 7157: REVERSE counts down to the lowest value of the range - 3 5 **8** | 3 5 8: `IF >= GO`, with sign, when the limit is the first value or no constant (`BUGS.md` C12) |
| `be/FR06` | four loops with `1 =: limit` in the body: `FOR i IN 1:n`, `FOR i IN 1:h1`, `FOR u1 IN 1:u2`, `FOR i IN 1:n + 1` | prints **1 1 1** 4: a limit that is a data-element is read again at every round | RM 7146, 7148: the bounds are worked out once when the loop starts, and a change to them in the loop does not change how it runs - **3 5 4** 4 | **1** 5 4 4 (`BUGS.md` C15) |

**The first loop of `FR06` is the open decision of this round.** `W LOOPI i,n` with n a
data-element has been ours since the back ends were started, in every probe and in the
chat programs, and it is what PLANC-100 F writes too (`LDT I n` at every round). By the
manual the limit must be copied wherever the compiler cannot show that the loop leaves n
alone - and with a call in the body it cannot. Doing that takes the real bytes away from
most loops of real programs (the chat server among them). It was NOT changed. The forms
added in this round read the limit at every round only when the statements of the loop
plainly cannot change it (`for_keeps` in `src/planc/fe/lower.c`), so they never add a place
where ours leaves the manual.

### 16.4 Smaller rules

- Two constant indexes of a two-dimensional array are one constant (`W2 := 6B` for
  `m(1,2)` of `m(0:2,0:3)`; `BE10` 44, `BE15` 34 to 36). One constant index beside one
  that is none: not measured, as before.
- `value :=: place` on a place that needs a register: the value first, with its own
  index, then the index of the place in the next register (`W3 := 1B; W2 := ia(W3);
  W4 := 5B; W SWAP ia(W4),W2`, `BE10` 82).

### 16.5 The proof for the other targets

Two places of `src/planc/fe/lower.c` changed (the two constant indexes; `lower_for_range` with
`for_keeps`), both for the ND-500 layout only; `src/planc/ir/ir.h` got words in the comment of
`shape`. Tried on ONE snapshot of the tree, built twice - as it is, and with those two
places switched off: 878 sources (every probe of `tests/oracle`, `tests/oracle100`,
`tests/host/probes`, `tests/ndlink/order` and the corpus). The ND-100 text
(`--target 100`) is the same for all 878 (478 give a text, 400 are refused with the same
message). The host C text (`--emit c`) is the same for 864 and differs for 14, which is
the purpose: `BE10` (two files of that name, in `tests/oracle` and `tests/oracle100`),
`BE15`, `DA10`, `DM1`, `MD1`, `MX1`, `MX2` (two constant indexes), `BE21`, `FR01`, `FR02`,
`FR04`, `FR05`, `FR06` (FOR). `e2e_host` holds what those programs print against the real
ones.

### 16.6 What was asked and not done in round ten

- Task 1: FOR over a list and the list operators (`BE19`, `BE41`, `BE42`) and the
  descriptor words of an array pointer (`BE20`): not touched.
- Task 2, the old code paths: only two left the old code - calls of a routine declared
  inside a routine with their statements, and `:=:` on a place that needs a register.
  **The fence and the old functions are still there.** Still through the old code: calls
  of STANDARD routines and through a routine pointer; MONITOR_CALL, NEW, DISPOSE; the
  list operators and FOR over a list (its body, inside a routine declared in a routine
  too); the set operators on sets of more than one word and a set membership stored as
  a value (`BE21`, `BE22`, `SC03`); OUTPUT whose text is BYTES of the frame; a call with
  a WRITE parameter that is no data-element or with a part of an array whose bound has
  a call in it; `:=:` on a component of some bits; an array pointer stored into
  another; a fill with a constant outside 0 to 255; the addresses `addr_known` does not
  name.
- Tasks 3 to 6 (`BE11`, `BE14`, `PKR05`, `BE18`, `USE06`, `PKR06`, `PKU07`, `BE22`, the
  places of `GEN22` and `PL01` and the probe that shows `GEN22`'s fault, every point of
  the "not verified" lists): not touched.
- Not verified in what was built: what PLANC-500 G keeps in its register memory behind
  the store that ends a round of a FOR over a variable that is never negative (ours
  reads the variable again); a routine inside a routine whose frame holds a word of the
  front end that is not in `ir_hidden` (the pool then starts behind it); a FOR over a
  list inside such a routine; a control variable with sign and a limit that is a
  narrower data-element WITHOUT sign when the variable is not four bytes, and a wider
  limit without sign (both keep the loop instruction with a converted copy, as before).
- **Measured 2026-10-18 (PLAN D12, `docs/measurements/nd500-for-and-nested-2026-10-18.md`):** the register memory behind
  the FOR store: ours equals the real object (`FX01`). The limit without sign: the real compiler writes no loop
  instruction and compares without sign when the limit is as big or bigger (built, `FX02`; section 2 there has the table).
  The routine with a word not in `ir_hidden` and the FOR over a list in it: the only such words are those of a set
  relation with a worked-out side, whose order differs from the real one in a plain routine too (`BUGS.md` PD6, open);
  a FOR over a list in a routine inside a routine without such a word is the real object (`NH03`).

## 17. Round eleven: lists, NEW and DISPOSE, STANDARD calls, MONITOR_CALL, USING

2026-10-12. Probes that became the real object: `be/BE41`, `be/BE42`, `be/BE19`, `be/BE18`, `be/BE24`,
`exp/USE06` (all with a packed real domain in `tests/ndlink/order`). After the round: 207 of 235 match, 28 open.

What was built, and where the real listing says so:

1. **FOR over a list** ends a round with `W MOVE R.4B,cur; W TEST cur` (one MOVE through R, then a test in memory):
   `lower.c` marks the next-record place as a component through a pointer (shape 1).
2. **INSERT, APPEND, REMOVE** (`val_list` in `regs.inc`): `W2 := address of head; W1 := q` (both loaded again,
   every register forgotten at the start); INSERT has no `W TEST` (the load sets the condition); APPEND and REMOVE
   `W3 := offset; CLRK; CALL #APPD / #REMV; IF K RET` - also in a routine with a handler (BE41 line 22). W1 is NOT
   stamped by that call: the next value goes to W1 again.
3. **NEW** gives its address back through a word of the frame (`CALL #NEW; W1 =: B.24B`, then the store moves it:
   `W MOVE B.24B,q`); **DISPOSE** is `W1 := q; CALL #DISPOSE; IF K RET`. NEW of an array: the three words of the
   descriptor come from the pool at the statement that stores the lowest bound (`IRH_NEW_DESC`, 12 bytes), the count
   of members is worked out when both bounds are constants (`W1 := 3B; W1 * 4B`), and the address for index 0 is ONE
   expression `NEW + lowest * -size` with the call as its left operand.
4. **The descriptor words of a module array pointer** (`ADDR array =: ap`, MININDEX / MAXINDEX) are reached through R
   like a component of a module record (`R := address of ap; W1 =: R.0B`).
5. **A call through a routine pointer that is a data-element** is `CALLG pointer,0B`; `ADDR routine` takes the
   register GIREG gives.
6. **STANDARD calls** (`val_std_call`, `std_arg`): a constant goes into a word with MOVE (also 1, not SET1); a value is
   worked out and stored into a word; an element's address: the register for the address first (W2), the index next
   (W3); the words of the parameters stay taken to the end of the statement (`p(sf(sf(3)))` needs two). No `IF K RET`.
7. **MONITOR_CALL** (`val_mon_call`): the same parameters; storage at a pointer that is a data-element
   (`IND(ip)`, a record parameter) is `W MOVE pointer,B.x` and passed through IND; a component of a record is
   `Wn LADDR R.off` into a word.
8. **USING** (BE: `exp/USE06`): `USING gp` with gp a data-element of the module is `W MOVE gp,B.50B` (only a record
   PARAMETER goes through W2); a component named alone inside USING is added to IN PLACE (`R := hidden pointer;
   W ADD2 R.0B,144B`), written `gp.num` it is not. The parser marks the name (`NF_USING_NAME`), the lowering sets
   `from_using` on the `IRX_AT` (`ir.h`). The unit case `be_nd500.using` pinned the register form for a module pointer:
   changed, with the real listing quoted in its comment.

### 17.6 What was asked and not done in round eleven

- `BE20` is not closed (its line of `tests/bytes/OPEN` lists five causes).
- `BE29`: every instruction matches; the frame is 68B in the real object and 44B in ours. The real compiler never
  uses a descriptor word of a MONITOR_CALL again (B.34B, B.44B, B.50B, B.5C in turn). Not built: which rule frees
  one for an ordinary call (AP03) and not for these was not found.
- Not started: sets over one word and more (`BE21`, `BE22`, `SC03`), OUTPUT of frame BYTES, WRITE parameters that
  are not data-elements, `:=:` on a component of some bits, fills outside 0 to 255, the C10 leftovers `BE11`, `BE14`,
  `PKR05`, `PKR06`, and `PKU07`, `GEN22`, `PL01`, phase 2 todo 7 and 8, and the removal of the fence itself.
- Gates run after the round: unit 162 of 162, `e2e_nd500` 208 of 208, `bytes_nd500` 207 of 235, `bytes_nd500_lengths`
  235 of 235, `domains_nd500` 216, `ndlink_*` green, and `e2e_host`, `host_unit`, `tools_unit` passed (the front end
  changes of `lower.c` and `ir.h` reach the host C back end). The ND-100 gate (`e2e_nd100`) was NOT run: an ND-100
  worker is in the tree; the front end changes (`next->shape`, `desc_word_r`, the NEW lowering, `from_using`,
  `IRH_NEW_DESC`) are meant for the ND-500 layout and were not checked against it.

## 18. Round twelve: array pointers, MONITOR_CALL frames, WRITE places, fills, packed components

2026-10-12. Became the real object: `be/BE20`, `be/BE29`, `be/BE14`, and the new probes `AP04`, `AP05`,
`TX01`, `TX02`, `TX03` (all with their packed real domain). Rules read from the listings:

1. **NIL into an array pointer** is ONE `BY BMOVE 0B,ap,14B` (source the constant 0, both sides named, no
   register given out).
2. **`ADDR array =: ap`** (AP04): lowest index 0 (`ib(0:3)`, `ba(0:3)`, `j1(0:9)`, `j5(0:0)`) is
   `R := address of ap; BY BMOVE pooled-descriptor,R.0B,14B` (the same pooled descriptor an array argument gets);
   any other lowest index is the three stores through R. No W register is given out by the block move. After
   the three stores R is not kept as "address of ap" (`forget_r`, `ir.h`).
3. **`ap =: ap2`** (two module array pointers) gives out no register and stamps none (before: the old code
   wiped every stamp, and the next read took W1 where the real compiler takes W2, with W3 for the index).
4. **NEW of an array with constant bounds**: `W1 := count; W1 * size` is written in W1 itself, not folded and
   not in the register the stamps would give.
5. **MININDEX / MAXINDEX through `IND(q)` of a frame descriptor** is read as a part result like the one of an
   array parameter (shape 2); `a(MININDEX(a,1)) RETURN` then saves the index in a word of the frame and loads
   it again (`W1 := B.30B; W1 =: B.44B; W1 := B.44B; W1 := IND(B.24B)(W1)`), because RETURN loads into W1.
6. **MONITOR_CALL arrays** (BE29): the three words of each array are NEW words of the frame at every array and
   are never given back in the routine (marked 3); single words are given back as before.
7. **A fill with a constant** (TX03): a value outside -128..255 is cut to its low 8 bits when compiled (300 is
   54B, 65535 is 377B, -200 is 70B, -129 is 177B); -128..255 stays as written (-1B, 250). -128 itself not measured.
8. **A WRITE / READ WRITE parameter that is an element or a component** (TX02): after the call
   `W2 := index; R := B.10B; W MOVE R.30B,ia(W2)` (an element); a component or `IND(ip)` goes through a
   register (`W2 := R.30B; R := r1; W2 =: R.4B`). Built as an ordinary store whose source is the slot.
9. **Whole-byte components of a RECORD PACKED** (BE14, BE11, PKR05; `in_packed_rec`): a read that converts
   loads the component first into a register and converts from it (the register of the result is given out
   first); a store of a byte or halfword goes `BY2 := 1B; ...; BY2 =: R.0B`, also for the constants 0 and 1
   (no STZ / SET1, also not for a word: PKR05 line 49). A word component is still moved. A halfword at an ODD
   place of the frame is read the same way even in a record that is not packed (BE11 line 39).

### 18.6 What was asked and not done in round twelve

Not started or not closed, each stays in `PLAN.md` phase 2 and `BUGS.md`: sets (`BE21`, `BE22`, `SC03`),
`BE11` (what is left is `++ qr.q1`, the GETBF / PUTBF form of PKU01), `PKR06`, `PKU07`, `GEN22`, `PL01`,
`:=:` on a component of some bits, OUTPUT of frame BYTES (TX01 was already the real object), the STANDARD /
MONITOR_CALL parameters that `std_arg_plain` does not take, NEW with a call in its size, calls through a pointer
that need code, and the removal of the old-code fence (it still writes those).

## 19. Round thirteen: sets, `++` on a component of a RECORD PACKED, exact places, and what the old code still writes

2026-10-12. Became the real object: `be/BE21`, `be/BE11`, `be/SC03` and the new probe `be/PKI01` (all with their
packed real domain in `tests/ndlink/order`); `be/BE22` is the real object but for ONE place that `nd500-as` cannot
write (`BUGS.md` C16); `be/GEN22` and `be/PL01` are written differences held to exact places. After the round: 219 of
245 probes match, 26 are open (20 written differences held to places, 6 not: `PKR06`, `PKU07`, `OC01` to `OC04`).

What was built, and where the real listing says so:

1. **Every set relation is a loop over the bytes**, also for a set of one word (`IRX_SETREL`, `setrel_code` in
   `regs.inc`). The registers are fixed, not the register memory's: `W STZ flag; [CLRK;] W STZ count; back: W2 :=
   count; BY1 := a(W2); BY3 := b(W2); [BY3 AND BY1 | BY1 AND BY3;] BY1 COMP BY3; IF >< GO end; W LOOPI count,n-1B,
   back; W SET1 flag`. `><`, `<` and `>` use the K flag (`CLRK`, `IF = GO over; SETK`, `IF -K GO end`); `<=` and `<`
   AND the right set into the left one (`BY3 AND BY1`), `>=` and `>` the other way (`BY1 AND BY3`), the sets stay in
   the order the source wrote them. As the condition of an IF there is no flag: the `IF >< GO` and the `IF -K GO` jump
   to the false label. The loop starts at the load of the count (`W2 := count`), so the distance back is 18. Behind
   the code W1 to W3 hold nothing and are stamped in the order W2, W1, W3, so the flag goes to W4 next (BE21 lines 49 to 67
   and 74, BE22 lines 47 to 57).
2. **AND, OR, XOR, NOT on a set of more than one word** is one statement, `IRX_SETOP` (`val_setop`): `W STZ count; back:
   W2 := count; BY1 := a(W2); BY1 OR b(W2); BY1 =: temp(W2); W LOOPI count,n-1B,back`; NOT is `BY1 INV`. The count
   and the bytes of the result are words of the POOL of temporaries (`IRH_SET_TEMP`, `ir.h`): taken at the statement,
   the count first, given back at the start of the next statement that does not keep the pool (`keep_temps` on the
   statement that uses the result). Before, every operator had words of its own for good: the stack demand of BE22 was
   314B and is 50B now, as in the real object. A value worked out once for `x IN (a, b)` is such a word too (BE22 line 76).
3. **`ABS set`** is a number in a register, not a constant in the instruction: `BY2 := 7B; W2 =: i` (`IRX_CONST` shape 1).
   For 128 the real compiler writes a literal of two bytes (`CE 00 80`); `nd500-as` writes `CD 80` (`BUGS.md` C16, one
   place held in `tests/bytes/OPEN`).
4. **The word of a relation as a value is not given back inside its statement** (`i IN (1, 5, 9)` takes three
   different words, B.24B, B.40B, B.44B; BE22 line 69): `res->temp = -1` in `eval`, `IRX_REL`.
5. **A set has at most 256 members and takes 32 bytes** (RM 5551): `INTEGER RANGE (0:300) SET` gets the warning twice and
   the real compiler gives it 32 bytes (`SC03`; `set_shape` in `lower.c`, `layout.inc`). `SC03` has warnings, so the
   harness does not link it unless `ORACLE_LINK_WARNINGS=1` (new, `tools/oracle/planc500-oracle.sh`).
6. **`++` and `--` on a signed INTEGER1 or INTEGER2 component of a RECORD PACKED** (`val_packed_incr`, probe `PKI01`):
   `R := record; Wn GETBF R.K,off,width; Wn + 1B; Wn PUTBF R.K,off,width; W SHA Wn,32-width; W SHA Wn,-(32-width)`, also
   when the value is not used. `K` is the first byte of the four-byte window - the component's offset, or the last four
   bytes of the record when the component lies nearer than four bytes to its end; `off` counts from the LOW end of the
   window: `(K + 4 - end of the component) * 8`. Measured in a record of nine bytes (q1 `R.0B,30B,10B`, q3 `R.5B,30B,10B`,
   q4 INTEGER2 `R.5B,10B,20B`, q5 `R.5B,0B,10B`; an INTEGER component is `W INCR R.1B`). Not built, stops the compile by name:
   a component that is never negative, a local record, a record behind a pointer, a record under four bytes.
7. **`GEN22` and `PL01`** are held to exact places (4 and 9): the stale register of a store through a pointer is the
   same fault of the real compiler as `PT01` (`BUGS.md` C8).
8. **The ND-100 worker took the unwritten jump out of the front end** (`BUGS.md` nd100 D7; the end of the last group of an
   IF without ELSE and of a FOR without EXITWHILE). The ND-500 back end had used that jump to tell the label behind it what
   the registers hold (PLANC-500 G calls its jump routine there and writes no instruction): without it 26 probes that
   matched lost their bytes. The label in front of the pair now carries `slot = 1` (`IRS_LABEL`, `ir.h`; set in `lower.c`
   for the IF and the FOR) and the back end notes the state to the label behind it (`regs.inc`, `IRS_LABEL`).

### 19.6 What was asked and not done in round thirteen

- `PKR06`: the register of a component of some bits of an element of an array of records. An attempt to load the base
  before the register of the read (`load_value`) changed nothing for this statement (the read goes through another path)
  and was taken out again.
- `PKU07`: the compare after a store into an enumeration component needs the identity of the enumeration literal in the
  intermediate form; not started.
- `:=:` on a component of some bits, `--` / `++` on a component of some BITS (PKU01 form), a component as WRITE parameter
  and as FOR variable: not built.
- The four pieces the old code still writes were measured with probes (`be/OC01` to `OC04`, all four give the right
  output on the real machine and ours; none has the real bytes): a STANDARD call with a component through a pointer
  (`OC01`: one register, W2 against ours W1: the fence forgets the stamps), NEW whose size has a call (`OC02`), a call
  through a pointer that needs code (`OC03`) and a part of an array with a call in a bound (`OC04`). Each is a line of
  `tests/bytes/OPEN` with its cause. The fence is not removed: these four statements need it.
- `ndlink` fed the REAL object of `OC02` does not give the real domain (1113 bytes differ): `BUGS.md` N20.

## 20. Round fourteen: the four old-code pieces, NEW with bounds that need code, STANDARD parameters, two packed reads, the fence

2026-10-12. Became the real object, each with its packed real domain: `be/OC01`, `OC02`, `OC03`, `OC04`, `PKR06`, `PKU07`
and the new probes `be/OD01` to `OD06` and `be/OE01`. `be/OE02` is the one new open probe (below). After the round: 232
of 253 probes match, 21 are open (20 written differences held to places, `OE02`); `domains_nd500` 241; `e2e_nd500` 221;
`ndlink_oracle` 75 of 75 links (N20 is closed, 20.7).

### 20.1 NEW of an array: bounds are worked out first, then moved (`OC02`, `OD01` to `OD06`)

Measured with six probes on PLANC-500 G; the listing is the evidence, not a reading of the compiler's routines.

1. A bound that is no constant and no data-element is worked out FIRST, lowest before highest, and a result that is in a
   register is stored into a new pool word (`W1 =: B.40B`). Nothing has gone into the descriptor yet. A result that waited
   over a second call was saved by that call (`OD01`: lowest in B.40B at the second CALL, highest in B.44B behind it).
2. Then the lowest and the highest are moved into the descriptor words, each with `W MOVE source,word` - a constant too,
   also 0 and 1 (`OD04`: `W MOVE 0B,B.30B`; `OD05`: `W MOVE 1B`). Ours had written SET1 and STZ there.
3. The three words of the descriptor are a POOL temporary (12 bytes): the second NEW of a routine takes the same words
   again (`OD05`: both NEW statements use B.24B to B.34B). Ours kept them for good, so the frame was 12 bytes bigger for
   every NEW after the first.
4. The result of the NEW call goes into the next pool word (`W1 =: B.50B` in `OD01`, behind the saved bounds) and
   `BY BMOVE B.24B,ap,14B` ends the statement, with no register given out.

Built: `ir_expr.new_range` marks the two stores of the bounds (1, 2) in `lower_desc_store` and the pool is kept across the
statements of one source statement (`keep_next`); `val_new_range` (`regs.inc`) writes both at the first; `IRH_NEW_DESC` is
a pool word now (`hidden_take`); `val_copy` writes the copy of the descriptor and `NIL =: ap` (until now the old code).
Not measured: a bound that is an operation AND a call at once on both sides; an array of records (`NEW rec ARRAY`).

### 20.2 A call through a pointer that is an element (`OC03`)

After the parameters are stored, the index of the element is worked out (`W3 := k; W3 - 1B`), the CALL saves the registers
(`W3 =: B.24B`), the index is loaded again into the register GIREG gives (`W2 := B.24B`) and the call is
`CALLG table(W2),0B`. A plain index (`k`) is only loaded (`W2 := k; CALLG table(W2),0B`). The registers loaded AFTER the
save hold nothing behind the call, but their stamps stay (the next value of `OC03` line 19 goes to W4, not W2). Built in
`val_call` (`place_inner`, `asm_place`, `ptr_elem_is_plain`).

### 20.3 A part of an array with a call in a bound (`OC04`)

The bounds are worked out first (a call writes W1; the second call saves the first result into the first free word,
`W1 =: B.24B`), the descriptor words come AFTER them (B.30B to B.40B), then `W MOVE r1,B.40B` (highest), `W MOVE
B.24B,B.34B` (lowest), the address, `BY BMOVE`. Before, ours took the descriptor first. Built in `array_param`; a call in a
bound is taken only where no parameter is stored yet (`sub_bound_ok`) - behind a stored parameter FREES would have to move
up and that is not measured for a bound.

### 20.4 STANDARD and MONITOR_CALL parameters (`OC01`, `OE01`, `OE02`)

1. A component through a pointer that is a data-element (`st(rp.f2, g)`): `R := rp; W2 LADDR R.4B; W2 =: B.24B` - the
   register GIREG gives (W2 behind a call). The old code gave W1.
2. A value that is worked out STAYS IN ITS REGISTER until the CALL, which saves it into the next free word (`OE01`
   `st(dbl(k) + 1, ia(k * 2))`: the address of the element is in B.24B, the sum is saved at the CALL into B.30B). Built in
   `val_std_call` (the text of that operand is made behind `call_clobber`); the MONITOR_CALL still stores at once, and no
   probe tells them apart yet.
3. A value that has calls of ordinary routines inside, or is a sum with one (`sf(dbl(k))`, `st(dbl(k) + 1, ..)`), is written
   by the register memory (`std_value_calls_ok`).
4. NOT BUILT: a MONITOR_CALL parameter that is a value with a call (`OE02` line 20, `MONITOR_CALL(267B, dev, dbl(n))`).
   The real compiler writes `W ADD2 B.10B,34B` in front of the inner call and `W ADD2 B.10B,-34B` behind it (the number of
   the monitor call already stands in B.30B), then the CALL of `#MON_P`. The offset is the end of the pool words taken so
   far; it is a frame word that only `frame_rewrite` places, and a number in an instruction is not rewritten. The probe is
   open (`tests/bytes/OPEN`).
5. MEASURED FACT: `sa(ia)` with a STANDARD routine that takes an INTEGER ARRAY makes the real PROGRAM trap (`[MMU] TRAP:
   No data capability`); the listing shows nothing wrong. No array parameter of a STANDARD routine is in any probe.

### 20.5 Two packed reads (`PKR06`, `PKU07`)

- `PKR06`: the read of a SIGNED component of some bits of an element of an array of records (`p(arr(3).ps)`) loads the index
  for `BY RLADDR` first and gives the register of the read out behind it (`W3 := 11B; BY RLADDR arr(W3); W4 GETBF`); an
  UNSIGNED one (`arr(1).py`) has the register first and the index in the next (`W2 GETBF` behind `W3 := 3B`). Why they
  differ was not read. Built in `packed_operand` and `load_value` (`packed_place_base_first`, `packed_load_first`). Two
  earlier attempts took the order for all components and the first difference moved from line 101 to line 102.
- `PKU07`: an enumeration literal that was loaded into a register (`blue =: v.pe` is `W1 := 2B; W1 PUTBF ..`) is that register at
  its next use as a source operand: `IF c = blue` is `W COMP2 c,W1`. A NUMBER is never found again. The front end says which
  literal a constant is (`ir_expr.literal`, set in `lower_expr` for `SY_ENUMLIT`), the register memory keeps it in
  the entry (`what.lit`, `value.lit`, `find_lit`, `src_text`). Not measured: a literal loaded as a byte and used as a word.

### 20.6 The fence (what is gone, what stays)

Counted by a print in `gen_statement_1` and `eval_old` over all 253 probes and the 13 corpus programs (the print is taken
out again): the old EXPRESSION code (`eval_old`, called from the default of `eval`) was never reached, and is deleted; an
expression that `eval` does not write now stops the compile with `an expression the register memory does not write`
(no probe, corpus program or run-list probe reaches it). The old STATEMENT code is still reached for: the entry of a local
subroutine that is a handler or the body of a FOR over a list (71), its return (20) and end (20), `OUTPUT` of a BYTES of the
frame (8), one STANDARD call with a WRITE element that needs code. Written by `val_statement` now: the call of a local
subroutine (129 uses), the descriptor copy of a NEW, `NIL =: ap`. The call of a local subroutine does NOT stamp W1 (probe
`HST02`; a routine call does): the registers are saved and forgotten, R and the entries 0 and 1 too. The statements that stay
are real mechanisms whose rule has not been read in the real compiler (what a handler entry does to its tables), so they
are listed by name in `BUGS.md` C12 and are not renamed.

### 20.7 N20 (ndlink) - the test line was wrong

The real domain of `OC02` was made with the Monitor Call Package in front of PLANC-LIB (the job of the harness root loads
both), and that library holds its own `#DEMAND` (23 bytes in the domain against 19 in PLANC-LIB-F00). `ndlink -l
MON-CALL-LIB-A00 -l PLANC-LIB` gives the real file with 0 differing bytes. The order list knows `mon+planc` now. See `BUGS.md`
N20 for how it was read (the program segment from the end of the object, in order).

### 20.8 C16 (nd500-as, not changed)

`optable.c` of pcc-nd500: `min_size()` says a constant above 0x7f needs a halfword data part; `max_size()` gives a constant
operand of an instruction with an implicit data type that type's size as the ceiling; `min_sz > sz_ceiling` is `NOT_OK`.
The suffix of the operand is not consulted. Nothing the compiler writes in the text can pass it. `BUGS.md` C16 has the
place and what to change.

### 20.9 What was asked and not done in round fourteen

- `:=:` on a component of some bits (`PKU02`, measured: the real code writes the new value and does not exchange), `++` and
  `--` on a component of some bits (`PKU01`), a component as WRITE parameter and FOR variable (`PKU04`, `PKU05`): not built.
- `OE02`: see 20.4. The old statement code between two fences: see 20.6.
- Not run: the ND-100 gate (`e2e_nd100`; an ND-100 worker is in the tree). `ir.h` got two fields (`new_range`, `literal`) and
  `lower.c` three small hunks (NEW bounds, the enumeration literal); `brf_unit` and `planc_unit_tests` passed, nothing in
  the ND-100 emitter reads them.

## 21. Round fifteen: the old code is gone, a MONITOR_CALL value with a call, four uses of a component of some bits

2026-10-12. Became the real object, each with its packed real domain and a live line in `tests/ndlink/order/LIST`:
`be/OE02`, the new `be/OE03`, `be/PKU02`, `be/PKU04`, `be/PKU05`. `be/PKU01` is new and is a written difference held to
one place. After the round: 237 of 258 probes are the real object, 21 open (all 21 are written differences held to exact
places); `domains_nd500` 246 whole real files; `e2e_nd500` 226 programs; `ndlink_oracle` 81 of 81 links.

### 21.1 The old statement and expression code is deleted

Counted again over every `.PLNC` of `tests/oracle` and of the corpus with a print in `gen_statement_1` (taken out again): the
statements that still went through the old code were the entry, the return and the end of a handler or of the body of a FOR
over a list, `OUTPUT` of a BYTES of the frame, and ONE statement that was no STANDARD call at all (item 3 below). All of
them now go through `val_statement`; a statement it does not write stops the compile (`a statement the register memory
does not write (kind N of the intermediate form ...)`), as an expression `eval` does not write has since round fourteen.
Deleted from `emit.c`, `regs.inc`, `packed.inc`: `gen_statement_old`, `fence`, `gen`, `gen_effect`, `gen_output`, `gen_jump`,
`gen_binary`, `two_operands`, `gen_unsigned_divide`, `block_operand`, `load`, `is_direct`, `place_prepare`, `place_operand`,
`place_release`, `push_temp`, `pop_temp`, `build_sub_array`, `ref_operand`, `gen_mon_call`, `gen_call`, `packed_gen` - about
1 300 lines. `-Wunused-function` found the first two; the rest were found with a call graph from the non-static functions (a
chain of functions that only call each other is not reported by the compiler). What stays and is no old code: `push_temps`,
`text_descriptor`, `gen_descriptor` (the register memory calls them).

What each moved piece is, and how it was checked:
1. **Handler entry, return and end; entry and end of the body of a FOR over a list** (`val_sub`): the same text and the same
   table changes as the old code, written by the register memory. Entry: every entry and stamp forgotten (what the old
   `fence` + `forget_everything` did); a handler then writes `W1 =: B.14B` and W1 holds that data-element, with no stamp.
   Return and end of a handler change nothing; return and end of a body forget everything again. The pool rules
   (`temp_floor`, `handler_high`) are the old ones. THE ADDRESSES IN THE COMMENT (GENON, GENFEND, GENLDEF) WERE NOT READ
   AGAIN: this is a move of behaviour that the listings of FL01 to FL03, BE16 and HST02 pin, with the probes and the corpus
   giving the same bytes before and after. The real routine that writes the entry of a local subroutine has still not been
   read for this (21.5).
2. **`OUTPUT` of a BYTES of the frame** (BE14, BE33, GEN35, TX01): `val_output` takes `IRX_ADDR_ARR` over an `IRX_LOCAL` and
   `array_param` writes it (it already did for a parameter: `Wn LADDR b.x; Wn =: R.44B; lowest; highest`). No change in bytes.
3. **A constant as a statement** (`pre/MAC25`, `ex(1,2)3 =: a`; the real compiler warns EXPRESSION DOES NOT STORE A VALUE):
   writes NO code. The real listing has `IF K RET` of the OUTPUT in front and `W MOVE 3B` right behind. The old code loaded
   the constant into W1. The one statement round fourteen called "a STANDARD call with a WRITE element" was this one (`OC01`
   is the real object since round fourteen). `MAC25` has no real domain (the compile has a warning), so it is no byte probe.

### 21.2 A MONITOR_CALL value with a call: the offset is a plain number, not a frame word (`OE02`, `OE03`)

Round fourteen read the single probe OE02 as "the offset 34B is the end of the pool words taken so far, a frame word
`frame_rewrite` must place". Six forms on the real compiler (`OE03` and `OE02`, listing read in order) say otherwise:

| Source | `W ADD2 B.10B,` | Pool words in front |
|---|---|---|
| `MONITOR_CALL(267B, dbl(n), dev)` | 30B | the number at B.30B |
| `MONITOR_CALL(267B, dev, dbl(n))` (OE02) | 34B | the number |
| `MONITOR_CALL(267B, dev, ia(k + 1), dbl(n))` | 40B | the number, the address of the element |
| `MONITOR_CALL(267B, dev, ch + 1, g, dbl(n))` | 44B | the number, the sum (saved by the inner CALL) |
| `MONITOR_CALL(267B, dev, dbl(n) + dbl(n + 1))` | 34B twice | each call has its own pair |
| `MONITOR_CALL(267B, dev, dbl(dbl(n)))` | 34B once | the outer call has none |

Rule: the offset of the j-th parameter (counted from 1, every parameter, also one that is passed as an address and has no word
of its own) is 24B + 4 * j, octal - the slot it has in the block of the CALL of `#MON_P`; the number of the monitor call is
the slot at 24B and is stored first, so even the first parameter has something to step over (an ordinary call has none for the
first parameter it stores). `val_mon_call` sets `frees_up` to that number for a value that `wrap_expr` takes. The number is
written as a plain number; no marked operand in `frame_rewrite` was needed.

Behind an array parameter (three words of the block), card T7, probe `OE04`, listing read in order:

| Source | `W ADD2 B.10B,` | Words in front |
|---|---|---|
| `MONITOR_CALL(267B, ia, dbl(n))` | 34B | the number, the three words of `ia` (B.34B to B.44B) |
| `MONITOR_CALL(267B, dev, ia, dbl(n))` | 40B | the number, the three words |
| `MONITOR_CALL(267B, ia, msg, dbl(n))` | 40B | the number, six words (B.34B to B.60B) |
| `MONITOR_CALL(267B, ia, dev, dbl(n))` | 40B | the number, the three words |
| `MONITOR_CALL(267B, dbl(n), ia)` | 30B | the number |

So an array counts as ONE parameter in the number, like a single word: the rule 24B + 4 * j holds unchanged, and the number
says nothing about how many words of the frame are taken (two arrays take six words and the call is still at 40B). The
three words of an array in front of the call are copied (`BY BMOVE descriptor,B.34B,14B`) before the first `ADD2`; those of
an array behind the call after the second `ADD2`. The value of the call is saved (`W1 =: B.50B`, `B.64B` behind two arrays)
into the word behind the array words. Ours wrote all five forms as the real compiler does once the refusal was taken out;
`OE04` is the real object and the real domain file.
Second rule seen in `OE03` ("last"): a value that needs code stays in its register until the CALL, as for a STANDARD call
(`std_arg` `defer`): the sum `ch + 1` is saved by the CALL of `dbl` (`W1 =: B.34B`), not in front of the `ADD2`.

### 21.3 A component of some bits: `++`, `--`, `:=:`, WRITE and READ WRITE parameter, FOR variable

All on a RECORD PACKED that is a data-element of the module, ND-500 layout only (the front end sets `bits_ok` only when
`data_layout` is not 100; the ND-100 keeps its refusals and the host back end refuses a place of this kind by name). Probes
`PKU01`, `PKU02`, `PKU04`, `PKU05` (real listings read in order).
1. **`++` and `--`** (`packed_incr`): `R := record` (kept when R holds it); the register GIREG gives; `Wn GETBF R.K,bit,width;
   Wn + 1B; Wn PUTBF ...`; a component with a sign gets the two `W SHA` behind the PUTBF. Statement or value, the same code;
   R still holds the record afterwards. WRITTEN DIFFERENCE (`PKU01`, held to one place, `BUGS.md` A2): when the value of
   `++` on a component WITHOUT a sign is used (`++ v.py =: n`) the real compiler hands the uncut register on (8 after 7,
   where the component holds 0); ours writes `Wn AND mask` first, one instruction (`E507`) at program 321B.
2. **`value :=: component`** (`packed_change`): the old content is read into a register of its own, the new value is written
   over it: a data-element is loaded first (`W2 := n; W3 GETBF; W2 PUTBF`), a constant after the read (`W2 GETBF; BY3 := 2B;
   W3 PUTBF`). `n :=: v.py` leaves `n` as it was. **This is NOT a written difference.** BUGS.md A2 and PLAN.md said "the real
   code does not exchange"; that confused `:=:` with `i :=: j =: i` (RM 6219: the value of the expression is the old content,
   and the exchange of two places needs the store behind it). The real compiler, the manual and ours agree; the program prints
   6 6 6 2 on all three. A value cut to the component loses the register's claim to be the data-element (`W MOVE n,R.24B`
   next). A component WITH a sign: see 21.6 (`PKU12`, round twenty).
3. **WRITE and READ WRITE parameter** (`PKU04`): the ordinary copy-back already wrote it - after the call `R := B.10B;
   BY2 := R.24B; R := record; W2 PUTBF`, before it for READ WRITE `W2 GETBF; R := B.10B; BY2 =: R.24B`. Only the front end
   refused it and `call_is_plain` did not take it. Matched at the first run.
4. **FOR variable** (`PKU05`): store of the start value, then `W2 GETBF; W2 + 1B; W2 PUTBF; W3 GETBF; H3 COMP 4B; IF <= GO`: the
   compare READS THE COMPONENT AGAIN (the FOR rule for a number without sign compared the register of the store). Built for a
   component that is never negative, counting up. Card T5 (round twenty-one) measured the rest, all the real object byte for byte:
   `PKU16` `REVERSE` (`W2 - 1B`, `H3 COMP 1B; IF >=`); `PKU15` an enumeration (`W2 + 1B; PUTBF; W3 GETBF; W3 COMP 4B; IF <<=`);
   `PKU14` a component WITH a sign (`BY WCONV BY3,W2; W2 + 1B; PUTBF; W4 GETBF` + the two `W SHA`; `BY4 COMP 2B`: the compare is in the
   size of the type); `PKU17` the same `REVERSE`; `PKU18` an enumeration `REVERSE green:blue`; `PKU19` a signed variable with a
   plain data-element as limit (`W4 COMP n`, read again at every compare, as `FR06`: BUGS.md C15). Still refused by name: a signed
   component whose limit is worked out, and an enumeration counting down to the FIRST value (the `FR04` fault of the real compiler).

### 21.4 Corrections to earlier notes

- 20.4 item 4 and `BUGS.md` C12 round fourteen: "a frame word known only after `frame_rewrite`" is wrong (21.2).
- 20.9, 19.6, `BUGS.md` A2 and `PLAN.md`: "`:=:` on a component of some bits will be a written difference" is wrong (21.3 item 2).
- 20.6: "a STANDARD call with a WRITE element needs code" was a constant statement (21.1 item 3).

### 21.5 What was asked and not done in round fifteen

- The real routine that writes the entry of a local subroutine (and what it does to the three tables) was not read again; the
  move in 21.1 item 1 keeps the behaviour. What a handler entry clears is pinned only by the listings.
- `++`, `--`, `:=:` on a component of some bits in a local record, behind a pointer, or in an element of an array of records:
  stop the compile by name; a component with a sign under `:=:`, an enumeration or a signed FOR variable, `REVERSE`: stop by
  name. `PKU10`, `PKU11`, `PKA01`, a component in `MONITOR_CALL`: unchanged (not built / not measured).
- `OE03` with an array parameter in front of a call-valued parameter (three words): measured and built later (card T7,
  probe `OE04`, 21.2).
- The ND-100 gate (`e2e_nd100`) was not run (another worker is in `src/planc/be-nd100`); `brf_unit` was run. The front end changes
  are guarded by `data_layout != 100`.

### 21.6 `:=:` on a component WITH a sign (card T4, round twenty; probe `PKU12`)

Probe `tests/oracle/be/PKU12` on PLANC-500 G: a RECORD PACKED of the module with `ps` RANGE (-8:7) (4 bits) and `pt` RANGE
(-1024:1000) (11 bits, a type of two bytes). (Not (-1000:1000): that range gets too few bits in the real compiler, A19.)
Statements `n :=: v.ps`, `2 :=: v.ps =: m`, `n :=: v.pt`, `-1 :=: v.pt =: m`. The real program prints
`-5 -5 -5 2 300 300 300 -1`: `n` keeps its value, `m` gets the old content, the component gets the new value - as the
manual says (RM 6219) and as for a component without a sign (21.3 item 2).

The real code is the code of 21.3 item 2 with the two shifts of a signed read between the `GETBF` and the store:
- `n :=: v.ps` (77B to 126B): `W2 := n; R := v; W3 GETBF R.0B:S,30B,4B; W SHA W3,34B; W SHA W3,-34B; W2 PUTBF ...`.
- `2 :=: v.ps =: m` (165B to 255B): `W2 GETBF; W SHA W2,34B; W SHA W2,-34B; BY3 := 2B; W3 PUTBF; BY WCONV BY2,W4; W4 =: m`
  (the old content has the size of the component's type, so it is widened with `WCONV` before it is stored in `m`).
- the 11 bit component: the same with `W SHA W4,25B` and `W SHA W4,-25B` (shift by 32 - width), `H WCONV`.

Built: `packed_change` (`src/planc/be-nd500/packed.inc`) reads through `packed_field_emit`, the routine of every signed read,
instead of writing the `GETBF` itself. `PKU12` is the real object byte for byte, its real whole domain is
`tests/ndlink/order/PKU12.packed` (a live line in `LIST`), and it is in `e2e_nd500` (prints the real numbers). NOT a
written difference. Still refused by name: `:=:` on a one-bit component, in a local record, behind a pointer, in an element
of an array of records (as in 21.5). `PKU13` is the same program with the components declared `INTEGER1` (8 bits, shifts 30B) and `INTEGER2` (16 bits,
shifts 20B), values -50, 20, 300, -1: real and ours print `-50 -50 -50 20 300 300 300 -1`; the real object again byte for
byte, with its domain and its line in `LIST` and `e2e_nd500`.

### 21.7 `:=:` on a component of some bits in a local record, behind a pointer, in an element of an array of records, and on one bit (card T6, round twenty-two; probes `PKU20` to `PKU23`)

All four probes compiled and ran on PLANC-500 G with 0 diagnostics. The real program prints `6 6 6 2` for the first three
(`n :=: v.py`, `2 :=: v.py =: m`) and `0 0 0 1` for the one-bit probe (`f :=: v.pq`: `f` keeps FALSE, `pq` gets FALSE;
`TRUE :=: v.pq =: g`: `g` gets the old FALSE). That is the meaning in the manual (21.3 item 2), so there is NO written difference.
Each probe is now the real object byte for byte (`bytes_nd500`), has its packed real domain (`tests/ndlink/order/PKUnn.packed`,
a live line in `LIST`, `domains_nd500`) and is in `e2e_nd500` and `tests/oracle/MANIFEST`.
- `PKU20` (a record declared in the routine) and `PKU21` (`pr POINTER`, `ADDR v =: pp`): the code of 21.3 item 2 with R loaded
  by `asm_place` as for any read. Only the refusal in `packed_change` was removed.
- `PKU22` (`pr ARRAY : va(0:3)`, `va(2).py`): `n :=: va(2).py` is `W3 := n; W1 := 4B; BY RLADDR va(W1); W4 GETBF; BY RLADDR
  va(W1); W3 PUTBF`; `2 :=: va(2).py =: m` is `W3 := 4B; BY RLADDR va(W3); W2 GETBF; BY4 := 2B; BY RLADDR va(W3); W4 PUTBF`.
  Two rules, both in `packed_change`: the register for the old content is given BEFORE the index is loaded (a data-element value,
  then the old content, then the index; a constant value comes last), and the whole place, BY RLADDR with the same index
  register, is written again in front of the PUTBF (R is not trusted to hold the address after the read). An index that is worked
  out stops the compile by name; it was not measured.
- `PKU23` (one bit, `BOOLEAN : pq`): `W2 GETBI R.K,bit; W3 := f; W3 PUTBI R.K,bit`, with a constant `W3 := 1B` (a word).
  The new value is loaded BEHIND the read also when it is a data-element (for more than one bit the data-element is loaded first).
- NOT done in this card: `++` and `--` (`packed_incr`), a WRITE / READ WRITE parameter and a FOR variable in the same four
  places. `packed_incr` still stops by name for them; the others were not probed.

## 22. Round seventeen: the entry, the returns and the end of a local subroutine (STARTED, NOT FINISHED; depth 2 is in 22.7)

This section is a hand-over. Only what was checked is written as fact.

### 22.1 Checked

- A "local subroutine" in the intermediate form (`src/planc/ir/ir.h`) is one of three things: a handler (`ON ... ENDON`), the
  body of a FOR over a list, and a routine declared inside a routine. The entry, the returns and the end of all three go
  through `val_sub` in `src/planc/be-nd500/regs.inc` (cases `IRS_SUB_ENTRY`, `IRS_SUB_RETURN`, `IRS_SUB_END`).
- Probes that already have the real object for a routine inside a routine: `gen/GEN07`, `be/BE15`, `be/NR01`, `be/NR02`
  (see 16.1). For a handler and a FOR over a list: `be/FL01`, `FL02`, `FL03`, `BE16`, `HST02`.
- The oracle script is `tools/oracle/planc500-oracle.sh`; it has no trace switch. The compile is run by the function
  `run_shell`, which starts `nd500x --monitor`. A trace needs `--trace-file F` added to that one command.

### 22.2 NOT checked (nothing here may be called a rule)

- No probe pair was compiled under the real PLANC-500 G with a trace. The addresses 0801444D, 08014456, 08019D01 and
  0801A0F9 cited in the comment above `val_sub` were NOT read again. A previous worker reported that the routine 080143C4 to
  08014461 does not write ENTD (9C); that was NOT confirmed either, so the comment may be wrong and was NOT edited.
- No debug build with the sanitizers was made and no gate was run. Nothing in `src` was changed.

### 22.3 What the next worker does

1. Copy `tools/oracle/planc500-oracle.sh` to the scratch folder, add `--trace-file` to the compile run, compile
   a probe with one local subroutine and the same probe without it (`GEN07` against a copy without `inner`), list the
   addresses executed only in the first run, read them in order in `nd500/planc-500-g00.asm` (or `nd500-dis`).
2. Repeat for: first, last, between statements, depth 2, with and without parameters, behind a statement.
3. Write the rule here, fix the comment in `val_sub`, change the back end only where the real object differs, and give
   every case a probe (a probe added to MATCH needs a packed real domain and a live line in `tests/ndlink/order/LIST`).
4. Run the gates: `unit`, `e2e_nd500`, `bytes_nd500`, `bytes_nd500_lengths`, `domains_nd500`, `ndlink_oracle`.

### 22.4 Card T1: the trace of the real PLANC-500 G (done; the rule is NOT written yet)

Method. `tools/oracle/planc500-oracle.sh` now takes `TRACEF=<stem>`: each emulator run (compile, link, run) writes
`<stem>.compile`, `<stem>.link`, `<stem>.run` with `--trace-file`. Two probes, identical except for the routine
inside `outer`: the first has `ROUTINE VOID,INTEGER (INTEGER) : inner(q)` with body `q + 1 RETURN` (declared, never
called); the second has no `inner`. Both compile with 0 diagnostics. The compile trace was read: the first has 9777
distinct instruction addresses, the second 9506. The second has no address that the first lacks, and the first has 271
addresses that the second lacks. Those 271 are the compile-time cost of the local routine (the declaration and its
body); they are NOT its run-time code.

What the first run has (all in the compile of the local routine, in order of first execution):

| Step | Address | What it is (read in `nd500/planc-500-g00.asm`) |
|------|---------|-----------------------------------------------|
| 1 | 08007102 | `comp2 b.52,$08011480` then `if><go`: the token of a ROUTINE inside a routine takes the other branch |
| 2 | 080072AC-080072B3 | `call 0800CE90`, then `w1 =: 08008E48` / `08008E6C` (a descriptor is set up) |
| 3 | 08007729-08007732 | `move 08008E68,b.48`, then `call 08013F40` |
| 4 | 08013F40-08014034 | the entry routine (`ents #36`), see below |
| 5 | 0801478A-08014795 | `call 08016660` (`ents #40`): takes the name `inner` into the symbol table (writes 0800B6F0(r2)) |
| 6 | 0801489E | `call 08014035` (`ents #32`): writes the object records of the entry |

First six steps of 08013F40 as read: (1) `ents #36`; (2) `stz b.24`; (3) `w1 := b.24`; (4) `stz 0800B6F0(r1)`;
(5) `stz 0800B720(r1)`; (6) `loopi b.24,$11` and then `set1 0800B6BC`. So the entry of a routine inside a routine
CLEARS BOTH tables, 0800B6F0 (11 slots) and 0800B720 (the table of stamps), and then writes two object records (type
as `w move` constants 104, 40, 137, 250 (hex 68, 28, 89, FA) into b.56, each through `call 0801C521`).
08014035 tests bit 0x40 of the descriptor byte r.49 and writes the records FE 03 and B4 (type 0x8A and 0x88).
What the bytes FE 03 B4 mean was NOT decoded. Where the ENTD byte 9C of the listing line `(LDI,1) ENTD` is written was NOT
found: the store `move #156,b.180` at 0801319C runs once in BOTH compiles, so it is not the difference.

The object the real compiler gave the first probe (listing): the body of `inner` comes FIRST at 0B, starting
with `ENTD`, `L =: B.34B:S`, `W1 := B.40B:S`, `W1 + 1`, `CLRK`, `JUMPG B.34B:S`; the body of `outer` follows at 14B
with `ENTS`. (This listing was read once, for one probe; it is not a rule.)

Claim of the `val_sub` comment, checked against traces of GEN07, BE15, BE16 and FL01 (hits in the compile trace):

| Address | GEN07 | BE15 | BE16 | FL01 | what the asm says |
|---------|-------|------|------|------|-------------------|
| 0801444D | 0 | 0 | 2 | 2 | `call 0801AF75` inside the routine 080143C4-08014461 |
| 08014456 | 0 | 0 | 2 | 2 | `move 080115B0,0800B6F0(r2)` (r2 = 4) |
| 08019D01 | 0 | 12 | 24 | 0 | `stz 0800B6F0(r1)` |
| 0801A0F9 | 0 | 28 | 25 | 24 | `ents #36`, start of a routine |

The addresses are real and the asm text is as described. But 080143C4-08014461 and its hits belong to the HANDLER
(BE16, FL01); the two probes with a routine inside a routine (GEN07, and BE15 only for 08019D01 and 0801A0F9) never run
080143C4. So the comment may NOT cite 0801444D and 08014456 for the entry of a local routine. The entry of a local routine is 08013F40
(GEN07 runs it twice, once for inner and once for in2; BE16 and FL01 never run it, checked by count in their traces).
Not checked: that the claim "does not write ENTD" is true for the handler (the routine
080143C4 writes the records 0x89, then FE 03 B4 in the buffer b.0x1C, then 0x88, which is the same shape as 08014035).

Left for T2: decode FE 03 B4 and find the ENTD store; read 0801AF75, 0801A2DC, 0801C521; trace a probe that CALLS the
inner routine (the run-time side: JUMPG, L, the return). Scratch files: `~/npc-nd500-r17-work` (T1A, T1B probes, traces
`T1A.trace.compile`, `T1B.trace.compile`, `orderA.txt` = the 271 addresses in order).

### 22.5 Card T2: the rule for the entry, the return and the end of a local routine (read; run-time side NOT traced)

Corrections to 22.2 and 22.4, both checked now:

- The claim "the handler routine 080143C4 does not write ENTD" is FALSE. Its first record (type 0x89) takes the
  descriptor at 0800BF0C, which points at the three bytes `9C FD C0` at 0800BF08 (read from the data part of
  `nd500/planc-500-g00.dom`, file offset 0x27000 + 0xBF08). That is ENTD and the first two bytes of `L =: B.slot`. The
  real listings agree: BE16 shows `ENTD` at 204B for the handler `ON ROUTINEERROR` (line 22) and at 121B for a FOR body.
- The ENTD store `move #156,b.180` at 0801319C (T1) is NOT the ENTD. It lies in the code of `INIT`/`CALL` of the
  main program (the byte 9C there is the CALL operand). Do not look at it again.

Where the bytes are. The compiler does not build ENTD from parts. It holds the text of the entry as DATA:
`9C FD C0` at 0800BEE0 (local routine) and again at 0800BF08 (handler). The routine writes a record that points at
that text. The next byte (the slot of `L =: B.slot`, 0x47 for slot 34B) is made by 0801A2DC from the slot number: it
writes `0x40 + slot/4` for a small number, and the prefixes C1, C2, C3 for larger ones (read 0801A2DC to 0801A366).
0801C521 is the one writer of a record: it takes the type (b.0x14, here 0x68, 0x28, 0x89, 0x88+, 0xFA, 0x8A) and the
descriptor (b.0x18, 12 bytes: pointer, bytes), and hands it to 0801CBDC, which puts it into the object stream.

Record bytes of the real object of the probe T1A (`~/npc-nd500-r17-work/out-T1A/T1A.NRF`), read against its listing:

    68            PMO, start of a block               (type 0x68 of 08013F60)
    d9 0c         12 bytes of instructions follow
    9C            ENTD
    FD C0 47      L =: B.34B:S
    0C 48         W1 := B.40B:S
    54 01         W1 + 1
    FE 03         CLRK                                (08014035, bytes FE 03, type 0x8A)
    B4 47         JUMPG B.34B:S                       (08014035, byte B4, then the slot by 0801A2DC)
    70 68         DMO, end of the block, then PMO of outer   (08014139: type 0x70)

So `FE 03 B4` of 22.4 is CLRK followed by the opcode JUMPG; the operand 47 is the slot.

The rule (routine declared inside a routine, PLANC-500 G):

1. ENTRY, routine 08013F40 (`ents #36`), run once per local routine (GEN07: 2 hits for two local routines; BE16 and
   FL01: 0). In this order: clear `0800B6F0` (11 slots) and `0800B720` (the stamps) by the loop at 08013F46 to
   08013F56; set the flag `0800B6BC` (we are inside a local routine); write the block start (type 0x68); write the
   record 0x28 (08013F78, with 0801C68B); write the instruction record 0x89 that points at `9C FD C0`; then the slot
   of `L =:` through 0801A2DC with type 0x88-plus-length; last the record 0xFA with the pointer 0800B510 (what it is: NOT
   decoded). No store to the register entries (0800B6F0) other than the clearing was seen in the routine. The
   object has ENTD (no frame), never ENTS, for such a routine (GEN07, T1A listings).
2. RETURN, routine 08014035 (`ents #32`), run once per local routine (GEN07: 2 hits; BE16, FL01: 0). It tests bit 0x40
   of the descriptor byte at offset 0x31 of the routine descriptor (08008E68 -> its pointer). Bit set: nothing is
   written (08014046 to 0801404A skips to the return at 080140BD). Bit clear: it writes `FE 03` (CLRK, record 0x8A)
   and then `B4` (JUMPG) with the slot of the `L =:` (record 0x88 plus the number from 0801A2DC). The listing line of
   a RETURN with a value shows `CLRK` then `JUMPG B.slot` (GEN07 lines 24 and 25, 35 and 36).
3. END, routine 08014139 (`ents #20`), run once per local routine (GEN07: 2 hits; BE16, FL01: 0). It writes the block
   end (type 0x70, listing `(DMO,0)`), clears `0800B6BC` and `0800B6B8`, and calls 0801D0C1 (the code that is
   written behind the routine) and 0801D290.
4. The same shape serves a handler: its entry 080143C4 writes 0x89 with its own copy of `9C FD C0`; its return
   (listing `CLRK; JUMPG B.30B:S` at ENDON, BE16 line 24) and the body of a FOR (listing `JUMPG B.30B:S` alone at
   ENDFOR, BE16 line 17) were NOT traced to their routines.

Why this matches our back end: `val_sub` writes `entd`, `l =: b.slot`, then `clrk`/`jumpg b.slot`, and forgets the
registers and stamps at entry, return and end of a body (not of a handler). That is the same result as the real
routine clearing `0800B6F0` and `0800B720`. NOT checked by byte, because no probe was changed: the position of
`clrk` for a routine without a value (bit 0x40 set), a local routine with parameters, depth 2 (card T3).

Not done in T2 (becomes a new card): a probe that CALLS the inner routine with a trace of the run-time side (the
register and stack state around `JUMPG`); the meaning of record 0x28 and of 0xFA; the routines 0801AF75 (the handler's
store through ASSM, `ents #120`, not read past its first 20 lines), 0801D0C1 and 0801D290 behind the end; the return
of a handler and of a FOR body (which routine writes their `JUMPG`).

### 22.6 Card T3: a routine declared inside a routine, in its positions (done; depth 2 is open)

Seven probes were compiled with the real PLANC-500 G and with ours (`tests/oracle/be/LR01` to `LR07`):

| Probe | Case | Real compiler | Ours |
|-------|------|---------------|------|
| LR01 | first of the declarations, with a value, no parameter | object | same bytes |
| LR02 | last of the declarations, uses a local of the outer routine | object | same bytes |
| LR03 | declared behind a statement | `ILLEGAL SYNTAX "ROUTINE"` and 8 more messages | other first message (BUGS.md B2, `tests/oracle/TEXT-OPEN`); the line of the first error is the same |
| LR04 | depth 2, with parameters and values | object | same bytes (22.7) |
| LR05 | two routines, with and without parameters, without a value, called in turn | object | same bytes |
| LR06 | without a value, a RETURN in the middle (bit 0x40 of 22.5) and ENDROUTINE | object | same bytes |
| LR07 | with a parameter and a value, two RETURNs | object | same bytes |

LR01, LR02, LR04, LR05, LR06, LR07 and LR08 (22.7) are in `tests/bytes/MATCH`, have a packed real domain and a line in `tests/ndlink/order/LIST`, and
are in the list of `e2e_nd500`. `val_sub` was NOT changed: no case but depth 2 differed. The rule of 22.5 holds for all of them.
"Between statements" is the same case as LR03: a routine cannot stand behind a statement.

### 22.7 Card T3b: a routine inside a routine inside a routine (LR04, LR08 and LR09 match; deeper is open)

Read from the real listings of `tests/oracle/be/LR04` and `LR08` (`tests/bytes/golden/*.LIST`), octal as the listing prints.

LR04: `outer` holds `mid`, which holds `deep`. The program order is: `deep` at 0B (`ENTD; L =: B.60B`), `mid` at 16B
(`ENTD; L =: B.40B`), then `ENTS` of `outer` at 51B. LR08: `outer` holds `mid`, which holds `d1` (0B) and `d2` (20B);
then `mid` (73B), then `ENTS` of `outer` (144B).

The layout rule:

1. ORDER. Every routine declared inside the routine being written is a piece of code in front of the `ENTS`. The pieces
   stand in the order their `ENDROUTINE` is read: the innermost first, then the routine around it, then the next one
   at the first level, then the `ENTS`. A piece holds nothing of the pieces inside it. (Ours: `nest_from`, `nest_to`
   and `nest_top` in `src/planc/be-nd500/emit.c`, one piece per routine at any depth, put together in `emit_unit`.)
2. ENTRY AND RETURN. Each level has its own entry and return, exactly the rule of 22.5: `ENTD; L =: B.slot`, then
   `CLRK; JUMPG B.slot` at a RETURN, with its own slot (LR04: `deep` 60B, `mid` 40B).
3. A CALL inside a routine that is declared inside a routine leaves through the slot of THAT routine: `mid` calls
   `deep` as `CALL; IF -K GO 4B; JUMPG B.40B`, the call form of depth 1. Ours kept the slot of the routine around it
   only until the first inner routine ended and then set it to 0 (`lower_routine`, `src/planc/fe/lower.c`); it is restored now.
4. THE FRAME. One frame holds all the locals, in the order of the text (LR08: `y` 54B, `d1` slot 60B, `b` 64B,
   its value word 70B, `z` 74B, `d2` slot 100B, `c` 104B, value word 110B). The temporaries of a routine lie behind
   its own words, and what the front end placed behind them moves up. LR08: `d2` holds one temporary at 114B, `mid`
   holds the next at 120B, and the `ENTS` demand is 124B (the stamps of `ADI` in the listing). The temporaries of the
   routine around a piece start behind everything the piece has taken.

Ours, in `emit.c`: a routine at depth 2 or deeper gets its own number of temporaries and its place in the frame at
the slot of the routine declared next to it (`inner_fe_end`), or, with none after it, where the routine around it
ends. LR08 has the temporary in the LAST inner routine; LR09 (`leaf`, then `d1` with a temporary, then `d2`) has it in
a routine that is NOT the last, and ours matches it as well.


## 24. Card Q1B: no `W AND 377B` for a narrow out-value, a CASE selector or a narrow in-value in W1

Decided by the owner (2026-10-13): copy the real compiler, write the difference with the manual down, and only
where a probe on the real compiler proves it. Source of the evidence: the Q1 analysis of 2026-10-13 (its table is 24.2 below), probes
`tests/oracle/be/MK01` to `MK07` (the `.out` files are what the real PLANC-500 G programs printed).

### 24.1 The rule

Ours writes no `W AND 377B` (`w1 and $255`) in these three places any more, whether or not the value fits:

1. **The out-value of a routine with a narrow type that is never negative** (BYTE, INTEGER RANGE (0:255), (0:65535)),
   used as a word. The declared type is trusted: the caller does not cut, and the routine does not cut either.
   This holds for a routine of the same module and for an imported one (MON1). Code: `val_call`, `regs.inc`.
2. **A CASE selector** that a register holds (`x - 16960 =: sel; CASE sel`): the compare looks at the BYTE, the jump
   through the table uses the WHOLE register. Code: the CASE part of `val_statement`, `regs.inc`.
3. **A narrow in-value that is in W1 already** (`carriageRet =: b; b MON2(dev)`): the whole word is the in-value.
   A value that is loaded narrow (`BY1 := u1`, a constant, `W2 := big; BY1 := BY2`) is still cut by the load.

### 24.2 Evidence (the real program against the manual)

| Probe | Shape | Real program prints | Manual (5.1 truncation, 6.3 CASE range) |
|---|---|---|---|
| MK01 | selector fits | 10 12 112 99 99 | same |
| MK02 | selector 257 | 11, then a jump to address 0 and a stop | 11 11 7 |
| MK03 | BYTE routine, value fits | 65 201 | same |
| MK04 | BYTE routine, `rd(300)` | 301 45 45 | 45 45 45 |
| MK05 | word 13 into a BYTE argument | 13 | same |
| MK06 | word 300 into a BYTE argument | 300 | 44 |
| MK07 | the real library MON1 | 65 193 13 (a clean byte) | same |

The real MON1 code was not read; only three bytes were tested (MK07).

### 24.3 Differences from the manual that stay (written, not to be "fixed")

MK02, MK04 and MK06: a value that does not fit its type is NOT cut, the program goes wrong as the real one does.
Manual places (ND-60.117.5): 5.1 (a value too big for the receiver is cut, no run-time error; printed page 91, checked against the page image), 6.3 (a CASE selector is 0 to 255; an invalid value skips the CASE or takes ELSE) and 3.11.1 (no checks beyond the hardware's); 6.3 and 3.11.1 were compared with the OCR text only. The manual never speaks of registers, out-values or call arguments, so the old mask was our own reading of 5.1.

### 24.4 What changed in the tests

- The nine places now match the real object: CHAT (2146B, 2774B, 4740B, 37137B, 37511B, 6215B), CHATMON (3102B),
  CHATUI (6060B), TESTUI (6310B). BE06, BE40, NW01, TS05 matched fully too and moved from `tests/bytes/OPEN` to
  `tests/bytes/MATCH`, with CHAT, CHATMON, CHATUI and TESTUI. Real domains: `CHATMON.packed`, `CHATUI.packed` and
  `TS05.packed` in `tests/ndlink/order`; the open line of CHAT is out of `tests/bytes/DOMAINS`.
- `be/CS09` stays in OPEN with two places: the mask behind `a - 43 =: u` when `p(u)` reads the byte again (the case of
  BE08, not one of the nine) and the address of its table that moves with it.
- Unit case `be_nd500.no_mask_for_narrow_values`; MK01 to MK06 are in the run list of `e2e_nd500`.
- NOT done: MK07 is not in the run list (it needs input: `A`, a byte C1, a line end); TESTUI has no real domain file
  (see BUGS.md C8), so `domains_nd500` fails for it by name.

## 25. Card Q2A: the limit of a FOR (a plain variable is read again at every round, anything else once)

Owner rule 2026-10-13: ours does what the real compiler does, and the difference with the manual is written down.

### 25.1 The rule (both real compilers, PLANC-500 G and PLANC-100 F)

The limit of a FOR range that is the NAME of a plain variable (global or local, any size, also in a range of a list and as
the lower bound of a REVERSE range) is read again at every round. A limit that is a constant, an operation, a function
result, a record component or an array element (constant or variable index) is worked out once, before the first round.
In `src/planc/fe/lower.c`: `for_limit_is_plain_variable`, used in `lower_for_range`; a limit that is not a plain variable but a
data-element (a record component) is copied with `once_copy`.

### 25.2 Evidence (probes `tests/oracle/be/FR06` and `FR10`, run on the real PLANC-500 G; FR10 also on PLANC-100 F)

| Probe | Shape | Real | Manual | Ours before | Ours now |
|---|---|---|---|---|---|
| FR06 | plain variable, 4 bytes / 2 bytes / byte range; and `n + 1` | 1 1 1 4 | 3 5 4 4 | 1 5 4 4 | 1 1 1 4 |
| FR10 | 15 loops (plain variable, constant, operation, call, component, array element, list, REVERSE) | 1 3 3 3 8 3 3 3 3 1 3 1 3 5 1 | 3 in every loop but 14 (5) | loop 7 gave 1 | the real numbers |

### 25.3 What the manual says (ND-60.117.5, printed page 115, RM 7146 and 7148; the later manual ND-860117-6 says nothing on this)

1. The expressions of the list are worked out once, when the loop starts, so changing a name used in them during the
   loop does not change how the loop runs.
2. The bounds of a range that are only known at run time are worked out at the same moment, in the same way.

### 25.4 Difference that stays (written, not to be "fixed")

A plain variable that the body changes: the real loop follows the change (FR06 prints 1 1 1 4, the manual gives 3 5 4 4;
FR10 loops 1, 5, 10, 13, 14, 15, 16). Ours copies the real compilers. A record component is copied once, as the manual
says, and as the real compilers do (FR10 loop 7: 3).

### 25.5 Not measured, so left as ours had it (BUGS.md C15)

A pointer as the control variable, an enumeration limit that is a variable (ours reads it at every round), a limit
reached through a pointer, a reference parameter. A control variable that is a component of some bits with a limit that
is not a plain variable and not a constant is refused by name (it was read at every round before).

### 25.6 What changed in the tests

- FR06 and FR10 match the real object (`bytes_nd500`: MATCH; `FR06` left `tests/bytes/OPEN`), have a packed real domain
  (`tests/ndlink/order/FR10.packed`; `FR06.packed` was there) and a line in `tests/ndlink/order/LIST`, and are in
  `e2e_nd500` and `tests/oracle/MANIFEST`.
- Unit case `be_nd500.for_limit_read_or_copied`.

## 26. Card R1: a register stored into a never-negative narrow data-element is that data-element, whole (BE08 copied)

**Manual.** ND-60.117.5 section 5.1 (also RM 6148 and 6163): the value is converted to the
receiving data-element with truncation on the store, so `300 =: u1` with `u1` an
`INTEGER RANGE (0:255)` leaves 44 in `u1`, and the next read of `u1` gives 44.

**Real compiler (PLANC-500 G, measured).** After `BYn =: u1` (or `Hn =: u`) the register counts as
holding `u1`. A later read of `u1` that finds it there uses the WHOLE register, with no cut.
So the real program prints 300 where the manual gives 44. Probes, each run on the real
compiler (listing, object and printed output kept; `w` = 300, `v` = 500, `z` = 7):

| probe | shape | real prints | manual gives |
|---|---|---|---|
| `BE08` | `w =: u1; u1 =: w` (range 0:255), then the same with INTEGER1 | 300, 44 | 44, 44 |
| `BE08A` | `w =: u1; u1 =: x` (a read into another variable) | 300 | 44 |
| `BE08B` | `70000 =: w; w =: h2; h2 =: x`, `h2` RANGE (0:65535) | 70000 | 4464 |
| `BE08C` | the same with `h1` INTEGER2 (signed) | 4464 | 4464 |
| `BE08D` | `w =: s1; s1 =: x`, `s1` RANGE (-100:100) | 44 | 44 |
| `BE08E` | `w =: u1; w =: u2; u1 =: x; u2 =: y` | 300 300 | 44 44 |
| `BE08F` | `w =: u1; w + 1 =: y; u1 =: x` | 300 301 | 44 301 |
| `BE08G` | the value comes from a call: `f =: u1; u1 =: x` | 300 | 44 |
| `BE08H` | a store of another word between (`z =: y`) | 300 7 | 44 7 |
| `BE08I` | a call between (`g`) | 44 | 44 |
| `BE08J` | a store of the constant 1 into `w` between (`W SET1`) | 300 | 44 |
| `BE08K` | `w =: u1; IF u1 > 100` | 0 (a byte compare, `BY1 COMP`) | 0 |
| `BE08L` | `w =: u1 =: u2; u1 =: x; u2 =: y` | 44 300 | 44 44 |
| `BE08M` | `w =: u1; u1 + z =: x` (`W1 + z`) | 307 | 51 |
| `BE08N` | `w =: u1; u1 * 2 =: x` (`BY1 * 2B`: a byte operation) | 88 | 88 |
| `BE08O` | `w =: u1; IF z > 3 THEN 1 =: y ENDIF; u1 =: x` (a label between) | 300 | 44 |
| `BE08P` | `w =: u1; u1 =: x; u1 =: y` | 300 44 | 44 44 |
| `BE08Q` | `w =: u1; x + u1 =: y` | 300 (x is 0) | 44 |
| `BE08R` | `w =: b1; b1 + 1 =: x`, `b1` INTEGER1 | 45 | 45 |

**The rule (every one of the 19 shapes is predicted by it).** The store `BYn =: u` / `Hn =: u`
of a register Wn into a one- or two-byte data-element that is never negative (a RANGE with
a low limit of 0, or a type without sign) marks the register: it holds `u`. A read of `u` as a
word uses the register as it is (`W1 =: x`, `W1 + z`). A byte or halfword operation on `u`
works on the low part and writes its result with the rest zero (`BY1 * 2B` gives 88,
`BY1 COMP`). The mark goes away the way every mark does: a call (`BE08I`), another store of
the same register (`BE08L`: the register holds the LAST data-element stored from it, so
`u1` is read again, 44), a read of `u1` into the register (`BE08P`). A store of another
word, of 0 or 1, and a label do not forget it (`BE08H`, `J`, `O`). A data-element WITH a
sign (INTEGER1, INTEGER2, RANGE (-100:100)) is read back with `BY WCONV` from memory, so
the cut shows (`BE08C`, `D`, `R`). A store with its value used (`BE08L`, the first store of
the chain) is not marked.

**Ours (before).** `zext` said the register was not clean, so a read of `u1` wrote
`W1 AND 255` (or a reload) and printed 44.

**Ours (now).** `val_store` in `src/planc/be-nd500/regs.inc`: after the register store into a leaf
data-element that is never negative and narrower than a word, with the value of the store not
used, `zext` of the register is the size of the data-element, which is the mark. The
objects of all 19 probes are the real objects (`bytes_nd500`), the programs print what the
real ones print (`e2e_nd500`), and `CS09` (the CASE selector stored from 257, section 24)
is now also byte for byte the real object and left `tests/bytes/OPEN`.

**Not proven.** Only the shapes in the table were run. A store whose value is used and is
the last of a chain, a store into a component of a record or an array element of narrow
type, and a loop that reaches the store again from below (`back` in `regs.inc` clears the
mark there) were not measured.

**Tests.** The 19 probes are in `tests/oracle/MANIFEST`, `tests/bytes/MATCH` (with real
`.LIST` and `.NRF` in `tests/bytes/golden`), `tests/ndlink/order/LIST` with a packed real
domain each, and in `e2e_nd500`. Unit case `be_nd500.store_narrow_whole_register`.

**Host.** Since 2026-10-14 (owner answer Q21, PLAN.md A4) a host program prints 300 too: the
ND-500 back end runs first and its register memory leaves facts - KEEP where a value goes into a
register, FROM where a read is served from a register marked this way - and the C back end
keeps copies of W1 to W4 and reads the copy (`docs/host/register-memory-on-host.md`,
`src/planc/ir/ir_facts.h`). The 19 probes are in `e2e_host`; unit case `be_nd500.facts_for_the_host`.

## 27. Card R2: the value of a store into a component of some bits, and of `++` on one, is the uncut register (PKU08, PKU01 copied)

**Manual.** RM 6148: the conversion to the receiving data-element, with truncation, takes place
before the store. RM 6163: the store does not change the resulting value. So the value of
`m =: v.py =: n` with `py` an `INTEGER RANGE (0:7)` component of a `RECORD PACKED` is the value
as the three bits hold it, and the value of `++ v.py` is the new content of `v.py`.

**Real compiler (PLANC-500 G, measured; listings in `tests/bytes/golden`, read in address order).**

| probe | source | real code | real prints | manual gives |
|---|---|---|---|---|
| `PKU08` 62B | `13 =: m; m =: v.py =: n` | `W1 := m; R := v; W1 PUTBF R.0B:S,34B,3B; W1 =: n` | n 13, component 5 | 5, 5 |
| `PKU08` 163B | `300 =: m; m =: v.py =: n` | the same with W2 | n 300, component 4 | 4, 4 |
| `PKU08` 262B | `-3 =: m; m =: v.ps =: n`, `ps` RANGE (-8:7) | `W2 := m; W2 PUTBF R.0B:S,30B,4B; BY WCONV BY2,W3; W3 =: n` | -3, -3 | -3, -3 |
| `PKU01` 305B | `++ v.py =: n` | `W2 GETBF; W2 + 1B; W2 PUTBF; W2 =: n` | 3 (from 2) | 3 |
| `PKU01` 350B | `-- v.ps =: n` | `GETBF; W2 - 1B; PUTBF; W SHA W2,34B; W SHA W2,-34B; BY WCONV BY2,W3; W3 =: n` | -5 | -5 |

The register that was stored is handed on as it is. For a component that is never negative
nothing stands between the `PUTBF` and the next use, so a value that does not fit shows whole
(13 and 300). For a component with a sign the taker widens the low BYTE (`BY WCONV`), not the
four bits: -3 fits, so the probe does not show a difference there. `++` and `--` on a component
with a sign keep their two shifts (they were the real object before).

**Ours (before).** `packed_store` and `packed_incr` in `src/planc/be-nd500/packed.inc` cut the register
behind the `PUTBF` (`Wn AND mask`, or the two `W SHA` for a plain store into a component with a
sign) and the program printed 5 and 4. The host back end (`src/planc/be-c/packed.inc`, `emit_c.c`) did
the same in C.

**Ours (now).** No cut in either back end. `PKU08` and `PKU01` are the real object byte for byte
and left `tests/bytes/OPEN`; `PKU08` is the real domain file (`domains_nd500`), and it is in the
run lists `e2e_nd500` and `e2e_host`, where it prints 13 5 300 4 -3 -3 like the real program.

**Not proven.** Only the shapes in the table were run on the real compiler: a component of 3 and
of 4 bits of a record of the module, the value a plain data-element, the taker a store into a
word. Not measured: a value with a sign that does not fit the byte (`-200 =: m; m =: v.ps =: n`),
a taker other than a store into a word, a record behind a pointer or in a routine.

**Tests.** Unit case `be_nd500.packed_value_uncut`; `PKU08` and `PKU01` in `tests/bytes/MATCH`,
`tests/ndlink/order/LIST` with a packed real domain each, `tests/oracle/MANIFEST`.

## 28. Card R3: FOR over an enumeration IN REVERSE ends a round with a compare without sign (FR04 copied)

**Manual.** RM 7157: IN REVERSE steps downwards to the first value of the range; RM 7180 on: the
variable takes each value of the range once. So `FOR c IN REVERSE red:blue` with
`ENUMERATION (red, green, blue, pink)` runs three rounds and ends.

**Real compiler (PLANC-500 G, measured; `tests/bytes/golden/FR04.LIST`).** The round ends with
`W DECR c` and a compare WITHOUT sign, for every kind of limit the probe has:

| line | source | real code at the end of a round | real prints | manual gives |
|---|---|---|---|---|
| 12 | `FOR c IN REVERSE green:pink` | `W DECR c; W COMP2 c,1B; IF >>= GO` | 3 | 3 |
| 14 | `FOR c IN REVERSE c2:blue` (c2 is green) | `W DECR c; W COMP2 c,c2; IF >>= GO` | 5 | 5 |
| 16 | `FOR c IN REVERSE red:blue`, `WHILE s < 12` in the body | `W DECR c; W TEST c; IF >>= GO` | 12 | 8 |

Down to the first value the variable goes to -1 behind it, which without sign is the largest
number, so the compare never fails: the third loop only ends through its WHILE (12 where the
manual gives 8). Without the WHILE the real program never ends.

**Ours (before).** `lower_for_range` in `src/planc/fe/lower.c` compared WITH sign when the limit was
the first value or no constant (`IF >= GO`, two opcode bytes at program 210B and 274B) and
printed 3 5 8.

**Ours (now).** The compare is without sign for every limit, as the real compiler writes it.
`FR04` is the real object byte for byte, left `tests/bytes/OPEN`, is the real domain file, and
is in `e2e_nd500`, where it prints 3 5 12. The change is in the front end, so the host back
end gets the same statements.

**An enumeration that is a component of some bits (new probe `PKU24`).** The same compare
without sign: `FOR v.pe IN REVERSE red:blue` ends a round with `W1 GETBF; W1 - 1B; W1 PUTBF;
W2 GETBF; W TEST W2; IF >>= GO` (107B to 141B) and `FOR v.pe IN REVERSE c2:black` with
`W2 GETBF; W2 COMP c2; IF >>= GO` (241B to 277B). Ours wrote `IF >= GO` in both places (this
shape compiled without a measurement behind it); it is the real object now. A component of
three bits holds 7 one step below the first value, so the loop never ends by itself with
either compare; the probe ends its loops with a WHILE and prints 7 and 3.

**Not proven.** A limit that is worked out or a record component with this kind of loop. The
ND-100 has its own loop code and is not touched.

**Tests.** Unit case `be_nd500.for_enum_reverse_unsigned`; `FR04` and `PKU24` in
`tests/bytes/MATCH`, `tests/ndlink/order/LIST` with a packed real domain each,
`tests/oracle/MANIFEST`, `e2e_nd500`.

## 29. Card R4: no RET for the ENDROUTINE behind a CASE without ELSE whose groups all return (CS08 copied)

**Manual.** A CASE without an ELSE group does nothing for a value that has no group (the
statement behind the CASE is reached), so a routine that ends with such a CASE returns to its
caller for that value. The probe's `f(0)` then leaves `n` as it was. (This reading is the one
`BUGS.md` C12 and the old line of `tests/bytes/OPEN` state, "the manual gives 1 0 11 12 13 14
...". Neither cites a line of the manual, and none was looked up for this card: NOT VERIFIED
against the manual text.)

**Real compiler (PLANC-500 G, measured; `tests/bytes/golden/CS08.LIST`).** The compiler keeps
a word "the code here cannot be reached" (0800 8E88): RETURN sets it, the CASE parser ANDs it
over the ends of all groups (080099AF to 08009AA1) and does not ask whether there is an ELSE
group, and ENDROUTINE writes no RET while it is set (080078A5). So behind

```
ROUTINE VOID,VOID (INTEGER RANGE (0:5)) : f(x)
  CASE x
    INCASE 1  1 =: n  RETURN
    INCASE 2  2 =: n  RETURN
  ENDCASE
ENDROUTINE
```

the object has no RET (program 110B is the ENTS of the next routine). `f(0)` runs on into the
code of the next routine. The real program prints 1 and stops; the manual's reading gives
1 0 11 12 13 14 11 12 13 14.

**Ours (before).** `case_never_falls_out` in `src/planc/fe/lower.c` asked for an ELSE group, so the
RET was written (one byte at program 110B, and the address of the CASE table that points
there) and the program printed the ten numbers.

**Ours (now).** The ELSE group is not asked for. `CS08` is the real object byte for byte, left
`tests/bytes/OPEN`, is the real domain file, and is in `e2e_nd500`, where it prints 1 and
stops like the real program. A host program stops by name at that place since 2026-10-14
(`BUGS.md` H17): a trace showed the real program jumping to the ENTS of the next routine,
which traps under nd500x; a real ND-500 there was not measured.

**Not proven.** A loop as the last statement (the loop parser, 08009BC3 to 08009C5F, was not
read); a CASE without any group; a statement behind such a CASE. All three keep the RET.

**Tests.** Unit case `be_nd500.case_all_return_no_ret`; `CS08` in `tests/bytes/MATCH`,
`tests/ndlink/order/LIST` with its packed real domain, `tests/oracle/MANIFEST`, `e2e_nd500`.

## 30. Card R5: an operation in place does not forget "last stored with 0" and "last stored with 1" (RM07 copied)

**Manual.** A data-element holds what was last put into it: after `0 =: d; ++ d` it holds 1, and
`d =: e` copies 1. (The earlier documents state this as "the manual gives 20" for `RM07`; no
line of the manual is cited there and none was looked up for this card: NOT VERIFIED against
the manual text. It is what the statements mean in any reading.)

**Real compiler (PLANC-500 G, measured).** The register memory has two entries beside the
registers: the data-element last stored with 0 and the one last stored with 1. A plain copy of
such a data-element is written as `W STZ target` / `W SET1 target`. An operation IN PLACE on
the data-element clears the registers that hold it, but NOT these two entries. Four probes,
each run on the real compiler (listing, object, printed output kept):

| probe | source | real code | real prints | the new content |
|---|---|---|---|---|
| `RM07` | `0 =: d; ++ d; d =: e` | `W STZ d; W INCR d; W STZ e` | 19 (the sum) | 20 |
| `RM07A` | `1 =: d; ++ d; d =: e` | `W SET1 d; W INCR d; W SET1 e` | 1 | 2 |
| `RM07A` | `0 =: d; -- d; d =: e` | `W STZ; W DECR; W STZ e` | 0 | -1 |
| `RM07A` | `1 =: d; -- d; d =: e` | `W SET1; W DECR; W SET1 e` | 1 | 0 |
| `RM07A` | `0 =: d; d + 5 =: d; d =: e` | `W STZ; W ADD2 d,5B; W STZ e` | 0 | 5 |
| `RM07A` | `1 =: d; d - 3 =: d; d =: e` | `W SET1; W SUB2 d,3B; W SET1 e` | 1 | -2 |
| `RM07A` | `1 =: d; d * 3 =: d; d =: e` | `W SET1; W MUL2 d,3B; W SET1 e` | 1 | 3 |
| `RM07A` | `1 =: d; d / 2 =: d; d =: e` | `W SET1; W DIV2 d,2B; W SET1 e` | 1 | 0 |
| `RM07A` | `0 =: d; ++ d; ++ d; d =: e` | `W STZ; W INCR; W INCR; W STZ e` | 0 | 2 |
| `RM07B` | `a + 1 =: d; ++ d; d =: e` (a is 5) | `W1 =: d; W INCR d; W MOVE d,e` | 7 | 7 |
| `RM07B` | `a + 1 =: d; d + 5 =: d; d =: e` | `W2 =: d; W ADD2 d,5B; W MOVE d,e` | 11 | 11 |
| `RM07B` | `a + 1 =: d; -- d; d =: e` | `W2 =: d; W DECR d; W MOVE d,e` | 5 | 5 |
| `RM07B` | `0 =: d; ++ d; a + d =: e` | `W STZ; W INCR; W2 := a; W2 + d` | 6 | 6 |
| `RM07B` | `0 =: d; ++ d; IF d = 0` | `W STZ; W INCR; W TEST d; IF >< GO` | 200 (not 0) | 200 |
| `RM07B` | `0 =: d6; ++ d6; d6 =: d1; p(d1)` | `W STZ d6; W INCR d6; W STZ d1; W STZ R.24B` | 0 | 1 |
| `RM07C` | a word of the frame: `0 =: l1; ++ l1; l1 =: le` | `W STZ B.24B; W INCR B.24B; W STZ B.40B` | 0 | 1 |
| `RM07C` | a word of the frame: `1 =: l2; l2 + 5 =: l2; l2 =: le` | `W SET1 B.30B; W ADD2 B.30B,5B; W SET1 B.40B` | 1 | 6 |
| `RM07C` | `0 =: g1; g1 + r1.rb =: g1; g1 =: e` (rb is 4) | `W STZ g1; W ADD2 g1,R.4B; W STZ e` | 0 | 4 |
| `RM07C` | INTEGER2: `0 =: h1; ++ h1; h1 =: h2` | `H STZ h1; H INCR h1; H STZ h2` | 0 | 1 |

**The rule.** `X INCR`, `X DECR`, `X ADD2`, `X SUB2`, `X MUL2` and `X DIV2` on a plain
data-element (of the module or of a routine, a word or a halfword) forget it in the registers
and keep it in the two entries. The stale entry shows only in a plain copy of the data-element
(`d =: e`, and from there on `e` is the data-element last stored with that value); an operand
of an operation and a compare read memory.

**Ours (before).** `write_note` in `src/planc/be-nd500/regs.inc` forgot the data-element in every
entry, so `d =: e` was `W1 := d; W1 =: e` (six bytes more at program 71B of `RM07`), and the
program printed 20.

**Ours (now).** `write_note_in_place`, called for the in-place forms of a plain data-element,
leaves the two entries. `RM07`, `RM07A`, `RM07B`, `RM07C` are the real object byte for byte and
the real domain file, and are in `e2e_nd500`, where they print what the real programs print.

**Host.** Since 2026-10-14 (PLAN.md A5) a host program prints 19 for `RM07` too: the copy
written as `W STZ` / `W SET1` from a stale entry is a CONST fact of the ND-500 back end
(`fact_const` in `regs.inc`, `docs/host/register-memory-on-host.md`). `RM07` to `RM07G` are in
`e2e_host`.

**Not proven.** An array element or a record component changed in place (`W INCR ia(W1)`,
`W INCR R.4B`): entries for such places were not probed and ours notes them as any store.
`++` or `--` whose value is used (`++ g2 =: g3`) is a form ours does not compile; probe `RM07D`
measured it once (`BUGS.md` C19).

**Tests.** Unit case `be_nd500.in_place_keeps_zero_and_one`; the four probes in
`tests/bytes/MATCH`, `tests/ndlink/order/LIST` with a packed real domain each,
`tests/oracle/MANIFEST`, `e2e_nd500`.

## 31. Card R6: a store through a pointer forgets nothing; the address of a data-element a register holds is LADDR (PT01, GEN22, PL01 copied)

**Manual.** A data-element holds what was last put into it, also when it was put there through
a pointer: after `ADDR a =: p; c + 1 =: a; 7 =: IND(p)` the data-element `a` holds 7, and
`a =: d` copies 7. (As in sections 29 and 30: the earlier documents state "the manual gives 7
and 9" without a line of the manual, and none was looked up for this card. NOT VERIFIED against
the manual text.)

**Real compiler (PLANC-500 G, measured).** The store only clears entries of the register memory
that name the place stored into (read earlier at `PACKS` 0801B831 to 0801B846). A place behind a
pointer is no data-element an entry can name, so a store through a pointer clears nothing: a
register, and the entries "last stored with 0 / 1", go on naming a data-element the store has
just changed. Probes, each run on the real compiler:

| probe | source | real code | real prints | the new content |
|---|---|---|---|---|
| `PT01` | `c + 1 =: a; 7 =: IND(p); a =: d` (p is ADDR a, c is 3) | `W2 =: a; W3 := 7B; R := W1; W3 =: R.0B; W2 =: d` | 4 | 7 |
| `PT01` | `c + 1 =: a; IND(p) + 5 =: IND(p); a =: d` | `W2 =: a; R := p; W3 := R.0B; W3 + 5B; R := p; W3 =: R.0B; W2 =: d` | 4 | 9 |
| `PT03` | `0 =: a; 7 =: IND(pa); a =: d` | `W STZ a; ..; W STZ d` | 0 | 7 |
| `PT03` | `c + 1 =: r1.f1; 9 =: q.f1; r1.f1 =: d` (q is ADDR r1) | `R := address of r1; W MOVE R.0B,d` | 9 | 9 |
| `PT03` | a WRITE parameter x that is `g`: `c + 1 =: g; 7 =: x; g =: d` | `W1 =: g; W MOVE 7B,B.24B; W1 =: d` | 4 | 4 |
| `PT03` | a data-element of a routine: `ADDR l =: lp; c + 1 =: l; 7 =: IND(lp); l =: m` | `W2 =: B.24B; W3 := 7B; W3 =: IND(B.34B); W2 =: B.30B` | 4 | 7 |
| `PT03` | `c + 1 =: a; 7 =: IND(pa); a + 1 =: d` | `W2 =: a; ..; W2 + 1B; W2 =: d` | 5 | 8 |
| `PT03` | `c + 1 =: a; 7 =: IND(pa); IF a = 7` | `W2 =: a; ..; W2 COMP 7B` | 200 (not equal) | 100 |
| `GEN22` | `ra(i).a =: x` behind `9 =: IND(ip)` | `W4 * 40B` - the index from the register it was loaded into | the probe was in the run lists before and after: its printed output does not show the rule | |
| `PL01` | `q.f1 + q.f2 =: c; ADDR r2 =: IND(qq); q.f1 + q.f2 =: d` (qq is ADDR q) | q read through the old register | 4 and 4 | 4 and 6 |
| `PL01` | `IND(pa) + 1 =: c; ADDR b =: IND(ppa); IND(pa) + 1 =: d` (ppa is ADDR pa) | pa read through the old register | 6 and 6 | 6 and 7 |

A component of a record is never kept in a register entry, so the second row of `PT03` reads
memory and is right. The WRITE parameter row is a copy-in copy-out parameter: `7 =: x` is a
store into a word of the frame and the copy back happens at the return, so 4 is also the new
content there.

**Ours (before).** `store_note` in `src/planc/be-nd500/regs.inc` forgot, at a store through a pointer,
every data-element an entry named - with four exceptions (the data-elements the routine uses
as pointers, R's memory of where the next frame lies, whole data-elements at a record pointer,
words of the frame). Each exception had been added for a probe where the real compiler kept
the register. The exceptions were the rule: with nothing forgotten every probe that was the
real object stays the real object, and `PT01`, `GEN22`, `PL01` become it.

**Ours (now).** A store through a pointer forgets nothing. The helpers that found "the
data-elements a routine uses as pointers" are taken out.

**The second rule, found on `PL01` (probes `PL02`, `PL03`).** `ADDR x` of a data-element of the
module is `Wn := the address as a number`. When one of W1 to W4 holds `x` at that moment the
real compiler writes `Wn LADDR x` into a new register and then forgets the register that held
`x` (entry and stamp):

| probe | source | real code |
|---|---|---|
| `PL02` 27 | `ADDR pa =: ppa` behind a call | `W2 := number` |
| `PL02` 30 | `c + 1 =: a; ADDR a =: pb` (W2 holds a) | `W3 LADDR a` |
| `PL02` 38, 39 | `ADDR b =: pb; c + 2 =: b; ADDR pb =: ppa; c + 3 =: a` | `W4 LADDR pb`, and the next value gets W2 (it held pb) |
| `PL02` 32, 34 | a record and a record pointer behind a call | the number |
| `PL03` 20, 23 | `0 =: a; ADDR a =: pa`, `1 =: b; ADDR b =: pb` | the number (the two entries do not count) |
| `PL03` 26 | `4 =: r1.f1; ADDR r1 =: q` (R holds the address of r1) | the number |
| `PL01` 24, 25 | `ADDR a =: pa; ADDR pa =: ppa; ADDR r1 =: q` | `W1 := number; W1 =: pa; W2 LADDR pa; W2 =: ppa; W1 := number` (W1 again) |

This rule changes no result of a program; it is in `addr_load`. Why the real compiler does it
was not read in its code.

**Result.** `PT01`, `GEN22`, `PL01` left `tests/bytes/OPEN`; with the new `PT03`, `PL02`, `PL03`
they are the real object and the real domain file and are in `e2e_nd500`.

**Host.** Since 2026-10-14 (PLAN.md A6, A7) a host program prints 4 and 4 for `PT01` too: a
store through a pointer marks every entry that names a data-element (`through_pointer_note` in
`regs.inc`), and a read served from such a register or entry is a FROM or CONST fact for the C
back end (`docs/host/register-memory-on-host.md`). `PT01` to `PT03` and `PL01` to `PL05` are in
`e2e_host`; `GEN22` was and is.

**Found on the way, not built.** `p(IND(IND(ppa)))`: the real compiler stores R into a word of
the frame that nothing reads (`PL04`, `BUGS.md` C20, on `tests/bytes/OPEN`).

**Not proven.** A store into an element of an array of the module still forgets the entries
that name storage of that array (`store_note`, the branch for `IRX_ELEM`): not probed in this
card, unchanged. `ADDR` of a data-element of a routine is `LADDR` in every case (a word of the
frame has no address as a number); whether the register that held it is forgotten there too
was not measured, and ours does not forget it.

**Tests.** Unit case `be_nd500.pointer_store_forgets_nothing`; the six probes in
`tests/bytes/MATCH`, `tests/ndlink/order/LIST` or `tests/ndlink/whole` with a packed real domain
each, `tests/oracle/MANIFEST`, `e2e_nd500`.

## 32. Card R7: the frame words of a handler's part results are free again behind the handler (FL04 copied)

**What the statement means.** In `f(m + 10) + bad(7) =: s` the value of `f(m + 10)` waits while
`bad(7)` is called. `bad` leaves through its error exit, the handler runs, and the statement
goes on: the sum is the waiting value plus what the handler leaves. With `f(m + 10)` = 14 and
10 from the handler the sum is 24. (No line of the manual is cited for this in the earlier
documents and none was looked up: NOT VERIFIED against the manual text.)

**Real compiler (PLANC-500 G, measured).** One pool of frame words for the whole routine
(0800B6D1); a word is free as soon as its value was used. The handler stands in front of the
statements it serves, so the word its own part result took is free again when those statements
are written, and their part result takes the same word. When the handler then runs in the
middle of such a statement it overwrites the waiting value.

| probe | source | real code | real prints | the sum as written |
|---|---|---|---|---|
| `FL04` | handler `f(m) + f(m + 2) =: t`; behind it `f(m + 10) + bad(7) =: s` | `W1 =: B.44B` in the handler and in the statement; ENTS 50B | 14 | 24 |
| `FL05` `two` | handler `f(m) + f(m + 2) + f(m + 4) =: t`; behind it `f(m + 10) + f(m + 20) + bad(7) =: s` and `f(m + 30) + f(m + 40) =: u` | every part result is `B.44B` | 28, 18, 78 | |
| `FL05` `seq` | two handlers one after the other, a statement behind each | first: `L =: B.40B`, part results `B.44B`; second handler `L =: B.44B`, its part result and the statement's `B.50B` | 31, 10, 12 | |

**Ours (before).** A mark (`handler_high` in `src/planc/be-nd500/emit.c`) kept the words a handler
took away from the code behind it: one word more in the frame (ENTS 54B), `B.50B` for the
statement's part result, and 24 printed for `FL04`.

**Ours (now).** The mark is gone. `FL04` left `tests/bytes/OPEN`; `FL04` and `FL05` are the real
object byte for byte and the real domain file and are in `e2e_nd500`, where they print what
the real programs print.

**Host.** Since 2026-10-14 (PLAN.md A8) a host program prints 14 for `FL04` too. Two facts of
the ND-500 back end: WORD - a part result moved into a frame word (`savrg`) is kept by the C
program in `fw[word]`, one C word per frame word of the real compiler (the frame layouts
differ, so not in the program's frame), and a handler's part result in the same word
overwrites it; and at the end of a handler, W1 as the handler left it (the copy `rg[4]`, or
`planc_w1` when the last thing was a call) is the value of the call that failed. Where W1 at a
handler's end is not followed (a loop in the handler), the program stops by name if that
handler runs (`FL02`'s never runs). `FL01` to `FL05` are in `e2e_host`.

**Not proven.** A handler inside a handler, and a handler in a routine inside a routine: the
words such an inner subroutine takes are still fenced off (`temp_floor = max_temps` in
`val_sub`), not probed in this card.

**Tests.** Unit case `be_nd500.handler_words_are_shared`; both probes in `tests/bytes/MATCH`,
with a packed real domain each, `tests/oracle/MANIFEST`, `e2e_nd500`.

## 33. Card R8: where a component of a RECORD PACKED declared "= another component" lies (PKR05 copied)

**Manual.** RM 4541: a component declared `name = other` shares its storage with `other`. The
earlier reading of that, built on 2026-10-13: the two START at the same byte. PLANC-100 F does
that (`tests/oracle100/PKL1` prints 258 and 772 for 16 bits over the first and the third of
the bytes 1 2 3 4).

**Real compiler (PLANC-500 G, measured; five probes, listings in `tests/bytes/golden`).**

| probe | declaration (in a RECORD PACKED) | real code | real prints | same start gives |
|---|---|---|---|---|
| `PKR05` | `us : w1 = b1`, `us : w2 = b3` (bytes 1 2 3 4) | `H2 := R.37777777777B`, `H2 := R.1B` | 1, 515 | 258, 772 |
| `PKR08` | 16 bits over each of the bytes 5 6 7 8, with 1 2 3 4 in front | reads bytes 4-5, 5-6, 6-7, 7-8 | 1029 1286 1543 1800 | 1286 1543 1800 2057 |
| `PKR08` | a store of 25700 into each | the byte in front of the named byte and the named byte become 100 | | |
| `PKR09` | `ul : la = b1`, `ul : lc = b3` | both the bytes 5 6 7 8 | 84281096 twice | 84281096, and bytes 7 8 9 10 |
| `PKR09` | `uc : ca = v1`, `uc : cb = v2` (two halfwords 258, 772) | the LOW byte | 2, 4 | 1, 3 |
| `PKR10` | a record of eight bytes: `ul` over the fifth, sixth and eighth byte | `W2 := R.4B` three times | 151653132 three times | |
| `PKR10` | `us : we = b5` | `H2 := R.3B` (the fourth and the fifth byte) | 2057 | 2314 |
| `PKR11` | `us` and `uc` over an INTEGER4, INTEGER2 over an INTEGER4, INTEGER1 and `uc` over an INTEGER2 | `H2 := R.2B`, `R.6B`; `BY2 := R.3B`, `R.7B`; `H3 := R.6B`; `BY3 := R.13B`; `BY2 := R.11B` | 772 1800 4 8 1800 12 10 | 258 1286 1 5 1286 11 9 |

**The rule.** In a `RECORD PACKED` a component of 8 or 16 bits declared `= g` ENDS on the last
byte of `g`. Over a narrower `g` it therefore starts in front of `g` - over the first byte of
the record one byte in front of the record, offset -1, which the real object carries as the
32-bit number 37777777777B; over a wider `g` it is the low end of `g`. A component of 32 bits
declared `= a byte` is the four-byte pack word that holds the byte. An array, BYTES or a record
declared `= g` starts where `g` starts (`PKR05`, `c12`), and in a record that is not packed an
equivalence starts where the other one starts (`PKR05`, `q3`).

**Ours (before).** The same start for both (the manual's reading), a written difference: three
places in `PKR05`, 258 and 772 printed.

**Ours (now).** `layout_record` in `src/planc/fe/layout.inc` places such a component by the rule above
on the ND-500 layout. `PKR05`, `PKR08`, `PKR09`, `PKR10`, `PKR11` are the real object byte for
byte and the real domain file, and are in `e2e_nd500` and `e2e_host`: the place is decided in
the front end, so the host program reads the same bytes.

**Not proven, refused by name.** 32 bits over a component that is not one byte of a pack word
and does not start a pack word (for example over an INTEGER2 in the middle of a word); an
equivalence of some bits; one over a component that does not end on a byte. The ND-100 layout
is not changed.

**Tests.** Unit case `layout.packed_equivalence_nd500`; the five probes in `tests/bytes/MATCH`
with a packed real domain each, `tests/oracle/MANIFEST`, `e2e_nd500`, `e2e_host`.

## 34. `++` and `--` on a plain data-element when the value is used (BUGS.md C19; RM07D to RM07G)

Not a difference with the manual: a form ours did not compile ("an expression the register
memory does not write"). As a statement `++ g` is `W INCR g` in place. When the value is used
the real compiler writes other code. Measured on PLANC-500 G, four probes:

| probe | source | real code |
|---|---|---|
| `RM07D` | `0 =: g2; ++ g2 =: g3; g2 =: e` | `R := address of g2; W2 := R.0B; W2 + 1B; W2 =: R.0B; W2 =: g3; W STZ e` |
| `RM07E` | `-- g1 =: h` | the same with `W1 - 1B` |
| `RM07E` | `++ g2 =: h; g2 =: e` | `...; W2 =: h; W MOVE g2,e` - g2 from memory |
| `RM07E` | `++ g3 =: h; h =: e` | `...; W2 =: h; W2 =: e` - the register holds h |
| `RM07E` | `++ g4 + 1 =: h`, `p(++ g5)` | `W2 =: R.0B; W2 + 1B; W2 =: h` and `W2 =: R.0B; R := B.10B; W2 =: R.24B` |
| `RM07E` | INTEGER2: `++ s1 =: s2` | `R := address; H2 := R.0B; H2 + 1B; H2 =: R.0B; H2 =: s2` |
| `RM07E` | a data-element of a routine: `++ l =: m` | `W1 := B.24B; W1 + 1B; W1 =: B.24B; W1 =: B.30B` - no R |
| `RM07F` | twice in a row on g1 | `R := address of g1` both times |
| `RM07F` | `c + 1 =: g2; ++ g2 =: h` (W2 holds g2) | `W2 =: g2; W RLADDR g2; W2 := R.0B; W2 + 1B; W2 =: R.0B` |
| `RM07F` | INTEGER1, a range (0:255) | `BY2 := R.0B; BY2 + 1B; BY2 =: R.0B` |
| `RM07F` | `IF ++ g3 > 30` | `...; W2 =: R.0B; W2 COMP 36B; IF <= GO` |
| `RM07G` | a data-element of a routine a register holds: `c + 1 =: l; ++ l =: m` | `W1 =: B.30B; W1 + 1B; W1 =: B.30B; W1 =: B.34B` - no load |
| `RM07G` | INTEGER2, INTEGER1 and a parameter of a routine | `H2 := B.40B; ..`, `BY2 := B.44B; BY2 - 1B; ..`, `W2 := B.24B; ..` |

**The rule.** A data-element of the module is reached through R: `R := its address` as a
number, or `W RLADDR g` when one of W1 to W4 holds `g` (that register is then forgotten); the
register GIREG gives is loaded from `R.0B` in the size of `g`, 1 is added or taken away, and it
is stored back through R. A data-element of a routine is loaded from its word of the frame -
or taken in the register that holds it - changed, and stored back. The register is the value.
R is not remembered, the data-element is read from memory afterwards, and its entries "last
stored with 0 / 1" stay (section 30).

**Ours.** `val_incr_plain` in `src/planc/be-nd500/regs.inc`.

## 35. R is stored into a frame word when it holds a part result and the parameter block is loaded (BUGS.md C20; PL04, PL05)

Not a difference with the manual either: three bytes and one word of the frame that ours did
not write. Measured on PLANC-500 G:

| probe | source | real code |
|---|---|---|
| `PL04` | `p(IND(IND(ppa)))` | `R := ppa; R := R.0B; W2 := R.0B; R =: B.24B; R := B.10B; W2 =: R.24B` |
| `PL05` `inoutput` | `OUTPUT(1,'I6',IND(IND(ppa)))` | `R := B.10B; ..; R := ppa; R := R.0B; W1 := R.0B; R =: B.24B; R := B.10B; W1 =: R.44B` |
| `PL05` `three` | `p(IND(IND(IND(pppa))))` | `R := pppa; R := R.0B; R := R.0B; W1 := R.0B; R =: B.24B; R := B.10B` |
| `PL05` `twopar` | the statement of `PL04` twice | `R =: B.24B` both times (the word is free again at once) |
| `PL05` `tostore` | `IND(IND(ppa)) =: c; p(c)` | `R := ppa; R := R.0B; W1 := R.0B; W1 =: c; R := B.10B` - no store of R |
| `PL05` `operand` | `IND(IND(ppa)) + 1 =: c; p(c)` | no store of R |
| `PL05` `through` | `7 =: IND(IND(ppa)); p(b)` | `W1 := 7B; R := ppa; R := R.0B; W1 =: R.0B; R := B.10B` - no store of R |
| `PL05` `onepar` | `p(IND(pb))` | `R := pb; W1 := R.0B; R := B.10B` - no store of R |

**The rule.** R holds a part result when it was loaded with a pointer that was itself read
through R (`R := R.0B`). When R is then loaded for the parameter block (`R := B.10B`) in the
SAME statement, R is first stored into a new word of the frame, which nothing reads and which
is free again at once. Behind one pointer R holds a data-element, not a part result, and
nothing is stored; in the next statement nothing is stored either.

**Ours.** A mark `r_part` in the register memory, set in `asm_place`, used in `load_frees`,
cleared by every other load of R and at the start of each statement
(`src/planc/be-nd500/regs.inc`).

**Not proven.** Another load of R (a second pointer chain) while R holds such a part result
in the same statement: nothing is stored by ours there, not measured.

## 36. NEW and DISPOSE do not call the handler in force (probe ND01; found by the tutorial gate)

The tutorial program `tests/tutorial/ch12/T1207` makes records with `NEW node IN heap` until
NEW gives NIL, under `ON ROUTINEERROR`. Built by ours it printed its handler's text for ever:
ours wrote `IF -K GO; CALL handler` behind `CALL #NEW`, as behind every call. Measured on
PLANC-500 G (probe `ND01`, a handler in force):

| source | real code behind the call |
|---|---|
| `NEW node IN heap =: q` | `CALL #NEW; IF K RET` |
| `NEW node =: r`, `NEW INTEGER ARRAY (0:3) =: bp` | `CALL #DEMAND; IF K RET` |
| `NEW INTEGER ARRAY (0:3) IN heap =: ap` (measured, not in the probe: ours does not compile that store) | `CALL #NEW; IF K RET` |
| `DISPOSE q`, `DISPOSE r` | `CALL #DISPOSE; IF K RET` |
| `f(3) =: n`, `OUTPUT(1,'I6',n)` | `IF -K GO; CALL handler` |

Ours now writes `IF K RET` behind the three library calls. `ND01` is the real object and the
real domain file and is in `e2e_nd500`; `T1207` passes in the gate `tutorial_nd500`; unit case
`be_nd500.new_dispose_no_handler`. Not measured: the same inside a routine declared inside a
routine (there the form behind a call is `IF -K GO; JUMPG`), unchanged.

## 37. A BYTES that is a component of a record in a text move and in OUTPUT (BUGS.md T6; probe TM02)

Ours refused `'Kari    ' =: p1.pname` ("a store of a whole array or of text") and had no code for
`OUTPUT(1,'A',p1.pname)`. Measured on PLANC-500 G with `TM02`: a record with `BYTES : one(1:6)`
at byte 4 and `BYTES : zero(0:5)` at byte 10, in every place a record can lie.

| the record | `'text' =: r.one` (lowest index 1) | `'text' =: r.zero` (lowest index 0) |
|---|---|---|
| of the module | `R := address; W1 LADDR R.3B; W ADD3 W1,1B,B.30B; W MOVE 6B,B.24B; IF < GO; W1 CLR; W2 CLR; BY SMOVE literal,B.24B` | `R := address; W1 LADDR R.12B; W1 =: B.30B; W MOVE 6B,B.24B; IF < GO; ..` |
| of a routine | `W1 LADDR B.27B; W ADD3 W1,1B,B.50B; ..` | `W1 LADDR B.36B; W1 =: B.50B; ..` |
| behind a pointer a register holds | `W2 LADDR W1.3B; W ADD3 W2,1B,B.30B; ..` | |
| behind a pointer no register holds | | `R := rp; W1 LADDR R.12B; W1 =: B.30B; ..` |
| an element of an array of records, constant index | `W2 := 40B; BY RLADDR ra(W2); W1 LADDR R.3B; ..` | |
| the same, the index a data-element | | `W1 := k; W1 * 20B; BY RLADDR ra(W1); W2 LADDR R.12B; W2 =: B.30B; ..` |

So the descriptor of such a BYTES is built like that of a BYTES of the frame - the address from
`Wn LADDR place of index 0`, which lies below the component when its lowest index is above 0 -
and the place is the component's as for any other use of it. As the SOURCE (`r1.one =: whole`)
the same without the `IF < GO`. R is loaded again by the next statement.

`OUTPUT(1,'A',r.one)` writes the three words of the descriptor straight into the parameter
block, also for a lowest index of 0: `W1 LADDR place; R := B.10B; W1 =: R.44B; W SET1 R.50B
(W STZ for 0); W MOVE highest,R.54B`. For an element with a constant index the order of the
registers is another one than in the move: `W1 := 40B; BY RLADDR ra(W1); W1 LADDR R.3B` - the
index first, and the same register again for the address.

**Ours.** The front end makes the same node for such a BYTES as for a BYTES data-element, with
the component's place of index 0 (`field_array_argument` in `src/planc/fe/lower.c`); the ND-500 back
end builds the descriptor from it (`comp_array`, `comp_array_laddr`, `text_side_build`,
`array_param` in `src/planc/be-nd500/regs.inc`). `TM02` is the real object and the real domain file
and is in `e2e_nd500`; the tutorial programs `T0904` and `T0907` pass `tutorial_nd500`; unit
case `be_nd500.text_into_bytes_component`.

**A part of a BYTES of the module, constant bounds (probe `TM03`, tutorial `T0805`).**

| source | real code |
|---|---|
| `'abracadabra' =: magic(5:15)` | `W1 := 5B; BY2 LADDR magic(W1); W2 =: B.40B; W3 := 17B; W3 + -4B; W3 =: B.34B; IF < GO; W1 CLR; W2 CLR; BY SMOVE literal,B.34B` |
| `magic(9:13) =: word` | the part at B.34B the same way (no IF < GO), the target `word` at B.50B |
| `magic(5:8) =: zero(4:7)` | the source part at B.34B, the target part at B.60B |

Three registers, each the next GIREG gives: the lowest bound, the address of the first byte
(`BYn LADDR array(Wi)`), and the length, which is worked out by the program as highest +
(1 - lowest). The descriptor lies in a temporary of TWELVE bytes (length, address, one word
unused); the eight bytes every built side takes are taken too and stay unused - which is why
the whole BYTES behind a part as source gets B.50B and not the free B.24B. `TM03` is the real
object and domain and is in `e2e_nd500`; unit case `be_nd500.text_into_part_of_bytes`.

**Not built, refused or stopped by name.** A part whose bounds are not both constants, a part
of a BYTES of a routine, of a parameter or of a component (not measured); a BYTES component of
a record that lies inside another record of the module; the ND-100. The host back end was not
looked at for these forms.

## 38. Start values with lists inside lists (BUGS.md T5; probe SV01)

Ours refused four kinds of start value ("this kind of start value"). The data area of the real
object of `tests/oracle/dcl/SV01` is the measurement:

| declaration | bytes in the data area |
|---|---|
| `INTEGER ARRAY ARRAY : k(1:2,1:3) := ((1,2,3),(4,5,6))` | the words 1 2 3 4 5 6: the elements in the order of the FIRST index |
| `BYTES ARRAY : town(1:3,1:6) := ('Oslo  ','Bergen','Tromso')` | the 18 characters, row after row |
| `book : b1 := ('PLANC manual', (1986, 5, 17), 310)` | the 12 characters, the halfword 1986, the bytes 5 and 17, the word 310 - each at the place of its component |
| `pair ARRAY : pt(1:2) := ((1, 2), (3, 4))` | the words 1 2 3 4 |

The real program prints 3 4 66 111 1986 17 310 2 3 77 (`k(1,3)`, `k(2,1)`, `town(2,1)`,
`town(3,6)`, the record's components, `pt(1).right`, `pt(2).left`, and a plain data-element
behind them all).

**Ours.** `init_nested` in `src/planc/fe/lower.c` fills the image type by type: an array element by
element (the element size is the size of the array divided by the number of its elements), a
record component by component, a row of BYTES from a text, anything else one constant in the
size of its place. It is used where the two older fillers gave up. The image is made in the
front end, so the ND-500 and the host program have the same data. `SV01` is the real object,
data area included, and is in `e2e_nd500` and `e2e_host`; the tutorial programs `T0802`,
`T0902` and `T0909` pass; unit case `be_nd500.start_values_nested`.

**Not built.** A component of some bits, or one declared `= another`, inside such a start
value; the ND-100 layout (not measured).

## 39. SUCC and PRED, FORCE to an enumeration, FOR IN REVERSE over a list (BUGS.md T2, T4, T3; probe SU01)

Three forms ours refused. Measured on PLANC-500 G with `tests/oracle/be/SU01`:

| source | real code | prints |
|---|---|---|
| `SUCC light =: light` | `W1 := light; W1 + 1B; W1 =: light` - not `W INCR light` | 1 |
| `SUCC light =: c`, `PRED c =: light` | `W2 := light; W2 + 1B; W2 =: c`, `W2 := c; W2 - 1B; W2 =: light` | 2, 1 |
| `w FORCE colour =: c`, `p(c FORCE INTEGER)` | `W MOVE w,c`, `W MOVE c,R.24B` - no code for the FORCE | 2 |
| `FOR i IN REVERSE 1:3, 7, 10:12` | `BY WCONV 3B,i; CALL body; W LOOPD i,1B; BY WCONV 7B,i; CALL body; BY WCONV 14B,i; CALL body; W LOOPD i,12B` | 3 2 1 7 12 11 10 |

So SUCC and PRED are a plain add and subtract of 1 in a register, and the store of the result
into the operand itself is not turned into an operation in place (`x + 1 =: x` is `W INCR x`);
a list IN REVERSE keeps the order of its items and only counts each range down.
`3 FORCE colour` (a constant) gets the warning `ILLEGAL DATA-ELEMENT TO BE CONVERTED` from the
real compiler and is not in the probe.

**Ours.** All three are made in the front end (`src/planc/fe/lower.c`: `lower_standard` for SUCC,
PRED and FORCE; the list branch of the FOR; the mark `not_in_place` of `src/planc/ir/ir.h` keeps
SUCC out of `in_place_form` in the ND-500 back end). `SU01` is the real object and domain and
is in `e2e_nd500` and `e2e_host`; the tutorial programs `T0708`, `T0711`, `T0603` pass; unit
case `be_nd500.succ_force_reverse_list`.

**Not built.** The ND-100 (not measured, refused by name); SUCC and PRED of a value that is
not one word.

## 40. Pointers: the address of a record component, `++` on a pointer, FOR with a pointer over an array (BUGS.md T12, T16; probes AD01 to AD03)

The tutorial program `T1206` held three things. The first was refused by name; the other two
ours compiled into WRONG code, and only the gate `tutorial_nd500` showed it.

| source | real code (PLANC-500 G) | ours before |
|---|---|---|
| `ADDR(corner.py) =: ip` | `R := address of corner; W1 LADDR R.4B; W1 =: ip` | refused |
| `++ ip`, `-- ip` (INTEGER POINTER) | `W ADD2 ip,4B`, `W SUB2 ip,4B` | `W INCR ip`: one byte on |
| `++ tp` (a pointer to a record of 12 bytes), `++ hp` (INTEGER2 POINTER) | `W ADD2 tp,14B`, `W ADD2 hp,2B` | `W INCR` |
| `FOR ip IN ia DO .. ENDFOR`, `ia(1:5)` | `W2 := 1B; W2 LADDR ia(W2); W2 =: ip; W3 := 5B; W3 LADDR ia(W3); W3 =: B.24B; W2 COMP W3; IF >> GO past; body; W ADD2 ip,4B; W COMP2 ip,B.24B; IF <<= GO top` | the pointer got the index values 1 to 5 |
| the same over an array of a routine | `W4 := 1B; W4 LADDR B.20B(W4); W4 =: B.40B; W1 := 3B; W1 LADDR B.20B(W1); W1 =: B.44B; ..` | |

The real programs print 8 7 8 (`AD01`), 30 10 7 3 20 (`AD02`) and 11 51 24 6 15 (`AD03`).

**Ours.** The address of a one-word component: `addr_known` and `addr_load` in
`src/planc/be-nd500/regs.inc`. The pointer step and the pointer FOR are made in the front end
(`src/planc/fe/lower.c`, at the lowering of `++` and of FOR over an array), so the host program is
right too. The address of an element of a word array of a routine with a constant index, which
the pointer FOR needs, is taken by `addr_elem_is_plain`. All three probes are the real object
and domain and are in `e2e_nd500` and `e2e_host`; `T1206` passes; unit case
`be_nd500.pointer_steps`.

**Not built, stopped by name.** A pointer as the control variable IN REVERSE, over an array
parameter or over a range; the address of a component that is not one word. **Not measured:**
`++` on a pointer to an array; all of this on the ND-100, which keeps what it had.

## 41. Whole arrays of words and halfwords: `a =: b` and `7 =: a` (BUGS.md T7; probe WM01), and an imported record in a record store (T10; probe RI01)

Ours refused a whole array that is not BYTES on either side of a store. Measured on PLANC-500 G
with `tests/oracle/be/WM01`:

| source | real code |
|---|---|
| `a =: b`, INTEGER arrays (1:4) | `W ADD3 address of a for index 0,4B,B.30B; W MOVE 4B,B.24B; W ADD3 address of b for index 0,4B,B.40B; W MOVE 4B,B.34B; IF < GO; W1 CLR; W2 CLR; W SMOVE B.24B,B.34B` |
| `z =: y`, INTEGER arrays (0:2) | `W1 CLR; W2 CLR; W SMOVE descriptor,descriptor` - both descriptors are data |
| `h =: g`, INTEGER2 arrays (1:3) | `W ADD3 ..,2B,B.30B; W MOVE 3B,B.24B; ..; H SMOVE B.24B,B.34B` |
| `la =: lb`, arrays of a routine | `W1 LADDR B.20B; W ADD3 W1,4B,B.60B; W MOVE 3B,B.54B; W2 LADDR B.34B; W ADD3 W2,4B,B.70B; W MOVE 3B,B.64B; IF < GO; W1 CLR; W2 CLR; W SMOVE B.54B,B.64B` |
| `7 =: a` | the descriptor of `a` as above; `IF < GO; W2 CLR; W3 := 7B; W3 SFILL B.24B` |
| `9 =: y` | `W2 CLR; W3 := 11B; W3 SFILL descriptor in the data` |
| `3 =: g` (INTEGER2) | `..; W2 CLR; H3 := 3B; H3 SFILL B.24B` |

It is the text move's code with the size of an element: the length is counted in ELEMENTS, the
address is that of the first element, so the lowest index is added in BYTES. The real program
prints 1 4 5 7 3 7 7 9 3 5.

**Ours.** The front end makes the same node as for BYTES when both arrays have elements of the
same size, 2 or 4 bytes (`src/planc/fe/lower.c`); the ND-500 back end writes `H` / `W` for the size
of an element and multiplies the lowest index (`text_side_build`, `val_text_move`,
`val_fill_wide`, and `text_descriptor` in `emit.c`). `WM01` is the real object and domain and
is in `e2e_nd500`; the tutorial program `T0806` passes; unit case `be_nd500.whole_array_store`.
Stops by name, not measured: one value that is no constant into such an array; an array
parameter on either side; the ND-100.

**An imported record (T10).** `origin =: dots(i)` with `origin` imported from another module
of the same source is `BY BMOVE ORIGIN,W2.0B,10B`: the block move every record store has, with
the outside name (a DRF group) as the operand. The front end did not take an imported record
as a record at a known place (`record_base`). `tests/oracle/be/RI01` is the real object and
domain; the tutorial program `T1402` passes; unit case `be_nd500.imported_record_store`.

**Not measured.** OUTPUT of a component of an element whose index is worked out (the order of
the registers there); a BYTES component as a parameter of a routine.

## 42. INPUT, and the value of OUTPUT and INPUT (BUGS.md T1; probes SU02, IN01, IN02, IN03)

Measured on PLANC-500 G. INPUT fills the parameter block of OUTPUT - the device at `R.24B`, the
format at `R.30B` - and the third word is where the result goes:

| source | real code |
|---|---|
| `INPUT(1,'I8',n)` | `R := B.10B; W SET1 R.24B; BY BMOVE format,R.30B,14B; CALL #INI4; IF K RET; R := B.10B; W MOVE R.44B,n` |
| `INPUT(1,'I',a(2))` | `...CALL #INI4; IF K RET; W2 := 2B; R := B.10B; W MOVE R.44B,a(W2)` - the index after the call, R after the index |
| `INPUT(1,'A8',who)`, BYTES of the module | `...; BY BMOVE descriptor,R.44B,14B; CALL #INBY; IF K RET` |
| `INPUT(1,'A4',t)`, BYTES of the frame | `...; W2 LADDR B.40B; W2 =: R.44B; W STZ R.50B; W MOVE 3B,R.54B; CALL #INBY; IF K RET` |
| `INPUT(1,'I8',n) =: got` | the statement, then `W1 =: got` |
| `OUTPUT(1,'I',12345) =: n` | the statement, then `W1 =: n` |
| `OUTPUT(1,'I',k) + total =: total` | `...CALL #UTI4; IF K RET; W1 + total; W1 =: total` |
| `INPUT(1,'I4',v)`, v an INTEGER parameter | refused: `ILLEGAL DATA TYPE "INPUT"` (IN03) |

The number `#INI4` read is moved behind the call as the copy back of a WRITE parameter is. The
value is what the library routine leaves in W1: the characters written or read (SU02 prints
`12345     5abc     3`; IN02, which reads the line `EXIT` with `'I4'`, prints `41`).

**Ours.** The front end makes `IRS_INPUT_INT` and `IRS_INPUT_TEXT`, and for the value an
expression `IRX_IO_VALUE` that holds the statement; it takes the value only as the first thing
its statement works out, with data-elements and numbers as the other operands
(`lower_standard`, `io_first` in `src/planc/fe/lower.c`). The ND-500 back end writes INPUT in
`val_output` and the copy back with `copy_back_slot` (`regs.inc`); the value is W1. SU02, IN01
and IN02 are the real objects and domains and are in `e2e_nd500`; the tutorial programs T0405,
T0407 and T0811 pass; unit case `be_nd500.input_and_io_value`. The host runs SU02, and since
2026-10-14 INPUT too: `#INI4` and `#INBY` were read from the real library (`src/planc/runtime/planc_io.c`),
T0407 and T0811 pass in `tutorial_host` (IN01 and IN02 not: BUGS.md H16).

**Not measured, refused by name.** INPUT into a parameter (the real compiler refuses an INTEGER
value parameter; ours says "not compiled yet"); into an element of an array of the frame, a
component, a place that is not an INTEGER of four bytes, a BYTES parameter; the value of
OUTPUT or INPUT anywhere but first in its statement; the ND-100.

## 43. One row of an array of BYTES as a text: `town(i)` (BUGS.md T15; probes BR01, BR02)

Measured on PLANC-500 G with `BYTES ARRAY : town(1:3,1:6)` of the module and `w(0:1,0:3)` of a routine:

| source | real code |
|---|---|
| `OUTPUT(1,'A',town(i))` | `...format; W1 := i; W1 * 6B; W MOVE 6B,B.34B; W MOVE 1B,B.30B; BY2 LADDR town-7(W1); W2 =: B.24B; BY BMOVE B.24B,R.44B,14B; CALL #UTBY` |
| `OUTPUT(1,'A',town(2))` | `W MOVE 6B,B.34B; W MOVE 1B,B.30B; W2 := 14B; BY1 LADDR town-7(W2); W1 =: B.24B; ...` - the constant index after the bounds |
| `town(3) =: s` | the row's twelve bytes at B.24B as above; `W SUB3 B.34B,B.30B,B.40B; W ADD3 B.30B,B.24B,B.44B; W INCR B.40B`; s at B.50B; `IF < GO; W1 CLR; W2 CLR; BY SMOVE B.40B,B.50B` |
| `s =: town(1)` | the row's twelve bytes FIRST, then s's descriptor, then the SUB3 / ADD3 / INCR of the row, `IF < GO`, the move |
| `'abcd' =: w(0)` (frame) | `W MOVE 3B,B.50B; W STZ B.44B; W2 := 0B; BY1 LADDR B.24B(W2); W1 =: B.40B; W SUB3 ...` - index 0 is loaded too |

`town-7` is the address of the element (0, 0): the row's descriptor has the address for ITS index 0, the byte
in front of its lowest one. BR01 prints `Oslo  BergenTromsoBergenTromsoNarvikTromso`.

**Ours.** The front end makes the row an `IRX_SUB_ARR` whose `a` is that byte element (`bytes_row_argument` in
`src/planc/fe/lower.c`); the ND-500 back end writes it in `row_desc_build`, `array_param` and `row_side_finish`
(`regs.inc`); the host takes the address of the element (`src/planc/be-c/emit_c.c`). Unit case `be_nd500.bytes_row`.
Not measured, refused by name: a row as a routine's parameter, a row on both sides of one move, a row of an
array parameter, the ND-100.

## 44. FOR over the members of a set, and CONVERT of an enumeration (BUGS.md T9; probes FS01, CV01)

| source | real code |
|---|---|
| `FOR d IN free DO`, `days` a set of an enumeration of 7 values | `W STZ d; top: W1 := d; BI TEST free(W1); IF = GO skip; CALL body; skip: W INCR d; W COMP2 d,6B; IF <<= GO top; GO past; body: ENTD; L =: B.x; ...; JUMPG B.x` |
| `FOR k IN ns DO`, `INTEGER RANGE (0:40) SET` (8 bytes) | `W STZ k; top: W1 := k; BI TEST ns(W1); IF = GO skip; CALL body; skip: W LOOPI k,77B,top` - to 63, the last bit, not 40 |
| `FOR e IN loc DO`, a set of the routine | the same with `BI TEST B.24B(W1)` |
| `d CONVERT INTEGER =: n` | `W1 := d; W1 =: n` (an INTEGER: `W MOVE i,n`) |
| `OUTPUT(1,'I3',d CONVERT INTEGER)` | `W2 := d; W2 =: R.44B` |

The loop is the one FOR has over a range from 0, with the form the control variable's type gives it (INCR and a
compare without sign for an enumeration, LOOPI for an INTEGER); the body is the local subroutine of a FOR over a
list. FS01 prints `2 5 6 1 33 40 2 5 6`.

**Ours.** `lower_for` and `lower_for_range` in `src/planc/fe/lower.c` (the member test in front of the call, `for_set`);
CONVERT of an enumeration is an `IRX_WIDEN` to the same size, which the ND-500 back end writes as a load
(`regs.inc`). Unit case `be_nd500.for_over_set`. Not measured, refused by name: IN REVERSE, a set of more than
eight bytes, the ND-100.
