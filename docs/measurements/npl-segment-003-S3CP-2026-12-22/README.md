# 003-S3CP as one NPL text (L07), 2026-12-22

Goal: the L07 command processor segment 003-S3CP (030000-177777, 53,248 words) as ONE NPL text in address order,
made the way 006-S3FS was made (`docs/measurements/npl-segment-006-S3FS-2026-12-21/README.md`, method of rounds
19-31), to the same bar. **It does not meet the bar.** The text compiles back to every word of the segment, but it
holds no routine: every word is a declaration. The reasons are measured below.

Files: `003-S3CP.npl` (the text), `003-S3CP.json` (pieces, counts, proof, line check), `walk-summary.json` (our walk,
segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach; empty, see below).

## Command

Browser file made fresh (`sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`). Carve:
`<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500` (read only). Three steps; there is no older JSON to
take entries from, so pass A (no walk) gives the walk its entries:

    # pass A
    python3 -I tools/npl/disk-reverse.py --npl <build>/npl --mac <build>/src/mac/mac --npl-rev <build>/npl-rev \
      --kb kb-L07.json --carve <carve> --segment 003-S3CP \
      --symbols <carve>/re/segments-ref/003-S3CP/003-S3CP.symbols.txt --join-forward --sources <NDInsight>/SINTRAN \
      --work <work-a> --out-dir <a>
    # the walk
    python3 -I tools/npl/segment-walk.py --mac <build>/src/mac/mac --kb kb-L07.json --carve <carve> \
      --segment 003-S3CP --symbols <same> --entries <a>/003-S3CP.json \
      --physical docs/measurements/npl-segment-006-S3FS-2026-12-21/physical-L07.txt -o walk-summary.json
    # pass B: as pass A plus --walk walk-summary.json --walk-code code, out to this folder
    # not reached: the walk command plus --not-reached 003-S3CP.npl --npl <build>/npl --not-reached-out walk-not-reached.txt

Step 0: the same tools, with 006-S3FS's round-31 command, give 006-S3FS.npl, 006-S3FS.json, walk-not-reached.txt
and the walk JSON byte-equal to the committed files (before and after the tool change below).

## The counts

| | 003-S3CP |
|---|---|
| words equal (our npl + our mac at 030000) | **53,248 of 53,248** |
| npl errors / mac diagnostics | 0 / 0 |
| line check (each line's words) | 5,191 lines, 0 segment words in no line, **0 mismatches** |
| pieces | 1,334, all data (1,031 named from the symbol list) |
| routines / proved / all NPL | **0 / 0 / 0** |
| `*` lines | 0 (there is no routine to hold one) |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| walk: code / data / not reached | 356 / 56 / 52,818 (code if calls return: 18) |
| walk: symbol-list starts accepted / refused | 39 / 1,832 of 1,871 |
| number words not reached | 0 (the text writes every word as a declaration value, not as a number line) |

## Why there are no routines (measured)

1. **The routine seeds come from the kernel browser, and it has none for S3CP.** `whole_segment` takes routines from
   the browser file's routines of the segment, and `code_candidate` tries a data piece as a routine only when its first
   instruction is one a browser routine of the segment starts with (`start_ops`). The L07 browser file has routines
   for 025-S3IRPIT 303, 006-S3FS 240, 026-S3IMPIT 231, the resident 200, 066 24, 050 17, and **none for 003-S3CP**: it is
   seeded from GOTAB, MCTAB and the other MON-call tables (its own notes), which do not reach the command processor.
2. **The walk accepts few symbol-list starts.** A symbol-list address is a GUESS as an entry and is kept only when its
   walk has no stop and no open path. 1,832 of 1,871 are refused:

   | refusal | starts |
   |---|---|
   | meets a word 000000 (most at 026000-027777, see 4; also 060230, 144163) | 871 |
   | JPL target computed at run time (,X or ,B) | 650 |
   | the called code's returns are not known | 231 |
   | JMP target computed at run time | 52 |
   | P set from a register (COPY SX DP, RORA ST DP, RADD SA DP ...) | 23 |
   | other (called code does not return 3, reaches its own data 1, EXR of a register 1) | 5 |

   The open JPLs are almost all `JPL I -37,B` (606) and `JPL I -35,B` (43); the segment holds 203 and 262 of them.
3. **B-37 and B-35 (ENTER and OUTTE).** B is loaded with the constant 144200 from a pool word in 21 places (for
   example 050350 `LDA` pool 050437 = 144200, `COPY SA DB`; the carving note ITEM1-MAIN-COMMAND-LOOP.md reads the
   same). So B-37 = 144141 and B-35 = 144143, the L07 names ENTER, LEAVE=144142 and OUTTE (SYMBOL-1-LIST; carving
   tree re/mon-analysis/0B-ExitFromProgram/README.md). But:
   - in the carved S3CP image both cells hold 000000 (every word of 144100-144237 is 000000);
   - no word of S3CP or S3IMED holds 144141 or 144143 as an address, and neither stores `-37,B`;
   - B is also set from registers in more than 100 places (COPY SX DB 9, RADD CM1 SX DB 22, REXO ... DB 11, RORA ... DB
     and more), and 077725 `STF -35,B` and 062015 `STX I -35,B` write through such a B.

   So the targets are values written at run time by code outside these words; the carving notes give 027346 (3ENTE)
   and 027430 (3LEAV) as **[inferred]**. No rule can be proved from the words; the calls stay open with this reason.
   Because the text has no routine, no line writes ENTER or OUTTE yet; they are to be the pointer names when routines
   come.
4. **026000-027777.** S3CP calls there often (CREAD 027222, TCO 026777, CRLF 026750, 027015, LEAV2 027417 ...). The
   resident common-code image is 000000 from 024130 to 027777, so the walk meets the word 000000 there. segment-facts.json
   puts S3ED (042, page table 11, 026000-027777) there; S3ED is not carved. 041-S3IMED ("Image of edit routines",
   page table 1, 026000) is what the carving notes use, but that S3ED's words equal S3IMED's is **not proved**
   (carving session, 2026-12-22). Not modelled.

## Tool change

- **disk-reverse.py `made_name`** (new; used by `whole_segment`'s `made`): made-up declaration names were `D%04o`.
  003-S3CP needs more than 7777B of them, and D10000 is D1000 to our npl (a name is compared on its first five
  characters), so pass A gave **140 ERROR, DOUBLE DEF** and 1,150 words not equal. Now D0001..D7777, then E0000..,
  F0000.. (letters D-K, never L or R, which start the made-up labels and routine names). Names up to 7777B are as
  before, so 006-S3FS is byte-equal. Test in test_disk_reverse.py (`made_name: five characters at most, all
  different`), seen failing first.

**Tried and taken out again: a symbol-list piece whose first word the walk reaches as code is tried as a routine**
(`walk_entry_candidate`; test seen failing first). On 003-S3CP it gave 19 routines, 19 proved, 6 all NPL, 77 `*`
lines, 0 errors, 53,248 words equal (19 number words not reached in 2 runs). On 006-S3FS it gave 396 routines (62
more), all proved and all words equal, **but our mac gave 8 diagnostics: ALREADY DEFINED GNAMT, GBUFS, MSTMP, GNNAM,
CLCOM, ECLCO, WRMSG, INPER** (whole.mac). Turning the rule on only where the browser has no routine would hide that
defect, so the rule and its test are out (the tools hold only `made_name`). **Open defect:** why those 8 names are
defined twice once the extra pieces are routines. It was not found in this round: a name defined by two routines,
or a symbol name meeting a name the text makes up, are the two GUESSES, NOT VALIDATED. Find it, fix it with a test,
then put the rule back everywhere.

## What depends on writes_w4 and is_spop

Nothing any more: both rules, the other frame-word rules and the switches --window and --enter-leave-outte were taken out of segment-walk.py in round 7 below.

## Source links (the real NPL sources)

None proved. The 142 real NPL sources (`<NDInsight>/SINTRAN/NPL-SOURCE/NPL` L, `NPL-SOURCE-2/NPL-CLEAN` J) were
compiled the kernel-match way (`tools/npl/kernel-match.py`, the command of
`docs/measurements/npl-kernel-match-sample-2026-12-19.md`, with a browser file whose routines were the 1,871
003-S3CP symbol-list addresses). 1,860 have no label with their name in any source. 11 do, and every one differs at
word 0 (M8OUT, B8OUT, M8OTE, PPAGE, P2PAG, MRSEG, STSLI in J units; ERR, MSTOR, SAVE in U units; IOXRS in J22/J23).
The symbol file mixes every overlay of these addresses, so these names belong to other segments. The earlier L07
kernel match (`docs/measurements/npl-kernel-match-2026-12-19/match-L07.json`) links no 003-S3CP routine either.

## Checks at the end (fresh Release build in a folder of its own, deleted afterwards)

| check | result |
|---|---|
| 003-S3CP: words equal / errors / proved / line check | 53,248 of 53,248 / 0 / 0 of 0 routines / 0 mismatches |
| 006-S3FS (round-31 command) | .npl, .json, walk-not-reached.txt and walk JSON byte-equal to the committed files |
| test_disk_reverse.py / test_segment_walk.py | 0 failed / 0 failed |
| probe-set reverse (npl_rev_unit_tests) | 245 all NPL, 181 with `*`, 437 refused of 863; 650 checks, 0 failed |
| corpus U41-U45 / J, statements equal | 757 of 3196 / 545 of 3179 (fresh corpus from npl_rev_units_tests, `decompile-corpus.py CORPUS MAC OUT --hold U41,U42,U43,U44,U45 --units-mac --symbols --work --npl --npl-rev`) |
| ctest -R 'npl\|mac' | 14 of 14 |

## Round 2 (same day): the walk-start rule back, the 8 ALREADY DEFINED fixed

**Cause** (read in the 006-S3FS text the rule produced; a fault of the decompiler, not of our mac or npl): each of
GNAMT, GBUFS, MSTMP, GNNAM, CLCOM, ECLCO, WRMSG, INPER starts a piece that is a routine only by the walk rule and that
`--join-forward` joined behind an earlier piece, so the name is a word inside that SUBR. The inner SUBR names were
read from the raw line's label, which is empty for a rule-made routine, while the text labels the word from the symbol
list (`segment_label`). So the name was written as a plain label, not a SUBR name; `merge_outside` did not count it
as defined and kept an earlier routine's outside line `*NAME=value`; MAC refuses the later `NAME=*` (measured before,
merge_outside "ALREADY DEFINED MOFTY"). Details per name: 006-S3FS README section 32.

**Fix:** disk-reverse.py `inner_entry_names` reads the label as the text writes it. The rule is back as
`walk_entry_candidate` (no gate, every segment). Tests in test_disk_reverse.py for both, each seen failing first.
The commands are this README's three steps; pass A and the walk are unchanged (walk-summary.json byte-equal), pass B
and the not-reached list are made again.

| | round 1 | round 2 |
|---|---|---|
| words equal / npl errors / mac diagnostics | 53,248 / 0 / 0 | 53,248 / 0 / 0 |
| routines / proved / all NPL | 0 / 0 / 0 | **19 / 19 / 6** |
| `*` lines | 0 | 77 |
| line check | 5,191 lines, 0 mismatches | 5,488 lines, **0 mismatches** |
| pieces / joins | 1,334 / 0 | 1,317 / 5 (22 pieces) |
| number words not reached | 0 | 19 in 2 runs: 061030-061037 (8, after EXIT), 121073-121105 (11, after a direct JMP) |

The reasons of "Why there are no routines" still hold for the rest of the segment: the 19 routines come from the 39
symbol-list starts the walk accepts; ENTER/OUTTE and 026000-027777 stay open as written there.

**Checks at the end** (fresh Release build in a folder of its own, deleted afterwards):

| check | result |
|---|---|
| 006-S3FS: words equal / errors / proved / line check | 54,272 / 0 / 396 of 396 / 0 mismatches |
| 003-S3CP: words equal / errors / proved / line check | 53,248 / 0 / 19 of 19 / 0 mismatches |
| walk JSON of both segments | byte-equal to the committed files |
| test_disk_reverse.py / test_segment_walk.py | 0 failed / 0 failed |
| probe-set reverse (npl_rev_unit_tests) | 245 all NPL, 181 with `*`, 437 refused of 863; 650 checks, 0 failed |
| corpus U41-U45 / J, statements equal | 757 of 3196 / 545 of 3179 (round-27 arguments, fresh corpus) |
| ctest -R 'npl\|mac' | 14 of 14 |

Files changed: tools/npl/disk-reverse.py, tools/npl/test_disk_reverse.py; in this folder 003-S3CP.npl, 003-S3CP.json,
walk-not-reached.txt and this section; in the 006-S3FS folder 006-S3FS.npl, 006-S3FS.json, walk-not-reached.txt and
its section 32.

## Round 3 (same day): ENTER/LEAVE/OUTTE as a walk rule, off by default

**1. Which carved segments hold 144141-144143** (every L07 `.meta.json` of the carve, read only):

| | segments | words at 144141 / 144142 / 144143 |
|---|---|---|
| start at 144000 | 005-S3ERRS (page table 7 in segment-facts), 045-S3ISYS, 054-S3SSYS (both page table 1) | 027346 / 027430 / 036561 in all three |
| cover it from a lower start, words not 0 | 006-S3FS, 012-S3SFS | 060066 / 054050 / 146037 |
| | 007-S3DMAC | 134032 / 170401 / 171000 |
| | 017-S3SMPIT, 026-S3IMPIT | 000426 / 000427 / 051114 |
| | 022-S3RFAC | 135127 / 135124 / 044315 |
| | 030-S3SM5, 062-S3SSM5 | 012355 / 044640 / 060773 |
| | 074-S3SXMK, 076-S3XMK | 006023 / 045067 / 131007 |
| | 120-S3SPRMA, 121-S3IPRMA | 135165 / 000012 / 124013 |
| cover it, all three 000000 | 003-S3CP, 010, 013, 016, 020, 021, 025, 037, 065, 066, 075, 102, 103, 104, 105, 106, 107, 116, 117, 122, 123, 124, 125 | 000000 |
| no load address (`load_address.oct` null, none in segment-facts either) | 130-CFT, 131, 132-CCT, 133, 134-SNA3270, 135-XFTRAD, 136-FSASG, 137-COSPOOL, 140, 141 | not placeable |

**2. Stores to 144141-144143.** Every word of every carved segment, the resident common code and the rtloader image
was decoded (whether it is code or data is not known for most words, so these are words that DECODE as stores):

- **Direct stores (fixed address): 0.** No `ST* I d` (P-relative indirect, read through the alternative page table)
  has a pointer cell holding 144141-144143 (STD/STF counted over their 2/3 words), and no P-relative store reaches
  them (only a word 000000 at 144141-144143 itself decodes as `STZ *+0`; those are zeros, not code, and are left out).
- **Indexed stores whose base is only known at run time:** 327 words of the form `ST* d,B` (STZ STA STT STX STD STF
  MIN) whose words would reach 144141-144143 if B = 144200. In S3CP itself one: **077725 `STF -35,B`** (would write
  144143-144145; 013-S3SCP has the same word). Others by segment: resident common code 37, 065/066-S3SIPIT/IIPIT 56
  each, 022-S3RFAC 35, 007-S3DMAC 31, 130-CFT 13, rtloader 11, 004-S3RTL 10, 114/115 8 each, 112/113 7 each, 141 7,
  006/012 4 each, 030/062/044/053/110/111/132 3 each, 134 2, the rest 1. That B = 144200 at any of them is **not
  known**. `ST* I d,B` (writes through the cell, not to it: S3CP 062015 `STX I -35,B`) and the ,X forms (mode ,X
  61,676, ,B,X 17,550, I,X 12,219, I,B,X 24,509 words; STATX 1,757, STDTX 713, STZTX 527, SBYT 3,528) cannot be
  placed from the words. The live write watch (live-entry-2026-12-22.md) saw no CPU write in one run.

**3. The rule** (segment-walk.py `b_call_rule`, switch `--enter-leave-outte SEG`, off by default): `JPL I -37,B`,
`-36,B`, `-35,B` are walked as calls to the words SEG holds at 144141 / 144142 / 144143 (with 045-S3ISYS: 027346,
027430, 036561). Reason: B = 144200 from pool words, and the three system segments at 144000 hold those words.
**It rests on two things NOT PROVED**: that B = 144200 at every such JPL, and that page table 7's page at 144000 is
that segment's page while S3CP runs (seen in one run only). With the switch on, the walk JSON says so under
`rule enter-leave-outte`; with it off the walk writes the same file as before. Test in test_segment_walk.py (six
checks: off stays open, the three words read, a 0 word refused, on = call, the walk goes on after it, only those
displacements), seen failing first (4 failed on the old segment-walk.py, 0 on the new).

**4. 003-S3CP with the rule off and on** (this README's three steps; on = the walk with `--enter-leave-outte 045-S3ISYS`).
The committed text is the one with the rule OFF (byte-equal to round 2's .npl, .json, walk JSON, not-reached list).

| | rule off (committed) | rule on (measured effect) |
|---|---|---|
| words equal / errors / line check | 53,248 / 0 / 0 mismatches | the same (the .npl is byte-equal to the off text) |
| routines / proved / all NPL / `*` lines | 19 / 19 / 6 / 77 | 19 / 19 / 6 / 77 |
| walk code / data / not reached | 356 / 56 / 52,818 | 356 / 56 / 52,818 |
| symbol-list starts accepted / refused | 39 / 1,832 | 39 / 1,832 |
| refused: meets a word 000000 | 871 (98 of them in 026000-027777) | **1,646 (800 at 027346, 75 more in 026000-027777)** |
| refused: JPL target computed at run time | 650 | **0** |
| refused: called code's returns not known | 231 | 111 |
| refused: JMP target computed at run time | 52 | 50 |
| refused: P from a register / does not return / other | 23 / 3 / 2 | 23 / 2 / 2 |
| number words not reached | 19 in 2 runs | 19 in 2 runs |

So the rule alone gains nothing: the calls to ENTER now reach 027346, and the walk's words there are 000000 (the
resident image is 0 at 024130-027777; S3IMED, which the live run saw at 026000-027777, is not modelled, point 4 of
"Why there are no routines"). The rule can only help once that page is modelled. For the owner to decide.

**Checks at the end** (fresh Release build in a folder of its own, deleted afterwards):

| check | result |
|---|---|
| 003-S3CP rule off: words equal / errors / proved / line check | 53,248 / 0 / 19 of 19 / 0 mismatches; .npl, .json, walk JSON, not-reached list byte-equal to round 2 |
| 006-S3FS rule off (round-32 walk command) | walk JSON and walk-not-reached.txt byte-equal to the committed files (disk-reverse.py not changed) |
| test_segment_walk.py / test_disk_reverse.py (through ctest) | passed / passed |
| probe-set reverse (npl_rev_unit_tests) | 245 all NPL, 181 with `*`, 437 refused of 863; 650 checks, 0 failed |
| corpus U41-U45 / J, statements equal | 757 of 3196 / 545 of 3179 (round-27 arguments, fresh corpus) |
| ctest -R 'npl\|mac' | 14 of 14 |

Files changed: tools/npl/segment-walk.py, tools/npl/test_segment_walk.py, this section.

## Round 4 (same day): 026000-027777 as a walk window, off by default

**1. The switch** (segment-walk.py `window_rule`, `--window LO-HI=SEG`, off by default, may be given more than once).
While walking, the words at LO-HI are read from the carved segment SEG, so calls and jumps there are walked in those
words. The window must lie outside the walked segment, and SEG's words must cover all of it (else the walk stops with
an error). The walk JSON's `class` covers only the segment's own words, so code found in the window is never a class of
003's words and never written into its text; S3CP's own words still decide everything written. With the switch on the
walk JSON says so under `rule window` (with the window's code words); with it off the walk writes the same file as
before. **It rests on two things NOT PROVED:** that 041-S3IMED's words are mapped at 026000-027777 whenever S3CP runs
(one run of our nd100x: page table 11, physical page 163, all 1,024 words equal to 041-S3IMED;
live-entry-2026-12-22.md, section 1), and that 042-S3ED, which segment-facts names for that place and which is not
carved, holds the same words (GUESS, NOT VALIDATED). Test in test_segment_walk.py (five checks: off meets the word 0,
LO-HI=SEG read, five bad forms refused, on = the call walked in the other words and returning, the segment's own words
read from the segment), seen failing first (3 failed on the old segment-walk.py, 0 on the new).

**2. 003-S3CP three ways** (this README's three steps; "window" = the walk with `--window 026000-027777=041-S3IMED`,
"both" = also `--enter-leave-outte 045-S3ISYS`):

| | both off (committed) | window | window + enter-leave-outte |
|---|---|---|---|
| words equal / errors / line check | 53,248 / 0 / 0 mismatches | the same (.npl and .json byte-equal to the off text) | the same (byte-equal) |
| routines / proved / all NPL / `*` lines | 19 / 19 / 6 / 77 | 19 / 19 / 6 / 77 | 19 / 19 / 6 / 77 |
| walk code / data / not reached (code if calls return) | 356 / 56 / 52,818 (18) | 356 / 56 / 52,818 (18) | 356 / 56 / 52,818 (18) |
| window words reached as code | - | 0 | 0 |
| symbol-list starts accepted / refused | 39 / 1,832 | 39 / 1,832 | 39 / 1,832 |
| refused: meets a word 000000 in 026000-027777 | 98 | **0** | 0 |
| refused: meets a word 000000 elsewhere | 773 | 773 | 837 (64 more; at 144163: 68 against 14) |
| refused: JPL target computed at run time | 650 | 655 | **0** |
| refused: the called code's returns are not known | 231 | **318** | **909** (362 of them at 035345 alone) |
| refused: JMP target computed at run time | 52 | 57 | 57 |
| refused: P from a register / does not return / own data / EXR | 23 / 3 / 1 / 1 | 24 / 3 / 1 / 1 | 24 / 3 / 1 / 1 |
| number words not reached | 19 in 2 runs | 19 in 2 runs (same list) | 19 in 2 runs (same list) |

So the window turns the 98 starts that met 000000 in 026000-027777 into starts with an open path inside the S3IMED
words, and no start more is accepted. With both switches the 650 open `JPL I -37,B` become calls to 027346, and the
walk cannot show that ENTER returns: `returns(027346)` gives L+0 and an open path (027346 starts `STF -153,B`,
`STX -150,B`, `LDA -116,B`, then works through X; the open path itself was not traced in this round). The same for
027430 (LEAVE), 027222 (CREAD), 026777 (TCO) and 026750 (CRLF): each has an open path. So neither switch gains a
routine yet; the next step is to read why ENTER's and CREAD's returns are open in the S3IMED words. For the owner to
decide whether either switch is kept.

**3. The 327 `ST* d,B` words that would reach 144141-144143 if B = 144200** (round 3, point 2), counted again per
carved image (every word of every `.bin` of the carve's segments and resident folders, decoded; whether a word is code
is not known except where the walk says): 327 in all, the same as round 3.

| image | words | image | words |
|---|---|---|---|
| 065-S3SIPIT | 56 | 044-S3IDPIT, 053-S3SDPIT, 030-S3SM5, 062-S3SSM5, 110-S3SU110, 111-S3IU110, 132-CCT | 3 each |
| 066-S3IIPIT | 56 | 134-SNA3270 | 2 |
| resident common code | 37 | **003-S3CP** | **1** |
| 022-S3RFAC | 35 | 013-S3SCP, 024-S3SSGT, 027-S3ISGT, 037-S3RTD, 122-S3SEVMS, 123-S3IEVMS | 1 each |
| 007-S3DMAC | 31 | 131-SEG131, 135-XFTRAD, 140-SEG140 | 1 each |
| 130-CFT | 13 | **041-S3IMED** | **0** |
| rtloader | 11 | | |
| 004-S3RTL | 10 | | |
| 114-S3SERWC, 115-S3IERWC | 8 each | | |
| 112-S3SU120, 113-S3IU120, 141-SEG141 | 7 each | | |
| 006-S3FS, 012-S3SFS | 4 each | | |

In the code that runs with B = 144200 (S3CP and S3IMED) there is one such word: **077725 030743 `STF -35,B`** (S3CP;
would write 144143-144145). The walk does not reach it as code in any of the three runs (class "not reached" with both
off, with the window, and with both on). So no word the walk reaches in S3CP or S3IMED stores to 144141-144143, and
nothing found here contradicts the evidence the ENTER/LEAVE/OUTTE switch rests on. That 077725 is never run with
B = 144200 is not shown either: the walk reaches only 356 of S3CP's words.

**Checks at the end** (fresh Release build in a folder of its own, deleted afterwards):

| check | result |
|---|---|
| 003-S3CP both off: words equal / errors / proved / line check | 53,248 / 0 / 19 of 19 / 0 mismatches; .npl, .json, walk JSON, not-reached list byte-equal to the committed files |
| 006-S3FS both off (round-32 walk command) | walk JSON and walk-not-reached.txt byte-equal to the committed files (disk-reverse.py not changed) |
| test_segment_walk.py / test_disk_reverse.py (through ctest) | passed / passed |
| probe-set reverse (npl_rev_unit_tests) | 245 all NPL, 181 with `*`, 437 refused of 863; 650 checks, 0 failed |
| corpus U41-U45 / J, statements equal | 757 of 3196 / 545 of 3179 (round-27 arguments, fresh corpus) |
| ctest -R 'npl\|mac' | 14 of 14 |

Files changed: tools/npl/segment-walk.py, tools/npl/test_segment_walk.py, this section.

## Round 5 (same day): where the open paths of ENTER, LEAVE, CREAD, TCO and CRLF come from

Read in the S3IMED words at 026000-027777 (`--window 026000-027777=041-S3IMED`, `--enter-leave-outte 045-S3ISYS`),
each path that `returns()` gives as 'open' traced to the word that makes it so. OUTTE (036561) is S3CP's own code.

| routine | its returns now | where the open path comes from | kind |
|---|---|---|---|
| ENTER 027346 | L+0, open | normal path: STF/STX save, `-116,B` + 13 checked against a limit (SUB, JAP), STD/STF into the stack at X, `STX -116,B`, EXIT at 027370: L+0. Stack full (JAP to 027452): `LDA`, `STA -116,B` (stack pointer back to its start), `LDA`, `SAT 3`, `JPL I *+6` (004735, resident: IOF, IRW 22, MST PID, ION, EXIT), `JPL I -35,B` (OUTTE), `JMP I *+5` (050273, OPCOR). OUTTE starts with `COPY SL DD`, `JPL I -37,B` (ENTER again), so returns(ENTER) meets ENTER inside itself: open | a loop ENTER -> OUTTE -> ENTER that the walk cannot close, on the error exit only |
| LEAVE 027430 (and 027371, 027404, 027417) | open | `-116,B` - 13, then `LDF` from the stack, `LDD ,X`, `COPY SA DX`, `COPY SD DL`, EXIT: P := the D that ENTER stored on its stack (the caller's caller's L, put in D by the caller's `COPY SL DD`). 027371 and 027404/027417 add `MIN 1,X` twice or once to that stored word first (return to L+2, L+1). Underflow (JAN) goes to the same 027452 error exit | a software frame stack at `-116,B` that the walk does not model |
| CREAD 027222 | L+0, open | `JPL I -35,B` (OUTTE) at 027272; OUTTE is open | through OUTTE |
| TCO 026777 | **L+0** (was open) | `COPY SL DD`, then two exits `COPY SD DP` (027012, 027014): P := D = the caller's L. The walk ended every `COPY Sr DP` as open. On the MON 2 path, D also had to be kept over `JPL I *+110` (013605, BSET/BSKP on A only, EXIT) | **walk fault, fixed** (fixes 1 and 2) |
| CRLF 026750 | open | `COPY SL DD`, `JPL I -37,B` (ENTER, open as above), TCO twice, then `JMP I -36,B`: a far jump through B to LEAVE, which the `--enter-leave-outte` rule does not take (it takes JPL only), and LEAVE is open as above | through ENTER and LEAVE |
| OUTTE 036561 | open | `COPY SL DD`, `JPL I -37,B` (ENTER), ..., `JMP I -36,B` (LEAVE) at 036620 | through ENTER and LEAVE |
| the call at 035345 | open | it is `JPL I -37,B`, the call of ENTER of the routine at 035344 (`COPY SL DD` before it). Its 362 refusals are ENTER's open path. Below it, 035457 also calls CREAD and ends in `RADD SX DP` (035500, P from X), and 035430 is a `JMP` through ,X or ,B | through ENTER |

**The lead "ENTER's error branch does not return".** The coordinator passed it on as a GUESS, and Claude tried it as a
general rule: on a path where the caller's L was only ever in L, a call that overwrites L leaves the return address
nowhere, so that path would add no return. **The rule is wrong, so it was taken out.** In 006-S3FS, 101500 `JPL I *+34`
is such a call, and the path after it ends in `MIN 4,B; JMP I (SPOP)` (101512-101517) with B the caller's frame. So
the code leaves through an outer frame's return word. With the rule, a framed caller of 101451 would lose a real
return. The 006 walk changed (101371 accepted, 544 -> 545) and showed this. A test now holds the path open
("L overwritten by a call: that path stays open"). What is proved about the error exit: it calls 004735 (returns to
L+0) and OUTTE, then far-jumps to OPCOR 050273 with no register or word holding ENTER's caller's L. Whether OPCOR or
anything after it comes back through the `-116,B` stack is not shown: the stack pointer was set back to its start
just before.

**Fix 1** (segment-walk.py `returns`): `COPY Sr DP` (P := r) is a return to L+n when r holds the caller's L + n
(l_flow's holders). Otherwise it stays open. Test: "COPY SL DD, COPY SD DP: a return to L+0" (failed on the old
segment-walk.py) and "COPY SD DP with D not the caller's L: open".

**Fix 2** (segment-walk.py `callee_regs`, used by `l_after_call`): a register (A, D, T, X, B) that holds the caller's
L stays its holder over a call when the called code, walked through its own calls, is shown never to write it. The
writes are read with l_flow's rules, plus any `Dr` field and the shifts. The result is "not known" (the register is
dropped, as before) for an open or stopping word, a jump or call through a cell that is not known, a called code
whose returns are not shown, or a MON, EXR, IOX, IOXT, TRA, IRR, IDENT, LRB or SRB. Tests: "D holds L over a call
that writes only A: a return to L+0" (failed on the old segment-walk.py), "D written by the called code: open",
"a MON in the called code: open".

**Not done (the next step):** a model of ENTER/LEAVE as a frame: ENTER pushes D (the caller's L) at `-116,B`, LEAVE
and its 027371/027404/027417 forms pop it into L, plus 0, 1 or 2. That is the same idea as the push/SPOP frame
(is_push, is_spop), but on a stack in memory reached through X. It also needs `JMP I -36,B` taken by the
`--enter-leave-outte` rule, and the ENTER -> OUTTE -> ENTER loop on the error exit closed. Until then ENTER, LEAVE,
CREAD, CRLF, OUTTE and the 035345 call stay open.

**003-S3CP three ways** (this README's three steps, the tool as changed in this round):

| | both off (committed) | window | window + enter-leave-outte |
|---|---|---|---|
| words equal / errors / line check | 53,248 / 0 / 0 mismatches; .npl and .json byte-equal to the committed files | the same (.npl and .json byte-equal to the committed files) | the same (byte-equal) |
| walk code / data / not reached (code if calls return) | 356 / 56 / 52,818 (18) | 356 / 56 / 52,818 (18) | 356 / 56 / 52,818 (18) |
| window words reached as code | - | 0 | 0 |
| symbol-list starts accepted / refused | 39 / 1,832 | 39 / 1,832 | 39 / 1,832 |
| refused: meets a word 000000 | 871 | 773 | 837 |
| refused: JPL target computed at run time | 650 | 655 (4 in the window) | 0 |
| refused: the called code's returns are not known | 231 | **304** (round 4: 318) | **895** (round 4: 909; 362 at 035345, 4 in the window) |
| refused: JMP target computed at run time | 52 | 68 (round 4: 57) | 68 (round 4: 57) |
| refused: P from a register | 23 | 27 (4 in the window) | 27 (4 in the window) |
| refused: does not return / own data / EXR | 3 / 1 / 1 | 3 / 1 / 1 | 3 / 1 / 1 |
| number words not reached | 19 in 2 runs (walk-not-reached.txt byte-equal) | | |

So the two fixes move 14 starts from "returns not known" to the next open word behind them: 11 to a JMP through
,X or ,B, 3 to P from a register. No start more is accepted. With both switches off, the walk JSON differs from
round 4's in one line only: start 067300 is still refused, but its first open path is now 067356 (`JPL` 010000)
instead of 067305 (`JPL` 017224), because the resident 017224 is now proved to return to L+0 (fix 2).
walk-summary.json in this folder is the new file. The .npl, .json and walk-not-reached.txt are unchanged.

**Checks at the end** (fresh Release build in a folder of its own, deleted afterwards):

| check | result |
|---|---|
| 003-S3CP both off: words equal / errors / proved / line check | 53,248 / 0 / 19 of 19 / 0 mismatches; .npl, .json, walk-not-reached.txt byte-equal to the committed files; walk JSON one reason line different (above) |
| 006-S3FS (round-32 walk command) | walk JSON and walk-not-reached.txt byte-equal to the committed files, with fixes 1 and 2 in |
| test_segment_walk.py / test_disk_reverse.py (through ctest) | passed / passed |
| probe-set reverse (npl_rev_unit_tests) | 245 all NPL, 181 with `*`, 437 refused of 863; 650 checks, 0 failed |
| corpus U41-U45 / J, statements equal | 757 of 3196 / 545 of 3179 (fresh corpus from npl_rev_units_tests, decompile-corpus.py --hold U41,U42,U43,U44,U45) |
| ctest -R 'npl\|mac' | 14 of 14 |

Files changed: tools/npl/segment-walk.py, tools/npl/test_segment_walk.py, walk-summary.json and this section.

## Round 6 (same day): the ENTER/LEAVE frame stack as a walk rule, only with --enter-leave-outte

**1. What the words prove** (041-S3IMED, L07, read word by word):

| words | what they do |
|---|---|
| ENTER 027346-027370 | `STF -153,B`, `STX -150,B` (T, A, D, X kept); `LDA -116,B`, `SUB *+110` (027461 = 144744), `JAP *+100` (stack full: to 027452); `COPY SX DA`; `LDX -116,B`; **`STD ,X`: word 0 of the frame := A (the caller's X), word 1 := D**; `LDF -200,B` / `-175,B` / `-172,B` into words 2-4, 5-7, 10-12; `AAX 13`; `STX -116,B` (the pointer up by 13); `LDF -153,B`, `LDX -150,B` (T, A, D, X back); EXIT. L is not written: it returns to L+0 on this path |
| LEAVE 027430-027451 | `STF -153,B`; `LDA -116,B`, `AAA -13`, `STA -116,B` (the pointer down by 13); `COPY SA DX`; `SUB *+25` (027462 = 144566, the stack's base), `JAN *+14` (empty: to 027452); words 2-12 back into -200..-172,B; **`LDD ,X` (D := word 1)**, `COPY SA DX`, **`COPY SD DL`**, `LDF -153,B`, EXIT: P := word 1 |
| 027417 / 027404 / 027371 | the same first words, then `MIN 1,X` once (027417; 027404 also `STT ,X`, word 0 := the X it was entered with) or twice (027371), then `JMP` to 027437 in LEAVE: P := word 1 + 1, + 1, + 2 |
| exit 027452-027460 | `LDA *+10`, `STA -116,B` (the pointer back to the base 144566), `LDA *+7`, `SAT 3`, `JPL I *+6` (004735), `JPL I -35,B` (OUTTE, which calls ENTER again), `JMP I *+5` (050273, OPCOR). No register or word holds ENTER's caller's L after the JPL at 027456, and nothing comes back through the stack (its pointer was set back to the base). The words prove no return here, so it is **not** counted as one: the path stays open |

So for a routine that does `COPY SL DD` (D := its L) and `JPL I -37,B`, word 1 of the frame holds its caller's L, and a
later LEAVE form returns there + 0, 1 or 2. Users in S3CP: 203 `JPL I -37,B`, 278 `JMP I -36,B`, 1 `JPL I -36,B`, and 33
`JMP I *+d` whose cell holds 027417, 027404 or 027371.

**2. The rule** (segment-walk.py `is_enter`, `is_leave`, `leave_returns`; shapes read from the words, like `is_push` /
`is_spop`). `is_enter(a)` reads the way from a to its EXIT that does not branch (a conditional jump and MIN go on at the
next word): `LDA s,B`, `SUB` (the limit), `LDX s,B`, `STD ,X` with D and X not written before it, no later store into word
1, `AAX k`, `STX s,B`, B and L never written; it gives (s, k, limit). `is_leave(a)` reads `LDA s,B`, `AAA -k`, `STA s,B`,
`COPY SA DX`, `SUB` (the base), m words `MIN 1,X` and no other write of X, L or word 1 (a store whose address is not known
refuses the shape), `LDD ,X`, `COPY SD DL` with D not written between, no write of L after it, EXIT; it gives
(s, k, base, m). In `returns()`: after a call made by the `--enter-leave-outte` rule to an `is_enter` shape, the frame
holds what D held (the caller's L + n); a far jump or call to an `is_leave` shape of the same s and k, whose base lies in
the stack's 1K page, returns to L + n + m. The frame holder is lost by a store to s,B or into the stack's page, a store
whose address is not known, a write of B, and a call of code that does any of these (`callee_effects`; a called ENTER or
LEAVE writes through ,X, so it counts). The rule also takes **`JMP I -36,B`** as a far jump to the word 144142 holds
(only -36,B). MIN 1,X skips only when the word becomes 0 (a caller whose L + n passes 177777); that skip is not followed,
the same as `framed_min`. **NOT PROVED**, as before: B = 144200 at those words and the page at 144000 (round 3). Without
the switch no frame holder is ever made and the `JMP I -36,B` stays open, so the walk is unchanged.

Test in test_segment_walk.py, the real words 027346-027465 at their addresses: off stays open (R and the JMP); JMP I -36,B
a far jump to LEAVE; `is_enter` gives (-116, 13, 144744); `is_leave` gives L+0, L+1, L+1, L+2 for 027430, 027417, 027404,
027371; other words are neither; ENTER then LEAVE {L+0, open}; LEAVE+1 and LEAVE+2 through a cell; D not the caller's L:
open; a call writing only A between: L+0 kept; a call writing -116,B between: open. **8 failed on the old
segment-walk.py, 0 on the new.**

With both switches, measured on the full words: `returns()` of ENTER 027346 {L+0, open}, CRLF 026750, OUTTE 036561,
CREAD 027222 and the routine at 035344 are now **{L+0, open}** (were {open}); TCO 026777 {L+0}. The open that is left in
each is ENTER's exit 027452 (point 1). 027321 stays {open}: it calls CREAD between ENTER and LEAVE, and CREAD calls OUTTE,
which calls ENTER, so the frame holder is dropped over that call (a balanced ENTER/LEAVE in the called code is not
modelled).

**3. 003-S3CP three ways** (this README's three steps):

| | both off (committed) | window | window + enter-leave-outte |
|---|---|---|---|
| words equal / errors / line check | 53,248 / 0 / 0 mismatches | the same | the same |
| .npl, .json, walk-not-reached.txt | byte-equal to HEAD | byte-equal to HEAD | byte-equal to HEAD |
| walk-summary.json | byte-equal to HEAD | (not committed) | (not committed) |
| routines / proved / all NPL / `*` lines | 19 / 19 / 6 / 77 | 19 / 19 / 6 / 77 | 19 / 19 / 6 / 77 |
| walk code / data / not reached (code if calls return) | 356 / 56 / 52,818 (18) | the same | the same |
| window words reached as code | - | 0 | 0 |
| symbol-list starts accepted / refused | 39 / 1,832 | 39 / 1,832 | 39 / 1,832 |
| refused: meets a word 000000 | 871 | 773 | 847 (round 5: 837) |
| refused: JPL target computed at run time | 650 | 655 | 0 |
| refused: the called code's returns are not known | 231 | 304 | **929** (round 5: 895; 362 at 035345, 46 at 027457 = the exit's `JPL I -35,B`) |
| refused: JMP target computed at run time | 52 | 68 | **24** (round 5: 68: the `JMP I -36,B` now go to LEAVE) |
| refused: P from a register | 23 | 27 | 27 |
| refused: does not return / own data / EXR | 3 / 1 / 1 | 3 / 1 / 1 | 3 / 1 / 1 |
| number words not reached | 19 in 2 runs | 19 in 2 runs | 19 in 2 runs |

So the frame rule closes the LEAVE side for the routines measured above (CRLF, OUTTE, CREAD, 035344: L+0 on the normal
path). No start more is accepted. Of the 68 starts refused at a computed JMP with the window alone, 44 have moved: 42 now
stop at 027457 (the exit's `JPL I -35,B`, the called code's returns not known), 2 meet a word 000000; 24 stay at a JMP
through ,X or ,B elsewhere (041713 7, 037317 6, 041674 5, six single places). The next step is the exit 027452: whether
OPCOR 050273 and what follows can come back to the caller (OPCOR's words not read in this round).

**Checks at the end** (fresh Release build in a folder of its own, deleted afterwards):

| check | result |
|---|---|
| 003-S3CP both off: words equal / errors / proved / line check | 53,248 / 0 / 19 of 19 / 0 mismatches; .npl, .json, walk JSON, walk-not-reached.txt byte-equal to HEAD |
| 006-S3FS (round-32 walk command) | walk JSON and walk-not-reached.txt byte-equal to the committed files |
| test_segment_walk.py / test_disk_reverse.py (through ctest) | passed / passed |
| probe-set reverse (npl_rev_unit_tests) | 245 all NPL, 181 with `*`, 437 refused of 863; 650 checks, 0 failed |
| corpus U41-U45 / J, statements equal | 757 of 3196 / 545 of 3179 (fresh corpus from npl_rev_units_tests, round-27 arguments) |
| ctest -R 'npl\|mac' | 14 of 14 |

Files changed: tools/npl/segment-walk.py, tools/npl/test_segment_walk.py, this section.

## Round 7 (same day): --window and --enter-leave-outte removed; FILER, ENTER, LEAVE, OUTTE named

Owner rule, 2026-12-22: no assumption in the walk, not even behind a switch; answers come from the words, the NPL
sources or the symbol lists. Step 0: a fresh Release build of HEAD gave this folder's .npl, .json and
walk-not-reached.txt byte-equal, the walk JSON equal apart from line ends.

**1. The two switches are out of segment-walk.py, with their tests.** Neither can be built from proved sources:

- `--enter-leave-outte`: the targets of `JPL I -37,B / -36,B / -35,B` are the words at 144141-144143 only when
  B = 144200, and B is also set from registers in more than 100 places (point 3 of "Why there are no routines"). In
  003-S3CP's own carved words 144141-144143 hold 000000; the values 027346 / 027430 / 036561 come from another
  segment (045-S3ISYS) mapped there in one nd100x run. The symbol list gives the cells' names and addresses
  (ENTER=144141 ...) and 3ENTE=027346, 3LEAV=027430 as names of code, but no source says the cell ENTER holds 3ENTE.
  The NPL sources hold no form for these calls (point 3 below). So the rule went, and with it the round-6 frame
  stack (`is_enter`, `is_leave`, `leave_returns`, the "e" holders), which only that switch could start.
- `--window`: that 041-S3IMED's words are at 026000-027777 while S3CP runs was seen in one run; segment-facts names
  042-S3ED (not carved) for that place. No source proves the mapping. Out.

Kept from rounds 5 and 6, because they rest on the words alone: COPY Sr DP as a return when r holds the caller's L
(fix 1) and `callee_regs` (fix 2). The frame-word rules (writes_w4, framed returns, MIN 4,B, text_end) went too, for
every segment: 006-S3FS README, round 33. live-entry-2026-12-22.md stays as the record of that one run.

**2. The four names.** Checked in the file itself: NDInsight `SINTRAN/NPL-SOURCE/SYMBOLS/L07/SYMBOL-1-LIST.SYMB.TXT`
line 1422 `FILER=144140`, line 111 `ENTER=144141`, line 3644 `LEAVE=144142`, line 4274 `OUTTE=144143` (no other L07
list gives other values; N500-SYMBOLS has FILER=144140 and OUTTE=144143 too). The segment's own list
(`003-S3CP.symbols.txt`) has the same four at 144140-144143. They lie in the zero tail 123252-177777, which was one
piece that symbol-list names never cut. disk-reverse.py `segment_map` now cuts the zero tail at symbol-list names as
well (every segment, no gate; test seen failing first), so the text has, at 144140-144143:

    INTEGER FILER:=0
    INTEGER ENTER:=0
    INTEGER LEAVE:=0
    INTEGER OUTTE:=0

(000000, the carved words). 538 symbol-list addresses lie in the zero tail; each gets its own piece, named where
`piece_name` gives one name.

**3. A call form for ENTER, LEAVE, OUTTE.** Searched, outside comments, in every `.NPL` of NDInsight
`SINTRAN/NPL-SOURCE/NPL` and `SINTRAN/NPL-SOURCE-2` (NPL and NPL-CLEAN) and every .npl/.NPL of this repository: no
use of ENTER, LEAVE, OUTTE or FILER as a name. The only hits are comment lines `%ENTER:  B-REG DATAFIELDPOINTER`
(NPL-SOURCE/NPL/MP-P2-X21-DRIV.NPL line 19; NPL-SOURCE-2/NPL/24-SYMBOLIC-DEBUGGER.NPL and NPL-CLEAN/... line 1429).
So there is no macro or call form to copy. No routine of this text holds a `JPL I -37,B`, `JMP I -36,B` or
`JPL I -35,B` word as code (no line of the text writes `-37,B`, `-36,B` or `-35,B`), so no call is written as code.
Naming such a word as a call of ENTER would also need B = 144200 at it, which is not proved.

| | round 6 (committed) | round 7 |
|---|---|---|
| words equal / npl errors / mac diagnostics | 53,248 / 0 / 0 | 53,248 / **0** / **0** |
| routines / proved / all NPL / `*` lines | 19 / 19 / 6 / 77 | **19 / 19** / 6 / 77 |
| line check | 5,488 lines, 0 mismatches | 5,938 lines, **0 mismatches** |
| pieces / data pieces named from the symbol list | 1,317 / 996 | 1,854 / 1,488 |
| walk code / data / not reached (code if calls return) | 356 / 56 / 52,818 (18) | the same |
| symbol-list starts accepted / refused | 39 / 1,832 | the same (9 refusal reasons now name another open word) |
| number words not reached | 19 in 2 runs | 19 in 2 runs (walk-not-reached.txt byte-equal) |

**Checks** (fresh Release build in a folder of its own, deleted afterwards): test_segment_walk.py 0 failed (5 of the
new checks failed on the old file), test_disk_reverse.py 0 failed (the new check failed on the old file); 006-S3FS
54,272 equal, 0 errors, 390 of 390 proved, line check 0 (its round 33); probe set 245 all NPL, 181 with `*`, 437
refused of 863, 650 checks 0 failed; corpus U41-U45 / J 757 of 3196 / 545 of 3179; ctest -R 'npl|mac' 14 of 14.

Files changed: tools/npl/segment-walk.py, tools/npl/test_segment_walk.py, tools/npl/disk-reverse.py,
tools/npl/test_disk_reverse.py; in this folder 003-S3CP.npl, 003-S3CP.json, walk-summary.json and this section.

## Round 8 (same day): the walk rules that rested on something outside the words

The sweep and its results are in 006-S3FS README, round 34. Four rules are out of segment-walk.py: `l_key` through a
pointer cell; LEAVE/ELEAV as returns to L (ND-06.029.1: P comes from the frame's LINK word); `--physical` and POF; and
`--executed`. A path onto a pointer cell is now open, where it used to be dropped. Two items are left to the owner
(006 round 34, A and B).

Step 0: a fresh Release build of HEAD with the round-7 command gave this folder's four files equal to the committed ones.
The walk command is now the same without `--physical`.

| | round 7 | round 8 |
|---|---|---|
| words equal / npl errors / mac diagnostics | 53,248 / 0 / 0 | 53,248 / **0** / **0** |
| routines / proved / all NPL / `*` lines | 19 / 19 / 6 / 77 | **19 / 19** / 6 / 77 |
| line check | 5,938 lines, 0 mismatches | the same (**0 mismatches**) |
| walk code / data / not reached (code if calls return) | 356 / 56 / 52,818 (18) | the same |
| symbol-list starts accepted / refused | 39 / 1,832 | the same |
| number words not reached | 19 in 2 runs | the same |

003-S3CP.npl, 003-S3CP.json and walk-not-reached.txt are byte-equal to round 7. walk-summary.json changes in its
"how" text (the module's notes) and in the reasons of 21 refused starts (47 in the walk where calls are assumed to
return): the first open path named is now another one. For example, 030150 was named before; 030147 is named now. The
counts and classes are unchanged, so no word of S3CP's walk changed class.

Checks: the same runs as 006 round 34 (test_segment_walk.py and test_disk_reverse.py 0 failed; probe set 245; corpus
757 / 545; ctest 14 of 14 ("100% tests passed, 0 tests failed out of 14")). Files changed: walk-summary.json and this section.

## Next (in order), after round 8

1. Proved entries for S3CP: the command table `3COMT` and the main loop, read from the words and the symbol lists,
   or from an NPL source cited by file and line.
2. The owner's items A and B of 006-S3FS round 34. Cell values: a `JPL I -37,B` reads ENTER (144141) only when B is
   proved. Even then, what the cell holds while S3CP runs is still not in the words or the sources.
3. 026000-027777 (S3ED / S3IMED): a source that proves which segment is mapped there while S3CP runs.

## Round 9 (2026-12-22): point A from the write permit, not proved; nothing changed in the walk

006-S3FS round 35 tried to prove 006's cell values from the segment's disk SGSTA (no write permit on the pack). It
did not hold (see that section). 003-S3CP has write permit on the pack anyway (SGSTA 162000, bit 15 = 5WPM set;
NDInsight sintran-L07-system.json segments[0]), so the proposed rule would not have covered S3CP. **A stays open
here too.** The walk rule is unchanged. S3CP has no browser routine, so point B's browser starts do not touch it.

Regenerated with a fresh kb-L07.json (pass A, the walk, pass B, not reached): 003-S3CP.npl, 003-S3CP.json and
walk-not-reached.txt are byte-equal to round 8. walk-summary.json changes only in its "how" text (the module's notes
on point A). Counts as round 8: 53,248 words equal, 0 npl errors, 0 mac diagnostics; 19 routines / 19 proved / 6 all
NPL / 77 `*` lines; line check 5,938 lines, 0 mismatches; walk code 356 / data 56 / not reached 52,818; number words
not reached 19 in 2 runs.

Checks: as 006 round 35 (ctest -R 'npl|mac' 14 of 14). Files changed: walk-summary.json and this section.

## Round 10 (2026-12-22): only the proved walk's words as code

The rule of 006-S3FS round 37 (proved starts only; code only where segment-walk.py's proved walk reaches it, with no
pointer cell's carved value and no EXR value from the words). S3CP has no browser routine, so no browser start is
dropped. Its routines all come from `walk_entry_candidate`, which now needs a word of the proved walk.

The full walk reaches 356 code words. The proved walk reaches 311. The 45 left out are 030031-030053, 041206,
041227-041244 and 042243-042255: they are reached only through a cell value or an EXR value. So XEFOV 041206, MBI50
042243 and the routine CLCON/C9GTL/CCNN at 041235 are no longer routines. C9GTL 041245 and CCNN 041246 become
routines of their own (list-named, reached by the proved walk).

| | round 9 | round 10 |
|---|---|---|
| words equal / npl errors / mac diagnostics | 53,248 / 0 / 0 | 53,248 / **0** / **0** |
| routines / proved / all NPL | 19 / 19 / 6 | **18 / 18** / 7 |
| `*` lines | 77 | 82 |
| line check | 5,938 lines, 0 mismatches | 5,912 lines, **0 mismatches**, 0 words in no line |
| proved walk code words / symbol-list starts accepted | (none) | 311 / 35 |
| full walk code / data / not reached | 356 / 56 / 52,818 | the same |
| number words not reached | 19 in 2 runs | 46 in 5 runs (listed in walk-not-reached.txt; which of them are the 45 words above was not checked) |

Commands as round 8 (pass A, the walk, pass B, not reached). Checks: as 006 round 37. Files changed: 003-S3CP.npl,
003-S3CP.json, walk-summary.json, walk-not-reached.txt and this section.

## Round 11 (2026-12-22): a SYMBOL-1-LIST name alone proves no start

The rule of 006-S3FS round 38: a start is taken only when the segment's own list names it, MCTAB holds it (read word
for word in the carved 044-S3IDPIT), or the proved walk reaches it. S3CP has no browser routine and no `--entries`
start that rested on a SYMBOL-1-LIST name alone, so nothing changes in the text.

Regenerated with a fresh kb-L07.json (pass A, the walk, pass B, not reached): 003-S3CP.npl, walk-summary.json and
walk-not-reached.txt are byte-equal to round 10. 003-S3CP.json gets the three new counts (0 starts on a SYMBOL-1-LIST
name only; 0 MCTAB starts with the page table not proved; no browser starts taken) and an empty `start_proofs`.

| | round 10 | round 11 |
|---|---|---|
| words equal / npl errors / mac diagnostics | 53,248 / 0 / 0 | 53,248 / **0** / **0** |
| routines / proved / all NPL / `*` lines | 18 / 18 / 7 / 82 | **18 / 18** / 7 / 82 |
| line check | 5,912 lines, 0 mismatches | the same (**0 mismatches**, 0 words in no line) |
| proved walk code words / symbol-list starts accepted | 311 / 35 | the same |

Checks: as 006 round 38. Fresh Release builds /tmp/nmo-build-r38a (first step) and /tmp/nmo-build-r38b (page-table step), each ctest -R 'npl|mac': 14 of 14 ("100% tests passed, 0 tests failed out of 14"); both folders were deleted afterwards.
Files changed: 003-S3CP.json and this section.

## Round 12 (2026-12-22): every constant as its full 16-bit octal word

This applies the owner rule of 006-S3FS round 39: no minus sign before a constant, only the full 16-bit word. Shift
counts stay signed, as the real sources write them. Regenerated with a fresh kb-L07.json (pass A, the walk, pass B,
not reached). 19 text lines changed, for example `INTEGER L10:=-27377` -> `INTEGER L10:=150401` and `T:=-1` ->
`T:=177777`. No minus sign before a number is left. walk-summary.json and walk-not-reached.txt are byte-equal to
round 11. 003-S3CP.json differs only in `lines`.

| | round 11 | round 12 |
|---|---|---|
| words equal / npl errors / mac diagnostics | 53,248 / 0 / 0 | 53,248 / **0** / **0** |
| routines / proved / all NPL / `*` lines | 18 / 18 / 7 / 82 | the same |
| line check | 5,912 lines, 0 mismatches | the same (**0 mismatches**, 0 words in no line) |
| lines with a minus sign before a number | 18 | 0 |

Checks: as 006 round 39. Files changed: 003-S3CP.npl, 003-S3CP.json and this section.

## Round 13 (2026-12-22): data written as the real source writes it

This applies the rules of 006-S3FS round 40: `NAME=?` only for a word named plain before its place, and a run of data
words no line names as one INTEGER ARRAY at its place. Regenerated with a fresh kb-L07.json and the committed
walk-summary.json (pass B). Step 0 with HEAD's tools gave 003-S3CP.npl and 003-S3CP.json byte-equal to round 12. Each of
the 16 names on a `=?` line is named plain before its place. 003-S3CP.json differs only in `lines` and `line_check`.

| | round 12 | round 13 |
|---|---|---|
| words equal / npl errors / mac diagnostics | 53,248 / 0 / 0 | 53,248 / **0** / **0** |
| routines / proved / all NPL / `*` lines (json) | 18 / 18 / 7 / 82 | the same |
| text lines | 6,014 | **5,961** |
| lines with `=?` | 14 | **8** |
| data lines (a declaration with `:=`) / of them INTEGER ARRAY | 5,664 / 4,984 | **5,617** / 4,991 |
| lines starting `*` | 78 | 78 |
| line check | 5,912 lines, 0 mismatches | **5,865 lines, 0 mismatches**, 0 words in no line |

Checks: as 006 round 40. Files changed: 003-S3CP.npl, 003-S3CP.json and this section.

## Round 14: SUBR lists over lines (@ICR), segments with equal words

003-S3CP: 003-S3CP.npl byte-equal to HEAD; 003-S3CP.json differs only by the new empty key (no segment has its words). All counts as round 13 (53,248 words equal, 0 errors, 18 of 18 routines proved, line check 0).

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

Made again: pass B with the committed walk-summary.json, fresh kb-L07.json (1,017 routines), a fresh Release build. No entry of this text was such a name: the .npl is byte-equal to the one before. The .json now carries `probe_ops_measured` 50 as the tool writes it.

| check | result |
|---|---|
| words equal, npl errors, line check mismatches | all equal, 0, 0 |
| routines proved | all |
