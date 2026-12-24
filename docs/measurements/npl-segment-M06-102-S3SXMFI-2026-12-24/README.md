# M06 102-S3SXMFI as one NPL text, 2026-12-24 (round 1)

Goal: the M06 segment 102-S3SXMFI as ONE NPL text in address order, made as the K05 segments
(`docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`), with the same tools and rules. Overview of all M06
images, the placement check and the command: `docs/measurements/npl-segment-M06-003-S3CP-2026-12-24/README.md`.

Files: `102-S3SXMFI.npl` (the text), `102-S3SXMFI.json` (pieces, counts, proof, line check), `102-S3SXMFI.symbols.txt` (the image's own symbol
list, tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the M06 data

| fact | value | source |
|---|---|---|
| base | 000000 | carve `segments/102-S3SXMFI.meta.json` load_address; the 027-S3ISGT record (below); system json `disk_base` 000000 (`agree: true`) |
| length | 55296 words, 000000-153777 | the .bin size |
| segment table record (027-S3ISGT) | `000000 000000 000100 000066 001137 000111 162000 000000` | carved `segments/027-S3ISGT.bin` |
| symbol list | 2890 addresses, SYMBOL-1-LIST | `SINTRAN/NPL-SOURCE/SYMBOLS/M06` |

## Equal words (measured)

Twin, not made again: 103-S3XMFI has the same bytes (md5) and the same base.

## The counts

| | 102-S3SXMFI |
|---|---|
| words equal | **55296 of 55296** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 7005 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **1 / 1 / 0** |
| pieces / data pieces | 2890 / 2889 |
| `*` statements | 451 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused | 0 / 2 / 2888 |
| number word runs not reached | 2 (walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Which segment is on its page table at a given time is not in the words.
3. Source links: not tried (no `--sources`, overview README).
