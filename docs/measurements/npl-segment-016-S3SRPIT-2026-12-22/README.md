# 016-S3SRPIT as one NPL text (L07), 2026-12-22

Goal: the L07 segment 016-S3SRPIT ("Save of RPIT", GUESS from the carver's name only) as ONE NPL text in address
order, made the way 017-S3SMPIT was made (`docs/measurements/npl-segment-017-S3SMPIT-2026-12-22/README.md`, round 1)
with the rules of 006-S3FS rounds 37-40. No rule was added for this segment and no tool was changed: every tool ran on
016-S3SRPIT without a failure.

Files: `016-S3SRPIT.npl` (the text), `016-S3SRPIT.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 032000 | carve `segments/016-S3SRPIT.meta.json` `load_address`; NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json` segment 016 `carved_load` and `disk_base` 032000 |
| length | 063 pages = 51 = 52,224 words, 032000-177777 | the same meta.json `size`; system json `disk_pages` 51; segment table record below |
| segment table record (027-S3ISGT, segment 016 at word 8 x 016) | `0 0 000115 000063 000163 000111 162000 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 000115: page table 1, first page 015 (= 032000) | the split of 006-S3FS round 38 |
| MADR / SGSTA | 000163 (= 115, system json `disk_madr` 115) / 162000 (write permit set) | the record; system json `disk_sgsta` 162000, `write_permit: true`, flags 5OK |
| symbol list | `re/segments-ref/016-S3SRPIT/016-S3SRPIT.symbols.txt` (1,782 lines), SYMBOL-1-LIST | meta.json `symbol_file` |

Page table 1 is shared by 016, 017, 025, 026, 065 and 066 over 032000-177777 (017 README). 016 differs from
025-S3IRPIT in 178 words (listed in the 025 README).

**Browser.** The fresh L07 browser file files no routine under 016-S3SRPIT, so every routine of this text comes from
`walk_entry_candidate` (a word of the proved walk), as in 017.

## Command

Browser file made fresh (`sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`). Carve:
`<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500` (read only). Exactly as 017-S3SMPIT round 1, with
`--segment 016-S3SRPIT` and its own symbol list: pass A, the walk with pass A's JSON as entries, pass B with
`--walk walk-summary.json --walk-code code`, then the not-reached run. The not-reached run wrote its walk JSON again;
it is byte-equal to walk-summary.json.

## The counts

| | 016-S3SRPIT |
|---|---|
| words equal (our npl + our mac at 032000) | **52,224 of 52,224** |
| npl errors / mac diagnostics | **0 / 0** |
| line check (each line's words) | 6,869 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing / all NPL | **71 / 71 / 0** / 10 |
| pieces / data pieces (named from the symbol list) / joins | 1,741 / 1,670 (1,404) / 21 (63 pieces joined) |
| words as declarations | 49,157 |
| `*` statements (json `star lines`) | 890 (581 of them a word written as a number) |
| text lines / lines with `=?` | 7,239 / 29 |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| browser routines of the segment / taken / not taken | 0 / 0 / 0 |
| proved walk: code words / entries / symbol-list starts accepted / refused | 1,178 / 0 / 128 / 1,654 |
| full walk: code / data / not reached | 1,499 / 204 / 50,521 |
| number words not reached | 573 in 21 runs (walk-not-reached.txt) |

Full walk, the 1,623 refused symbol-list starts by reason: meets a word 804; the called code's returns are not known
572; JPL target computed at run time 120; far jump through a cell whose value is not known 63; JMP target computed 23;
EXR 19; P set from a register 10; reaches a word its own code reads or writes 5; reaches a word the proved code reads
or writes 3; pointer cell of a reached JPL I / JMP I 2; call through a cell whose value is not known 2.

## What is not proved

1. The symbol-list starts: SYMBOL-1-LIST holds names of every segment on page table 1, so an address in it is a GUESS
   as an entry, kept only when its own walk is clean.
2. Which segment is on page table 1 at a given time is not in the words.
3. What "RPIT" holds: not looked at. Source links: not tried this round.

## Tool change

None. No tool failed on this segment.

## Checks at the end

| check | result |
|---|---|
| 016-S3SRPIT: words equal / errors / proved / line check | 52,224 of 52,224 / 0 / 71 of 71 routines / 0 mismatches |
| 006-S3FS, 003-S3CP, 017-S3SMPIT, 044-S3IDPIT (their commands, committed walk JSON) | .npl and .json byte-equal to HEAD, all four |
| probe-set reverse (npl_rev_unit_tests) | 245 all NPL, 181 with `*`, 437 refused of 863; 659 checks, 0 failed |
| corpus U41-U45 / J, statements equal (fresh corpus, round-27 arguments) | 737 of 3196 / 530 of 3179 |
| fresh Release build, ctest -R 'npl\|mac' </dev/null | see 025-S3IRPIT README (same run) |

## Next (in order)

1. The 178 words where 016 and 025 differ (025 README): what writes them.
2. The 573 number words not reached (21 runs).

## Round 2: SUBR lists over lines (@ICR), segments with equal words

016-S3SRPIT: 016-S3SRPIT.npl byte-equal to HEAD; 016-S3SRPIT.json differs only by the new empty key. All counts as round 1 (52,224 words equal, 0 errors, 71 of 71 routines proved, line check 0).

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

Made again: pass B with the committed walk-summary.json, fresh kb-L07.json (1,017 routines), a fresh Release build. 1 entries of this text were such names (`entries_without_label` in the .json). The text changes only where they stood: the SUBR lists are shorter (a list that no longer needs two lines loses its @ICR/@CR pair). All words still equal. The .json now carries `probe_ops_measured` 50 as the tool writes it.

| check | result |
|---|---|
| words equal, npl errors, line check mismatches | all equal, 0, 0 |
| routines proved | all |
