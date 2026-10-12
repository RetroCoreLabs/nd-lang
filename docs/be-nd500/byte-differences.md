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

### What was done

Nothing of it was built in round one. When it is built it must only ever leave out work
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
