# ndlink: the ND-100 `:PROG` file, decoded from the real BRF-LINKER's bytes (2026-12-24)

What the real BRF-LINKER C01 writes when it loads a PLANC-100 F object and the real library
`(SYSTEM)PLANC-1BANK-F00:BRF`, and the rules `ndlink --prog` (`src/ndtools/ndlink/prog.c`) follows.
Cited from code as "PM n".

## 1. Where the real files come from

The `:PROG` files are `tests/nd100-golden/NAME.PROG`: written by the real BRF-LINKER-C01 under nd100x, one per probe
of `tests/oracle100` (and the tutorial copies there), by `tools/oracle/planc100-oracle.sh`. That script runs
`BRF-LINKER-C01`, `PROGRAM-FILE "NAME"`, `LOAD` of each module, `LIBRARY-MODE ON`, `LOAD` of each extra library, then
`LOAD PLANC-1BANK-F00`, `EXIT`. Beside each is the real compiler's object `NAME.BRF`. The folder holds 1470 `.PROG`
files, one per program, and 2034 `.BRF` files (the rest are modules and probes with no `:PROG`).

The library is not in this repository. It was copied with `ndtool -x` from the nd100x pack `BIGDISK0-K-100.IMG`:
`(SYSTEM)PLANC-1BANK-F00:BRF`, 26349 bytes, md5 `c4ac723104dd31395c78312c51f819ca`. `MON-CALL-1B-A00:BRF` (6120
bytes) was copied the same way for the programs that need it.

## 2. The file

`HELLO.PROG`, the first 16 bytes: `013B 013B 0000 0441 FFFF 0000 0000 0000`.

| Byte | Word | HELLO | Meaning (checked in every file below) |
|---|---|---|---|
| 00H | 0 | 000473 | start address = the address of the MAIN group (`MAIN` at 473 in the object's dump) |
| 02H | 1 | 000473 | restart = the start address, in all 1456 files linked in section 5 |
| 04H | 2 | 0 | first address: 0 |
| 06H | 3 | 002101 | last address: one less than the highest address anything was loaded at |
| 08H | 4 | 177777 | no bank 2; word 5 is then 0 |
| 0CH, 0EH | 6, 7 | 0 | 0 in every one-bank file (fact 1 of `docs/ndlink/measurements.md` 17.2) |
| 10H-1FFH | | 0 | zero |
| 200H | | | word 0 of the program, then every word up to the last address |

The length is `512 + 2 * (last + 1)` rounded up to 2048 (fact 2). Behind the last word, up to that length, the real
file holds the words the previous link of the same session left there (section 6, BUGS.md F7d).

## 3. How the words are made

One location counter from 0 for the whole program; the objects in the order given, then each library. A unit's base
PB is the counter at its BEG. Per group (RL 1330-1410, with the base rule of `brf.h`):

| Group | Effect |
|---|---|
| LF, LNF | the words as they are |
| LR W1 | PB + W1 - 1 |
| AFL W1 | W1 zero words |
| SRL W1 | the counter becomes PB + W1 - 1 |
| AFR W1,W2 | W1 is added to the word at PB + W2 - 1 |
| ENTR, MAIN | the symbol gets the counter; MAIN also gives the start address |
| REF | one word: the address of the symbol, filled in when the symbol is defined later |

Evidence: with these rules alone every word up to the last address of every file in section 5 is equal.

## 4. Which library units are loaded

The library is read once, front to back. A unit is loaded when one of the LIBR groups behind its BEG names a symbol
that is referred to and not yet defined at that moment; otherwise it is skipped. Unit 1 of PLANC-1BANK-F00 (only
the STAMP text `PLANC-1BANK-F00 `) has no LIBR and is never loaded.

Evidence: the entry map BRF-LINKER printed for BE01 (`docs/be-nd100/oracle-findings.md`: `MAIN 625, 5UTI4 1476,
5SPASI 2642, 5ERROR 2756, 5GETNO 3037, ..., 1BANK 3463, 5PGTB 3512, 5INIT 3532, 5ENTR 3742, ..., 5QUIT 4122,
* 4136`) is the library's own order of those units, and `* 4136` is header word 3 + 1. ndlink's BE01 is equal in
every byte up to the last word. Whether BRF-LINKER would go through the library a second time was not measured:
for this library both give the same programs (BUGS.md F7).

## 5. Results

Each `tests/nd100-golden/NAME.BRF` linked with PLANC-1BANK-F00 (and MON-CALL-1B-A00 or the other modules where the
real link had them), compared with `NAME.PROG`:

| What | Programs | Header and every program word equal | Every byte of the file equal |
|---|---|---|---|
| one module, PLANC-1BANK-F00 alone | 1441 | 1441 | 232 (1209 differ only behind the last word: section 6) |
| with MON-CALL-1B-A00 (FO1, FO3, FO4, CA2, DK2, MC1, MC2, EZ5) | 8 | 8 | not counted |
| several modules (MA1, MB1, MD1, PKQ8, MX1, MR1, EC6) | 7 | 7 | not counted |
| two-bank (TB1, TB3 to TB6) | 5 | refused at DMO (F7a) | |
| chat programs (XMP, screen libraries not copied) | 9 | not tried | |

The tutorial set of `ndlink_prog_tutorial` (HELLO, T0302, T1202 to T1213, T1401 to T1407): 15 of 15 equal up to the
last word with zero behind it; 14 are equal in every byte,
HELLO's golden has 445 bytes of an earlier program behind its last word (section 6).

## 6. The bytes behind the last word come from the previous link of the session

Run 2026-12-24 on the real BRF-LINKER C01, SINTRAN lane of `tools/oracle/planc100-oracle.sh` (`ORACLE_SHELL=0
ORACLE_NO_RUN=1 ORACLE_NO_LISTS=1`, one boot, one batch): `HELLO.BRF` copied as `A1.BRF`, `A2.BRF` and `A3.BRF`, and
`N100A.BRF`, linked in the order A1, A2, N100A, A3.

| File | Compared with | Bytes that differ |
|---|---|---|
| A1.PROG | A2.PROG | 0 |
| A1.PROG, A2.PROG | their own bytes behind the last word (byte 2692 on) | all 0 |
| A3.PROG | A1.PROG up to the last word | 0 |
| A3.PROG behind the last word (1364 non-zero bytes) | N100A.PROG at the same offsets | 0 |
| A1.PROG | tests/nd100-golden/HELLO.PROG | 445, all behind the last word |

So the linker writes the page it holds in memory, and behind this program's words that memory still has the previous
program of the session; in this session the first link had zero there. The tail is not random: the 445 non-zero tail
bytes of the golden HELLO.PROG are found, at the same offsets, in 12 other goldens made on other days (DB5, DT02,
MN1, PKM3, PKR2, PKR3, RF0A, RM03, RM08, RN02, RN03, RP04). They are not in the library or in HELLO's own words (0 of
85 non-zero 16-byte pieces found there; 1 of 85 in BRF-LINKER-C01:PROG). Which earlier program left them was not
looked for. The "1309 and 810 bytes" of `docs/be-nd100/design.md` section 6 (the same object loaded twice in one
session under two names) fit this too: the second link has the first one's leftovers.

ndlink makes one program per run, the first link of a session: zero behind the last word, which equals A1 and A2 in
every byte.
