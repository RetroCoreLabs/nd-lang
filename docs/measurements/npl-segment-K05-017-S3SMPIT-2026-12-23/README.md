# K05 017-S3SMPIT as one NPL text, 2026-12-23 (round 1)

Goal: the K05 segment 017-S3SMPIT ("Save of MPIT") as ONE NPL text in address order, made the way the L07 segments were made
(`docs/measurements/npl-segment-066-S3IIPIT-2026-12-23/README.md`), with the same tools and rules. Overview of all K05 images, the
symbol-list tool and the command: `docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`.

Files: `017-S3SMPIT.npl` (the text), `017-S3SMPIT.json` (pieces, counts, proof, line check), `017-S3SMPIT.symbols.txt` (the segment's own symbol list,
tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the K05 data

| fact | value | source |
|---|---|---|
| base | 026000 | carve `segments/017-S3SMPIT.meta.json` load_address 26000; the 027-S3ISGT record (below); system json `disk_base` 026000 (`agree: true`) |
| length | 54,272 words, 026000-177777 | meta.json size; system json `disk_pages` 53 |
| segment table record (027-S3ISGT, word 8 x 017) | `000000 000000 000113 000065 000172 000111 162000 000000` | carved `segments/027-S3ISGT.bin` |
| symbol list | 1,638 addresses, SYMBOL-1-LIST | `SINTRAN/NPL-SOURCE/SYMBOLS/K05` |
| browser routines of the segment | 0 | fresh kb-K05.json |

## Equal words (measured)

**017-S3SMPIT = 026-S3IMPIT**: the carved .bin files byte for byte equal (md5), base 026000 / 026000. 026-S3IMPIT is not made again (the pair rule).

## The counts

| | 017-S3SMPIT |
|---|---|
| words equal | **54,272 of 54,272** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 10,161 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **123 / 123 / 0** |
| pieces / data pieces | 1,362 / 1,239 |
| `*` statements | 4,036 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused | 76 / 231 / 1407 |
| number word runs not reached | 102 (walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Which segment is on its page table at a given time is not in the words.
3. Source links: not tried (no `--sources`, overview README).
