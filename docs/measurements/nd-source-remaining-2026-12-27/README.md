# Every different word of ND's 45 NPL units, by cause (2026-12-27)

Follows `../nd-source-all-units-2026-12-26.md`. Question: rerun the 45 units with the current tree and put every word
that differs from L07 into one cause class.

## Answer

- **Rerun: 44,221 of 56,211 words equal, 11,990 different** (the last published run had 43,229/56,190; the tree has
  moved on since commit 667fa124f). Compiler: `src/npl` and `src/mac` of the working tree at commit 73c13683f, Release
  build in a new WSL build folder (deleted after).
- Every one of the 11,990 words is in one class (table below; the sum is checked by `table.py`).

| Class | Words | How sure |
|---|---|---|
| 1 after an npl error, or NPL text our npl left in the MAC text after one | 2,562 | measured (error records, own line or nearest cause) |
| 2 CAMAC option block (U43 CATEST/CARTTE) | 8 | measured in pilot 2 |
| 2 other library-mark block `*"MARK` is the nearest cause | 2,867 | **GUESS, NOT VALIDATED**: only that the different words start at the block or its pool; no block's L07 length was read |
| 3 build-file macros: `*CNVBYADR`, `*CNVWADR`, and the segment/common access family `*LDASG`, `*LDXSG`, `*LDACM`, `*STASG`, `*LDXCM`, ... | 2,926 | CNV: known class. `*LDASG LOGAD` read in U13: ours 1 word, the image 8 words at 034105 (`010007 051114 144037 143320 144037 050002 124002 000000`). The other names of the family: same form, not read one by one |
| 4 names in no L07 list (our mac leaves them undefined) | 1,043 | measured (classify.py's undefined names); IFILL 162 of them, a `*IFILL` line, maybe a macro too (GUESS) |
| 5 unit not placed (U03; U01 and U24 compare no word) | 336 | measured |
| 6 a declaration kind a rule could still decide from the image | 58 | one place read (below); the rest of the unexplained words not read |
| 7 compiler or assembler difference proved on the real NPL-1896D / MAC | 0 counted | see below |
| 8 unknown | 2,190 | the unexplained words minus class 6 |
| **All** | **11,990** | |

Class 1 by the cause group of the error record (`groups.py`): NPL text in the MAC text 1,172 (U06 after its errors,
U28, U29), quoted field or store 684, field after a period 271, other 154, quoted expression name in no list 138,
store width 115, rest 28. Class 3 by name: CNVBYADR 1,218, LDASG 852, CNVWADR 460, LDXSG 145, LDACM 108, STASG 58,
LDXCM 45. Full lists: `table.txt`.

## How it ran

1. `../nd-source-all-units-2026-12-26/all_units.py` on all 45 units, then `classify.py` (`classify.txt`), `errs.py`
   (`errs.json`) and `groups.py` (`groups.txt`) of the earlier folders, unchanged.
2. `account.py` (new, loads errs.py and through it all_units, place and kernel-match; copies none of them) puts each
   different word of the last round into a class, first match wins:
   - class 5 for U01, U24, U03;
   - the word's own MAC line: a refused NPL line (1), NPL words our mac reports undefined (1), a build-file macro (3),
     another undefined name (4);
   - a literal cell (the `)FILL` words) or a literal reference `(X` that differs only in the cell's place: the cause is
     any event between the `)FILL` before and the word's `)FILL`, in any label group (the cells of one `)FILL` follow
     all the code since the one before; the CNV macro's second word is `ADD I` through a cell, U39 line 289, so it adds a
     cell). The code after a longer pool takes the pool's cause;
   - otherwise the nearest cause event before the word in its label group whose different words start at it (the first
     different word within 8 words of the event's first word). An event stops after 8 equal words in a row.
   Events: npl error records, build-file macro lines, undefined-name lines, `*"MARK` lines.
   Words with no event are unexplained, grouped into places (`account.json` "places", largest first).
3. `places.py`: the 10 largest places, first word decoded on both sides (`places.txt`), then read by hand with
   `../nd-source-shifts-2026-12-26/shifts.py`.

Found on the way: `errs.word_lines` assembles each group at its label distance, but `all_units.py` compares a group
that `kernel-match.place_lone_groups` moved at its neighbour's distance. With errs.word_lines the different words of
U11 group 1 did not match the result's diff list in number; that the moved distance is the reason is GUESS, NOT
VALIDATED (U11's CHSEN group is one that place_lone_groups moves). `account.py` has its own `diff_lines` that uses
the distance the group was compared at, and then every group matched. `errs.json` here is made by the unchanged
errs.py, so its word counts may be off for such groups (not counted).

## Per unit

| Unit | File | Equal/compared | Different | 1 after npl error | 2 CAMAC | 2 option block (GUESS) | 3 build-file macro | 4 name in no list | 5 unit not placed | unexplained |
|---|---|---|---|---|---|---|---|---|---|---|
| U01 | 0.SIN-GEN | 0/0 | 0 |  |  |  |  |  |  |  |
| U02 | 5P-P2-MON60 | 168/169 | 1 |  |  |  |  |  |  | 1 |
| U03 | CC-P2-COMMON | 14/350 | 336 |  |  |  |  |  | 336 |  |
| U04 | CC-P2-N500 | 912/989 | 77 |  |  | 23 | 52 |  |  | 2 |
| U05 | DP-P2-VARIABLES | 198/212 | 14 |  |  |  |  |  |  | 14 |
| U06 | IP-P2-1 | 813/2327 | 1514 | 1176 |  | 114 |  | 158 |  | 66 |
| U07 | IP-P2-DISK-LOGG | 424/424 | 0 |  |  |  |  |  |  |  |
| U08 | IP-P2-DISK-START | 834/1071 | 237 | 17 |  | 180 |  |  |  | 40 |
| U09 | IP-P2-SCSI-DISK | 2832/2844 | 12 |  |  |  |  |  |  | 12 |
| U10 | IP-P2-SCSI-DRIV | 1395/1443 | 48 |  |  |  |  |  |  | 48 |
| U11 | IP-P2-SCSI-MAGTP | 911/911 | 0 |  |  |  |  |  |  |  |
| U12 | IP-P2-SCSI-OPDI | 637/637 | 0 |  |  |  |  |  |  |  |
| U13 | IP-P2-SEGADM | 916/2194 | 1278 | 9 |  | 63 | 1063 | 31 |  | 112 |
| U14 | MP-P2-1 | 1432/1676 | 244 | 60 |  | 74 |  | 79 |  | 31 |
| U15 | MP-P2-2 | 44/44 | 0 |  |  |  |  |  |  |  |
| U16 | MP-P2-DIMIR | 1643/1800 | 157 |  |  | 4 |  |  |  | 153 |
| U17 | MP-P2-DISK-START | 544/589 | 45 |  |  | 8 |  |  |  | 37 |
| U18 | MP-P2-HASP-ETC | 1209/1209 | 0 |  |  |  |  |  |  |  |
| U19 | MP-P2-HDLC-DRIV | 752/903 | 151 | 138 |  | 6 |  |  |  | 7 |
| U20 | MP-P2-N500 | 2915/5135 | 2220 |  |  | 774 | 845 | 94 |  | 507 |
| U21 | MP-P2-PERF-CODE | 3742/3746 | 4 |  |  |  |  |  |  | 4 |
| U22 | MP-P2-PERF-DATA | 932/932 | 0 |  |  |  |  |  |  |  |
| U23 | MP-P2-PERF-SAMP | 2168/2427 | 259 | 46 |  |  | 118 |  |  | 95 |
| U24 | MP-P2-PIOC-DRIV | 0/0 | 0 |  |  |  |  |  |  |  |
| U25 | MP-P2-TAD | 1595/1670 | 75 |  |  | 48 |  |  |  | 27 |
| U26 | MP-P2-TERM-DRIV | 1285/2128 | 843 |  |  | 576 |  | 214 |  | 53 |
| U27 | MP-P2-X21-DRIV | 1733/1759 | 26 |  |  | 13 |  |  |  | 13 |
| U28 | PH-P2-CONFG-TAB | 60/144 | 84 | 5 |  |  |  | 3 |  | 76 |
| U29 | PH-P2-MEMTOF | 487/493 | 6 | 5 |  |  |  |  |  | 1 |
| U30 | PH-P2-OPPSTART | 2685/4925 | 2240 | 904 |  | 394 |  | 355 |  | 587 |
| U31 | PH-P2-RESTART | 742/1214 | 472 | 25 |  | 299 |  |  |  | 148 |
| U32 | PH-P2-START-BASE | 375/419 | 44 |  |  |  |  | 1 |  | 43 |
| U33 | RP-P2-1 | 39/45 | 6 | 5 |  |  |  |  |  | 1 |
| U34 | RP-P2-ACCRT | 317/318 | 1 |  |  |  |  |  |  | 1 |
| U35 | RP-P2-CONFG | 24/111 | 87 |  |  | 87 |  |  |  |  |
| U36 | RP-P2-MON-ADP | 17/216 | 199 | 143 |  | 2 |  | 54 |  |  |
| U37 | RP-P2-MONCALLS | 2526/2589 | 63 | 19 |  | 35 |  |  |  | 9 |
| U38 | RP-P2-MSYSU | 144/210 | 66 | 10 |  | 37 |  | 16 |  | 3 |
| U39 | RP-P2-N500 | 1299/1986 | 687 |  |  | 73 | 502 |  |  | 112 |
| U40 | RP-P2-PIOC | 888/906 | 18 |  |  | 17 |  |  |  | 1 |
| U41 | RP-P2-SEGADM | 822/1103 | 281 |  |  | 40 | 185 | 38 |  | 18 |
| U42 | RP-P2-TAD | 2638/2638 | 0 |  |  |  |  |  |  |  |
| U43 | XC-P2-1 | 565/573 | 8 |  | 8 |  |  |  |  |  |
| U44 | XC-P2-2 | 433/605 | 172 |  |  |  | 146 |  |  | 26 |
| U45 | XC-P2-N500 | 112/127 | 15 |  |  |  | 15 |  |  |  |
| **All** | | **44221/56211** | **11990** | **2562** | **8** | **2867** | **2926** | **1043** | **336** | **2248** |

"unexplained" = classes 6 + 8 (and 7, none counted).

## The 10 largest places in classes 6-8

All in the 2,248 unexplained words. Read in `places.txt` and with shifts.py.

| # | Unit, group, address | Words | First word: ours / image | Read | Class |
|---|---|---|---|---|---|
| 1 | U20 g15 136264 (017-S3SMPIT) | 103 | `JPL I (SUNLO`: cell 1 word later in the image | the image pool has one cell more; no macro, error or undefined name in that pool's range | 8 |
| 2 | U30 g13 046125 (resident) | 100 | `)FILL` cell 170417 / 002000 | the pool contents differ from its first cell | 8 |
| 3 | U31 g4 035610 (resident) | 88 | `FLEND=*;0` 000000 / code 146101 | image has code where ours has the data word: code before it longer in the image | 8 |
| 4 | U30 g4 043156 (resident) | 79 | `STZ ,X I (TMMAP`: cell 26 nearer in the image | same form, our code to the `)FILL` 26 words longer; U30 has 44 npl errors elsewhere | 8 |
| 5 | U28 g0 036212 (resident) | 76 | data `1360` / `1362`, 2 off from the first word | the unit is `@MAC` text (a table) | 8 |
| 6 | U30 g7 044320 (resident) | 66 | `JPL I (ERRFA`: cell 1 nearer | pool 1 cell shorter in the image | 8 |
| 7 | U20 g6 000010 (011-S3ERRL) | 62 | `LDA ,B 5INIT` / 000000 | the group is compared in another segment, where the image word is 0: placement, GUESS, NOT VALIDATED | 8 |
| 8 | U30 g5 043620 (resident) | 58 | `ADD I (LPTBS` / `AAA 20` (172420) | LPTBS's L07 value is 000020; the prelude has `INTEGER LPTBS`; the image adds it as an 8-bit argument, so it is a SYMBOL. Rule not made (measure only): ours `ADD I` through a cell for a global INTEGER, image `AAA v` with v = the list value -> `SYMBOL NAME=v` (the reverse of rule 3 of the 2026-12-26 night section) | **6** |
| 9 | U30 g2 142004 (resident) | 52 | `BSET ZRO SSK` / 000000 | the image is 0 there: placement, GUESS, NOT VALIDATED | 8 |
| 10 | U20 g42 144300 (017-S3SMPIT) | 48 | `LDT I (5MFNC` / 144601 | not read further | 8 |

## Class 7

No word is counted as a compiler or assembler difference: none was proved for these places. Known from
`../nd-source-shifts-2026-12-26/README.md` (real FMAC-1408D, probes SH05/SH06): the real MAC gives one literal cell
per use for a name used before it is defined and defined before the `)FILL`; ours shares one cell. `literal_cells.py`
(new) counts those uses in a unit's MAC text: U20 1 extra cell (CALLI), U30 6 (EXVE), U16 3 (NWEL, INSW), no other of
U13, U31, U39. Whether these are the cells of any place above: GUESS, NOT VALIDATED (not read). No probe was run on
the real compilers in this round.

## Limits

- Class 2 "other mark block" and the propagation of classes 3 and 4 to the following words are attributions by
  position only. Whether a given `*"MARK` block or undefined name really changes the length was not read.
- The time cap ended the reading after the 10 places; every unexplained word except place 8 (2,190 words, 356 places) is class 8.

## Files

`account.py`, `places.py`, `table.py`, `literal_cells.py` (new); `result-L07.json` (the rerun), `classify.txt`,
`errs.json`, `groups.txt`, `account.json` (every word with its class and detail), `account.txt`, `table.txt`,
`places.txt`.

## Rerun on commit 4061f1337, and two classes read (2026-12-27)

**Rerun.** `all_units.py` on all 45 units with a Release build of the working tree at commit 4061f1337 (new WSL
build folder, deleted after; every npl call under `ulimit -v 2000000` and `timeout 60`; J units in the corpus as
before): **60,348 of 75,132 words equal, 14,784 different** - the same totals as the commit message. Then
`classify.py`, `errs.py`, `groups.py` (unchanged), `account.py`, `table.py`, `places.py`, and the two new scripts below.
Files of this run end in `-4061f` (`result-4061f.json`, `account-4061f.json`, `table-4061f.txt`, ...); the files
without the suffix are the old run's.

Changes to the scripts of this folder, because they no longer fitted the current `all_units.py`:
- `account.py` assembled with the version's marks file; `all_units.py` now assembles each unit with the marks its
  listing proves (`unit_marks_of`). `account.py` now uses `km.unit_marks` with the result's `marks_changed`, as
  `errs.py` does.
- `account.py` compiled with the result's `prelude`. `all_units.run_unit` applies the last round's new declarations
  to it after that round's compare when it stops at its round cap, so for L07 U30 the text compiled was not the text
  compared (57 label groups against 55: the assert stopped the run). U30 is the only unit with that: its CINDA is
  `INTEGER POINTER` and `INTEGER` in turn in every one of its 6 rounds. `compared_prelude` puts such a name back to
  the declaration the round before gave it. `errs.py` (not in this folder, not changed) still compiles U30 with
  the later prelude, so U30's error records may differ from the compared text: not counted.
- the detail of a mark event now carries its NPL line (`*"8DBUG line 937`), so the blocks of one mark can be told apart.

| Class | Old run (73c13683f): words | This run (4061f1337): words |
|---|---|---|
| 1 after an npl error | 2,562 | 835 |
| 2 CAMAC block (U43, U37) | 8 | 14 |
| 2 other library-mark block (position only) | 2,867 | 4,792 |
| 3 build-file macros | 2,926 | 3,329 |
| 4 names in no list | 1,043 | 1,320 |
| 5 unit not placed (U01, U03, U24 by name in account.py) | 336 | 1,302 |
| unexplained (classes 6-8) | 2,248 | 3,192 |
| **All different / compared** | **11,990 / 56,211** | **14,784 / 75,132** |

The compared words grew by 18,921 (the @LIB names and marks the listing proves now compile more text), so every
class but 1 grew. U24 now compares 786 words (43 equal); account.py still puts all of U24, U03 and U01 in
class 5 (U24 743 words; whether U24 is placed now: not read). Per unit: `table-4061f.txt`. Class 3 by name: CNVBYADR 1,380, LDASG 1,016, CNVWADR 460, LDXSG
205, LDACM 108, STASG 75, LDXCM 45, the one-word ones 32. The largest unexplained places: `places-4061f.txt`.

### Class 2 "option block": disproved for the 3 largest blocks

`blocks.py` (new): for a block, its L07 length is read in ND's listing (from the `*"EXPR` line to the next `*"` line,
the address difference: the reading `listing_mark_names` does); ours from our MAC text (`"EXPR` there) assembled again
as `account.py` does; our words are placed at the distance their result group was compared at and checked against
the image 16 words before the block and 16 words after it (`blocks-4061f.txt`, 6 largest).

| Block (words put in class 2) | L07 length | Our length | Before the block | Read |
|---|---|---|---|---|
| U06 line 937 `*"8DBUG` (475) | 0 | 0 | 16 of 16 equal | **not the block**: no word in either; the different words start after it (6 of 16 equal) |
| U06 line 306 `*"8MT1+8MT2+8MT3+8MT4 8DTMT` (423) | 469 | 469 | 0 of 16 equal | **not the block**: same length; ours already 3 words later before it (listing 044440, ours placed 044443) |
| U20 line 2869 `*"8N500 8MTRA` (295) | 691 | 683 | 0 of 16 equal | the block is 8 words longer in L07, but **not the start**: our code is already 2 words off before it (P-relative words 015140 against 015142); inside the block same form, 37 of 683 equal |
| U31 line 749 `*"8BEX1` (255) | 32 | 32 | 0 of 16 | not the block: same length; at the listing's address 033675 the image has our block (27 of 32 equal, first run of blocks.py), our group is placed at 033557 (placement) |
| U06 line 193 `*"8MT1+8MT2+8MT3+8MT4` (195) | 187 | 187 | 10 of 16 | not the block: same length, ours 1 word earlier than the image inside it |

So the class is attribution by position only, and for the blocks read it is wrong: a mark block on or off is not
what moves these words. The class stays in the table under its old name until its words are put elsewhere; what
moves them: not read (U20 line 2869's 8 words inside the block: not read either). U20 line 429 `*"8N500`: our
block found, the L07 line not matched (the occurrence count of `8N500` lines differs): not read.

### Class 3 build-file macros: per macro, from the L07 words

`macros.py` (new): every macro line in ND's listings (`*NAME ARG`, and `*LABEL, NAME` for CNV), its length from the
listing's next address, its words read in the image of the result group at its L07 address (the listing's address
plus the distance of the nearest label before it with an L07 value: the listings are not always at L07's addresses,
MP-P2-N500 NNC05 is 133066 in L07, 132666 in the listing). Each word position: the same at every use read, or
explained by ARG. Words = words `account.py` put under that name (the use itself and the words after it).

| Macro | Uses (units) | Words | Uses read | Length | Expansion read (P = the word's own address) | Same at every use read |
|---|---|---|---|---|---|---|
| CNVBYADR | 35 (U02 U04 U20 U23 U39 U44 U45) | 1,380 | 33 | 3 | `SAD 5` 154605; `ADD I (052047` (a literal cell holding 052047, no L07 name has that value); `SAD ZIN -6` 156772 | yes |
| LDASG ARG | 57 (U13 U41) | 1,016 | 32 | 8 | `STT *7` 010007; `LDT I (004320` (cell value = SEGTB / GLOBP); `SWAP SB DX` 144037; `LDATX` 143300 + 8 x ARG; `SWAP SB DX` 144037; `LDT *2` 050002; `JMP *2` 124002; 0 | yes, ARG's L07 value in bits 3-5 of word 3 |
| CNVWADR | 13 (U04 U20 U39 U45) | 460 | 10 | 3 | `SAD 6` 154606; `SUB I (052047`; `SAD ZIN -5` 156773 | yes |
| LDXSG ARG | 16 (U13 U41) | 205 | 6 | 7 | `STT *6` 010006; `LDT I (004320`; `RADD CLD SB DX` 146137; `LDXTX` 143371; `LDT *2`; `JMP *2`; 0 | yes, but all 6 read uses have ARG BPAGL (value 7: 143371 = LDXTX 7, GUESS, NOT VALIDATED as the operand for another ARG) |
| LDACM ARG | 16 (U13 U41) | 108 | 5 | 6 | `STT *5` 010005; `LDT I (004322` (cell = CORMB); `LDATX` 143300 + 8 x ARG; `LDT *2`; `JMP *2`; 0 | yes |
| STASG ARG | 10 (U13 U41) | 75 | 7 | 8 | as LDASG with `STATX` 143304 + 8 x ARG as word 3 | yes |
| LDXCM ARG | 7 (U13) | 45 | 2 | 6 | `STT *5`; `LDT I (004322`; `LDXTX` 143301; `LDT *2`; `JMP *2`; 0 | yes, both uses ARG PAGLI (value 0) |
| ILDAS ARG | 9 (U13) | 19 | 2 | 1 | `LASB` 140750 | the 2 read are ARG FLAG; other ARGs not read |
| ILDAC ARG | 8 (U13) | 6 | 6 | 1 | `LACB` 140702 + 8 x ARG | yes |
| ILDXC ARG | 5 (U13) | 4 | 4 | 1 | `LXCB` 140705 | yes, ARG PAGLI only |
| ILDXS ARG | 4 (U13) | 3 | 3 | 1 | `LXSB` 140774 | yes, ARG BPAGL only |
| STACM, STZCM | 3, 1 (U13 U41) | 4, 4 | 0 | 6 | not read (no group or 000000 at the address) | - |

The uses not read: no label with an L07 value before the line, no result group at the address, or only 000000 in
that group's image (the group is compared in an image that does not hold the code). Every use read of a macro has
the same words, apart from the ARG field and the place of its literal cell, so the expansions of CNVBYADR,
CNVWADR, LDASG, LDACM, STASG and ILDAC are fully readable from L07; LDXSG, LDXCM, ILDAS, ILDXC, ILDXS only for the
ARGs seen. Not done (measure only): writing them as macros for our mac.

**Files of this section:** `blocks.py`, `macros.py` (new); `account.py` changed as above; `result-4061f.json`,
`classify-4061f.txt`, `errs-4061f.json`, `groups-4061f.txt`, `account-4061f.json`, `account-4061f.txt`,
`table-4061f.txt`, `places-4061f.txt`, `blocks-4061f.txt`, `macros-4061f.txt`.
