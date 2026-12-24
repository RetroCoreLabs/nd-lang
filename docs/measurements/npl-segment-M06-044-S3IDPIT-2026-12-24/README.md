# M06 044-S3IDPIT as one NPL text, 2026-12-24 (round 1)

Goal: the M06 segment 044-S3IDPIT as ONE NPL text in address order, made as the K05 segments
(`docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`), with the same tools and rules. Overview of all M06
images, the placement check and the command: `docs/measurements/npl-segment-M06-003-S3CP-2026-12-24/README.md`.

Files: `044-S3IDPIT.npl` (the text), `044-S3IDPIT.json` (pieces, counts, proof, line check), `044-S3IDPIT.symbols.txt` (the image's own symbol
list, tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the M06 data

| fact | value | source |
|---|---|---|
| base | 004000 | carve `segments/044-S3IDPIT.meta.json` load_address; the 027-S3ISGT record (below); system json `disk_base` 004000 (`agree: true`) |
| length | 46080 words, 004000-135777 | the .bin size |
| segment table record (027-S3ISGT) | `000000 000000 000102 000055 002037 000111 162000 000000` | carved `segments/027-S3ISGT.bin` |
| symbol list | 2085 addresses, SYMBOL-1-LIST | `SINTRAN/NPL-SOURCE/SYMBOLS/M06` |

## Equal words (measured)

None: no other M06 .bin has the same bytes and base (md5 of every .bin).

## The counts

| | 044-S3IDPIT |
|---|---|
| words equal | **46080 of 46080** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 5126 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **0 / 0 / 0** |
| pieces / data pieces | 2086 / 2086 |
| `*` statements | 0 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused | 0 / 0 / 2085 |
| number word runs not reached | 0 (walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Which segment is on its page table at a given time is not in the words.
3. Source links: not tried (no `--sources`, overview README).
