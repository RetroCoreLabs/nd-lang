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

**After round two: 144 probes** (twelve new: `be/JMP01`-`JMP05` for the jump sizes, `be/RM01`-`RM07`
for the register memory), **66 match byte for byte, 78 are open.** What turned them green, in the
order it was built:

| Step | Where | Probes matching after it |
|---|---|---|
| start of round two | | 32 of 132 |
| the register memory (section 6), with the jump sizes (section 8) already in | `src/be-nd500/regs.inc`, `jumps.c` | 48, and `RM01`-`RM06` as they were added: 54 of 144 |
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
| arithmetic between constants is worked out when the program is compiled (9.6) | `src/fe/lower.c`, `fold_constants` | 83, and `KF01`-`KF09` as they were added: 92 of 153 |
| array elements, record components through R and through pointers, `IND`, the store rule of `GSTOR` and `0801C234`, compares, FOR start values and their order, the pointer of a USING (9.2 to 9.5) | `regs.inc`; `lower.c` and `ir.h` (`ir_expr.shape`) | 104 |
| new probes `PT02`, `RM08`-`RM10`; a compared part result gives its register back with its stamp | `regs.inc`, `compared` | 108 of 160 |
| the divide without sign in the registers `GIREG` gives; a failed ASSERT's call; a constant for a STANDARD routine with one MOVE; an address as in-value straight into W1; narrow constants of operations | `regs.inc`, `emit.c` | 110 |
| `ADDR(x).c`: `R := address` as a constant | `regs.inc`, `asm_place` | 111 |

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

The mechanism is in `src/be-nd500/regs.inc` (part of `emit.c`), with a comment block at each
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

`src/be-nd500/jumps.c`, a pass over the finished assembly text, called once at the end of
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
below is built in `src/be-nd500/regs.inc` unless it says otherwise; the comment block at each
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
  done in `src/fe/lower.c`, `relation`);
- else the left operand is in a register: `Xn COMP right` (`08018C87`; `RM09` 10) - also for a
  data-element a register holds, so `X COMP2 Wn,operand` is never written;
- else `X COMP2 left,right`, the right one as its register if a register holds it (`RM09` 12).
- A relation as a value: `X STZ temp` at the start, `X SET1 temp` at the end, both written
  directly (`080181BD`, `08018E0F`), the label without `GENLDEF`; entries 0 and 1 are not
  touched. `GENBOOL` (`08018FD8`) returns at once for it.

### 9.5 FOR

Built by the parser from stores and relations (9.1). Measured (`FR01`, `FR02`, `GEN18`, `GEN35`):

- the start value is stored FIRST, then the limit is worked out (`FR01` 21, at 331B to 356B).
  `src/fe/layout.inc` had this the other way round for the ND-500, from a reading of the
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

### 9.6 Arithmetic between constants (`src/fe/lower.c`, `fold_constants`)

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
