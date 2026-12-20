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

The 18 files are 892 KB together; the largest are U42 (227 KB), J20 (179 KB) and U41 (108 KB). They hold the round 12
output.

## Round 12: the compiler's own rules first (same split, words only)

Each held-out routine now goes first through the path that proves every word:
1. Its words become MAC text (`disk-reverse.py words_to_mac`). The code words are those reached from the SUBR's
   entries (`flow`); every other word is data, and a pool word read only as an operand is a literal `(value`.
2. `npl-rev --words` (nplrev.c) reads that text: IF/ELSE/DO/WHILE from the jump shapes, chains, register forms.
3. The NPL is compiled by our npl, assembled by our mac and compared word for word with the unit's words.

When a step refuses, the table's output is used as before. The entries are the SUBR's names at their addresses in the
listing; on a disk the symbol lists give the same.

New rule in nplrev.c, a test seen failing first: a data word with a label is a local INTEGER. It is declared `NAME=?`
in the SUBR's head and written `INTEGER NAME:=value` at its place, so a load or store before it is NPL. Measured with
our npl: `INTEGER VV=?,L1=?` / `A:=L1; A=:VV` / `INTEGER L1:=5` / `INTEGER VV:=0` gives the same five words as
`*LDA L1`, `*STA VV`, `*5`, `INTEGER VV:=0`. The sources write the head form so: U02 `INTEGER 9FLRMSG=?,9FLRSIZE=?`.

Of the 267 held-out routines, 131 are proved through this path and 136 fall back to the table. Why the 136:
- 85 have no words at all: stand-in routines such as `SUBR TDWPU; RBUS`.
- 50: the routine's addresses are not one run of words.
- 1: the proof found another word.

| | statements equal | names masked: statements | `*` share of output |
|---|---|---|---|
| U41-U45, round 11 (table only) | 352 / 3457 (10.2 %) | 768 (22.2 %) | 688 / 3332 (20.6 %) |
| U41-U45, round 12 (grammar first, before the data-word rule) | 421 / 3457 (12.2 %) | 758 (21.9 %) | 2040 / 4555 (44.8 %) |
| U41-U45, round 12 (with the data-word rule) | 420 / 3457 (12.1 %) | 796 (23.0 %) | 1718 / 4347 (39.5 %) |
| J units, round 11 (table only) | 412 / 3449 (11.9 %) | 884 (25.6 %) | 713 / 3507 (20.3 %) |
| J units, round 12 (with the data-word rule) | 439 / 3449 (12.7 %) | 849 (24.6 %) | 1590 / 4347 (36.6 %) |

The `*` share is higher than with the table alone. The table printed whatever form the training sources wrote for a
word, `*` or not, and nothing proved it. The grammar path writes `*` for every word that nplrev.c has no rule for yet,
and every routine it gives is proved. `*` lines left, by first word: LDA 322, STZ 245, JPL 167, STA 150, SHA 107,
JMP 103, LDX 96, SKP 95, 1BANK 84, BSKP 75, COPY 73, BSET 72.

1BANK and 2BANK, read: they are names in L07's SYMBOL-1 list (`1BANK=174000`, `2BANK=174200`). The training sources
write them as MAC lines (U03 CABLO and XRTEN, `*1BANK`, `*2BANK`), so the table chose that form for those two words.

## Not done yet

- The list of every construct our npl's code generator emits, with its template and source line.
- The faults from the U43 check:
  - names only in an operand role that takes a symbol (bit numbers: `A BZERO 5ALEC`);
  - IF..THEN..ELSE where the test reads a pool literal;
  - INTEGER POINTER for a made local used as a pointer;
  - labels only where a jump goes.

  The data-word rule covers part of the pool-word fault: a pool word reached only as an operand is now a literal, not
  code.
- Rules for the `*` kinds above: X- and B-relative loads and stores without a DISP name, STZ, calls through `*+n`.

- IF/DO/GO rebuilt as structures (the next step), DISP field names, the check against ND-60.047.03 section 3.
- The test is not registered as a ctest: `CMakeLists.txt` has other sessions' uncommitted changes. Run it by hand:
  `python3 -I tools/npl/test_decompile_corpus.py`.
- No disk segment has been decompiled with the table.

Files: `npl-decompile-corpus-2026-12-20/result.json` (per-unit numbers, the 300 most used table keys with their forms,
the leftover `*` kinds), `not-compiled.txt`, and the `.side.txt` files.
