# 066-S3IIPIT as one NPL text (L07), 2026-12-23

Goal: the L07 segment 066-S3IIPIT ("Image of IPIT") as ONE NPL text in address order, made the way 044-S3IDPIT was
made (`docs/measurements/npl-segment-044-S3IDPIT-2026-12-22/README.md`, round 1) with the rules of 006-S3FS rounds
37-40 and round 2 of 026 (SUBR lists over lines, segments with equal words). No rule was added for this segment. Three
general tool changes were made this round (see "Tool change"); none is keyed to a segment.

Files: `066-S3IIPIT.npl` (the text), `066-S3IIPIT.json` (pieces, counts, proof, line check), `walk-summary.json` (our
walk, segment-walk.py), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the L07 data, and where it comes from

| fact | value | source |
|---|---|---|
| base (load address) | 032000 | carve `segments/066-S3IIPIT.meta.json` `load_address`; NDInsight `SINTRAN/kernel-browser/sintran-L07-system.json` segment 066 `carved_load` and `disk_base` 032000 (`agree: true`) |
| length | 063 pages = 51 = 52,224 words, 032000-177777 | the same meta.json `size`; system json `disk_pages` 51; segment table record below |
| segment table record (027-S3ISGT, segment 066 at word 8 x 066) | `0 0 000115 000063 002223 000111 162000 0` | carved `segments/027-S3ISGT.bin`, read word for word |
| page table / first page | LOGADR 000115: page table 1, first page 015 (= 032000, the meta.json base) | the split of 006-S3FS round 38 (bits 6-11, bits 0-5) |
| MADR / SGSTA | 002223 (= 1171, meta.json `madr_page`, system json `disk_madr` 1171) / 162000 (write permit set) | the record; system json `disk_sgsta` 162000, `write_permit: true`, flags 5OK |
| symbol list | `re/segments-ref/066-S3IIPIT/066-S3IIPIT.symbols.txt` (1,782 lines), SYMBOL-1-LIST | meta.json `symbol_file` |

Page table 1 over 032000-177777 is shared by 016, 017, 025, 026, 065 and 066 (same LOGADR 000115 and length 063 in
the 027-S3ISGT records, read this round for 026, 065 and 066).

## Equal words (measured)

`equal_word_segments` found one pair for this segment: **066-S3IIPIT = 065-S3SIPIT** (the carved .bin files byte for
byte equal, md5 61be6de0..., both base 032000). Not seen in the committed segments before. So 066 also takes the
browser routines filed under 065 (none) and 065 takes 066's 24 (065 README). 065-S3SIPIT.npl equals 066-S3IIPIT.npl
apart from the segment name (`diff` after the name is made the same: 0 lines).

Other byte-equal pairs in the L07 carve (md5 of every .bin, read this round), none with a browser routine:
006/012, 017/026, 020/021, 030/062, 045/054, 046/050, 060/061, 065/066, 100/101, 102/103, 104/105, 106/107, 110/111,
112/113, 114/115, 120/121, 122/123, 124/125, 126/127, 075/077. 075/077 have different bases (120000 / 0), so the
rule does not pair them.

## The browser's 24 routines of 066

| | routines |
|---|---|
| taken (`start_proof`) | **4**, all by "segment symbol list" (032002 ID11, 032005 WT11, 044000, 070321) |
| not taken: no list name, not reached by the proved walk | 20 |

## Command

Browser file made fresh (`sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`, 1,017 routines).
Carve: `<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500` (read only). As 044-S3IDPIT round 1, with
`--segment 066-S3IIPIT` and its own symbol list: pass A, the walk with pass A's JSON as entries, pass B with
`--walk walk-summary.json --walk-code code`, then the not-reached run. The not-reached run wrote its walk JSON again;
it is byte-equal to walk-summary.json. Made with the tools after all three changes below.

## The counts

| | 066-S3IIPIT |
|---|---|
| words equal (our npl + our mac at 032000) | **52,224 of 52,224** |
| npl errors / mac diagnostics | **0 / 0** |
| line check (each line's words) | 7,675 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing / all NPL | **59 / 59 / 0** / 6 |
| pieces / data pieces (named from the symbol list) / joins (pieces joined) | 1,723 / 1,664 (1,408) / 11 (44) |
| joins refused (more `*` lines joined) | 9 |
| words as declarations | 49,240 |
| `*` statements (json `star lines`) | 1,858 (1,673 of them a word written as a number) |
| text lines / lines with `=?` / @ICR blocks | 8,019 / 18 / 0 |
| gaps / overlaps / location lines | 0 / 0 / 0 |
| DO..OD loops | 4 |
| probe_ops_measured | 50 (see "Tool change" 1) |
| proved walk: code words / entries / symbol-list starts accepted / refused / open | 1,084 / 8 / 129 / 1,653 / 10 |
| full walk: code / data / not reached / code if calls return | 1,488 / 209 / 50,523 / 4 |
| number words not reached | 1,618 in 44 runs (walk-not-reached.txt) |

## What is not proved

1. The 20 browser starts not taken: no list name and not reached by the proved walk.
2. Which of 016/017/025/026/065/066 is on page table 1 at a given time is not in the words.
3. Source links: not tried this round.

## Tool change (this round, general, each with a test seen failing first)

1. **probe_ops counts operation codes only** (tools/npl/disk-reverse.py `probe_ops`). "Constants are identical to
   instructions except for not having an operation code as the first element of the expression" (NDInsight
   Reference-Manuals, ND-60.096.01 MAC User's Guide section 3.2.2.5). A probe line holding a bare name (TTIFI in the
   PK probes of e7638520c, SPOP in FW01) is a constant word, not an instruction. probe_ops now keeps a line's first
   word only when it is one of our mac's permanent symbols (`mac --grammar`). Measured: HEAD's rule gave 59 with the
   PK probes, 9 of them names (DLIST, FCCLD, FCCLE, SPOP, TRPEL, TTIFI, XNINE, XPOP, XTEN); now 50. The count was 58
   in the committed json files and 8 of those 58 were names already. Test test_disk_reverse.py "probe_ops: operation
   codes only" failed first (TypeError: the old function had no opcode argument).
2. **entry_table_starts on an image with no segment number** (the resident common code). It read the segment number
   from the name's first three characters and stopped with ValueError on "resident SINTRAN-DATA_commoncode". An image
   with no number has no segment table record, so every MCTAB slot is refused, with that reason. Test
   "entry_table_starts: an image that is no numbered segment takes no slot" failed first.
3. **piece_name refuses names of npl-rev's DISP form** (D3, DM22, DD6, TD4, Q1, QD3, QT5, ED2, ET2, E5; nplrev.c
   `disp_name` and its callers), and leaves them out before choosing among several names at one address. L07 resident
   000020-000022 are D1, D2, D3 in the symbol list; INTEGER D3:=42645 and then a SUBR's "DISP 3; INTEGER D3; PSID"
   gave ERROR IN DECL -D3- in our npl (161 errors in the resident text). The first form of the rule counted those
   names as candidates and changed 003-S3CP and 006-S3FS (DBCOU and E2 share 177776, 5MSFL and E1 177777: the choice
   became None); measured on the regenerated texts, then fixed. Tests "piece_name: a name of npl-rev's DISP form names
   no piece" (failed first) and "piece_name: a name of the DISP form does not stop another name at the same address".

## Checks at the end

See the 065-S3SIPIT README, section "Checks at the end" (one run for all segments of this round).

## Round 2026-12-23b: SUBR names that label no line; the .json made again

Tool change (disk-reverse.py, `unlabelled_entries`): a symbol-list name inside a routine piece is a SUBR name only when it labels a line of the routine's own text. When the word it names became a word our npl writes itself (a pool word after EXIT, a word of an INTEGER ARRAY), the routine is proved again without that name, and the other routines write the address as any address with no label. Found on the resident common code: RTREF 004007, LAMIH 004376 and SYLDT 004377 were SUBR names with no label, and 7 literals naming them assembled to 0 with no npl error. Also `file_stem`: the .npl and .json file names take the segment key with a blank as '-'. Tests: three new cases in test_disk_reverse.py, seen failing (3 failed) with the two functions taken out, passing with them.

Made again: pass B with the committed walk-summary.json, fresh kb-L07.json (1,017 routines), a fresh Release build. 3 entries of this text were such names (`entries_without_label` in the .json). The text changes only where they stood: the SUBR lists are shorter (a list that no longer needs two lines loses its @ICR/@CR pair). All words still equal. The .json now carries `probe_ops_measured` 50 as the tool writes it.

| check | result |
|---|---|
| words equal, npl errors, line check mismatches | all equal, 0, 0 |
| routines proved | all |
