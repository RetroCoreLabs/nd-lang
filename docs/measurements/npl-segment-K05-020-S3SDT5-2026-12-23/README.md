# K05 020-S3SDT5 as one NPL text, 2026-12-23 (round 1)

Goal: the K05 segment 020-S3SDT5 ("ND-500 standard domains segment") as ONE NPL text in address order, made the way the L07 segments were made
(`docs/measurements/npl-segment-066-S3IIPIT-2026-12-23/README.md`), with the same tools and rules. Overview of all K05 images, the
symbol-list tool and the command: `docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`.

Files: `020-S3SDT5.npl` (the text), `020-S3SDT5.json` (pieces, counts, proof, line check), `020-S3SDT5.symbols.txt` (the segment's own symbol list,
tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt` (number words the walk does not reach).

## What the tools take from the K05 data

| fact | value | source |
|---|---|---|
| base | 000000 | carve `segments/020-S3SDT5.meta.json` load_address 0; the 027-S3ISGT record (below); system json `disk_base` 000000 (`agree: true`) |
| length | 64,512 words, 000000-175777 | meta.json size; system json `disk_pages` 63 |
| segment table record (027-S3ISGT, word 8 x 020) | `000000 000000 001400 000077 001324 000111 162000 000000` | carved `segments/027-S3ISGT.bin` |
| symbol list | 1,488 addresses, N500-SYMBOLS | `SINTRAN/NPL-SOURCE/SYMBOLS/K05` |
| browser routines of the segment | 0 | fresh kb-K05.json |

## Equal words (measured)

**020-S3SDT5 = 021-S3NMS5**: the carved .bin files byte for byte equal (md5), base 000000 / 000000. 021-S3NMS5 is not made again (the pair rule).

## The counts

| | 020-S3SDT5 |
|---|---|
| words equal | **64,512 of 64,512** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 6,305 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **0 / 0 / 0** |
| pieces / data pieces | 1,488 / 1,488 |
| `*` statements | 0 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused | 0 / 0 / 1488 |
| number word runs not reached | 0 (walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
2. Which segment is on its page table at a given time is not in the words.
3. Source links: not tried (no `--sources`, overview README).
