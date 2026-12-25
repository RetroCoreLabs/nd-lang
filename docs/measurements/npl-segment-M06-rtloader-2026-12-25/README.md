# M06 RT-loader area as one NPL text, 2026-12-25

Goal: the M06 RT-loader area (`(SYSTEM)MACM-AREA:DATA`) as ONE NPL text in address order, made as the K05 and M06
segments were made (`docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`,
`docs/measurements/npl-segment-M06-003-S3CP-2026-12-24/README.md`): same tools, same rules.

**Which compiler and assembler did the proof: nd-lang's own NPL compiler (`src/npl`) and MAC assembler (`src/mac`),
fresh Release build. NOT ND's NPL-1896D and NOT ND's MAC.** ND's tools have not been run on this text yet.

Files: `rtloader-MACM-M-AREA-DATA_rtloader.npl` (the text), `rtloader-MACM-M-AREA-DATA_rtloader.json` (pieces, counts, proof, line check), `rtloader-MACM-M-AREA-DATA_rtloader.symbols.txt` (the image's own symbol
list, tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk
does not reach).

## Which words, and the base (checked from the words)

The carve file `<NDInsight>/tools/sintran-segment-carver/versions/M-VSX-500/resident/MACM-M-AREA-DATA_rtloader.bin` is disk blocks 64-127
(EXTRACTING-RESIDENT-CODE.md section 2), 65,536 words. That document gives the whole file base 030000 (section 4). The
words say the file holds two things, so that base is right for each of them, but not for the file as one image
(65,536 words from 030000 would run past 177777):

| file pages (octal) | disk block | what it is | how it was checked |
|---|---|---|---|
| 0-17 | 100B- | the error messages, seg addr 30000B (release manual ND-860230-6 section 8.1, row "Error Messages", disk addr 100B, 20B pages) | byte-equal to M06's carved `segments/014-S3ERRP.bin` (16,384 words, base 030000). Already made as M06's 014-S3ERRP text; not made again here |
| 37B-77B | 137B-177B | the RT-loader, seg addr 30000B (same table, row "RT-Loader", disk addr 137B, 41B pages) | file pages 37B-56B are word for word M06's `segments/004-S3RTL.bin` pages 0-17B (S3RTL, base 030000 from its segment table record). Pages 57B-67B are not in S3RTL (its pages 20B-35B are zero); pages 70B-77B are zero. RTLO-SYMBOLS has values on pages 14B-77B of the address space (030000 up) and many small values below (constants) |

So the image is file pages 37B-77B (41B pages, 33,792 words) at base **030000**, 030000-131777. md5 of those words:
`64600d803b35a64d9c189dc38a937bae`.

## Tool change (one general rule, test seen failing first)

kernel-match.py `load_images` did not load the RT-loader file at all. Now a `resident/*_rtloader.bin` file gives the
image `rtloader <stem>`: words from file page 37B, 41B pages, base 030000, from the release manual's table (cited in
the code). The key does not start with `resident `, which stays the resident common code under it (segment-walk.py
maps it below the image, as for every segment). `Image` takes an optional first word and word count; nothing was
copied. Test in tools/npl/test_kernel_match.py ("load images: the RT-loader area ..."), seen failing first.

## Command

As the M06 round, segment key `"rtloader MACM-M-AREA-DATA_rtloader"`, carve `<NDInsight>/tools/sintran-segment-carver/versions/M-VSX-500`, browser file
made fresh (`sintran-browser --ndinsight <NDInsight> --version M06`):
segment-symbols.py `--symbols-dir <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/M06 --tables RTLO-SYMBOLS` (the table 004-S3RTL's
meta.json names), pass A (`--join-forward`), the walk with pass A's JSON, pass B (`--walk walk-summary.json --walk-code
code`), the not-reached run. The not-reached run's walk JSON is byte-equal to walk-summary.json. No `--sources`.
Names only from SYMBOLS/M06.

## The counts

| | M06 RT-loader |
|---|---|
| words equal (our npl + our mac at 030000) | **33,792 of 33,792** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 3,344 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **20 / 20 / 0** |
| pieces / data pieces | 352 / 332 |
| `*` statements | 249 |
| gaps / overlaps | 0 / 0 |
| proved walk: symbol-list starts accepted / refused | 21 / 331 |
| number word runs not reached | 2 (walk-not-reached.txt) |

## Twins

None. The three versions' RT-loader words differ (md5: K05 4f9ffd17..., L07 68282d14..., M06 64600d80...), so each
version has its own folder.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Pages 57B-67B of the file (070000-111777) carry no segment table record; their base 030000 + offset rests on the
   manual's one row for the whole RT-loader and on the page-37B match with S3RTL.
3. Proved by our tools only; ND's NPL-1896D and MAC have not compiled this text.
