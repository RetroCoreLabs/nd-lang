# M06 resident-SINTRAN-M-DATA_commoncode as one NPL text, 2026-12-24 (round 1)

Goal: the M06 resident common code as ONE NPL text in address order, made as the K05 segments
(`docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`), with the same tools and rules. Overview of all M06
images, the placement check and the command: `docs/measurements/npl-segment-M06-003-S3CP-2026-12-24/README.md`.

Files: `resident-SINTRAN-M-DATA_commoncode.npl` (the text), `resident-SINTRAN-M-DATA_commoncode.json` (pieces, counts, proof, line check), `resident-SINTRAN-M-DATA_commoncode.symbols.txt` (the image's own symbol
list, tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the M06 data

| fact | value | source |
|---|---|---|
| base | 000000 | kernel-match.py `load_images` (base 0 for the resident common code) |
| length | 64512 words, 000000-175777 | the .bin size |
| segment table record (027-S3ISGT) | none: the resident common code has no segment table record | carved `segments/027-S3ISGT.bin` |
| symbol list | 6958 addresses, SYMBOL-1-LIST, SYMBOL-2-LIST (`--tables`) | `SINTRAN/NPL-SOURCE/SYMBOLS/M06` |

## Equal words (measured)

None: no other M06 .bin has the same bytes and base (md5 of every .bin).

## The counts

| | resident-SINTRAN-M-DATA_commoncode |
|---|---|
| words equal | **64512 of 64512** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 14787 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **356 / 356 / 0** |
| pieces / data pieces | 6138 / 5782 |
| `*` statements | 2485 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused | 247 / 876 / 6082 |
| number word runs not reached | 91 (walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Which segment is on its page table at a given time is not in the words.
3. Source links: not tried (no `--sources`, overview README).
