# M06 122-S3SPWRS as one NPL text, 2026-12-24 (round 1)

Goal: the M06 segment 122-S3SPWRS as ONE NPL text in address order, made as the K05 segments
(`docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`), with the same tools and rules. Overview of all M06
images, the placement check and the command: `docs/measurements/npl-segment-M06-003-S3CP-2026-12-24/README.md`. The carve file is `122-S3SEVMS` (a name borrowed from L07); the pack's own segment table names it S3SPWRS, so the folder takes the pack's name.

Files: `122-S3SEVMS.npl` (the text), `122-S3SEVMS.json` (pieces, counts, proof, line check), `122-S3SEVMS.symbols.txt` (the image's own symbol
list, tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the M06 data

| fact | value | source |
|---|---|---|
| base | 030000 | carve `segments/122-S3SEVMS.meta.json` load_address; the 027-S3ISGT record (below); system json `disk_base` 030000 (`agree: true`) |
| length | 53248 words, 030000-177777 | the .bin size |
| segment table record (027-S3ISGT) | `000000 000000 001114 000064 001663 000111 162000 000000` | carved `segments/027-S3ISGT.bin` |
| symbol list | 1877 addresses, SYMBOL-1-LIST | `SINTRAN/NPL-SOURCE/SYMBOLS/M06` |

## Equal words (measured)

Twin, not made again: 123-S3IEVMS (pack name S3IPWRS) has the same bytes (md5) and the same base.

## The counts

| | 122-S3SPWRS |
|---|---|
| words equal | **53248 of 53248** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 7158 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **34 / 34 / 0** |
| pieces / data pieces | 1842 / 1808 |
| `*` statements | 1167 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused | 0 / 70 / 1807 |
| number word runs not reached | 40 (walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Which segment is on its page table at a given time is not in the words.
3. Source links: not tried (no `--sources`, overview README).
