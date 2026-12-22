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
