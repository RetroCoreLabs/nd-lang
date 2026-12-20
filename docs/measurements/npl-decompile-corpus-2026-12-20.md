# Words to NPL from a table mined out of the SINTRAN units - 2026-12-20

The real SINTRAN NPL sources are the test of a words-to-NPL decompiler. Every routine our compiler compiles gives pairs
(source line, the words our compiler and our mac made from it). From the pairs of 40 L units a table is mined: for each
word sequence, with operands made placeholders, the source forms that gave it, with counts. The other units are held
out. Their words alone are decompiled with the table and compared with the real source text.

## Correction: the first numbers on this page leaked the held-out source

The first version of this page (commit c47c0b80c) reported 59.4 % (U41-U45) and 59.6 % (J units) of the source
statements back unchanged. Those numbers are WITHDRAWN. The decompiler read the held-out unit's own text in three ways:

1. **Full names.** A five-character name was made the unit's full name from a map built from the held-out unit's own
   source lines.
2. **Names in the operands.** The input was our compiler's MAC text, not the words. Its operands carry the held-out
   source's own names: labels (`NOSPA`), local variables, constants and DISP fields declared in the unit. The words
   carry only addresses and numbers.
3. **Lines that make no words.** Label definitions (`NAME=*`) and definitions (`NAME=value`) were in the input. They
   placed labels and named values that no word carries.

What did not leak: the table was made only from the 40 training units, and the source of a held-out unit was used only
to score.

## How it is made now (no names from the held-out unit)

1. Corpus: `tests/npl/test_nplrev_units.c` with `NPLREV_UNITS_OUT=DIR` writes `DIR/corpus.jsonl` and each unit's MAC text
   `DIR/<unit>.mac`. The units are compiled exactly as the step 2 round trip compiles them
   (`npl-reverse-sintran-units-2026-12-19.md`: units in WSL `~/npl-work`, prelude
   `npl-kernel-match-2026-12-19/prelude-L07.json`). For every routine with no compile error in its own lines, each
   source line is written with the numbers of the MAC lines our compiler's line map gives it.
2. Words: `tools/npl/decompile-corpus.py` assembles each unit's MAC text with our mac, with the library marks of L07
   (`LIBRARY-MARKS.SYMB.TXT`, `-m NAME` each, as `kernel-match.py` does).
   - Without the marks, a library section (`"BADAD` ... `"-BADAD`) and every word after it is left out. Our mac gives
     no diagnostic for this; it made U42 give no words after its line 141.
   - The J units use the L07 marks too, as they use the L07 prelude. The J marks file does not list BADAD; with it,
     J20's lines 471-3685 give no words.
   - J11, J13, J14 and J23 still give no words for their routines. Not looked into.
3. Keys: each word is decoded with `disk-reverse.py`'s decoder (all 65536 words proved with our mac). An operand
   becomes a placeholder by value: a P-relative operand by its target address, a number by its value.
4. Training (40 units): a source token becomes a placeholder when its value equals an operand value. The value comes
   from that unit's own listing (a name) or the number itself. Leading labels are removed from training lines.
5. Held-out units: only their words, in address order.
   - A routine's words are cut into table keys with the fewest words left over. A left-over word is a `*` line.
   - A jump target gets a made label `L<octal address>:`.
   - A number becomes a name only when exactly one name in the version's SYMBOL-1/SYMBOL-2 lists has that value
     (L07 for U, J for J). Otherwise it is printed as a number.
   - The routine's bounds come from the source's SUBR..RBUS. On a disk they come from the kernel browser.
6. Score per unit against the real source lines (`%` comments removed, blanks made single, empty lines dropped):
   - lines equal, in order (longest common subsequence);
   - statements equal (split at `;` outside quotes; from a `*` to the end of the line is one statement);
   - the `*` share of the output statements.

   "Names masked" scores the same after every name that is not an NPL word is replaced by `N` in both texts: it
   measures structure apart from names.

Unit tests: `tools/npl/test_decompile_corpus.py`. Every new function had a check that failed first.

## Corpus

| | routines |
|---|---|
| routines our compiler finds in the 70 units | 883 |
| not compiled: errors in their own lines, left out (names in `npl-decompile-corpus-2026-12-20/not-compiled.txt`) | 74 |
| in the corpus | 802 |
| corpus source lines | 25,893 |

Held out: U41, U42, U43, U44, U45 (the last five L units by number, chosen before any result was seen), and all J units
with routines in the corpus. The table is made from the other 40 L units.

## Result per held-out unit

"With words": source lines that made at least one word. The other lines (declarations, SUBR lines) cannot come back
from words, but count in "lines".

| unit | routines | lines equal | lines with words | statements equal | names masked: statements | `*` in output | `*` in the real source |
|---|---|---|---|---|---|---|---|
| U41 | 21 | 20 / 745 | 421 | 79 / 1037 | 165 | 195 / 795 | 181 |
| U42 | 52 | 37 / 892 | 766 | 165 / 1609 | 414 | 285 / 1686 | 103 |
| U43 | 18 | 14 / 267 | 204 | 39 / 369 | 77 | 73 / 380 | 38 |
| U44 | 5 | 19 / 243 | 200 | 55 / 353 | 88 | 112 / 385 | 49 |
| U45 | 3 | 3 / 49 | 41 | 14 / 89 | 24 | 23 / 86 | 20 |
| J06 | 27 | 8 / 343 | 289 | 78 / 636 | 218 | 120 / 664 | 82 |
| J07 | 10 | 0 / 28 | 15 | 2 / 45 | 8 | 6 / 33 | 0 |
| J08 | 11 | 4 / 151 | 66 | 26 / 243 | 36 | 28 / 159 | 28 |
| J09 | 4 | 0 / 49 | 20 | 3 / 71 | 6 | 5 / 22 | 8 |
| J11 | 5 | 0 / 19 | 0 | 0 / 34 | 0 | 0 / 0 | 0 |
| J12 | 12 | 2 / 52 | 34 | 3 / 83 | 11 | 34 / 78 | 21 |
| J13 | 1 | 0 / 1 | 0 | 0 / 2 | 0 | 0 / 0 | 0 |
| J14 | 10 | 0 / 10 | 0 | 0 / 26 | 0 | 0 / 0 | 0 |
| J17 | 12 | 8 / 244 | 214 | 74 / 490 | 122 | 155 / 591 | 74 |
| J20 | 49 | 28 / 743 | 616 | 144 / 1403 | 346 | 284 / 1544 | 89 |
| J23 | 6 | 0 / 6 | 0 | 0 / 24 | 0 | 0 / 0 | 0 |
| J24 | 8 | 2 / 58 | 45 | 8 / 80 | 17 | 23 / 97 | 6 |
| J25 | 13 | 10 / 188 | 163 | 74 / 312 | 120 | 58 / 319 | 42 |

Totals:

| | lines equal | of lines with words | statements equal | names masked: statements | `*` share of output | `*` share of the real source |
|---|---|---|---|---|---|---|
| U41-U45 | 93 / 2196 (4.2 %) | 93 / 1632 (5.7 %) | 352 / 3457 (10.2 %) | 768 / 3457 (22.2 %) | 688 / 3332 (20.6 %) | 391 / 3457 (11.3 %) |
| J units | 62 / 1892 (3.3 %) | 62 / 1462 (4.2 %) | 412 / 3449 (11.9 %) | 884 / 3449 (25.6 %) | 713 / 3507 (20.3 %) | 350 / 3449 (10.1 %) |

The withdrawn numbers, for comparison: statements equal 59.4 % and 59.6 %, `*` share 23.9 % and 23.2 %.

## What is left as `*` lines

The output's `*` lines by first word, over all held-out units:

| 1BANK | SKP | SHA | 2BANK | RADD | BORA | COPY | IOF | )FILL | AAA | IRR | MIN | RORA | STA | ORA |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 128 | 117 | 76 | 71 | 61 | 55 | 49 | 41 | 39 | 32 | 24 | 22 | 21 | 21 | 21 |

## Side by side

One file per held-out unit, `npl-decompile-corpus-2026-12-20/<unit>.side.txt`, plain text with fixed columns. Per
routine:
- the source lines that make no words, first;
- then one row per word: its address, the word, the source line that starts at that word, and the decompiled line
  that starts there.

The 18 files are 828 KB together; the largest are U42 (204 KB), J20 (167 KB) and U41 (105 KB).

## Not done yet

- IF/DO/GO rebuilt as structures (the next step), DISP field names, the check against ND-60.047.03 section 3.
- The test is not registered as a ctest: `CMakeLists.txt` has other sessions' uncommitted changes. Run it by hand:
  `python3 -I tools/npl/test_decompile_corpus.py`.
- No disk segment has been decompiled with the table.

Files: `npl-decompile-corpus-2026-12-20/result.json` (per-unit numbers, the 300 most used table keys with their forms,
the leftover `*` kinds), `not-compiled.txt`, and the `.side.txt` files.
