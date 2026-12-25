# The real NPL-1896D and the real MAC on proved segment texts (L07), 2026-12-25

Question: can ND's own tools rebuild a proved SINTRAN segment text, word for word? Today's proof
(tools/npl/disk-reverse.py, the "whole" step) uses nd-lang's own `src/npl` and `src/mac`. This page is
the first step of the owner's decision of 2026-12-25 ("Yes, all segments"): one small segment through
the real tools, then the largest one to find the limits.

## How the real tools ran

Both stages are `tools/oracle/npl-oracle.sh`, unchanged, on the oracle lane: nd100x, a private copy of
`BIGDISK0-K-100.IMG` (SINTRAN K on an SMD pack, NPL-1896D and MAC on it), user NPC. The run folder
(`ND100_WORK`) was a folder in the WSL home, because a fifo cannot be made on the Windows drive
(`mkfifo: ... Operation not supported`).

1. NPL: `npl-oracle.sh SEG.npl OUT/npl`. This runs `NPL` and then `@DEV SEG:NPL,"SEG:LIST","SEG:MAC"`, and
   gives back the MAC text and the listing.
2. MAC: the input file is the line `BASE/` (the segment's load address in octal), followed by the MAC text
   from step 1. Then `ORACLE_MAC=2 npl-oracle.sh SEG.mac OUT/mac-SEG`. The script wraps the file in
   `)9BEG ... )9END )9EOF` and runs `MAC`, `)9ASSM SEG:MAC,,"SEG:BRF"`, `)9TSS`. It gives back the BRF.
3. The words: the BRF groups are read with `brf_reader_init` / `brf_next` from `src/ndtools/brf`. `brfdump`
   prints nothing for these files (see the BRF notes below). Then the image is built: LF loads at
   BASE + load address, and AFR adds W1 to the word at W2 (program base 0 for this absolute unit). The image
   is compared with the carved `segments/SEG.bin` of `<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500`,
   one word at a time.

## Results

| segment | base, words | real NPL | real MAC | words equal to the disk |
|---|---|---|---|---|
| 031-S3SSPD (smallest text, data only) | 164000, 1,024 | 0 ERRORS DETECTED | 000000 DIAGNOSTICS | **1,024 of 1,024** |
| 041-S3IMED (code: 3 routines, a `*` line) | 026000, 1,024 | 0 ERRORS DETECTED | 000000 DIAGNOSTICS | **1,024 of 1,024** |
| 025-S3IRPIT (largest text, 635,544 bytes) | 032000, 52,224 | **6 ERRORS DETECTED** | stopped, see below | not compared: the compile failed |

On both small segments the real tools took the whole text in one piece, and every word is equal to the
disk. On the large one the real NPL took the whole text, with no size, file or symbol-table limit
showing. It refused one statement form.

### 025-S3IRPIT: the real NPL refuses `K:=0`

The real NPL prints `***** ERROR, ILL. OPERATION  -K-` and writes NO word for these lines of
`npl-segment-025-S3IRPIT-2026-12-22/025-S3IRPIT.npl`:

| text line | statement | console message |
|---|---|---|
| 1132 | `K:=0; GO L4` (after `S13ER: GO L12`) | `S13ER+1 IN AOC10 ERROR, ILL. OPERATION  -K-` |
| 3583 | `MGTTY: K:=0` | `MGTTY+0 IN MGTTY ...` |
| 4367 | `MCEES: K:=0` | `MCEES+0 IN MCEES ...` |
| 4410 | `MGDAE: K:=0` | `MGDAE+0 IN MGDAE ...` |
| 4922 | `IMGET: K:=0` | `IMGET+0 IN UELOG ...` |
| 6015 | `CRARR: K:=0; GO L1` | (6th error, in the listing) |

Our `src/npl` compiles the same line to `BSET ZRO SSK`; at MAC line 6915 the real compiler's MAC text is
empty and ours holds that word. `K:=1` (10 lines in the text) is taken by the real NPL. The listing also
marks `%****UNDEF: LOGPH` (line 3405, `GO FAR LOGPH`) and `%****UNDEF: RET` (line 6033, `GO FAR RET`).
These are not counted among the 6 errors.

Because 6 words are missing, every later word moves down by one. The real MAC then printed
`**** ERROR AT: 037351 **** RANGE EXCEEDED` and `**** ERROR AT: 041244 **** RANGE EXCEEDED`. After that
it was stopped by the script, not by MAC itself (`USER BREAK AT  171372B`). For each step the MAC stage of
npl-oracle.sh waits for 3 seconds with no output (`wait_quiet 3`) and then sends `)9TSS`. A 52,224-word
assembly is silent for longer than that. So the real MAC on a large segment is NOT measured yet, and the
oracle script needs an option for a longer quiet wait before it can be.

The text was not changed. The difference belongs in `docs/real-compiler-faults.md` or BUGS.md, and in the
segment's README, once someone decides between two fixes: our npl refuses `K:=0` as the real one does, or
the text writes that word another way.

## BRF notes (measured)

- The real MAC writes the `BASE/` line as SFL (group 10) with W1 = BASE. Our `mac -B` on the same input
  writes SRL (group 12) with W1 = BASE + 1, and every AFR is then one higher too. The loaded words are the
  same (041: the real words equal the disk, our words equal the disk). But the two BRF files differ in 17
  bytes (041) and 2 bytes (031). `tools/npl/brf-check.sh` would report this as a difference.
- Neither BRF (real or ours) holds an END or EOF group: the file stops after the last load group. `brfdump`
  prints a unit only at END/EOF, so for these files it prints its summary line and nothing more.

## Time

| step | 031 (1,024 words) | 025 (52,224 words) |
|---|---|---|
| NPL run: boot, log in, compile, files out | 26 s | 234 s |
| MAC run: boot, log in, assemble, files out | 31-34 s | not measured (stopped) |

One boot with log-in costs about 20 s (GUESS, NOT VALIDATED: taken from the 031 run, whose compile is
very small). That leaves about 214 s for 52,224 words of NPL, about **4 s per 1,000 words**. Estimate for
all 130 committed texts (L07, K05, M06 and the resident ones; 31.3 MB of text, about 2.5 M words if the
bytes per word of 025 hold, GUESS): NPL about 3 h, plus 260 boots at about 1.5 h. MAC time per 1,000 words
is unknown until the quiet wait is fixed.

## What a split would have to keep

No split was needed on these three texts, and none was made. If one is needed later (for example if the
real MAC turns out to have a limit on 52,224-word texts), each part has to keep these, or it is no longer
the same proof:

- its own `BASE/` line at the address where that part starts;
- the declarations of every name it uses from another part, at the same addresses (an `=` definition or a
  DISP), so that no word changes;
- parts that together cover every word of the segment, with no gap and no overlap;
- the part edges at statement boundaries, never inside a routine;
- the words of each part compared with the disk on their own, and the counts added up.

## Commands

```
ND100_WORK=~/<work> NPL_TIMEOUT=3000 tools/oracle/npl-oracle.sh 041-S3IMED.npl <out>/npl
printf '026000/\n' > S3IMED.mac; cat <out>/npl/S3IMED.MAC >> S3IMED.mac
ORACLE_MAC=2 ND100_WORK=~/<work> NPL_TIMEOUT=3000 tools/oracle/npl-oracle.sh S3IMED.mac <out>/mac-S3IMED
```

The group reader was a short C program on `libndbrf` (brf_reader_init / brf_next printing control, load
address and words). The image and the compare were a short Python step. Both lived in the work folder and
are gone.

## 025-S3IRPIT again, after the K:=0 fix (2026-12-25, second run)

Tool changes first, each measured on the real tools, each with tests that failed before the change:

- **K:=0.** Probes FK01..FK28 (tests/npl/probes) on the real NPL-1896D: the bare number 0 into K, Z, Q, O, C or M is
  `ILL. OPERATION -R-` and writes no word; `R:="0"`, `R:=-0` and a SYMBOL of value 0 are BSET ZRO. Our npl now does
  the same (28 of 28 probes equal; 10 differed before). npl-rev writes BSET ZRO SSR as `R:="0"`, a real NPL statement,
  so no `*` line is needed (docs/real-compiler-faults.md).
- **UNDEF LOGPH and RET.** Probes GU01..GU08: GO and GO FAR to a name the SUBR does not know are no error in the real
  NPL. The listing gets `%****UNDEF: NAME` and the MAC text gets `)KILL NAME`. The `*LOGPH=10376` line still gives
  the word its value. Our npl already did the same on all eight probes, and the listing of this run has the same two
  lines. The text is not at fault.
- **MAC origin.** Probes MO01..MO17 (tests/mac/origin) on the real MAC: `N/` with an absolute value is SFL N, and
  from there the object counts places as the addresses themselves. Our mac now writes the same (17 of 17; 15
  differed before).
- **Quiet wait.** npl-oracle.sh has `MAC_QUIET` (seconds of silence before `)9TSS`, default 3). This run used 120.

The text: pass B with the committed walk-summary.json and the new tools. It differs from the committed text in six
lines only, `K:=0` becoming `K:="0"` (lines 1132, 3583, 4367, 4410, 4922, 6015). With our tools: 52,224 of 52,224
words equal, 0 npl errors, line check 0 mismatches.

| step | result |
|---|---|
| real NPL (138 s) | **0 ERRORS DETECTED**; listing `%****UNDEF: LOGPH`, `%****UNDEF: RET` |
| real NPL's MAC text against ours | one difference: the real one has an empty line between `)KILL ... L4` and `)KILL RET` (text line 15940); no word depends on it |
| real MAC (179 s, ended on its own) | **000004 DIAGNOSTICS**: RANGE EXCEEDED at 037352, 041245 and 075162; TABLE FULL / LOCAL at 146504 |
| real MAC's words against the carved .bin | **39,232 of 52,224 equal**; no word written from 146504 on (the 12,988 words at 146504-177777 are missing), and 037352, 041245, 042530, 075162 differ |

The image was built from the real BRF (BEG, SFL 032000, 39,212 LF, 24 LR, 585 AFR). The same loader on our own mac's
BRF of the same text gives 52,224 of 52,224, so the loader is not what differs.

Open (BUGS.md B45): what the real MAC refuses at 037352, 041245 and 075162 (075162 is `MIN I 165,X` in our listing),
and its local symbol table filling at 146504. This was not looked at yet, and our mac gives no diagnostic on any of
these lines. The empty line before an UNDEF name's `)KILL` line in the middle of a list is not in our npl (BUGS.md B45).

## B45: the real MAC's two limits, and 025-S3IRPIT a third time (2026-12-25)

### RANGE EXCEEDED

Each line was put alone between `26000/ SAA 1` and `SAA 2`, so it stands at 026001. Real MAC, `ORACLE_MAC=2`, one
boot per probe set; the BRF of each kept in tests/mac/range.

| probe | line | real MAC | word |
|---|---|---|---|
| RA01, RA02, RA03 | `LDX I 30,X`, `LDX ,X I 30`, `LDX I ,X 30` | RANGE EXCEEDED | 031027 |
| RA04, RA05, RA16 | `LDX 30,X`, `LDA ,X 30`, `LDA 5,X` | taken | 056030, 046030, 046005 |
| RA07 | `LDA I 30` | RANGE EXCEEDED | 017027 |
| RA09, RA10 | `LDA ,X 177`, `LDA ,X 200` | taken; RANGE EXCEEDED | 046177; 046600 |
| RA11, RA12 | `LDA ,X -200`, `LDA ,X -201` | taken; RANGE EXCEEDED | 046200; 045577 |
| RA14, RA15 | `MIN I 165,X`, `LDD I 32,X` (the 025 lines) | RANGE EXCEEDED | 015164, 001031 |
| RB05, RB06 | `LDA ,B 200`, `LDA ,B -201` | RANGE EXCEEDED | 045200, 044177 |
| RB07, RB08 | `LDA I 26200`, `LDA I 26201` | taken (D 177); RANGE EXCEEDED | 045177; 045600 |
| RB11..RB14 | `LDA 26200`, `26201`, `25601`, `25600` | taken, refused, taken, refused | 044177, 044600, 044200, 043577 |
| RB15, RB16 | `LDX I *+30,X`, `LDX I *-5,X` | taken | 057030, 057373 |
| RB21, RB22 | `LDA I ,X 26200`, `LDA I ,X 26201` | taken; RANGE EXCEEDED | 047177; 047600 |
| RC01, RC05 | `LDA L` and `JAZ L`, L 200 places on (forward) | taken | the AFR adds the full value |
| RC03, RC04 | `JAZ 26201`, `JAZ 26200` | RANGE EXCEEDED; taken | 131600; 131177 |
| RC06 | `LDA L`, L 311 places back | RANGE EXCEEDED | 043467 |

The rule: D must be -200..177. With no mode, with `I` and with `I ,X` a number is an address and D is the address
minus the place of the instruction; with `,X` alone or `,B` the number is D. The word written anyway is opcode, modes
and D added as a 16 bit number, plus 0400 when bit 7 of D is 1. The three 025 lines were `*` lines our reverser wrote
as `I n,X`; the same words are `I *+n,X`.

### TABLE FULL / LOCAL

Probes of N lines `Dk=*` and `0` each (TF, TG: N up to 6000; the BRF of TJ and TL in tests/mac/range):

| probe | text | real MAC |
|---|---|---|
| TF01..TF12, TG01..TG03 | 500 to 3500 names | 000000 DIAGNOSTICS |
| TG04..TG06 | 4000, 5000, 6000 names | TABLE FULL / LOCAL at 035000, the 3585th; no word from there on |
| TJ01, TJ02 | 3584, 3585 names | taken; TABLE FULL at 035000 |
| TJ03, TJ04 | 3584 names, `)KILL D1`, then 1 or 2 new names | taken; TABLE FULL at the second |
| TJ05, TJ06 | `LDA F` first, 3583 or 3584 names, then `F=*` | taken; TABLE FULL at `F=*` (a forward use takes no place) |
| TK01, TK02 | `)KILL` of an undefined used name, of a name never seen, then 3584 names | taken |
| TK04, TK08 | a literal `(5` first, then 3584 or 3583 names | no TABLE FULL (a literal takes no place); `( ERROR` at )FILL, the literal 3584 places back |
| TK07 | `LDA (F` first, 3584 names, `F=*` | TABLE FULL at `F=*` |
| TL01..TL04 | one or two `)MCDEF` first, then names | each macro takes one place |
| TL05 | `)MCDEF MA`, `)KILL MA`, 3584 names | taken |

At 146504 in 025, our mac now counts 3582 names and the two macros DATA and FENTR, and gives TABLE FULL on the same
line as the real MAC (`D4461=*`). The 3582 are names declared outside every SUBR: the NPL kills a SUBR's own names
at its RBUS, and no others.

### What the text does now (tools/npl/disk-reverse.py)

- `decode`: an `I ,X` word is written `I *+n,X` (the RB15 form).
- `kill_after_last_use`: when our mac prints TABLE FULL on a whole text, every name declared outside every SUBR gets
  a `*)KILL` line after the first RBUS at or after its last use, eight names to a line. The real NPL passes such a
  line on (tests/npl/probes NK01, NK02), and the words do not change: a SUBR's literals went out at its )FILL first.
  `whole_line_addresses` compiles a text that fills the table with these lines and gives the line numbers back.

025-S3IRPIT made again (pass B, committed walk-summary.json): the text differs from HEAD's in the three `I *+n,X`
lines, 288 `*)KILL` lines (1,992 names) and the renumbered reason codes. With our tools: 52,224 of 52,224 words, 0 npl
errors, 0 mac diagnostics (also with -B), 142 of 142 routines proved, line check 0.

| step | result |
|---|---|
| real NPL-1896D (119 s) | 0 ERRORS DETECTED |
| real NPL's MAC text against ours | one line: the empty line before `)KILL RET` (B45, still open) |
| real MAC (171 s) | **000000 DIAGNOSTICS** |
| real MAC's BRF against our mac -B on the same MAC text | byte-equal |
| words of the real BRF against the carved .bin | **52,224 of 52,224** |

### Other L07 texts through the real NPL-1896D and the real MAC

One NPL boot and one MAC boot for all 18 texts (`npl-oracle.sh --batch`). Each source is named after the part
behind the number, because SINTRAN refuses a file name that starts with a digit (`NOT OPEN FOR SEQUENTIAL READ`
for 025-S3IRPIT:NPL). 004 and 006 are the texts made again today; the others are as committed.

| segment | real NPL | real MAC | words equal to the disk |
|---|---|---|---|
| 025-S3IRPIT (made again) | 0 errors | 000000 DIAGNOSTICS | 52,224 of 52,224 |
| 004-S3RTL (made again) | 0 errors | 000000 DIAGNOSTICS | 30,720 of 30,720 |
| 006-S3FS (made again) | 0 errors | 000000 DIAGNOSTICS | 54,272 of 54,272 |
| 005-S3ERRS | 0 errors | 000000 DIAGNOSTICS | 1,024 of 1,024 |
| 007-S3DMAC | 0 errors | 000000 DIAGNOSTICS | 28,672 of 28,672 |
| 011-S3ERRL | 0 errors | 000000 DIAGNOSTICS | 8,192 of 8,192 |
| 014-S3ERRP | 0 errors | 000000 DIAGNOSTICS | 16,384 of 16,384 |
| 031-S3SSPD | 0 errors | 000000 DIAGNOSTICS | 1,024 of 1,024 |
| 036-S3TAD | 0 errors | 000000 DIAGNOSTICS | 10,240 of 10,240 |
| 040-S3FUDRT | 0 errors | 000000 DIAGNOSTICS | 4,096 of 4,096 |
| 041-S3IMED | 0 errors | 000000 DIAGNOSTICS | 1,024 of 1,024 |
| 043-S3PATCH | 0 errors | 000000 DIAGNOSTICS | 2,048 of 2,048 |
| 045-S3ISYS | 0 errors | 000000 DIAGNOSTICS | 3,072 of 3,072 |
| 050-S3I5PIT | 0 errors | 000000 DIAGNOSTICS | 5,120 of 5,120 |
| 060-S3SECOM | 0 errors | 000000 DIAGNOSTICS | 2,048 of 2,048 |
| 072-S3SDMWD | 0 errors | 000000 DIAGNOSTICS | 4,096 of 4,096 |
| 073-S3IDMWD | 0 errors | 000000 DIAGNOSTICS | 4,096 of 4,096 |
| 100-S3SDNAM | 0 errors | 000000 DIAGNOSTICS | 6,144 of 6,144 |
| 126-S3SMTSE | 0 errors | 000000 DIAGNOSTICS | 4,096 of 4,096 |

### The committed texts and the new src/mac

Our own check of every committed text (our npl, then our mac at the text's first address), run with the new src/mac:
82 of 134 print a diagnostic. In most of them it is TABLE FULL. In those with `I n,X` lines, -B also gives
RANGE EXCEEDED. Made again and copied in, each passing all five checks (all words equal, 0 npl errors, 0 mac
diagnostics with -o and -B, every routine proved, line check 0): L07 004, 006, 016, 017, 025, 026, 030, 065, 066, 070,
071, 076.

**077-S3XROU does not fit:** made again, it still gives TABLE FULL at MAC line 41478 (4282 words missing). The KILL
rule frees outside declarations only, so the names that fill this table are of another kind; not looked at yet (B45).

**Not made again yet (they fail our check with the new src/mac):** L07 003, 010, 013, 020, 022, 037, 044, 053, 102,
104, 106, 110, 112, 116, 117, 120, 122, 124, rtloader, resident; K05 003, 004, 006, 010, 013, 016, 017, 020, 022, 025,
030, 037, 044, 065, resident, rtloader; M06 003, 004, 006, 010, 013, 016, 017, 020, 022, 025, 030, 037, 044, 053,
065, 070, 071, 075, 102, 104, 106, 110, 112, 114, 116, 120, 122, 124, resident, rtloader.

## B45 fourth run: data-only texts and the residents (2026-12-25)

**The committed L07 102-S3SXMFI text through the real tools.** Real NPL-1896D: 0 ERRORS DETECTED. Real MAC (source
`S3SXMFI`, location line `000000/`): `TABLE FULL / LOCAL` at 063456, 000001 DIAGNOSTICS; its BRF is byte-equal to our
mac -B on the same MAC text. The text has no SUBR: 6,528 declarations, and the 3,585th (`FRUSE`) fills the table.

**Probes on the real NPL and the real MAC** (tests/npl/probes; tests/mac/range with the real BRF):

| probe | text | real NPL | real MAC |
|---|---|---|---|
| NK03 | `*)KILL` lines between declarations, with a pointer, an equate and later uses | 0 errors, MAC text equal to ours | 0 diagnostics, BRF equal to ours |
| NK04 | `*)KILL` at top level after an RBUS, a name used after its declaration | 0 errors, equal | 0 diagnostics, equal |
| NK05 | the SUBR entry names killed after the RBUS that follows their last use | 0 errors, equal | 0 diagnostics, equal |
| PK01 | `,DA=*` (the NPL's form of `INTEGER DA`), `)KILL DA`, `RAND SX DA`, `BSKP ONE 70 DA` | - | DA keeps its permanent value |
| PK02, PK05 | the same for SA, and `)KILL SA EXIT` | - | both keep their values |
| PK03 | `)KILL DA` with no local DA, then `BSKP ONE 70 DA` | - | 175275 (our old mac: 175270) |

**Changes.**

- disk-reverse.py `fit_name_table`: first the RBUS kills; when our mac still prints TABLE FULL, the second stage
  (`kill_after_last_use(top=True)`) kills every outside name whose last line is outside every SUBR, eight to a line,
  after the line where the eighth of them had its last use; a name last used inside a SUBR still goes after its
  RBUS. The 077 case needed the "outside every SUBR" part: 3,700 data lines between two SUBRs fill the table before
  the next RBUS. Tests in test_disk_reverse.py, seen failing first.
- src/mac `cmd_kill`: a `)KILL` of a permanent symbol leaves it in the table (PK01..PK05).

**Made again** (pass B, committed walk-summary.json, fresh kb files, fresh Release build), each with all words
equal, 0 npl errors, 0 mac diagnostics with -o and -B, every routine proved, line check 0, and copied in:

| text | words | names killed | differs from HEAD beyond the *)KILL lines |
|---|---|---|---|
| L07 010, 020, 037, 044, 053, 104, 106, 110 | all | 3,800 to 6,900 each | no |
| L07 022 | 51,200 | 5,289 | no (ESCER and `D7575=D7574` kept) |
| L07 resident | 64,512 | 7,865 | only the 29 `I *+n,X` lines |
| K05 037, 044 | all | 6,168; 3,816 | no |
| K05 resident | 64,512 | 7,411 | only the 31 `I *+n,X` lines (`D6655:=4007` kept) |
| M06 010, 020, 037, 044, 053, 102, 104, 106, 110, 112, 114, 116, 120 | all | | no |

(The reason codes `% Rn` are numbered again; they are not counted above.)

**L07 102 and K05 037 made again, through the real tools.** Both: real NPL 0 errors, its MAC text equal to ours; real
MAC 000000 DIAGNOSTICS, its BRF byte-equal to our mac -B; our words equal to the disk (102: 55,296 of 55,296; 037:
65,536 of 65,536).

**Still open:** L07 112, 116, 117, 120, 122; K05 010, 020, 022; M06 resident are not made again yet. L07 102 and 077
were made with an earlier state of the tools (before the mac fix); they passed all checks there and are made again
with the final tools before copying. The 42 texts copied in earlier and the untouched folders were not checked again.

## B45 fifth run: the last texts and a recheck of all (2026-12-25)

Fresh Release build of the tree, fresh kb-L07/K05/M06.json. Each text made with pass B: the committed
walk-summary.json, `--join-forward`, the folder's .symbols.txt (else the carve's segments-ref list), `--sources` for
the L07 segments and the L07 resident. Checks on each: all words equal, 0 npl errors, 0 mac diagnostics with -o and
with -B (on the proof's MAC text), every routine proved, line check 0 mismatches and 0 words in no line.

**The 11 not done before** - all pass; against HEAD only `I *+n,X` lines, `*)KILL` lines and reason-code numbers
differ; .npl and .json copied in:

| text | words equal | routines proved | names killed |
|---|---|---|---|
| L07 077-S3XROU | 40,960 | 37 of 37 | 4,805 |
| L07 102-S3SXMFI | 55,296 | 0 of 0 | 6,368 |
| L07 112-S3SU120 | 32,768 | 0 of 0 | 4,096 |
| L07 116-S3SERWD | 57,344 | 0 of 0 | 6,536 |
| L07 117-S3IERWD | 57,344 | 0 of 0 | 6,536 |
| L07 120-S3SPRMA | 53,248 | 1 of 1 | 5,544 |
| L07 122-S3SEVMS | 53,248 | 0 of 0 | 5,552 |
| K05 010-S3RTFIL | 65,536 | 0 of 0 | 6,168 |
| K05 020-S3SDT5 | 64,512 | 0 of 0 | 6,256 |
| K05 022-S3RFAC | 45,056 | 0 of 0 | 4,632 |
| M06 resident | 64,512 | 356 of 356 | 8,017 (26 `I *+n,X` lines) |

**Recheck of the other 123 folders** (every L07, K05 and M06 segment text, the residents, the RT-loaders): all pass
the five checks. 68 are byte-equal to the working tree (12 of them only once the CRLF line ends of the working-tree
copy are read as LF: L07 004, 006, 016, 017, 025, 026, 030, 065, 066, 070, 071, 076; git stores them with LF). The 55
others are folders not touched today (HEAD equal to the tree): .npl equal, .json differs only by the new count line
`"names killed after their last use (*)KILL, the real MAC table of 3584 names)": 0`; those .json were copied in.
Nothing else differs.

## B45: the empty line in the KILL list (2026-12-25)

The one line where the real NPL-1896D's MAC text of L07 025-S3IRPIT differed from ours: an empty line between
`)KILL D12 D17 D21 CARRA D22 D31 L1 L4` and `)KILL RET` (SUBR CRARR, `GO FAR RET` to a name it does not know).

Probes tests/npl/probes UK01..UK12 on the real NPL (one boot, 0 errors each): a SUBR with N local labels that come
before an undefined name in the hash order of `)KILL`.

| probe | names before the undefined one | real NPL |
|---|---|---|
| UK01 | 7 | `)KILL L0..L6`, `)KILL RET` |
| UK02, UK08 (`GO RET`) | 8 | `)KILL L0..L7`, empty line, `)KILL RET` |
| UK03 | 9 | `)KILL J0 L0..L6`, `)KILL L7`, `)KILL RET` |
| UK10 | 15 | 8, then 7, then `)KILL RET` |
| UK04 | 16 | 8, 8, empty line, `)KILL RET` |
| UK05 / UK09 | 8 / 7, then two undefined | empty line only after the full line; `)KILL RET`, `)KILL REU` |
| UK06 | 8, undefined, then a defined name | empty line, `)KILL RET EG` |
| UK07, UK11 | undefined first | empty line first (as GU01) |
| UK12 | CRARR of 025, 8 names | empty line, `)KILL RET` |

The rule: a line is written when a ninth name comes; an undefined name then ends the line it finds, even an empty
one. Our npl wrote the full line and went straight on. 6 of the 12 probes failed (UK02 UK04 UK05 UK06 UK08 UK12)
before the change in src/npl/compiler/stmt.inc (flush_kill, one helper kill_line_end); all 12 pass after it.

Checks with a fresh Release build. Each text compiled with the old and the new npl, assembled with our mac at its
base (with -o and with -B): 0 npl errors, `000000 DIAGNOSTICS` both ways, every word equal to the carved .bin, and
the image and BRF of the new MAC text byte-equal to the old one:

| version | texts | MAC text against the old npl |
|---|---|---|
| L07 | 003-S3CP, 024-S3SSGT, 050-S3I5PIT, 102-S3SXMFI, 025-S3IRPIT | equal; 025: one empty line more |
| K05 | 004-S3RTL, 025-S3IRPIT, 046-S3S5PIT | equal; 025: one empty line more |
| M06 | 013-S3SCP, 040-S3FUDRT, 126-S3SMTSE | equal |

The routine proof and the line check of disk-reverse.py were not run again: the .npl texts are not changed, and the
words, the image and the BRF are equal to the ones those checks passed on.

The real NPL-1896D on L07 025-S3IRPIT again (the text under the name S3IRPIT; a name starting with a digit gives
`NOT OPEN FOR SEQUENTIAL READ`): 0 ERRORS DETECTED, `%****UNDEF: LOGPH` and `%****UNDEF: RET`, and its MAC text
(59,255 lines) is now byte-equal to ours.
