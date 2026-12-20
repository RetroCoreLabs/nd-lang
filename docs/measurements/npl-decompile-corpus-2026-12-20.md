# Words to NPL from a table mined out of the SINTRAN units - 2026-12-20

The real SINTRAN NPL sources are the test of a words-to-NPL decompiler. Every routine our compiler compiles is turned into
pairs (source line, the MAC lines our compiler made from it). From those pairs a table is mined: for each MAC line
sequence, with names and numbers made placeholders, the source forms that gave it, with counts. The table is made from
40 L units. It is tested on 5 L units held out and on all the J units: their MAC lines are decompiled with the table, and the
result is compared with the real source text.

Equal MAC text is equal words: our mac is proved against the real MAC, so the table is kept on MAC text.

## How it is made

1. Corpus: `tests/npl/test_nplrev_units.c` with `NPLREV_UNITS_OUT=DIR` writes `DIR/corpus.jsonl`. The units are compiled
   exactly as the step 2 round trip compiles them (`npl-reverse-sintran-units-2026-12-19.md`: the units in WSL
   `~/npl-work`, the prelude `npl-kernel-match-2026-12-19/prelude-L07.json`). For every routine with no compile error in its
   own lines, each source line is written with the MAC lines that our compiler's line map gives it.
2. Table: `tools/npl/decompile-corpus.py`. In the MAC lines every name and number in an operand becomes `$1`, `$2`, ...
   These stay as they are: the mnemonic, mac's permanent symbols (`mac --grammar`), an `I` for indirect, and a register
   letter after a comma. In the source line the same tokens become the same placeholders; a MAC name is the first five
   characters of the source name.
3. Decompile: a routine's MAC lines are cut into table keys with the fewest MAC lines left over. Each left-over MAC line
   is written as a `*` line. Each key gives its most common source form, filled in. A five-character name becomes the
   unit's full name when exactly one name in that unit starts with it.
4. Score per unit, against the real source lines (`%` comments removed, blanks made single, empty lines dropped):
   - lines equal, in order (longest common subsequence);
   - statements equal, in order (split at `;` outside quotes; from a `*` to the end of the line is one statement);
   - the share of `*` statements in the output.

Unit tests: `tools/npl/test_decompile_corpus.py` (seen failing first: the tool did not exist).

## Corpus

| | routines |
|---|---|
| routines our compiler finds in the 70 units (today's count) | 883 |
| not compiled: errors in their own lines, left out (names in `not-compiled.txt`) | 74 |
| in the corpus (no compile error, MAC lines of their own) | 802 |
| corpus source lines | 25,893 |

Table built from the L units except U41-U45. Held out: U41, U42, U43, U44, U45 (the last five L units by number, chosen
before any result was seen), and all J units with routines in the corpus.

## Result per unit (held-out units only)

"No words": source lines that made no MAC line (declarations, SUBR lines). No decompiler can get these back from the
words alone, but they count in "lines".

| unit | routines | lines equal | no words | statements equal | `*` in output | `*` in the real source |
|---|---|---|---|---|---|---|
| U41 | 21 | 255 / 745 | 31 | 586 / 1037 | 465 / 1473 | 181 |
| U42 | 52 | 335 / 892 | 47 | 1000 / 1609 | 337 / 2149 | 103 |
| U43 | 18 | 93 / 267 | 15 | 204 / 369 | 135 / 496 | 38 |
| U44 | 5 | 92 / 243 | 5 | 207 / 353 | 174 / 569 | 49 |
| U45 | 3 | 20 / 49 | 3 | 55 / 89 | 33 / 105 | 20 |
| J06 | 27 | 114 / 343 | 24 | 385 / 636 | 169 / 822 | 82 |
| J07 | 10 | 9 / 28 | 6 | 21 / 45 | 7 / 41 | 0 |
| J08 | 11 | 37 / 151 | 11 | 120 / 243 | 86 / 357 | 28 |
| J09 | 4 | 9 / 49 | 9 | 34 / 71 | 18 / 56 | 8 |
| J11 | 5 | 2 / 19 | 2 | 11 / 34 | 13 / 47 | 0 |
| J12 | 12 | 15 / 52 | 5 | 41 / 83 | 33 / 76 | 21 |
| J13 | 1 | 0 / 1 | 0 | 0 / 2 | 1 / 1 | 0 |
| J14 | 10 | 0 / 10 | 0 | 7 / 26 | 9 / 17 | 0 |
| J17 | 12 | 101 / 244 | 9 | 321 / 490 | 239 / 707 | 74 |
| J20 | 49 | 289 / 743 | 43 | 847 / 1403 | 367 / 1854 | 89 |
| J23 | 6 | 0 / 6 | 0 | 7 / 24 | 5 / 14 | 0 |
| J24 | 8 | 13 / 58 | 2 | 30 / 80 | 28 / 113 | 6 |
| J25 | 13 | 99 / 188 | 12 | 233 / 312 | 54 / 334 | 42 |

Totals:

| | lines equal | statements equal | `*` share of output statements | `*` share of the real source statements |
|---|---|---|---|---|
| held-out L units (U41-U45) | 795 / 2196 (36.2 %) | 2052 / 3457 (59.4 %) | 1144 / 4792 (23.9 %) | 391 / 3457 (11.3 %) |
| J units | 688 / 1892 (36.4 %) | 2057 / 3449 (59.6 %) | 1029 / 4439 (23.2 %) | 350 / 3449 (10.1 %) |

The real source's own `*` share in these compiled routines is 10-11 %. Over all 45 L listings, all lines, it was 7.5 %.

## What is left as `*` lines

The output's `*` lines by first word, over all held-out units:

| SKP | JMP | )KILL | COPY | SHA | )FILL | IRW | RADD | IRR | AAA | JAZ | 2BANK | BSKP |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 303 | 233 | 137 | 98 | 84 | 79 | 57 | 45 | 45 | 41 | 36 | 33 | 31 |

SKP and JMP are the tests and jumps of IF, DO and GO. The table holds a line's words only as one exact key. When an IF
test and its body are on different source lines, or the jump target is a label the training units never had in that
position, nothing in the table matches.

## Not done yet in this round

- The check of the table against the manual ND-60.047.03 section 3 (which instruction each operator compiles to).
- Field names through DISP blocks, BONE/BZERO, and the layout rules (columns, statements per line) as separate counts.
- The test is not registered as a ctest: `CMakeLists.txt` has another session's uncommitted changes. Run it by hand:
  `python3 -I tools/npl/test_decompile_corpus.py`.
- No disk segment has been decompiled with the table.

Files: `npl-decompile-corpus-2026-12-20/result.json` (the per-unit numbers, the 300 most used table keys with their
forms, and the leftover `*` kinds) and `npl-decompile-corpus-2026-12-20/not-compiled.txt`.
