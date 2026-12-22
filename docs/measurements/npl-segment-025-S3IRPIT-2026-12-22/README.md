# 025-S3IRPIT as one NPL text (L07), 2026-12-22

Goal: the L07 segment 025-S3IRPIT ("Image of RPIT", GUESS from the carver's name only) as ONE NPL text in address
order, made the way 017-S3SMPIT was made (`docs/measurements/npl-segment-017-S3SMPIT-2026-12-22/README.md`, round 1)
with the rules of 006-S3FS rounds 37-40. No rule was added for this segment and no tool was changed (the one tool
failure, npl-rev's SUBR line limit, is the one of 026-S3IMPIT; see that README, "Tool change").

Files: `025-S3IRPIT.npl` (the text), `025-S3IRPIT.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 032000 | carve `segments/025-S3IRPIT.meta.json` `load_address`; NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json` segment 025 `carved_load` and `disk_base` 032000 |
| length | 063 pages = 51 = 52,224 words, 032000-177777 | the same meta.json `size`; system json `disk_pages` 51; segment table record below |
| segment table record (027-S3ISGT, segment 025 at word 8 x 025) | `0 0 000115 000063 002055 000111 162000 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 000115: page table 1, first page 015 (= 032000) | the split of 006-S3FS round 38 |
| MADR / SGSTA | 002055 (= 1069, system json `disk_madr` 1069) / 162000 (write permit set) | the record; system json `disk_sgsta` 162000, `write_permit: true`, flags 5OK |
| symbol list | `re/segments-ref/025-S3IRPIT/025-S3IRPIT.symbols.txt` (1,782 lines), SYMBOL-1-LIST | meta.json `symbol_file` |

## 025 against 016-S3SRPIT (measured)

Word for word compare of the carved 016-S3SRPIT.bin and 025-S3IRPIT.bin (both 52,224 words, base 032000): **178 words
differ, the other 52,046 are equal**. In every one of the 178 only one byte differs, so 178 bytes. In each word 016
holds 000000. 025 holds 000003 at 136743, and 000100 in 177 words from 136744 to 141264, every 7th word (136744 +
7 x k, k = 0..176). That these are one field of a table of 7-word records is a GUESS, NOT VALIDATED.

address / 016 / 025:

    136743 000000 000003 | 136744 000000 000100 | 136753 000000 000100 | 136762 000000 000100 | 136771 000000 000100 | 137000 000000 000100
    137007 000000 000100 | 137016 000000 000100 | 137025 000000 000100 | 137034 000000 000100 | 137043 000000 000100 | 137052 000000 000100
    137061 000000 000100 | 137070 000000 000100 | 137077 000000 000100 | 137106 000000 000100 | 137115 000000 000100 | 137124 000000 000100
    137133 000000 000100 | 137142 000000 000100 | 137151 000000 000100 | 137160 000000 000100 | 137167 000000 000100 | 137176 000000 000100
    137205 000000 000100 | 137214 000000 000100 | 137223 000000 000100 | 137232 000000 000100 | 137241 000000 000100 | 137250 000000 000100
    137257 000000 000100 | 137266 000000 000100 | 137275 000000 000100 | 137304 000000 000100 | 137313 000000 000100 | 137322 000000 000100
    137331 000000 000100 | 137340 000000 000100 | 137347 000000 000100 | 137356 000000 000100 | 137365 000000 000100 | 137374 000000 000100
    137403 000000 000100 | 137412 000000 000100 | 137421 000000 000100 | 137430 000000 000100 | 137437 000000 000100 | 137446 000000 000100
    137455 000000 000100 | 137464 000000 000100 | 137473 000000 000100 | 137502 000000 000100 | 137511 000000 000100 | 137520 000000 000100
    137527 000000 000100 | 137536 000000 000100 | 137545 000000 000100 | 137554 000000 000100 | 137563 000000 000100 | 137572 000000 000100
    137601 000000 000100 | 137610 000000 000100 | 137617 000000 000100 | 137626 000000 000100 | 137635 000000 000100 | 137644 000000 000100
    137653 000000 000100 | 137662 000000 000100 | 137671 000000 000100 | 137700 000000 000100 | 137707 000000 000100 | 137716 000000 000100
    137725 000000 000100 | 137734 000000 000100 | 137743 000000 000100 | 137752 000000 000100 | 137761 000000 000100 | 137770 000000 000100
    137777 000000 000100 | 140006 000000 000100 | 140015 000000 000100 | 140024 000000 000100 | 140033 000000 000100 | 140042 000000 000100
    140051 000000 000100 | 140060 000000 000100 | 140067 000000 000100 | 140076 000000 000100 | 140105 000000 000100 | 140114 000000 000100
    140123 000000 000100 | 140132 000000 000100 | 140141 000000 000100 | 140150 000000 000100 | 140157 000000 000100 | 140166 000000 000100
    140175 000000 000100 | 140204 000000 000100 | 140213 000000 000100 | 140222 000000 000100 | 140231 000000 000100 | 140240 000000 000100
    140247 000000 000100 | 140256 000000 000100 | 140265 000000 000100 | 140274 000000 000100 | 140303 000000 000100 | 140312 000000 000100
    140321 000000 000100 | 140330 000000 000100 | 140337 000000 000100 | 140346 000000 000100 | 140355 000000 000100 | 140364 000000 000100
    140373 000000 000100 | 140402 000000 000100 | 140411 000000 000100 | 140420 000000 000100 | 140427 000000 000100 | 140436 000000 000100
    140445 000000 000100 | 140454 000000 000100 | 140463 000000 000100 | 140472 000000 000100 | 140501 000000 000100 | 140510 000000 000100
    140517 000000 000100 | 140526 000000 000100 | 140535 000000 000100 | 140544 000000 000100 | 140553 000000 000100 | 140562 000000 000100
    140571 000000 000100 | 140600 000000 000100 | 140607 000000 000100 | 140616 000000 000100 | 140625 000000 000100 | 140634 000000 000100
    140643 000000 000100 | 140652 000000 000100 | 140661 000000 000100 | 140670 000000 000100 | 140677 000000 000100 | 140706 000000 000100
    140715 000000 000100 | 140724 000000 000100 | 140733 000000 000100 | 140742 000000 000100 | 140751 000000 000100 | 140760 000000 000100
    140767 000000 000100 | 140776 000000 000100 | 141005 000000 000100 | 141014 000000 000100 | 141023 000000 000100 | 141032 000000 000100
    141041 000000 000100 | 141050 000000 000100 | 141057 000000 000100 | 141066 000000 000100 | 141075 000000 000100 | 141104 000000 000100
    141113 000000 000100 | 141122 000000 000100 | 141131 000000 000100 | 141140 000000 000100 | 141147 000000 000100 | 141156 000000 000100
    141165 000000 000100 | 141174 000000 000100 | 141203 000000 000100 | 141212 000000 000100 | 141221 000000 000100 | 141230 000000 000100
    141237 000000 000100 | 141246 000000 000100 | 141255 000000 000100 | 141264 000000 000100 |

The two texts are not compared line by line: 016 has no browser routine and 025 has 303, so their pieces differ for
the reason given in the 026 README (browser routines are taken only of the segment named).

## The browser's 303 routines of 025

| | routines |
|---|---|
| taken (`start_proof` proves the start) | **114**: 107 by "segment symbol list", 7 by "proved walk" |
| of them written as NPL and proved | 112 |
| of them refused by npl-rev, "SUBR line longer than 126 characters" | 2: 033742-034132 (121 words, 22 names, first T8INP) and 041426-041744 (207 words, 59 names, first GRTDA) |
| not taken: no list name, not reached by the proved walk | 131 |
| not taken: MCTAB entry, page table not proved | 57 |
| left out before any test: the browser routine has no lines | 1 (144163 IBMRE) |

(The json count "browser starts not taken (no list name, not reached by the proved walk)" is 188: it holds the 57
MCTAB starts too.)

## Command

As the 026 README, with `--segment 025-S3IRPIT` and its own symbol list. The not-reached run wrote its walk JSON
again; it is byte-equal to walk-summary.json.

## The counts

| | 025-S3IRPIT |
|---|---|
| words equal (our npl + our mac at 032000) | **52,224 of 52,224** |
| npl errors / mac diagnostics | **0 / 0** |
| line check (each line's words) | 10,355 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing / all NPL | **149 / 147 / 2** / 13 |
| pieces / data pieces (named from the symbol list) / joins | 1,293 / 1,144 (1,028) / 49 (133 pieces joined) |
| joins refused, "SUBR line longer than 126 characters" | 7 |
| words as declarations | 44,066 |
| `*` statements (json `star lines`) | 3,723 (3,183 of them a word written as a number) |
| text lines / lines with `=?` | 11,491 / 106 |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| proved walk: code words / entries / symbol-list starts accepted / refused | 2,417 / 129 / 316 / 1,466 |
| full walk: code / data / not reached (code if calls return) | 3,569 / 1,164 / 43,998 (3,454) |
| number words not reached | 1,003 in 125 runs (walk-not-reached.txt) |

Full walk, the 1,398 refused symbol-list starts by reason: meets a word 723; the called code's returns are not known
475; JPL target computed 75; far jump through a cell whose value is not known 57; JMP target computed 20; pointer cell
of a reached JPL I / JMP I 15; EXR 15; P set from a register 9; reaches a word its own code reads or writes 4; reaches
a word the proved code reads or writes 3; call through a cell whose value is not known 2.

## What is not proved

1. **Two routines written as words** (033742, 041426): npl-rev's SUBR line limit, open (026 README, "Tool change" and
   Next 1).
2. The 178 words where 025 and 016 differ: what writes them was not looked at.
3. Which segment is on page table 1 at a given time is not in the words. Source links: not tried.

## Tool change

None. The failure is the one of 026-S3IMPIT; the tried fix was taken back (026 README).

## Checks at the end

| check | result |
|---|---|
| 025-S3IRPIT: words equal / errors / proved / line check | 52,224 of 52,224 / 0 / 147 of 149 routines / 0 mismatches |
| 006-S3FS, 003-S3CP, 017-S3SMPIT, 044-S3IDPIT (their commands, committed walk JSON) | .npl and .json byte-equal to HEAD, all four |
| probe-set reverse (npl_rev_unit_tests) | 245 all NPL, 181 with `*`, 437 refused of 863; 1,967 MAC lines as NPL, 355 as `*`; 659 checks, 0 failed |
| corpus U41-U45 / J, statements equal (fresh corpus from npl_rev_units_tests, round-27 arguments) | 737 of 3196 / 530 of 3179 |
| fresh Release build /tmp/s3x-build-q8m3, ctest -R 'npl\|mac' </dev/null | 14 of 14 ("100% tests passed, 0 tests failed out of 14"); the folder was deleted afterwards |

## Next (in order)

1. The real-compiler probe on a SUBR name list over two lines (026 README, Next 1); then the 2 routines and 7 joins
   again.
2. The 178 words that differ from 016: what writes them.
3. The 1,003 number words not reached (125 runs).
