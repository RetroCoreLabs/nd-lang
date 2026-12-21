# 006-S3FS as one NPL text (L07), 2026-12-21

Goal: the whole L07 segment 006-S3FS (026000-177777, 54,272 words) as ONE NPL text in address order, every word in
it, data as declarations, routines as SUBR..RBUS, no location lines, recompiled by our npl and mac to exactly the
segment's words. **It does not meet the bar yet.** The counts are below.

Made by `tools/npl/disk-reverse.py --segment 006-S3FS` (new mode). Files: `006-S3FS.npl` (the text, 16,000 lines),
`006-S3FS.json` (every piece, the counts, the proof, the browser spans the map cuts).

Command (browser file made fresh: `sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`):

    python3 -I tools/npl/disk-reverse.py --npl <build>/npl --mac <build>/src/mac/mac --npl-rev <build>/npl-rev \
      --kb kb-L07.json --carve <NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500 --work <work> \
      --segment 006-S3FS \
      --symbols <NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500/re/segments-ref/006-S3FS/006-S3FS.symbols.txt \
      --out-dir <out>

## 1. The map

Measured first, on the two sources:

| | count |
|---|---|
| browser routines in 006-S3FS | 240 |
| words the browser lists (code or data) | 10,145 |
| ... listed by more than one routine | 3,440 |
| browser spans (lowest to highest listed word) that overlap the one before | 95 |
| words inside some browser span | 11,136 |
| words in no browser span | 43,136 |
| highest word the browser lists | 131653 |
| last non-zero word of the segment | 173565 (173566-177777: 2,186 zero words) |
| symbol-list addresses (all inside 026000-177777) | 894 (813 with one name) |
| routine starts that have a symbol-list name | 167 of 240 |

So neither source alone gives a complete map: the browser covers a fifth of the segment and its spans overlap, and
the symbol list gives only starting points. The map used (`segment_map`): a piece starts at 026000, at every browser
routine start, at every symbol-list address that no routine lists (a listed one is that routine's own label, WDISK
inside RDISK), and at 173566 (the zero tail). Each piece runs to the next start.

| | count |
|---|---|
| pieces | 821 |
| ... routine pieces (start = a browser routine start) | 240 |
| ... data pieces | 581 (567 named from the symbol list, 14 made names; first run 574 and 7: the 7 TX instruction names no longer name a piece) |
| gaps | 0 |
| overlaps | 0 |
| browser routines whose listed words run past their piece (the map cuts them) | 111 |

The 111 cut routines are in `006-S3FS.json` `browser_spans_cut`; there the browser listed words that also belong to
the next piece (another routine's start or a symbol-list name nothing lists). Not analysed one by one.

GUESS, NOT VALIDATED: the symbol-list addresses at 150000 and above (240 of them) may be constants that fall inside
the segment's range (DISP offsets like 177773), not labels; they only cut data pieces and name them, which does not
change the words, but the names there may be wrong.

GUESS, NOT VALIDATED: 131654-173565 (about 16,000 words) is no browser routine's, so it is written as data; it may be
code the browser's walk does not reach.

## 2. The text

- Routine piece: the decompiler's per-routine path (`do_routine`) on the piece's own listed words, with two changes for
  one whole text: no outside variable declarations (`INTEGER NAME` in front of the routine adds a word, rule
  `globals_ok=False`), and every symbol-list label inside the piece becomes a SUBR name (npl kills a label at RBUS,
  measured, so another routine reaches it only as a SUBR name). A routine with no name: `RV<n>` (51 made).
  Words of the piece before or after the routine's span: declarations.
- A routine that is not proved alone is not hidden: a `%` comment with the reason, then its words as declarations;
  counted as failing.
- Data piece: `INTEGER NAME:=w` or `INTEGER ARRAY NAME:=(...)`, 12 values a line; a continuation line takes a made
  name `D<n>`. Measured on our npl: a value list cannot continue on the next line ("ERROR IN DATA EXPR"), and a line
  of 127 characters or more is "TOO LONG INPUT LINE". `INTEGER ARRAY X(4)` writes `*4/` (a location line), so zero
  words are written as values too.
- Outside names (`*NAME=value`): kept in front of each routine that needs them, only where the name is not defined at
  that point. Measured: npl writes `)KILL NAME` at RBUS for a name a GO FAR or literal reaches (SPOP), and MAC refuses a
  second definition also with the same value ("ALREADY DEFINED MOFTY"); a literal to a name not yet defined is killed
  at RBUS and assembles as 000000 (UNLQ at 026102), so such a forward name keeps its line when npl kills it.

## 3. The proof (whole text, our npl, our mac at 026000)

| | first run (proved in the wrong context, see below) | now |
|---|---|---|
| npl errors | 21 (15 DOUBLE DEF, 2 ERROR IN JUMP) | 17 (all DOUBLE DEF) |
| mac errors | 0 | 0 |
| words equal to the segment | 12,065 of 54,272 | **14,008 of 54,272** |
| words that differ | 42,207 | 40,264 |
| routines proved alone | 230 of 240 | 230 of 240 |

### Why routines that passed their own proof gave other words in the whole text

The per-routine comparison itself was right: each routine compiled alone gives exactly its disk words. The fault was
the context. Each routine was proved with every outside name defined in front of it as `NAME=value` (an absolute
value). In the whole text some of those names are defined differently, and our npl and mac then make other words.
Three kinds, each one measured on this segment:

| case | routine's own proof | whole text, first run | cause | fix |
|---|---|---|---|---|
| FCSTA 026017 `*LDATX 30` | `LDATX=143300` in front: 143330, equal | 143312 | The L07 symbol list has LDATX at 143300, inside 006-S3FS. The map named the data piece at 143300 LDATX, so the instruction became a forward use of a label | `piece_name`: a data piece never takes a TX instruction name (LDATX..STDTX, 143300-143306) |
| WBFBL 050545 `JPL I (TSTWP` and 050560 `STZ (47365`, both reading pool word 050564 = 047365 | `TSTWP=47365` (absolute): the two literals are one cell, equal | TSTWP is a label (SUBR at 047365): two cells, a word too many, every later word one address too high | MAC keeps an absolute number and a relocatable name with the same value as two cells (FMAC-1408D, measured; src/mac `literal_intern`). words_to_mac chose the literal text per reader, not per pool word | `words_to_mac`: one literal text per pool word, chosen for the reader that may name it |
| RV11 051556 `CALL RBLOC` | `RBLOC=35531` in front: equal | RBLOC (035531) failed and is `INTEGER ARRAY RBLOC`: npl "ERROR IN JUMP", a word lost | a name the whole text declares as data, used as a routine | names of data pieces and of failing routines are not used for values |

Also: a name the whole text defines only after the routine (a forward use) is not used for a value either
(`forbid`). Every piece's names are worked out first, then each routine is proved without the names defined later.
Tests in `test_disk_reverse.py` for the first two cases and for `forbid`; all three were seen failing on the old code.
The RV11 case (data names) has no unit test of its own: it lives inside `whole_segment`, and the whole-text run
above is its check.

First difference now: 054400 (disk 124005, ours 046000). Not analysed. The 17 errors left are DOUBLE DEF: a name a
routine reaches before its SUBR defines it (RUSER, IOUT, SPCLO ...).

## 4. Against the bar

| | now | bar |
|---|---|---|
| routines, each its own SUBR..RBUS | 230 of 240 (10 written as words, failing) | 240 |
| routines all NPL | 10 | 240 |
| `*` lines | 3,002 now (first run 2,986; the breakdown that follows is from the first run): 2,683 instructions (JPL 455, JMP 312, STD 241, LDA 195, LDD 148, STZ 137, SAA 124, SAB 106, LDX 104, LDT 94 ...), 303 octal words, 100 `*NAME=value` | only where NPL cannot, each with a reason |
| `*` lines with a reason | 0 | all |
| words as declarations | 44,212 (data pieces, the 10 failing routines, words around routine spans) | all data |
| location lines | 0 | 0 |
| gaps | 0 | 0 |
| overlaps | 0 | 0 |
| whole text word-equal | no: 14,008 of 54,272 (first run 12,065) | all |

The 10 failing routines (reason from the per-routine path):

| piece | words | routine | reason |
|---|---|---|---|
| 026653-027055 | 131 | RV1 | proof: word at 026706 ours 130000, image 130005 |
| 035531-035747 | 143 | RBLOC | npl-rev: an IF whose end label is missing |
| 051120-051376 | 175 | RSPAG | npl-rev: an IF whose end label is missing |
| 056645-057154 | 200 | SEPOB | npl-rev: the NPL text has compile errors |
| 061044-061366 | 211 | MDEAB | npl-rev: an IF whose end label is missing |
| 065453-066035 | 243 | UEADM | npl-rev: the NPL text has compile errors |
| 100310-100552 | 163 | GPRNA | npl-rev: the NPL text has compile errors |
| 104037-104360 | 210 | DROBJ | npl-rev: an IF whose end label is missing |
| 110472-110764 | 187 | DELPG | npl-rev: the NPL text has compile errors |
| 111212-111462 | 169 | FOPFN | npl-rev: the NPL text has compile errors |

## Next, in order

1. The difference at 054400.
2. The 17 npl errors (DOUBLE DEF of names reached before their SUBR).
3. 131654-173565: is it code? (the browser's walk, or entry tables that point into it).
4. The 10 failing routines; then a reason on every `*` line.
