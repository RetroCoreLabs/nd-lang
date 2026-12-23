# 017-S3SMPIT as one NPL text (L07), 2026-12-22

Goal: the L07 segment 017-S3SMPIT ("Save of MPIT", the save copy of the monitor-call page table segment) as ONE NPL
text in address order, made the way 003-S3CP was made (`docs/measurements/npl-segment-003-S3CP-2026-12-22/README.md`,
rounds 1-13) with the rules of 006-S3FS rounds 33-40: proved starts only; code only where the proved walk reaches it;
no pointer-cell values; every constant as its full 16-bit word; data as the real source writes it. No rule was added
for this segment and no tool was changed: every tool ran on 017-S3SMPIT without a failure.

Files: `017-S3SMPIT.npl` (the text), `017-S3SMPIT.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 032000 | carve `segments/017-S3SMPIT.meta.json` `load_address` (read by kernel-match.py `load_images`) |
| length | 063 pages = 51 = 52,224 words, 032000-177777 | the same meta.json `size`; segment table record below |
| segment table record (027-S3ISGT, segment 017 at word 8 x 017) | `0 0 000115 000063 000246 000111 162000 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 000115: page table 1, first page 015 (= 032000, the meta.json base) | the split of 006-S3FS round 38 (bits 6-11, bits 0-5) |
| MADR / SGSTA | 000246 (= 166, meta.json `madr_page`) / 162000 (bit 15, write permit, set) | the record; `segfil0` in the meta.json |
| symbol list | `re/segments-ref/017-S3SMPIT/017-S3SMPIT.symbols.txt`, made from SYMBOL-1-LIST only | its meta.md ("Symbol table(s): SYMBOL-1-LIST.SYMB.TXT"); meta.json `symbol_file` |

**Page table 1 is shared.** In the same segment table image the segments 016, 017, 025, 026, 065 and 066 all have
LOGADR 000115 and length 063, so 032000-177777 on page table 1 (and many other segments use page table 1 lower down).
So an MCTAB slot over these addresses can never pass the "segment alone there" test of `entry_table_starts` (006-S3FS
round 38). No MCTAB start is counted here: the browser gives this segment no routine to test (below).

**017 is word for word 026-S3IMPIT.** All 52,224 words of the carved 017-S3SMPIT.bin equal those of 026-S3IMPIT.bin
("Image of MPIT"), 0 differ (025-S3IRPIT and 016-S3SRPIT differ in 41,727 and 41,716 words). Measured with a byte
compare of the two .bin files.

**They are two separate copies on the disk.** NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json`, from the
pack's segment table: 017 S3SMPIT has disk_madr 166, 026 S3IMPIT disk_madr 1120; both 51 pages, base 032000, SGSTA
162000, flags 5OK. So 017 stays a segment of its own. Because the words and the base are equal (the byte compare, not
the carver's "Save"/"Image" labels), a text or a routine start proved for one holds for the other word for word.
016-S3SRPIT and 025-S3IRPIT are NOT equal: a byte compare finds 178 bytes that differ.

## Command

Browser file made fresh (`sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`). Carve:
`<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500` (read only). As 003-S3CP: pass A (no walk) gives the walk
its entries, then the walk, then pass B, then the not-reached run:

    # pass A
    python3 -I tools/npl/disk-reverse.py --npl <build>/npl --mac <build>/src/mac/mac --npl-rev <build>/npl-rev \
      --kb kb-L07.json --carve <carve> --segment 017-S3SMPIT \
      --symbols <carve>/re/segments-ref/017-S3SMPIT/017-S3SMPIT.symbols.txt --join-forward --sources <NDInsight>/SINTRAN \
      --work <work-a> --out-dir <a>
    # the walk
    python3 -I tools/npl/segment-walk.py --mac <build>/src/mac/mac --kb kb-L07.json --carve <carve> \
      --segment 017-S3SMPIT --symbols <same> --entries <a>/017-S3SMPIT.json -o walk-summary.json
    # pass B: as pass A plus --walk walk-summary.json --walk-code code, out to this folder
    # not reached: the walk command plus --not-reached 017-S3SMPIT.npl --npl <build>/npl --not-reached-out walk-not-reached.txt

The not-reached run wrote its walk JSON again; it is byte-equal to walk-summary.json.

## The counts

| | 017-S3SMPIT |
|---|---|
| words equal (our npl + our mac at 032000) | **52,224 of 52,224** |
| npl errors / mac diagnostics | **0 / 0** |
| line check (each line's words) | 7,626 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing / all NPL | **90 / 90 / 0** / 15 |
| pieces / data pieces (named from the symbol list) / joins | 1,723 / 1,633 (1,374) / 25 (85 pieces joined) |
| words as declarations | 49,055 |
| `*` statements (json `star lines`) | 1,481 (1,179 of them a word written as a number) |
| text lines / lines with `=?` / data lines with `:=` / of them INTEGER ARRAY | 8,115 / 36 / 5,365 / 4,651 |
| lines with a minus sign before a number | 100: shift counts (`A SHZ -10`) and MAC operand fields in `*` lines (`*LDT *-122`, `*LDA I ,B ,X -11`), the two kinds 006-S3FS round 39 keeps |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| browser routines of the segment / browser starts taken / not taken | 0 / 0 / 0 |
| start rules (`start_proofs`) | none used: every routine comes from `walk_entry_candidate`, which needs a word of the proved walk |
| proved walk: code words / entries / symbol-list starts accepted / refused | 1,626 / 0 / 181 / 1,601 |
| full walk: code / data / not reached (code if calls return) | 2,105 / 325 / 49,705 (89) |
| full walk: symbol-list starts accepted / refused | 233 / 1,549 of 1,782 |
| number words not reached | 1,177 in 37 runs (walk-not-reached.txt) |

## What is not proved

1. **No browser routine.** The L07 browser file holds 1,017 routines; it puts 231 at these addresses under 026-S3IMPIT
   and none under 017-S3SMPIT. `whole_segment` takes browser routines only of the segment named, so this text has
   none. That the routines of 026 are routines of 017 too would follow from the equal words only if the same rules
   prove them here; a rule that takes another segment's routines for a segment with equal words was not written.
   **Open, for the owner** (Next 1).
2. **The symbol-list starts.** The list is SYMBOL-1-LIST, which holds names of every segment on these addresses
   (page table 1 is shared by six segments, above). An address in it is a GUESS as an entry, kept only when its own
   walk is clean (no stop, no open path). Of 1,782 the full walk refuses 1,549:

   | refusal (full walk) | starts |
   |---|---|
   | meets a word (mostly 000000) | 729 |
   | the called code's returns are not known | 421 |
   | P set from a register (COPY SA DP ...) | 185 |
   | far jump through a cell whose value is not known | 117 |
   | EXR runs an instruction held in a register | 58 |
   | JMP target computed at run time | 12 |
   | reaches a word the proved code, or its own code, reads or writes as data | 15 |
   | call through a cell whose value is not known / pointer cell of a reached JPL I or JMP I / JPL target computed | 12 |

3. **Page table 1 while 017 runs.** 017 is the save copy ("Save of MPIT"); the segment table says where it is placed,
   not when it is mapped. Which of 016/017/025/026/065/066 is on page table 1 at a given time is not in the words.
4. **Source links.** Not tried this round (the kernel-match run of 003-S3CP round 1 was not repeated).

## Tool change

None. No tool failed on this segment.

## Checks at the end

| check | result |
|---|---|
| 017-S3SMPIT: words equal / errors / proved / line check | 52,224 of 52,224 / 0 / 90 of 90 routines / 0 mismatches |
| 006-S3FS (round-40 command, committed walk JSON) | 006-S3FS.npl and 006-S3FS.json byte-equal to HEAD |
| 003-S3CP (round-13 command, committed walk JSON) | 003-S3CP.npl and 003-S3CP.json byte-equal to HEAD |
| probe-set reverse (npl_rev_unit_tests) | 245 all NPL, 181 with `*`, 437 refused of 863; 659 checks, 0 failed (as round 40) |
| corpus U41-U45 / J, statements equal (fresh corpus from npl_rev_units_tests, round-27 arguments) | 737 of 3196 / 530 of 3179 (as round 40) |
| fresh Release build /tmp/s17-build-k4q9, ctest -R 'npl\|mac' </dev/null | 14 of 14 ("100% tests passed, 0 tests failed out of 14"); the folder was deleted afterwards |

## Next (in order)

1. 026-S3IMPIT: generate it the same way. Its text must equal this one (equal words, equal base); the browser's 231
   starts filed under 026 then hold for 017 by the byte compare, each still taken only through `start_proof`.
2. A proof of which segment is on page table 1 when the code at 032000-177777 runs (the six segments above).
3. The 1,177 number words not reached (37 runs): read each run's reason in walk-not-reached.txt.
4. Source links: the kernel match against the 142 real NPL sources, as 003-S3CP round 1.

## Round 2: the browser routines of 026-S3IMPIT (equal words), SUBR lists over lines

017-S3SMPIT now takes the 231 browser routines filed under 026-S3IMPIT (rule 2); 66 pass `start_proof` (62 symbol list, 4 proved walk). **017-S3SMPIT.npl is byte-equal to 026-S3IMPIT.npl** after `sed s/017-S3SMPIT/026-S3IMPIT/`, and so is walk-summary.json. walk-not-reached.txt is byte-equal as it stands. The .json differs in one line only, the new key, which names the other segment.

| | before (HEAD) | after |
|---|---|---|
| words equal / npl errors / mac diagnostics | 52,224 / 0 / 0 | 52,224 / 0 / 0 |
| line check: lines / mismatches | 7,626 / 0 | 9,165 / 0 |
| routines / proved / failing / all NPL | 90 / 90 / 0 / 15 | 118 / 118 / 0 / 15 |
| browser starts taken / not taken | 0 / 0 | 66 / 164 |
| pieces / joins (pieces joined) | 1,723 / 25 (85) | 1,495 / 38 (129) |
| words as declarations | 49,055 | 45,975 |
| star lines | 1,481 | 2,550 |
| text lines | 8,114 | 10,105 |
| number words not reached | 1,177 in 37 runs | 1,441 in 81 runs |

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
