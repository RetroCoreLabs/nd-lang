# 044-S3IDPIT as one NPL text (L07), 2026-12-22

Goal: the L07 segment 044-S3IDPIT ("Image of DPIT") as ONE NPL text in address order, made the way 017-S3SMPIT was
made (`docs/measurements/npl-segment-017-S3SMPIT-2026-12-22/README.md`, round 1) with the rules of 006-S3FS rounds
37-40: proved starts only; code only where the proved walk reaches it; no pointer-cell values; every constant as its
full 16-bit word; data as the real source writes it. No rule was added for this segment and no tool was changed: every
tool ran on 044-S3IDPIT without a failure.

Files: `044-S3IDPIT.npl` (the text), `044-S3IDPIT.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach: none, the file is one empty line).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 004000 | carve `segments/044-S3IDPIT.meta.json` `load_address`; NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json` segment 044 `carved_load` and `disk_base` 004000 (`agree: true`) |
| length | 055 pages = 45 = 46,080 words, 004000-135777 | the same meta.json `size`; system json `disk_pages` 45; segment table record below |
| segment table record (027-S3ISGT, segment 044 at word 8 x 044) | `0 0 000102 000055 001773 000111 162000 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 000102: page table 1, first page 02 (= 004000, the meta.json base) | the split of 006-S3FS round 38 (bits 6-11, bits 0-5) |
| MADR / SGSTA | 001773 (= 1019, meta.json `madr_page`, system json `disk_madr`) / 162000 (write permit set) | the record; system json `disk_sgsta` 162000, `write_permit: true` |
| symbol list | `re/segments-ref/044-S3IDPIT/044-S3IDPIT.symbols.txt` (2,008 lines), made from SYMBOL-1-LIST only | its meta.md ("Symbol table(s): SYMBOL-1-LIST.SYMB.TXT"); meta.json `symbol_file` |
| what the segment holds | the system json names 044-S3IDPIT as `device_tables_segment`, device tables at 004327, and the RT records at 004020-004323 | system json `sources` |

**Page table 1 is shared.** In the same segment table image 053-S3SDPIT ("Save of DPIT") has the same LOGADR 000102 and
length 055, and many other segments use page table 1 over parts of 004000-135777 (002, 011, 012, 013, 016, 017, 024,
025, 026, 027, 037, ... read from the same table). No MCTAB start is counted here: the browser gives this segment no
routine (below).

## Duplicate check (measured)

The carved 044-S3IDPIT.bin was compared word by word with every carved segment .bin of the same size. Only
053-S3SDPIT.bin has 46,080 words; **15 words differ**, the other 46,065 are equal. The 15 (044 / 053):

| address | 044 | 053 | | address | 044 | 053 |
|---|---|---|---|---|---|---|
| 004003 | 000001 | 000000 | | 015011 | 004216 | 000000 |
| 004111 | 164000 | 000000 | | 015013 | 014773 | 000000 |
| 004156 | 000000 | 177777 | | 015022 | 000002 | 000000 |
| 013560 | 000137 | 000000 | | 015023 | 000040 | 000000 |
| 014774 | 000002 | 000000 | | 015032 | 000136 | 000000 |
| 014775 | 000030 | 000000 | | 015037 | 004214 | 000000 |
| 015004 | 000135 | 000000 | | 015041 | 015021 | 000000 |
| 125657 | 000001 | 000000 | | | | |

So 044 is not word for word another segment (017 was word for word 026). No rule was written for it.

**Browser.** The fresh L07 browser file holds 1,017 routines: 303 under 025-S3IRPIT, 240 under 006-S3FS, 231 under
026-S3IMPIT, 200 resident, 24 under 066-S3IIPIT, 17 under 050-S3I5PIT, 2 with no segment. **None is under 044-S3IDPIT
or 053-S3SDPIT.** 945 of them start inside 004000-135777, filed under 025, 006, 026, 066, 050 and resident; none of them
carries page table number 1 (the browser's `page_table_number` values there are 4, 5, 10, 12, 15 or none).

## Command

Browser file made fresh (`sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`). Carve:
`<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500` (read only). As 017-S3SMPIT round 1:

    # pass A
    python3 -I tools/npl/disk-reverse.py --npl <build>/npl --mac <build>/src/mac/mac --npl-rev <build>/npl-rev \
      --kb kb-L07.json --carve <carve> --segment 044-S3IDPIT \
      --symbols <carve>/re/segments-ref/044-S3IDPIT/044-S3IDPIT.symbols.txt --join-forward --sources <NDInsight>/SINTRAN \
      --work <work-a> --out-dir <a>
    # the walk
    python3 -I tools/npl/segment-walk.py --mac <build>/src/mac/mac --kb kb-L07.json --carve <carve> \
      --segment 044-S3IDPIT --symbols <same> --entries <a>/044-S3IDPIT.json -o walk-summary.json
    # pass B: as pass A plus --walk walk-summary.json --walk-code code, out to this folder
    # not reached: the walk command plus --not-reached 044-S3IDPIT.npl --npl <build>/npl --not-reached-out walk-not-reached.txt

The not-reached run wrote its walk JSON again; it is byte-equal to walk-summary.json. Pass A and pass B give the same
counts: the walk proves no code, so `--walk` changes nothing.

## The counts

| | 044-S3IDPIT |
|---|---|
| words equal (our npl + our mac at 004000) | **46,080 of 46,080** |
| npl errors / mac diagnostics | **0 / 0** |
| line check (each line's words) | 5,094 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing / all NPL | **0 / 0 / 0** / 0 (no routine: nothing to prove) |
| pieces / data pieces (named from the symbol list) / joins | 2,009 / 2,009 (1,679) / 0 |
| words as declarations | 46,080 (all) |
| `*` statements (json `star lines`) | 0 |
| text lines / lines with `=?` / data lines with `:=` / of them INTEGER ARRAY | 5,094 / 0 / 5,094 / 4,489 |
| lines with a minus sign before a number | 0 |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| browser routines of the segment / browser starts taken / not taken | 0 / 0 / 0 |
| start rules (`start_proofs`) | none used |
| proved walk: code words / entries / symbol-list starts accepted / refused | 0 / 0 / 0 / 2,008 |
| full walk: code / data / not reached | 0 / 0 / 46,080 |
| number words not reached | 0 (every word is a declaration, none is a number line in code) |

## What is not proved

1. **The symbol-list starts.** The list is SYMBOL-1-LIST, which holds names of every segment on page table 1. An address
   in it is a GUESS as an entry, kept only when its own walk is clean. All 2,008 are refused:

   | refusal (full walk) | starts |
   |---|---|
   | meets a word (`the walk meets N: the word N`, as 004000: 000000) | 1,996 |
   | call through a cell whose value is not known | 5 |
   | JMP target computed at run time (,X or ,B) | 4 |
   | JPL target computed at run time (,X or ,B) | 3 |

   That the segment holds no code at all is a GUESS, NOT VALIDATED: the walk shows only that no start is proved. The
   system json's naming of the device tables and RT records here (above) agrees with a data segment but was not
   checked word by word against those tables this round.
2. **Page table 1 while 044 runs.** Which of the segments on page table 1 is mapped at a given time is not in the words.
3. **The 15 words that differ from 053-S3SDPIT.** What writes them (044 is the image, 053 the save copy) was not looked
   at.
4. **Source links.** Not tried this round.

## Tool change

None. No tool failed on this segment.

## Checks at the end

| check | result |
|---|---|
| 044-S3IDPIT: words equal / errors / proved / line check | 46,080 of 46,080 / 0 / no routines / 0 mismatches |
| 006-S3FS (round-40 command, committed walk JSON) | 006-S3FS.npl and 006-S3FS.json byte-equal to HEAD |
| 003-S3CP (round-13 command, committed walk JSON) | 003-S3CP.npl and 003-S3CP.json byte-equal to HEAD |
| 017-S3SMPIT (round-1 command, committed walk JSON) | 017-S3SMPIT.npl and 017-S3SMPIT.json byte-equal to HEAD |
| probe-set reverse (npl_rev_unit_tests) | 245 all NPL, 181 with `*`, 437 refused of 863; 1,967 MAC lines as NPL, 355 as `*`; 659 checks, 0 failed (as round 40) |
| corpus U41-U45 / J, statements equal (fresh corpus from npl_rev_units_tests, round-27 arguments) | 737 of 3196 / 530 of 3179 (as round 40) |
| fresh Release build /tmp/s44-build-x3k8, ctest -R 'npl\|mac' </dev/null | 14 of 14 ("100% tests passed, 0 tests failed out of 14"); the folder was deleted afterwards |

## Next (in order)

1. Check the data reading: compare the device tables at 004327 and the RT records at 004020-004323 (system json) with
   the declarations of this text, name by name.
2. The 15 words where 044 and 053-S3SDPIT differ: find what writes them.
3. A proof of which segment is on page table 1 when 004000-135777 is used.

## Round 2: SUBR lists over lines (@ICR), segments with equal words

044-S3IDPIT: 044-S3IDPIT.npl byte-equal to HEAD; 044-S3IDPIT.json differs only by the new empty key. All counts as round 1 (46,080 words equal, 0 errors, line check 0).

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
