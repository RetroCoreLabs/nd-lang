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

## 5. Round 2 (same day): the whole text is word-equal

Each step was run on the whole text again. The earlier counts above stay as they were measured.

| after step | npl errors | words equal | routines proved | routines failing | words as declarations | `*` lines |
|---|---|---|---|---|---|---|
| start of round 2 (commit a52bd2946) | 17 | 14,008 of 54,272 | 230 of 240 | 10 | 44,212 | 3,002 |
| 1+2: reserved word DATA, browser labels from other segments | 0 | **54,272 of 54,272** | 230 of 240 | 10 | 44,212 | 2,948 |
| 3: named pieces the browser never walked, tried as routines | 0 | 54,272 of 54,272 | 435 of 445 | 10 | 26,476 | 6,486 |
| 4: npl-rev, two rules | 0 | 54,272 of 54,272 | **448 of 448** | **0** | 24,159 | 7,059 |
| 5: a reason on every `*` line | 0 | 54,272 of 54,272 | 448 of 448 | 0 | 24,159 | 7,059, all with a reason |

### Step 1: the first difference at 054400 (disk 124005, ours 046000)

The L07 symbol list names 054400 `DATA`, so the text had `INTEGER ARRAY DATA:=(...)`. DATA is an NPL reserved word.
Measured on the real NPL-1896D (probe `INTEGER ARRAY DATA:=(1,2)`): `ERROR IN DECL -DATA-`, and the declaration writes
no word. Our npl also writes no word (its message is `DOUBLE DEF`; error texts are not matched, owner 2026-12-14). So
every later word was 52 addresses too low. Fix: `piece_name` never takes an NPL reserved word (`NPL_WORDS`, the five
character words of src/npl `WORDS`). With step 2 this made the whole text equal, so no other first difference was left.

### Step 2: the 17 DOUBLE DEF errors

These were not names used before their SUBR. The real NPL-1896D accepts that: the probe `SUBR S / RUSER: / RBUS /
SUBR RUSER / RUSER: / RBUS` compiles with 0 errors and `)KILL RUSER` at the first RBUS. The cause: the browser puts a
label on a word for a name from ANY symbol list whose value is that address. 107442 in 006-S3FS carries RUSER from
025-S3IRPIT's list, but 006-S3FS's own list has RUSER at 053246, which is a SUBR of the whole text. The label inside
500WD was therefore a second definition after the SUBR. Fix: `segment_label` keeps a browser label only where the
segment's own symbol list has that name at that address. The same check now applies to the extra SUBR names of a
routine. Result: 0 errors.

### Step 3: is 131654-173565 code?

Evidence, measured on the image (first word of each piece):

| | browser routines of 006-S3FS | symbol-list addresses in 131654-173565 |
|---|---|---|
| count | 240 | 253 |
| first word STD / BSET | 83 / 54 | 96 / 37 |
| STD I entries: value of the pool word they store through | 147417 in all 83 | 147417 in all 93 |
| EXIT words per 1,000 | 1.07 (026000-131653) | 0.98 |

No proved routine calls or jumps into the range: no browser call or jump target, and no `JPL I`/`JMP I` literal points
there. So the evidence is the shape (the same push pool word as every STD I routine, which returns through
`GO FAR SPOP`), not a reference. Rule `code_candidate`: a data piece with a symbol-list name is tried as a routine when
its first instruction is one a browser routine of the segment starts with, and either the flow from it reaches an EXIT
or it is an STD I entry through a pool word that the browser routines' entries use. It is written as code only when its
own proof passes (recompiled to its words); otherwise it stays data. Tried: 210. After step 3, 205 were proved (89 in 131654-173565 with 7,807 words, 116 below 131654) and 5 stayed
data. After the npl-rev rules of step 4, 208 are proved (89 in the range, 119 below) and 2 stay data (proof
differences at 047274 and 173030). What stays not
validated: the 2-word BSET entries (CREDI, DCOLD, GNNAD ...) that jump into the next piece are still data. Also, a
proof that passes with many `*` lines shows only that the words come back the same, not that the piece is code; the
evidence for that is the table above.

### Step 4: the 10 failing routines (all fixed)

- RV1 026706 (`*JAP L6`, 130000): a `*` line inside the ELSE part named the label that ends the IF, and FI wrote no
  label. npl-rev now writes the label after FI when a `*` line has named it (as it already did for a GO). Test
  `words 49` in tests/npl/test_nplrev.c, seen failing first.
- SEPOB, UEADM, GPRNA, DELPG, FOPFN ("compile errors") and RBLOC, RSPAG, MDEAB, DROBJ ("IF whose end label is missing"):
  one cause for all nine. A jump went to a word written as a number, npl-rev declared that label as an INTEGER, and
  GO to an INTEGER is `ILL. OPERATION` (SEPOB 056713 `JMP` to 171047). A label that a jump names is now a label, and
  its word a `*` line. Test `words 50`, seen failing first. npl-rev now also puts the first compile message and its
  line into the refusal reason. The probe reverse counts are unchanged (680 tried, 242 all NPL, 163 with `*` lines, 275
  refused).

### Step 5: the `*` lines by reason

Each `*` line ends with its reason as a comment (`star_reason`). The text still compiles to all 54,272 words.
"In no probe output" means the instruction does not appear in the 1,553 probe outputs of the real NPL
(tests/npl/probes/*.mac, 54 instruction names measured). It is not proved that NPL can never write it.

| reason | `*` lines |
|---|---|
| an instruction the real NPL writes, but npl-rev has no statement for this form yet (STD 523, SAA 332, SAB 307, LDA 280, LDD 266, JPL 205, LDX 110, LDT 109, STA 88, COPY 88, SKP 84, STZ 75, JMP 58, LDF 57 ...) | 2,935 |
| a word written as a number (no instruction, or a word the code does not reach) | 2,696 |
| a P-relative operand `*+d` to a word with no label | 949 |
| a literal number with no name, `(n` | 211 |
| an outside `NAME=value` line | 103 |
| an instruction in no probe output: MON 51, SBYT 13, RDIV 9, LBYT 9, STATX 8, FMU 8, LDATX 7, FDV 7, IOF 6, ION 6, BLDA 5, AAB 5, MST 4, BSTA 4, EXR 4, BORC 3, BORA 2, IRW 2, RMPY 2, BSTC 2, FSB 2, LRB 1, SRB 1, LDDTX 1, STDTX 1, MCL 1, BLDC 1 | 165 |
| total | 7,059 |

### Against the bar, now

| | now | bar |
|---|---|---|
| routines, each its own SUBR..RBUS | 448 of 448 (240 from the browser, 208 from code_candidate) | all |
| routines all NPL | 12 | all |
| `*` lines | 7,059, all with a reason (table above) | only where NPL cannot |
| words as declarations | 24,159 | data only |
| location lines, gaps, overlaps | 0, 0, 0 | 0 |
| whole text word-equal | **yes, 54,272 of 54,272, npl 0 errors, mac 0** | yes |

The furthest from the bar: 2,935 `*` lines are instructions NPL does write (npl-rev work), and 2,696 words are
written as numbers.

## 6. Round 3: npl-rev statements for the forms NPL writes

Each step was measured on the real NPL-1896D first (tools/oracle/npl-oracle.sh, one boot per probe set; all probes
used compiled with 0 errors unless said), then taught to npl-rev with a test in tests/npl/test_nplrev.c that was seen
failing against the committed nplrev.c. After each step the whole text was made again and recompiled.

What the probes measured:

| probe | NPL | real NPL-1896D writes |
|---|---|---|
| RA01 (and L13, L21 on file) | `T:=-3`, `X:=-3`, `B:=-3`, `B:=5`, `B:=177`, `B:=-200` | `SAT 177775`, `SAX 177775`, `SAB 177775`, `SAB 5`, `SAB 177`, `SAB 177600` |
| RB01 | `INTEGER POINTER QQ`: `A:=QQ`, `A=:QQ`, `T:=QQ`, `X=:QQ`, `CALL QQ`, `GO QQ` | `LDA I QQ`, `STA I QQ`, `LDT I QQ`, `STX I QQ`, `JPL I QQ`, `JMP I QQ` |
| RC01 | `DOUBLE POINTER PP`: `AD=:PP`, `AD:=PP`; `DOUBLE POINTER PP:=147417` | `STD I PP`, `LDD I PP`; one word `147417` |
| RC03 | `INTEGER POINTER QQ`: `MIN QQ`, `0=:QQ`, `A+QQ`; `TRIPLE POINTER TP`: `TAD:=TP`, `TAD=:TP` | `MIN I QQ`, `STZ I QQ`, `ADD I QQ`, `LDF I TP`, `STF I TP` |
| RB03 | `DISP 6; DOUBLE DD6; PSID`: `AD:=DD6`, `AD=:DD6`, `AD:=X.DD6`, `AD=:X.DD6` | `LDD ,B DD6`, `STD ,B DD6`, `LDD ,X DD6`, `STD ,X DD6` |
| RC02 | `DISP 6` twice, `INTEGER I6` and `DOUBLE D6`, both used | `LDA ,B I6`, `LDD ,B D6` (two names at one displacement are fine) |
| RA03, RB04, RB05 | `D:=`/`D=:` with a DOUBLE (DISP or local) | `ILL. OPERATION`: the double register is written `AD`, not `D` |

The steps:

1. **SAx with a negative number, and SAB.** The rule took only `SAA/SAT/SAX` with a plain octal number. The decoder
   writes a small negative number signed (`SAA -6`), and SAB was left out. Now `x:=n` for A, T, X, B and -200..177.
2. **disk-reverse fault: a word the browser did not reach was taken as code.** The browser lists every word of a
   "dense" routine and gives a word its walk did not reach the kind `not reached` (src/sintran-browser kb_build.c).
   `routine_span` says such a word is code only when the flow reaches it, but `is_code` only left out `data` and
   `not listed`, so every `not reached` word after the entry was printed as an instruction. XWFIL (026407) printed
   the cells its `JMP I`/`LDA I` read as `*STA L6`, `*RAND SA` ... `not reached` is now read as `not listed`. The
   `*` total rose, since 1,427 words that are no code are now numbers or locals, not made-up instructions.
3. **Pointers of every width.** A local became an INTEGER POINTER only when a `JMP I`/`JPL I` went through it. Now
   any instruction through `I` makes it a pointer of that register's width: INTEGER, DOUBLE (`AD`) or TRIPLE
   (`TAD`). Uses of two widths, a mnemonic of two widths (FAD), or a plain use of a DOUBLE/TRIPLE POINTER (not
   measured) leave it an INTEGER, with `*` lines as before. One older test (5XACT, `LDT I ,0007`) now expects
   `T:=L7` and `INTEGER POINTER L7:=0`; its loop shape, the point of that test, is unchanged.
4. **DOUBLE and TRIPLE DISP names.** `LDD/STD/LDF/STF n,B` and `n,X` get a made DOUBLE or TRIPLE DISP name
   (`DD6`, `DDM4`, `TD4`, `TDM4`), its own also when an INTEGER name has the same displacement.

| after step | npl errors | words equal | routines all NPL | no npl-rev statement | word as number | P-relative | literal | outside | in no probe output | `*` lines |
|---|---|---|---|---|---|---|---|---|---|---|
| start (end of round 2) | 0 | 54,272 of 54,272 | 12 | 2,935 | 2,696 | 949 | 211 | 103 | 165 | 7,059 |
| 1: SAx -n, SAB | 0 | 54,272 of 54,272 | 12 | 2,256 | 2,696 | 949 | 211 | 103 | 165 | 6,380 |
| 2: `not reached` is not code | 0 | 54,272 of 54,272 | 12 | 1,525 | 4,123 | 613 | 205 | 103 | 124 | 6,693 |
| 3: pointers of every width | 0 | 54,272 of 54,272 | 60 | 1,041 | 4,123 | 613 | 205 | 103 | 124 | 6,209 |
| 4: DOUBLE/TRIPLE DISP names | 0 | 54,272 of 54,272 | **67** | 664 | 4,123 | 613 | 205 | 103 | 124 | **5,832** |

Routines proved stay 448 of 448, words as declarations 24,159, location lines, gaps and overlaps 0, mac 0
diagnostics, after every step.

Regression checks after the last step:

| check | before | now |
|---|---|---|
| probe-set reverse (tests/npl/probes, our npl round trip) | 680 tried, 242 all NPL, 163 with `*` lines, 275 refused | 680 tried, **244** all NPL, 161 with `*` lines, 275 refused |
| decompiler corpus U41-U45, statements equal / proved | 748 of 3196 / 83 of 83 | **753** of 3196 / 83 of 83 |
| decompiler corpus J, statements equal / proved | 542 of 3179 / 60 of 87 | **545** of 3179 / 60 of 87 |

The no-statement forms left, biggest first: `COPY ADC SA` 57, `SKP ST DA` 53, `STD` on a local word 43, `JPL I`
through a local of two widths 33, `STD I ,B` 26, `LDA I n,X` 20, `MIN ,B ,X` 17.

Not done in this round: a label for a `*+d` target. Those targets lie in another piece of the map (a word inside
the routine already gets a label), and a label inside another SUBR is killed at its RBUS; how the real NPL can name
such a word was not measured.

## 7. Round 4: more forms measured, and how a word of another SUBR can be named

Same method as round 6: each probe compiled on the real NPL-1896D (tools/oracle/npl-oracle.sh), each rule a test in
tests/npl/test_nplrev.c seen failing against the committed nplrev.c, the whole text made again after each step. The
probe sources, the real compiler's MAC text and its messages are in `probes-round4/`.

| probe | NPL | real NPL-1896D writes |
|---|---|---|
| SA01 | `D+T; A+C; D+1; A+C; A:=A+C` | `RADD ST DD`, `RADD DD AD1`, `COPY SA DA ADC`; the bare `A+C` is `ILL. OPERATION -C-` |
| SA02-SA05 | `AD+T`, `AD+1`, `AD-1`, `AD+L` | all `ILL. OPERATION`: a double add with carry has no NPL form but `D+..; A:=A+C` |
| SB01, SB02 | `INTEGER POINTER QQ`: `IF A=73 GO QQ`, `IF A=15 OR A=20 OR A=25 GO QQ`, `IF A><73 GO QQ` | `SAT 73`, `SKP ST DA UEQ`, `JMP I QQ`; the OR form: the TRUE tests `JMP ,0002`, the last `SKP`, then `,0002=*`, `JMP I QQ` |
| SC01 | `DISP 1; INTEGER POINTER IP; PSID`: `A:=IP`, `A=:IP`, `X:=IP`, `MIN IP`, `CALL IP`, `A:=X.IP` | `LDA I,B IP`, `STA I,B`, `LDX I,B`, `MIN I,B`, `JPL I,B`; `A:=X.IP` is `ILL. OPERATION` |
| SD01 | `DISP 5; INTEGER ARRAY DA(3); PSID`: `A:=DA(X)`, `A=:DA(X)`, `MIN DA(X)`, `A+DA(X)`, `T:=DA(X)` | `LDA ,X ,B ,DA`, `STA`, `MIN`, `ADD`, `LDT` the same |
| SD02, SD03, SD04, SD05 | `DP(X)` of a DISP DOUBLE POINTER, `IP(X)` of a DISP INTEGER POINTER, `QQ(X)` of a local INTEGER POINTER, `DV(X)` of a DISP INTEGER | all `ILL. STATEMENT`: an indexed pointer has no NPL form, so `STD I ,B ,X` (26) and `LDA I ,B ,X` (9) stay `*` lines |
| SE01 | `IF A=100 OR A=56 GO L1`, `IF A=15 OR A=20 OR A=25 GO L1`, `IF A><15 OR A=40 GO L1` | the TRUE tests jump to `,000n`, which stands after the last `SKP`, in front of `JMP L1` |
| SF01 | `SUBR AA,BB` first, then in `SUBR CC`: `GO BB`, `CALL BB`, `GO AA`, `A:=BB` | `JMP I (,BB`, `JPL I (,BB`, `JMP I (AA`; `A:=BB` is `ILL. OPERATION -,BB-` |
| SF02 | `SUBR CC` first (`GO BB`, `CALL BB`), then `SUBR AA,BB` with `BB:` inside | `JMP ,BB` (a P-relative jump into the later SUBR), `JPL I (,BB`; warning `SUBROUTINE ENTRYPOINT CHANGED TO ,BB`, 0 errors |
| SF03 | a label between two SUBRs | `ILL. STATEMENT`: nothing outside a SUBR takes a label |
| SF04 | `GO LL` to a label of an earlier SUBR | `JMP LL` and `)KILL LL`: a new, undefined LL, not the earlier word |

Our npl writes the same MAC text as the real one for SA01 (the `A:=A+C` lines), SB01, SC01 (without `X.IP`), SD01
and SE01.

The steps:

1. **`A:=A+C`** (probe SA01, Y56): `COPY ADC Sx Dy` is `y:=x+C`.
2. **`IF cond GO QQ`** through a local INTEGER POINTER (probe SB01): a TRUE test followed by `JMP I` through it.
3. **DISP INTEGER POINTER through B** (probe SC01): `LDA/STA/LDX/MIN/JPL I n,B` get a made name `Q<n>` declared
   `DISP n; INTEGER POINTER Q<n>; PSID`. Not through X (ILL. OPERATION).
4. **DISP INTEGER ARRAY indexed by X** (probe SD01): a one-word register instruction on `,B ,X n` gets a made name
   `E<n>` declared `DISP n; INTEGER ARRAY E<n>(3); PSID` and is written `E<n>(X)`. The size 3 is the probe's; a DISP
   array makes no word, so the size does not change the words.
5. **`IF a OR b .. GO L`** (probes SE01, SB01): tests that jump on TRUE to one compiler label that stands between the
   last test and the JMP, and that nothing else names.

| after step | npl errors | words equal | routines all NPL | no npl-rev statement | word as number | P-relative | literal | outside | in no probe output | `*` lines |
|---|---|---|---|---|---|---|---|---|---|---|
| start (end of round 3) | 0 | 54,272 of 54,272 | 67 | 664 | 4,123 | 613 | 205 | 103 | 124 | 5,832 |
| 1 and 2: `A:=A+C`, `IF .. GO QQ` | 0 | 54,272 of 54,272 | 70 | 589 | 4,123 | 613 | 205 | 103 | 124 | 5,757 |
| 3: DISP INTEGER POINTER | 0 | 54,272 of 54,272 | 71 | 557 | 4,123 | 613 | 205 | 103 | 124 | 5,725 |
| 4: DISP INTEGER ARRAY (X) | 0 | 54,272 of 54,272 | 75 | 508 | 4,123 | 613 | 205 | 103 | 124 | 5,676 |
| 5: `IF a OR b GO L` | 0 | 54,272 of 54,272 | **77** | 491 | 4,123 | 613 | 205 | 103 | 124 | **5,659** |

Routines proved stay 448 of 448, words as declarations 24,159, location lines, gaps and overlaps 0, mac 0 diagnostics,
after every step.

| check | before | now |
|---|---|---|
| probe-set reverse (tests/npl/probes, our npl round trip) | 680 tried, 244 all NPL, 161 with `*` lines, 275 refused | the same |
| decompiler corpus U41-U45, statements equal | 753 of 3196 | **757** of 3196 |
| decompiler corpus J, statements equal | 545 of 3179 | 545 of 3179 |

**A word of another SUBR (the 613 `*+d` lines), measured, not yet used.** The only form that gives a direct
P-relative word into another SUBR is SF02: a jump (`GO`, not `CALL`) to an entry of a SUBR that comes LATER in the
text, named in that SUBR's line (`SUBR AA,BB`, `BB:` inside). A SUBR earlier in the text gives `JMP I (,BB` (SF01),
and no other instruction can name it (`A:=BB` is ILL. OPERATION). Not used yet because our npl differs from the real
one here: for SF02 it writes `)KILL ,BB` after CC's `)FILL`, the real NPL-1896D writes no such line. That is a fault
of the compiler (src/npl), outside this round's files; it has to be fixed with a test first before npl-rev may use the
form. Of the 613: 177 are `JMP *+d`, 83 `JPL I *+d` through a pool word (the pool of another piece), 30 `LDA *+d`,
26 `STD *+d`, 26 `JMP I *+d`.

The `STD Ln` lines (43) are not code: in the routine at 1465-1500 of the text they stand in a run of `STD`, `STD *+d`,
`LDX` words between `JPL I` words, which reads as a table of addresses decoded as instructions (GUESS, NOT VALIDATED:
not checked against the browser's walk). They were left alone.

## 8. Round 5: the `)KILL` fault, the jumps into another SUBR, the words written as numbers

The probe sources, the real NPL-1896D's MAC text and messages, and the BRF the real MAC made of each real MAC text
(`*.real-mac.brf`) are in `probes-round5/`. FE01-FE11 and DW01-DW03 are also in tests/npl/probes with their goldens.

**Step 1, our npl's extra `)KILL ,BB` (SF02).** Cause: `GO BB` to a name not seen enters BB as a local label that goes
into `)KILL`. A later `CALL BB` in the same SUBR found that label and left it as it was. The real compiler turns it into
an entry instead. Measured:

| probe | NPL (in SUBR CC, before SUBR AA,BB) | real NPL-1896D |
|---|---|---|
| FE01 | `GO BB`, `CALL BB` | `JMP ,BB`, `JPL I (,BB`, no `)KILL` |
| FE02, FE07 | `GO BB` only (later SUBR / never defined) | `JMP ,BB`, `)KILL ,BB` |
| FE03 | `CALL BB`, `GO BB` | `JPL I (,BB`, `JMP I (,BB` |
| FE04, FE08 | `GO QX` only (once / twice) | `JMP QX`, `)KILL QX` |
| FE05 | `GO QX`, `CALL QX` | `JMP QX`, `JPL I (QX`, no `)KILL` |
| FE06 | SF01 without the faulty `A:=BB` line | `JMP I (,BB`, `JPL I (,BB`, `JMP I (AA` |
| FE09, FE10 | `SUBR CC,QX` and `GO QX`, QX in a later SUBR | `JMP I (QX` (far), 0 errors |
| FE11 | `GO QX` in an earlier SUBR DD, then `GO QX`, `CALL QX` in CC | DD: `)KILL QX`; CC: `JMP QX`, `JPL I (QX` |

The fix is in src/npl/compiler/stmt.inc: a CALL of a local label that a GO entered and nothing has defined makes it
an entry, taken out of `)KILL`. The test failed first (FE01, FE05 differed). Now npl_unit is 3244 of 3244 checks,
1567 probes equal, 0 open. SF01 and SF02 are byte-equal.

**Step 2, the 613 `*+d` lines.** What the real tools do with a jump into a later SUBR, measured:
- With `GO X` alone, the real NPL writes `)KILL X` at that SUBR's RBUS (FE02, FE04, FE08). The real MAC then leaves
  the JMP unfilled (KP06; for FE04 the real MAC's BRF and ours are equal).
- Only a `CALL X` later in the same SUBR keeps X alive (FE01, FE05), and that CALL adds a `JPL I` word and a pool
  word.
- An entry named in the SUBR line gives `JMP I (X` (FE09, FE10), which is a different word.

The 613 lines, split by where the target is (found from our mac's listing of the whole text):

| kind | forward, into a later piece | backward, an earlier piece | inside the same piece |
|---|---|---|---|
| `JMP` | 128 | 43 | 6 |
| `JPL I` | 162 | 0 | 3 |
| `JMP I` | 47 | 1 | 3 |
| others (LDA, STD, LDX, AND, ...) | 202 | 9 | 9 |

No forward `JMP *+d` has a later `JPL I` to the same address in its own SUBR, so the measured form fits **0** of them.
All 613 stay `*` lines. A backward target gives `JMP I (X`, not a P-relative word (SF01, FE06). A forward one needs a
CALL that is not in the words (FE01).

Our mac and the real MAC differ on FE08 (two forward `JMP QX`, then `)KILL QX`). The real MAC writes an AFR group;
ours writes none (`probes-round5/FE08.real-mac.brf`). That is a defect of src/mac, outside this round's files. It
is not fixed, and FE08.brf is not in tests/npl/probes.

**Step 3, the 4,123 words written as numbers**, split by the browser's walk (kb-L07.json, the lines of the routines
of 006-S3FS). Each line's address was found with npl --map and mac -S -n, and checked against the disk word:
1,648 of 1,648 walked addresses agree.

| kind | words |
|---|---|
| inside a routine piece the browser never walked (2,475: 938 in 131654-173565, which are routines by pattern; 1,537 below, which no browser routine lists) | 2,475 |
| inside a browser routine, but the walk did not reach the word | 1,541 |
| the same, right after an EXIT word | 1 |
| walk: data, a pointer cell that an `I` instruction reads through | 82 |
| walk: data, a variable read or written | 24 |

The 43 `STD Ln` lines (GUESS in round 4: an address table) against the walk: 24 are in a routine piece the browser
never walked, 12 the walk did not reach, 1 is a data word (a pointer cell), and **6 the walk reached as code**
(031466, 031515-031522, browser text `STD 106`, `STD 40`, `LDX 40`). So the guess holds for no more than 37 of them,
and those 37 are still not known to be data.

The real NPL writes an INTEGER declaration word for word, in place, inside a SUBR: DW01 between statements, DW02 after
EXIT, DW03 an INTEGER ARRAY. Values of 100000 and above are written as they are, with 0 errors. disk-reverse
(`declare_walk_data`) now writes a number word as `INTEGER Dn:=w` only where the walk lists it as data. The change
is kept only if the whole text still gives every word and npl reports 0 errors. 102 of the 106 data words became
declarations. The other 4 were not changed; why has not been checked. Words the walk did not reach, or reached as code, stay numbers: it is
not known whether they are code or data.

| after step | npl errors | words equal | routines proved | routines all NPL | words as declarations | word as number | P-relative | `*` lines |
|---|---|---|---|---|---|---|---|---|
| start (end of round 4) | 0 | 54,272 of 54,272 | 448 | 77 | 24,159 | 4,123 | 613 | 5,659 |
| 1: npl `)KILL` fix | 0 | 54,272 of 54,272 | 448 | 77 | 24,159 | 4,123 | 613 | 5,659 (text the same) |
| 2: `*+d` into later SUBRs | 0 | 54,272 of 54,272 | 448 | 77 | 24,159 | 4,123 | 613 | 5,659 (0 fit the form) |
| 3: walk-data words as INTEGER | 0 | 54,272 of 54,272 | 448 | 77 | **24,261** | **4,021** | 613 | **5,557** |

| check | before | now |
|---|---|---|
| probe-set reverse (npl_rev_unit_tests) | 680 tried, 244 all NPL, 161 with `*`, 275 refused | 694 tried, **244** all NPL, 161 with `*`, 289 refused (the 14 new FE/DW probes are all refused) |
| decompiler corpus U41-U45 / J | 757 of 3196 / 545 of 3179 | the same. Not rerun: npl-rev and decompile-corpus.py did not change. The old and new npl give the same MAC text for every unit in npl-work (units, junits) and every probe except FE01, FE05 and FE11 |

## 9. Round 6: our own walk of the words

Same text, same proof after each step (the whole text compiled by our npl and assembled by our mac at 026000, every
word compared). The earlier counts above stay as they were measured.

**Step 0, small items.**
- `declare_walk_data` has unit tests in tools/npl/test_disk_reverse.py (ctest `npl_disk_reverse_unit`, which now gets
  our npl as a third argument): a word the browser lists as data becomes `INTEGER Dn:=w`, a word it does not reach
  stays a number, and a change whose words differ from the image is not kept.
- FE08: the real MAC's BRF (`probes-round5/FE08.real-mac.brf`) is now `tests/npl/probes/FE08.brf`. `mac_brf` passes,
  630 pairs, 0 failed.
- The 4 data words that stayed numbers (075634, 075641, 076770, 100125): several browser routines list each one. The
  first lists it "not reached", and another lists it "data" (075133, 075115, 075555, 076651, 100116). The merge kept
  the first routine's line. `merge_listed` now prefers code, then data, then the first line. It is used for
  `declare_walk_data` only: used for the routine texts too, it turned BLDN's local variables into pool literals (3 more
  `*` lines, measured). Now 106 of 106 are declared. The test failed first.

**Step 1, the walk: `tools/npl/segment-walk.py`** (tests: tools/npl/test_segment_walk.py, ctest `npl_segment_walk_unit`).
The instruction set is our mac's table (disk-reverse.py `decode`), and the rules are in the tool's header. It starts
from the 448 proved routine entries and from the 894 symbol-list addresses. A symbol-list start is kept only when its
walk meets no 000000 word and no word with no instruction, has no path that cannot be followed, and reaches no word
that is read as data without being reached as code. In `walk-summary.json`, 487 starts were kept and 407 refused,
each with its reason.

Check against the browser: on every code line the browser lists, the walk's target was compared with the browser's
(`-> N` a jump, `(N) = V` a pointer cell and its value, `= N` an operand). 8,455 lines in 006-S3FS and 5,420 in the
resident common code (below 026000): **0 differences**.

Returns, read from the words:
- Without a frame, EXIT returns to L+0 and 146542 to L+1, but only while L is still the caller's L. After a call, or a
  write of L on the path, the return is not known.
- With a frame (COPY SL DA, then a call of the push routine): the resident words show that the push routine keeps
  the caller's L in word 4 of the new frame (003754 `STD 4,X`) and returns with B = that frame (003764 `SWAP SX DB`).
  SPOP returns to word 4 (004001 `LDD 4,B`, 004002 `COPY SA DL`, 004006 EXIT). So a far jump to SPOP returns to L + the
  number of `MIN 4,B` on the path. Any other write of B or of word 4 makes the return not known. The push and SPOP
  routines are found by these words (`is_push`, `is_spop`), not by their address.
- After a call, the walk goes on at every L+n that some path of the called code returns to. Where no return is
  shown, it stops there.
- ASSUMPTION, NOT SHOWN: a routine called from a framed routine does not change the caller's frame word 4. Words in
  the reached code that write word 4 of a B frame, other than the 135 `MIN 4,B`: 003533 `STA 4,B`, 010653 `STZ 4,B`,
  016212 `STX 4,B` (after `SWAP SB DX` at 016211, so B there is not the caller's), 027075 `STA 4,B` and 123421
  `STA 4,B` (its own frame, followed by a far jump). Which frame B points to at 003533, 010653 and 027075 has not been
  checked.

A second run uses the browser's rule (a call always goes on at P+1, kb_flow.c). The words it adds are their own
class, "code if calls return", and are not used.

| class (006-S3FS, 026000-177777) | words |
|---|---|
| code | 16,970 |
| data (read or written) | 3,744 |
| both code and data | 51 |
| code only if every call returns (browser's rule) | 1,635 (+69 both) |
| not reached | 31,803 |

The 4,017 number words of the text (after step 0), by the walk:

| | after step 0 | the walk says |
|---|---|---|
| code | 0 | 654 (331 in browser routines, 323 in pieces the browser never walked) |
| data | 0 | 77 (52 and 25) |
| code only if calls return | 0 | 19 |
| not reached | 4,017 | 3,267 |

**Step 2, into disk-reverse** (`--walk walk.json --walk-code code`, strict class only). A word the walk reaches as
code is code in its routine's lines. A word it reads or writes is data for `declare_walk_data`. If a routine's proof
fails with the walk's code words, the routine is made again without them, and the reason is kept in `006-S3FS.json`
(`walk_not_used`). That happened for 2 routines: 057627, word 58 at 057721 (ours 124000, image 124037), and 173014, word 12 at
173030 (ours 124007, image 124010). 260 routines use walk words.

| after step | npl errors | words equal | routines proved | routines all NPL | words as declarations (in routines) | word as number | P-relative | no npl-rev statement | literal | `*` lines |
|---|---|---|---|---|---|---|---|---|---|---|
| start (end of round 5) | 0 | 54,272 of 54,272 | 448 | 77 | 24,261 (102) | 4,021 | 613 | 491 | 205 | 5,557 |
| 0: merge_listed | 0 | 54,272 of 54,272 | 448 | 77 | 24,265 (106) | 4,017 | 613 | 491 | 205 | 5,553 |
| 2: the walk's code and data | 0 | 54,272 of 54,272 | 448 | **88** | 24,076 (140) | **3,331** | 780 | 518 | 199 | **5,065** |

Words as declarations fell (24,265 to 24,076) because code words the walk reached are now inside routine spans,
not data around them. P-relative went up (613 to 780): the new code has `*+d` operands to words with no label.

**Step 3, what is not reached** (3,317 number words in 230 runs, one line per run in `walk-not-reached.txt`, with the
piece and the word before the run). No reached instruction jumps into these words or falls through into them. What
stands in front of each run:

| word before the run | runs | words |
|---|---|---|
| a word that is not reached either (a statement or declaration of the text) | 97 | 1,003 |
| a direct JMP, in code reached only if calls return | 42 | 872 |
| a far jump JMP I, in code reached only if calls return | 22 | 513 |
| a direct JMP in code | 23 | 386 |
| a data word | 31 | 269 |
| a far jump JMP I in code | 13 | 248 |
| EXIT | 2 | 26 |

None of these words is written as code or data. Nothing in the words says which they are. The open paths (764 in
`walk-summary.json`) are where the walk cannot follow the code: a jump through X or B, P set from a register (for
example the page-table call at resident 000374, `RADD ST DP`), EXR, and calls whose returns are not shown. Words reached only through
those paths can only be found by running the code (a trace on the emulator).

Checks:

| check | before | now |
|---|---|---|
| probe-set reverse (npl_rev_unit_tests) | 694 tried, 244 all NPL, 289 refused | 694 tried, **244** all NPL, 161 with `*`, **289** refused (the same) |
| decompiler corpus U41-U45 / J | 757 of 3196 / 545 of 3179 | not run again: npl-rev, decompile-corpus.py and the disk-reverse functions it uses (decode, flow, words_to_mac) did not change |
| ctest -R 'npl\|mac', fresh Release build | | 13 of 13 passed; npl_segment_walk_unit and npl_disk_reverse_unit passed after a reconfigure of the same folder |

## 10. Round 7: more of the walk's returns shown from the words

Same text and same proof after each step. Every new rule in `tools/npl/segment-walk.py` has a test in
`tools/npl/test_segment_walk.py` that failed before the rule was written.

**Step 1, the frame-word-4 writers (section 9's open assumption).** At each site, the place that last set B before it:
- 003533 `STA 4,B` (resident WDATA, 003527-003534): the reached calls of it are 026764 and 027011. On every path to
  them, B was last set by 026732 `COPY SA DB` or 026717 `SWAP SB DA`.
- 027075 `STA 4,B` (COMEN, 027056): its only reached call is 027035, and B was last set at 026717 `SWAP SB DA`.
- 010653 `STZ 4,B` (resident BRELE, 010610): it is reached only from 027530, 033307/033311 and 172257/172261. None
  of these entries opens a frame.
- None of the framed paths (296 framed proved routines, plus the accepted starts) calls code that can reach a store to
  4,B with B unchanged. This was checked through the called code's own calls.

So at none of the three sites does B point to the caller's frame, and the return model stays as it was. The
assumption is now a rule: a framed path that calls code which can write 4,B (STD 3,B, STF 2,B or STF 3,B count too)
with B unchanged gets no L+n on that path (`writes_w4`). The walk's counts did not change.

**Step 2, rules from the words for returns and jumps:**
- A frame call reached through a JMP. `frame_entry` now follows an unconditional JMP P-relative and looks up to 16
  words. In 050124 (`BSET ZRO 70`, `BSET ZRO 20`, `JMP *+6`, then `STD I`, `COPY SL DA`, ..., `JPL I` (push)), the
  frame was not found before, so its 31 callers did not go on.
- `EXR sr` with a value proved from the words. ND-06.014 says EXR runs the register's word at the EXR's place, so a
  skip skips the word after the EXR. A straight run of words before the EXR (no jump, call or skip in it) is read
  forward from an unknown register: AND with a word known from the image gives every value under that mask, `SHA ZIN`
  shifts them, ADD, ORA, SA* and AA* move them, and any other write of the register makes the value not known. When
  every value is a bit operation, the flow goes on at P+1; when one of them is a skip, at P+1 and P+2. The rule is
  dropped for an EXR when a reached jump lands inside that run. Resolved: 020312 (A = ((X AND 17) shifted left 3) +
  175206, so sixteen `BSKP ONE n DT`), 050760 and 051073.
- A far jump inside a framed routine. A `JMP I` through a cell no reached code writes, to code other than SPOP that
  does not open a frame itself, goes on there with the same frame and the same `MIN 4,B` count. Before, it was open.

**Step 3, calls whose return was not shown:** a new rule for the caller's L kept in a word of memory. The walk now
follows where the caller's L is held: in registers (`COPY SL DA`, SWAP), in P-relative words (direct, or `I` through
a cell no reached code writes), and in words of the B block. It is put back by a load and `COPY SA DL`/`COPY ST DL`
and then EXIT, or it is used directly by `JMP I` through the word. Across a call, a word is still counted as holding L
only when the called code is shown not to write that word, not to store to any address that is not known, and, for a
B-block word, not to change B (`callee_effects`). Cases are BRELE 010612/010721 and 033314/033340. 035365/035447
stays open: `STA 23,X` stores to an address that is not known on the way.

| class (026000-177777) | round 6 | after step 1 + frame JMP | after step 2 (EXR, framed far jump) | after step 3 (L kept in a word) |
|---|---|---|---|---|
| code | 16,970 | 25,343 | 25,957 | 26,092 |
| data | 3,744 | 5,060 | 5,090 | 5,090 |
| both | 51 | 134 | 135 | 136 |
| code only if every call returns | 1,635 (+69 both) | 1,522 (+97) | 1,266 (+97) | 1,131 (+96) |
| not reached | 31,803 | 22,116 | 21,727 | 21,727 |
| reached calls with no return shown | 359 (111 callees) | | 159 (55) | 140 (44) |

Browser check after every step: 8,455 segment lines and 5,420 resident lines, 0 differences. Symbol-list starts:
487 accepted / 407 refused before, 513 / 381 now.

The text (disk-reverse `--walk`, strict code class):

| after step | npl errors | words equal | routines proved | routines all NPL | words as declarations (in routines) | word as number | P-relative | no npl-rev statement | literal | `*` lines |
|---|---|---|---|---|---|---|---|---|---|---|
| end of round 6 | 0 | 54,272 of 54,272 | 448 | 88 | 24,076 (140) | 3,331 | 780 | 518 | 199 | 5,065 |
| 1 + frame JMP | 0 | 54,272 of 54,272 | 448 | **99** | 23,328 (216) | **1,769** | 990 | 621 | 197 | **3,842** |
| 2: EXR, framed far jump | 0 | 54,272 of 54,272 | 448 | 99 | 23,311 (224) | **1,502** | 1,007 | 624 | 197 | **3,597** |
| 3: L kept in a word | 0 | 54,272 of 54,272 | 448 | 99 | 23,311 (224) | 1,502 | 1,007 | 624 | 197 | 3,597 |

Step 3 adds 135 code words, but they are in words the text already writes as statements, so the text counts do not
move. P-relative and "no npl-rev statement" lines go up because there are more code words: they used to be numbers.

**What is still open** (strict walk, 140 call sites to 44 callees with no return shown; 1,108 open paths in the
segment, 1,063 of them "the called code's returns are not known"):
- Resident 000215 (28 call sites, the largest one left): `EXR ST` at 000235 inside a loop. The words show that
  T = (the word at 000205, `TRA 0`, loaded through `LDA I 77,X` with X = 0; ND-06.014: `,X` is applied after the
  indirect step) OR X, so the EXR runs `TRA n`. Proving it needs a bound on X in the loop (000222 `SAX 0`, 000237
  `AAX 1`, 000227 `SKP SX DT GRE` with T = 17), and the walk has no loop rule. Its calls at 000243/000245 also reach
  031440 `JPL ,X`, where X comes from a table indexed by a value read at run time (`LDX I 17,X`).
- `SWAP SB DX` ... `COPY SX DB` (030245, 9 sites): B is kept in X across calls and put back. A rule would need the
  calls to be shown to leave X alone. Not built.
- Jumps and calls through ,X or ,B (027136, 031440, 034123, 017157, 122675, 172243, 172751), and P set from a
  register (000411 `RADD ST DP`, 016241, 033534, 067770, 111577, 171366): the value comes from run-time data (B-block
  words, tables indexed by an unknown). None of these has a bounded table guarded by a check in the straight run
  before the jump, so no table rule was written.
- **Not checked:** a callee on a framed path that returns with B changed. 186 callees write B on some path, mostly
  through SPOP (004006), which puts B back from frame word 5. Callees that return another way (for example 012074,
  015013, 026125) have not been looked at one by one.

`walk-not-reached.txt` is still the round-6 list (3,317 words). No tool in the repository makes it, and it was not
made again this round. `walk-summary.json` is this round's walk.

**Trace (task item 4): not attempted.** 1,502 number words are left, and most of them sit behind the 000215 chain and
the ,X/,B jumps. A run of L07 SINTRAN on nd100x with a trace of segment 006 has not been checked for this machine
this round.

## 11. Round 8: labels for `*+d`, measured reasons for every no-form line, the not-reached list from the tool

Same text and same proof after each step: the whole text compiled by our npl and assembled by our mac at 026000,
every word compared. The probe sources, the real NPL-1896D's MAC text and its messages are in `probes-round11/`
(RG01-RG07, RH01-RH02, RJ01-RJ02, RK01-RK02; each compiled on the real NPL-1896D with tools/oracle/npl-oracle.sh).

**Step 1, the `*+d` lines.** The 1,007 lines of the start, by where the target word is (the text compiled with npl
--map and mac -S -n, each line's address and target):

| target | lines |
|---|---|
| inside the same SUBR (between SUBR and RBUS) | **0**: a word inside the routine's span always gets a label (words_to_mac) |
| the routine's own piece, after RBUS (its pool and local words, written as `INTEGER ARRAY D....` after the SUBR) | 109 |
| inside another routine's span | 721 |
| a data piece, or the words after another routine's span | 177 |

So no target of the same SUBR was left without a label. The 109 words after RBUS belong to the routine's own piece:
UNLQ's `LDA *+35`, `SUB I *+34`, `JMP I *+23` read 026103-026105, which stood as `INTEGER ARRAY D0020` after its RBUS.
disk-reverse (`post_targets`) now takes those words into the routine (up to the last word a P-relative operand of the
routine reads or jumps to; kind data where the walk reads them, else left to the flow) and proves the routine again.
The change is kept only when the routine is still proved and has fewer `*` lines: in 16 routines there was such a
word, 13 kept it. Not kept: RV12 051644 (the 125 words after its span gave 123 `*` number lines, 3 before), RV37 075643
and RV50 103313 (as many `*` lines as before). The words become pool literals (`A:=164635`) or local declarations
(`INTEGER L1:=-13146`) inside the SUBR.

The `*+d` lines left all name a word of another piece. Their reason is now written on the line (star_reason), from
the probes of round 5: a direct `JMP *+d` forward is "GO alone is killed at RBUS, word unfilled" (FE02, FE04); backward
"NPL writes JMP I (X" (SF01, FE06); every other instruction "no NPL form measured" (not probed: an instruction that is
not a jump into another SUBR's word).

**Step 2, the forms with no statement.** Measured on the real NPL-1896D:

| probe | NPL | real NPL-1896D |
|---|---|---|
| RG01 | `X:=0`, `T:=0`, `A:=0`, also inside `IF .. THEN` | `COPY DX`, `COPY DT`, `COPY DA`; no `SAx 0` |
| RG02, RG07 | `IF A=0 GO L1`, `IF A<0 GO L1`, `IF A>=0 GO L1`, `IF A><0 GO L1` | `JAZ L1`, `JAN L1`, `JAP L1`, `JAF L1`; no `SKP DA` (RG02 has 140 words before L1: still JAZ; whether MAC takes that distance was not checked) |
| RG03, RG04 | `L1: A:=2`, then `A:=L1` / `AD=:L1` | `ILL. OPERATION -L1-`: a code label is no variable |
| RG06 | `IF A NBIT 6 THEN A BZERO 5 FI`; `IF A><0 THEN A+1 FI` | `BSKP ZRO DA 60`, `JMP ,0001`, `BSET ZRO DA 50`; `JAZ` |
| RH01, RH02 | `DISP 171; INTEGER POINTER IP; PSID`: `T:=IP`, `A-IP`, `A+IP`, `0=:IP`, `T=:IP`, `A/\IP`, `X:=IP` | `LDT I,B IP`, `SUB I,B`, `ADD I,B`, `STZ I,B`, `STT I,B`, `AND I,B`, `LDX I,B`; 0 errors |
| RJ01, RJ02 | `SUBR AA,BB`: `GO AA`, `GO BB`, `IF A=0 GO AA` | `JMP I (AA`, `JMP I (,BB`, `SKP DA UEQ` + `JMP I (AA`: a GO to an entry of the own SUBR is never a direct JMP |
| RK01, RK02 | `*BLDN=12345` (or nothing), then `A:=BLDN`, `A=:BLDN` | `ILL. OPERATION -BLDN-`: a name given only as a MAC value cannot be read |

What changed:
1. npl-rev: `LDT/SUB/ADD/STZ/STT/AND I n,B` through a DISP INTEGER POINTER (RH01, RH02). Test in test_nplrev.c, seen
   failing first. 22 lines became statements.
2. npl-rev fault, found here: the SUBR line was cut at 63 characters (`char s[64]`), so MDLFI 106063 lost 9 of its 19
   names from the SUBR line, while npl-rev still treated them as names of the SUBR. Now the whole list is written; a
   list longer than a line (126 characters) is refused by name. Test seen failing first. With the full list, MDLFI's
   direct `JMP ILDWD`, `JMP NOVAL` are jumps to entries (RJ01: no NPL form).
3. Every `*` line the real compiler has no form for gets that reason, in disk-reverse (`noform_reason`, tests in
   test_disk_reverse.py, seen failing first):

| reason (as written on the line) | lines |
|---|---|
| reads or writes a code label: ILL. OPERATION (RG03 RG04) | 179 |
| indexed pointer: ILL. STATEMENT (SD02-SD05) | 77 |
| DISP pointer through X: ILL. OPERATION (SC01) | 57 |
| variable outside the segment: needs a declaration (a word); `*NAME=v` is ILL. OPERATION (RK01 RK02) | 56 |
| skips a `*` line: NPL writes a test only with the jump it skips (SB01 SE01) | 41 |
| `r:=0` is `COPY Dr`, not `SAr 0` (RG01) | 32 |
| direct jump to an entry of its own SUBR: NPL writes `JMP I (entry` (RJ01 RJ02) | 26 |
| a test of A against 0 before a direct jump is JAZ/JAN/JAP/JAF (RG02 RG07; `SKP DA` only before `JMP I (`, RJ01) | 10 |
| skip over one word that is no jump: NPL writes BSKP and JMP (RG06) | 12 |

"skips a `*` line" is read from the text, not probed: the word after the skip is itself a `*` line, and every NPL
test form measured writes the jump with the test (SB01, SE01). The 56 outside names: none of them is defined anywhere
in the text (checked).

| after step | npl errors | words equal | routines proved | routines all NPL | words as declarations | word as number | P-relative | no npl-rev statement | literal | outside value | `*` lines |
|---|---|---|---|---|---|---|---|---|---|---|---|
| end of round 7 | 0 | 54,272 of 54,272 | 448 | 99 | 23,311 | 1,502 | 1,007 | 624 | 197 | 100 | 3,597 |
| 1: words after RBUS into the routine | 0 | 54,272 of 54,272 | 448 | **101** | 23,194 | 1,502 | **922** | 639 | 216 | 106 | **3,552** |
| 2.1: LDT .. AND I,B | 0 | 54,272 of 54,272 | 448 | 101 | 23,194 | 1,502 | 922 | 617 (639 - 22, not a run of its own) | 216 | 106 | **3,530** |
| 2.2-2.3: reasons, SUBR line | 0 | 54,272 of 54,272 | 448 | 101 | 23,194 | 1,502 | 922 | **127** | 216 | 106 | 3,530 |

Step 1 moves 117 words from declarations after RBUS into the SUBRs. Literal (+19) and outside value (+6) go up there:
a pointer cell taken in becomes a pool literal (`JMP I (26301`) where it was a `*+d`. In step 2.2-2.3 the 490 lines
that leave "no npl-rev statement" keep their `*`; they now say why NPL cannot write them. The P-relative 922 by reason:
641 not a jump, 225 forward jumps, 56 backward jumps. Instructions in no probe output: 167 (unchanged).

**Step 3, walk-not-reached.txt is made by the tool.** `segment-walk.py --not-reached SEG.npl --npl NPL
--not-reached-out FILE` compiles the text (npl --map, mac -S -n), takes every line that is a number, and lists the runs
the walk does not reach, with the piece's name and the word in front (test in test_segment_walk.py, seen failing
first). Remade from this round's text: **1,442 words in 135 runs** (round 6's hand-made list: 3,317 in 230; the other
60 number words of the text are "code only if calls return" or data by the walk, so they are not in the list).

| word before the run | runs | words |
|---|---|---|
| a direct JMP in code | 41 | 515 |
| a far jump JMP I in code | 24 | 484 |
| a word not reached (a statement or declaration of the text) | 36 | 172 |
| a direct JMP, in code reached only if calls return | 6 | 135 |
| a data word | 23 | 102 |
| EXIT | 2 | 26 |
| a far jump JMP I, in code reached only if calls return | 2 | 7 |
| other code reached only if calls return | 1 | 1 |

Checks at the end:

| check | before | now |
|---|---|---|
| probe-set reverse (npl_rev_unit_tests) | 694 tried, 244 all NPL, 161 with `*`, 289 refused | the same; 600 checks, 0 failed |
| decompiler corpus U41-U45 / J, statements equal | 757 of 3196 / 545 of 3179 | **757 / 545** (decompile-corpus.py run again on a fresh corpus from npl_rev_units_tests) |
| walk (segment-walk.py) | browser check 0 differences | the same; walk.json byte-equal when run with this round's SEG.json as entries |

## 12. Round 12: data in another piece, IF .. GO to an outer IF's end, STD on an INTEGER

Every probe was compiled on the real NPL-1896D (tools/oracle/npl-oracle.sh). The ones marked "real MAC" were also
assembled by the real MAC (`ORACLE_MAC=1`; the `.mac-lst` file is its listing with its diagnostics). Sources, the real
compiler's MAC text and its messages are in `probes-round12/`. Our npl gives the same MAC text as the real compiler for
RL06, RM01, RM02, RM03, RM05, RN03, RN04 and RP04 (checked).

**The real sources first.** In the kernel sources (NDInsight SINTRAN NPL-SOURCE, NPL-SOURCE-2) shared data is declared
between SUBRs, outside every SUBR. There are 202 such declarations, e.g. 08-CDR1 `INTEGER ADDYEAR,ADDMONTH,PERIOD`, used
by name in 18-MRES-CDR3 (`ADDYEAR-1=:ADDYEAR`). Forward names are written `INTEGER NAME=?` (07-SINB-X `INTEGER ARRAY
TSLCOUNTA=?`; 5P-P2-MON60 `INTEGER 9FLRMSG=?` inside SUBR 5TOERS, defined later in the same SUBR).

**The measured form for data in another piece:**

| probe | NPL | real NPL-1896D |
|---|---|---|
| RL01, RL02 | `INTEGER G1:=5`, `INTEGER ARRAY GA`, `DOUBLE GD` before the first SUBR or between SUBRs; `A:=G1`, `A=:G1`, `MIN G1`, `AD=:GD`, `T:=GA(X)` | `LDA I (G1`, `STA I (G1`, `MIN I (G1`, `STD I (GD`, `LDT ,X I (GA`: **through a literal, never P-relative** |
| RL01, RL02 | `INTEGER POINTER GP` outside every SUBR; `A:=GP`, `A=:GP` | `ILL. OPERATION -GP-` |
| RL03 | a name used in a SUBR, declared only after its RBUS | `ILL. OPERATION` |
| RL04 | `INTEGER G4=?` before the SUBR, `INTEGER G4:=7` after RBUS | `LDA I (G4`: a literal again |
| RL05 | `INTEGER G5=?` outside, defined inside a later SUBR | the definition is killed at that SUBR's RBUS (`)KILL GS G5`) |
| RL06, RL07 | `INTEGER G6=?` inside SUBR S1, defined in S2 | `LDA G6` direct, `)KILL G6` at S1's RBUS: the real MAC then drops the newest reference (round 8 MAC rule), so one word stays unfilled; without `=?` ILL. OPERATION |
| **RM01, RM05, RN03** (real MAC: 0 diagnostics) | outside: `INTEGER G1:=5`, `DOUBLE GD`; in the SUBR: `INTEGER L1=G1`, `INTEGER POINTER P5=G5`, `DOUBLE LD=GD` | `L1=G1` before the SUBR, then **`LDA L1`, `STA L1`, `MIN L1`, `STZ L1`, `STD LD`, `LDA I P5`, `STA I P5`, `STZ I P5`, `STT I P5`, `ADD I P5`, `AND I P5`, `LDX I P5`, `MPY I P5`, `JPL I P5` (CALL P5)**, `)KILL L1 ...` at RBUS |
| RM02 (real MAC) | `INTEGER G4=?` outside, `INTEGER L4=G4` in the SUBR, G4 defined after RBUS | NPL 0 errors, but the real MAC: `ILL. USE OF COMMAND` at `L4=G4` (a forward equate) |
| RM03 | an alias of a name declared inside an earlier SUBR | `DOUBLE DEF` |
| RM04 | `INTEGER G1=?` inside a SUBR for an outside G1 | `ERROR IN DECL` |
| RN01, RN02 | an alias with an offset, `INTEGER L1=S1+1`, `INTEGER L2=GA+2`, or of a SUBR entry | `ERROR IN DECL` |
| RN04 | a name declared inside an earlier SUBR, used by its plain name | `ILL. OPERATION` (killed at RBUS) |

So NPL reaches a word of another piece directly only through a **local alias `INTEGER L=NAME` of a name declared outside
every SUBR, earlier in the text, at exactly that word** (no offset). A word of a later piece has no direct form, and
neither does a word inside another SUBR.

The 641 lines, by where the target word is (the text compiled with npl --map and mac -S -n):

| target | lines |
|---|---|
| later piece: a declaration inside a later SUBR | 412 first word, plus 22 + 9 statement words and 20 number words |
| later piece: a declaration outside every SUBR | 26 first word, 135 inside an array |
| earlier piece: a declaration outside every SUBR | 8 (7 with a probed instruction, 1 `JPC`) |
| earlier piece: inside a SUBR | 9 |

**Step 1, `alias_earlier_words` (disk-reverse).** For every `*OP *-d` line in a SUBR whose target is a word of an
earlier declaration outside every SUBR, the declaration is split so that the word starts a declaration of its own. The
SUBR gets `INTEGER Dn=NAME` (or `INTEGER POINTER Dn=NAME` for an `I` form), and the line becomes the statement the probe
gave. Only the instructions in the probes above are used. The change is kept only if the whole text still gives every
word and npl reports no error. **7 lines became statements:** 033547 `STA I`, 033561 `LDA I` (into D0156), 122700 `STA`,
122701 `STT I`, 122702 `STZ I`, 122710 `STZ` (into D1372), 050406 `STZ` (GNAMT). Left: 050403 `JPC` (a jump, no
alias probe). The other lines now give their reason by direction: "word of a later piece: NPL has no direct form
(RL03 RL04 RL06; MAC refuses a forward alias, RM02)" 624, "word of an earlier piece that is no declaration outside every
SUBR, or an instruction no alias probe holds" 10. Test in test_disk_reverse.py, seen failing first.

**Step 2, the no-statement lines.**
1. SPACI's `JAZ L6` (the README's GUESS). Probe RP04, the same shape as SPACI: `IF A=0 GO L6` inside two IFs whose
   ends are L6's word gives `JAZ L6`, with `,0005=*`, `,0001=*`, `L6=*` at one word. 0 errors, real MAC 0 diagnostics.
   So the cause was in npl-rev, not in the routine's shape. npl-rev refused IF .. GO to the end label of ANY open block
   (rule J17 ICHAI). Now only the innermost open block's end counts. For an outer block's end it writes IF .. GO, and
   the label after the FIs (`star_labs`). Test in test_nplrev.c, seen failing first. The round-8 test for RV1 026706,
   which expected `*JAP L2`, now gets `IF A>=0 GO L2` (JAP is `IF A>=0 GO`, RG07), and the label is still written; the
   test was changed to that. **17 lines became statements, 4 more routines all NPL.**
2. `STD Ln` on a local INTEGER. Probe RP01: `AD=:L1` and `AD:=L1` with L1 INTEGER are `ILL. OPERATION`; with L2 DOUBLE,
   `STD L2`. The 6 such lines now carry that reason (`NOFORM_DOUBLE_ON_INTEGER`, test seen failing first). The other 8
   `STD Ln` name a label the SUBR does not declare INTEGER. They were not probed.
3. RG02's 140-word `JAZ`: the real MAC refuses it. Real NPL-1896D 0 errors, but the real MAC prints
   `POSSIBLE FAULT 000001` to `000004` at 000221: 4 diagnostics (`probes-round12/RG02.mac-lst`). So NPL writes a JAZ
   whose distance MAC cannot assemble. The real NPL is not checked for this.

Not done this round: BSET / BSET ONE 0 (14; the real sources write these as MAC lines, e.g. 07-SINB-X
`*BSET ZRO 0; STA D5,X; BSET ONE 0`, but no NPL form was probed), the SKP lines, RADD, and the 216 literals.

| after step | npl errors | words equal | routines proved | routines all NPL | P-relative other (forward / backward) | no npl-rev statement | literal | `*` lines |
|---|---|---|---|---|---|---|---|---|
| end of round 8 | 0 | 54,272 of 54,272 | 448 | 101 | 641 | 127 | 216 | 3,530 |
| 1: local alias to an earlier outside declaration | 0 | 54,272 of 54,272 | 448 | 101 | 634 (624 / 10) | 127 | 216 | **3,523** |
| 2.1: IF .. GO to an outer IF's end (RP04) | 0 | 54,272 of 54,272 | 448 | **105** | 634 | **110** | 216 | **3,503** |
| 2.2: STD on an INTEGER, reason (RP01) | 0 | 54,272 of 54,272 | 448 | 105 | 634 | **104** | 216 | 3,503 |

Words written as numbers stay 1,502; `walk-not-reached.txt` was not remade (no number word changed).

Checks at the end:

| check | before | now |
|---|---|---|
| probe-set reverse (npl_rev_unit_tests) | 694 tried, 244 all NPL, 161 with `*`, 289 refused | the same; 602 checks, 0 failed |
| decompiler corpus U41-U45 / J, statements equal | 757 of 3196 / 545 of 3179 | **757 / 545** (fresh corpus from npl_rev_units_tests, decompile-corpus.py) |
| test_disk_reverse.py | | 0 failed |
| fresh Release build, ctest -R 'npl|mac' | 14 of 14 passed |\|mac' | | 14 of 14 passed |
| nplrev.c, test_nplrev.c with MinGW -O3 -Werror | | clean |

## 13. Round 13: bit 0 of the zero register, literals measured, pieces joined into one SUBR

Every probe was compiled on the real NPL-1896D (tools/oracle/npl-oracle.sh, one boot per probe set). The sources, the
real compiler's MAC text and its messages are in `probes-round13/`. Our npl gives the same MAC text for LQ01-LQ07. It
differs on BS01 and BS02 (below).

| probe | NPL | real NPL-1896D |
|---|---|---|
| BS01, BS02 | `0 BZERO "0"`, `0 BONE "0"`, `0 BONE 1`, `0 BZERO 1` | `BSET ZRO 0`, `BSET ONE 0`, `BSET ONE 10`, `BSET ZRO 10` |
| BS01, BS02 | `0 BZERO 0`, `0 BONE 0` (the 0 not quoted) | `ILL. OPERATION -BZERO-` / `-BONE-`. **Our npl accepts them and writes BSET ZRO 0 / BSET ONE 0: a fault in our compiler** (src/npl/compiler/expr.inc, "0 BZERO 0" with zero_primary), not fixed in this round |
| LQ01 | `*RTRE=27`: `A:="RTRE"`, `X:=`, `T:=`, `A+"RTRE"`, `A-"RTRE"` | `LDA (RTRE`, `LDX (RTRE`, `LDT (RTRE`, `ADD (RTRE`, `SUB (RTRE`: a pool literal of the name's value |
| LQ01 | `A:="27"`, `A:="177662"` | `SAA 27`, `SAA 177662`: a quoted number is never a pool literal (the second is a value SAA cannot hold; our npl writes the same) |
| LQ01 | `*SPUSH=3752`, `CALL SPUSH` | `JPL I (SPUSH`, no `)KILL` |
| LQ02, LQ04 | `*ASTCK=147417`: `AD=:ASTCK`, `AD:=ASTCK`, `A:=ASTCK`, `X:=ASTCK`, `AD=:"ASTCK"`, `A=:"ASTCK"` | `ILL. OPERATION -ASTCK-` each; `A:="ASTCK"` is `LDA (ASTCK` (no I) |
| LQ03 | `*SPUSH=3752`: `GO SPUSH` / `GO FAR SPUSH` | `JMP SPUSH` (direct) / `JMP I (SPUSH`; both then `)KILL SPUSH` at RBUS |
| LQ05 | `A:="0+27"`, `A:="27+0"`; `X:="RTRE+0"`, `A:="RTRE-1"` | `SAA 27` both; `LDX (RTRE+0`, `LDA (RTRE-1` |
| LQ06, LQ07 | `CALL AA`, `CALL AB`, `GO FAR AA` to the entries of a SUBR AA,AB that comes earlier (LQ06) or LATER (LQ07) | `JPL I (AA`, `JPL I (AB`, `JMP I (AA` in both, no `)KILL`, 0 errors |

**Step 1, BSET with no D field (npl-rev).** `BSET` (our decoder's text for BSET ZRO 0) is now `0 BZERO "0"`, and
`BSET ONE 0` is now `0 BONE "0"`, as BS01 gives. The real sources write the same (NDInsight NPL-SOURCE
MP-P2-DISK-START `0 BZERO "0"` ... `0 BONE "0"`). Test in test_nplrev.c, seen failing first. **14 lines became
statements, 1 more routine all NPL.** `BSET BAC` / `BSET BCM` (5 lines) were not probed: the manual has no form for
them, and the real sources write them only as MAC lines (`*BSET BCM SSK`).

**Step 2, the literals: measured, not coded yet.** The 216 lines by what the literal holds:

| kind | lines | measured form | what is open |
|---|---|---|---|
| `JPL I` / `JMP I` to a SUBR entry of this text | about 45 | `CALL NAME` / `GO FAR NAME`, earlier or later in the text (LQ06, LQ07; SF01) | disk-reverse names the value only when the browser gives the routine exactly one name; the text's own piece name is not used for it yet |
| `JPL I` to a resident routine with 2 or more names in the symbol lists (SPUSH 003752: EMCOM / SPUSH) | about 67 | `CALL NAME` with `*NAME=v` (LQ01) | which name: the words are the same for each. The count of uses in the real sources is a possible rule (SPUSH 1, EMCOM 0; ESCOF 2, FCPUN 2 is a tie) |
| `STD I (147417` (the frame entry), `STA/LDA/LDX/LDT I` to a word with no declared variable | 32 + about 20 | none: `AD=:NAME`, `A:=NAME`, `AD=:"NAME"` are `ILL. OPERATION` (LQ02, LQ04; RK01). The real source writes the frame entry as the MAC macro FENTR, `STD I (ASTCK; ... JPL I (SPUSH` (NPL-SOURCE-2 05-SSCOM) | this is the reason to give these lines |
| `LDA/LDX/LDT/ADD (n` with no I, n a small resident value with 27-250 names | about 20 | `A:="NAME"` with `*NAME=n` (LQ01, LQ05); `A:="n"` is SAA (LQ01) | the words do not say which name |
| an indirect literal to a word inside a data piece | about 12 | RL01 (earlier, through the declared name) and RL04 (later, `INTEGER G=?` before the SUBR) | the declaration must be split at the word |

**Step 3, pieces joined into one SUBR (`--join-forward`, disk-reverse `join_forward_pieces`).** The reason is in
`npl-forward-data-references-2026-12-21.md`: in the real kernel sources a forward P-relative word always lies inside
its own SUBR. Each routine piece whose code reaches a later piece (`forward_join_end`, at most 8 pieces on) is tried
as ONE routine through that piece. The other routine pieces become entry points (their symbol-list labels). The data
pieces' words are left to the flow: a run the code reads or writes becomes local declarations. npl-rev already writes
a forward local as `INTEGER Dn=?` at the top, defined at its word, as the real 5TOERS does (FD01). A join is kept only
when the joined routine is proved and has fewer `*` lines than its parts proved alone. Joins run again until none is
added. The first test, FD01 (5TOERS 026100-026113: the stores reach the data piece, the `JPL I` reaches the pool word
026113, so the join runs through the last piece), failed first. The entries are made as the segment loop makes them:
SETTF 106043 joined with 23 labels, and npl-rev refused its SUBR line (over 126 characters), so that join is not kept.

Result: **80 joins of 202 pieces into one SUBR each**. Of the 624 forward data lines, **465 are gone** (159 left).
Forward jumps went from 225 to 17. 22 joins were refused (`joins_refused` in 006-S3FS.json): 17 with as many or more
`*` lines joined, 3 because the SUBR line was too long, 2 because the joined proof differed in one word.

| after step | npl errors | words equal | routines proved | routines all NPL | `*` lines | forward data / forward jump | literal | no npl-rev statement |
|---|---|---|---|---|---|---|---|---|
| end of round 12 | 0 | 54,272 of 54,272 | 448 of 448 | 105 | 3,503 | 624 / 225 | 216 | 104 |
| 1: `0 BZERO "0"`, `0 BONE "0"` (BS01) | 0 | 54,272 of 54,272 | 448 of 448 | **106** | **3,489** | 624 / 225 | 216 | **90** |
| 3: `--join-forward` | 0 | 54,272 of 54,272 | **335 of 335** | 104 | **2,673** | **159 / 17** | 220 | 94 |

Words written as numbers 1,502 -> 1,412. Jumps into an earlier piece 56 -> 7. `*` lines that skip a `*` line 41 -> 16.
Outside value lines 106 -> 120. Code-label lines 179 -> 184. The routine count falls because joined pieces are one
routine now. 104 routines are all NPL, against 106 before the join: some joins put an all-NPL piece into a SUBR with
`*` lines. `walk-not-reached.txt` was not made again.

Command: as in the header, with `--join-forward` added.

Checks at the end:

| check | before | now |
|---|---|---|
| probe-set reverse (npl_rev_unit_tests) | 694 tried, 244 all NPL, 161 with `*`, 289 refused | 727 tried, **244 all NPL**, 182 with `*`, 301 refused; 625 checks, 0 failed. More probes are tried than in round 12 because of new BZ probes and a MANIFEST change in the checkout. They are not part of this round, and they are not committed |
| decompiler corpus U41-U45 / J, statements equal | 757 of 3196 / 545 of 3179 | **757 / 545** (fresh corpus from npl_rev_units_tests, decompile-corpus.py) |
| test_disk_reverse.py | | 0 failed |
| fresh Release build, ctest -R 'npl|mac' | 14 of 14 passed |\|mac' | | 14 of 14 passed |
| nplrev.c, test_nplrev.c with MinGW -O3 -Werror | | clean |

## 14. Round 14: bit 0 written "0", the literals named or given their reason, SUBR line measured

Probes compiled on the real NPL-1896D (tools/oracle/npl-oracle.sh --batch, one boot); sources, MAC text and console
text in `probes-round14/`.

| probe | NPL | real NPL-1896D |
|---|---|---|
| LC01, LC02 | `INTEGER ARRAY DA:=(1,2)` before the SUBR, then `CALL DA` / `GO FAR DA` | `ERROR IN JUMP` |
| SK01-SK08 | `IF D=0`, `A=T`, `T>=A`, `A><T`, `X=0`, `D><0`, `A<T`, `T>A` `GO S` | `SKP DD UEQ`, `SKP ST DA UEQ`, `SKP SA DT LST`, `SKP ST DA EQL`, `SKP DX UEQ`, `SKP DD EQL`, `SKP ST DA GRE`, `SKP ST DA GRE` (T>A is turned round to A<T), each then `JMP I (S` |
| SL01, SL02 | `SUBR AA,AB,` with `AC` (or `  AC;`) on the next line | `ILL. ELEM -AB-`: a SUBR line does not go on to the next line. The real sources under NDInsight SINTRAN/NPL-SOURCE do write `SUBR A,B,` + next line (3 places); those are not compiled by this NPL |
| SL03 | one SUBR line of 148 characters | `TOO LONG INPUT LINE` after 126 characters, the rest read as the next line (`ILL. STATEMENT`) |

**Step 0, the start of this round.** The committed text of round 13 no longer compiles with today's npl: it holds
`A:=D27 BONE 0=:D27`, `D:=0 BONE 0` and 2 more, which our npl refuses since 6f6cae085 (real NPL-1896D BZ25, BZ37:
the plain 0 after BONE/BZERO is ILL. OPERATION on every register; BZ51 `V BZERO "0"` gives `BSET ZRO DT 0`). npl-rev
now writes `R BONE "0"` / `R BZERO "0"` for bit 0 (test in test_nplrev.c, seen failing first). Made again with the
command of the header plus `--walk walk.json --walk-code code --join-forward` (walk.json from segment-walk.py with the
round-13 JSON as entries). One join (157415-160067) is now refused, one word differs (below).

**Step 1, the literals.**
- A `JPL I` / `JMP I` literal whose value is an entry of the whole text is that SUBR name, earlier or later in the
  text (`CALL NAME` / `GO FAR NAME`, LQ06 LQ07). disk-reverse `words_to_mac(text_entries=)`, the map of every routine
  entry of the text (`entry_at`). Tests in test_disk_reverse.py, seen failing first.
- A value outside the segment with several names: the name the real sources (NDInsight `SINTRAN/`, new option
  `--sources`) write most often as `CALL NAME`, `GO FAR NAME`, `JPL I (NAME` or `JMP I (NAME` (`source_call_counts`,
  `pick_by_count`). A tie or no use keeps the number. Picked: SPUSH (EMCOM 0, SPUSH 4), XLOCK (45 against LOCK 5),
  UNLOC (3 against XUNLO 0), ESCON (18 / RRPOO 0), ESCOF (5 / FCPUN 2 / KABAC 0), M1MEX (4 / MTOMA 0), GET0 (154).
  Not picked: COPYT/S1732, COPYF/S1734, ER126/ERRFA/GSGFP (no use).
- Every literal line left carries its measured reason (`literal_reason`).

| literal line, by reason | lines |
|---|---|
| word inside another SUBR, no entry there (RN04 RM03; `*NAME=v` ILL. OPERATION, LQ02 LQ04); 33 of them `STD I (147417` | 70 |
| direct literal: `A:="n"` is SAA n, the pool form needs a name the words do not give (LQ01 LQ05) | 31 |
| word inside a data declaration: needs the declaration cut at the word (RL01 RL04); **open** | 7 |
| call or far jump to a word the text declares as data (LC01 LC02) | 6 |
| several names, the sources call none more than the others | 4 |
| indirect to a word with no declaration (LQ02 LQ04) | 2 |

**Step 2, joins.** A SUBR's entry list cannot continue onto the next line and is cut at 126 characters (SL01-SL03),
so the 3 joins at 106043 (23 entries) stay refused. Each join's proof now has its own work folder
(`j/<first>-<last>/`), as the parts alone start at the same address and overwrote it. The word that differs in
157415-160067 (word 215 at 157744, ours 124000, image 124060) was found: npl-rev reads `JMP ,0066` as the OD of a DO
and drops the label `,0076` that follows it, but a `JMP ,0076` inside the loop is written `GO L76`; the text names a
label it never defines, and our mac assembled `JMP L76` as 124000 without refusing the line (**not checked whether our
mac gave a diagnostic; to look at in src/mac**). A test for it was not made to fail in a small case in this round; the
fix in npl-rev (write the label after OD when a jump names it) is open. The 2 other one-word joins (135075, 172646)
and the 17 "no fewer * lines" joins were not looked at. Joins over more than 8 pieces were not tried.

**Step 3, no-statement lines.** The SKP lines whose next line is a label or `FI` (16) now have the reason "the word
after the skip is also a jump target: NPL writes a test and its jump as one statement" (SK01-SK08). RADD forms,
`STD Ln`, `BSET BAC` / `BSET BCM` were not probed. The real sources write `BSET BCM` only as MAC lines.

| after step | npl errors | words equal | routines proved | routines all NPL | `*` lines | literal | no npl-rev statement |
|---|---|---|---|---|---|---|---|
| end of round 13 (as committed) | 0 | 54,272 of 54,272 | 335 of 335 | 104 | 2,673 | 220 | 94 |
| 0: today's npl, `BONE "0"` | 0 | 54,272 of 54,272 | 336 of 336 | 104 | 2,681 | 220 | 94 |
| 1a: text entries named | 0 | 54,272 of 54,272 | 336 of 336 | 104 | 2,647 | 183 | 95 |
| 1b: names by source calls | 0 | 54,272 of 54,272 | 336 of 336 | 104 | **2,590** | **120** | 95 |
| 1c + 3: literal reasons; SKP before a target | 0 | 54,272 of 54,272 | 336 of 336 | 104 | 2,590 | 120, each with its reason | **79** |

Outside value lines 120 -> 123 (1a) -> 130 (1b): one `*NAME=v` line per name used. Forward data lines 161, forward jumps 17.

**Step 4.** walk-not-reached.txt made again with segment-walk.py --not-reached from this text: **1,357 words in 117
runs** (1,442 in 135 before).

Checks at the end:

| check | result |
|---|---|
| probe-set reverse (npl_rev_unit_tests) | 727 tried, **244 all NPL**, 182 with `*`, 301 refused; 627 checks, 0 failed |
| test_disk_reverse.py | 0 failed |
| fresh Release build, ctest -R 'npl|mac' | 14 of 14 passed |\|mac' | 14 of 14 passed |
| nplrev.c, test_nplrev.c with MinGW -O3 -Werror | clean |
| decompiler corpus U41-U45 / J | **not run this round** (time cap) |

## 15. Round 15: the end label of a DO, a POINTER in a test, RADD with a carry, the refused joins explained

Probes compiled on the real NPL-1896D (tools/oracle/npl-oracle.sh --batch, one boot); sources, MAC text and console
text in `probes-round15/`.

| probe | NPL | real NPL-1896D |
|---|---|---|
| PT01 | `INTEGER POINTER L1`, `IF A="L1" THEN` | `LDT L1`, `SKP ST DA EQL` (the quoted name is the plain load) |
| RA01, RA07 | `X+A+1`, `X+D+1` | `RADD SA DX AD1`, `RADD SD DX AD1` |
| RA02, RA03 | `T+A+C`, `A+T+C` | `RADD SA DT ADC`, `RADD ST DA ADC` |
| RA04, RA05 | `X+0+1`, `A+0+1` | `RADD DX AD1`, `RADD DA AD1`. **Our npl differs**: `RADD DX` then `AAX 1` (src/npl/compiler not touched this round) |
| RA06 | `T+0-1` | `RADD DT`, `AAT 177777` |
| RA08 | `A+C` | `ILL. OPERATION -C-` |
| BS01 | `TAD:=-TAD` | `ILL. OPERATION -TAD-` |
| BS02 | `T BCM 3` | `ILL. ELEM -,BCM-` |
| ST01 | `DOUBLE DV=?` local, `AD=:DV` | `STD DV` |
| ST02 | `AD=:L1`, L1 a code label | `ILL. OPERATION -L1-` (as RG03) |
| ST03, ST04 | `INTEGER POINTER P`, `AD=:"P"` / `AD:="P"` | `DOUBLE DEF`, `ERROR IN DATA EXPR -P-`. **Not a valid probe**: P is a register name in NPL. To probe again with another name |
| RL07 | `INTEGER G7=?` before the SUBR, `A*G7`, `A-G7`, `A=:G7`; `INTEGER G7:=5` after RBUS behind an `INTEGER ARRAY` | `MPY I (G7`, `SUB I (G7`, `STA I (G7` |

**Step 0, the start of this round.** Made again with the command of round 14 (`--walk walk.json --walk-code code
--join-forward --sources`); walk.json from segment-walk.py with the round-14 JSON as entries. This gives 2,588 `*`
lines, not 2,590: join 157415-160067 now proves (the walk changed the layout and the OD case below no longer arises
there).

**Step 1, npl-rev: the end label of a DO.** A jump to the word after the jump back was taken as the jump of an ELSE
(`JMP` right before the label of an IF named earlier), so the jump back was read as OD. OD writes the end label with no
name, and the jump inside was written `GO L76` (a label the text lacks; our mac gave JMP 0 and no diagnostic) or as an
ELSE whose FI sits one word too early. NPL's ELSE jumps to its FI, which inside a DO is the word of the jump back,
never the word after it. So the end label of a DO now takes only tests (`words_refs_are_tests`, `else_ok` 0); else the
labels are user labels and are written. Two tests in test_nplrev.c, both failed first (cut down from the shape of the
157415 join: `GO L76` with no `L76:`, and the ELSE one word early). Note: npl-rev's own round trip said "the same MAC
text" for the faulty text; only the words show it.

**Step 1b, a POINTER local in a test.** Join 135075-135301 differed in word 86: `IF A=L27` with `INTEGER POINTER L27`
is `LDT I L27`, the words have `LDT L27`. npl-rev now writes the plain load of a POINTER in a test as `"L27"` (PT01).
Test in test_nplrev.c (the old text was seen to give different words). Join 172646-173103 proved after step 1 with no
change of its own.

**Step 2, the 17 joins refused for "no fewer `*` lines".** Looked at each joined text:

| joins | `*` joined / alone | why |
|---|---|---|
| 041266, 054130, 054741, 123525, 125510, 126176, 142574, 144265, 147516, 165567, 171627 | equal (3 to 30) | the `*` lines of the joined text have other reasons (indexed pointers `STD I ,B ,X`, `LDA I n,X`, literals to outside values, MON, STD on a local); the forward words the join was for were already no `*` line alone. The join gains nothing |
| 041732 | 24 / 23 | as above, one more literal line inside the join |
| 052306, 052663, 073102, 077542 | 108/14, 97/16, 114/109, 53/49 | the words between the routine's jump and its forward target are data or not reached: alone they are declarations of a data piece (no `*`), inside one SUBR they are `*n` number lines |
| 140176 | 22 / 13 | as above, plus `JMP (141000` literal jumps into a word the joined text declares as data |

So the rule (keep a join only with fewer `*` lines) stays; nothing measured says these pieces were one SUBR.
`--join-max N` (new option, default 8) with 64 gives the same text, word for word: no routine piece reaches a piece
9 to 64 pieces on. The 115 forward data lines and 17 forward jumps left are not in a join that is tried; not analysed
one by one.

**Step 3, the 7 literals inside a data declaration: not done.** All 7 are in FCSTA/INIQ/RELQ (026000), to 165111,
165116, 165117 (twice), 165120, 165121, 164643. RL07 measured the form: `INTEGER G=?` before the SUBR and `A=:G`,
`A*G`, `A-G` give `STA I (G`, `MPY I (G`, `SUB I (G`. An ARRAY name cannot stand for a word (`A:=GA` is ILL. ELEM, RL01),
so the declaration must be cut before AND after the word (a one-word `INTEGER G:=v`). disk-reverse has no forward
outside declaration yet; open.

**Step 4, no-statement lines.** npl-rev writes `y+x+1` / `y+x+C` for `RADD AD1/ADC Sx Dy` (RA01-RA03, RA07; test
failed first). `RADD AD1 Dr` with no source stays a `*` line: our npl compiles `X+0+1` differently from the real
compiler (RA04 RA05). New measured reasons in disk-reverse (test_disk_reverse.py, failed first): BSET BAC / BCM (BS02),
RADD with no source (RA04 RA05). `STD Ln` on an INTEGER POINTER local: the probe was not valid (ST03 ST04), stays "no
statement".

| after step | npl errors | words equal | routines proved | routines all NPL | joins | `*` lines | later piece (data / jump) | no npl-rev statement |
|---|---|---|---|---|---|---|---|---|
| end of round 14 (as committed) | 0 | 54,272 of 54,272 | 336 of 336 | 104 | 80 | 2,590 | 161 / 17 | 79 |
| 0: today's walk | 0 | 54,272 of 54,272 | 335 of 335 | 104 | 80 | 2,588 | 157 / 17 | 79 |
| 1: end label of a DO | 0 | 54,272 of 54,272 | 335 of 335 | 104 | 81 (+172646) | 2,559 | 124 / 17 | 81 |
| 1b: POINTER in a test | 0 | 54,272 of 54,272 | 334 of 334 | 103 | 82 (+135075) | 2,556 | 115 / 17 | 84 |
| 2: `--join-max 64` | 0 | the same text as 1b | | | | | | |
| 4: RADD forms, BSET/RADD reasons | 0 | 54,272 of 54,272 | 334 of 334 | 104 | 82 | **2,554** | 115 / 17 | **69** (+5 BSET BAC/BCM, +8 RADD no source) |

Routines fall by one with each join (two pieces become one SUBR).

Checks at the end:

| check | result |
|---|---|
| probe-set reverse (npl_rev_unit_tests) | 735 tried, **244 all NPL**, 182 with `*`, 309 refused (727 tried / 301 refused at the start of the round: the probe folder holds 8 more probes now, not from this round); 635 checks, 0 failed |
| test_disk_reverse.py | 0 failed |
| decompiler corpus U41-U45 / J, statements equal | 757 of 3196 / 545 of 3179 (fresh corpus from npl_rev_units_tests, decompile-corpus.py) |
| fresh Release build, ctest -R 'npl|mac' | 14 of 14 passed |\|mac' | 14 of 14 passed |
| nplrev.c, test_nplrev.c with MinGW -O3 -Werror | clean |

## 16. Round 16: forward literals named, STD on a POINTER local, RADD with no source, instructions with no element

Probes compiled on the real NPL-1896D (tools/oracle/npl-oracle.sh --batch, one boot per set); sources, MAC text and
console text in `probes-round16/`.

| probe | NPL | real NPL-1896D |
|---|---|---|
| ST05, ST06, ST07 | `INTEGER POINTER QP=?` local, `AD=:"QP"` / `AD:="QP"` / `AD=:QP` | `ILL. OPERATION -QP-` each |
| ST08 | the same local, `A:="QP"`, `A=:"QP"` | `LDA QP`, `STA QP` |
| MO01 | `MON 2` | `ILL. ELEM -MON-` |
| IO01, IO02 | `ION`, `IOF` | `ILL. ELEM -,ION-`, `ILL. ELEM -,IOF-` |
| BY01, BY02 | `SBYT`, `LBYT` | `ILL. ELEM -SBYT-`, `ILL. ELEM -LBYT-` |

Made with the command of round 15 (walk.json from segment-walk.py with the round-14 JSON, e113e5f63, as entries); step 0
gives round 15's text again, byte for byte (2,554). Made with the round-15 JSON as entries, the walk gives 2,552
instead (a later run should make the walk from the current JSON; not done here, so the counts stay comparable).

**Step 1, the 7 literals in FCSTA/INIQ/RELQ (026000).** disk-reverse `forward_literal_words`: an `*OP I (n` line inside
a SUBR whose n is a word of a LATER declaration outside every SUBR becomes `A=:G`, `A*G`, `A-G` (RL07), `A:=G`, `MIN G`
(RL04); the declaration is cut before and after the word (a one-word `INTEGER G:=v`, an ARRAY name is no word, RL01), and
`INTEGER G=?` is written in front of the first SUBR that uses it. Kept only when the whole text gives every word. Test
in test_disk_reverse.py, failed first. A converted line and a `*` line that share one pool word would give two pool
words; the proof refuses that (seen in the test, not in the segment).

**Step 2, STD on an INTEGER POINTER local.** ST05-ST07 (name QP, no register): no form. The 11 `STD Ln` lines on an
INTEGER POINTER local get that reason (test failed first).

**Step 3, the 115 forward data lines and 17 forward jumps,** sorted by what the words show (target word, its piece):

| target | lines |
|---|---|
| a word inside a later data piece | 59 |
| the first word of a later data piece | 7 |
| a word inside a later routine piece (its local or pool word, no entry) | 49 |
| a jump to a later routine piece's first word (an entry) | 10 |
| a jump inside a later routine piece | 4 |
| a jump into a later data piece | 3 |

By join: 82 lines are in a join refused for "no fewer `*` lines" (as round 15), 18 in a join whose target lies past it,
32 in pieces where no join is tried (their routine's words after its span, e.g. GPAGE 076622-076630, RV7 076012, RV1
052042-052044). None of the kinds has a measured NPL form outside one SUBR: a direct P-relative word of a later
declaration is RL03/RL04/RM02, a later SUBR's word RN04/RM03, a GO to a later SUBR FE02/FE04. Tried: taking a
routine's words after its span again while its taken code reads further (GPAGE): the text came out the same (2,547),
so the change was taken out. No count changes in this step.

**Step 3b, RADD with no source** (our npl since c506e8f6f writes `X+0+1` as `RADD DX AD1`, RQ01-RQ58): npl-rev writes
`RADD AD1 Dr` / `RADD ADC Dr` as `r+0+1` / `r+0+C` (D+1 and L+1 keep their form). Test in test_nplrev.c failed first.

**Step 4, the biggest groups.** Breakdown at the start of step 4 (2,539): word as number 1,418; code label 185; outside
value 130; later piece 115; indexed pointer 77; MON 71; word inside another SUBR 70; outside variable 58; no npl-rev
statement 58; DISP pointer through X 57; r:=0 32; SBYT 17; jump into a later piece 17; SKP before a target 16; own
entry 14; LBYT 13; rest 1 to 13 each. The groups above 30 all had a measured reason except MON, so MON, ION, IOF,
SBYT, LBYT were probed (MO01, IO01, IO02, BY01, BY02: ILL. ELEM each). The real kernel sources write them as MAC lines
(NDInsight NPL-SOURCE and NPL-SOURCE-2: `*MON 2`, `*IOF`, `*ION` 787 times, `*SBYT` 117, `*LBYT` 126). 113 lines now
have that measured reason instead of "in no probe output" (test failed first). The 1,418 number words need the
emulator trace (Next 4).

| after step | npl errors | words equal | routines proved | routines all NPL | joins | `*` lines | later piece (data / jump) | no npl-rev statement | no element measured |
|---|---|---|---|---|---|---|---|---|---|
| end of round 15 (as committed) | 0 | 54,272 of 54,272 | 334 of 334 | 104 | 82 | 2,554 | 115 / 17 | 69 | |
| 0: round 15's command again | 0 | the same text, byte for byte | | | | 2,554 | | | |
| 1: forward literals | 0 | 54,272 of 54,272 | 334 of 334 | 104 | 82 | **2,547** | 115 / 17 | 69 | |
| 2: STD on a POINTER local | 0 | 54,272 of 54,272 | 334 of 334 | 104 | 82 | 2,547 | 115 / 17 | **58** | |
| 3: forward lines sorted | | no change | | | | | | | |
| 3b: RADD with no source | 0 | 54,272 of 54,272 | 334 of 334 | 104 | 82 | **2,539** | 115 / 17 | 58 | |
| 4: MON/ION/IOF/SBYT/LBYT | 0 | 54,272 of 54,272 | 334 of 334 | 104 | 82 | 2,539 | 115 / 17 | 58 | **113** |

Checks at the end:

| check | result |
|---|---|
| probe-set reverse (npl_rev_unit_tests) | 787 tried, **244 all NPL**, 182 with `*`, 361 refused (52 more tried and refused than round 15: the RQ probes of c506e8f6f); 635 checks, 0 failed |
| test_disk_reverse.py | 0 failed |
| decompiler corpus U41-U45 / J, statements equal | 757 of 3196 / 545 of 3179 (fresh corpus from npl_rev_units_tests, decompile-corpus.py) |
| fresh Release build, ctest -R 'npl|mac' | 14 of 14 passed |\|mac' | 14 of 14 passed |
| nplrev.c, test_nplrev.c with MinGW -O3 -Werror | clean |

## 17. Round 17: code labels that were data, the text after CALL OUTRC, the trace as entries, r:="0"

Made with the command of round 16 (`--walk walk.json --walk-code code --join-forward --sources <NDInsight>/SINTRAN`); the
walk from segment-walk.py with the round-14 JSON (e113e5f63) as entries, as in round 16. Step 0 gives round 16's text
again, byte for byte (2,539). Probes in `probes-round17/` (real NPL-1896D, tools/oracle/npl-oracle.sh --batch).

**Step 1, the 185 code-label lines.** Each line's address was found in our listing and compared with the walk:
104 lines lie in code the walk reaches, 50 in words the walk does not reach, 27 in words reached only "if calls return".
What the words are:
- **The literal pool after CALL RET.** 006-S3FS 026556 is `JPL I (RET` (resident 010341, which sets level 20's P with
  `IRW 20 DP` and does not come back to L). The browser goes on at P+1 after every call, so the pool 026557-026571 (read
  by LDA/LDT/STZ/JPL I of 026446) was code with labels, and every read of it a code-label line. The real sources write
  `CALL RET` as the last statement before RBUS (RP-P2-PIOC 114056, 25-PIT3-PIT0-CODE 131504). disk-reverse now makes a
  word data when the browser lists it as code but our walk reads it as data and reaches it as code only by assuming
  that a call returns (class "both if calls return") or never reaches it (class "data") (`WALK_DATA_OVER_CODE`). The
  flow inside a routine does not go on after a JPL when the next word is listed data. A routine whose proof fails with
  this falls back to its old lines. Test in test_disk_reverse.py.
- **The text after CALL OUTRC.** OUTRC (040730) opens a frame. It reads the word at its return address (`LDX 4,B`,
  `LDA ,X 0`) and prints its two bytes, counting `MIN 4,B` per word. When a byte equals 047 (`'`), it goes out through
  `MIN 4,B` and SPOP. So the text after the call ends at the first word that holds `'`, and the call returns to the
  word after that one. Examples: 7LOGG 031461 `$$Error in File System monitor call no. '`, 042101 ` ADDRESS OUT OF
  RANGE$'`, WHEFI 125231 ` SPOOLING FILE IN USE'`. segment-walk.py `text_end` reads this shape from the called code
  (frame entry, the read through word 4, SAT n before SKP DA UEQ ST, a JMP to MIN 4,B and a far jump to SPOP, two such
  exits with the same n). Only OUTRC in 006-S3FS has the shape (TWODE 040704 ends in JMP I before OUTRC's words and is
  not taken). The walk goes on past the text, and the text words are data ("inline text", 398 words). disk-reverse
  makes them data also where the word was "not listed". Making every walk data word "not listed" as data was tried and
  gave 3,015 `*` lines: it broke the pools, so it was taken out. Tests in test_segment_walk.py.
- What is left (102 after step 3): code the walk reaches that reads or writes its own instruction words, and text
  after OUTRC calls that no entry reaches (7LOGG 031456 is reached only through `JPL ,X` at 031440). Not changed.

**Step 2, outside value (130) and outside variable (58).** The real sources use kernel-wide names such as RTREF as
plain variables (`IF NSPREF=RTREF`, 05-SSCOM), declared in the same big compile as the resident data. A segment text
compiled alone has no form for a word at a fixed address outside it (RK01, RK02, LQ02, LQ04). No new form was found,
so none was probed. No change.

**Step 3, the trace as entries** (from the coordinator; trace-L07.md and trace-executed.txt belong to the trace agent).
segment-walk.py `--executed trace-executed.txt`: every word that ran on level 1 only is an entry, like a proved routine
entry (evidence: it ran). The 5 words seen on other levels, and 056250, are GUESS, NOT VALIDATED and are left out
(`read_executed`; test in test_segment_walk.py). A word that did not run stays as it was. Walk counts: code 26,165 ->
29,142, not reached 21,607 -> 17,518.

**Step 4, r:=0 (32 to 33 lines).** RZ01-RZ03: `T:="0"` gives `SAT 0`, `X:="0"` gives `SAX 0`, and `A:="0"` gives `SAA 0`
(as E03). Our npl gives the same MAC text. npl-rev writes `SAx 0` as `x:="0"` for A, T, X (SAB 0 is not measured).
Test in test_nplrev.c failed first.

| after step | npl errors | words equal | routines proved | routines all NPL | joins | `*` lines | word as number | code label | later piece | no npl-rev statement | r:=0 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| end of round 16 (as committed) | 0 | 54,272 of 54,272 | 334 of 334 | 104 | 82 | 2,539 | 1,418 | 185 | 115 | 58 | 32 |
| 0: round 16's command again | 0 | the same text, byte for byte | | | | 2,539 | | | | | |
| 1a: pool after CALL RET | 0 | 54,272 of 54,272 | 334 of 334 | 104 | 82 | **2,516** | 1,440 | **159** | 112 | 49 | 32 |
| 1b: text after CALL OUTRC (walk remade) | 0 | 54,272 of 54,272 | 336 of 336 | 106 | 80 | **2,293** | 1,393 | **120** | 73 | 41 | 32 |
| 2: outside names | | no change | | | | | | | | | |
| 3: trace words as entries | 0 | 54,272 of 54,272 | 336 of 336 | 114 | 79 | **1,853** | **961** | 102 | 73 | 52 | 33 |
| 4: r:="0" | 0 | 54,272 of 54,272 | 336 of 336 | **120** | 79 | **1,820** | 961 | 102 | 73 | 52 | **0** |

Outside value 130 to 131 and outside variable 58 stayed about the same in every step. In 1b two more symbol-list starts
became routines (336). In step 3 the joins went from 80 to 79.

Checks at the end:

| check | result |
|---|---|
| probe-set reverse (npl_rev_unit_tests) | 787 tried, **245 all NPL** (244 before), 181 with `*`, 361 refused; 636 checks, 0 failed |
| test_disk_reverse.py, test_segment_walk.py | 0 failed each |
| decompiler corpus U41-U45 / J, statements equal | 757 of 3196 / 545 of 3179 (fresh corpus from npl_rev_units_tests) |
| nplrev.c, test_nplrev.c with MinGW -O3 -Werror | clean |
| fresh Release build, ctest -R 'npl|mac' | 14 of 14 passed |\|mac' | 14 of 14 passed |

## 18. Round 18: the tests of round 17 checked, the number words split, instructions probed, D:=1

Made with the command of round 17 (walk from segment-walk.py with the round-14 JSON, e113e5f63, as entries, and
`--executed trace-executed.txt`). Step 0 gives round 17's text and JSON again, byte for byte (1,820). Probes in
`probes-round18/` (real NPL-1896D, tools/oracle/npl-oracle.sh --batch; `.diag` is the console text of the compile).

**Step 0, test order.** Each round-17 rule was taken out for one run of the tests, in a copy of tools/npl, the repo file
untouched:

| rule taken out | before this round | now |
|---|---|---|
| text_end always None | 2 checks fail | 3 fail: new check, the call returns past the text word that holds 047 (`after_call`); "the walk goes on past the text" alone did not fail, the words of the text decode as instructions that reach 026070 too |
| text_end without the MIN 4,B test | nothing failed (the old negative check moves the jump, and the SPOP test stops it) | 1 fails: new check, the exits point at MIN 5,B |
| read_executed takes every level / keeps 056250 | 1 fails each | the same |
| the data rule of disk-reverse (WALK_DATA_OVER_CODE, inside whole_segment) | **no test at all** | moved, unchanged, into `apply_walk`; 5 checks, 2 fail with the rule taken out |

The flow test of round 17 (a call before a listed data word) had been seen failing first.

**Step 1, the walk files.** walk-summary.json is the walk this text was made with; walk-not-reached.txt made again from
this text: **882 words in 84 runs** (round 14's list: 1,357 in 117).

| word before the run | runs | words |
|---|---|---|
| a direct JMP | 29 | 369 |
| a far jump JMP I | 15 | 259 |
| a word not reached (a statement or declaration of the text) | 28 | 109 |
| a direct JMP, in code reached only if calls return | 5 | 98 |
| a data word | 4 | 20 |
| EXIT | 1 | 20 |
| a far jump, in code reached only if calls return | 2 | 7 |

**Step 2, the 961 number words**, by the walk and the trace:

| class | words | ran in the trace |
|---|---|---|
| not reached | 882 | none |
| code only if calls return | 62 | none |
| both (reached as code and read as data) | 17 | none |
| data (read, never reached) | 0 | |

No number word is proved data, and none is proved code that is not also read as data. The 17 "both" words as code
(`--walk-code code,both`) was tried: 1,869 `*` lines, 335 routines (one fewer), so it was not kept. The 62 rest on the
guess that a call returns and stay numbers. No change.

**Step 3, the 102 code-label lines**, by what the walk says of the word the line names: 40 both if calls return, 30 not
reached, 24 data, 6 both, 2 code; none ran in the trace. Many are pool words reached by a jump as well (026653 `LDA L75`
reads 027036, and `GO L75` jumps there). Tried: every "not listed" word the walk classes data or both if calls return
made data, per routine, kept only with fewer `*` lines: fewer in 0 of 201 routines, so it was taken out again. In the
real sources (NDInsight SINTRAN, 95 .NPL files; a search for a label followed by a statement that the same file loads
or stores by name, in NPL or in a MAC line) there is one such case: MP-P2-DISK-START 073555 `A:=124012; *STA DCNVA`
writes the first word of DCNVA ("IS MODIFIED IN FIRST CALL TO THIS ROUTINE") in a MAC line. The NPL forms are ILL.
OPERATION (RG03, RG04). So these lines stay `*`, as the real source writes such a store. No change.

**Step 4, the instructions in no probe output and the no-statement lines.**
- RI01-RI18: RDIV, RMPY, STATX, LDATX, LDDTX, STDTX, MST, MCL, EXR, IRW, BLDA, BLDC, BSTA, BORA, BORC, LRB, SRB, REXO as a
  statement are each ILL. ELEM (the name, or `,NAME` / `,PIE` / `,SA` / `,CLD` where NPL reads the first word as a
  register). RI19: `*RDIV 60` goes through as MAC text. The real sources write these in MAC lines (`*RDIV ST`, `*MST
  PID`, `*...; STATX`). REXO: NPL also writes REXO for XOR (unit U08 `IF A SHZ -17 XOR T BIT 0` gives REXO ST DA); the
  XOR form of `REXO CLD SD DT` is not measured. These 57 lines now carry the probe as their reason (56 were "in no probe
  output", 1 "no npl-rev statement").
- RJ01-RJ06: `A:=C` and `A+C` ILL. OPERATION -C-; `A:=0+C` COPY DA ADC; `D:=0+1` and `D:=1` COPY DD AD1; `A:=A` no word.
  npl-rev writes `COPY AD1 DD` as `D:=1` (test in test_nplrev.c failed first): 2 lines.
- **Faults of our npl** (src/npl/compiler, not changed here): `A:=0+C` gives COPY DA, COPY SA DA ADC (real: one word
  COPY DA ADC); `D:=0+1` gives COPY DD, RADD DD AD1 (real: COPY DD AD1). So `COPY ADC DA` (5 lines) is not taught: tried,
  the text no longer compiled back to the words in some routines and the map moved (1,937 `*`).

| after step | npl errors | words equal | routines proved | routines all NPL | joins | `*` lines | word as number | code label | in no probe output | no npl-rev statement |
|---|---|---|---|---|---|---|---|---|---|---|
| end of round 17 (as committed) | 0 | 54,272 of 54,272 | 336 of 336 | 120 | 79 | 1,820 | 961 | 102 | 56 | 52 |
| 0: round 17's command again | 0 | the same text, byte for byte | | | | 1,820 | | | | |
| 1: walk files made again | | no change to the text | | | | | | | | |
| 2: number words split | | no change | | | | | 961 | | | |
| 3: code-label lines | | no change | | | | | | 102 | | |
| 4: probes RI, D:=1 | 0 | 54,272 of 54,272 | 336 of 336 | 120 | 79 | **1,818** | 961 | 102 | **0** | **49** |

Outside value 130, outside variable 58 and word of a later piece 73 did not change.

Checks at the end:

| check | result |
|---|---|
| probe-set reverse (npl_rev_unit_tests) | 787 tried, **245 all NPL**, 181 with `*`, 361 refused; 637 checks, 0 failed |
| test_disk_reverse.py, test_segment_walk.py | 0 failed each |
| decompiler corpus U41-U45 / J, statements equal | 757 of 3196 / 545 of 3179 (fresh corpus from npl_rev_units_tests) |
| nplrev.c, test_nplrev.c with MinGW -O3 -Werror | clean |
| fresh Release build, ctest -R 'npl|mac' | 14 of 14 passed |\|mac' | 14 of 14 passed |

## 19. Round 19: r:=0+C, DISP pointers and arrays of two and three words, every no-statement line probed

Made with the command of round 18 (same walk.json: segment-walk.py with the round-14 JSON, e113e5f63, as entries, and
`--executed trace-executed.txt`). Step 0 gave round 18's text again, byte for byte (1,818). Probes in `probes-round19/`
(SN01-SN37, real NPL-1896D, tools/oracle/npl-oracle.sh --batch, two boots; `.diag` is the console text of the compile).

**Step 1, r:=0+C and r:=0+1.** Our npl now writes `A:=0+C` as one word, COPY DA ADC (d20e3a8e8, probes RK01-RK65).
npl-rev writes `COPY ADC Dr` as `r:=0+C` and `COPY AD1 Dr` as `r:=0+1` for A, D, T, L, X, B (RK01-RK12; `COPY AD1 DD`
keeps `D:=1`). The test in test_nplrev.c was seen failing first. The 5 `COPY ADC DA` lines are now NPL; the text still
compiles back to the words, and the map did not move (700 pieces, 79 joins): the two-word fault of last round is gone.

**Step 2, the no-statement lines.** Each kind was written as NPL and compiled on the real NPL-1896D:

| probe | NPL | real NPL-1896D |
|---|---|---|
| SN10 | DISP 11; DOUBLE POINTER DP; PSID; AD:=DP; AD=:DP | LDD I,B DP; STD I,B DP |
| SN12 | DISP 167; REAL POINTER FP; PSID; TAD:=FP | LDF I,B FP |
| SN32, SN33 | DISP 12; DOUBLE ARRAY DR(3); AD:=DR(X) / TRIPLE (REAL) ARRAY, TAD:=FR(X) | LDD ,X ,B DR / LDF ,X ,B FR |
| SN11, SN13 | AD:=X.DQ, TAD:=X.FQ (plain DISP name) | LDD ,X DQ / LDF ,X FQ (no B) |
| SN15 | DISP 34; INTEGER POINTER IP; PSID; GO IP | JMP I,B IP |
| SN14 | INTEGER 3FINR; A=:3FINR | STA I (3FINR (a name may start with a digit) |
| SN01 | INTEGER POINTER QQ; IF A BIT 17 GO QQ; IF A NBIT 16 GO QQ | BSKP ZRO DA 170, JMP I QQ; BSKP ONE DA 160, JMP I QQ |
| SN02, SN03 | IF A=0 GO FAR QQ; IF A=T GO FAR QQ | SKP DA UEQ / SKP ST DA UEQ, JMP I (QQ |
| SN25 | IF D=0 GO LB | SKP DD UEQ, JMP LB |
| SN26, SN35 | IF C GO LB / GO FAR QQ | BSKP ZRO SSC, JMP |
| SN06 | IF C THEN A:=1 FI | BSKP ONE SSC, JMP ,0001 |
| SN27, SN20 | IF C=0 GO LB; IF NOT C GO L | ILL. ELEM -C-; ERROR IN IF -NOT- |
| SN07, SN21, SN34 | CALL X; CALL 0,X; CALL X.0 | ERROR IN JUMP |
| SN08, SN09, SN22 | D:=:A; AD:=A; D:=A; A:=0 | SWAP SA DD (no CLD); ILL. OPERATION -A-; COPY SA DD, COPY DA |
| SN16, SN28, SN36 | A-1, T-1; A+0-1, T+0-1; D-1 | AAA 177777; RADD DA then AAA 177777; RADD DD CM1 |
| SN17, SN24, SN29 | D:=T-1; D:=0+T-1; D:=T+0-1 | two or three words |
| SN18, SN30, SN31 | A:=A+C-1; A:=A+0+C-1; A:=A-1+C | two words; two words; ILL. OPERATION -C- |
| SN23, SN37 | A:=0+C-1; A:=A+C+D | COPY DA ADC, AAA -1; COPY SA DA ADC, RADD SD DA |
| SN19 | SKP | ILL. ELEM -,SKP- |
| SN04, SN05 | IF D=0 GO L, IF C GO L | ERROR IN JUMP: L is a register name; made again with LB as SN25, SN26 |

What changed from these:
- npl-rev: `LDD/STD I n,B` is `AD:=QDn` / `AD=:QDn` with `DISP n; DOUBLE POINTER QDn; PSID`; `LDF I n,B` is `TAD:=QTn`
  (TRIPLE POINTER); `LDD ,B ,X n` is `AD:=EDn(X)` with `DOUBLE ARRAY EDn(3)`; `LDF ,B ,X n` is `TAD:=ETn(X)`
  (TRIPLE ARRAY); `JMP I n,B` is `GO Qn` (INTEGER POINTER). Tests in test_nplrev.c, seen failing first. STF through I,B
  and STD through ,X ,B are not measured and not taught.
- disk-reverse.py (`NOFORM_R19`, `noform_r19`; tests in test_disk_reverse.py seen failing first): each line the probes
  give no form for carries the probes as its reason; the tests NPL does have (SN01, SN02, SN03, SN25) carry the probe and
  "npl-rev does not write it here yet"; `BSKP BAC` takes the BSET BAC reason (BS02, mnemonic table); `STA I (3FINR` and
  `STT I (3FINR` take the outside-variable reason (SN14: the name is NPL).

| after step | npl errors | words equal | routines proved | routines all NPL | joins | `*` lines | no npl-rev statement |
|---|---|---|---|---|---|---|---|
| end of round 18 | 0 | 54,272 of 54,272 | 336 of 336 | 120 | 79 | 1,818 | 49 |
| 0: round 18's command again | 0 | the same text, byte for byte | | | | 1,818 | 49 |
| 1: r:=0+C, r:=0+1 | 0 | 54,272 of 54,272 | 336 of 336 | 120 | 79 | **1,813** | 44 |
| 2a: DISP POINTER / ARRAY of 2 and 3 words, GO through a DISP pointer | 0 | 54,272 of 54,272 | 336 of 336 | 120 | 79 | **1,802** | 33 |
| 2b: reasons from probes-round19 | 0 | 54,272 of 54,272 | 336 of 336 | 120 | 79 | 1,802 | **1** |

Pieces 700, words as declarations 23,059, location lines 0, gaps 0, overlaps 0 did not change.

**Step 3, against the bar.** The bar: every word of the segment as real NPL; data as declarations; routines as
SUBR..RBUS; a `*` line only where NPL cannot express the instruction, each with a measured reason.

| | count | evidence |
|---|---|---|
| whole text compiled by our npl and mac | 54,272 of 54,272 words equal, 0 npl errors, 0 mac diagnostics | 006-S3FS.json `proof` |
| routines as SUBR..RBUS | 336, all 336 proved (each compiles back to its own words) | |
| ... with no `*` line | 120 | |
| words as declarations | 23,059 | |
| location lines / gaps / overlaps | 0 / 0 / 0 | |
| `*` lines | **1,802** | by reason below |
| ... a word written as a number | 961 | none proved data or code: 882 not reached by the walk and not run in the trace, 62 code only if calls return, 17 both (section 18 step 2; walk-not-reached.txt) |
| ... an outside `NAME=value` line | 130 | `*NAME=v` is the only way to name another segment's value; NPL's form is ILL. OPERATION (LQ02 LQ04) |
| ... an instruction with no NPL element (MON, ION, IOF, SBYT, LBYT, RDIV ... SRB, REXO, BSET/BSKP BAC, bare SKP) | 185 | ILL. ELEM as a statement (MO01 IO01 IO02 BY01 BY02 RI01-RI18 BS02 SN19) |
| ... reads or writes a code label | 102 | ILL. OPERATION (RG03 RG04); the real source MP-P2-DISK-START writes such a store as a MAC line |
| ... names a word of another piece (later word 73, inside another SUBR 70, jump into a later piece 17, earlier 7+4) | 171 | RL03 RL04 RL06 RM02 RN04 RM03 LQ02 LQ04 FE02 FE04 SF01 FE06 |
| ... a variable outside the segment through a literal | 62 | RK01 RK02 LQ02 LQ04; SN14 for a name that starts with a digit |
| ... DISP pointer through X / indexed pointer | 33 / 21 | SC01 / SD02-SD05 |
| ... a skip NPL cannot write here (before a label or FI 17, skips a `*` line 13, SKP DA 12, skip over a non-jump 9) | 51 | SK01-SK08, SB01 SE01, RG02 RG07 RJ01, RG06 |
| ... a direct literal (a number that may be a name) | 31 | LQ01 LQ05 |
| ... direct jump to its own entry | 14 | RJ01 RJ02 |
| ... call / far jump to a data word; a value with several names | 6 / 6 | LC01 LC02; the real sources do not decide the name |
| ... LDD/STD on a local INTEGER / INTEGER POINTER | 4 / 1 | RP01 / ST05-ST07 |
| ... the forms tried give other words or errors (RADD ADC CM1 CLD 3, call through X 2, jump on C=0 2, SWAP CLD 2, RADD CM1 Dr 2, RADD CM1 CLD 1, COPY SA DA 1) | 13 | SN07-SN37, RJ05 |
| ... **NPL has the form, npl-rev does not write it there yet** (IF r BIT n GO 6, IF .. GO FAR 2, IF D=0 GO 1, JNC as FOR 1) | 10 | SN01 SN02 SN03 SN25, Y121 Y125 |
| ... **not probed** (`JMP I *1; 173551`, a far jump through the next word) | 1 | none |

**Where the text still differs from the bar, in plain words:**
1. 961 words are written as numbers. Nothing shows whether they are code or data: the walk does not reach them as code
   without assuming that a call returns, and none ran in the emulator trace. Only more trace runs can settle them.
2. 10 tests are `*` lines although NPL can write them (`IF A BIT 17 GO QQ`, `IF A=0 GO FAR X`, `IF D=0 GO L`, and a
   `JNC` that may be the end of a `FOR X` loop). npl-rev has not learned them in these places.
3. 1 line (`JMP I *1` with the number after it) has no probe and no reason.
4. 13 lines have no form among the forms tried; that is not proof that NPL has none (one to three forms each).
5. 171 lines name a word of another piece. NPL cannot write a forward or cross-SUBR name, so these come from where the
   map cuts the segment into routines; a different cut (more joins) could make some of them plain NPL.
6. 216 routines of 336 still hold at least one `*` line, so they are not "all NPL".
7. 130 outside values and 62 outside variables are written as `*NAME=value` lines and indirect loads: correct for NPL,
   but the names come from symbol lists, and 6 values have more than one candidate name.

Checks at the end:

| check | result |
|---|---|
| probe-set reverse (npl_rev_unit_tests) | 830 tried (787 before: the RK probes are new), **245 all NPL**, 181 with `*`, 404 refused; 640 checks, 0 failed |
| test_disk_reverse.py, test_segment_walk.py | 0 failed each |
| decompiler corpus U41-U45 / J, statements equal | **757 of 3196 / 545 of 3179** (fresh corpus from npl_rev_units_tests, decompile-corpus.py) |
| nplrev.c, test_nplrev.c with MinGW -O3 -Werror | clean |
| fresh Release build, ctest -R 'npl|mac' | 14 of 14 passed |\|mac' | 14 of 14 passed |

## 20. Round 20: IF .. GO through a pointer and GO FAR, FOR X DO, JMP I *1, A=:A, six forms for every no-form line

Made with the command of round 19 (same walk: segment-walk.py with the round-14 JSON, e113e5f63, as entries, and
`--executed trace-executed.txt`; walk counts code 29,142, not reached 17,518). Step 0 gave round 19's text again (the
same text once the line ends are the same), 1,802. Probes in `probes-round20/` (real NPL-1896D, tools/oracle/npl-oracle.sh
--batch, three boots; `.diag` is the console text of the compile).

| probe | NPL | real NPL-1896D |
|---|---|---|
| PG01 | INTEGER POINTER QQ; IF A=0 / A><0 / A>=0 / A<0 GO QQ | SKP DA UEQ / EQL / LST / GRE, JMP I QQ |
| PG02 | IF A>0 / A<=0 / D=0 GO QQ | SKP SA GRE / SKP SA LST / SKP DD UEQ, JMP I QQ |
| FX01, FX02, FX03 | X:=-20; A:=0; FOR X DO A+1 OD; the same with an IF inside; FOR X DO WHILE A=0 .. OD | SAX, COPY DA, ,0001=*, body, JNC ,0001, ,0002=*; 0 errors each |
| JI01 | INTEGER POINTER QQ=?; A:=1; GO QQ; INTEGER POINTER QQ:=173551 | SAA 1, JMP I QQ, QQ=*, 173551 |
| JI04 | the same with QQ:=S (a label) | JMP I QQ, QQ=*, S |
| JI02, JI06 | GO QQ / GO FAR QQ with QQ a plain INTEGER / an INTEGER POINTER | ILL. OPERATION (our npl gives 0 errors for GO FAR QQ: fault, below) |
| JI03, JI05 | GO FAR 173551; GO I *1 | ERROR IN JUMP; ERROR IN EXPR. |
| XA01, XA02, XA03, XA04 | A=:A; A:=A+0; A:=0+A; A:=A\/A | COPY DA SA (the word of COPY SA DA); RADD DA; COPY DA, RADD SA DA; RORA SA DA |
| XC01, XC02, XC03 | CALL FAR X; CALL (X); CALL @X | ERROR IN JUMP each |
| XS01, XS02, XS03 | A:=:D; D:=A; A:=:"0"; A=:D; A:=0 | SWAP SD DA; ILL. OPERATION -A-; two words |
| XN01, XN02, XN03 | D:=-T-1; D:=0-T-1; D:=-T; D-1 | ILL. OPERATION -D-; COPY DD, RSUB ST DD, RADD DD CM1; ILL. OPERATION -D- |
| XN04, XN05, XN06 | A:=-A-1+C; A:=0-A-1+C; A:=-A+C-1 | ILL. OPERATION -A-; ILL. OPERATION -C-; ILL. OPERATION -A- |
| XM01, XM02, XM03 | A:=A-1, T:=T-1; A+-1, T+-1; A-"0"-1 | AAA/AAT 177777; the same; AAA 0, AAA 177777 |
| XK01, XK02, XK03 | IF C THEN ELSE GO LB FI; IF C><1 GO LB; IF C NBIT 0 GO LB | BSKP ONE SSC and three jumps; ILL. ELEM -C-; ILL. ELEM -NBIT- |
| NA01, NA02, NA03 | *SPUSH=3752; INTEGER POINTER QQ:=SPUSH / INTEGER QQ:=SPUSH; without the * line | the word SPUSH, 0 errors each |

The real sources were searched first for each instruction (the 142 NPL files of NDInsight SINTRAN): they write
`*JMP I *1; NAME` (24 lines in 3 files, MP-P2-TERM-DRIV "MTP03: *JMP I *1; MTP00"), `*JPL ,X` (IF X:=URESTART><0 THEN;
*JPL ,X), `*COPY SA DA` (YWAIT), `*RADD ST CM1 ADC DA`, and `FOR X DO` (CRWTR, "FOR X DO T SHR -1; OD").

**Step 1, the tests NPL has.** npl-rev (`ind_jump`, `go_far`): a test whose jump is JMP I through an INTEGER POINTER
local is `IF cond GO Ln` (BIT/NBIT, A or D against 0, A against T); JMP I (NAME is `IF cond GO FAR NAME` (not in an
OR chain: not measured). JNC back to a label is the OD of `FOR X DO` (the X:=-n stays a statement in front; with no
label after the JNC the loop has no end label that anything names). Tests in test_nplrev.c, seen failing first. This
took 18 lines: the 10 of round 19 and 8 more that round 19 had given the reason "SKP DA only before JMP I (entry"
(RG02 RG07 RJ01): there the jump was through a pointer, and PG01/PG02 measure that form.

**Step 2, `JMP I *1; 173551`.** disk-reverse.py: a JMP through the next word whose value lies outside the span keeps
the word as a labelled data word, so npl-rev writes `GO L2` and `INTEGER POINTER L2:=-4227` (JI01; test in
test_disk_reverse.py seen failing first). JPL I *1 keeps its * line (the sources' form). The text now reads, in TUSRT:
`WHILE A><0`, `GO L2`, `INTEGER POINTER L2:=-4227`, `*124010`.
- Checked for the hand check (C): no word of the segment jumps P-relative to 053134 (the `124010`) and no word of
  006-S3FS holds the value 053134 (006-S3FS.dis, all 54,272 words). Other segments not searched. 173551 (FCCLD) decodes
  as LDA I 11, AAA 1, JAZ 5, but the text declares FCCLD an INTEGER ARRAY: that FCCLD is code is GUESS, NOT VALIDATED.

**Step 3, the 13 lines with no form.** `COPY SA DA` is `A=:A` (XA01; npl-rev, A only, test seen failing first). The
other 12 now carry reasons with 6 forms tried each (disk-reverse NOFORM_R19, test in test_disk_reverse.py seen failing
first): call through X 2, SWAP CLD 2, a jump when C is 0 2, RADD CM1 Dr 2, RADD CM1 CLD ST DD 1, RADD ADC CM1 CLD 3. No
form found.

**Hand check A (names of pointer words).** npl-rev reads a data word that is an outside name (`INTEGER POINTER
L2:=SPUSH`, NA01; test seen failing first). disk-reverse was taught to write such a word by its name (RUSPW
`INTEGER POINTER L4:=3752` -> `:=SPUSH`), but the whole text then failed in our mac with `ALREADY DEFINED SPOP` at 20
places (a routine that uses SPOP both as a data word and in GO FAR leaves SPOP defined after its RBUS, and the next
outside line defines it again), so that change was taken out. Open: merge_outside reads only the first name of each
)KILL line (`ln.split()[1]`), which is a separate fault to look at first. B, D, E, F and step 4 were not reached.

| after step | npl errors | words equal | routines proved | routines all NPL | `*` lines |
|---|---|---|---|---|---|
| end of round 19 | 0 | 54,272 of 54,272 | 336 of 336 | 120 | 1,802 |
| 0: round 19's command again | 0 | the same text | | | 1,802 |
| 1a: IF .. GO through a pointer / GO FAR | 0 | 54,272 of 54,272 | 336 of 336 | 122 | **1,785** |
| 1b + 2: FOR X DO, and JMP I *1 as GO through a pointer (one run) | 0 | 54,272 of 54,272 | 336 of 336 | 122 | **1,783** |
| 3: A=:A, reasons from probes-round20 | 0 | 54,272 of 54,272 | 336 of 336 | 122 | **1,782** |

Pieces 700, joins 79, words as declarations 23,059, location lines 0, gaps 0, overlaps 0 did not change.

`*` lines by reason, the ones that moved:

| reason | round 19 | round 20 |
|---|---|---|
| a test of A against 0, SKP DA only before JMP I (entry (RG02 RG07 RJ01) | 12 | 4 |
| IF r BIT n GO, npl-rev does not write it yet | 6 | 0 |
| IF A=0 / A=T GO FAR, npl-rev does not write it yet | 2 | 0 |
| IF D=0 GO, npl-rev does not write it yet | 1 | 0 |
| JNC, npl-rev has no FOR | 1 | 0 |
| `JMP I *1`, no probe | 1 | 0 |
| COPY SA DA | 1 | 0 |
| no form among the forms tried (now 6 each) | 12 | 12 |

Fault found in our npl (src/npl/compiler), not fixed: `GO FAR QQ` with QQ an INTEGER POINTER gives 0 errors and JMP I
QQ in our npl; the real NPL-1896D gives ILL. OPERATION (JI06).

Checks at the end:

| check | result |
|---|---|
| probe-set reverse (npl_rev_unit_tests) | 830 tried, **245 all NPL**, 181 with `*`, 404 refused; 649 checks, 0 failed |
| test_disk_reverse.py, test_segment_walk.py | 0 failed each |
| decompiler corpus U41-U45 / J, statements equal | **743 of 3196** (757 before) / 545 of 3179 (the same). U fell by 14; the cause is not found |
| nplrev.c, test_nplrev.c with MinGW -O3 -Werror | clean |
| fresh Release build, ctest -R 'npl|mac' | 14 of 14 passed |


## Next, in order

The current list is at the end of round 33 below.

## 21. Round 21: the corpus fall of round 20 fixed, )KILL read whole, list names for literals, labels and data pieces

Same command and walk as round 20. Probes in `probes-round21/` (real NPL-1896D, one boot).

**The corpus fall (U 757 -> 743).** Measured with HEAD's npl-rev (nplrev.c of the last commit, built beside ours) and
ours on the same corpus: all 14 statements are in U41 SGMTY. With round 20's npl-rev that routine failed its proof
(word 145 at 000272: ours 124145, image 124146), so the corpus took the table path for all of it. Cause: npl-rev wrote
`A=:A` for COPY SA DA and then chained the next statement onto it as `A:=A=:T=:L`; A:=A writes no word (RJ05), so one
word was lost. Fix: `A=:A` stands alone, nothing chains on it (stmt(); test in test_nplrev.c seen failing first).
Corpus: U 757 of 3196, J 545 of 3179 again. In the segment text one line became three (`...:=-1=:A=:D` is now
`...:=-1`, `A=:A`, `A=:D`), the same words.

**Hand check A (pointer words by their list name).** The guess "merge_outside reads only the first name of each
)KILL line" is true (`ln.split()[1]`; `)KILL D14 DD0` lines exist); `read_kills` now takes every name (test seen
failing first; the text does not change). It was not the cause of `ALREADY DEFINED SPOP`. The cause is a fault in our
npl (src/npl/compiler), not fixed: after a SUBR uses SPOP as a declaration's value (`INTEGER POINTER QQ:=SPOP`), our npl
writes no `)KILL SPOP` for a later `GO FAR SPOP`; the real NPL-1896D does (KL01; KL02, KL03 the same on both). Writing
pointer words by name stays out until our npl is fixed: fitting disk-reverse to the fault would copy it.

**Hand check B.** A `*` line through a literal to a word inside another SUBR that is read or written (not JPL/JMP)
takes the name the real sources write most for its value, with one outside line in front of the text
(`name_inner_literals`, `source_use_counts`; test seen failing first): `*STD I (ASTCK` 33 times (ASTCK 6 uses in the
sources, AASTC 0; "STD I (ASTCK; COPY SL DA; ..."), and CSTCK. `LDA I (146274` keeps the number: CUSER and XSTZ have no
use in the sources. The lines stay `*` lines with their reason; the two new outside lines are 2 more `*NAME=value`
lines (1,782 -> 1,784; outside-value lines 130 -> 132; instruction `*` lines unchanged).

**Hand check D.** A word of a routine that the segment's own list names gets that name as its label (segment_label;
test seen failing first): LEAVE, ISTCK, TER20, TST22, MOVB, MOVBF, VERSN, STAPR are labels now; ADDD (140120) is not
(not a line of the routine's browser listing; not looked at further). A data piece whose address has several list
names takes the one the sources use most (piece_name; test seen failing first): SDATA (9 uses, SPOOD 8), CURR (20,
RESAR 0); data pieces named from the list 349 -> 352. ALPON/ALPOF, FDSTA/NNATA, SSPR1/SSPTA have no use in the sources
(a tie): no name. DATA (054400) is an NPL word: no name.

**Hand check E and F** (each line's first address in the json; the layout of the real sources) were not reached.

| | round 20 | round 21 |
|---|---|---|
| words equal / npl errors / routines proved | 54,272 of 54,272 / 0 / 336 of 336 | the same |
| `*` lines | 1,782 | 1,784 (2 outside lines for ASTCK, CSTCK) |
| routines all NPL / joins / words as declarations | 122 / 79 / 23,059 | the same |
| data pieces named from the symbol list | 349 | 352 |
| probe-set reverse | 245 all NPL | 245 all NPL |
| corpus U41-U45 / J, statements equal | 743 / 545 | 757 / 545 |
| MinGW -O3 -Werror, nplrev.c and test_nplrev.c | clean | clean |
| fresh Release build, ctest -R 'npl|mac' | 14 of 14 | 14 of 14 |


## 22. Round 22: pointer words by their list name, each line's address in the json, the layout of the real sources

Same command and walk as round 21. **Step 0:** made again with today's npl (with the `)KILL` and GO FAR change of
e0e613d9b, JI06-JI15, KL01-KL14): the text is byte-equal to round 21's, 54,272 of 54,272, 0 errors, 336 of 336, 1,784
`*` lines. The compiler change moved nothing. Probes in `probes-round22/` (real NPL-1896D, tools/oracle/npl-oracle.sh
--batch, one boot; `.diag` is the console text of the compile).

**Hand check A (pointer and call words by their list name).** disk-reverse.py `code_pointer_name`: a data word inside
a routine that every reader in the routine only jumps or calls through (JPL I / JMP I to its label: `CALL Ln`,
`GO Ln`) holds the address of code; when that address is outside the routine and has a name, the word is written by
the name, chosen as for a literal: the whole text's entry there, else the routine the browser names there, else the
one symbol-list name. npl-rev then writes `INTEGER POINTER Ln:=NAME` (NA01). A word also read as data keeps its number.
RUSPW now reads `INTEGER POINTER L4:=SPUSH`, `L5:=RUSER`, `L6:=RUSEB`, `L7:=SPOP`. Tests in test_disk_reverse.py seen
failing first. The first run gave 2 words wrong (074430, 161360 assembled to 000000): there the name was IDEAB / DEABB,
an entry inside MDEAB whose own SUBR declares it as data (`SUBR MDEAB,IDEAB,...` with `INTEGER IDEAB:=21124`), which
npl kills at RBUS. So an entry of the text is used only at the start of a routine piece or outside the segment
(`pointer_entries`). Why the real text has IDEAB as an entry and a data word was not looked at further.

**Hand check E.** `006-S3FS.json` has `lines`: every text line that writes words, `{"line", "addr", "text"}`, with the
first address its words take (six octal digits, as the browser's lines), from our npl's line map and our mac
(`json_lines`; test seen failing first). 24,436 lines; no address is given twice.

**Hand check F, the layout, measured first** on the 70 listing files of NDInsight SINTRAN NPL-SOURCE/NPL (45) and
NPL-SOURCE-2/NPL (25), the address column taken off, comment-only and blank lines left out:

| what | measured |
|---|---|
| SUBR / RBUS | column 0: 1,013 of 1,015 / 1,000 of 1,007 |
| declarations inside a SUBR | column 0: 2,269 of 2,592 |
| statements at the outer level | column 7: 14,145 of 21,190 (column 8: 3,839) |
| statements one, two, ... seven THEN/DO levels in | columns 10, 13, 16, 19, 22, 25, 28 the most common (4,829; 2,248; 812; 349; 104; 49; 19): 3 more per level |
| FI, OD, ELSE | at the level of their IF / DO |
| labels | column 0: 4,804 of 4,826; with the statement on the same line 4,180, alone 646 |
| a statement after a label | at the column it would have alone (column 7: 2,309, the most common) |
| a comment after code | column 49 the most common (3,003), then 59 (1,464) and 44 (1,453) |
| `*` lines inside a SUBR | column 0: 1,204 of 3,101; the rest indented like statements (7: 628, 10: 261, 13: 222 ...), also after a label (MP-P2-TERM-DRIV "MTP03: *JMP I *1; MTP00") |
| lines with `;` | 0: 21,295; 1: 8,172; 2: 4,162; 3 or more: 2,071. Most common joins: CALL ; GO 344, IF .. ; GO 317, CALL ; CALL 78, CALL ; GO ; GO 78 |

disk-reverse.py `layout_text` writes that layout as the last step before the proof: SUBR, RBUS, declarations and the
outside lines `*NAME=value` at column 0; statements and `*` lines at 7 plus 3 per level; a label alone on its line goes
in front of the next statement or `*` line; a comment at column 49 (one blank where the code is longer). Only blanks
change. A line that would be 128 characters or longer stays as it was with its label alone: the first run joined labels
to `*` lines that were already longer than 127 (their reasons), and our npl gave 45 ERROR IN ELEMENT (the cut at 127
moved). Tests in test_disk_reverse.py and test_segment_walk.py (`number_word`, the not-reached list reads indented
number words) seen failing first. Probes LY01-LY04 (a label in front of a `*` line, indented `*` lines and statements,
comments at column 49, `*SAA 1; SAA 2` after a label): real NPL-1896D 0 errors each, and our npl writes the same MAC text.
The joins with `;` were not changed: npl-rev already writes `CALL ..; GO ..` (the most common join of the sources) and
the other joins need rules not measured yet.

The text now reads, in RUSPW:

    RUSPW: AD=:L3
           A:=L
           B=:D:=6
           CALL L4
           CALL L5; GO L2
           ...
    L1:    A:=-6; GO L7
    L2:    A=:D2; GO L1
    DOUBLE POINTER L3:=-30361
    INTEGER POINTER L4:=SPUSH

Labels on a statement line 1,581, alone 38 (before a declaration, RBUS or a line too long).

Not changed and still open: 142 lines are longer than 127 characters, all `*` lines with their reason. They were there
before this round (142 in round 21 too). Our npl reports no error for them; on the real NPL-1896D such a line gives
TOO LONG INPUT LINE (src/npl/compiler npl.c, measured U02 U06). Whether that counts as an error in the real
compiler's count for these lines is GUESS, NOT VALIDATED: no probe of a long `*` line with a comment was run.

| | round 21 | round 22 |
|---|---|---|
| words equal / npl errors / routines proved | 54,272 of 54,272 / 0 / 336 of 336 | the same |
| `*` lines | 1,784 | 1,803 (19 more `*NAME=value` outside lines for the named pointer words: outside lines 132 -> 151; instruction `*` lines unchanged) |
| pointer words written by name / as a number | 0 / 2,706 | 1,977 / 729 |
| routines all NPL / joins / words as declarations | 122 / 79 / 23,059 | the same |
| data pieces named from the symbol list | 352 | 352 |
| json lines with their first address | none | 24,436 |
| probe-set reverse | 245 all NPL | 245 all NPL (845 tried, 650 checks, 0 failed) |
| corpus U41-U45 / J, statements equal | 757 / 545 | 757 / 545 (after A and again after E and F) |
| test_disk_reverse.py, test_segment_walk.py | 0 failed | 0 failed |
| fresh Release build, ctest -R 'npl|mac' | 14 of 14 | 14 of 14 |

## 23. Round 23: line length, each line's words, reasons as codes, pointers to data by name, the joins of the sources

Same command and walk as round 22. **Step 0:** made again with today's tools, the text and json are byte-equal to
round 22's (line ends aside). Probes in `probes-round23/` (real NPL-1896D, tools/oracle/npl-oracle.sh --batch; `.mac`
the MAC text it wrote, `.diag` the console text).

**Step 1, line length, measured** (LL01-LL16: a line of each kind at 126, 127, 128 and 140 characters, between
`RA:  *SAA 7` and `*SAA 3`):

| line | 126, 127 | 128 | 140 |
|---|---|---|---|
| `*` line with a comment (LL01-LL04) | 0 errors | TOO LONG INPUT LINE, not counted; 0 errors; the same words | TOO LONG INPUT LINE, then `RA+2 IN RA ERROR IN ELEMENT`, 1 error; `*SAA 3` is lost (an empty MAC line) |
| statement, blanks then `+2+3` (LL13-LL16) | 0 errors | TOO LONG; `ILL. OPERATION -A-`, 1 error; `AAA 3` lost | TOO LONG; `ERROR IN EXPR.`, 1 error |
| comment line (LL09-LL12) | 0 errors | TOO LONG, 0 errors | TOO LONG, `ERROR IN ELEMENT`, 1 error; `*SAA 3` lost |
| statement `A:=1+1+...` (LL05-LL08) | ERROR, BUFFER FULL at 126 already (the number of elements, not the length) | the same, and TOO LONG | the same, and TOO LONG |

So a line of 127 characters is read whole, a longer one is cut after 128 and the rest (from the 129th character) is
read as a line of its own. The claim of earlier rounds that 127 is too long is wrong for these kinds; npl.c's note
"a line of 127 gives ERROR, BUFFER FULL" is about lines inside an `@MAC` block (U06), not measured here.
Our npl gives the same messages and MAC text in 14 of 16. It differs in two (not fixed, src/npl/compiler):
- LL04 (`*` line of 140): our npl gives 0 errors and keeps `SAA 3`; the real one `ERROR IN ELEMENT`, 1 error, and
  writes an empty line in its place.
- LL16 (statement of 140): our npl `ERROR IN ELEMENT` and loses `SAA 3`; the real one `ERROR IN EXPR.` and keeps it.

The 142 lines of round 22 were 129 to 252 characters long, all `*` lines with a reason; on the real compiler each would
have given TOO LONG INPUT LINE and, with a rest after the 128th character, an error. Now no line is longer than 123
(H below).

**Hand check L, each line's own words** (disk-reverse `line_word_check`, `listing_line_pairs`, `srcmap_pairs`; tests in
test_disk_reverse.py seen failing first): every word of our mac's listing of the whole text belongs to the npl line of
its MAC line (the line map given to mac); each line's words must be one run that starts at its json address, each word
equal to the carve, no address written by two lines. Result in the json, `line_check`: 24,436 lines, 54,272 words, 0
words in no line, **0 mismatches**. Found on the way: our mac's `-S` source map gives only the FIRST word of a )FILL line
(327 words of 006-S3FS were in no line of the map); the listing is used for that reason. Not fixed (src/mac).

**H and G, reasons as codes.** disk-reverse `code_reasons`: a reason longer than 20 characters is written in the text
as a code R1, R2, ... (numbered by the number of lines, most first); `reason_codes` in the json holds the full text with
its probe names, and every json line of such a `*` line has its `reason`. Short reasons (`word as number`, `outside
value`) stay. 128 codes on 691 lines. With this, G is answered: the `*` lines of TUSRT/TUSEN were at column 0 because
layout_text leaves a line of 128 or more as it is; they are now indented like the statements (0 `*` instruction lines at
column 0).

**I, TUSRT's pool word.** `GO L2` / `INTEGER POINTER L2:=-4227` / `*124010` inside DO..OD: the pointer word and the
number word are at those addresses in the carve, between the WHILE and the jump back of OD, so they cannot move after
RBUS without moving every word. The DO..OD is npl-rev's form for the backward jump at the OD's address; whether the
original source had a loop there is not known. -4227 is 173551, the start of the data piece FCCLD (the walk does not
reach 173551 as code). Measured: `INTEGER POINTER L2:=FCCLD` with `INTEGER ARRAY FCCLD:=(1,2)` after RBUS is 0 errors
and the word FCCLD on the real NPL (FP02), also with FCCLD before the SUBR and in two SUBRs (FP04, FP05); `INTEGER FCCLD=?`
in front is DOUBLE DEF (FP01); `INTEGER ARRAY FCCLD=?` is taken (FP03). disk-reverse `name_data_pointers`: an `INTEGER
POINTER Ln:=number` inside a SUBR whose number is the first word of a declaration outside every SUBR is written by its
name (test seen failing first). 121 pointers named (TUSRT `L2:=FCCLD`). 25 stay numbers (GNAMT 12, INPER 10, GDNMT 2,
GVERS 1): our npl writes `)KILL GNAMT GDNMT` at the RBUS of a SUBR that names them (GNFLA), so every later use
assembles to 000000; in FP04 and FP05 the real NPL kills no such name. Two faults of our npl, not fixed
(src/npl/compiler): that )KILL, and `)KILL L2 L2` with an empty line in front where the real NPL writes `)KILL L2`
(FP01-FP05). Whether the real NPL kills GNAMT in GNFLA's own shape was not probed.

**J.** A `*` line through a literal whose value has several list names and no pick keeps the number and names them in
its comment, in front of the code (`note_literal_names`; test seen failing first): `*LDA I (146274 % CUSER or XSTZ,
R3`; 19 lines (146274 9, 144032 5TTIF/TTIFI 2, 144037 2, 144134 2, 144040, 146345, 147425, 147506).

**K, the prologue.** The real sources write it as a MAC macro: NPL-SOURCE-2 05-SSCOM.NPL `)MCDEF FENTR` = `STD I
(ASTCK; COPY SL DA; COPY SB DD; SAB A; JPL I (SPUSH`, with `)MCDEF SDATA` (A=6) or `)MCDEF DATA $PAR` (A=$PAR+1) in
front, and `FLEAV` = `SAA -A; JMP I (SPOP`. Used as `NAME: *FENTR` 3 times in the 70 listing sources (CC-P2-COMMON
FILUS, 24-SYMBOLIC-DEBUGGER RMAGT and PT3FUSER), 53 `)MCDEF` lines in all. The text keeps npl-rev's form: writing it as
`*FENTR` needs the `)MCDEF` lines inside the NPL text, which was not probed on the real compiler.

**Step 2, the joins of the real sources** (the 70 listing files of NPL-SOURCE/NPL and NPL-SOURCE-2/NPL; the "142 NPL
files" of NDInsight are these 70, the 25 copies in NPL-SOURCE-2/NPL-CLEAN and 47 carved files of mon-analysis). The same
pair of statements joined on one line against on two lines (no label between):

| pair | joined | apart |
|---|---|---|
| assignment ; assignment | 2,943 | 1,220 |
| assignment ; CALL | 1,137 | 405 |
| CALL ; GO | 799 | 140 |
| assignment ; GO | 650 | 184 |
| CALL ; assignment | 499 | 353 |
| CALL ; CALL | 344 | 230 |
| assignment ; EXIT | 128 | 109 |

Whole lines most often: `assignment ; assignment` 1,130, `assignment ; GO` 455, `assignment ; *` 439, `assignment ;
assignment ; assignment` 326, `CALL ; GO` 282, `assignment ; CALL` 263. npl-rev already writes a GO on the line of a plain
statement. A rule that joined assignments and CALLs (up to three statements, 60 characters) was written in nplrev.c
and tried: the segment text stayed equal (54,272, 0 errors; 30,456 -> 25,845 lines), but the corpus fell (U 757 -> 738, J
545 -> 528; assignments only: 743 / 530). The corpus compares each line of the real source with the line made at the
same word, and the joins put statements on lines where the real source has none. The rule was taken out again; nplrev.c
is as before. A join rule needs to know where the real sources break a line, which the counts above do not say.

**Step 3, IDEAB / DEABB.** The browser lists 061057 (IDEAB) and 061101 (DEABB) inside MDEAB as `not reached`; the walk
refused both as starts (walk-summary.json, each with two reasons: "open path at 061411: the called code's returns are
not known" and "open path at 036730: far jump through a cell whose value is not known"). So
the map takes their words as data, while the SUBR line names them as entries from the symbol list (FILSYS-SYMBOLS
61057B IDEAB, 61101B DEABB): `INTEGER IDEAB:=21124` and 9 number words. The words say code: 061057-061063 are 021124
(STD I *+124, to 061203, the ASTCK literal of MDEAB), 146145, 146131, 170032, 135121 (JPL I to SPUSH): the same
prologue as MDEAB (061044) and SDEAB (061071), which the walk does reach. So the map is wrong there. Not fixed this
round: a symbol-list entry inside a proved routine would have to count as code in the walk (or the entry be taken off
the SUBR line); neither was done in the time.

**walk-not-reached.txt** was made again: segment-walk.py read no number word of the laid-out text, because it took the
reason off a `*` line only at column 0 (round 22's file was the one of round 21). `strip_reason` (test seen failing
first) now takes it off any `*` line: 882 number words in 84 runs, the same as before.

| | round 22 | round 23 |
|---|---|---|
| words equal / npl errors / routines proved | 54,272 of 54,272 / 0 / 336 of 336 | the same |
| lines longer than 127 / longest | 142 / 252 | **0 / 123** |
| each line's words against the carve (line_check) | not checked | 24,436 lines, 54,272 words, 0 mismatches |
| `*` lines / at column 0 inside a SUBR | 1,803 / 142 | 1,803 / 0 |
| reasons in the text as codes / codes | 0 / - | 691 / 128 (full text in the json) |
| pointers named after a declaration outside every SUBR | 0 | 121 (25 left as numbers: our npl's )KILL) |
| routines all NPL / joins / words as declarations | 122 / 79 / 23,059 | the same |
| probe-set reverse | 245 all NPL | 245 all NPL (650 checks, 0 failed) |
| corpus U41-U45 / J, statements equal | 757 / 545 | 757 / 545 |
| test_disk_reverse.py, test_segment_walk.py | 0 failed | 0 failed |
| fresh Release build, ctest -R 'npl|mac' | 14 of 14 | 14 of 14 |

## 24. Round 24: the prologue as the real sources' macro *FENTR

Same command and walk as round 23. **Step 0:** made again with the npl of 4dc8dbc4f (long lines, )KILL of names
declared later): 54,272 of 54,272, 0 errors, 336 of 336 proved, line_check 0 mismatches. 25 lines changed, all
`INTEGER POINTER Ln:=number` that are now named (121 -> 146 pointers; GNAMT 12, INPER 10, GDNMT 2, GVERS 1), because
our npl no longer writes `)KILL GNAMT GDNMT` at GNFLA's RBUS.

Probes in `probes-round24/` (MF, MG, MH: NPL sources, `.mac` the real NPL-1896D's MAC text, `.diag` its messages,
`.real-mac.brf` / `.real-mac.log` the real MAC's object and messages for that text; MK: MAC texts given to the real
MAC only). The real sources (NPL-SOURCE-2 05-SSCOM.NPL) define `SDATA` (`A=6`), `DATA $PAR` (`)KILL A; A=$PAR +1`),
`FENTR` (`STD I (ASTCK; COPY SL DA; COPY SB DD; SAB A; JPL I (SPUSH`), `FLEAV` (`SAA -A; JMP I (SPOP; )KILL A`) and use
them as `*SDATA` / `*DATA ERRCO` in front of `NAME: *FENTR`, with no argument: A comes from SDATA or DATA.

**Measured macro rules:**

| probe | what | real NPL-1896D / real MAC |
|---|---|---|
| MF01 | the `)MCDEF` lines as `*` lines in front of the SUBR, `*SDATA`, `S: *FENTR`, `*FLEAV` | 0 errors; the lines are copied to the MAC text as they are; our npl's MAC text is equal |
| MF02, MH01 | the same lines without `*` | NPL errors (ILL. STATEMENT, ILL. ELEM), 15 errors |
| MH02 | the `*)MCDEF` lines inside the SUBR | 0 errors and 0 diagnostics; our mac gives the real MAC's BRF |
| MH03, MH10 | `*DATA 31` | SAB 32; DATA after DATA is no error (it kills A first) |
| MG03 | `*SDATA` after `*DATA`, no FLEAV between | real MAC ALREADY DEFINED A |
| MH07 | `*SDATA` after a FLEAV | no error: the `)KILL A` after `;` kills |
| MH05, MK01, MK04, MK05 | a second FLEAV after A was killed; `SAA -X`, `SAA 2-X` with X defined later | ILL. EXPRESSION at that line; a plain forward `SAA X` is no error (MK02, MK03) |
| MH04 | `*FENTR 6` | 0 errors and 0 diagnostics; our mac gives the real MAC's BRF (whether the 6 changes a word was not compared) |
| MG06, MG08 | literals of FENTR | go to the next `)FILL` in the order of first use, after any literal already waiting (`*LDA (7` first) |
| MG07 = MG08 | npl-rev's form (`AD=:L16 / A:=L / B=:D:=6 / CALL L17`, pool words after) against `*SDATA` / `S: *FENTR` / `*)FILL` | the same 8 words |

**Our mac, faults found and fixed** (src/mac, tests in test_mac.c [9b], each seen failing first; mac_unit 832 checks,
brf-check of the npl probes 639 equal): a `]` after body text (`A=6; ]`) did not end the body, so everything after it
was taken into the macro; `)KILL A; A=...` took the whole line as names; `...; )KILL A` after a `;` did not kill;
`SAA -A` with A not defined was no error in a BRF; body lines in the `-L` listing and the `-S` map had their own line
numbers, moving every later line. All 18 MG/MH probes give the real MAC's BRF now, except MG03/MG04 (both error, the
same BRF) and MH05 (the word after the error is not measured). MK01-MK05's BRF still differ from ours: not looked at.
In docs/real-compiler-faults.md.

**Step 1, *FENTR in the text** (disk-reverse `macro_prologues`, `macro_prologues_proved`; tests in test_disk_reverse.py
seen failing first). The `)MCDEF DATA` and `)MCDEF FENTR` lines of 05-SSCOM stand once at the top, word for word. Each
prologue npl-rev writes becomes `*DATA n-1` and `LABEL: *FENTR`: the literal form (`*STD I (ASTCK / A:=L / B=:D:=n /
CALL SPUSH`) as it is, the pool form (`AD=:Lx ... CALL Ly`) when the SUBR's pool holds `DOUBLE POINTER Lx:=ASTCK` and on
the next line `INTEGER POINTER Ly:=SPUSH`, named by the prologues only: that pair becomes `*)FILL`. DATA, not SDATA, for
A=6 too, because SDATA after an earlier A is ALREADY DEFINED (MG03) and no FLEAV is written. Each SUBR with a line
whose words then differ keeps npl-rev's prologue: 32 SUBRs (for example SOUTB, where `GO FAR SPOP` also waits for the
`*)FILL`). FLEAV is not written: one FLEAV kills A, and a routine with a second exit would need A again.

**Task 2.** SDATA (054330), DATA (054400) and ISTCK (054724) are not macro uses: SDATA and DATA make no word at all
(MF01, MH03), and the words there are data (054330 050323; 054400 124005, read as a pointer value by about 200 words)
and an NPL statement (054724 044431, LDA, where ISTCK's first word would be STA I). Why the symbol list has these
names at these addresses is not known.

**Tasks 3 and 4 were not done this round** (time cap): IDEAB/DEABB at 061057 are still data in the map, and TUSRT's
DO..OD form is unchanged.

| | round 23 | round 24 |
|---|---|---|
| words equal / npl errors / routines proved | 54,272 of 54,272 / 0 / 336 of 336 | the same |
| prologues as `*FENTR` / SUBRs that keep npl-rev's prologue | 0 / - | **259** / 32 |
| text lines / `*` lines / longest line | 30,456 / 1,803 / 123 | 29,499 / 2,516 (DATA, FENTR, )FILL lines) / under 128 |
| line_check (each line's words) | 24,436 lines, 0 mismatches | 23,435 lines, 54,272 words, **0 mismatches** |
| pointers named after a declaration outside every SUBR | 121 | 146 |
| the same text from two runs | - | byte-equal |
| probe-set reverse / corpus U / J | 245 / 757 / 545 | not run again: npl-rev and decompile-corpus.py did not change; ctest npl_rev_unit and npl_rev_units passed |
| fresh Release build, ctest -R 'npl|mac' | 14 of 14 | 14 of 14 |

## 25. Round 25: our mac's BRF after an error, the FENTR entries inside MDEAB, *DATA by field name, *FLEAV

Same command and walk as round 24, the walk made again (step 2). **Step 0:** with this round's mac (step 1) and the
round-24 tools the text is byte-equal to round 24's. Probes in `probes-round25/` (MD, MN: NPL sources, `.mac` the real
NPL-1896D's MAC text, `.diag` its console text, `.real-mac.brf` / `.real-mac.log` the real MAC's object and messages for
that text; ND-100 oracle lane, npl-oracle.sh --batch, then ORACLE_MAC=2). Our npl gives the real MAC text of all five,
and our mac the real BRF of all five.

**Step 1, MK01-MK05 (src/mac).** The real objects, decoded group by group: MK02 (`SAA X` before `X=3`) is `LR 170400`,
`LF 170401`, `AFR 000003 000001`; MK03 (X killed, never defined) the same without the AFR; MK01, MK04, MK05 (`SAA -X`,
`SAA 2-X`, ILL. EXPRESSION) are `BEG INHB` and nothing more, the `SAA 1` after it is not in the file. MH05 ends the same
way: INHB at the second FLEAV, and the `)FILL` cells after it are missing. Every INHB in the 622 probe objects is the
last group. Ours wrote `LF` for the SAA with a forward name, no AFR, and `LF` plus everything after for the error word.
Fixed: an argument instruction with a forward name is `LR` with the constant part and gets an AFR when the name is
defined (MAC_FIX_ARG8); the ILL. EXPRESSION word is INHB; brf_write stops after an INHB word. Test [35] in test_mac.c,
6 rows (MK01-MK05, MH05), all 6 seen failing first. mac_unit 838 passed, 0 failed; brf-check of the npl probes 639
equal; all 23 round-24 probes (MG, MH, MK) now give the real MAC's BRF, MG03/MG04/MH05 included. In
docs/real-compiler-faults.md. Not measured: an argument forward reference with a constant part other than 0, or to a
label (the AFR adds label+1 as for a data word; written so, marked in the code).

**Step 2, IDEAB / DEABB.** segment-walk.py `prologue_starts`: a symbol-list start that lies inside a proved routine
of `--entries`, whose five words are the FENTR prologue (STD I, 146145, 146131, SAB n, JPL I) and whose two cells hold
the same values as the prologue at the routine's own entry, is an entry like the proved one. Test in
test_segment_walk.py (4 checks) seen failing first. 17 starts taken: 035250, 035451, 035476, 040336, 041022, 056645,
061057 (IDEAB), 061071, 061101 (DEABB), 067602, 067612, 103720, 103735, 103752, 103767, 104005, 161622. Walk: code
29,142 -> 29,227, not reached 17,518 -> 17,434. IDEAB and DEABB are now `*DATA` / `IDEAB: *FENTR` and NPL statements
(`A:=D=:D27`, `0=:D7`, `A:=L20; GO L2`; `0=:D27`, `A:=3`); CLRDB (035476) is code too. walk-not-reached.txt made
again: 861 number words in 78 runs (was 882 in 84).

**Step M, `*DATA` with a field name.** The real sources use DATA twice, both in 24-SYMBOLIC-DEBUGGER:
`*SDATA`, a `DISP 0` block, `PSID`, then `*DATA FUBU2` (RMAGT) and `*DATA ERRCO` (PT3FUSER). In both the name is the
LAST field of that DISP 0 block (FUBU2 = 29 of 0..29, ERRCO = 13 of 0..13), so A = the frame size. RMAGT also declares
`DISP 24` fields up to 30, so it is not the highest DISP field of the routine: it is the frame's last field. MD01
(`*DATA D31` with `DISP 31; INTEGER D31`) and MD02 (`*DATA 31`) give the same BRF on the real MAC (the DISP field is a
MAC symbol before the DATA line). disk-reverse `macro_prologues`: `*DATA n-1` becomes `*DATA NAME` when the SUBR
declares `DISP n-1; INTEGER NAME`. 174 of 283 DATA lines have a name; 109 keep the number (no field there).
*SDATA is not written: SDATA after an earlier A with no FLEAV between is ALREADY DEFINED A (MG03).

**Step N, `*FLEAV`.** The sources write one FLEAV per routine, at its end (RMAGT line 1305, PT3FUSER `NSGSX: *FLEAV`
line 1408); the other exits jump to it (`GO FAR NSGSX`), and each further routine has its own `*SDATA` / `*DATA`. MN01
(two routines, each DATA / FENTR / FLEAV, the second DATA right after the first FLEAV) and MN02 (the same with
`A:=-6; GO FAR SPOP`, `A:=-10; GO FAR SPOP`) give the same BRF on the real MAC, 0 diagnostics; MN03 (a label on FLEAV)
0 diagnostics. Rule: in the stretch from a *DATA to the next *DATA or RBUS, the one exit `A:=-n; GO FAR SPOP` with n =
that DATA's frame becomes `*FLEAV` (its label kept); a stretch with two such exits keeps both (jumping to one FLEAV
would be other words). MN02's MAC text ends with `)KILL SPOP`: NPL kills SPOP at RBUS after a GO FAR SPOP; a pool
word `INTEGER POINTER Lx:=SPOP` does not kill it (taking it as a kill gave ALREADY DEFINED SPOP after SOUTB). So after a
SUBR whose every GO FAR SPOP is a FLEAV, SPOP stays defined and the next `*SPOP=3776` line is dropped
(`spop_kept_defined`) until a SUBR with a GO FAR SPOP kills it. Tests in test_disk_reverse.py, each seen failing first
(the SPOP test also against the pool-word rule). 47 FLEAV; GO FAR SPOP 82 -> 16, `*SPOP=` lines 82 -> 16.

**Step 3, the 32 SUBRs that kept npl-rev's prologue.** Compiled with every prologue as *FENTR, the words that differ
are pool words one or two places later: the `*)FILL` written in place of the pool pair also puts out the literal of
a GO FAR waiting there (SOUTB: `A:=-6; GO FAR SPOP` comes before the pair). `pool_far_literals`: each GO FAR NAME of such
a SUBR becomes `GO Lz` through `INTEGER POINTER Lz:=NAME`, put where the literal lands (in front of the next `*)FILL`,
else in front of RBUS; one word per name and place, in order of first use), the form npl-rev already writes for a pool
SPOP. `macro_prologues_proved` phase 2 tries this on the refused SUBRs; one whose words still differ gets its phase-1
text back. Test in test_disk_reverse.py seen failing first. 19 of the 32 now have *FENTR; 13 keep npl-rev's prologue
(their differences were not looked into one by one).

**Step 4, TUSRT's DO..OD: not done this round** (time).

**Step 5.** Probe-set reverse (npl_rev_unit_tests): 245 all NPL, 181 with `*` lines, 437 refused of 863 (the same).
Corpus (decompile-corpus.py, held out U41-U45): U 757 of 3196, J 545 of 3179 (the same).

| | round 24 | round 25 |
|---|---|---|
| words equal / npl errors / routines proved | 54,272 of 54,272 / 0 / 336 of 336 | the same |
| routines all NPL | 122 | **124** |
| prologues as `*FENTR` / SUBRs that keep npl-rev's prologue | 259 / 32 | **283** / **13** (19 through pool words for GO FAR) |
| `*DATA` with a field name / `*FLEAV` | 0 / 0 | **174** / **47** |
| text lines / `*` lines / longest line | 29,499 / 2,516 / under 128 | 29,380 / 2,540 / 123 |
| line_check (each line's words) | 23,435 lines, 0 mismatches | 23,337 lines, 54,272 words, **0 mismatches** |
| walk: code / not reached / number words not reached | 29,142 / 17,518 / 882 in 84 runs | 29,227 / 17,434 / 861 in 78 runs |
| our mac on the round-24 probes (MG, MH, MK) | 18 of 23 BRF equal | **23 of 23** |
| mac_unit / brf-check npl probes | 832 / 639 | 838 / 639 |
| probe-set reverse / corpus U / J | 245 / 757 / 545 | the same |
| fresh Release build, ctest -R 'npl|mac' | 14 of 14 | 14 of 14 |

## 26. Round 26: no routine keeps the old prologue, loops with no outside entry, pointer words by name

Same command and walk as round 25. **Step 0:** with this round's build of HEAD da64d344b, the text and the json are
byte-equal to round 25's (walk: code 29,227, not reached 17,434, the same walk file). Probes in `probes-round26/`
(PA: NPL sources, `.mac` the real NPL-1896D's MAC text, `.diag` its console text; ND-100 oracle lane,
npl-oracle.sh --batch, one boot). Our npl gives the real MAC text of all four, byte for byte; 0 errors each.

**Step 1, the 13 SUBRs that kept npl-rev's prologue.** For each one the literals that the `*)FILL` in place of the pool
pair would put out first were listed from our npl's MAC text (one line per MAC line, `lines.map`): in all 13 a literal
of a later line was waiting there, which moved the pool words. Not only GO FAR (round 25): `CALL NAME` is `JPL I (NAME`
(GDEVB, WBLOC, RINDX, RUSER, ROBJE, SETPO, WCI, SMAX, FDINA, WBFBL), `CALL` of the SUBR's own entry too (MOCTA `CALL
MOCTA`, `JPL I (MOCTA`), the `*` lines `*JPL I (215` (GDEVB), `*LDX (6` (MOCTA), `*LDX (14` (WCI), the 20 `*LDA I (`,
`*STA I (`, `*ADD I (`, `*JPL I (` lines of SUSCN, and numbers of NPL statements: `A/\377` is `AND (377`, `T:=2000+A`
`LDT (2000`, `IF X><147715` `LDT (147715`, `A=:X:=43334` `LDA (43334` (RINDX, SETPO, GUIOI, SUSCN). `CALL Q10` with
`DISP 10; INTEGER POINTER Q10` is `JPL I,B Q10`, no literal (taking it as one moved 20,865 lines: measured, then left out).

pool_far_literals now makes a pool word for each of them, where the literal lands, in the order of first use:
`CALL NAME` -> `CALL Lz` (not for a name the SUBR declares or a label that is not an entry); `*JPL I (v` -> `CALL Lz`,
`*JMP I (v` -> `GO Lz`, `*LDA I (v`, `*STA I (v`, `*ADD I (v`, `*LDT I (v`, `*STT I (v`, `*LDX I (v`, `*STX I (v` ->
`A:=Lz`, `A=:Lz`, `A+Lz`, `T:=Lz`, `T=:Lz`, `X:=Lz`, `X=:Lz`, all with `INTEGER POINTER Lz:=v`; `*LDX (v` -> `X:=Lz`
with `INTEGER Lz:=v`; a measured number literal of a statement -> `INTEGER Lz:=n` in its place (phase 3 of
macro_prologues_proved: the numbers come from the MAC text of the phase-2 compile, `measured_number_literals`). A
value of 100000 or more is written negative, as npl-rev writes pool words. At most 8 names on a `=?` line (SUSCN's
first try had one line over 127 characters: TOO LONG INPUT LINE, our npl). Real NPL-1896D, PA01: every one of these
forms with an outside name (`*SUSDN=146300`, `INTEGER POINTER L7:=SUSDN`) gives `JPL I L5`, `LDA I L7`, `STA I L7`,
`ADD I L7`, `LDT I L7`, `STT I L7`, `LDX I L7`, `STX I L7`, `LDX L10`, `JMP I L6`; PA03: `A/\L1` is `AND L1`,
`IF X><L2` `LDT L2` and the same compare, `T:=L1+A` `LDT L1` as `T:=2000+A` is `LDT (2000`. Tests in
test_disk_reverse.py, each seen failing first (4 checks). The words of every SUBR are proved by the whole compile, a
SUBR whose words still differ gets its earlier text back.

Result: **302 prologues as *FENTR, 0 SUBRs keep npl-rev's prologue** (13 before; 32 SUBRs now have pool words for
their literals). The json key `SUBRs whose literals went to pool words for *FENTR (pool_far_literals)` replaces the GO
FAR key of round 25; `SUBRs whose prologues stay` is 0, so there is no SUBR left to give a reason for.

**Step 2, DO..OD with an outside entry.** Counted on the whole text (`loop_entry_counts`): 121 DO..OD loops, 9 with a
label in the body that a GO outside the loop names (FINDQ, TUSRT, ERLIS, COBJE twice, CRUSE, CRFRI, DLFRI, SFRIA).
PA02 (real NPL-1896D): `DO / X:=10015 / WHILE A><0 / A:=2 / OD` and `L1: X:=10015 / IF A=0 GO L2 / A:=2 / GO L1 /
L2:` give the same words (LDX (10015, JAZ, SAA 2, JMP back). disk-reverse `open_loops`: the innermost such loop is
written with labels: the DO line becomes a label on the first statement (its own label if it has one), OD becomes
`GO` to it, each WHILE c of the loop becomes `IF not-c GO` a label on the statement after OD. Only conditions whose
opposite is one relation are taken (`=`/`><`, `>=`/`<`, BIT/NBIT); `open_loops_proved` compiles the text and gives a
SUBR whose words differ its DO..OD back. Test in test_disk_reverse.py seen failing first. **8 of 9 loops opened; 1
stays:** FINDQ, `WHILE A>>=X`, whose opposite is not one NPL relation (not measured). TUSRT now reads:

    TUSRT: *FENTR
           CALL GSYSI; GO L5
           *LDA I (146274                            % CUSER or XSTZ, R3
           IF A=T GO L3
    L10:   X:=10015
           CALL GMUSI; GO L7
           IF A=0 GO L11
           GO L2

**Item O, pool pointer words still a number** (from the coordinator, from the carving session; checked here). Each
`INTEGER POINTER Lx:=number` of the text (589), by what the text shows (`name_pointer_words`):

| result | count |
|---|---|
| read as data too (not only `CALL Lx` / `GO Lx`) | 307 |
| no list name at the value (most are code of the pointer's own SUBR: MDEAB L22 061373, L24 061367) | 191 |
| several list names (000215: ER126, ERRFA, GSGFP) | 28 |
| one list name, but not defined where every SUBR sees it (a label inside a SUBR is killed at RBUS) | 38 |
| **named now** (one list name, an entry on a SUBR line at that address, or an outside `*NAME=v` line) | **25** |

MDEAB: `CALL L21; GO L3`, `CALL L23; GO L24`, `CALL L25; GO L24` now read `L21:=REMCH`, `L23:=GFILI`, `L25:=GFIAC`;
`GO L22` / `GO L24` stay numbers (061373, 061367: code inside MDEAB, no list name). PA04 (real NPL-1896D): a pool
word naming an entry of an earlier SUBR (`L1:=GDIRT`) and of a later SUBR (`L2:=LATER`): 0 errors, the names in the MAC
text. All 25 proved by the whole compile (`name_pointer_words_proved`; a SUBR with a differing word gets its numbers
back: none did). Test in test_disk_reverse.py seen failing first. The counts are in the json (`pool pointer words ...
by result`).

**Item P, DISP field names from the real source units: not done, measured why.** The family rule of the corpus work
(decompile-corpus.py `family_names`, round 16) needs training routines whose MAC operands name their B fields; the 70
listing files of NDInsight SINTRAN NPL-SOURCE/NPL and NPL-SOURCE-2/NPL hold the source and the addresses, no MAC lines.
More: of the 426 SUBR entry names of this text, 9 stand as a label in those listings (BIOAC, CALAB, CLOFI, RDISK, RMAGT,
SETAL, SLRMO, SPARM, WDISK; RMAGT and 3 more in 24-SYMBOLIC-DEBUGGER), so the file system's own source is not among
them. Names taken from other units' frames would be names of other routines' fields: GUESS, NOT VALIDATED, so none
was written. 0 fields named.

**Step 3, the number words not reached.** segment-walk.py made again, with the round-14 JSON as entries (as before)
and with this round's JSON as entries: both give the same walk (code 29,227, not reached 17,434; walk file byte-equal
to round 25's), and `--not-reached` on this round's text gives the same list: **861 number words in 78 runs**
(walk-not-reached.txt unchanged). Why, by the word in front of the run:

| in front of the run | words | runs |
|---|---|---|
| a direct jump (JMP) | 369 | 29 |
| a far jump (JMP I) | 259 | 15 |
| a direct jump, code only if calls return | 98 | 5 |
| a word not reached that is a statement or declaration of the text | 88 | 22 |
| a data word | 20 | 4 |
| EXIT | 20 | 1 |
| a far jump, code only if calls return | 7 | 2 |

No reached word jumps or falls into any of these runs; the rules of this round change the text, not the words the walk
reads, so they could not reach more.

**Not in this round:** no change to src/mac or src/npl; no new fault of the real compilers. The json's
`star_lines_by_reason` is counted before the prologue step, as in rounds 24 and 25, so it still counts the `*` lines
that pool_far_literals made into statements (`star_lines_by_kind` is of the final text: LDA 76 -> 67, STA 44 -> 36,
JPL 71 -> 65, LDX 42 -> 40, ADD 13 -> 12, DATA and FENTR 283 -> 302, )FILL 244 -> 257, *SPOP=3776 16 -> 6).

| | round 25 | round 26 |
|---|---|---|
| words equal / npl errors / routines proved | 54,272 of 54,272 / 0 / 336 of 336 | the same |
| routines all NPL | 124 | 124 |
| prologues as `*FENTR` / SUBRs that keep npl-rev's prologue | 283 / 13 | **302 / 0** |
| DO..OD loops entered from outside their body | 9 of 121 | **1 of 113** (8 as labels and GO) |
| pool pointer words named this round | - | **25** (of 589 numbers) |
| text lines / `*` lines / longest line | 29,380 / 2,540 / 123 | 29,369 / 2,555 (19 more DATA and FENTR pairs, 21 `*` lines fewer) / 123 |
| line_check (each line's words) | 23,337 lines, 0 mismatches | 23,305 lines, 54,272 words, **0 mismatches** |
| walk: code / not reached / number words not reached | 29,227 / 17,434 / 861 in 78 runs | the same |
| the same text from two runs | byte-equal | byte-equal |
| probe-set reverse (npl_rev_unit_tests) | 245 all NPL, 181 with `*`, 437 refused of 863 | the same |
| corpus U41-U45 / J, statements equal (fresh corpus from npl_rev_units_tests, decompile-corpus.py) | 757 of 3196 / 545 of 3179 | the same |
| test_disk_reverse.py | 0 failed | 0 failed (6 new checks, each seen failing first) |
| fresh Release build, ctest -R 'npl|mac' | 14 of 14 | 14 of 14 |

## 27. Round 27: who reaches the runs not reached, two more traces, pointer words with several list names

Same command and walk as round 26, with `--executed` given twice (segment-walk.py now takes it more than once: the
round-17 file `trace-executed.txt` and this round's `trace-executed-r27.txt`). **Step 0:** with this round's build of
HEAD e66102dee, the text, the json and walk-not-reached.txt are equal to round 26's (line ends aside).

**Step 1, who reaches the 78 runs, searched over the whole of L07.** Measured, with the evidence:

- Which code can jump into 006-S3FS at all: segment-facts.json gives S3FS page table 4, 026000-177777, and no other
  segment on page table 4 (S3SFS, the saved copy, is on page table 1). So only S3FS itself and the resident part
  below 026000 can reach a run; a word of another segment holding a run address names that segment's own code.
- Symbol lists: no name of 006-S3FS.symbols.txt (FILSYS-SYMBOLS) lies at or inside a run. The 646 names of other
  lists (SYMBOL-1-LIST, SYMBOL-2-LIST, RTLO, N500, XMSG) at run addresses belong to other segments: BOBOR 066765
  (OFRND run) is, in the kernel browser (sintran-L07.json), the word 032062 `STF ,X 62`, which only S3SRPIT and
  S3IRPIT hold there; S3FS holds 040404.
- The resident: one indirect jump through a cell holding a run address, 014156 `JPL I *+5` (cell 014163 = 066765),
  in BABOR, which calls BOBOR of S3SRPIT (above): not S3FS. The other resident cells with run values are read as data
  (AND, STX, MPY) or are the instruction words 135016-135052 / 172770-173013 that the WBDIO and TRAPR runs' addresses
  happen to equal.
- S3FS itself: every word that holds a run address and that the walk reads as data is an operand of an LDF/LDA of a
  pool or code word (055203 holds 037447, read as part of an LDF triple), or text (043401 `WO`, 053517); no table of
  addresses was found. The indirect jumps into runs (037354, 100000, 172342-172352) stand in words the walk does not
  reach.
- The kernel browser: MON 33B and 341B have handlers at run addresses (037246, 066463), on page table 10 (RPIT); the
  3 interrupt entries at run addresses are on page tables 12 and 15. No routine of segment 006-S3FS in the kernel
  browser starts at, calls or jumps into a run.
- NDInsight carvings: the mon-analysis and file-system-s3fs notes that name run addresses describe the code there
  (WOBJE 056046-056054, SOFT 066464-066501), but none names a caller; 321B's `066455B` is in S3CP.

Result: **no run is reached from outside**, and no run starts at a list name. What stops the walk, read for every run:
69 of the 78 runs stand after `CALL X; GO error`, where X's return to L+1 is not shown. The calls that make X "open"
were followed down: ERRFATAL (000215, ERRFA: IOF, the registers saved through an EXR, then POF and an indirect jump
with paging off, so its next word is physical memory the walk does not hold), `JPL I 10,B` (a routine called through
a frame word, 035664 in RBUF), `JPL ,X` (031440) and EXR (051405). That ERRFATAL never returns is GUESS, NOT
VALIDATED (the sources only say `% SHOULD NOT CONTINUE HERE ON LEVEL 1`, 5P-P2-MON60.NPL line 1043), so it was not
taken as a rule.

**Step 2:** with no outside entry found, no run was written as statements from step 1.

**Item X (from the carving session), pointer words with several list names.** name_pointer_words takes the rule of
the literals (hand check B): the name the real sources under NDInsight SINTRAN write most (`source_use_counts`,
`pick_by_count`). A name the text does not define gets one outside line `*NAME=v % outside value` after the outside
lines of the head (`add_outside_lines`); a tie or no use keeps the number with every name in the comment, as for
`CUSER or XSTZ`. Tests in test_disk_reverse.py (2 checks) seen failing first. Of the 28: **20 named** (ERRFA 15 times
for 000215 = ER126 / ERRFA / GSGFP, 24 uses against 0; SP03J, MFINI, FDID2 twice, 5TFST), 5 outside lines (5TFST, ERRFA, FDID2, MFINI, SP03J); **8 ties or no use**, the
names in the comment (`ER221 or GETMT or UCOBC`, `ER219 or GETRW or S2MAD`, `GBGSZ or RINDX` 3 times, `F1262 or RFORT`,
`IDEAB or T140R`, `DALTO or UCACH`). The whole text: 54,272 of 54,272, 0 errors, line_check 0; no SUBR
got its numbers back. DISP field names stay D-numbers (the file system's source is not there, confirmed).

**Step 3, two more traces** (trace-L07.md, round 27): a copy of nd100x's SMD0.IMG, booted with `--trace`, each fetch
counted by (P, word, level). Programs that do their own file calls: MAC-1628C assembling a file of the pack
(`)9ASSM T1:SYMB,"T1:LIST","T1:BRF"`, 0 diagnostics: it reads one file and writes two), BRF-LINKER-C01 (PROGRAM-FILE,
LOAD of that BRF, "No main entry"), FIND-FILE, and commands: COPY-FILE, EXPAND-FILE, SET-PERIPHERAL-FILE, OPEN-FILE /
CLOSE-FILE, SET-TEMPORARY-FILE, SET-FILE-ACCESS, RENAME-FILE, DELETE-FILE, CREATE-USER, GIVE-USER-SPACE,
CREATE-FRIEND, SET-FRIEND-ACCESS, DELETE-FRIEND, RENAME-USER, TAKE-USER-SPACE, SET-DEFAULT-FILE-ACCESS,
SET-USER-PARAMETERS, DELETE-USER, LIST-USERS, LIST-SPOOLING-QUEUE, SAVE-DIRECTORY (left at its first question).
2,289 addresses of S3FS ran (10,264 in all) that the round-17 trace had not seen, all on level 1. **82 words of 8 runs ran**: FREA
100031-100102 42 of 42, WOBJE 056046-056127 25 of 50, GIUSE 144715-144727 10 of 11, CRUSE 143702, RNUSE 144162, TAUSE
145333, CRFRI 147101, DLFRI 147250 (1 of 1 each). With them as entries (read_executed, level 1 only) the walk reads:
code 29,227 -> 30,658, not reached 17,434 -> 15,996. These 8 runs are code now, and the text made from this walk has
them as statements: routines all NPL 124 -> 129, `*` lines 2,560 -> 2,446, 334 SUBRs (81 joins, was 79), all proved.

**Step 4, the runs left: 753 number words in 70 runs** (861 in 78), by the word in front:

| in front of the run | words | runs |
|---|---|---|
| a direct jump (JMP) | 325 | 26 |
| a far jump (JMP I) | 209 | 14 |
| a direct jump, code only if calls return | 98 | 5 |
| a word not reached that is a statement or declaration of the text | 74 | 18 |
| a data word | 20 | 4 |
| EXIT | 20 | 1 |
| a far jump, code only if calls return | 7 | 2 |

The walk made with this round's json as entries gives the same walk (the only difference in walk-not-reached.txt is
the piece name of 112221, RV12 for RV14, from the new json).

**Not in this round:** no change to src/mac or src/npl, no new fault of the real compilers. The git index was not
written to; one `git diff --stat` was run to count the change (it may refresh the index's file times only).

| | round 26 | round 27 |
|---|---|---|
| words equal / npl errors / routines proved | 54,272 of 54,272 / 0 / 336 of 336 | 54,272 of 54,272 / 0 / **334 of 334** (81 joins) |
| routines all NPL | 124 | **129** |
| text lines / `*` lines / longest line | 29,369 / 2,555 / 123 | 29,442 / **2,446** / 123 |
| line_check (each line's words) | 23,305 lines, 0 mismatches | 23,352 lines, 54,272 words, **0 mismatches** |
| pool pointer words with several list names | 28 kept | **20 named, 8 with the names in the comment** |
| runs reached from outside (step 1) | - | 0 |
| walk: code / not reached | 29,227 / 17,434 | **30,658 / 15,996** |
| number words not reached | 861 in 78 runs | **753 in 70 runs** |
| probe-set reverse (npl_rev_unit_tests) | 245 all NPL, 181 with `*`, 437 refused of 863 | the same; 650 checks, 0 failed |
| corpus U41-U45 / J, statements equal | 757 of 3196 / 545 of 3179 | the same (fresh corpus) |
| test_disk_reverse.py / test_segment_walk.py | 0 failed | 0 failed / 0 failed |
| fresh Release build, ctest -R 'npl|mac' | 14 of 14 | 14 of 14 |

## 28. Round 28: what ERRFATAL does, POF in the walk, EXR through a loop, the runs left by reason

Same command and walk as round 27 (`--executed` twice), plus the new `--physical physical-L07.txt`. **Step 0:** with
this round's build of HEAD 6afe474d7 and the walk run without `--physical` (before the framed-MIN rule of step 3b was written) gives the counts of
round 27 (code 30,658, not reached 15,996), and the text is round 27's text byte for byte (line ends aside).

**Step 1, ERRFATAL (resident 000215, ERRFA), read word by word.** Two sources: the carve (resident
SINTRAN-DATA_commoncode.bin) and the memory of a running L07: a copy of nd100x's SMD0.IMG booted with `--debugger` on
a port of its own, physical memory read through the debugger (`phys:`). The words read are in `physical-L07.txt`
(physical 000000-000333 and 031300-031477). Physical 000000-000333 equals the carve in 219 of 220 words; the one
difference is the data word 000071 (carve 000000, running 000001), which ERRFATAL does not use.

| words | what they do |
|---|---|
| 000215-000221 | IOF; STX I (000317 = 000206); STF I (000320 = 000207); COPY SL DA; STA I (000321 = 000212): X, T, A, D and L saved |
| 000222-000225 | SAX 0; LDA I ,X (000322 = 000205, which holds 150000); COPY SA DD; COPY DX: D = 150000, X = 0 |
| 000226-000240 | SAT 17; SKP SX DT GRE (on while 17 >= X); the loop: T = D OR X, EXR ST, STA I ,X (000323 = 000165), AAX 1. X counts 0..17, so EXR runs TRA 0 .. TRA 17: the internal registers go to 000165-000204. TRA only loads A |
| 000241-000243 | POF; LDA (000324 = 000074); JPL I (000325 = 031346): paging off, then a call into PHYSICAL memory |
| physical 031346-031372 | prints the text at A (here 000074, `System malfunction. Sintran halt in ERRFATAL. L-reg: '`), one byte at a time, up to the `'`; the caller's L is kept in 031345 and the routine returns through it (031360 JMP I *-13) |
| physical 031377-031417 | prints A as an octal number; returns through 031376, where it kept L |
| physical 031441-031447 | writes one character to the console (IOX 306/305) and EXITs |
| 000244-000307 | prints the saved L, the page tables (PGS), the level and the rest of the halt text through the same two routines |
| 000310-000313 | LDA I (000321 = 000212): A = the saved L; COPY SA DL; LDX I; LDF I: L, X, T, A and D put back |
| 000314-000316 | PON; WAIT; JMP *-2 |

So no word of ERRFATAL returns to its caller: after the halt text it puts the registers back, gives up its level
(WAIT) and, if the level is ever started again, runs PON and WAIT again, for ever. This is from the words. One way out
is NOT read from words: another level writing this level's P register (IRW). Nothing in the walk models that, for
any code, so it is not taken as a way out here either; that no SINTRAN level does so for an ERRFATAL level is GUESS,
NOT VALIDATED.

**Step 2, the three others.** Read from the S3FS words; none can be settled from the words.

- `JPL I 10,B` at 035664 (RBUF): 035642-035644 `LDX 11,B; LDA 14,X; STA 10,B`: word 10 of the frame is word 14 of the
  record that frame word 11 points to. A routine address taken from a record at run time; the words do not say which.
- `JPL ,X` at 031440: 031434-031440 `STX 132,B; BSET; LDX I 17,X; BSET ONE 0; JPL ,X`: X is read through word 17 of
  a record; a run-time value.
- `EXR SA` at 051405: 051374-051404 `LDT ,X; AAT 1; SKP DT EQL; ...; AAT -1; ADD *+42`: A = a word from a table at X,
  plus a constant; the table's words are data read at run time, so the values are not proved.

No emulator stop was made at these three: one run shows the values of one run, and the walk needs every value.

**Step 3, into segment-walk.py** (tests in test_segment_walk.py, 6 new checks; the POF, PON and EXR-loop checks were
seen failing first; the other 3 passed with the old code too, as they should):

- POF and PON. Physical memory is its own address space in the walk (`PHYS` + address). After POF the next word is
  fetched from physical memory at the same address; PON goes back to the paged words. `--physical FILE` gives the
  physical words (`read_physical`). Before this, the walk read the S3FS word at 031346 as ERRFATAL's callee: S3FS
  words were walked as code that never runs there.
- EXR through a loop (`exr_flow`): when the old rule (one straight run of words) does not prove the register, the
  values of A, D, T and X are carried forward from the first word nothing above falls into, every way round the
  loop, until they stop growing. `SKP Ss Dd GRE/LST/EQL/UEQ` narrows them on each way (GRE skips when d >= s, LST
  when d < s, from the real NPL-1896D probes of round 14). It is used only when every value is a bit operation, a
  skip or TRA, and it is dropped when a reached word outside those words jumps into them (not to the first one).
  ERRFATAL's EXR is the case: TRA 0 .. TRA 17.

With both, the walk reads ERRFATAL to its end: 000215-000241, physical 000242-000314 and 031346-031447, then
000314-000316. **It returns nowhere** (`returns(000215)` is empty, was open). The text made with this walk was round
27's text byte for byte, and the not-reached list did not change (753 words in 70 runs): showing that ERRFATAL does not
return takes one unknown path away from X, but adds no return to L+1.

**Step 3b, why X did not come back past the GO (asked by the coordinator).** Four of the X's were followed down, path
by path, with ERRFATAL closed: 053410, 035531, 036511, 055750. In each, the path that would come back to L+1 goes
through a call of 036616 (directly, or through 051120, 034557, 035531), and 036616 returned "open" only. 036616 is a
framed routine whose two ends are `JMP I *+21` at 036730 through the SPOP cell 036751 (holds 003776), one with one
`MIN 4,B` before it (L+1), one without (L+0). The walk did not follow that cell, because it counted 036751 as written,
and the only word that writes it is 037075 (000254, read as `STZ *-124`). 037075 is inside a pool of pointer words
(037062-037077: 003752, 050124, 036511, 034557, 035476, ..., 003776). The walk reached it, in its first pass, as the
SKIP of `MIN 4,B` at 037060: the walk took every MIN as a possible skip.

`MIN 4,B` in a framed routine adds 1 to word 4 of the frame, the caller's L (the push routine keeps it there, 003754
`STD 4,X`; any other write of 4,B or of B already makes the path open). It skips only when the word becomes 0, that is
for a caller at 177774-177777 (L + up to 3). The routine runs on page table 4, where those addresses are words of the
zero tail of 006-S3FS (173566-177777, all 000000), so no JPL stands there. So this MIN never skips. segment-walk.py
`framed_min`: every `MIN 4,B` that returns() meets on a framed path (B still the frame) goes on at P+1 only, in
returns() and in the walk; run() reads the returns of every entry first, so entries nobody calls are covered too, and
walks again until the set stops growing. Tests (2 checks) seen failing first.

| walk | round 27 | POF, EXR loop | + framed MIN |
|---|---|---|---|
| code / both | 30,658 / 179 | 30,669 / 168 | **30,874 / 89** |
| data / not reached | 6,601 / 15,996 | 6,622 / 15,997 | **6,869 / 14,129** |
| code if calls return / both if calls return | 776 / 62 | 776 / 40 | 2,271 / 40 |
| open paths in the segment / stops | 1,355 / 4 | 1,226 / 2 | 1,227 / 2 |
| starts accepted / refused | 541 / 353 | 541 / 353 | **542 / 352** |

From the POF step alone (34 words): the browser's rule (a call always goes on at P+1) went on after `CALL ERRFATAL`
at 034617, 046337 and 050400 into words that other code reads as data (034557 `STD I *+41` names 034620, 046234
`STD I *+104` names 046340, 050354 `STD I *+25` names 050401). With ERRFATAL shown not to return, those words are
data only (21), the words they wrote are code only (11), 065640 after the call at 065637 is no longer reached, and
034617 stays code only if calls return. The "code if calls return" class grew in the last step because the
browser-rule walk shares the framed-MIN rule; it is not used for the text.

**The text made with the last walk:** 54,272 of 54,272 words equal, 0 npl errors, 334 of 334 routines proved, line
check 23,334 lines and 0 mismatches, routines all NPL 129, `*` lines 2,446 -> **2,404**. walk-not-reached.txt from this
walk and text: **507 number words in 52 runs** (753 in 70).

**Step 4, the runs left, by reason** (each run once, by the first call in the three words in front of it):

| why the run is not reached | words | runs |
|---|---|---|
| CALL X; GO: every path of X ends in calls whose returns are not known, with no computed jump, EXR or unknown cell under them (the walk's own limits: a call cycle, 50 calls deep or 20,000 states; which one is not checked) | 162 | 5 |
| the CALL in front of the run is not reached itself | 118 | 20 |
| CALL X; GO: X has the EXR at 051405 and a JPL target computed at run time | 64 | 2 |
| CALL X; GO: **every path of X is known and none returns past the GO** (X returns to L+0 only: the push routine 003752 twice, 013605, 004735) | 62 | 4 |
| CALL X; GO: X has a JPL target computed at run time (JPL ,X 031440, JPL I 10,B 035664 and others) only | 47 | 6 |
| CALL X; GO: X has an EXR, a JPL ,X, P set from a register and a far jump through a cell not known | 20 | 4 |
| no call in front: EXIT | 20 | 1 |
| no call in front: a data word | 5 | 4 |
| no call in front: a direct jump | 4 | 3 |
| no call in front: a word not reached | 3 | 1 |
| no call in front: a far jump | 2 | 2 |
| all | 507 | 52 |

In the row "every path of X is known" the call is proved to come back to the GO only, so those 62 words are reached
only if a word jumps into them; the walk found none. The physical return jumps at 031360 and 031417 are listed as
open by the walk (their cells are written), but returns() reads them as returns to the saved L, so they are not
counted as reasons.

**Checks at the end** (fresh Release build in a folder of its own, deleted afterwards):

| check | round 27 | round 28 |
|---|---|---|
| words equal / npl errors / routines proved | 54,272 / 0 / 334 of 334 | the same |
| line_check | 23,352 lines, 0 mismatches | 23,334 lines, **0 mismatches** |
| `*` lines / routines all NPL | 2,446 / 129 | **2,404** / 129 |
| number words not reached | 753 in 70 runs | **507 in 52 runs** |
| probe-set reverse (npl_rev_unit_tests) | 245 all NPL, 181 with `*`, 437 refused of 863 | the same; 650 checks, 0 failed |
| corpus U41-U45 / J, statements equal | 757 of 3196 / 545 of 3179 | the same (fresh corpus) |
| test_segment_walk.py / test_disk_reverse.py | 0 failed | 0 failed (8 new checks) / 0 failed |
| ctest -R 'npl\|mac' | 14 of 14 | 14 of 14 |

**Not in this round:** no change to src/mac, src/npl or disk-reverse.py; no new fault of the real compilers. The git
index was not written to, but one `git diff --stat` was run from Windows git by mistake (read only; it may refresh the
index's file times).

## 29. Round 29: L + n in the walk, pointer cells are not code, the runs left by reason

Same command and walk as round 28 (`--executed` twice, `--physical physical-L07.txt`, the round-14 JSON e113e5f63 as
entries). **Step 0:** with this round's build of HEAD ce219ec04 the text is round 28's text byte for byte, and the walk
gives round 28's counts (code 30,874, not reached 14,129) and 507 number words in 52 runs. One name in
walk-not-reached.txt differs (112221: RV14 here, RV12 in the committed list): the names come from the `--entries` JSON.

**Step 1, group 1 (162 words, 5 runs: FFILI 86, SSFOR 41, 500RD 32, LOCKQ 2, READQ 1).** No walk limit (depth,
cycle, 20,000 states) stops them. Each X ends in code that returns to the caller's L + 1 in a way the walk did not
follow, because it kept only "this register or word holds the caller's L", never "holds L + n":

- 027622 (called by 101451, under 500RD's 101373): `IOF ... ION; RADD AD1 DL; EXIT`. ND-06.014: `RADD AD1 <sr><dr>`
  is dr := dr + sr + 1, and RINC 146400 is RADD AD1, so 146404 is L := L + 1: a return to L+1.
- 026116 / 026125 (called by 034032 SSFOR and LOCKQ, 034147 FFILI and READQ): 026255 `COPY SL DA`; 026256 `STA I *+46`
  (cell 026324 -> word 165112) keeps the caller's L; L is then used for other values (026260 `COPY SA DL`); 026272
  `LDA I *+32` reads the same word back, 026273 `AAA 1`, 026274 `COPY SA DL`, 026301 `EXIT`: a return to L+1.

segment-walk.py `l_flow`: a holder may hold the caller's L + n (n up to 3), kept as `("+", n, holder)`; `AAA/AAT/AAX k`
add k, `RADD AD1 Dr` adds 1, copies, stores and loads carry the n; EXIT returns to L+n, 146542 to L+n+1, a `JMP I`
through the word that holds L + n to L+n. Tests (3 checks) seen failing first.

**Step 1b, the 88 DSCON words this lost (asked by the coordinator).** With step 1, 034032 returns to L+1 too, so the
walk reached SSFOR 167232 on, and from there `167267 CALL 034147` (L+0 is real by the words: 026203 `JMP I` -> 026277
`LDA *+5; MON 123; EXIT`), `167270 JMP *+25`, `167317 CALL 034062`. 034062 returns to L+1 only by its words: push,
`CALL 004735` (resident: saves registers, `IRW 22` writes level 2's P, `MST PID`, EXIT to L+0), `CALL 026277` (L+0),
`MIN 4,B`, SPOP. L+1 of 167317 is 167321, the routine's literal pool (147417, 003752, 053047, 165171, ...). The walk
went on through the pool; 167327 (000235, read as `STZ *-143`) counted as writing 167164, the cell of `167021 CALL
165171`, and that call was no longer followed: 167023-167156 lost "code". Which of the two returns never happens on that
path is a run-time question; the five traced boots ran 167012-167022 and none of 167232-167340. The same kind was
older: `056557 MIN 35,B` skips onto the pool 056561-056575.

segment-walk.py `cell_words`: a word that a reached `JPL I` or `JMP I` (P-relative) uses as its pointer cell is not
walked as an instruction; a path onto one stops and is listed in the walk's JSON ("pointer cells not walked as code").
The cells are a fixed point of the final code (not a union; a set met twice stops the walk loudly), and a pass that
finds new cells walks again before any of its writes is kept. Assumption, stated in the tool: no such word is ever run.
Evidence for it, not proof: before the rule 22 such words were reached as code, and none of them ran in the five traced
boots. Test (1 check) seen failing first. Result: all 88 DSCON words are code again; the only words that were code in
round 28's walk and are not now are the pool 056561-056575 (13, now data). 13 paths stop at a cell (005035, 026566,
027042, 054331, 056561, 102617, 106177, 127110, 164734, 164737, 165030, 166001, 167322).

| walk | round 28 | + L + n | + pointer cells |
|---|---|---|---|
| code / both | 30,874 / 89 | 31,742 / 120 | **31,905 / 68** |
| data / not reached | 6,869 / 14,129 | 7,143 / 12,938 | **7,204 / 12,846** |
| code if calls return / both if calls return | 2,271 / 40 | 2,289 / 40 | 2,234 / 15 |
| open paths in the segment / stops | 1,227 / 2 | 1,251 / 2 | 1,256 / 1 |
| starts accepted / refused | 542 / 352 | 544 / 350 | 544 / 350 |
| number words not reached | 507 in 52 runs | 378 in 44 | **341 in 43** |

The text after each step: 54,272 of 54,272 words equal, 0 npl errors, 334 of 334 routines proved, line check 0
mismatches (23,334 lines after step 1, 23,322 after step 1b); `*` lines 2,404 -> 2,280 -> **2,242**; routines all NPL
129 -> 133 -> **134**.

**Step 2, group 2 (the CALL in front is not reached itself; now 114 words in 16 runs).** What stands in front of each:

| in front of the call that is not reached | words | runs |
|---|---|---|
| a call of 034557, whose returns are open: 034613 calls 011236. 011236 keeps the caller's L in word 011234 (`COPY SL DX; STX *-7`), calls 011175, reads it back and EXITs; but 011175 stores `STA 22,X` with X read from the resident word 004007 at run time, and `STDTX`, so the words do not show that 011234 survives (SSIZE 3 + 1, GSSIZ 69, COPAG 1, CRDIR 2) | 76 | 5 |
| a call of 011236 itself (RMAGT) | 1 | 1 |
| a far jump `JMP I` to other code (RV2 051647, CPFIL 073643) | 16 | 2 |
| P set from a register, `RADD ST DP` at 111577 (MFFSC, twice) | 10 | 2 |
| a direct `JMP` over the words (CRDIR 137361, RNDIR 140074, CHPAG 154622) | 5 | 3 |
| a call of 042003, which returns nowhere by the walk (no path of it returns; CHUSE 1, CHBIT 4, CHOBJ 1) | 6 | 3 |
| all | 114 | 16 |

**Step 3, group 3 (62 words, 4 runs: WNKER 134727-134765 31, WBDIO 135016-135052 29, SOUTB 031051 1, WRITQ 034125 1).**
X is known: the push routine 003752 (twice), 013605, 004735, each returning to L+0 only, so the GO after the call is
always taken. Searched over S3FS and the resident words: no direct jump, skip or call lands in those words (the only
hits, 135554 and 135633, are pool words holding 135010, read as JPL only by the search). Measured: none of the 62
words was fetched, on any level, in the five traced boots (trace-executed.txt: three boots, round 17;
trace-executed-r27.txt: two boots, round 27; boot, log-in and the file commands listed in trace-L07.md). The words of
WNKER and WBDIO read as an error-report tail: `LDA I; JAZ; CALL` an inline-text routine, the texts
`Nucleus error no (oct.): '` and `$BDIO error no (oct.): '` and `: at address '`, then `LDA 2,B; CALL; CALL`,
`LDA 4,B; AAA -1; CALL; JMP`. That they look like code is not taken as proof (the coordinator's and the carving
session's rule): no word of them ran and nothing reaches them, so all 62 stay number words with their reason. No
breakpoint run on a new copy of SMD0.IMG was made this round (time); it would cover boot and the same commands only.

**Step 4, group 4 (behind run-time jumps; now 131 words in 12 runs: 84 with the EXR 051405, 47 with run-time JPLs
only).** Read in S3FS's own words, nothing modelled:

- `EXR SA` at 051405: A = a word of the table at X (`LDT ,X; AAT 1; SKP DT EQL`) and a counter, plus 175206
  (`BSKP ONE 0 DT`, the word at 051446): the values are BSKP on one bit of T, the bit from A. A comes through a loop
  from `10,B` and `COPY SL DD` / `SHT` arithmetic, so the words do not prove the set of values.
- `JPL I 10,B` at 035664 (and 035723, 036135): word 10 of the frame is word 14 of the record that frame word 11
  points to; who wrote that record word is not in these words.
- `JPL ,X` at 031440: X is word 17 of a record; the same.
- `JPL I 11,B` at 034123 (behind 070762 FCL2 1 and 076545 GPAGE 5): 034120 `LDA *+22; STA 11,B` puts the word at
  034142 into frame word 11, then `034122 CALL 004735` (which writes no `,B` word), then `JPL I 11,B`. This one may be
  provable from the words; it is NOT modelled yet (no time this round), GUESS, NOT VALIDATED until a rule and its test
  exist.
- 036556 (behind SAVDI 19 + 18 + 3): a run-time JPL, not read further this round.

The carving session confirms the three words 035664 = 135410, 031440 = 136000, 051405 = 140650 in its carve and knows
no table for their targets.

**Step 5, every group of the number words not reached** (walk-not-reached.txt of this round; each run once, by the
first call in the three words in front of it):

| why the run is not reached | words | runs |
|---|---|---|
| the CALL in front is not reached itself (table of step 2) | 114 | 16 |
| CALL X; GO: X has the EXR at 051405 (and run-time JPLs) | 84 | 6 |
| CALL X; GO: X is known and returns to L+0 only; no word reaches the run and none of it ran in the traces (step 3) | 62 | 4 |
| CALL X; GO: X has a JPL target computed at run time only (034123, 036135, 036556) | 47 | 6 |
| no call in front: EXIT (TRAPR 172770) | 20 | 1 |
| no call in front: a data word (RV5 three runs, TUSRT) | 5 | 4 |
| no call in front: a direct jump (COMEN, SINBT, CRDIR 137456) | 4 | 3 |
| no call in front: a word not reached (MFFSC 111610) | 3 | 1 |
| no call in front: a far jump (WDIEN 107363, RV14 112221) | 2 | 2 |
| **all** | **341** | **43** |

Group 1 of round 28 (calls whose returns were not known, 162 words) is empty now. Some X of the EXR rows also meet a
call cycle (020274 -> ... -> 077230 -> 020274: `returns` counts a call back into a routine on its own stack as open);
they have an EXR or a run-time JPL as well, so that limit alone decides no run.

**Checks at the end** (fresh Release build in a folder of its own, deleted afterwards):

| check | round 28 | round 29 |
|---|---|---|
| words equal / npl errors / routines proved | 54,272 / 0 / 334 of 334 | the same |
| line_check | 23,334 lines, 0 mismatches | 23,322 lines, **0 mismatches** |
| `*` lines / routines all NPL | 2,404 / 129 | **2,242 / 134** |
| number words not reached | 507 in 52 runs | **341 in 43 runs** |
| probe-set reverse (npl_rev_unit_tests) | 650 checks, 0 failed; 437 refused | 650 checks, 0 failed; refused 326 round trip + 41 compiler label + 70 structure = 437 (the all-NPL count was not read from this run) |
| corpus U41-U45 / J, statements equal | 757 of 3196 / 545 of 3179 | **not run**: decompile-corpus.py was started with too few arguments and stopped. npl-rev, decompile-corpus.py and disk-reverse.py did not change this round |
| test_segment_walk.py / test_disk_reverse.py | 0 failed | 0 failed (4 new checks) / 0 failed |
| ctest -R 'npl\|mac' | 14 of 14 | 14 of 14 |

**Not in this round:** no change to src/mac, src/npl or disk-reverse.py; no new fault of the real compilers. Files
changed: tools/npl/segment-walk.py, tools/npl/test_segment_walk.py, and in this folder 006-S3FS.npl, 006-S3FS.json,
walk-not-reached.txt, walk-summary.json and this section.

## 30. Round 30: a traced run with registers, JPL I 11,B at 034123, who writes 004007, the frame-word assumption

Same command and walk as round 29. **Step 0:** with this round's build of HEAD b34299c84 the walk, the text, the JSON
counts and walk-not-reached.txt are round 29's, byte for byte (341 number words in 43 runs).

**Step 1, one traced run.** A copy of nd100x's SMD0.IMG (deleted afterwards), `--pipe --boot=smd --trace`, driven by
`tools/nd100x_expect.py`; every trace line holds P, the word, the level and the registers before the word runs. A
filter kept the lines whose P is a word of the 43 runs, 034123, 035664, 031440, 051405, 035723, 036135, 036556,
011175, 011213 or 011220, and whose word equals the carve's word there, plus the line after each jump word (its
target). Commands after log-in as SYSTEM: LIST-FILES; CREATE-FILE (new, existing, no such user, odd type); COPY-FILE
(worked, missing source, to TERMINAL: NOT MASS STORAGE FILE); OPEN-FILE (no such file, write twice); DELETE-FILE of an
open file; CLOSE-FILE; FILE-STATISTICS; SET-FILE-ACCESS; RENAME-FILE (worked, no such file); DELETE-FILE (worked, no
such file); CREATE-USER, GIVE-USER-SPACE, CREATE-FRIEND, LIST-FRIENDS, three CREATE-FILE for that user (the last asks
for 20 pages), SET-FRIEND-ACCESS, DELETE-FRIEND (worked, no such user), DELETE-USER with files, the files deleted,
TAKE-USER-SPACE, DELETE-USER; LIST-USERS; LIST-SPOOLING-QUEUE, APPEND-SPOOLING-FILE (a printer, a device that does not
exist); LIST-DIRECTORIES-ENTERED; LIST-RT-OPENED-FILES; CREATE-FILE and LIST-FILES on a directory that does not exist;
EXPAND-FILE; SET-TEMPORARY-FILE; SET-PERMANENT-OPENED; COPY-FILE and OPEN-FILE on device number 1000. A full
directory was not made (not done in this run).

| word | runs in this run | values seen (this run only) |
|---|---|---|
| any word of the 43 runs (341 words) | **0** | - |
| 034123 JPL I 11,B, 035664 JPL I 10,B, 031440 JPL ,X | 0 | - |
| 035723 JPL I 10,B | 19 | target 030346 every time; B 146505-146704 |
| 036135 JPL I 10,B | 5 | target 030346; B 146470-146737 |
| 036556 JPL I 6,B | 1 | target 030346; B 146475 |
| 051405 EXR SA | 21 | X 132303; A 175316, 175326, ... 175366 (BSKP forms, step 10); next word 051406 or 051407 |
| 011213 STA 22,X | 895 | X 012117 in the 20 lines kept |

None of the 341 words ran, so this run makes no word of them code. The values are of ONE run and are not used as a
rule.

**Step 2, JPL I 11,B at 034123, read from the words.** Two framed entries: 034104 (push at 034110, then `LDA *+30` =
the word at 034141, 026134 APPQ, `JMP` to 034121) and 034113 (push at 034117, then `LDA *+22` = the word at 034142,
026130 WRIQ). Then `034121 STA 11,B`, `034122 JPL I` (cell 034143 = resident 004735), `034123 JPL I 11,B`. So frame
word 11 holds 026134 or 026130 when 004735 leaves it alone. A rule was written for this shape (`frame_jpl`; its test
was seen failing first) and it resolved this one word only (of the 41 reached `JPL I d,B` words): 341 in 43 -> 333 in
39, text 54,272 equal, 0 errors, 334 proved, line check 0. **It was taken out again** (segment-walk.py and its test
are HEAD's), because the rule needs 004735 not to write frame word 11, and that is not proved:

- 004735 (resident): `IOF; STF; STX; LDX I *+14` (the cell 004754 holds 004007, so X = the word at 004007);
  `LDT 14,X; STA 14,X`; ... `IRW 20 DP; MST PID; ... EXIT`. It writes word 14 of the block that 004007 points to.
- 004007 is RTREF (NDInsight 116-S3SERWD.ghidra-symbols.txt: `RTREF 0x807`; ND-820023 data fields: "first stack
  location of current RT program"). In the carve it holds 147421.
- The push routine 003752 takes its stack pointer through the cell 003773, which also holds 147421, and lets a frame
  through only while B <= 147410 (003760 `LDA *+14` = 147410, 003761 `SKP DA GRE SB`, else 003762 `JMP *` for ever).
- So the carve's RTREF equals the address of the push routine's stack-pointer word. With RTREF = 147421, word 14 is
  147435, above every frame word, and the two would not meet. But no word of S3FS or of the resident words writes
  004007 (searched: P-relative and through every cell; the only hit, 022477, is a literal-pool word), and RTREF
  changes with the current RT program: in the traced run it held 012117 (step 3). The words do not show its values,
  so the rule cannot be proved from them.

The trace shows B between 144200 and 146737 and RTREF 012117 (word 14 = 012133) in this run: the two did not meet
there. That is evidence of one run, not a proof.

**Step 3, 004007 and group 2.** Who writes 004007: no word in S3FS or the resident words (as above); it is written by
code outside these words. 011212 is `LDX I *+60`; the cell 011272 holds 004007, so X is
the word at 004007 (RTREF), as round 29 said. In this run X was 012117 at all 20 lines kept, so RTREF held 012117 then,
not the carve's 147421, and `STA 22,X` wrote 012141. 011175-011232 also stores through `STDTX` (D at X+T,
T = 0, X = the word 011173). Whether either store can reach 011234, where 011236 keeps the caller's L, is not shown by
the words. Nothing was modelled; group 2 stays as in round 29 (114 words, 16 runs).

**Step 3b, WNKER and WBDIO (lead from the carving session, checked).** 134721 (WNKER) and 135010 (WBDIO) open a frame
(`COPY SL DA; COPY SB DD; SAB 6; JPL I` push), and the word after the push call is `JMP` over the text tail (134726
`JMP *+40` -> 134766, 135015 `JMP *+36` -> 135053). The push returns to L+0 only. The tails are `JPL I` OUTRC (040730,
the inline-text routine text_end already reads), the text, `LDA 2,B; JPL I 040336; JPL I OUTRC`, the text,
`LDA 4,B; AAA -1; JPL I 040336; JMP`. So text_end is not what keeps them out: no word in S3FS or the resident words
jumps to 134727 or 135016 or writes 134726 or 135015 (searched; the only word naming 135015 is a read, 150334
`LDT I *+124`). No word of them ran in this run either. They stay number words.

**Step 3c, writes_w4 without its assumption (scratch run, the repo file unchanged).** writes_w4 (round 28) takes a
store through ,X, I ,B or ,B ,X in a called routine as not writing word 4 of the caller's frame, the same assumption as
frame_jpl, and it is not proved either. A scratch copy where such a store counts as a possible write of 4,B:

| | round 29 (with the assumption) | without it |
|---|---|---|
| code / both | 31,905 / 68 | 28,596 / 65 |
| not reached | 12,846 | 16,956 |
| number words not reached | 341 in 43 runs | 735 in 82 runs |
| `*` lines / routines all NPL | 2,242 / 134 | 2,743 / 117 |
| text: words equal / npl errors / line check | 54,272 / 0 / 0 mismatches | 54,272 / 0 / 0 mismatches |

3,312 code words go, in 99 routines; the most: CRDIR 210, the piece at 162444 201, SAVDI 193, DELPG 151, COPAG 148,
MSPQE 138, DWOBJ 137, FOBJN 132, MRUSE 122, STPRI 120, SFACC 105, GPOOL 103, 500RD 97, BSPRI 94, the piece at 116136
93, FFILI 82, RNDIR 78, LSPOQ 78, SUSCN 73. No word is gained. **For the owner to decide:** keep writes_w4's
assumption (a frame word is written only through ,B), or take it out and accept the larger numbers above. The words
do not bound RTREF (step 2), so a store through RTREF reaching a frame word is not ruled out by them.

**Step 4, the runs left.** The walk and the text are round 29's (no rule kept), so the table of round 29 step 5
stands: 341 number words in 43 runs, by the same reasons.

**Checks at the end** (fresh Release build in a folder of its own, deleted afterwards):

| check | round 29 | round 30 |
|---|---|---|
| words equal / npl errors / routines proved / line check | 54,272 / 0 / 334 of 334 / 0 | the same (text unchanged) |
| number words not reached | 341 in 43 runs | the same |
| probe-set reverse (npl_rev_unit_tests) | 650 checks, 0 failed | 245 all NPL, 181 with `*`, 437 refused of 863; 650 checks, 0 failed |
| corpus U41-U45 / J, statements equal | not run | **757 of 3196 / 545 of 3179** (fresh corpus from npl_rev_units_tests, `decompile-corpus.py CORPUS MAC OUT --hold U41,U42,U43,U44,U45 --units-mac --symbols --work --npl --npl-rev`) |
| test_segment_walk.py / test_disk_reverse.py | 0 failed | 0 failed (no new checks: the frame_jpl checks went out with the rule) / 0 failed |
| ctest -R 'npl\|mac' | 14 of 14 | 14 of 14 |

**Not in this round:** no change to tools/npl, src/mac or src/npl; only this section was written.

## 31. Round 31: group 4, the run-time jumps, read to their writers

Same command and walk as round 30. **Step 0:** with this round's build of HEAD de9926dfd the walk JSON and
walk-not-reached.txt are the committed ones, byte for byte (341 number words in 43 runs); test_segment_walk.py 0 failed.

**Step 1, EXR SA at 051405 (read from the words; not modelled).** The words 051353-051445 are a bit search entered
at two places, both through cells of the same routine only (051227 and 051347 hold 051355; 051230 and 051350 hold
051353; no other word of S3FS or the resident words holds either address):

- 051353 `SAA 20; COPY DT` (T := 0), 051355 `ADD 10,B; COPY SA DX; COPY SL DD; SHT ZIN 3; AAT -10; COPY ST DA`: A = 8 T - 8.
- 051363-051402: while X < word 10 of the frame, a negative A becomes 170 with `AAX -1`; a word `LDT ,X` equal to
  177777 is passed over. 051403 `AAT -1`, 051404 `ADD *+42` (051446 = 175206), 051405 `EXR SA`.
- 051407-051415: `AND *+40` (051447 = 000170), `AAA -10`, `JAP` back to 051404. So every value that comes round the
  loop is 175206 + 8 m, m = 0..17 (BSKP ONE m DT), and no store is on the loop or on the EXIT path (051366-051367).
- Entered at 051353 (calls 051206, 051256, 051300, 051313): A = 177770, so the first EXR value also comes from the
  loop (`SAA 170`): the values are the 16 BSKP ONE m DT. Proved for this entry.
- Entered at 051355 (calls 051204, 051254, 051335): T = word 15 of the frame (`LDT 15,B` just before each call). The
  only word of the routine that writes 15,B is 051170. From 051161 (the L+1 return of the call 051157): `SAD ZIN 10;
  STA 12,B; COPY DA; SAD ZIN 4; STA 14,B; COPY DA; SAD ZIN 4; STA 15,B`. With SAD shifting A and D as one 32-bit
  register, zero in from the right (ND-06.014, SAD), word 15 = D AND 17, so m = word 15 - 1 is in -1..16 and the
  values would again be the 16 BSKP. For 051204 that is proved: 051170-051203 holds no call, and its only store is
  STA 16,B. **For 051254 and 051335 it is not:** each is reached after a call of 050407 (051245 returns to L+1 =
  051247; 051331 returns to L+1 = 051333; and the loop 051262-051317 calls 050407 at 051275 and 051310). 050407 opens
  its own frame, but it stores `STA 1,X` at 050451 and 050461 with X = word 11 of its own frame (from the call at
  050420), and the words do not show that this X is never the caller's B + 14 (the address of word 15). This is the
  same assumption as writes_w4 (round 30 step 3c), and that assumption is not proved.

So the set of values of the EXR is not proved from the words. Nothing was modelled, so no test was written for
this one. The trace values (175316-175366, round 30) stay evidence only.

**Step 2, JPL I 10,B (035664, 035723, 036135) and JPL I 6,B (036556): the word they jump through.** Before each one,
the word comes from word 14 of a record: 035642 `LDX 11,B; LDA 14,X; STA 10,B`; 036100 the same; 036540 `STX 10,B;
LDA 14,X; STA 6,B`. Every store in S3FS and the resident words whose address is X + d and covers word 14 (`STA/STT/
STZ 14,X`, `STD 13,X` or `14,X`, `STF 12..14,X`): 45, of which 41 are in reached code or the resident words. Most
of them store values worked out at run time (030276-030312: `LDA 6,X; SHA ZIN 3; STA 14,X; ... ADD 14,X; STA
14,X; ... BSET ONE 170 DA; STA 14,X`), not routine addresses. The words do not tell which kind of record each of
those X points at. They also do not exclude stores to the word through ,B ,X, I ,B, through a TX store, or by a
transfer from disc. **The set of targets is not closed. Not modelled.** (All the traced calls went to 030346, round 30;
evidence only.)

**Step 3, JPL ,X at 031440.** Read from the words:

- 031433 `JPL I *+21` calls 032741 (cell 031454). 032741 opens a frame and returns through SPOP with no MIN 4,B, so
  it returns to L+0: 031434 `STX 132,B`, 031435 `BSET ZRO 0` (PTM off), 031436 `LDX I 17,X`, 031437 `BSET ONE 0`,
  031440 `JPL ,X`. No other word jumps into 031434-031440 (searched).
- With I and ,X the address is ((P) + disp.) + (X) (ND-06.014, the addressing table), and with PTM off both reads go
  through the normal page table. The cell 031455 holds 031307, so X := the word at 031307 + X.
- X after the call is word 0 of 032741's frame (SPOP 004000-004005: `COPY SB DX; ... LDX ,X`). 032777 `STA ,B` puts D
  there. D is 0 (032746 `COPY DD`), or 11 octal (032756 `SAA 11; COPY SA DD`), or the number of 177777 words that
  the loop 032761-032774 passes in the table at 032633 (cell 033005) before the word equal to T or the 0 word at
  032740. That table holds 12 octal (ten) words equal to 177777 before the 0. So X is 0..12 octal, and the targets would
  be the table words 031307-031321: 031631, 031706, 031722, 031731, 031752, 032015, 032017, 031724, 032046 (8
  different addresses). No reached word writes 031307-031335 or 032633-032740 (walk class not reached).
- **Why it is not modelled:** between 032777 and the `LDX ,X` in SPOP, the store 003777 `STA I *+10` writes the
  word whose address is in 004007 (RTREF). The words do not bound RTREF (round 30 step 2), so they do not show that
  this store misses word 0 of the frame. This is the reason round 30 took frame_jpl out. **Found here:** the walk's
  framed return (is_spop: L and B from frame words 4 and 5, read by `LDD 4,B` at 004001) comes after the same store,
  so every framed return in the walk rests on the same unproved point. That is for the owner to decide, together with
  writes_w4 (round 30).

**Step 4, the runs left.** No rule was kept or added (tools/npl unchanged), so the walk and the text are round 30's:

| why the run is not reached | words | runs |
|---|---|---|
| the CALL in front is not reached itself (round 29 step 2) | 114 | 16 |
| CALL X; GO: X has the EXR at 051405 (values not proved: step 1) and run-time JPLs | 84 | 6 |
| CALL X; GO: X is known and returns to L+0 only; no word reaches the run, none of it ran (WNKER, WBDIO, SOUTB, WRITQ) | 62 | 4 |
| CALL X; GO: X has a JPL target computed at run time only (record word 14: step 2; 034123: round 30) | 47 | 6 |
| no call in front: EXIT (TRAPR 172770) | 20 | 1 |
| no call in front: a data word (RV5 three runs, TUSRT) | 5 | 4 |
| no call in front: a direct jump (COMEN, SINBT, CRDIR 137456) | 4 | 3 |
| no call in front: a word not reached (MFFSC 111610) | 3 | 1 |
| no call in front: a far jump (WDIEN 107363, RV14 112221) | 2 | 2 |
| **all** | **341** | **43** |

**Checks at the end** (fresh Release build in a folder of its own, deleted afterwards):

| check | round 30 | round 31 |
|---|---|---|
| words equal / npl errors / routines proved / line check | 54,272 / 0 / 334 of 334 / 0 | the same (text unchanged: no rule added) |
| walk JSON / walk-not-reached.txt | - | byte-equal to the committed files |
| number words not reached | 341 in 43 runs | the same |
| probe-set reverse (npl_rev_unit_tests) | 245 all NPL, 181 with `*`, 437 refused of 863; 650 checks, 0 failed | the same |
| corpus U41-U45 / J, statements equal | 757 of 3196 / 545 of 3179 | **757 of 3196 / 545 of 3179** (fresh corpus from npl_rev_units_tests, `decompile-corpus.py CORPUS MAC OUT --hold U41,U42,U43,U44,U45 --units-mac --symbols --work --npl --npl-rev`) |
| test_segment_walk.py | 0 failed | 0 failed (no new checks) |
| ctest -R 'npl\|mac' | 14 of 14 | 14 of 14 |

**Not in this round:** no change to tools/npl, src/mac or src/npl; only this section was written. For the owner:
the frame-store question of round 30 (writes_w4) now has two more places that depend on it: the EXR at 051405
(step 1) and SPOP's store through RTREF, which every framed return of the walk passes (step 3).

## 32. Round 32: the 8 ALREADY DEFINED of the walk-start rule, and the rule back in

Same command and walk as round 31. **Step 0:** with this round's build the text and JSON were round 31's, byte for
byte; the walk JSON (round-14 JSON e113e5f63 as entries, `--executed` twice, `--physical`) is the committed one, byte
for byte, before and after the change.

**The rule** (tried in the 003-S3CP round and taken out): a symbol-list piece whose first word our walk reaches as
code is tried as a routine (disk-reverse.py `walk_entry_candidate`). With it back in a scratch copy, our mac gave 8
ALREADY DEFINED: GNAMT, GBUFS, MSTMP, GNNAM, CLCOM, ECLCO, WRMSG, INPER.

**Cause, read in the produced text, the same for all 8 (a fault of the decompiler, not of our mac or npl).** Each
name is the start of a piece that became a routine only by the walk, and `--join-forward` then joined it behind an
earlier piece (GNAMT 050223 behind GDNMT). So the name is a word inside that SUBR. The code that makes the other
symbol-list names inside a piece into SUBR names read the raw line's label, and a piece made a routine by a rule (not
by the browser) has lines with an empty label. The text itself labels that word from the symbol list
(`segment_label`), so it wrote `GNAMT:` as a plain label, not as a SUBR name. A plain label is not in the names the
whole text defines, so `merge_outside` kept the outside line `*GNAMT=50223` of an earlier routine (which uses GNAMT as
an `INTEGER POINTER`), and MAC refuses the later `GNAMT=*`. That MAC refuses a second definition is already measured
(merge_outside, "ALREADY DEFINED MOFTY"). Per name, outside line / label in the text: GNAMT 050223 (two outside
lines), GBUFS 071423, MSTMP 120236, GNNAM 133205, CLCOM 134657, ECLCO 134670, WRMSG 136613, INPER 165171 (two).
Before the rule these 8 pieces were data (INTEGER ARRAY GNAMT ...), which the text does count as defined.

**Fix** (disk-reverse.py `inner_entry_names`): the inner SUBR names are read from the label as the text writes it
(`segment_label`), so the name is a SUBR name, is in the whole text's names, and the outside line goes. Test in
test_disk_reverse.py (`inner_entry_names: a joined piece's start named from the symbol list (GNAMT)`), seen failing
first; the rule has its own test (`walk_entry_candidate`), also seen failing first. A piece found by the walk rule
says so in the JSON (`found_by`). The rule runs on every segment, with no gate.

| | round 31 | round 32 |
|---|---|---|
| words equal / npl errors / mac diagnostics | 54,272 / 0 / 0 | 54,272 / 0 / **0** |
| routines / proved / failing | 334 / 334 / 0 | **396 / 396 / 0** |
| routines all NPL | 134 | **150** |
| `*` lines | 2,242 | 2,945 |
| line check | 23,322 lines, 0 mismatches | 28,869 lines, **0 mismatches** |
| pieces / data pieces / joins | 696 / 362 / 82 | 608 / 212 / 136 |
| number words not reached | 341 in 43 runs | 551 in 56 runs |

More `*` lines and more number words not reached: the 62 more routines (86 pieces carry `found_by` walk_entry_candidate) hold words the walk does not reach, and those
are number lines inside a SUBR, where before they were declaration values (not counted). The walk did not change
(walk JSON byte-equal). Number words not reached, by reason (walk-not-reached.txt):

| why the run is not reached | words | runs |
|---|---|---|
| after a word not reached (a statement or declaration of the text) | 159 | 13 |
| after a far jump (JMP I) | 146 | 12 |
| after a direct jump (JMP) | 120 | 15 |
| code only if calls return, after a direct jump | 78 | 7 |
| code only if calls return, after a far jump | 23 | 4 |
| after EXIT (TRAPR) | 20 | 1 |
| after a data word | 5 | 4 |
| **all** | **551** | **56** |

**Checks:** in the 003-S3CP README, section "Round 2" (the same runs: 006-S3FS 54,272 equal, 0 errors, 396 of 396 proved, line check 0; probe set 245; corpus 757 / 545; ctest 14 of 14). Files changed: tools/npl/disk-reverse.py,
tools/npl/test_disk_reverse.py; in this folder 006-S3FS.npl, 006-S3FS.json, walk-not-reached.txt and this section
(walk-summary.json unchanged).

## 33. Round 33: the frame-word rules out of the walk (owner rule 2026-12-22: no assumption, not even behind a switch)

**Step 0:** with a fresh Release build of HEAD, the round-32 command gave 006-S3FS.npl, 006-S3FS.json,
walk-summary.json and walk-not-reached.txt byte-equal to the committed files.

**What rests on the unproved frame point (read in the words and the code).** SPOP, resident 003776-004006 (L07,
decoded from the carve): `003776 ADD I *+11`, `003777 STA I *+10` (both through the cell 004007), then `004001 LDD 4,B`
(the return word and the caller's B), `COPY SA DL`, `COPY SD DB`, `LDF 1,X`, `LDX ,X`, EXIT. 004007 is RTREF
(`RTREF=004007`, L07 SYMBOL-1-LIST.SYMB.TXT line 2576). Round 30 step 2 found no word of S3FS or the resident words
that writes 004007 (not searched again here), so its value at run time is not in the words, and they do not show
that the store at 003777 misses words 4
and 5 of the frame. Every rule below needs exactly that, so each is taken out of segment-walk.py:

| rule | what it took | why it rests on the frame point |
|---|---|---|
| framed return (`frame_entry`, `is_push`, `is_spop`, the framed branch of `returns`) | a far jump to SPOP returns to the caller's L + the MIN 4,B count | SPOP reads word 4 after the store through RTREF |
| `writes_w4` | a store through ,X, I ,B or ,B ,X in a called routine never writes word 4 | the same frame word, round 30 step 3c |
| MIN 4,B never skips (`framed_min`) | MIN 4,B on a framed path goes on at P+1 only | word 4 = the caller's L + n is the frame claim itself |
| inline text after a call (`text_end`, `text_after`) | the call of an OUTRC-shaped routine returns past the text | that return is the framed return through MIN 4,B and SPOP |

Kept, because they rest on the words alone: `l_flow` holders ('m' and 'b' words, `callee_effects` counts any store
through ,X, I ,B, ,B ,X as an address not known), COPY Sr DP, `callee_regs`, EXR, POF/PON, cell_words, prologue_starts.
A framed routine is now walked like any other: after the push call L is not the caller's, so its far jump to SPOP is
`open`. Also out (003-S3CP README, round 7): `--enter-leave-outte` and `--window`.

**Not taken out, for the owner (each is an assumption of the same kind, left as it was because the task named only
the frame rules):** (1) `l_key` takes a store `ST* I *+d` through a cell no reached code writes as a store to the
cell's carved value; SPOP's store through RTREF is one such (carved 147421). After this round no proved class depends
on it for framed code (every call of a framed routine is open), but the rule itself is general. (2) `cell_words`: a
pointer cell of a reached `JPL I` / `JMP I` is never run as code (its own comment calls that the rule's assumption).

**disk-reverse.py `segment_map`:** a symbol-list address inside the zero words after content_end now starts a piece
too (asked for 003-S3CP's FILER/ENTER/LEAVE/OUTTE; a rule for every segment, no gate). Here: 105 names in
173566-177777, now each word with its list name where `piece_name` gives one (DBCOU, X21OP ...).

**Tests first:** test_segment_walk.py (6 new checks: a framed routine is open; MIN 4,B is walked with its skip; a call
of OUTRC's shape does not go on past the text; the removed names and switches are gone; JPL I -37,B / JMP I -36,B stay
open) - 5 failed on the old segment-walk.py, 0 on the new; the checks of the removed rules went with them.
test_disk_reverse.py (`segment map: a symbol-list address in the zero tail starts a piece`) failed on the old file,
passes now.

| | round 32 | round 33 |
|---|---|---|
| words equal / npl errors / mac diagnostics | 54,272 / 0 / 0 | 54,272 / **0** / **0** |
| routines / proved / failing | 396 / 396 / 0 | **390 / 390 / 0** |
| routines all NPL | 150 | 117 |
| `*` lines | 2,945 | 4,933 |
| line check | 28,869 lines, 0 mismatches | 29,323 lines, **0 mismatches** |
| pieces / data pieces / joins | 608 / 212 / 136 | 745 / 355 / 116 |
| walk: code / data / not reached | 31,905 / 7,204 / 12,846 | 20,792 / 4,504 / 25,525 |
| walk: code if calls return / both | 2,234 / 68 | 3,237 / 83 |
| symbol-list starts accepted / refused | 544 / 350 | 496 / 398 |
| number words not reached | 551 in 56 runs | 2,647 in 192 runs |

So 11,113 code words go: they were reached only through a framed return, MIN 4,B or an inline text. Every word is
still in the one text in address order (54,272 equal, line check 0); the words that are no longer proved code are
`*` lines or declarations, each proved by the compile.

**Checks** (fresh Release build in a folder of its own, deleted afterwards): test_segment_walk.py 0 failed,
test_disk_reverse.py 0 failed; probe set (npl_rev_unit_tests) 245 all NPL, 181 with `*`, 437 refused of 863, 650
checks 0 failed; corpus U41-U45 / J 757 of 3196 / 545 of 3179 (fresh corpus from npl_rev_units_tests, round-27
arguments); ctest -R 'npl|mac' 14 of 14 ("100% tests passed, 0 tests failed out of 14").

Files changed: tools/npl/segment-walk.py, tools/npl/test_segment_walk.py, tools/npl/disk-reverse.py,
tools/npl/test_disk_reverse.py; in this folder 006-S3FS.npl, 006-S3FS.json, walk-summary.json, walk-not-reached.txt
and this section.


## 34. Round 34: every walk rule that rested on something outside the words (owner rule 2026-12-22)

**Step 0:** with a fresh Release build of HEAD, the round-33 commands (006: the round-14 JSON e113e5f63 as entries,
`--executed` twice, `--physical`; 003: its own command) gave 006-S3FS.npl, 006-S3FS.json, walk-summary.json and
walk-not-reached.txt of both folders equal to the committed files.

**The sweep of segment-walk.py.** Each rule below rested on something the words, the L07 symbol lists or an NPL source
do not show. Line numbers are those of the round-33 file.

| rule (round-33 line) | what it took | evidence | now |
|---|---|---|---|
| `l_key` (621-638) | `ST*`/`LD* I *+d` through a cell no reached code writes names the cell's carved value | code outside the words writes such cells: SPOP stores through RTREF 004007 (L07 SYMBOL-1-LIST line 2576), and no word of S3FS or the resident words writes it (round 30 step 2) | **out**: an I reference names a word that is not known (stores drop every word holder, `callee_effects` counts it as an address not known) |
| `cell_words` in `returns` (573-574) and `closure` (883-885) | a path onto a pointer cell of a reached JPL I / JMP I never runs, so it was dropped | its own comment said so ("the rule's assumption"); the only evidence was five traced boots | **changed**: the cell is still not walked as code, but the path is now **open** (a return set gets `open`, closure lists it) |
| LEAVE 140136 / ELEAV 140137 as returns to L (66-68, 135) | taken from the browser (kb_flow.c kb_classify) | ND-06.029.1 ND-110 Instruction Set, Stack Instructions: LEAVE is `(P) := (B-200) {LINK}`, ELEAV the same from LINK; P comes from the stack frame, not from L | **out**: both are open |
| `--physical`, POF/PON (72-75, 101-114, 193-198) | the words after POF were read from physical memory on one running machine (physical-L07.txt) | one run, not the disk words | **out**: POF is open; the option, `PHYS` and `read_physical` are gone |
| `--executed` (1143-1169, 1263-1264) | every word an emulator trace saw on level 1 became an entry | one set of runs, and the trace line has no page table (the module's own note) | **out**: the option, `read_executed` and `EXECUTED_NOT_PROVED` are gone |
| symbol-list starts (928-957) | a start whose own walk is clean is kept as code | a list name proves a NAME; the address is only a walk candidate | **kept as a candidate only** (coordinator, same day): a start stays only when its own walk meets no stop and no open path and reaches no data word. With the rules above, any unproved path is now open, so the start is refused by name |

**Checked and kept** (they rest on the words or the manual): EXIT 146142 (`COPY SL DP`) and 146542 (P := L+1) by
their register fields (ND-06.014); `l_flow` holders of direct and `d,B` words; COPY Sr DP; `callee_regs` (MON, EXR,
IOX, TRA and the rest give "not known"); `exr_next` / `exr_flow` (values only from words before the EXR, and dropped
when a reached jump lands inside); `prologue_starts` (the five FENTR words of 05-SSCOM, the same cells as the routine's
own entry, at a list name); the size caps (stack 50, 20,000 states, 512 values, L+3): each gives "not known" or drops a
holder, so none of them makes a claim.

**Not taken out: both are larger than a rule, so they are left to the owner** (reported to the coordinator first, as
asked):

- **A. Cell values in segment-walk.py `step` (lines 157-167, `closure` 899/904, `returns` 600).** JMP I and JPL I go to
  the cell's carved value when no *reached* word writes the cell. EXR values and word holders rest on the same thing.
  The words do not show that code outside them (other segments, other levels, the resident code), or a store through
  `,X`, `,B` or `I` (those are not counted as writes, lines 152-154), never writes the cell. The rule is NOT PROVED.
  If it goes, every call through a literal is open, and almost no code is left.
- **B. disk-reverse.py's code and routines** (read-only sweep of the file).
  - The routines and their code words come mainly from the browser file (kb-L07.json; `whole_segment`, about lines
    3176-3191, and `segment_map` 1153-1171). The browser's walk goes on at P+1 after every call.
  - `code_candidate` (1285-1302) guesses from an opcode and an EXIT.
  - `walk_entry_candidate` (1305-1310); `flow` (412-487) goes on after every JPL.
  - `dead_after_go` has an 8-word cap (498-521); `JOIN_MAX = 8` (1449, used by `forward_join_end` 1452).
  - Joins and `post_targets` are kept by their `*` line count (1476-1530, 3364-3388); the `listed0` fallback is at 3347-3355.
  - The recompile proves only that the words are equal, not that a word is code. Fixing this is a redesign, not a
    deletion.

**Tests first:** test_segment_walk.py has 8 new or changed checks (l_key through a cell; L through a pointer cell is
open; a path onto a pointer cell is open in `closure` and in `returns`; LEAVE/ELEAV open; POF open; a clean
symbol-list start kept and one with an open path refused; no --executed / --physical). All 8 failed on the round-33
file; now 0 fail. The old checks of the trace reader and of POF/PON in physical memory went with their rules. The
check "L in a word, AAA 1, return L+1" now uses direct words.

| | round 33 | round 34 |
|---|---|---|
| words equal / npl errors / mac diagnostics | 54,272 / 0 / 0 | 54,272 / **0** / **0** |
| routines / proved / failing | 390 / 390 / 0 | **363 / 363 / 0** |
| routines all NPL | 117 | 83 |
| `*` lines | 4,933 | 5,715 |
| line check | 29,323 lines, 0 mismatches | 26,019 lines, **0 mismatches**, 0 words in no line |
| pieces / data pieces / joins | 745 / 355 / 116 | 790 / 427 / 88 |
| walk: code / data / not reached | 20,792 / 4,504 / 25,525 | 11,318 / 2,889 / 36,743 |
| walk: code if calls return / both | 3,237 / 83 | 3,268 / 16 |
| symbol-list starts accepted / refused | 496 / 398 | 414 / 480 |
| open paths listed | 1,208 | 449 (fewer because less code is reached) |
| number words not reached | 2,647 in 192 runs | 3,826 in 236 runs |

So 9,474 code words go. Every word is still in the one text, in address order (54,272 equal, line check 0).

**Checks** (`/tmp/nas2-*` folders, deleted afterwards): test_segment_walk.py 0 failed, test_disk_reverse.py 0
failed; 003-S3CP, its round 8. Probe set (npl_rev_unit_tests): 245 all NPL, 181 with `*`, 437 refused of 863, 650 checks
0 failed. Corpus U41-U45 / J: 757 of 3196 / 545 of 3179 (fresh corpus from npl_rev_units_tests, round-27 arguments).
Fresh Release build, ctest -R 'npl|mac': 14 of 14 ("100% tests passed, 0 tests failed out of 14").

Files changed: tools/npl/segment-walk.py, tools/npl/test_segment_walk.py; in this folder 006-S3FS.npl, 006-S3FS.json,
walk-summary.json, walk-not-reached.txt and this section. trace-executed*.txt and physical-L07.txt stay as records;
no tool reads them now.

New command (the round-33 command without `--executed` and `--physical`):

    python3 -I tools/npl/segment-walk.py --mac <build>/src/mac/mac --kb kb-L07.json --carve <carve> --segment 006-S3FS \
      --symbols <carve>/re/segments-ref/006-S3FS/006-S3FS.symbols.txt --entries <round-14 JSON e113e5f63> -o walk.json
    # text: disk-reverse.py ... --walk walk.json --walk-code code --join-forward --sources <NDInsight>/SINTRAN

### Next, in order

1. For the owner: A (cell values in `step`) and B (disk-reverse's code from the browser and its heuristics), above.
   Prove them, or take them out and accept the loss.
2. A proved bound on RTREF (004007) while S3FS runs would bring back the framed return (round 33). It is also
   what blocks 309 of the 420 number words not reached (round 2026-12-24, group A).
3. The 294 round-14 entries with no proof (round 2026-12-24, item 2; 280 have an own-list name, 14 none): a proof for
   each, or the owner decides whether an own-list name is enough.
4. The four entries an NPL source calls by name only (XMRW, SINBT, SOUTB, R3BUF): tie the source file to the L07
   words, as CC-P2-COMMON 020321 is tied.

## 35. Round 35: point A from the segment's write permit (not proved, A stays), point B's starts

The coordinator proposed a way to prove point A (JMP I / JPL I follows a cell's carved value) for 006 only: S3FS has
no write permit on the pack, so nothing can write its cells. Each step was read here before any use. **Result: steps 1
and 2 hold, step 3 does not, and there are other ways to write the pages. So A stays as it is, and the walk's rule is
unchanged.** segment-walk.py only gets a comment saying why.

| step | what was read | holds? |
|---|---|---|
| 1. SGSTA is word 6 of the segment record; 5WPM is bit 15 | L07 SYMBOL-1-LIST line 2881 `SGSTA=000006`, line 1101 `5WPM=000017`. norskdata-ndfs ndfs-c/src/sintran_segments.c line 91 reads SGSTA at byte 12 of the record. The browser file (kb_system.c 1463-1470) takes it from ndtool. NDInsight sintran-L07-system.json: segments[3] 006-S3FS `062001`, segments[0] 003-S3CP `162000` | **yes**. 062001 has bit 15 clear (no write permit), 162000 has it set |
| 2. a store to a page without write permit does not happen | ND-06.014 page 69, page table bit 15: "WPM = 0. It is impossible to write into locations in this page regardless of the ring bits ... an internal interrupt to program level 14 will occur, and no writing will take place." A page's protect word comes from SGSTA when the page is read from disk (IP-P2-SEGADM 041144 `LDASG SGSTA`, 041154 `STACM PROTE`). The PIT entry is the protect word, plus 5WIP only when SGSTA has 5WPM (PH-P2-RESTART SSGIPTABLE 032621-032650) | **yes, for writes through paging**. The cited MP-P2-2 072165-072213 is a narrower path: on a permit violation in a USER page table it makes a writable copy of a reentrant segment's page when SGSTA has 5WPM. That path is not what protects S3FS. In the L07 words this check is in 017-S3SMPIT at **072365-072414** (072406 `BSKP ZRO 170 DA`, 072412 `LDATX 60`, 072413 `BSKP ONE 170 DA`, literal 174000 at 072463), not at 072206. The MP-P2-2 listing's addresses are 0202 off from L07. Its content matches word for word (017 and 026-S3IMPIT are equal there) |
| 3. the only stores to SGSTA are 5FIX set/clear and SGAND/SGOR | NPL-SOURCE by name: `STASG SGSTA` / `SGSTA@3 STATX` only at RP-P2-MONCALLS 077213, RP-P2-SEGADM 067242, 067402 and 070422 | **not proved**. That search only finds stores written with the name SGSTA. The L07 words hold **118 physical-memory stores at displacement 6** (STATX 60, STZTX 60, STDTX 50, STDTX 60) in 23 carved images, including 016-S3SRPIT 14, 017-S3SMPIT 21, 030-S3SM5 5, 074-S3SXMK 4, and the resident code 006216, 014056, 023043 and 023345. None of them is shown to have T and X pointing at something other than a segment record. Also, NPL-SOURCE is not the L07 revision for all of these files (step 2: MP-P2-2 is 0202 off) |
| 4. the L07 bytes of SGAND/SGOR and of the check match the source | 016-S3SRPIT (equal to 025-S3IRPIT) 070403-070454: `LDATX 60` (LDASG SGSTA) 070410, `BSKP ONE 20` (IF K) 070415, `BSET ONE/ZRO 170 DA` (5WPM) 070417/070421, `STATX 60` 070425, `LDXTX 70` (BPAGL) 070435, loop `LDATX 20` / `BSET 170` / `STATX 20` (PROTE) / `LDXTX` (PAGLI) 070444-070453. 5FIX: `BSET ONE 10 DA` 067242, `BSET ZRO 10 DA` 067402 | **yes for RP-P2-SEGADM**: same addresses, same words. **Content only for MP-P2-2** (addresses differ, step 2). RP-P2-MONCALLS 077213 does not match 016 at that address (016 has `SHA 2` there); it was not found elsewhere this round |

**Other ways the kernel can write 006's physical pages**, read in the manual and the sources. None is ruled out, so
each would have to be a named condition:

- **Physical-memory instructions.** ND-06.014 3.3.10: LDATX, STATX, SITX (STZTX), STDTX "read/write physical memory
  locations independent of whether paging is ON or OFF". They do not check page protection. The kernel uses them for
  all its tables (the 118 sites above are only the ones at displacement 6).
- **Paging off.** After POF the stores go to physical memory with no protection (ND-06.014 2.3.8.1). SSGIPTABLE
  writes PIT entries that way (032637 `*POF`, 032650 `AD=:DS0`).
- **A PIT entry written with a fixed protect.** RP-P2-MONCALLS 107115-107120 writes a physical page and protect
  `142000` (write permit, read permit, ring 2) into the buffer-window PIT entry. IP-P2-SEGADM 036625 keeps an old
  protect word's top bits for a page moved into a shadow segment. It was not shown that neither can ever name a page
  of S3FS.
- **The page loader.** A page read from disk gets the disk words (IP-P2-SEGADM 041120-041154). Those are the carved
  words only if the carve is the same as the segment file. A page without 5WIP is never written back (041132). This
  way writes the carved values, so it does not break the rule, provided the carve equals the pack.
- **DMA, the ND-500 and other devices** write physical memory with no page table. Not read this round.
- **The running segment table holds the pack's SGSTA**: GUESS, NOT VALIDATED (where SINTRAN loads the segment
  table at start was not read).

So the named condition would be much longer than "SEGMENT-WRITE-PERMIT not run on this segment, memory not patched
by hand". It would also need: no physical-memory store or store with paging off to the segment's pages, no PIT entry
with write permit for them, and no DMA into them. Step 3 needs each of the 118 sites read for its T bank. **A stays
open and the walk is unchanged**, for 006 and for 003.

**Point B: where the routine starts come from** (kb-L07.json made fresh, 006-S3FS, 240 browser routines):

| source of the start | starts |
|---|---|
| an address in 006's own L07 symbol list (re/segments-ref/006-S3FS/006-S3FS.symbols.txt) | 167 |
| not in that list but an address SYMBOL-1-LIST also names (a resident name; it does not name a word of this segment) | 11 |
| not in either list | 62 |

By the browser's own record (`page_table_source`), the 73 starts not in 006's list come from:
- 64 starts the browser walk reached as the target of a call or jump: "the page table of the routine that calls or
  jumps to it". These are kb_flow.c 501-525: JMP I / JPL I through a literal, the cell's carved value. That is point A
  again.
- 9 starts taken from the MPPTA table of 044-S3IDPIT, "handed to level 1 by SWAPP (doc 35 section 2)": words of
  another segment, read as addresses.

So **not every start is an L07 symbol-list address**. 73 rest on the browser's walk, or on a table read as addresses.
The 62 in neither list: 026653 031610 035064 035750 036335 042430 042432 051444 051552 051644 052062 052151 052306
052464 052641 052663 053030 057155 057374 061367 063265 063267 063277 066036 067711 071376 073075 073076 075115
075133 075554 075555 075557 075563 075571 075577 075643 076651 076741 077214 077525 077530 077675 100115 100116
100120 100310 100553 103313 104361 104362 104764 105243 107364 107725 110376 110765 111463 112005 112215 123415
131630. 003-S3CP has no browser routine, so this does not touch it.

Caps and rules in disk-reverse.py, and whether they decide code versus data (none changed this round):

| rule | what it decides |
|---|---|
| browser routine lines (`whole_segment` 3181-3190, `segment_map` 1153-1171) | **code vs data**: a word the browser lists as code is code in the routine's lines, unless the walk overrides it (`apply_walk`). The browser goes on at P+1 after every call |
| `code_candidate` (1285-1302): first opcode one a browser routine starts with, and the flow reaches an EXIT | **code vs data**: a symbol-list data piece becomes a routine. The proof (recompiled words) still decides whether it stays |
| `walk_entry_candidate` (1305-1310) | **code vs data**, from our walk's class "code" (the walk is subject to point A) |
| `dead_after_go`, at most 8 words after a GO (498-521) | **code vs data**: words no flow reaches are written as code statements. The cap of 8 limits which runs count |
| `flow` going on after every JPL (412-487) | **code vs data** inside a routine's own proof |
| `JOIN_MAX = 8` (1449, `forward_join_end` 1452) | **how many** pieces a join may take in. A refused join leaves pieces as they are, so it decides extent, not the class of a word |
| joins and `post_targets` kept by their `*` line count (1476-1530, 3364-3388); `listed0` fallback (3347-3355) | **which text** is kept for a routine (fewer `*` lines wins). This does not decide code vs data: both choices compile to the same words |

**Regenerated** (fresh kb-L07.json, the round-34 command): 006-S3FS.npl, 006-S3FS.json and the walk JSON are equal
to round 34's, byte for byte (line ends aside). **walk-not-reached.txt is not**: one run more, `034161-034161 1 READQ
after a direct jump (JMP)`. The same tools, with the committed round-34 text and the same walk, give that line too.
So the committed file was one run short of what the round-34 tools make. It is now written as the tools make it:
3,827 number words not reached in 237 runs (round 34's table said 3,826 in 236).

| | round 34 | round 35 |
|---|---|---|
| words equal / npl errors / mac diagnostics | 54,272 / 0 / 0 | 54,272 / 0 / 0 |
| routines / proved / failing | 363 / 363 / 0 | 363 / 363 / 0 |
| routines all NPL / `*` lines | 83 / 5,715 | 83 / 5,715 |
| line check | 26,019 lines, 0 mismatches | the same |
| walk: code / data / not reached | 11,318 / 2,889 / 36,743 | the same |
| number words not reached | 3,826 in 236 runs | 3,827 in 237 runs (see above) |

**Tests:** no rule changed, so there is no new check to see fail. test_segment_walk.py 0 failed, test_disk_reverse.py
0 failed. Probe set (npl_rev_unit_tests): 245 all NPL, 181 with `*`, 437 refused of 863, 650 checks 0 failed. Corpus
(fresh from npl_rev_units_tests, round-27 arguments): U41-U45 757 of 3196, J 545 of 3179. Fresh Release build /tmp/sgs-build-f2, ctest -R 'npl|mac': 14 of 14 ("100% tests passed, 0 tests failed out of 14"); the folder was deleted afterwards.

Files changed: tools/npl/segment-walk.py (comment), walk-summary.json (the comment is in its `how`),
walk-not-reached.txt, and this section.

## 37. Round 37: only proved starts, only the proved walk's words as code

**The rule (disk-reverse.py whole-segment mode, every segment).**

- A browser routine start is taken only when it is proved (`start_proof`): its address is in the segment's own symbol
  list, or SYMBOL-1-LIST names it, or the proved walk reaches it as code. Any other browser start is not taken: its
  words stay in the one address-order text as data or `*` lines, and a line `% BROWSER START nnnnnn NOT TAKEN: IN NO
  SYMBOL LIST, NOT REACHED BY THE PROVED WALK %` stands at the head of the piece that holds it. The JSON piece lists it
  under `starts_not_taken` with the browser's own reason (`page_table_source`).
- **The proved walk** (segment-walk.py, new): a second walk with `cell_values=False`. A JMP I / JPL I P-relative
  through a pointer cell does not follow the cell's carved value. The call or jump is open, because point A is not
  proved (rounds 34 and 35). No EXR value is taken from the words, for the same reason (`exr_next` / `exr_flow` read
  register values loaded from words). Its entries are only the `--entries` starts that a list names (`proved_entries`),
  plus the FENTR prologue starts. Symbol-list candidates are accepted as before, only when their own walk is clean.
  Its code words are written to the walk JSON as `proved_code`. The old full walk and its classes are unchanged. They
  still decide only data and declarations, never code.
- A word may show as code only when it is in `proved_code`, or it is a taken start. `keep_proved_code` turns every
  other word the browser lists as code into data in the routine lines. `apply_walk` makes a walk "code" word code only
  when it is proved. `walk_entry_candidate` needs a proved word. Every whole-segment `do_routine` call (and each join
  proof) runs `words_to_mac` with `reach_only_code=True`, so `flow`, `dead_after_go`, `else_after_go` and the
  P+1-after-JPL step can no longer make a word code that the lines do not call code. A routine with such words gets the
  line `% n WORDS THE BROWSER LISTS AS CODE ARE DATA HERE: THE PROVED WALK DOES NOT REACH THEM %`, and the JSON has
  `browser_code_not_proved`.
- Without `--walk` (003 pass A) nothing is proved code except a taken start itself. A `--walk` file without
  `proved_code` stops the tool loudly.

**MPPTA: not a table of entry addresses, so it proves no start.** MPPTA=006220 is in L07 SYMBOL-1-LIST.SYMB.TXT line
3756. No file of SINTRAN/NPL-SOURCE or NPL-SOURCE-2 names MPPTA or MCTAB (searched by name, 0 hits outside the
symbol lists). The words used are a byte table of page-table numbers, read by `kb_build.c` `mfell_class` with
`table_byte(..., v->mppta, ...)`. The manual says the same, but it is outside the owner's list of sources:
ND-60.128.5 line 11678, "MPPTAB (PIT where the code is placed, 1 byte per entry"; line 11677 says the addresses are in
MCTAB. So MPPTA is not taken as a proof. All 9 starts that round 35 put down to MPPTA are taken anyway, **by their
SYMBOL-1-LIST names**: SETOL 050666 (line 6559), COMSB 050673 (6519), UECOM 050701 (6378), UELOG 050726 (6370), IOUT
051377 (6676), RSIO 051430 (6504), MBECH 051476 (6612), UEADM 065453 (6376), TRTER 122606 (6349). Each one is also the
word of MCTAB (005620, SYMBOL-1-LIST line 3780) at slot 12, 70, 317, 320, 35, 143, 325, 321, 330 in the carved
044-S3IDPIT. 2IOUT=000035 (line 3121) and 2RSIO=000143 (line 2824) are those slot numbers. The other 2 of round 35's 11
are CPFTS 100554 (line 5296) and ERLIS 060033 (line 5696). They are SYMBOL-1-LIST names but not MCTAB words.

**For the owner: a SYMBOL-1-LIST name alone.** SYMBOL-1-LIST also holds numbers that are not addresses (SGSTA=000006,
2IOUT=000035). So a name there proves the value, not that the value is a code address of this segment. The brief
counted a SYMBOL-1-LIST name as proof, and that is how it is coded (`start_proof`). For the 9 MCTAB starts the carved
MCTAB word supports it. CPFTS and ERLIS rest on the name alone.

**The heuristics that decided code versus data, after this round:**

| rule (file:line now) | before | now |
|---|---|---|
| browser routine lines (disk-reverse.py `whole_segment`, `keep_proved_code` 1319) | browser code was code | code only where the proved walk reaches it, or at a taken start |
| `code_candidate` (1286) | made a list-named data piece a routine, and its words code by `flow` | still makes the routine (the start is list-named, so proved), but its words are code only where proved |
| `walk_entry_candidate` (1331) | the full walk's "code" (subject to point A) | the proved walk only |
| `flow` going on after JPL (412, lines 444/455), `dead_after_go` (498), `else_after_go` | made words code inside a routine | cannot make code in whole-segment mode (`reach_only_code`, 567). **Still active in the per-routine mode and in decompile-corpus.py** (the probe set and the corpus, where the real source is the answer) |
| `apply_walk` (3147) | the full walk's code was code | proved code only |
| a list-named start itself | code | still code: it is a proved start by the rule, even where the proved walk refuses its own walk. **For the owner**: the start word is the one word shown as code that the walk does not prove |
| `JOIN_MAX`, `post_targets`, `listed0` | extent and text choice | unchanged; `listed0` now holds the proved lines too, so the fallback no longer brings browser code back |

**Tests first** (all seen failing on the round-35 tools: 5 of test_segment_walk.py, 4 of test_disk_reverse.py; now 0
fail): proved walk, JPL I through a cell has no target; the call is open and the cell's value is not reached; JMP I
through a cell is open; EXR with a value from a word is open; `proved_entries`; `apply_walk` with `proved`;
`keep_proved_code`; `start_proof`; `walk_entry_candidate` with `proved`.

**Step 0:** the round-35 command with a fresh Release build of HEAD and a fresh kb-L07.json gave 006-S3FS.npl,
006-S3FS.json, walk-summary.json and walk-not-reached.txt byte-equal to the committed files, before the change.

| | round 35 | round 37 |
|---|---|---|
| words equal / npl errors / mac diagnostics | 54,272 / 0 / 0 | 54,272 / **0** / **0** |
| browser starts taken / not taken | 240 / 0 | 178 / **62** (all 62 of round 35's list) |
| routines / proved / failing | 363 / 363 / 0 | **338 / 338 / 0** |
| routines all NPL / `*` lines | 83 / 5,715 | 280 / 1,373 |
| browser code words written as data | 0 | 4,181 |
| proved walk: code words / entries / symbol-list starts accepted | (none) | 2,375 / 340 (13 `--entries` starts not taken: no list name) / 347 |
| full walk: code / data / not reached | 11,318 / 2,889 / 36,743 | the same (unchanged, decides data only) |
| line check | 26,019 lines, 0 mismatches | 29,884 lines, **0 mismatches**, 0 words in no line |
| pieces / data pieces / joins | 790 / 427 / 88 | 802 / 464 / 34 |
| number words not reached | 3,827 in 237 runs | 481 in 44 runs (the cause of the drop was not checked one run at a time) |

So the routines have fewer guessed code statements, and more of their words are data. Every word is still in the one
text, in address order.

**Checks.** test_segment_walk.py 0 failed; test_disk_reverse.py 0 failed. Probe set (npl_rev_unit_tests): 245 all
NPL, 181 with `*`, 437 refused of 863, 650 checks 0 failed (unchanged). Corpus (fresh from npl_rev_units_tests,
`decompile-corpus.py ... --hold U41,U42,U43,U44,U45`): U41-U45 757 of 3196, J 545 of 3179 (unchanged: the per-routine
path keeps its defaults). 003-S3CP: its round 10; it was made again after the last tool change and is byte-equal.
Fresh Release build /tmp/prs-build-r37a, ctest -R 'npl|mac': 14 of 14 ("100% tests passed, 0 tests failed out of
14"); the folder was deleted afterwards.

Files changed: tools/npl/segment-walk.py, tools/npl/disk-reverse.py, tools/npl/test_segment_walk.py,
tools/npl/test_disk_reverse.py; in this folder 006-S3FS.npl, 006-S3FS.json, walk-summary.json (new `proved_walk`,
`proved_code`), walk-not-reached.txt and this section. Command: as round 34 (the walk and disk-reverse commands do not
change; the walk JSON now carries `proved_code`).

## 38. Round 38: a SYMBOL-1-LIST name alone proves no start; MCTAB does

**The rule (disk-reverse.py `start_proof`, every segment).** A browser routine start is taken only when:

- (a) the segment's own symbol list names it; or
- (b) a word of a table of entry addresses that the symbol lists name holds it (`ENTRY_TABLES`, `entry_table_starts`).
  The one table now is MCTAB: L07 SYMBOL-1-LIST line 3780 `MCTAB=005620`, in the carved 044-S3IDPIT (its meta.json:
  "Image of DPIT", load address 4000). ND-820023-1 SINTRAN III-VSX System Documentation, line 2219: "Address of
  routine containing the actual monitor call code. 1 word per monitor call entry. MCTAB resides on DPIT. The monitor
  call number is index in the table." 0400 slots: the next table, MPPTA=006220 (line 3756), starts 0400 words on.
  Each slot is read word for word from the carve. A table the lists do not name, or words not in the carve, stop the
  tool; or
- (c) the proved walk reaches it.

A start that rests only on a SYMBOL-1-LIST name is not taken: SYMBOL-1-LIST also holds plain numbers (SGSTA=000006,
2IOUT=000035). Its words stay as data or `*` lines, under the line `% BROWSER START nnnnnn: SYMBOL-1-LIST name only,
NOT TAKEN %`. segment-walk.py `proved_entries` takes the same rule: an `--entries` start is a proved-walk entry only
when the segment's list names it or MCTAB holds it. Before this round, a SYMBOL-1-LIST name was enough there too.
006-S3FS.json now has `start_proofs` (each taken start and the rule that proves it), plus two new counts.

**Which rule proves each of round 37's 11 starts:**

| start | name | rule |
|---|---|---|
| 050666 | SETOL | (b) MCTAB slot 012 |
| 050673 | COMSB | (b) MCTAB slot 070 |
| 050701 | UECOM | (b) MCTAB slot 317 |
| 050726 | UELOG | (b) MCTAB slot 320 |
| 051377 | IOUT | (b) MCTAB slot 035 |
| 051430 | RSIO | (b) MCTAB slot 143 |
| 051476 | MBECH | (b) MCTAB slot 325 |
| 065453 | UEADM | (b) MCTAB slot 321 |
| 122606 | TRTER | (b) MCTAB slot 330 |
| 100554 | CPFTS | none: SYMBOL-1-LIST name only, **not taken** |
| 060033 | ERLIS | none: SYMBOL-1-LIST name only, **not taken** (it is also no proved-walk entry now) |

The other 167 taken starts are (a). No start is taken by (c) alone.

**(b) also needs the page table (second step of this round).** An MCTAB word only says that the address is a MON
call's entry. A slot is a start of THIS segment only when both of these hold:

1. **The slot's page table.** MPPTA (L07 SYMBOL-1-LIST line 3756, 006220) is "PIT where the routine found in MCTAB is
   located. 1 byte per monitor call entry" (ND-820023-1 line 2220). Byte s is in word 006220 + s/2, the left byte
   for an even s. That order is proved by two sources. (a) The ND-100 Reference Manual (NDInsight,
   Reference-Manuals/ND-06.014.2A EN ND-100 Reference Manual.md lines 4580-4584): LBYT reads the word at
   (T) + (X)/2, "If the X register is even (X0 = 0), the byte is in the left part of the word" (also line 3823).
   (b) The code that reads MPPTA, SWAPP in the L07 carve 026-S3IMPIT (026-S3IMPIT.asm lines 133-162): 032144
   `025031 LDD I 31` loads A,D from the pointer at 032175 = 004204, so D = word 004205 = MONNO (SYMBOL-1-LIST line
   3976); 032154 `050022 LDT 22` loads T from 032176 = 006220 = MPPTA; 032155 `146117 COPY SD DX` puts the call
   number in X; 032156 `142200 LBYT`; the byte then goes to PCR (032166 `SHA ROT SHR 5`, 032171 `TRR PCR`). So the
   slot number is the byte index, and an even slot is the left byte. With the other order 6 of the 9 slots would
   give 010 or 012. So it is not the word 006220 + s: those words are 004004, 004010, 000001, 177777, ... and they
   differ from slot to slot. All 9 slots give byte **4**. L07 SYMBOL-1-LIST line 1469: `FPIT=000004`. ND-820023-1's
   PIT map (line 672 on) has FUPIT=3 and DPIT=7, which agree with the same list (lines 1468, 764).
2. **Which segment is on page table 4.** The carved segment table image 027-S3ISGT ("Image of segment table", load
   address 0; 024-S3SSGT, the save copy, has the same record) has 8 words per segment, with segment n at word 8n.
   Word 2 is LOGADR, "Page table No | First Logical Page", and word 3 is SEGLENGTH in pages (ND-820023-1, segment
   table entry, lines 2729-2750). Segment 6's record is `0 0 000413 000065 002513 000111 062001 0`. That is page
   table 4, first page 013 (026000, its load address), 065 (53) pages, so 026000-177777. MADR 002513 = 1355 and
   SGSTA 062001 are the values in sintran-L07-system.json. The split (page table in bits 6-11, first page in bits
   0-5) is checked on the carve itself: it gives the PIT column of ND-820023-1 section 2.5 for segments 3, 4, 5, 6,
   7, 22, 23, 35, 42, 47 and 51. **In the whole image, segment 6 is the only segment with pages on page table 4.** So
   for each of the 9 addresses, segment 006 is alone there.

`entry_table_starts` now reads both, for every slot and every segment. A slot whose page table has no segment over
the address, or another one, or more than one, is refused. Its start gets `% BROWSER START nnnnnn: MCTAB entry, page
table not proved, NOT TAKEN %`. In 006 no slot is refused (count "MCTAB entry, page table not proved": 0). The 9
starts stay taken, and each one's `start_proofs` text says so, for example `MCTAB slot 012, PIT 4 (MPPTA), segment
006 alone there`.

**What this does not prove:** the image is the segment table as carved. A segment that the RT loader or SEGADM puts
on page table 4 later while the system runs is not in it. The rule reads the image only.

**Tests first** (seen failing on the round-37 tools: 4 of test_disk_reverse.py, 1 of test_segment_walk.py; the
page-table step was seen failing as well: test_disk_reverse.py stopped with a TypeError on the old function; now 0
fail): `entry_table_starts` (slots read word for word; a slot taken only when its MPPTA byte's page table holds this
segment alone over the address; one below the segment or on another page table refused; another segment gets none;
a table no list names stops loudly); `start_proof` with tables, and with a SYMBOL-1-LIST name alone; `not_taken_note`
(the MCTAB, SYMBOL-1-LIST and no-list lines); `proved_entries` with tables; and segment-walk.py uses
`entry_table_starts` and no SYMBOL-1-LIST set.

| | round 37 | round 38 |
|---|---|---|
| words equal / npl errors / mac diagnostics | 54,272 / 0 / 0 | 54,272 / **0** / **0** |
| browser starts taken / not taken | 178 / 62 | 176 / **64** (2 on a SYMBOL-1-LIST name only) |
| taken by rule | (not counted) | (a) 167, (b) MCTAB with page table 4 proved 9, (c) 0; MCTAB page table not proved 0 |
| routines / proved / failing | 338 / 338 / 0 | **336 / 336 / 0** |
| routines all NPL / `*` lines | 280 / 1,373 | 280 / 1,301 |
| browser code words written as data | 4,181 | 4,175 |
| proved walk: code words / entries / open | 2,375 / 340 / 335 | 2,371 / 339 (14 `--entries` starts not taken; 060033 is the new one) / 333 |
| line check | 29,884 lines, 0 mismatches | 29,815 lines, **0 mismatches**, 0 words in no line |
| pieces / data pieces / joins | 802 / 464 / 34 | 800 / 464 / 34 |
| number words not reached | 481 in 44 runs | 420 in 39 runs (the 5 ERLIS runs 060037-060145 left the list: ERLIS is no routine now) |

The 4 code words the proved walk lost are 060033-060035 and 060050 (ERLIS).

**Checks.** test_segment_walk.py 0 failed; test_disk_reverse.py 0 failed. Probe set (npl_rev_unit_tests): 245 all
NPL, 181 with `*`, 437 refused of 863, 650 checks 0 failed. Corpus (fresh from npl_rev_units_tests, round-27
arguments): U41-U45 757 of 3196, J 545 of 3179. 003-S3CP: its round 11. Fresh Release builds /tmp/nmo-build-r38a (first step) and /tmp/nmo-build-r38b (page-table step), each ctest -R 'npl|mac': 14 of 14 ("100% tests passed, 0 tests failed out
of 14"); both folders were deleted afterwards.

Files changed: tools/npl/disk-reverse.py, tools/npl/segment-walk.py, tools/npl/test_disk_reverse.py,
tools/npl/test_segment_walk.py; in this folder 006-S3FS.npl, 006-S3FS.json, walk-summary.json, walk-not-reached.txt
and this section. Commands: as round 37 (fresh kb-L07.json; walk with the round-14 JSON e113e5f63 as entries; then
disk-reverse with `--walk --walk-code code --join-forward --sources`; then the not-reached run).

## 39. Round 39: every constant as its full 16-bit octal word, never with a minus sign (owner rule 2026-12-22)

Owner ruling (2026-12-22): "do not use -value in the npl, use a 16 bit octal value instead where bit 16 is set to make
it negative, because it may not be signed". A general rule, for every segment and for the probe set.

**Where a negative number was written, and what each place does now:**

| place | before | now |
|---|---|---|
| src/npl/reverse/nplrev.c `number_text` (data words, pool words, `SAx n`, `AAx n` from our npl's MAC) | `-%o` when bit 15 was set: `INTEGER L6:=-3760` | the full word: `INTEGER L6:=174020` |
| nplrev.c, `SAx -n` as the words' decoder writes it | `T:=-1`, `A:=-6` | `T:=177777`, `A:=177772` (new `word_text`) |
| nplrev.c, `AAx -n` as the decoder writes it | `A-5` | `A+177773` |
| nplrev.c, `AAx n` with bit 15 set | `x` + number_text, the `+` left out for a negative | always `x+`word |
| tools/npl/disk-reverse.py `pool_far_literals` `value` | a pool word 100000 or more written negative | the word as it is |
| disk-reverse.py `macro_prologues`, the FLEAV exit | matched `A:=-n; GO FAR SPOP` | matches `A:=w; GO FAR SPOP`, w 177600-177777, and the frame is 200000 - w |

No place writes the text from a decision on whether a value is signed. **Minus signs left in the text, and why:**

- **Shift counts.** NPL itself takes the count signed. The real sources write it that way: NDInsight SINTRAN/NPL-SOURCE
  and NPL-SOURCE-2 have `SHZ -n` 1,533 times, `SHR -n` 22 and `SH -n` 115, and never an unsigned count. Two examples are
  NPL-SOURCE/NPL/5P-P2-MON60.NPL line 463 `A:=X SHZ -2=:D` and line 648 `AD SHZ -12`. nplrev.c's shift form (`neg ? "-"`,
  from the SHR field of the instruction, not from a value) is unchanged. 006 has 7 such lines, for example
  `A:=X SHZ -2` and `A SHZ -10`.
- **Register operations that are not a constant.** These are `A-` and `A-,` (RADD CM2/CM1 CLD, nplrev.c line 1690) and
  `D-1` / `L-1` (RADD CM1, line 1699). The `-` is the operation and no constant word is written, so they stay.
- **MAC text, not NPL constants.** disk-reverse.py `rel_text` (line 106, `*-12`) and the 8-bit B/X displacements
  (lines 157, 159, 161, `-22,B`) are MAC operand fields, signed by the 8-bit field. Line 172 is `SAT -1`, the decoder's
  text that npl-rev reads; npl-rev now turns it into `T:=177777`. One `*` line in 006 keeps a P-relative `*JMP I *-12`.
  DISP fields were already written as words (`DISP 177774`); a made DISP name says minus with an M (`DM4`), and that is
  a name.

**Our npl with each unsigned form (src/npl unchanged).** Each pair below was compiled by our npl, and the two MAC texts
are equal: `T:=-1` / `T:=177777`; `A:=-3760` / `A:=174020`; `A:=A-1` / `A:=A+177777`; `X:=-200` / `X:=177600`;
`INTEGER L6:=-37711` / `:=140067`; `INTEGER ARRAY L6:=(-1,-37711)` / `(177777,140067)`; `INTEGER POINTER L6:=-32320` /
`:=145460`. Both segments' round trips (below) cover the rest. **No compiler finding.** Not measured: whether the real
NPL-1896D gives the same words for the unsigned forms. No probe was run on it this round.

**Tests first.** These were seen failing on the round-38 library: test_nplrev.c, 6 of 654 checks (`SAA -6` ->
`A:=177772`, `SAT -200` -> `T:=177600`, `AAA -5` and `AAA 177773` -> `A+177773`, a data word 140067, and
`DOUBLE POINTER L1:=147417`). test_disk_reverse.py's pool and FLEAV strings were changed to the unsigned form.
Now 0 fail.

| | round 38 | round 39 |
|---|---|---|
| words equal / npl errors / mac diagnostics | 54,272 / 0 / 0 | 54,272 / **0** / **0** |
| routines / proved / all NPL / `*` lines | 336 / 336 / 280 / 1,301 | the same |
| line check | 29,815 lines, 0 mismatches | the same (**0 mismatches**, 0 words in no line) |
| lines with a minus sign before a number | 12,864 | 8 (7 shift counts, 1 `*JMP I *-12`) |
| text lines changed | - | 12,865 |
| walk-summary.json, walk-not-reached.txt | - | byte-equal to round 38 |

006-S3FS.json differs from round 38 only in `lines`.

**Probe set and corpus.** Probe set (npl_rev_unit_tests): 245 all NPL, 181 with `*`, 437 refused of 863. That is the
same as round 38, because it counts MAC round trips and both forms give the same MAC. 1,967 MAC lines came back as NPL
and 355 as `*` lines (round 38 did not record these two numbers). Corpus (fresh from npl_rev_units_tests, round-27
arguments): U41-U45 statements equal to the real source **737 of 3196** (757 before), J **530 of 3179** (545 before).
The corpus compares our statements with the real source text, which writes the signed forms (`X-2`, `T:=-1`). Our
`X+177776=:D` (U42.side.txt) is no longer equal to such a statement. That this explains all of the 20 and 15 statements
lost is a GUESS: the lost statements were not listed one by one.

Checks: test_disk_reverse.py 0 failed; npl_rev_unit 654 checks 0 failed; MinGW gcc -O3 -DNDEBUG -std=c99 -Wall -Wextra
-Wpedantic -Werror on nplrev.c and test_nplrev.c clean. A fresh Release build /tmp/uns-build-a7q3, ctest -R 'npl|mac':
14 of 14 ("100% tests passed, 0 tests failed out of 14"). The folder was deleted afterwards.

Files changed: src/npl/reverse/nplrev.c, tests/npl/test_nplrev.c, tools/npl/disk-reverse.py,
tools/npl/test_disk_reverse.py; in this folder 006-S3FS.npl, 006-S3FS.json and this section. Commands: as round 38
(fresh kb-L07.json; disk-reverse with the committed walk-summary.json, `--walk-code code --join-forward --sources`;
the walk with the round-14 JSON e113e5f63 as entries, then the not-reached run).

## 40. Round 40: data written as the real source writes it (owner rule 2026-12-22)

Owner ruling (2026-12-22): write data in the text the way the real SINTRAN source does. Example: RDISK had
`INTEGER L4=?,..,L100=?` on 8 lines, and no line named any of them before its own `:=` line.

**What the real source does** (NDInsight SINTRAN/NPL-SOURCE/NPL/5P-P2-MON60.NPL, read for this round):

- `=?` for names of another file or the resident part, at the top (lines 14-24, 33-34: `INTEGER 5SPASSTYPE=?` ..
  `INTEGER ARRAY 5IFUNCS=?`). **And also** in a SUBR head, for a name a line uses before its place: line 332
  `INTEGER 9FLRMSG=?,9FLRSIZE=?`, line 525 `INTEGER POINTER CHMLREG=?`, lines 613-614 `INTEGER CNP=?` /
  `INTEGER POINTER INZ5LREG=?`, used at line 617 `A:=L=:"INZ5LREG"` and line 649 `A=:CNP`, declared at lines 657-658.
  So "=? only at the top" is not what the file does; "=? only where a name is used before its line" is.
- Data local to code is written once, at its place, with its value, after a GO over it: lines 655-661
  `GO INZ1; *)FILL` / `INTEGER POINTER INZ5LREG` / `INTEGER INZRTP,CNP` / `INTEGER INZPRT:=INZRTP` / `INZ1:`.
- A run of data words is one INTEGER ARRAY: line 357 `INTEGER ARRAY PM104:=(5TM,5TMUNIT)`, line 1851
  `INTEGER ARRAY PIP:=(IP1)`.
- A quoted name may come before its declaration with no `=?`: line 428 `A:="INZPRT"`, declared at line 659; the file
  has no `INZPRT=?`.

**The rules (src/npl/reverse/nplrev.c, every segment).**

- `forward_refs` (new) reads, for each data word local of a SUBR, which lines name it: plain before its place, only
  after it or quoted, or none. `forward_data` writes `NAME=?` in the head only for a word named plain before its place.
- `declaration`: at the place of a word no line names, the word and the next such words (each a number, not a pointer)
  are one `INTEGER ARRAY` named by its first word, at most 12 values a line; the next line takes the name of its first
  word. A word a line names keeps its own `INTEGER NAME:=n` and cuts the run.
- disk-reverse.py is unchanged; its other `=?` lines (RL07 `INTEGER G=?` in front, pool names) were already written only
  for names used before. Checked over the new text: each of the 661 names on a `=?` line in 006 (16 in 003) is named
  plain on a line between its `=?` and its place.

**Our npl with each form (src/npl unchanged), 2026-12-22:** `INTEGER ARRAY L4:=(54070,50070,140067)` after the code of a
SUBR gives the same MAC words as three `INTEGER Ln:=` lines, 0 errors; `A:="L2"` before `INTEGER L2:=7` gives `LDA (L2`
with and without `INTEGER L2=?` in the head, 0 errors. **No compiler finding.** Not measured: the real NPL-1896D on these
forms (no probe run on it this round). Not used: array values that are names (`PM104:=(5TM,5TMUNIT)`); an array holds
octal numbers only, since a name value in an array was not measured on our npl.

RDISK now reads:

    SUBR RDISK,WDISK
    INTEGER POINTER L3=?
    DOUBLE POINTER L2=?
    ...
    CALL L3
    INTEGER ARRAY L4:=(54070,50070,140067,124003,170537,124057,146171,175220,124003,56001,124002,56000)
    ...
    DOUBLE POINTER L2:=147417
    INTEGER POINTER L3:=SPUSH
    INTEGER ARRAY L72:=(147515,147715,147505,33740,100130,77542,3776)
    RBUS

**Tests first.** test_nplrev.c, 5 new words cases (a run as one array; a named word keeps `=?` and cuts the run; named
only after its place; named only quoted; 13 words on two lines). Against `git show HEAD:src/npl/reverse/nplrev.c`:
659 checks, 5 failed. Now 659 checks, 0 failed.

| | round 39 | round 40 |
|---|---|---|
| words equal / npl errors / mac diagnostics | 54,272 / 0 / 0 | 54,272 / **0** / **0** |
| routines / proved / all NPL / `*` lines (json) | 336 / 336 / 280 / 1,301 | the same |
| text lines (006-S3FS.npl) | 34,651 | **10,171** |
| lines with `=?` | 3,811 | **611** |
| data lines (a declaration with `:=`) | 26,792 | **5,512** |
| of them INTEGER ARRAY lines | 2,358 | 4,578 |
| lines starting `*` | 1,288 | 1,288 |
| line check | 29,815 lines, 0 mismatches | **8,535 lines, 0 mismatches**, 0 words in no line |

006-S3FS.json differs from round 39 only in `lines` and `line_check` (its line count). walk-summary.json and
walk-not-reached.txt were not made again this round (in either folder): the text used the committed walk JSON, and
the not-reached run, which reads the text, was not run.

**Probe set and corpus.** Probe set (npl_rev_unit_tests): 245 all NPL, 181 with `*`, 437 refused of 863; 1,967 MAC lines
as NPL, 355 as `*` lines. The same as round 39: no probe has a labelled data word that the old rule declared `=?` without
need, or the probes' MAC round trip is the same either way (which of the two was not split out). Corpus (fresh from
npl_rev_units_tests, round-27 arguments): U41-U45 **737 of 3196**, J **530 of 3179**, the same as round 39. Why it does
not move was not measured; GUESS, NOT VALIDATED: the corpus scores the units' statement lines, and the units' MAC from our
npl rarely holds labelled data runs in the form these rules read.

Checks: npl_rev_unit 659 checks, 0 failed; MinGW gcc -O3 -DNDEBUG -std=c99 -Wall -Wextra -Wpedantic -Werror on nplrev.c
and test_nplrev.c clean. A fresh Release build /tmp/dat-build-r40x7, ctest -R 'npl|mac': 14 of 14 ("100% tests passed, 0 tests failed out of 14"). The folder was deleted afterwards.

Step 0: with HEAD's tools the round-39 command gave 006-S3FS.npl, 006-S3FS.json, 003-S3CP.npl and 003-S3CP.json
byte-equal to the committed files. Command: as round 39 (fresh kb-L07.json; disk-reverse with the committed
walk-summary.json, `--walk-code code --join-forward --sources`).

Files changed: src/npl/reverse/nplrev.c, tests/npl/test_nplrev.c; in this folder 006-S3FS.npl, 006-S3FS.json and this
section; in the 003-S3CP folder 003-S3CP.npl, 003-S3CP.json and its round 13.

## 41. Round 41: SUBR lists over lines (@ICR), segments with equal words

006-S3FS: the 3 joins refused for the SUBR line are now kept (SETTF with 23 names, 106043, is written over 3 lines). No new browser routines: 012-S3SFS has equal words and base, but the browser files none under it.

| | before (HEAD) | after |
|---|---|---|
| words equal / npl errors / mac diagnostics | 54,272 / 0 / 0 | 54,272 / 0 / 0 |
| line check: lines / mismatches | 8,535 / 0 | 8,533 / 0 |
| routines / proved / failing / all NPL | 336 / 336 / 0 / 280 | 333 / 333 / 0 / 280 |
| pieces / joins (pieces joined) | 800 / 34 (96) | 797 / 34 (99) |
| joins refused, SUBR line over 126 characters | 3 | 0 |
| star lines | 1,301 | 1,297 |
| text lines | 10,171 | 10,166 |

**Rule 1, a SUBR list over lines.** A SUBR name list longer than the 126-character line is no longer refused. npl-rev
(src/npl/reverse/nplrev.c `subr_over_lines`) writes it as the real sources do: `@ICR`, `SUBR ` and the names, each
line but the last ended by a comma, continuation lines indented 5 spaces, the last ended by `;`, then `@CR;`. Copied
from NDInsight SINTRAN/NPL-SOURCE/NPL/RP-P2-MONCALLS.NPL 3162-3165 (also NPL-SOURCE-2/NPL/09-CDR2.NPL 496-500,
MP-P2-TAD.NPL 362-367, CC-P2-N500.NPL 178-181). Each line at most 64 characters, the longest of the 8 such lists in
the real sources (CC-P2-N500.NPL 179). Outside @ICR a line ending in a comma is an error in the real NPL-1896D and in
ours; under @ICR the command waits for the `;` (probes SL01-SL31, commit 58c3ec40d). disk-reverse.py keeps the block
together: `split_routine_text` takes the @ICR line with the SUBR, `layout_text` leaves the block as npl-rev wrote it,
and `subr_list_names` / `subr_list_end` / `subr_list_head` read the names over all lines and put inserted lines after
`@CR;` or in front of `@ICR`. A first run without those helpers gave 15 npl errors (the @ICR line lost) and then
ALREADY DEFINED ID13 in our mac (a continuation line's names were not seen as SUBR names). Unit test
test_nplrev.c "a SUBR list over 126 characters" failed first: "want the @ICR form, got names: SUBR line longer than
126 characters".

**Rule 2, segments with equal words.** `whole_segment` takes the browser routines of every segment whose carved words
and base equal this one's (disk-reverse.py `equal_word_segments`: the .bin files compared byte for byte and the load
addresses compared, never the names). Each start is still taken only through `start_proof`. The routines count as this
segment's. segment-walk.py `browser_check` reads them the same way. In L07 the only pair among the committed segments is
017-S3SMPIT = 026-S3IMPIT (032000). 006-S3FS = 012-S3SFS (026000) also have equal words, but the browser files no
routines under 012, so 006 gets nothing new. The JSON counts have a new key, "browser routines also of the segments with
equal words and base". Test test_disk_reverse.py "equal_word_segments" failed on HEAD's disk-reverse.py (no such
function) and passes now.

Commands: fresh kb-L07.json; 017, 025, 026 as their round 1 (pass A, the walk, pass B, the not-reached run, whose walk
JSON was byte-equal again); 006, 003, 016, 044 pass B with their committed walk-summary.json.

Checks: npl_rev_unit_tests 663 checks, 0 failed (probe set: 876 tried, 246 all NPL, 181 with `*`, 449 refused; the same with and without rule 1); test_disk_reverse.py 0 failed; corpus (fresh from npl_rev_units_tests, round-27 arguments) U41-U45 737 of 3196, J 530 of 3179, as before; MinGW gcc -O3 -DNDEBUG -std=c99 -Wall -Wextra -Wpedantic -Werror on nplrev.c and test_nplrev.c clean; fresh Release build, ctest -R 'npl|mac': 14 of 14 ("100% tests passed, 0 tests failed out of 14"); the folder was deleted afterwards.

## Round 2026-12-23b: SUBR names that label no line; the .json made again

Tool change (disk-reverse.py, `unlabelled_entries`): a symbol-list name inside a routine piece is a SUBR name only when it labels a line of the routine's own text. When the word it names became a word our npl writes itself (a pool word after EXIT, a word of an INTEGER ARRAY), the routine is proved again without that name, and the other routines write the address as any address with no label. Found on the resident common code: RTREF 004007, LAMIH 004376 and SYLDT 004377 were SUBR names with no label, and 7 literals naming them assembled to 0 with no npl error. Also `file_stem`: the .npl and .json file names take the segment key with a blank as '-'. Tests: three new cases in test_disk_reverse.py, seen failing (3 failed) with the two functions taken out, passing with them.

Made again: pass B with the committed walk-summary.json, fresh kb-L07.json (1,017 routines), a fresh Release build. 13 entries of this text were such names (`entries_without_label` in the .json). The text changes only where they stood: the SUBR lists are shorter (a list that no longer needs two lines loses its @ICR/@CR pair). All words still equal. The .json now carries `probe_ops_measured` 50 as the tool writes it.

| check | result |
|---|---|
| words equal, npl errors, line check mismatches | all equal, 0, 0 |
| routines proved | all |

## 2026-12-23: 012-S3SFS not made (twin)

012-S3SFS = 006-S3FS: the carved .bin files compared word by word, 54,272 words, 0 differ (md5 4bf45e67... both); base
026000 both (meta.json; 027-S3ISGT records LOGADR 000113 for 012 and 000413 for 006, first page 013 = 026000 in both).
Same bytes and same base, so 012-S3SFS gets no folder of its own. The 012 symbol list is FILSYS-SYMBOLS, as 006.

## Round 2026-12-24: who blocks the 420 number words not reached; which round-14 entries are proved

No tool changed this round, so nothing was made again and no text changed. **Step 0:** with a fresh Release build
of HEAD and a fresh kb-L07.json, the round-38 walk command (the round-14 JSON e113e5f63 as entries, `--not-reached`
on the committed 006-S3FS.npl) gives walk-summary.json and walk-not-reached.txt byte-equal to the committed files
(cmp, also against `git show HEAD:`). The Next list's 3,826 words in 236 runs was round 34's figure; since round 38
the file holds **420 words in 39 runs**.

**Item 4: the runs by what blocks them.** The reason printed in walk-not-reached.txt names only the word in front of
a run. So each run was traced back here, over the flow (next words, calls, far jumps, the words after a call)
through words not reached, to the reached words where the path stops. For each of those, the called code was walked
with `Walk.returns` to the first path that comes back open. Runs reached only as operands were traced through the
words that read them.

| group: what blocks the run | runs | words | where (piece: blocking call -> first open path) | can it be proved now? |
|---|---|---|---|---|
| A. a far jump (JMP I) after the caller's L is lost. 8 such jumps: 5 through a cell holding SPOP 003776, 2 to a word `STA 2,B` (where it goes next was not followed), 1 to 071732 | 20 | 309 | RLPAG 050654 -> 050206 (SPOP); RSPAG 051151 -> 050206; FFILE 065154 -> 064712 -> 065121; SOFT 066130 -> 040303 (SPOP), 066715 -> 072007 (SPOP); FCON 067107 -> 071453 -> 071732; GPUPI 075002/075050 -> 051500 -> 052062; BCLOS 103370 -> 072602 (SPOP); CLEAS 141546 -> 053211 (SPOP) | **no.** SPOP stores through RTREF 004007 before it reads the return word (round 33). The words do not show where RTREF points while S3FS runs. This is Next item 2 |
| B. POF in the called code (resident 000241, reached through LOGPH 010376 -> 010421 -> 000215) | 6 | 9 | SMAX family 103714, 103726, 103743, 103760, 103775 -> 072620; GPUPI starts 074510/074513 -> 074560 | **no.** After POF the words are fetched from physical memory, which the carve does not hold (round 34) |
| C. `RADD ST DP` (P := P + T) at resident 000411 | 9 | 40 | 500MT: refused starts 026375-026407 and the call at 026362 -> 000352/000354; XMRW 026602 -> 000374 | **no.** T is set by the words (`SAT n` at the even entries 000340-000372, `COPY DT` at 000374). But `TRR PCR` at 000406 loads a paging control register from A, which is built from memory (`LDA 17,X`, `AND`, `ORA`). The words do not show which level it sets, so they do not show which words are fetched after it. The targets 000412-000417 are also `JMP I` through cells (point A) |
| D. our own list names the code's only start, and that start is refused because its walk is open | 2 | 62 | SETAL 171272: starts SPORT 167463, ESCMA 170076, R1PAG 171014, DO1SU 171637 (calls not known, `JMP ,X`/`,B` at 171404); TRAPR 172700, 172770: start HEAPR 172330 (call at 172403, `JMP ,X`/`,B` at 172620); RSPAG 051431: starts LIUSE 145374, USEST 145376 (call at 145412) | **no.** No word of 006 or of the resident words jumps or calls into this code. Its callers are not in these words |
| total | 39 | 420 | | |

RSPAG 051400-051427 also lies after the refused starts 051353 and 051355, whose walk stops at `EXR SA` 051405. It
is counted under A, its flow root (051151). The run 026435-026441 (500MT) is read only by words at 026342-026350,
which lie behind the call at 026362 (group C).

**No group has a proof, so no rule was built.** Each group stays open, named above with its reason.

**Item 2: which round-14 entries are proved.** The round-14 JSON has 336 routine entries (pieces with status npl or
npl with `*` lines). The walk adds 17 FENTR prologue starts. They are not counted here.

| proof | entries |
|---|---|
| MCTAB slot with page table 4 proved (rounds 37-38; words of 044-S3IDPIT and 027-S3ISGT) | **36**: 500MT SLRMO CPUST SPCLO RDISK DOPEN BCLOS SETUP WCI SETW SMAX MROBJ DWOBJ MRUSE GUSNA GUIOI SFACC SETTF STEFI SPEFI MRNFI RSPQE APSPF SUSCN RUSCN FDFDI WDIEN RESDI 500RD COPAG DELPG MGFIL FOBJN SDRUS MFFSC TRTER (TRTER has no own-list name). Round 38 counted 9 starts taken by the table rule alone. That was a count over the 240 browser starts, and it was not compared with this one |
| an NPL source line, tied to the L07 words | **2**: FOFT 066072 and RBUF 071771. NDInsight SINTRAN/NPL-SOURCE/NPL/CC-P2-COMMON.NPL line 433 (address 020321) is `CALL FOFT; GO NXBUF; CALL RBUF`. The L07 resident words there are 020321 `JPL I *+136` (cell 020457 = 066072) and 020323 `JPL I *+135` (cell 020460 = 071771), and each name has only that address in the L07 lists |
| an NPL source calls the name, but the source file is not tied to L07 addresses | 4: XMRW (NPL-SOURCE-2/NPL/11-CDR3.NPL 375, `GO FAR XMRW`), SINBT and SOUTB (NPL-SOURCE-2/NPL/05-SSCOM.NPL 19 and 22, the MINBT/MOUTB macros `JPL I (SINBT` / `JPL I (SOUTB`), R3BUF (NPL-SOURCE-2/NPL/24-SYMBOLIC-DEBUGGER.NPL 1203, `CALL R3BUF`). Each name has only one L07 address. NOT counted as proved |
| reached by the proved walk (no cell values) from the MCTAB entries, or from the other entries | 0. The segment's calls all go through pointer cells, which the proved walk does not follow |
| no proof | **294**, 280 with an own-list name and 14 with none (RV1-RV7, RV10-RV14, LPL3A, ERLIS) |

Searched and not counted: OUTST matched only in comments (`% MONITOR CALL OUTST:`, 11-CDR3.NPL 176,
RP-P2-MONCALLS.NPL 3521). RDISK, RMAGT and SPARM matched labels of the same name defined inside the calling file
(PH-P2-OPPSTART.NPL 710, 24-SYMBOLIC-DEBUGGER.NPL 1253 and 1308).

The 294 by name: FCSTA UNLQ COMEN RSCAL SVCAL GETCH GTTCH PUTCH COPYS ACOPY SETBL CPTYP GDIRA GNAMA EULOC CABST
BABST MABST FDABS SABST SUCPB BIOAC 7LOGG 7MCTY FBREL CDATF SDATF CTOWQ COLFI CLOUT MPYAT ATMUL DMULT DDMUL LOCKQ
UNLCQ WRITQ READQ INITQ FINDQ RSPQB GDATE G3NWT GDEVB G3BUF CL1DB RBLOC RCBLO WBLOC WCBLO WTAPE COMPP SSIZE GSIZE
RSSPG GSSIZ CHDEN RXDIR WXDIR REENB WDIRS CHDAV MOCTA DECIT DDECI TWODE OUTRC OUTST OUTTX LDATE LACCW APPST COMPS
DUMP CHANG SEPST SEPPA SEPFS SEPUS CLPAR FERRO GNAMR SPACI TSTWP GDIRI GNAMI GMAIN GNEXM GDDRT GNFLA FBFBU RBFBL
WBFBL WBFBU RLPAG TPAGF RSPAG GP5IX RV1 RV2 FINDX RV3 RV4 WINDX LPL3A RV5 TUSSY TUSRT TUSEN RUSPW FUSEB RUSER WUSER
RUSEB GMFKN GMUSI COLUN GUSEN CUSED GDEFD GUSAC GSYSI FOBJB ROBJE WOBJE ROBJB GOBJI GFILI DIRUN GPREV GNEXV ERLIS
GFILN MDEAB REMCH COBJE SHRIN JNALL CHNUS INSUS RMVAL RMUSF DLOBJ CRNEW GCFIL FFILE SOFT OFRND FCON FOPEN CHECP
FCL1 FCL2 STDUO RBYTE SBLOP SBLSZ SETPO SMAXB CPFIL INSQB GPUPI RV6 RV7 WBACK GPAGE RV10 REBUF WRBUF FREA RV11 RV12
FWRT FOPTB DECTS DEENT CHDUO CHLDN FGET FPUT RV13 RV14 MGFNA GTYPR GTOPF RDRUI CHNAM CALAB RMAGT SPARM OPENF CONNF
CLOSF SBLOS SPERO SBYTP SBLOC RELFI WHEFI OPRTF XFPEN CORTF XFCNN CLRTF OPENS COPFI SAVDI SRESD GDIRE GPOOL CHRON
RGPOO GDINA RGDIN QUINI CLTOT DCPOO RCPOO ECLCO WNKER WBDIO WERRE FPOOL CPOOL AREST OPARE CLALL DPOOL DSHIN GVACD
CRPRT OPPRT CRMSG DCRPR DOPPR DCRMS CLPRT DCLPR WRMSG SNMSG RCMSG CRDIR ALBIT RNDIR ENDIR RLDIR CLEAS LIMAS DLMST
CRUSE RNUSE DLUSE GIUSE TAUSE DUUSE CHUSE CHANP CLPAS CRFRI DLFRI SFRIA SIFRI LIFRI XRTRF DUPAG CHPAG DUBIT CHBIT
DUOBJ CHOBJ RESFI UNDIR SMSSI LIALL LSTFI FILOG STARS STSPL STPRI LSPOQ FPERI FFILI MSPQE SNSPC BSPRI DSCON SSFOR
LSFOR SETAL COPBF XCRLF SPRIN PRIFF TRAPR.

**Checks.** No tool changed, so the regeneration of the L07, K05 and M06 folders, the probe set and the corpus were not
run (they check tool changes). Fresh Release build /tmp/dec2-build-w1, ctest -R 'npl|mac' </dev/null: "100% tests
passed, 0 tests failed out of 15". The folder was deleted afterwards.

Files changed: this section and the Next list above.
