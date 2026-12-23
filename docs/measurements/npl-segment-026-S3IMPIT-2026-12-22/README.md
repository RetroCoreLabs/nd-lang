# 026-S3IMPIT as one NPL text (L07), 2026-12-22

Goal: the L07 segment 026-S3IMPIT ("Image of MPIT") as ONE NPL text in address order, made the way 017-S3SMPIT was
made (`docs/measurements/npl-segment-017-S3SMPIT-2026-12-22/README.md`, round 1) with the rules of 006-S3FS rounds
37-40: proved starts only; code only where the proved walk reaches it; no pointer-cell values; every constant as its
full 16-bit word; data as the real source writes it. No rule was added for this segment and no tool was changed (see
"Tool change": a fix was tried and taken back).

Files: `026-S3IMPIT.npl` (the text), `026-S3IMPIT.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 032000 | carve `segments/026-S3IMPIT.meta.json` `load_address`; NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json` segment 026 `carved_load` and `disk_base` 032000 |
| length | 063 pages = 51 = 52,224 words, 032000-177777 | the same meta.json `size`; system json `disk_pages` 51; segment table record below |
| segment table record (027-S3ISGT, segment 026 at word 8 x 026) | `0 0 000115 000063 002140 000111 162000 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 000115: page table 1, first page 015 (= 032000) | the split of 006-S3FS round 38 (bits 6-11, bits 0-5) |
| MADR / SGSTA | 002140 (= 1120, system json `disk_madr` 1120) / 162000 (write permit set) | the record; system json `disk_sgsta` 162000, `write_permit: true`, flags 5OK |
| symbol list | `re/segments-ref/026-S3IMPIT/026-S3IMPIT.symbols.txt` (1,782 lines), SYMBOL-1-LIST | meta.json `symbol_file` |

Page table 1 is shared by 016, 017, 025, 026, 065 and 066 over 032000-177777 (017 README).

## 026 against 017 (measured)

- The carved 026-S3IMPIT.bin and 017-S3SMPIT.bin are equal word for word (017 README); same base 032000. Two disk
  copies: MADR 1120 (026) and 166 (017).
- **The texts are NOT equal.** With the segment name made the same, `diff` of 017-S3SMPIT.npl (8,114 lines) and
  026-S3IMPIT.npl (9,897 lines) gives 9,537 changed lines; walk-summary.json differs too.
- **Cause (read in the code and the JSON):** `whole_segment` in tools/npl/disk-reverse.py takes browser routines only
  of the segment named (`r.get("segment") != seg`, the `for r in kb["routines"]` loop). The fresh L07 browser file
  files 231 routines under 026-S3IMPIT and none under 017-S3SMPIT. So for 026 the walk gets 71 proved entries (017: 0),
  its proved walk accepts 268 symbol-list starts (017: 181) and reaches 2,347 code words (017: 1,626), and the text has
  122 routines (017: 90). Same words, same rules, different input from the browser file.
- Not done: a rule that gives a segment with equal words the other segment's routines. None was written (task rule: no
  rule keyed to a segment).

## The browser's 231 routines of 026

| | routines |
|---|---|
| taken (`start_proof` proves the start) | **65**: 62 by "segment symbol list", 3 by "proved walk" |
| of them written as NPL and proved | 64 |
| of them refused by npl-rev | 1: PARRT 146100 (below) |
| not taken: no list name, not reached by the proved walk | 163 |
| not taken: MCTAB entry, page table not proved | 2 |
| left out before any test: the browser routine has no lines | 1 (137666, no name) |

(The json count "browser starts not taken (no list name, not reached by the proved walk)" is 165: it holds the 2
MCTAB starts too.)

## Command

Browser file made fresh (`sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`). Carve:
`<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500` (read only). Exactly as 017-S3SMPIT round 1, with
`--segment 026-S3IMPIT` and its own symbol list: pass A, the walk with pass A's JSON as entries, pass B with
`--walk walk-summary.json --walk-code code`, then the not-reached run. The not-reached run wrote its walk JSON again;
it is byte-equal to walk-summary.json.

## The counts

| | 026-S3IMPIT |
|---|---|
| words equal (our npl + our mac at 032000) | **52,224 of 52,224** |
| npl errors / mac diagnostics | **0 / 0** |
| line check (each line's words) | 8,997 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing / all NPL | **122 / 121 / 1** / 16 |
| pieces / data pieces (named from the symbol list) / joins | 1,499 / 1,377 (1,192) / 36 (122 pieces joined) |
| joins refused, "SUBR line longer than 126 characters" | 5 |
| words as declarations | 46,216 |
| `*` statements (json `star lines`) | 2,508 (2,021 of them a word written as a number) |
| text lines / lines with `=?` | 9,897 / 75 |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| proved walk: code words / entries / symbol-list starts accepted / refused | 2,347 / 71 / 268 / 1,514 |
| full walk: code / data / not reached (code if calls return) | 3,517 / 905 / 46,023 (1,763) |
| number words not reached | 1,431 in 78 runs (walk-not-reached.txt) |

Full walk, the 1,426 refused symbol-list starts by reason: meets a word 676; the called code's returns are not known
379; P set from a register 156; far jump through a cell whose value is not known 114; EXR 57; pointer cell of a reached
JPL I / JMP I 20; JMP target computed 7; reaches a word the proved code reads or writes as data 6; call through a cell
whose value is not known 5; reaches a word its own code reads or writes 3; JPL target computed 3.

## What is not proved

1. **PARRT 146100-147407 (712 words, 65 symbol-list names) is written as words.** npl-rev refuses it: "names: SUBR
   line longer than 126 characters" (src/npl/reverse/nplrev.c: the routine's SUBR line holds all its names, never cut,
   and npl reads at most 126 characters). Open, see "Tool change".
2. Which of 016/017/025/026/065/066 is on page table 1 at a given time is not in the words.
3. Source links: not tried this round.

## Tool change

None kept. Tried and taken back (measured):

- The real sources write a long SUBR name list over several lines, each but the last ended by a comma:
  NDInsight `SINTRAN/NPL-SOURCE-2/NPL/09-CDR2.NPL` line 497 (a listing with addresses, 066720
  `SUBR M8INTERM,...,B4INTERM,` then `B4IINDV,...,BB8INP;`), also 07-SINB-X.NPL 182 and 20-COS-TAD-POF-CODE.NPL 1164.
- A change to npl-rev writing that form was made, with a unit test seen failing first. **Our npl refuses the form**:
  `SUBR AA,BB,` / `CC,DD` gives "ERROR, ILL. ELEM -CC-" (measured on our npl, with and without the `;`). Whether the
  real NPL-1896D takes it is not measured. A fix lies in src/npl/compiler (not in this task's files) or needs a probe
  on the real compiler first, so the change was taken back and the refusal stays.

## Checks at the end

| check | result |
|---|---|
| 026-S3IMPIT: words equal / errors / proved / line check | 52,224 of 52,224 / 0 / 121 of 122 routines / 0 mismatches |
| 006-S3FS, 003-S3CP, 017-S3SMPIT, 044-S3IDPIT (their commands, committed walk JSON) | .npl and .json byte-equal to HEAD, all four |
| probe-set reverse (npl_rev_unit_tests) | 245 all NPL, 181 with `*`, 437 refused of 863; 1,967 MAC lines as NPL, 355 as `*`; 659 checks, 0 failed |
| corpus U41-U45 / J, statements equal (fresh corpus from npl_rev_units_tests, round-27 arguments) | 737 of 3196 / 530 of 3179 |
| fresh Release build, ctest -R 'npl\|mac' </dev/null | see 025-S3IRPIT README (same run) |

## Next (in order)

1. A probe on the real NPL-1896D: does it take a SUBR name list over two lines (the 09-CDR2.NPL form)? If yes, our
   npl gets the form (src/npl/compiler) and npl-rev writes it; PARRT and the 5 refused joins are then tried again.
2. Owner question: should a segment whose words and base equal another's (026 = 017) get that segment's browser
   routines? Today 017 has none.
3. The 1,431 number words not reached (78 runs).

## Round 2: SUBR lists over lines (@ICR), segments with equal words

026-S3IMPIT: PARRT 146100-147407 (65 names) is now proved, its SUBR list written over 8 lines. The 5 refused joins are tried, and the text has 4 @ICR blocks. 026 gets nothing from 017 (the browser files no routine under 017). **026-S3IMPIT.npl is byte-equal to 017-S3SMPIT.npl** apart from the segment name (017 README round 2).

| | before (HEAD) | after |
|---|---|---|
| words equal / npl errors / mac diagnostics | 52,224 / 0 / 0 | 52,224 / 0 / 0 |
| line check: lines / mismatches | 8,997 / 0 | 9,165 / 0 |
| routines / proved / failing / all NPL | 122 / 121 / 1 / 16 | 118 / 118 / 0 / 15 |
| browser starts taken (symbol list / proved walk) | 62 / 3 | 62 / 4 |
| pieces / joins (pieces joined) | 1,499 / 36 (122) | 1,495 / 38 (129) |
| joins refused, SUBR line over 126 characters | 5 | 0 |
| words as declarations | 46,216 | 45,975 |
| star lines | 2,508 | 2,550 |
| text lines | 9,897 | 10,105 |
| number words not reached | 1,431 in 78 runs | 1,441 in 81 runs |

Why routines fall from 122 to 118 and star lines rise: more joins are kept (a join is kept when it is proved and has fewer `*` lines than its parts alone). The counts of the parts change with the new walk, which has one more proved-walk entry. Which join gives which share was not split out.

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

Made again: pass B with the committed walk-summary.json, fresh kb-L07.json (1,017 routines), a fresh Release build. 17 entries of this text were such names (`entries_without_label` in the .json). The text changes only where they stood: the SUBR lists are shorter (a list that no longer needs two lines loses its @ICR/@CR pair). All words still equal. The .json now carries `probe_ops_measured` 50 as the tool writes it.

| check | result |
|---|---|
| words equal, npl errors, line check mismatches | all equal, 0, 0 |
| routines proved | all |
