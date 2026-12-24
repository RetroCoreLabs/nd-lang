# M06 004-S3RTL as one NPL text, 2026-12-24 (round 1)

Goal: the M06 segment 004-S3RTL as ONE NPL text in address order, made as the K05 segments
(`docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`), with the same tools and rules. Overview of all M06
images, the placement check and the command: `docs/measurements/npl-segment-M06-003-S3CP-2026-12-24/README.md`.

Files: `004-S3RTL.npl` (the text), `004-S3RTL.json` (pieces, counts, proof, line check), `004-S3RTL.symbols.txt` (the image's own symbol
list, tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the M06 data

| fact | value | source |
|---|---|---|
| base | 030000 | carve `segments/004-S3RTL.meta.json` load_address; the 027-S3ISGT record (below); system json `disk_base` 030000 (`agree: true`) |
| length | 30720 words, 030000-123777 | the .bin size |
| segment table record (027-S3ISGT) | `000000 000000 001114 000036 003774 000111 062000 000000` | carved `segments/027-S3ISGT.bin` |
| symbol list | 352 addresses, RTLO-SYMBOLS | `SINTRAN/NPL-SOURCE/SYMBOLS/M06` |

## Equal words (measured)

None: no other M06 .bin has the same bytes and base (md5 of every .bin).

## The counts

| | 004-S3RTL |
|---|---|
| words equal | **30720 of 30720** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 3087 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **20 / 20 / 0** |
| pieces / data pieces | 351 / 331 |
| `*` statements | 249 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused | 0 / 21 / 331 |
| number word runs not reached | 2 (walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Which segment is on its page table at a given time is not in the words.
3. Source links: not tried (no `--sources`, overview README).
