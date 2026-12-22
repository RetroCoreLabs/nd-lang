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

Nothing in this text: there is no routine, and the walk's 356 code words come from 39 accepted starts. The walk
counts above are made with both rules in place, as for 006-S3FS (its README, sections 30 and 31).

## Source links (the real NPL sources)

None proved. The 142 real NPL sources (`<NDInsight>/SINTRAN/NPL-SOURCE/NPL` L, `NPL-SOURCE-2/NPL-CLEAN` J) were
compiled the kernel-match way (`tools/npl/kernel-match.py`, the command of
`docs/measurements/npl-kernel-match-sample-2026-12-19.md`, with a browser file whose routines were the 1,871
003-S3CP symbol-list addresses). 1,860 have no label with their name in any source. 11 do, and every one differs at
word 0 (M8OUT, B8OUT, M8OTE, PPAGE, P2PAG, MRSEG, STSLI in J units; ERR, MSTOR, SAVE in U units; IOXRS in J22/J23).
The symbol file mixes every overlay of these addresses, so these names belong to other segments. The earlier L07
kernel match (`docs/measurements/npl-kernel-match-2026-12-19/match-L07.json`) links no 003-S3CP routine either.

## Next (in order)

1. (Done in round 2 below: the ALREADY DEFINED defect fixed, the walk-start rule back for every segment.)
2. Measured on a copy of SMD0.IMG in our own nd100x (never D100/D102 or port 9010), while S3CP runs: read
   026000-027777 through the page table in use and compare it word by word with 041-S3IMED.bin; read the page-table
   entry for 026000 in that run; read ENTER (144141) and OUTTE (144143), or set a write watch on their physical
   addresses from boot, to find who writes them. Values seen are evidence of that run only, not a rule.
3. With those measured or proved: entries for S3CP (from the command table `3COMT` and the main loop, carving notes
   ITEM1/ITEM2), then the rounds of 006-S3FS.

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
