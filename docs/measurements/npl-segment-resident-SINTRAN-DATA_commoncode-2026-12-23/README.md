# Resident common code (SINTRAN-DATA_commoncode) as one NPL text (L07), 2026-12-23 - EQUAL (round 2)

Goal: the L07 resident common code as ONE NPL text, made as 044-S3IDPIT round 1. **The text is not equal: 7 words
differ.** It stays open (below). The general tool changes made for this image (entry_table_starts, piece_name) are in
the 066-S3IIPIT README, section "Tool change".

Files (round 2 names): `resident-SINTRAN-DATA_commoncode.npl`, `resident-SINTRAN-DATA_commoncode.json`, `walk-summary.json`,
`walk-not-reached.txt`. The space in the names comes from the image's key in kernel-match.py `load_images`
("resident " + the file stem), which `--segment` takes as it is.

## What the tools take from the L07 data

| fact | value | source |
|---|---|---|
| base | 000000 | kernel-match.py `load_images` (base 0, NDInsight `tools/sintran-segment-carver/EXTRACTING-RESIDENT-CODE.md` section 4); `re/segments-ref/SINTRAN-DATA_commoncode/SINTRAN-DATA_commoncode.meta.md` "Load base (octal): 0B" |
| length | 64,512 words, 000000-175777 | the same meta.md; the .bin size |
| segment table record | none: the common code is not a segment of 027-S3ISGT, so no MCTAB slot is taken (entry_table_starts, change 2) | |
| symbol list | `re/segments-ref/SINTRAN-DATA_commoncode/SINTRAN-DATA_commoncode.symbols.txt` (6,764 lines), SYMBOL-1-LIST and SYMBOL-2-LIST | its meta.md |
| browser routines | 200 filed as "resident SINTRAN-DATA_commoncode" (186 with lines) | fresh kb-L07.json |

## Command

As 044-S3IDPIT round 1 with `--segment "resident SINTRAN-DATA_commoncode"` and the symbol list above. The not-reached
run's walk JSON is byte-equal to walk-summary.json.

## The counts

| | resident |
|---|---|
| words equal | **64,505 of 64,512, 7 differ** |
| npl errors / mac diagnostics | 0 / 0 |
| line check | 14,131 lines, 0 words in no line, **7 mismatches** (the same 7 words) |
| routines / proved / failing | 358 / 358 / 0 (each routine proved alone) |
| pieces / `*` lines | 5,876 / 2,430 |
| number words not reached | 76 runs (walk-not-reached.txt) |

## The 7 words (open)

| address | carve | ours |
|---|---|---|
| 005001, 015411, 017335, 020712, 022475 | 004007 | 000000 |
| 015413 | 004376 | 000000 |
| 021035 | 004377 | 000000 |

Each is a literal pool word after a routine's RBUS, the address of a name: 004007 RTREF, 004376 LAMIH, 004377 SYLDT
(symbol list lines 644, 799, 800). Read in the text: the routine at 003775 is written
`SUBR SPOP,NCLEA,K5LOC,SERVP,LOADI,BACKG,MTOR,RTREF` (line 1204), but no line of its body has the label RTREF: the
word at 004007 (147421, the carve) is the pool word our npl writes after EXIT for `*ADD I (147421`. Other routines
write `*LDX I (RTREF` (lines 1702, 4519, 4557, 4878, 5169, 5194, 5853), and those pool words assemble to 0. LAMIH
and SYLDT (`*ADD I (LAMIH`, `*ADD I (SYLDT`) look like the same case: GUESS, NOT VALIDATED (their SUBRs were not read).

The cause in the tools is a GUESS, NOT VALIDATED: `inner_entry_names` (disk-reverse.py) makes a list name inside a
routine piece a SUBR name; when npl-rev then writes that word as a literal in the pool, the name is in the SUBR list
with no label, and the literals naming it get 0, with no npl error. Not fixed this round (time cap).

## Next

1. Validate the cause above for RTREF, LAMIH and SYLDT; fix it as a general rule (an entry name must label a line of
   the routine's text, or the literals stay numbers), with a test seen failing first.

## Round 2: the 7 words fixed, file names without a blank (2026-12-23)

Tool change (disk-reverse.py, `unlabelled_entries`): a symbol-list name inside a routine piece is a SUBR name only when it labels a line of the routine's own text. When the word it names became a word our npl writes itself (a pool word after EXIT, a word of an INTEGER ARRAY), the routine is proved again without that name, and the other routines write the address as any address with no label. Found on the resident common code: RTREF 004007, LAMIH 004376 and SYLDT 004377 were SUBR names with no label, and 7 literals naming them assembled to 0 with no npl error. Also `file_stem`: the .npl and .json file names take the segment key with a blank as '-'. Tests: three new cases in test_disk_reverse.py, seen failing (3 failed) with the two functions taken out, passing with them.

Cause, validated in the round-1 text: SUBR SPOP,...,RTREF (line 1204) with no line labelled RTREF, the word at 004007 being the pool word of `*ADD I (147421`; LAMIH and SYLDT stood in the SUBR list of RRPOO,... (lines 1411-1412) inside `INTEGER ARRAY MAXOP:=(...)` and `INTEGER ARRAY DSKTY:=(...)`, so they labelled no line either. The GUESS of round 1 (inner_entry_names) holds: it took the names from the symbol list and nothing checked that the text kept the label.

The fix drops 305 such names in 57 routines of this text (RTREF, LAMIH and SYLDT among them). The text changes in the SUBR lists and where a freed name now lets a literal or a declaration take a name.

Command: as round 1 (pass A, the walk, pass B, the not-reached run with pass A's .json as entries). The walk JSON is byte-equal to the committed walk-summary.json; the not-reached run's walk JSON is byte-equal to it too. The old files with a blank in their names were deleted; the new ones are made by the tool.

| | round 1 | round 2 |
|---|---|---|
| words equal | 64,505 of 64,512 | **64,512 of 64,512** |
| npl errors / mac diagnostics | 0 / 0 | 0 / 0 |
| line check | 14,131 lines, 7 mismatches | **14,159 lines, 0 words in no line, 0 mismatches** |
| routines / proved / failing | 358 / 358 / 0 | 358 / 358 / 0 |
| pieces / `*` lines | 5,876 / 2,430 | 5,876 / 2,268 |
| number words not reached | 76 runs | 76 runs |

The section "The 7 words (open)" and "Next" above are done by this round.

## Round 3: list names with two addresses get no name (rule from the K05 resident)

Tool change (disk-reverse.py, `drop_names_with_two_addresses`): a name that SYMBOL-1-LIST and SYMBOL-2-LIST give two
different addresses names neither address, because nothing in the list says which one is right. Found on the K05
resident (DOUBLE DEF and ILL. ELEM. there). Here it drops three names: MINBT 055110/146345, MSTOR 062400/074577 and
ST 000007/172000. The .json lists them under "list names with two addresses (no name at either)".

What changed in this text, regenerated with pass B and the committed walk-summary.json: the word at 000007 is now
named ZPREG (the other list name at that address); the words at 055110, 062400 and 074577 join the data piece before
them, so the made D-names after them move by 3 (for example D0746 is now D0743). 4,335 diff lines, 5,873 pieces (was
5,876), 5,515 data pieces (was 5,518).

| check | result |
|---|---|
| words equal | 64,512 of 64,512 |
| npl errors | 0 |
| mac diagnostics | 0 |
| routines proved | 358 of 358 |
| line check | 14,156 lines, 0 mismatches |
