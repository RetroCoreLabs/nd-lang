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
