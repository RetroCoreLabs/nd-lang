# K05 006-S3FS as one NPL text, 2026-12-23 (round 1)

Goal: the K05 segment 006-S3FS as ONE NPL text in address order, made as the other K05 segments (overview, the symbol-list
tool and the command: `docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`). Its twin 012-S3FSSV (same
bytes, same base) is not made again.

Files: `006-S3FS.npl` (the text), `006-S3FS.json` (pieces, counts, proof, line check), `006-S3FS.symbols.txt` (FILSYS-SYMBOLS
of K05 over the placed range, tools/npl/segment-symbols.py), `walk-summary.json` (our walk), `walk-not-reached.txt`.

## What the tools take from the K05 data

| fact | value | source |
|---|---|---|
| base | 026000 | carve meta.json, the 027-S3ISGT record, system json (`agree: true`) |
| length | 54,272 words | meta.json size |
| symbol list | 764 addresses, FILSYS-SYMBOLS, no name with two addresses | `SINTRAN/NPL-SOURCE/SYMBOLS/K05` |

## The pointer cells that did not settle (why this segment was open)

segment-walk.py's proved walk (`run`, `cell_values=False`) walks, takes the pointer cells of the reached JPL I / JMP I,
and walks again with those cells not walked as instructions, until the set no longer changes. On this segment it
went back and forth: 281 cells, then 278, then 281 again. The three that come and go are 154755, 155042 and 155044.
Measured (scratch run of `Walk.closure` with each set): with the 281 cells, 22 code words are lost, among them each
cell's only reader (154654 reads 154755, 154776 reads 155042, 155020 reads 155044). The only path to those readers runs
through 154755 itself, run as an instruction. So: if 154755 is a cell, its reader is not reached and it is no cell; if
it is no cell, it is walked, its reader is reached and it is a cell.

The words do not say which holds, so neither set is picked. Rule (segment-walk.py `run`): when a set of cells comes
back, the cells become the UNION of the sets of the swing, and from then on the set only grows. Why this is proved
code and not a choice: not walking more cells only removes paths, so every word the union walk reaches is reached
under each set of the swing. A word reached under only one of them lies past a word that reached code reads as a
pointer cell; it stays open (the path onto the cell is open, as every path onto a cell). The cells of the union that
no final code reads are named in walk-summary.json, `pointer cells that do not settle (proved walk)`: sets 281 and 278;
154755, 155042, 155044. A walk with no swing goes through the same code as before and writes the same JSON (the key
is written only when there is a swing).

Test: tools/npl/test_segment_walk.py "cells that swing between two sets" (026000 SAA 1; 026001 SAA 2; 026002 JMP I *-1):
failed on HEAD's segment-walk.py ("the pointer cells do not settle (2 sets)"), passes now.

## The counts

| | 006-S3FS |
|---|---|
| words equal | **54,272 of 54,272** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 7,576 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **283 / 283 / 0** |
| pieces / data pieces | 697 / 414 |
| `*` statements | 689 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / symbol-list starts accepted / refused / open | 326 / 327 / 437 / 291 |
| proved walk code words | 2,106 |
| number word runs not reached | 27 (117 words, walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Whether 154755, 155042 and 155044 run as instructions or are read as cells: the words do not show it (above).
2. Every symbol-list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
3. Source links: not tried (no `--sources`, overview README).
