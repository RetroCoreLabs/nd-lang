# The link information area of a domain file - what is in it and how ND Linker B01 writes it

Written 2026-10-12. Everything here was read out of real domain files, out of the code of
`LINKER-B01:DOM` (disassembled, and followed in instruction traces of real links under the
nd500x emulator), or out of the ND Linker manual. Each statement says which. `ndlink` writes
the area by the method described here (`src/ndtools/ndlink/linkinfo.c`); the comments there cite the
sections of this page as "LI n".

How sources are named:

- **LM nnnn** - `ND-860289-2-EN ND Linker User Guide and Reference Manual.md`, line nnnn, in
  the NDInsight repository (`Reference-Manuals/`). Appendix G (LM 9250-9325) is the layout of
  one entry.
- **B01 nnnnn** - the instruction at address `B00nnnnnH` of `LINKER-B01:DOM` (the linker is
  loaded as segment 26B, so its code starts at `B0000000H`). Disassembled with
  `nd500-dis -a -s 0`; the instructions that really ran were taken from
  `nd500x --monitor --trace-file`.
- **NAME.DOM +nn** - byte nn (hex) of the link information area of that real domain, that is
  file offset `202000H + nn`. `oracle-out/NAME/NAME.DOM` is the domain the oracle
  (`tools/oracle/planc500-oracle.sh`) left; M1, S2 ... S7 are the hand-made measurements of
  section 8.

## 1. In short

- The area starts at `202000H` in the file (header field at `D0H`). It holds a **list of
  entries, one per symbol**, each 22B (18) bytes and the name long, one directly behind the
  other, and four zero bytes that end the list. The header field at `D4H` is the size of
  that: list and end mark. A domain without symbols has size 0 and nothing in the area
  (GEN04.DOM: `D4H` = 0, area all zero).
- The list is the linker's **symbol table written out**: all defined symbols of the domain
  (program and data, also the `#` names of the libraries), and - if the domain was closed with
  undefined references - one entry for every place that still waits.
- The order is **by chain, then by value**: the chain of a name is the exclusive-or of its
  bytes modulo 128; inside a chain ascending value.
- **Behind the list** the real linker leaves up to 252 bytes that are not counted in the
  size: what lay behind the last entry in its memory. They are other entries of the table.
- One bit field of an entry (the byte after the name length) depends on **what the block of
  memory was used for before**.
- Nothing in the area is a date, a time, a file name, a user name or the version of the
  linker. Two things depend on the session: the two segment numbers of the linker's own
  address space (section 7).

Because of the last three points the area cannot be made from a list of names and values.
It has to be made the way the linker makes it: by keeping the same table in the same memory.

## 2. One entry (LI 2)

LM 9255-9325 gives the layout; the real files agree with it in the places of all fields.
Numbers are stored most significant byte first.

| Offset | Bytes | Name | What it is | State |
|---|---|---|---|---|
| 00B | 4 | ELINK | In the file: the address of the next entry, as an address in the LINKER's address space - `18000000H` + file offset under nd500x (section 7). In the entry after the last: 0. In the linker's memory: the next entry of the same chain. | understood |
| 04B | 1 | SL | Length of the name, 0 to 255. | understood |
| 05B | 1 | NLE, OPER, SAVE | Section 3. | understood |
| 06B | 1 | IDENT | Language code of the module that made the entry (2 = PLANC, the second byte of BEG). | understood |
| 07B | 1 | flags | Section 3. | understood |
| 10B | 4 | VAL | A defined symbol: its value, a full address (`0800075AH` = segment 1, byte 75AH). An undefined entry: the address of the bytes that refer to the symbol. | understood |
| 14B | 4 | SIZ | Size of a common block, or the index in a start vector (LM 9320). 0 in every entry of every domain looked at: PLANC makes neither. | understood from the manual and the code (B01 23820 stores the size); no real entry with a value seen |
| 20B | 2 | reserved | No routine read in the linker writes these two bytes. 0 in every domain looked at. | understood: never written |
| 22B | SL | SS | The name, whole. The linker does not cut names: S7 has one of 33 letters. (The cut at ten letters in PLANC programs is the compiler's, in the object file.) | understood |

BE01.DOM, the whole area (size `C0H` in the header):

```
+00  18202019 07 12 02 00 0800075A 00000000 0000 "#OUTBYT"   chain 22H
+19  18202030 05 12 02 00 08000378 00000000 0000 "#UTI4"     chain 5FH
+30  18202048 06 02 02 00 08000772 00000000 0000 "#INBYT"    chain 6BH
+48  18202060 06 12 02 00 08000711 00000000 0000 "#GETNO"    chain 74H
+60  18202078 06 12 02 00 0800066F 00000000 0000 "#SPASI"    chain 7BH
+78  18202090 06 12 02 00 080006D6 00000000 0000 "#ERROR"    chain 7BH, higher value
+90  182020A6 04 12 02 00 08000793 00000000 0000 "MON1"      chain 7DH
+A6  182020BC 04 12 02 00 080007A8 00000000 0000 "MON2"      chain 7EH
+BC  00000000                                                the end; size = C0H
+C0  06 02 02 00 08000772 00000000 0000 "#INBYT"             not counted: section 5
+D4  00000000 04 12 02 00 08000793 00000000 0000 "MON1"      not counted, ends at +EA
```

## 3. The two bit bytes (LI 3)

**The byte at 07B.** LM 9284-9287 and 9311-9318 name eight bits, OMIT SELECT GLOB DMPF CLAB
DSYM DREF UDEF from the top. Measured (S2, S4) and read in the code:

| Value | Where | Meaning |
|---|---|---|
| 00H | a program symbol, defined (DEF) | no bit |
| 06H | a data symbol, defined (DDF) | DSYM and DREF (B01 237D9, 237DD) |
| 01H | REF to an undefined name, the place in the program area | UDEF (B01 23B19) |
| 03H | REF, the place in the data area (also in free mode over the data area) | UDEF, DREF (B01 23B34) |
| 05H | DRF, the place in the program area | UDEF, DSYM (B01 23B45) |
| 07H | DRF, the place in the data area | UDEF, DSYM, DREF |

So DSYM says which kind of symbol, DREF says where the place lies that refers (for a
definition the linker sets both). CLAB (common block), GLOB (start vector), OMIT and SELECT
belong to commands and languages `ndlink` does not have; none is set in any domain looked at.

**DMPF (`10H`) is the mark of the list routine**, and it does get into files. The routine
that prints a list of entries (B01 1EB5F) works on one kind of entry at a time - the five
low bits of 07B must be equal to the kind asked for (1EBD7) - and uses DMPF for "printed
already": it first clears DMPF in every entry of every chain (1EB96), then picks the
smallest entry of the kind that has no DMPF, sets DMPF in it (1ECD8) and prints it, until
none is left. (The stretch 1ECCE-1ECE1 is misread by the disassembler; read from 1ECCF.)
The order is by name - or by value when the answer to the list command's second question
starts with "N" (1C3B4) - and of two equal ones the entry met first in the chains.

When a domain with undefined entries is closed, B01 prints them first (0893E counts them,
089B5 calls 1C727, which calls 1C3AE): four passes, for the kinds `01H`, `03H`, `05H`,
`07H`. Each pass clears what the pass before set. So **in the file the undefined entries of
kind `07H` - a reference to a DATA symbol from a place in the DATA area - have `17H`, and no
other entry has DMPF.** Measured: CHATCTST and CHATVT (3 such entries each), CHATARR (40),
all in `tests/ndlink/order`; LK02 has kinds `01H` and `05H` only and no mark. A close with a
map (`CLOSE YES,NO`, measurement S4) goes on to list the defined entries (kinds `00H`,
`06H`, `0EH`: 1C365-1C385); its last pass, for common blocks, prints nothing in a domain
without them and leaves no mark at all - which is why S4 shows `07H`. `ndlink` runs the
four passes of a plain close (`lit_list`, `ndl_close`).

**The byte at 05B.** The manual's drawing puts NLE in front. The code numbers the bits of the
32-bit word at 04B from the least significant end: SAVE is bit 17 (B01 1F20A), the operation
field OPER bits 18 to 20 (B01 23B5E), the numeric length NLE bits 21 to 23 (B01 18D07). In the
byte: `02H` SAVE, `1CH` OPER, `E0H` NLE; `01H` is the bit the manual calls reserved.

- **SAVE** is set for every entry when it is made, unless a SAVE-ENTRIES command was given
  (B01 1F202). Only entries with SAVE are written at close (B01 08B29).
- **OPER** is `ENUMERATION(add, substract, multiply, divide, normal)` (LM 9297). A reference
  writes all three bits: 4, "normal", `10H` in the byte (the other values are for the MIS
  ADD/SUB/MUL/DIV groups). **A definition writes only the two low bits**: 0 for DEF, 1 for
  DDF (B01 237E3, 237EB: `PUTBF R.4,18,2`). The third bit keeps what the block of memory held.
- **NLE** is not written by any of the routines a plain load goes through. 0 everywhere.

That gives the four values seen, and explains the one the first measurements could not:

| Byte | Entry |
|---|---|
| 02H | DEF in memory never used, or in a block a definition had before |
| 12H | DEF in a block a reference had before; and every reference |
| 06H | DDF in memory never used |
| 16H | DDF in a block a reference had before |

`#INBYT`, which no module refers to, has `12H` in TRAP2.DOM (+4C) and `02H` in BE01.DOM
(+35). In TRAP2 its block had held a reference to another name of six letters; in BE01 it
was fresh memory. Both come out right in `ndlink` because it keeps the blocks (section 5).

## 4. The order of the list (LI 4)

**Chains.** The linker has 128 chains for the symbols of the domain. The chain of a name is
the exclusive-or of all its bytes, modulo 128 (B01 1EFAF-1F011). At close the chains are
written 0 to 127 (B01 08B15). TRAP2.DOM: `#OUTBYT` 22H, `#UTBY` 39H, `#UTI4` 5FH, `#INBYT`
6BH, `#GETNO` 74H, `#SPASI` 7BH, `#ERROR` 7BH, `MON1` 7DH, `MON2` 7EH - ascending.

**Inside a chain: ascending VAL, without sign.** A new entry is put in front of the first
entry whose VAL is not smaller (B01 1F26D-1F271). `#SPASI` (`0800060AH`) stands before
`#ERROR` (`08000671H`) in TRAP2.DOM. Of two entries with the same VAL the one made later
comes first: in S3, TT (a reference at `0800000DH`, made last) stands before RR (defined as
`0800000DH`).

The first write-up (`measurements.md` section 9) said "definition order within one value of
the hash". That fitted the files it had; the rule is the value.

The order does not depend on the order of loading (S6: the same two files in both orders
give the same names in the same order), nor on the alphabet, nor on the kind of symbol.

## 5. The linker's memory, and the bytes behind the list (LI 5)

The table lies in a segment of its own, entries one behind the other from byte 4
(`10000004H` under nd500x). The routines:

| What | Where | Rule |
|---|---|---|
| a block for a new entry | B01 1F183 | If a block of the same NAME LENGTH was freed before, the one freed last is taken (one list of free blocks per length, B01 27360H). Else 22B + SL bytes from the end of the table. In the block: bytes 06B and 07B set to 0, SL stored, SAVE set. **Nothing else is cleared.** |
| entering | B01 1F217 | section 4 |
| search | B01 1F018 | the first entry of the chain with the same length, the same kind (DSYM) and the same name |
| taking out | B01 23762, 23C03, 22D30 | the entry leaves its chain and becomes the first of the free list of its length; its bytes stay |
| writing at close | B01 08A8A | for every entry with SAVE, chain by chain: **274 bytes are moved** from the table to the area (B01 08BAB: `BY BMOVE IND(B.44),R2.0,274`), then the first four bytes there get the address of the byte after the entry (place + 22B + SL). After the last entry four zero bytes. The size is everything up to and with those. |

274 is 18 + 256: the entry is declared with a name of 256 bytes (LM 9323, `ss(0:255)`), and
the whole record is moved. The next entry is written on top of what was moved too much - but
behind the LAST entry nothing follows, so there the file keeps what lay behind that entry in
the table: up to 274 - 18 - SL bytes. The four zero bytes of the end mark lie on top of the
first four of them.

BE01.DOM again: the last entry written is `MON2`. Behind it in the table lay the entry
`#INBYT` (its first four bytes are under the end mark, the rest is at +C0) and then `MON1`,
whose ELINK in the table is 0 because it is the last of its chain (+D4). Then the table
ends. That is exactly what the first measurements called "left-over bytes, one to three whole
entries without their first four bytes".

S2 shows the blocks being used again. Groups: `DEF A>`, `REF BB`, `REF CC`, `REF BB`,
`DEF BB`, `DRF DD`, `DDF DD`, `REF EE`. `A>` is in the last chain (7FH) and was made first,
so the 252 bytes behind it are the table from its second block on:

```
+68  [ELINK under the end mark] 02 16 02 06 08000005 .. "DD"   block 10000018H
+78  10000040 02 12 02 01 08000009 .. "CC"                     block 1000002CH, undefined
+8C  10000054 02 12 02 00 08000011 .. "BB"                     block 10000040H
+A0  00000000 02 12 02 01 08000016 .. "EE"                     block 10000054H, undefined
```

The two references to BB took the blocks at `10000018H` and `10000040H`. `DEF BB` took them
out, lowest place first, so `10000040H` was freed last and the definition got it (`12H`:
the bit of the reference is still there). `DRF DD` got `10000018H`, `DDF DD` freed it and
took it again (`16H`). The ELINKs here are the chain in the table: CC -> BB -> EE, ascending
value.

**All undefined entries are written too.** They have SAVE like every entry. (LM 6378 says an
undefined entry is saved only if SAVE-ENTRIES names it; B01 writes them without - measured in
S2, S3, S4 and in the two oracle probes that were closed with undefined references, T1311
and T1404.)

## 6. What each group does to the table (LI 6)

| Group | Where | What happens |
|---|---|---|
| REF, DRF to a defined symbol | B01 2392D | The place is filled. No entry is made, none is changed (S3: AA keeps `02H` after `REF AA`). |
| REF, DRF to a name that is not defined | B01 23AFB | **A new entry for every such group**, entered with the address of the place as VAL: flags of section 3, IDENT, OPER = 4, name. SIZ and the two bytes at 20B are not written. There is no "symbol with a list of places" - the undefined entries are the list. |
| DEF, DDF | B01 233EF | As long as the search finds an undefined entry of this name and kind: the place it names is filled and the entry is taken out (lowest place first). Then the definition is entered with its value: IDENT, flags, the two low bits of OPER, VAL, SIZ = 0, name. |
| LIB | B01 22EAC | Only looks the name up. No entry. |
| RMV | B01 23BE7 | Every entry of that name is taken out whose kind is the AREA IN USE: program symbols while the program area is in use, data symbols otherwise. S4: `DEF RM, RMV RM` in program mode - RM is gone; `DDF RN` then `RMV RN` in program mode - RN stays. |
| END | B01 22CE7 | Every DEFINED entry whose name starts with the byte `1EH` is taken out (names for one module only). S4: a name `1EH "L"` defined in the first module is not in the list, and a reference to it from the second module is undefined, in the block the definition had. |
| the fast load vector (LBB) | - | Only looks names up. |

A program symbol and a data symbol of the same name are two symbols: the search compares the
kind. A REF therefore never finds a symbol defined by DDF (`BUGS.md` N6; `ndlink` stops
there).

## 7. What depends on the session (LI 7)

Nothing but two segment numbers:

| What | Seen as | Where the real value comes from | In `ndlink` |
|---|---|---|---|
| the segment the linker's table lies in | the addresses in the bytes behind the list, `100000xxH` | The linker asks the monitor for a scratch segment (B01 20488: monitor call 422B) and keeps its number in the cell 27D6CH. Under nd500x: 2. | 0 (SINTRAN III) by default; `--table-segment N` |
| the segment the domain file is for the linker | every ELINK of the list, `182020xxH` | The linker has the open domain file as a segment; the address of the area is in the cell 2858CH. Under nd500x: segment 3, so `18000000H` + file offset. | 1 (SINTRAN III) by default; `--file-segment N` |

Both are the same in every real domain made under nd500x that was compared (section 9).

**Under SINTRAN III (booted on the nd100x emulator with its emulated ND-5000) they are 0 and 1** (measured 2026-10-12; `BUGS.md` N14). The real chain
- PLANC-500 G and ND Linker B01 - was run on SINTRAN III VSX/500 L with the ND-500/5000
monitor J04, booted from a copy of the pack `ND-PLANC.IMG` under the nd100x emulator with
its emulated ND-5000 (`OPEN-DOMAIN "X"`, `LOAD X`, `CLOSE`), for the probes TRAP2 (twice,
in two boots), GEN19 and BE18. The objects are the files the same compiler makes under
nd500x, byte for byte. The domain files, read off the pack page by page and compared whole
with those made under nd500x:

| | under nd500x | SINTRAN III on nd100x |
|---|---|---|
| every ELINK of the list | `182020xxH` (segment 3) | `082020xxH` (segment 1) |
| a link behind the list (GEN19 +33) | `10000032H` (segment 2) | `00000032H` (segment 0) |
| the LINKLOCK, bytes 0 to 3 of the file (not part of the area) | 0 | `06360000H`, `06350000H`, `08040000H`, `09C40000H` |

and nothing else. `ndlink --table-segment 0 --file-segment 1` writes those files but for
the LINKLOCK, which is another number for every link ("a random number", LM 8962); the
three domains are kept packed in `tests/ndlink/sintran` and the test `ndlink_oracle`
compares them. (BE18 took a module out of MON-CALL-LIB there, which the linker job of the
pack's work user loads in front of PLANC-LIB.) `ndlink` writes SINTRAN III's 0 and 1
unless told otherwise (owner, 2026-10-14, PLAN.md Q5); `--table-segment 2
--file-segment 3` writes the domain made under nd500x, and the tests that compare with
those domains set it.

A tool trap met here: `ndtool -x` (0.0.7) does not keep the holes of such a file - a
megabyte whose index entry is empty is left out, so the link information comes out at
`102000H` and the program segment at `202000H`. The files were read through their index
pages instead (the domain has 6 pages on the disk). The cause is in the library of the
`norskdata-ndfs` repository (`ndfs-c/src/filesystem.c`): the reader of a sub-indexed file
skipped an empty sub-index entry without moving the file position on by its 512 pages, and
`ndfs_get_file_blocks` stopped at the first empty entry. Fixed there on 2026-10-14 with a
test (`test_subindexed_empty_group_entry`); `tools/image/lane2-probes.sh` takes the files
off the pack with the ndtool named in `NDTOOL_READ`, so a fixed build can be used before the
installed one is replaced.

Not in the area, checked: the same link done twice gives the same file (S5, `cmp`); the date
and time the linker prints, the names of the files loaded, the user and the linker's version
appear nowhere in it; a library that is loaded and gives no module leaves no trace (S5 with
`SPECIAL-LOAD (SYSTEM)PLANC-LIB LIBRARY`: the same file).

One more thing could show in the bytes behind the list: what a domain opened EARLIER in the
same run of the linker left in the table segment. When a domain is opened the chains and
the free lists are cleared (B01 2043E) and the table starts at byte 4 again (B01 2047F);
whether the memory itself is cleared was not read and not measured. The oracle and `ndlink`
make one domain per run, so the memory is fresh.

## 8. The measurements (LI 8)

Hand-made NRF files, loaded by the real linker under nd500x in a private copy of the SINTRAN
root: `LINKER-B01`, `OPEN-DOMAIN "X"`, `LOAD X`, `CLOSE YES,NO`, `EXIT`. The bytes of each
file and of the area the real linker wrote are in `src/ndtools/ndlink/tests/linkinfo_real.inc`
(copied by a script), and `src/ndtools/ndlink/tests/test_linkinfo.c` has one case for each.

| Name | Groups (one thing varied) | Result |
|---|---|---|
| GEN04 | a real probe with no symbol | size 0, area all zero |
| M1 | `DEF AA` | one entry, 20 bytes, `02H`; size 18H |
| S2 | references before and after definitions; a data symbol; two names left undefined | section 5; undefined entries written with flags `01H` |
| S3 | `DEF AA, REF AA`; a reference and a definition with one value | no entry for a reference to a defined name; the later entry first |
| S4 | REF and DRF in program, data and free mode; RMV in both modes; a `1EH` name | the six flag values of section 3; RMV by kind; END takes local names out |
| S5 | two modules, the second defines what the first refers to | all four names defined in blocks of references: `12H`, `16H`; done twice: same file; with an unused library: same file |
| S6AB, S6BA | the same two files in both orders | same names in the same order; MAIN is `02H` when defined first and `12H` when referred to first |
| S7 | names of 8, 10, 11 and 33 letters, two with the same first ten, one data symbol only | every name whole; entry = 18 + SL bytes |
| TRAP2, BE01 | real probes with the PLANC library | sections 2 and 5 |
| T1311, T1404 | real probes closed with undefined references | undefined entries in the list; `ndlink` writes these domains since 2026-10-12, the whole file is the real one (`measurements.md` section 13, `BUGS.md` A11) |

## 9. How far the proof goes

`ndlink` fed the REAL compiler's object and the real libraries writes the real linker's file,
every byte and the same length:

- 204 probes with PLANC-LIB and 1 with MON-CALL-LIB in front, kept as packed real domains in
  `tests/ndlink/whole` (408 KB) and compared by the test `ndlink_oracle`;
- TRAP2 and LEX46 (kept whole, `tests/ndlink`);
- the chat client and the chat server (link information 209EH and 0A96H bytes), kept packed
  in `tests/ndlink/chat` and compared by the test `ndlink_chat`;
- all 386 oracle probes whose domain is as new as its object and has no undefined reference
  were compared once by hand on 2026-10-12 (384 with PLANC-LIB, T1603 and BE29 with the
  Monitor Call Package in front): 386 the same. Two more (EXP05, EXP07) have a domain older
  than their object and were left out; two (T1311, T1404) are closed with undefined
  references;
- the eight hand-made measurements of section 8 that `ndlink` can link (M1, S5, S5 with a
  library, S6AB, S6BA, S7) as whole files, the others (S2, S3, S4) as areas;
- the 43 links of `tests/ndlink/order` (2026-10-12): several modules in both load orders,
  domains closed with undefined names (three of them with the mark of section 3), domains
  without a main program, the corpus programs, and libraries written by hand (a module
  that ends with the file, a vector entry without a symbol, LRF);
- three domains made under SINTRAN III on nd100x, with the two segment numbers set (section 7).

With OUR compiler's objects the whole domain is the real file for every probe of
`tests/bytes/MATCH` and every link of `tests/bytes/DOMAINS` but the chat client, whose
domain is held to the exact places of its six written differences (test `domains_nd500`).

## 10. What the area is for

LM 834, 3546, 6376: the linker's own later sessions read it - APPEND-DOMAIN, LINK,
SPECIAL-DEFINE. SINTRAN III (on nd100x) places and runs a domain without it
(`link-information-on-real-sintran.md`); nd500x reads only the two header fields (it checks
them against the file length).

Tested once with the real linker under nd500x, on the domain `ndlink` wrote for TRAP2 and on
the real TRAP2.DOM: `APPEND-DOMAIN X,,`, `LIST-ENTRIES DEFINED,,ALL,,`, `LOAD ADD` (a
hand-made module with `REF MON1`, `REF #OUTBYT`, `DEF NEWSYM`), `LIST-ENTRIES ALL,,ALL,,`,
`CLOSE YES,NO`. The real linker printed the same text for both (nine defined entries with
the same values; after the load ten and none undefined), filled the two references from the
link information (`0800072EH`, `080006F5H` at 757H of the program segment), and the two
domain files it wrote are the same file.

(`APPEND-DOMAIN "X"` with the name in quotes and nothing after it makes B01 ask for the next
parameter and take the following lines for the answer; `APPEND-DOMAIN X,,` works.)

## 11. Not known, not done

- Where ND Linker B01 takes the LINKLOCK from under SINTRAN III (section 7; it is 0 under
  nd500x).
- How large the linker's table segment is; B01 stops with error 452H when it is full
  (B01 1F1B5), `ndlink` has no such stop.
- Entries of kinds `ndlink` never makes were read in the code only as far as needed to see
  that a plain load does not reach them: common blocks (CLAB, SIZ), routine vectors (GLOB;
  B01 08B32-08BA7 leaves an entry of a vector without index out at close), SAVE-ENTRIES, the
  chains 128 to 383 for the symbols of segments linked to.
- A domain made from OUR compiler's objects (nd500-as objects): done since 2026-10-12. The
  byte at 05B, the order of two entries with one value and the bytes behind the list need
  the definitions and references in the order the real compiler writes them, and the kind
  of every outside reference; the compiler now says both in the object and `ndlink` reads
  them (`aout-object-order.md`). What is left is in `BUGS.md` N18: objects that do not say
  it.

## 12. The same record in the older linker's `:LINK` file (checked 2026-10-12)

The NDInsight repository describes the `:LINK` file of the OLD domain format
(`SINTRAN/File-Formats/LINK-FILE-FORMAT.md` there): the loader table of the older linker NLL,
written as 32-byte cells. It is the same record as one entry here, in a fixed cell: link word,
name length, a byte of operation bits, language, a flag byte, value, size, name. Read from its
11 real sample files (`samples/` there), not taken from the text:

- The flag byte has the bit names of section 3: `10H` is DMPF (NLL sets it on every entry it
  dumps - the same mark the list routine of B01 leaves), `11H` an undefined entry, `1EH` a
  common block entry (DREF, DSYM, CLAB, DMPF) with the block size in the size field
  (`LOADSTACK` 8000H, `SSTACK` 68000H in `FORTRAN-500-K02`). That is the first real entry
  with CLAB and a size at hand for `BUGS.md` N3; B01's own flag byte for a common block is
  not measured.
- The byte at 05B is `10H` in every cell looked at: OPER "normal" (4) in the position of
  section 3, as for a B01 reference.
- Values are ascending along the file in 10 of 10 files that conform (the other file, from
  an L-series linker, holds string regions as well); here the order is by value alone, where
  B01 orders by chain first (section 4).
- The name sits at byte 16 of a cell there; here at 18 (22B). Different records, one family.
