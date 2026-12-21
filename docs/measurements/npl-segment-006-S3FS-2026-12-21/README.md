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
| ... data pieces | 581 (574 named from the symbol list, 7 made names) |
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

| | count |
|---|---|
| npl errors | 21 (17 shown in the JSON: 15 DOUBLE DEF, 2 ERROR IN JUMP) |
| mac errors | 0 |
| words equal to the segment | **12,065 of 54,272** |
| words that differ | 42,207 |

First differences:
- 026017: disk 143330, ours 143312 (`LDATX 30` in FCSTA). The routine passed its own proof, so that proof lets this
  word through; not analysed yet.
- 050560 on: WBFBL (050476-050564) ends with data words that npl-rev writes as instructions; `STZ (47365` adds a
  literal word after RBUS and every later word is one address too high. The routine passed its own proof; why the
  extra word was not seen there is not analysed yet.
- The 15 DOUBLE DEF errors: a name a routine reaches before its SUBR defines it (RUSER, IOUT, SPCLO ...). Not analysed.

## 4. Against the bar

| | now | bar |
|---|---|---|
| routines, each its own SUBR..RBUS | 230 of 240 (10 written as words, failing) | 240 |
| routines all NPL | 10 | 240 |
| `*` lines | 2,986: 2,683 instructions (JPL 455, JMP 312, STD 241, LDA 195, LDD 148, STZ 137, SAA 124, SAB 106, LDX 104, LDT 94 ...), 303 octal words, 100 `*NAME=value` | only where NPL cannot, each with a reason |
| `*` lines with a reason | 0 | all |
| words as declarations | 44,212 (data pieces, the 10 failing routines, words around routine spans) | all data |
| location lines | 0 | 0 |
| gaps | 0 | 0 |
| overlaps | 0 | 0 |
| whole text word-equal | no: 12,065 of 54,272 | all |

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

1. The shift at 050560 (WBFBL's end words) and the 026017 word: find why the per-routine proof passed them.
2. The 21 npl errors (DOUBLE DEF of names reached before their SUBR).
3. 131654-173565: is it code? (the browser's walk, or entry tables that point into it).
4. The 10 failing routines; then a reason on every `*` line.
