# U02, U33, U36 after the @LIB names rule: every npl record and the first different words (2026-12-27)

Follows `../nd-source-all-units-2026-12-26.md`, section "The @LIB names ND's build took". That run left three
units open: U02 records 1 -> 2, U33 3 -> 8, U36 17 equal words of 436 compared. Here every npl error record of the
three units and the first different words of each group are read against the L07 carve.

**How it was run.** One Release build of the working tree (a fresh build folder under `/tmp`, deleted after).
`all_units.py --only U02 --only U33 --only U36` with the J units in the corpus, as in that section; every npl call
under `ulimit -v 2000000` and `timeout 60` (a two-line wrapper around npl). Result: **U02 3971/4447, U33 1413/1869,
U36 17/436**, the same as that section. The records: `../nd-source-errors-2026-12-26/errs.py` on that result.
Image words were read with `kernel-match.load_images`. No tracked file was changed. The two "probe" runs below use a
scratch wrapper around `all_units.main` (deleted after); they are measurements of a cause, not changes.

## The result in one table

| Unit | Records | Cause | Class | Proved by |
|---|---|---|---|---|
| U02 | 2 (DBUST, D5FXB) | 1. The MAC library-mark lines `"8N500 8F5UD -8MTRA` turn our assembly off, while the real build assembled that text. 2. The image rules read too few image words at a refused statement. | 1: build-file macro (the set of library marks). 2: wrong declaration kind, the image rules could decide it | probe: 8MTRA not set + 12 words read: **0 records, 4505/4921**, DBUST and D5FXB declared from the image |
| U33 | 8 | The listing file itself is damaged in the @LIB JZK text, which is compiled now: lines are missing, and a block of 19 lines is repeated from elsewhere with two lines run together. One more prelude case (9CLO0) and a short literal pool are separate. | damaged source text (none of the five classes); 9CLO0: wrong declaration kind; pool: unknown | the listing's own addresses (they jump), the image words |
| U36 | 5 | PASST, BPIUS, BC1SE are fields of the record at BFIELD (144200). The prelude gives them their list value as a DISP, which is out of range. The base-field rule would decide them, but it never sees the use word. | wrong declaration kind (rule: `base_decls`) | probe: 12 words read: PASST becomes `DISP 177637`, records 5 -> 3, 17 -> 62 equal |

## U02 (5P-P2-MON60, image 046-S3S5PIT)

**Records.** `INZ50+34 ERROR, ILL. OPERATION -DBUST-` at line 941 `A=:5FBUM60=:D; A:=0; AD SH 12=:DBUSTART`, and
`INZ50+44 ... -D5FXB-` at line 949 `A:=0; AD SH 12=:D5FXBNK`. The prelude has `INTEGER DBUST` and `INTEGER D5FXB`.
Storing AD (two words) into an INTEGER is refused.

**The first different words.** Group INZ50: 0 equal of 77. Our first word at 027004 is `LDA I (MX5PR` (045026).
That is the code of listing line 027117 (`MX5PROCS*"MFANT*MFSIZE+MFNCP"`). The image has our run
`146101 156766 142001` at 027121, the listing address. Everything from `INZ500:` (027004) to line 027117 has no
words in our listing (listing-g rows 659-1084 all stay at one address).

**Cause 1, the library marks.** The listing has `*"8N500 8F5UD -8MTRA` at 026250 and 026304 (in IN5FUDMA) and
`*"8N500 8F5UD` at 027117. Our mac reads `"EXPR` as "assemble from here only if EXPR is true", where `-NAME` means
NOT NAME (`src/mac/src/mac_stmt.c` `eval_mark`). The L07 marks file `LIBRARY-MARKS.SYMB.TXT` has `175777/^8MTRA`
(line 549), so all marks are set and `-8MTRA` is false. Our assembly is off from 026250 up to the `"8N500 8F5UD` at
027117. That takes in IN5FUDMA, RLMBPAGES, RELMBPAGES, CHMEMDEF and the start of INZ500.

The real build assembled that text. The listing addresses go on (026250 -> 026304, 027004 -> 027117), and the image
has the words: 026250 = `146145 004376` (`A:=L=:5FUDLREG`, COPY SL DA, STA), 027004 = `146145` (`A:=L=:"INZ5LREG"`).
So when U02 was assembled, `8N500 8F5UD -8MTRA` was true, which means 8MTRA was not a mark then. Why the marks file
lists it anyway: GUESS, NOT VALIDATED. In 0.SIN-GEN.NPL, `175777/8MTRA` (line 66) and `175777/8F5UD` (line 67)
stand together inside `"8N500 8STRD 8SIBA+8SIBX+8SIBM+8SIBN`. Yet 8F5UD must be true here, because the 027117
text was assembled too. The same `-8MTRA` lines are also in DP-P2-VARIABLES, MP-P2-N500 and RP-P2-N500. Not looked at.

A rule that can decide it from the listing, the same kind as `listing_lib_names` for @LIB: a `*"EXPR` line after which
the listing address goes on shows EXPR was true in the build. Not written.

**Cause 2, the image words at the refused statement.** The image words prove the declarations:

| Name | Image word | Read as | Declaration |
|---|---|---|---|
| DBUST | 027116 `020771` | STD -7,B (list value 177771 = -7) | `DISP 177771; DOUBLE DBUST; PSID` |
| D5FXB | 027140 `021036` | STD I (literal at 027176 = `111071`, the list value) | `DOUBLE D5FXB` |

`refused_decls` gets the image words from `errs.words_at_error`, which reads 3 words from where the statement
starts (default `n=3`). The STD is the 5th word of each statement, so the rule does not see it.

**Probes** (scratch wrapper; "no 8MTRA" = the marks file without its `^8MTRA` line; "12 words" =
`words_at_error(..., n=12)`):

| Run | Records | Equal/compared | New image declarations |
|---|---|---|---|
| as measured | 2 | 3971/4447 | |
| no 8MTRA | 1 (DBUST) | 4375/4920 | D5FXB `DOUBLE D5FXB`, 5NPAG `DISP 177762`, 5FUDM `INTEGER 5FUDM` |
| no 8MTRA + 12 words | **0** | **4505/4921** | also DBUST `DISP 177771; DOUBLE DBUST; PSID` |

With 12 words alone (8MTRA still set) U02 stays at 2 records and 3971/4447: the INZ500 words are not written, so
there is nothing to read. Whether 12 words is the right width for every unit was not measured. The window should be
the statement's own words, not a fixed number.

## U33 (RP-P2-1, image 016-S3SRPIT)

The new records come from the @LIB JZK text (line 302 on, 073131-076223), which is compiled now. The listing file
is damaged there. Its own addresses show it:

- Line 401 `073403` (empty), then line 402 `07340LSE 34 FI A=:DAMONTH(1)` with no proper address, then line 403
  `073710`: 305 octal words of listing are missing, and line 402 is a broken line.
- Line 761 `075111 ZPREG-1=:ZPREG; GCHECK IF PROGRAM USING ND-500`, then line 762 jumps back to `072514`. Lines
  762-780 repeat 072514-072620, which also stand in their right place at lines ~206-225. Line 780
  `072620 X:=CCBPTERM; CALL FAR USSLOO RETSTUPR` is two lines run together. At line 225 the real 072620 line is
  `CALL FAR USSLOGFACILITY; GO FAR EDO`, and `GO RETSTUPR` is how line 556 ends. Line 781 goes on at `075115`.

| Line (unit.npl) | Record | Cause |
|---|---|---|
| 619 | ILL. ELEM -07340- `07340LSE 34 FI A=:DAMONTH(1)` | broken listing line 402 |
| 109 | DOUBLE DEF `INTEGER 07340` (prelude) | the prelude took `07340` from the broken line as an outside name |
| 636, 637 | ILL. ELSE/FI/OD | the IF/ELSE of the missing 305 words is not there |
| 978 | ERROR IN EXPR -USING- `GCHECK IF PROGRAM USING ND-500` | broken line 761: comment text with no `%`. The prelude also took GCHEC, PROGR, USING, ND as names: 4 words `=*;0` at the unit start (071772-071775) |
| 997 | ILL. ELEM -RETST- `CALL FAR USSLOO RETSTUPR` | two lines run together (line 780) |
| 1007 | NO FI/OD at RBUS | follows from the above |
| 102 | ILL. DISP `DISP 4127; INTEGER 9CLO0; PSID` (prelude) | see below |

Class of the first six: **damaged source text**, none of the five classes. The right text is not in this file. Where
a clean copy is (NPL-SOURCE-2, version J, or another dump): not looked at.

**9CLO0** (line 102). It is used as `"9CLO0"=:D` (line 606). Our literal pool word at 073340 is `071774`, our own local
cell. The image word there is `004127`, the list value. So it is the absolute address 4127, an outside
`INTEGER 9CLO0`, as the image rules gave in U44. Class: wrong declaration kind. The rule that would decide it: a
quoted name's literal pool word in the image equals its list value. Why no image rule gave it here: not looked at.

**Other first differences.** Group 9BPTM: 80/205. The literal pool before `INTEGER CTLREP` (image 072556-072607) has
one word more than ours: at image 072572 there is a second `011065` (CCBPT/DCCBP have that value), and at 072603 a
second `011056` (B5TU1/BD5TU). From 072604 (ours `CTLRE=*;0`, image 072607) the words are 3 off. Group FINI 5/118
follows from that (our `MON 2RTXT` at 072741, image `153134` at 072744). GUESS, NOT VALIDATED: the extra pool words
are the literals of DCCBPTERM and BD5TUSED, which our prelude declares as local DOUBLE cells (`DCCBP=*;0;0`,
`BD5TU=*;0;0`), not as outside names with the list value. Class: unknown until measured.

## U36 (RP-P2-MON-ADP, image 016-S3SRPIT)

**Records.** Three `ERROR, ILL. DISP` on prelude lines 6, 28, 34: `DISP 144037; INTEGER PASST`,
`DISP 144157; INTEGER BPIUS`, `DISP 144061; INTEGER BC1SE`. Then `ERROR IN EXPR -PASST-` at line 101
`IF A > 5 AND < 14 AND X:="BFIELD".PASSTYPE >< 2 GO ERRAUTH`, and `ERROR IN EXPR -BPIUS-` at line 339
`A:="FREDS"+"BFIELD".BPIUSIX`.

**The first different words.** Our npl writes `PASST=*;0`, `BPIUS=*;0`, `BC1SE=*;0` for the refused DISP lines:
3 words of its own before MNADP (123531-123533). The refused statements write nothing. So every P-relative literal
reference after them is off: `JPL I (GET0` ours `135140`, image `135147`, the pool 7 words further. That is 419
different words, all counted for these records.

**The image.** At 123570 `054120` is LDX (literal at 123710 = `144200`, the value of BFIEL in the prelude
`SYMBOL BFIEL=144200`). At 123571 `056237` is LDX -141,X. So PASSTYPE is the field at -141 from BFIELD:
144200 - 141 = 144037, its list value. Declaration: `DISP 177637; INTEGER PASST; PSID`. The same subtraction
gives BPIUS -21 (`DISP 177757`) and BC1SE -117 (`DISP 177661`). GUESS, NOT VALIDATED for those two: their image
words were not read.

Class: **wrong declaration kind**. The rule that decides it is the base-field rule (`kernel-match.base_decls`: the
image loads the base into the register of the use, and a list symbol has that base as its value: BFIEL=144200). It
did not fire because `refused_base_uses` gets the image words from `errs.words_at_error`, 3 words from where the
statement starts (image 123562..123564, the `IF A > 5 AND < 14` compares). The use word sits 7 words further in.

**Probe** (12 words): PASST gets `DISP 177637; INTEGER PASST; PSID` from the image, as read above. Records 5 -> 3
(the ILL. DISP of BPIUS and BC1SE, and `ERROR IN EXPR -BPIUS-` at GTSEG+1). Equal 17/436 -> 62/439. BPIUS was not
decided with 12 words. Why not: not looked at. BC1SE is used only at line 198, inside the @LIB CXCPU text, which
the listing shows in both senses (it stays undefined).

## What follows

1. `errs.words_at_error` / the callers in `all_units.py`: read the image words of the whole refused statement, not 3.
   Measured to fix PASST (U36) and DBUST (U02), and not measured on the other 42 units.
2. A listing rule for MAC library-mark lines (`*"EXPR` followed by the address going on means EXPR was true), the
   same kind as `listing_lib_names`. Measured on U02 by taking 8MTRA out of the marks: 1 record fewer and +404 equal
   words. Not measured on the other units with `-8MTRA`.
3. U33: the JZK text needs a clean source for lines 402 and 761-780; this listing cannot give it.
