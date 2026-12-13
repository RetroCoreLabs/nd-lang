# Real BRF files, decoded group by group

Measured 2026-10-12. The files: the objects PLANC-100 F wrote for the probes in
`tests/oracle100` (kept in `tests/nd100-golden/NAME.BRF`) and the runtime library
`(SYSTEM)PLANC-1BANK-F00:BRF` of the oracle's pack. Every decode below was printed by
`brfdump` (`src/ndtools/brf/main_brfdump.c`), which reads a file to its last byte and prints every
group; the format rules are those of "ND Relocating Loader", ND-60.066.04, chapter 2
(`RL nnnn` = a line of that manual). Where a real file and the manual differ, it says so.

Columns of a decode: byte offset in the file (hex), load address of the unit before the
group (octal, from 0 at BEG), control number (octal), its name, then the symbol or the words
(octal).

## 1. The whole object of HELLO (134 bytes)

Source: `tests/oracle100/HELLO.PLNC`. Nothing is left out.

```
000000      0  17 BEG
000001      0  32 LONG
000002      0  11 AFL   000455
000005    455  24 LNF   6: 044105 046114 047454 020127 047522 046104
000014    463  11 AFL   000010
000017    473  14 MAIN  MAIN
00001E    473  24 LNF   3: 171400 135024 000000
000027    476   2 LR    000001
00002A    477  24 LNF   21: 000455 000000 000000 170401 054602 006006 170402 144151
                            050012 032007 170413 144151 050007 032012 135006 135006 135006
00004F    520  20 REF   5INIT
000056    521   2 LR    000000
000059    522   2 LR    000456
00005C    523  20 REF   5UTBY
000063    524  20 REF   5ERET
00006A    525  20 REF   5QUIT
000071    526   6 AFR   000527 000522
000076    526  24 LNF   2: 040461 031000
00007D    530   6 AFR   000000 000476
000082    530  21 END   134775 checksum ok
000085    530  23 EOF
```

What each group is:

| group | bytes | meaning |
|---|---|---|
| `BEG` | `0F` | a unit begins |
| `LONG` | `1A` | the symbols of this unit are 6 bytes (RL 1141: "LONGF") |
| `AFL 455` | `09 01 2D` | the load address moves 301 words on: `stack(0:300)` |
| `LNF 6` | `14 00 06` + 6 words | the text `HELLO, WORLD`, two characters to a word |
| `AFL 10` | `09 00 08` | eight more words (section 6) |
| `MAIN MAIN` | `0C 00 00 00 34 12 4E` | the start address of the program is here; the name is `MAIN` |
| `LNF 3` | | `SAX 0`, `JPL I *24`, a zero word |
| `LR 1` | `02 00 01` | a word that holds an address inside the unit: the stack array |
| `LNF 21` | | 17 words: the rest of the code |
| `REF 5INIT` | `10 00 00 35 24 E2 54` | this word is the address of the library routine `5INIT` |
| `LR 0`, `LR 456` | | two address words (the format text, `msg`) |
| `REF 5UTBY`, `5ERET`, `5QUIT` | | three more library addresses |
| `AFR 527,522` | `06 01 57 01 52` | add 527 to the word loaded at 522 - the `LR 0` above |
| `LNF 2` | | the text `A12` and a zero byte |
| `AFR 0,476` | | add 0 to the zero word after `JPL I` (the number of frame words) |
| `END` | `11 B9 FD` | end of the unit, and the checksum |
| `EOF` | `13` | end of the file |

A word is two bytes, the high byte first (RL 1079; `01 2D` = 455 octal).

The other probes hold the same kinds of group and one more, `LF` (one word loaded as it
is), which the compiler uses for a single word between two address words:

| object | bytes | groups |
|---|---|---|
| HELLO | 134 | LR 3, AFR 2, AFL 2, MAIN 1, BEG 1, REF 4, END 1, EOF 1, LNF 4, LONG 1 |
| N100A | 961 | LF 25, LR 26, AFR 20, AFL 2, MAIN 1, BEG 1, REF 9, END 1, EOF 1, LNF 6, LONG 1 |
| N100B | 1000 | LF 22, LR 23, AFR 18, AFL 2, MAIN 1, BEG 1, REF 8, END 1, EOF 1, LNF 14, LONG 1 |
| N100C | 376 | LF 6, LR 9, AFR 7, AFL 2, MAIN 1, BEG 1, REF 4, END 1, EOF 1, LNF 3, LONG 1 |
| N100D | 2657 | LF 72, LR 68, AFR 60, AFL 2, MAIN 1, BEG 1, REF 14, END 1, EOF 1, LNF 36, LONG 1 |
| BE02 (routines) | 689 | LF 8, LR 18, AFR 13, AFL 2, MAIN 1, BEG 1, REF 17, END 1, EOF 1, LNF 8, LONG 1 |

So a one-bank PLANC-100 F unit that is not a library is made of eleven kinds of group:
BEG, LONGF, LF, LR, LNF, AFL, AFR, REF, MAIN, END, EOF - and ENTR for an exported name (seen
in the library, not yet in a probe of ours).

## 2. Symbols

A symbol is 1 to 7 characters in six bits each, at the right end of 6 bytes (4 bytes without
LONGF, which hold 5 characters), with zero bits in front (RL 1079). The code of a character
is its ASCII value cut to six bits:

| name | bytes | six-bit groups |
|---|---|---|
| `MAIN` | `00 00 00 34 12 4E` | 15 01 11 16 (octal): M A I N |
| `5INIT` | `00 00 35 24 E2 54` | 65 11 16 11 24: 5 I N I T |
| `5QUIT`, 4 bytes | `35 45 52 54` | two spare bits, then 65 21 25 11 24 |

A letter is its place in the alphabet (A = 1), a digit keeps its ASCII value (5 = 65 octal).
The unit test `six-bit names equal the real bytes` checks these three.

## 3. The checksum

RL 1307: everything from the BEG byte to the END byte is added, a control byte as 8 bits, a
word as 16, a symbol as two or three words; the sum is "complemented".

Measured: in all 117 units of the library and in every probe object, the sum plus the
checksum word is **0** in sixteen bits (`brfdump` prints `checksum ok` for it; for HELLO the
sum is 043003 octal and the checksum 134775). So the complement is the two's complement.
The format digest in the NDInsight repository says the two add up to 177777; the files say 0.
Counted again 2026-10-12 with the digest's own definition of the sum (from the BEG byte to the
END byte, S-groups as words): 1313 of 1313 units add up to 0 - the 381 objects of
`tests/nd100-golden` and 932 units in 23 BRF files of that repository (the two ENCOS files
with 174 units each, the TCP/IP and XMSG libraries, the COSMOS libraries); none adds up to
177777. See `docs/ndlink/measurements.md` section 17.3, doc bug 1.

Run on the real tool 2026-10-12 (section 17.3 of `docs/ndlink/measurements.md`, `tools/oracle/docfacts`): BRF-LINKER
C01 loads `HELLO.BRF` with the checksum `134775` and prints no message; with the one's
complement `134774` it prints `Brl message: Chechsum error  MAIN.......473` (the spelling is its
own), and so it does for `134777`. The two's complement is what the real loader checks.

## 4. The library PLANC-1BANK-F00 (26349 bytes)

117 units, all read to the last byte, 117 checksums right. Groups: LF 395, LR 169, LC 1,
AFR 186, AFL 6, LIBR 131, ENTR 133, BEG 117, REF 338, END 117, EOF 1, LNF 229, LONGF 110,
and one group with control number 30 octal, which the manual calls "not used":

```
000002      0  30 STAMP 10: 050114 040516 041455 030502 040516 045455 043060 030040
```

It has the shape of LNF (a count, then that many words) and holds the text
`PLANC-1BANK-F00 `. 1651 zero bytes stand between units (FEED, "neglect").

One unit of it, `5QUIT`, written without LONGF (4-byte symbols):

```
006608      0  17 BEG
006609      0  15 LIBR  5QUIT          loaded only if 5QUIT is wanted
00660E      0  20 REF   1BANK
006613      1  16 ENTR  5QUIT          the entry is the word after the REF
006618      1   1 LF    176600
...
006636     13   6 AFR   000014 000006
00663B     13   1 LF    153000
00663E     14   2 LR    000014
006641     15   6 AFR   000015 000010
006646     15  21 END   007060 checksum ok
```

## 5. A relative address counts the first word of the unit as 1

The manual says `LR`: `W1 + (PB) -> ((CLC))`, and `BEG`: `(CLC) -> (PB)` (RL 1332, 1345).
Read plainly, the first word of a unit would be `LR 0`.

Measured on the program file the real BRF-LINKER made from HELLO
(`tests/nd100-golden/HELLO.PROG`; the image starts at byte 200H of the file, the program is
loaded from address 0, the library unit `5UTBY` from 530):

| group in the object | where it was loaded | what the word holds |
|---|---|---|
| `LR 1` (the stack, the first word of the unit) | 476 | 0 |
| `LR 456` (`msg`, 455 words into the unit) | 522 | 455 |
| `LR 0` with `AFR 527,522` (the text `A12`, 526 words in) | 521 | 526 |
| in `5UTBY`, loaded at 530: `AFR 27,3` (the third word of that unit) | 532 | 27 |

So for a unit whose first word is at address `L`, the loader makes `L + W1 - 1` of `LR W1`
and finds the word of `AFR W1,W2` at `L + W2 - 1`: both count the first word as 1. The
loader's own listing does the same (`LIST-BRF-CODE` prints the first word at address 1, and
its entry map gives `MAIN.......473` where the listing has 474).

Checked again 2026-10-12 over every golden program (373 `:PROG` files made by the real
BRF-LINKER from our probes' real objects, relinked by a script that puts the units where a
loader would): in 370 programs every `LR` word it could check is `L + W1 - 1` (6133 words in
all) and none is `L + W1`; in one program (CHATSV, 28 words) the script's guess of the load
order was wrong, so those do not count. All units concerned have LONGF (6-byte symbols): no
unit without LONGF is loaded in any of these programs.

Run on the real tool 2026-10-12 (section 17.3 of `docs/ndlink/measurements.md`): BRF-LINKER C01 loaded
hand-made units (`tools/oracle/docfacts/brfmake.py`) and the program file shows the same rule
for a unit WITH and a unit WITHOUT the LONGF group, alone (L = 0: `LR 1` gives 0, `LR 0` gives
177777) and behind another unit (L = 8: `LR 1` gives 8, `LR 0` gives 7). Also from 1: `AFR W1,W2`
(patches the word at `L + W2 - 1`), `ARF W1,W2` (adds `W1 + L - 1`) and `SRL W1` (sets the load
address to `L + W1 - 1`). The loader does not look at who made the unit, so a unit written by the
MAC assembler is placed the same way; a MAC-made object itself was not looked at.

Not known: whether the old NRL loader does the same (NRL is not on the pack). Nothing here
depends on it. The NDInsight
digests (`BRF-FILE-FORMAT.md`, `BRF-GHIDRA-LOADER-HANDOFF.md`) say `LR` stores `W1 + PB` with
`PB` = the load address at BEG: for these units that is one too high.

## 6. Not known

- What the eight zero words in front of every main program (`AFL 10`) are for.
- The two zero words after the stack length in the words behind `JPL I 5INIT`.
- What the loader does with the group 30.
- The groups no file here holds: the fix-ups 4, 5, 7, SFL, SRL, the COMMON groups, the
  two-bank groups, DIC. `src/ndtools/brf` knows how long they are (from the manual) and nothing more.
