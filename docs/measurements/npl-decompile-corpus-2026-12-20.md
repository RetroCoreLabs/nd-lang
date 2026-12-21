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

The 18 files hold the round 18 output (the last row of the round 18 table); `result.json` too.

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

## Round 13: the code generator's templates read backwards (same split, words only)

The inventory below lists what our npl writes for each NPL form. Its templates were read backwards into rules of
`nplrev.c` (npl-rev --words) and `decompile-corpus.py`. Before writing each rule, the template was measured with our npl
on a small probe. Our npl and mac were not changed. Every rule has a unit test, and each test was seen failing against
the committed code before the rule was written:
- `tests/npl/test_nplrev.c`: test_words cases 18-28, run against `git show HEAD:src/npl/reverse/nplrev.c`.
- `tools/npl/test_decompile_corpus.py`: the round 13 checks, run against the committed `decompile-corpus.py`.

Rules added to nplrev.c (words only):

| words | NPL | measured with our npl |
|---|---|---|
| `LDT (c` or `LDT V`, `SKP ST Dr cc`, `JMP` | `IF r rel c THEN` (c not -200..177; such c is `SAT c`) | `IF X>>=136000 THEN`: `LDT (136000`, `SKP ST DX MGRE`, `JMP ,0001` |
| an IF whose jump goes to a named label (one jump names it) | `IF .. THEN .. FI` and then `NAME:` | U43 GETBIT: the FI label and `GETBIT` are the same word |
| `SWAP Sx Dy` | `y:=:x`, in a chain | `A:=B/\176000:=:X/\1777`: `COPY SB DA`, `AND (176000`, `SWAP SX DA`, `AND (1777` |
| `MN (n`, MN in MEM_MN | `r op n` (a load, + or - only when n is not -200..177) | `A:=200` `LDA (200`, `A+300` `ADD (300`, `A:=25` is `SAA 25` |
| `AAx -n` | `x-n` | `A-5`: `AAA 177773` |
| `STZ V`, `MIN V` | `0=:V`, `MIN V` | the same words |
| `BSET ONE/ZRO 8n Dr` | `r BONE n`, `r BZERO n`; they chain on one register | `A BONE 2 BZERO 3`: `BSET ONE DA 20`, `BSET ZRO DA 30` |
| `SHA/SHT/SHD/SAD [ZIN/ROT/LIN] [SHR] n` | `A/T/D/AD SH/SHZ/SHR/SHL [-]n`; they chain | `A SHZ -4`: `SHA ZIN SHR 4`; `A SHR -2`: `SHA ROT SHR 2`; `A SHL 3`: `SHA LIN 3` |
| `MN d,B`, `MN d,X` (no DISP name) | a made DISP name per displacement, `DISP d; INTEGER Dd; PSID` in the SUBR's head; bare it is B-relative, `X.Dd` X-relative | `A:=DM22`: `LDA ,B DM22`; `T:=X.D5`: `LDT ,X D5`; `0=:X.D5`, `MIN X.D0` |
| `COPY AD1 Sx Dy`, `COPY AD1 SL DP` | `y:=x+1`, `EXITA` | `EXITA` is `EXIT AD1` (stmt.inc do_exit) |
| `IF .. GO` to an entry of the SUBR, or to the end label of an open loop | not written: the lines stay `*` lines | GO to an entry is `JMP I (NAME`; OD writes its label with no name (U43 GETBIT and J24 STSLI failed the proof so) |

Rules added to decompile-corpus.py:
- **Skip return.** A call followed by a jump is `CALL x; GO err`. The word after the jump is code too (`code_kinds`). Before
  this rule it was data and printed as `*number` lines: 72 in J17 NN310, 59 in U42 SNDRE.
- **Literal pool.** A word that no flow from the entries reaches, and that code words only read (a call through it
  counts as a read), is a pool literal (`literal_pool`). In the table path it makes no line of its own, and an operand
  that reads it is written `(value`. The table is trained the same way.
- **Plain numbers.** A bit number is the field divided by 10 octal. It and a shift count are always printed as numbers,
  never as a symbol-list name.
- **Labels.** In the table path a label is written only where a jump goes.
- **Made call names.** A routine called through a pool word may have no name in the symbol lists, or more than one. It
  gets the made name `R<octal value>` (`made_call_names`), so the call is `CALL R54`. The name is defined outside the
  SUBR and adds no word.
- `result.json` now lists every routine the grammar path refused, with the reason. With `--work`, each routine's MAC text
  and npl-rev text are kept under `WORK/keep`.

Measured after each step (held-out split as above, words only; "proved" counts the routines taken by the grammar path):

| step | U41-U45 statements equal | names masked | `*` share | proved | J statements equal | names masked | `*` share | proved |
|---|---|---|---|---|---|---|---|---|
| round 12 (07cc2aa32) | 420 (12.1 %) | 796 (23.0 %) | 1718 / 4347 (39.5 %) | 62 / 99 | 439 (12.7 %) | 849 (24.6 %) | 1590 / 4347 (36.6 %) | 69 / 168 |
| nplrev.c rules (first nine rows above) | 443 (12.8 %) | 875 (25.3 %) | 1289 / 4567 (28.2 %) | 63 | 456 (13.2 %) | 918 (26.6 %) | 1181 / 4611 (25.6 %) | 68 |
| + skip return, literal pool, plain numbers, labels, the IF..GO guards | 466 (13.5 %) | 940 (27.2 %) | 1025 / 4543 (22.6 %) | 63 | 474 (13.7 %) | 977 (28.3 %) | 1092 / 4655 (23.5 %) | 69 |
| + `y:=x+1`, `EXITA` | 473 (13.7 %) | 946 (27.4 %) | 1005 / 4535 (22.2 %) | 63 | 485 (14.1 %) | 987 (28.6 %) | 1063 / 4649 (22.9 %) | 69 |
| + made call names | 472 (13.7 %) | 987 (28.6 %) | 913 / 4522 (20.2 %) | 63 | 480 (13.9 %) | 1035 (30.0 %) | 982 / 4643 (21.2 %) | 69 |

The real sources have 11.3 % (U41-U45) and 10.1 % (J) `*` statements. Statements equal (with names) fell by 1 and 5 in
the last step: some table lines that matched by chance became proved `CALL R<value>` lines. The real name is not in the
words. Names masked rose by 41 and 48.

The faults found by hand in U43 (round 12 side by side):

| fault | state |
|---|---|
| (a) a pool word read only as an operand decoded as code (`L42: *JPL ,X`) | fixed: the table path writes it as the literal; GETBIT is now proved through the grammar path |
| (b) a symbol name for a bit number (`A BZERO 5ALEC`) | fixed: bit numbers and shift counts stay numbers (`A BZERO 7`) |
| (c) `LDT` pool, `SKP ST DX MGRE`, `JMP` | fixed: `IF X>>=136000 THEN .. FI`, then `GETBI:`. The real source writes `ELSE` at the jump; our npl gives two jumps for an empty THEN part, so the real source's form is not known yet |
| (d) `A=:T:=B/\176000:=:X/\1777; X+A; A:=T` | the chain comes back as one statement `A=:T:=B/\176000:=:X/\1777`; `X+A` and `A:=T` are lines of their own (the statements are equal) |
| (e) a made local used as a pointer, declared INTEGER POINTER | not done |
| (f) no label where nothing jumps | fixed in the table path; the grammar path labels only jump targets and entries already |

U43 GETBIT now, words only (the real source on the left of `U43.side.txt`): `IF X>>=136000 THEN`,
`A=:T:=B/\176000:=:X/\1777`, `X+A`, `A:=T`, `FI`, `GETBI:`, `A BZERO 7`, `AD SHZ -4`, `X+A`, `A:=L1`, `D SHZ -14+A`,
`A:=X.D0`, `*EXR 10`, `EXIT`.

### `*` lines left (grammar path output, by shape)

| shape | lines | why there is no NPL for it yet |
|---|---|---|
| `*STZ L<n>` | 148 | a word reached as code (after a call) that reads as `STZ *+n`. J06 BBREC 001457: the word 000004 sits at the source's `*PON` (PON is 150410 in our mac). Not looked into |
| `*<number>` | 128 | data words that no flow reaches and no operand reads as a literal |
| `*R<n>=<value>` | 101 | the outside definition of a made call name. It stands before the SUBR and is not counted in the scores |
| `*JPL I *+n`, `*JMP I *+n` | 78, 34 | a call or jump through a word outside the routine's words. CALL needs a name, and the pool word is not part of the routine |
| `*LDX I (n`, `*LDA I (n`, `*LDT I (n` | 61, 35, 15 | a global variable read through a literal whose value has not exactly one name. A made name would be a variable declared in our assembly, which `compare_words` does not allow |
| `*JMP I L<n>` | 40 | GO through a local pointer word: fault (e), not done |
| `*IOF`, `*ION`, `*IRW n`, `*MST PID` | 35, 32, 22, 14 | no rule in nplrev.c; whether NPL has a form for them was not checked |
| `*RAND` | 26 | `0/\0` in our npl (expr.inc, measured T10): a rule not written yet |
| `*BSKP ONE/ZRO n Dr` | 26 + 21 + 19 | the BIT test of an IF (`IF A BIT n THEN`): a rule not written yet |

The other 50 routines are still refused as "the routine's words are not one run", and 85 have no entry address. Those go
through the table, as before.

## Round 14: BIT tests, AND/OR chains, pointers, and a fault in the corpus (same split, words only)

Every rule has a unit test that was seen failing against the round 13 code (`tests/npl/test_nplrev.c` test_words
cases 29-37, and the new checks in `tools/npl/test_decompile_corpus.py` and `tools/npl/test_disk_reverse.py`). Each
template was compiled with our npl first. Our npl and mac were not changed.

| words | NPL | measured with our npl |
|---|---|---|
| `BSKP ONE/ZRO 8n Dr`, `JMP` | `r BIT n` / `r NBIT n` as the test of an IF or WHILE | `IF T BIT 5 AND A BIT 7 THEN`: `BSKP ONE DT 50`, `JMP ,0001`, `BSKP ONE DA 70`, `JMP ,0001` (U43 000055) |
| two or more tests, each jumping on FALSE to one label that is not right after them | `a AND b ..` | as above. Read only when the same lines are no OR chain: U43 TBREA's `A=17 OR .. OR A=32` failed the proof read as AND |
| the first tests of an OR jump on TRUE; a BIT test then uses `BSKP ZRO` | `a OR b` | `IF A BIT 3 OR T NBIT 4 THEN` |
| `LDX V`, `JXZ` (a load, then a one-word test of the same register) | `IF X:=V><0 THEN` | `IF X:=ECHOT><0 THEN`: `LDX ECHOT`, `JXZ ,0001` |
| several IFs that end at one word | nested `IF .. THEN .. FI FI` | our npl writes the labels `,0001 ,0002 ,0003` at one word |
| a test inside an IF that jumps to that IF's end label | an IF of its own, not `IF .. GO` | J17 ICHAI failed the proof with `IF A>>=44 GO L4` (the outer FI takes the label) |
| a label an earlier `IF .. GO` jumps to, at the end of a later IF | the label is written; no `IF .. THEN` for it | U42 SNDRF, SNDRE failed the proof so |
| `JMP I L`, `JPL I L`, `LDA I L` through a made local word | `INTEGER POINTER L=?` in the head, `INTEGER POINTER L:=v` at its place; `GO L`, `CALL L`, `A:=L`; the word itself is `"L"` | `GO PT` is `JMP I PT`, `A=:"PT"` is `STA PT`; `=:PT` is an error; `P` cannot be the name (the P register) |
| `140610` | `*EXR SD` (disk-reverse prints the register name; was `*EXR 10`) | all 65536 words still round-trip |

Measured after each step:

| step | U41-U45 statements equal | names masked | `*` share | proved | J statements equal | names masked | `*` share | proved |
|---|---|---|---|---|---|---|---|---|
| round 13 (6d65b32b6) | 472 (13.7 %) | 28.6 % | 20.2 % | 63 / 99 | 480 (13.9 %) | 30.0 % | 21.2 % | 69 / 168 |
| BIT, AND/OR, load in the condition, nested IFs, INTEGER POINTER | 488 (14.1 %) | 28.8 % | 18.7 % | 60 | 495 (14.4 %) | 30.2 % | 20.7 % | 68 |
| no IF .. GO to the end of an open IF (J17 ICHAI) | 488 | 28.8 % | 18.7 % | 60 | 495 | 30.4 % | 20.6 % | 69 |
| keep a label an earlier IF .. GO names (U42 SNDRF, SNDRE) | 499 (14.4 %) | 29.9 % | 18.9 % | 62 | 495 | 30.4 % | 20.6 % | 69 |
| OR chain read before AND (U43 TBREA) | 505 (14.6 %) | 30.1 % | 18.8 % | 63 / 99 | 495 (14.4 %) | 30.4 % | 20.6 % | 69 / 168 |

No routine fails its proof. 85 routines have no entry address and 50 are not one run of addresses; those use the table.

Findings:
- **Labels and FI printed at the top of a routine in the side files** were the side-file layout only:
  `routine_body` gave lines that make no words no address. The NPL that was compiled had them in place, so the proof
  was right. Such lines now take the address of the next line with words (test "body addresses").
- **`D SHZ -14+A`** gives `SHD ZIN SHR 14`, `RADD SA DD`, the same words as `D SHZ -14; D+A`.
- **Fault (c)** is closed: the real U43 source is `IF X>>="WNDBF*2000" THEN .. FI` with no ELSE. The ELSE was in
  round 12's decompiled column, not in the source.
- **`*STZ L<n>` after calls** is a fault in the corpus, not in the decompiler. The stand-in prelude
  (`npl-kernel-match-2026-12-19/prelude-L07.json`, made by `kernel-match.py`) declares names that are MAC
  instructions as INTEGER variables. A `*PON` line in a unit then assembles to that variable's address (J06 BBREC
  001457: the word 000004), not to PON (150410). Used in `*` lines: IOF 357, ION 258, IRW 131, BSET 88, IRR 58,
  TRA 36, PON 33, POF 25, JMP 24, LBYT 16, WAIT 14, MON 13, LDA 11, RDIV 10, TRR 4, IOX 3, MST 3, EXR 2, JPC 2,
  BSKP 1, JPL 1, SRB 1. Fixed separately in `kernel-match.py`; the corpus is then rebuilt and measured again.
- **IOF, ION, IRW, MST**: our npl's code generator never emits them; they are only in its list of MAC words
  (`macwords.inc`). They stay `*` lines.
- **RAND**: our npl writes it only for `0/\0` with a zero first operand; `0/\0` in a statement gives `COPY DA`,
  `AND (0`. No rule.

`*` kinds left (round 14): STZ 200 (mostly the corpus fault), JPL 107, SKP 97, LDA 76, LDX 70, JMP 67, RADD 64,
BORA 56, IOF 51, ION 45, SHA 43, IRW 40, 2BANK 37, MIN 36.

## Round 15: TECHO's ELSE and load-in-condition, DISP names, source lines in place (same split, words only)

Every rule has a unit test that was seen failing against the round 14 code (`tests/npl/test_nplrev.c` test_words
cases 37-41; the checks "source lines placed", "DISP names mined", "DISP names used", "DISP names kept" in
`tools/npl/test_decompile_corpus.py`). Each template was compiled with our npl first. Our npl and mac were not changed
by this round.

| words | NPL | measured with our npl |
|---|---|---|
| a load into the register the condition's first test reads (a variable, a made local or a DISP field) | the load inside the condition, for any test and AND/OR chain; a BIT test of A names the variable alone | `IF X:=DM11><6510 AND X><6520 THEN`: `LDX ,B DM11`, `LDT (6510`, `SKP ST DX UEQ`, `JMP`, ...; `IF T:=DM45 BIT 5 AND A BIT 7`: `LDT ,B DM45`, `BSKP ONE DT 50`, ...; `IF DM12 NBIT 2`: `LDA ,B DM12`, `BSKP ZRO DA 20` |
| `JMP ,m` right before the IF's label, where `,m` also ends the IF around it and IFs of the ELSE part | `ELSE` | `IF X:=DM11><0 THEN IF A<0 THEN .. ELSE IF DM12 NBIT 2 AND A NBIT 3 THEN .. FI FI FI`: the labels `,0005 ,0004 ,0001` at one word |
| a plain `JMP` inside an IF to that IF's end label, no ELSE jump | `GO Ln`, then `Ln:` after `FI` | `IF A=0 THEN A+1; GO L1; FI; L1:` gives `JAF ,0001`, `AAA 1`, `JMP L1`, labels `,0001` and `L1` at one word |
| `SKP Sr cc`, `JMP` (zero in the D field) | `IF r<=0`, `r>0`, `r>>0`, `r<<=0` (the REL_FORM rows with sides exchanged) | `IF A<=0 THEN`: `SKP SA GRE`; `IF A>0 THEN`: `SKP SA LST`; `IF A>>0`: `SKP SA MLST`; `IF A<<=0`: `SKP SA MGRE`; `IF T>0`: `SKP ST LST` |
| `RADD CM2 CLD Sr Dr`, `RADD CM1 CLD Sr Dr` (the decoder's spelling of `COPY .. CM2/CM1`) | `r-`, `r-,`; nothing joins after it | `A-`: `COPY DA SA CM2`; `T-,`: `COPY DT ST CM1`. `T:=D23-` joined with `T-1` as `T:=D23--1` failed the proof (J20 BDDUM, U42 CLIDA) |
| `RADD AD1 Dr`, `RADD CM1 Dr` (r D or L) | `D+1`, `L-1` | `RADD DD AD1`, `RADD DL CM1` |

U43 TECHO, the three faults from the carving session's check:
- (a) `X:=DM11 / IF X=0 GO L6` where the source has `IF X:=ECHOTAB><0 THEN`. The side file was not stale: the
  round 14 rule took a named variable only, and this load is `LDX -11,B`, a DISP field through B. Now
  `IF X:=DM11><0 THEN`.
- (b) `FI / GO L6 / FI` at 000102 is now `ELSE`. The ELSE's end label is also the end of the IF around it and of the
  AND in the ELSE part; the round 14 ELSE rule wanted it named by the jump alone.
- (c) `IF A BIT 2 GO L6 / IF A BIT 3 GO L6` is now `IF DM12 NBIT 2 AND A NBIT 3 THEN` (the source:
  `IF DFLAG NBIT 5SPEC AND A NBIT 5HDUP THEN`). It followed from (b).

**Source lines printed above a routine's first word** (U43 GETBI `FI`, `SSCGETBIT:`; TECHO five `FI`). Cause: the
side writer put every real-source line whose record has no words (a FI, a label alone, SYMBOL, a declaration) in one
list and printed it before the first address. Round 14 fixed our column only. Now both columns place such a line at
the address of the next line with words (`fill_addresses`, `source_at`). Layout only; the scores do not use it.

**DISP names from the training units.** A MAC operand `,B NAME` or `,X NAME` in a training unit's words gives the
offset (NAME's one value in that unit's listing) and the source name (the source token NAME is the first five
characters of). 83 (base, offset) pairs have exactly one name. A made `D<n>`/`DM<n>` is renamed only when every base it
is used with gives that one name and the name is not in the text already. The renamed text is proved; if the proof
fails the made names stay (it never did). Result: **26 lines named, in 14 routines**, all proved. Of the 353 uses of a
made DISP name in the held-out output, 334 are offsets that several training names use through the same base (B+3:
HDEV 103 times, PORTN 25, DMSTA 24; B+27: CPUAV 35, PIMPG 6, ...): the offset is a different field in each
datafield. 17 have one name and 2 were never seen. Choosing among several names needs the datafield B points to; not
done.

Measured. The first rows use the round 14 corpus (prelude made before 16:13). During the round another session changed
our mac (`src/mac/src/mac_stmt.c`: a permanent symbol keeps its value, measured on the real MAC; committed as 9f0c181f1) and
regenerated the preludes; the last two rows are on a corpus made from that tree, with round 14's and round 15's code:

| step | U41-U45 statements equal | names masked | `*` share | proved | J statements equal | names masked | `*` share | proved |
|---|---|---|---|---|---|---|---|---|
| round 14 (69e6fe249) | 505 (14.6 %) | 30.1 % | 18.8 % | 63 / 99 | 495 (14.4 %) | 30.4 % | 20.6 % | 69 / 168 |
| load in the condition (DISP), ELSE with a shared end | 497 (14.4 %) | 29.5 % | 19.2 % | 60 | 491 (14.2 %) | 30.4 % | 20.6 % | 68 |
| + `Ln:` after FI for a plain GO (U45 CLE5S, U41 SRESE, U43 TBREA, J20 BM8OU had failed the proof) | 512 (14.8 %) | 30.4 % | 19.1 % | 63 | 495 (14.4 %) | 30.4 % | 20.8 % | 69 |
| + DISP names, source lines in place | 512 (14.8 %) | 30.4 % | 19.1 % | 63 | 500 (14.5 %) | 30.4 % | 20.8 % | 69 |
| current tree (9f0c181f1 corpus), round 14 code | 504 (14.6 %) | 31.1 % | 19.2 % | 63 / 99 | 498 (14.5 %) | 30.9 % | 21.2 % | 68 / 166 |
| current tree (9f0c181f1 corpus), round 15 code (+ `SKP Sr`, `r-`, `D+1`) | 514 (14.9 %) | 31.5 % | 19.3 % | 63 / 99 | 507 (14.8 %) | 31.0 % | 21.2 % | 68 / 166 |

No routine fails its proof. 85 routines have no entry address and 49 are not one run of addresses (the table is
used for them). The `*` share hardly moves: the rules that keep a load in the condition join two statements into
one, so the number of output statements falls as well as the number of `*` lines (U: 862 to 851 `*`, 4481 to 4399
statements).

`*` kinds left in the grammar path's output (all routines it proved; counted on the round 14 corpus before the SKP Sr and RADD rules), with the reason:

| shape | lines | reason |
|---|---|---|
| `*JPL I *+n`, `*JMP I *+n` | 78, 34 | a call or jump through a literal outside the routine's words (the real compiler shares it with another routine); our npl puts a routine's literals in its own words, so no NPL text gives these words |
| `*LDX I (n`, `*LDA I (n`, `*JPL I (n` | 61, 35, 3 | a global read through a literal whose value has no single name in the symbol lists; a made name would have to be declared, and a declaration in our text makes a word |
| `*LDA L`, `*JPL I L`, `*JPL L`, `*LDX I L`, `*LDA I L`, `*JMP I L` | 13, 10, 8, 3, 1, 1 | a local word that is code, not a data word, read or called; not looked into |
| `*JMP I (R<n>`, `*JMP I (S557` | 16, 2 | a jump through a literal to an address with no name (CALL has made names; GO FAR to a made name not tried) |
| `*BORA n Dr` | 7 | our npl's code generator never writes BORA (only in `macwords.inc`) |
| `*SKP DA UEQ` and the like with no JMP after it | 6 | a skip over a word that is no jump: our npl always writes JMP after SKP (stmt.inc conditions and FOR) |
| `*JPL I n,B`, `*JMP I n,B`, `*LDA I n,X` | 8, 5, 10 | through a DISP pointer field; not looked into |

The `*` counts in the table path (the 134 routines the grammar path does not take) are in `result.json` (`star_kinds`).
`STZ` (165) and `IRW`/`IRR` (79, 42) there come from the stand-in prelude; they changed with the other session's mac
and prelude change and are not looked into here.

## Round 16: the fallback routines, TBREAK's AND, GO layout, DISP names by datafield kind (same split, words only)

Every rule has a test that was seen failing against the round 15 code (`tests/npl/test_nplrev.c` test_words cases
42-43; the checks "routine class", "literal holes", "family names", "bare DISP offsets" in
`tools/npl/test_decompile_corpus.py`). Our npl and mac were not changed.

**The 85 routines with "no entry address"** all make no words. 75 are `SUBR X; RBUS` and nothing else (64), or only
DISP and SYMBOL lines (9), or a SUBR with several names and RBUS (2): there is nothing on a disk to decompile. They
are now counted by name as "no words (SUBR .. RBUS only, not scored)" and left out of the scores. The other 10 have
code in the source that our assembly of the corpus made no words for (J08 PANEL, J08 MOSTI, J09 MC144, J11 PRTDR, ...):
a fault of the corpus, not an empty routine. They stay in the scores as missed, named "no words, the source has code".

**The 49 routines that were "not one run of addresses"**: every hole is a literal pool word whose literal names
something the unit does not define (`JMP I (T1BEX`, J20 SNDRE; `JPL I (GET0` and `JMP I (RET`, J07 GTRT: its `)FILL`
holds CURPR's literal at 000112 only). Our mac writes no word for such a literal; on a disk that word holds the linked
value. Such a hole is now filled with the name's value from the version's symbol lists, only where a P-relative
indirect word of the routine reads it, that word's MAC line names the literal, and the name has exactly one value
(`literal_holes`). The decompiler sees only the value. 724 words filled, 457 left; 31 routines are still not one run.
That a disk holds exactly the symbol-list value is the link rule; it was not checked against a disk image.

**U43 TBREAK 000121-000126**: `IF X:=TINFO BIT 5 AND L1 BIT 7 THEN` in place of two nested IFs. The later tests of an
AND may start with a load (`test_load`); our npl: `IF X:=TINFO BIT 5 AND L1 BIT 7 THEN` is `LDX ,B TINFO`,
`BSKP ONE DX 50`, `JMP ,0001`, `LDA L1`, `BSKP ONE DA 70`, `JMP ,0001`. The source writes `CHARN` where we write `L1`
(a made local), so the statement is still not equal.

**Layout**, counted in the 40 training units first: after a plain statement, a GO stands on that statement's line 672
times and on a line of its own 318 times; an EXIT 109 and 126 times. So a GO after a plain statement is now written on
its line (`A+1; GO L1`), and EXIT stays on its own line.

**DISP names by datafield kind.** Two ways were measured on the held-out units:
- the names that are unique for a base and offset over all training units (round 15): 32 lines in 17 routines;
- one training routine's B fields that cover all of a held-out routine's B offsets at once, where every such
  training routine gives the same names (`family_names`; a routine family works on one datafield kind): 170 lines in
  37 routines (27 of them named by this rule), all proved. Statements equal rose by 14 (U) and 20 (J).

The second is kept. The proof checks the words, not the names; the names are checked only by the statement score
against the real source. The inference from the load into B (`A:=L=:"LREG":=41OTAD=:B`, `X:=DFPNT`) was not built in
this round.

| step | U41-U45 statements equal | names masked | `*` share | proved | J statements equal | names masked | `*` share | proved |
|---|---|---|---|---|---|---|---|---|
| round 15 (afc8309fd) | 514 / 3457 (14.9 %) | 31.5 % | 19.3 % | 63 / 99 | 507 / 3434 (14.8 %) | 31.0 % | 21.2 % | 68 / 166 |
| routines with no words not scored; literal holes filled | 534 / 3407 (15.7 %) | 33.8 % | 20.1 % | 77 / 86 | 514 / 3280 (15.7 %) | 33.4 % | 22.7 % | 72 / 104 |
| + AND with a load in a later test (TBREAK) | 533 (15.6 %) | 33.7 % | 20.1 % | 77 | 514 (15.7 %) | 33.4 % | 22.7 % | 72 |
| + GO on the line before (lines equal, names masked: U 488 -> 497, J 352 -> 353) | 533 | 33.7 % | 20.1 % | 77 | 514 | 33.4 % | 22.7 % | 72 |
| + DISP names by datafield kind | 547 (16.1 %) | 33.7 % | 20.1 % | 77 / 86 | 534 (16.3 %) | 33.4 % | 22.7 % | 72 / 104 |

The `*` share rose because 14 (U) and 4 (J) more routines now go through the proved path, whose output keeps a `*` line
for each word it has no rule for, where the table gave a guessed line. No routine fails its proof.

## Round 17: side-file layout, call names, GOSW, 0/\0, K, the skip return, why routines make no words (same split, words only)

Every rule has a test that was seen failing first (`tests/npl/test_nplrev.c` test_words, the three last cases, failed
with the rules switched off; `tools/npl/test_decompile_corpus.py` "side rows", "called names", "fill call name", "made
call names called", "skip return, two jumps"; `tools/npl/test_disk_reverse.py` "the JMP words after RADD .. DP are
code"). Each template was compiled with our npl first. Our npl and mac were not changed.

**Side files (step 0a).** Since round 15 a source line that makes no word took the address of the next word, and was
printed on that word's row: U41 "SUBR CLRBMAP" sat on 000035 056025, U42 "SUBR PUTPOOL" on 000013. Now
(`side_rows`) an address row holds only lines whose own first word it is, in both columns; a line with no word stands
on a row with no address just above. **The scores do not use this pairing**: `score()` compares the two lists of lines
in order (longest common subsequence). Re-running round 16's code on a fresh corpus gave exactly round 16's numbers
(547 / 3407, 534 / 3280), so the numbers of rounds 15 and 16 stand.

**Call names (step 0b).** `CALL 374` where the source has `CALL GET0`: in the L07 symbol lists 000374 has four names
(VDCSE, 7WHO, ER237, GET0), so the "exactly one name" rule left the number. Now a call or GO target with several names
takes the one name the 40 training units CALL or GO to, if there is exactly one (`mine_called_names`, `call_name`; table
path and the made call names of the grammar path). `CALL 4116` stays a number: 004116 is SINAL and ALTOF, and the
training units call both.

| words | NPL | measured with our npl |
|---|---|---|
| `RAND`, `RORA` with no fields | `0/\0`, `0\/0` | `CALL X; 0/\0` is `JPL I (X`, `RAND`; `0\/0` is `RORA`. Round 14's note that `0/\0` in a statement gives `COPY DA`, `AND (0` was wrong |
| `RADD Sr DP` and the JMP words after it | `r GOSW L1,L2,..` | `T GOSW L1,L2,L3` is `RADD ST DP`, `JMP L1`, `JMP L2`, `JMP L3`. The decoder's flow (`disk-reverse.py flow`) now reaches every direct JMP word after `RADD .. DP`; before, only the first, and the rest were printed as numbers (J08 HOSTI) |
| `BSET ONE/ZRO 20..70` (no D field) | `K:=1`, `K:=0` (Z Q O C M for 30..70) | `K:=1` is `BSET ONE SSK`, `K:="0"` and `K:=0` are `BSET ZRO SSK` (SSK is 20). `0 BZERO 2` gives the same word; the sources write `K:="0"` |
| `BSKP ONE 20` + `JMP` jumping on FALSE | `IF K THEN` | `IF K THEN` is `BSKP ONE SSK`, `JMP ,0001`. The NBIT form of a one-bit register was not measured; it stays `*` |
| `JPL`, then two or more `JMP` | `CALL X; GO E1; GO E2`: the word after the last JMP is code | J20 BM8OU `CALL BDTCH; GO OKRET; GO LASBY`. Grammar path only: in the table's literal pools it changed the table's keys and made J worse (names hidden 34.4 % -> 32.9 %) |

**Routines with code and no words (step 5).** Our mac leaves out a library section whose mark condition is false
(`src/mac/src/mac_stmt.c` eval_mark: `-` NOT, `+` OR, blank AND, left to right). Of the 10:
- 8 are sections the version's marks really leave out: U41 REENT, ENTSG, XREMS (`"8FLMN`, not a mark), J08 MOSTI
  (`"MODIN`), PLOTT (`"IDR4`), PANEL (`"-8PACL`, 8PACL is a mark), J11 RTDIR, PRTDR (`"-8RSEG -8N500`, both marks).
  They are not in an L07 system, so they are named and no longer scored.
- 2 are a fault in `tools/npl/kernel-match.py` parse_marks: its pattern `^[0-7]+/\^([A-Z0-9]+)` takes no blank after
  the `^`, and L07's marks file writes the 4-character names with one (`175777/^ 8MT1`; 42 lines, 40 names: 8ACC, 8DIR,
  8MT1, 8MT2, CAMA, SLP1-9, ...). Those marks are never set. J09 MC144 (`"8MT1+8MT2+8MT3+8MT4`) and U43 CATES (its EXIT is
  inside `"CAMA`) stay scored as missed, named with the cause. kernel-match.py was not changed in this round; the fix
  changes the corpus and the preludes.

**Routines that are still not one run (step 4).** The holes are literal pool words of names the unit does not define;
our mac's listing has no word for them, and `literal_holes` fills only those whose name has one value in the symbol
lists. Counted over the held-out routines (`result.json` `literal_hole_reads`, `literal_hole_names`): 1025 reads of a
hole by an indirect word name a literal with one value (filled, 724 words); 328 name a literal that is not in the
version's symbol lists (MILLF 21, MODPI 18, SETST 15, STAB 15, LPOIN 12, ...: J20's T1BEX and T2BEX are SUBR .. RBUS
only in J20 and not in the J lists); 316 are direct reads (`MN (NAME`), which `literal_holes` does not fill; 4 have
no name in the MAC line. 457 hole words are left. Not changed in this round.

Measured after each step (the same held-out split; a corpus made fresh from the current tree):

| step | U41-U45 statements equal | names hidden | `*` share | proved | J statements equal | names hidden | `*` share | proved |
|---|---|---|---|---|---|---|---|---|
| round 16 code (1d0751a83), fresh corpus | 547 / 3407 (16.1 %) | 33.7 % | 20.1 % | 77 / 86 | 534 / 3280 (16.3 %) | 33.4 % | 22.7 % | 72 / 104 |
| + side rows, call names | 547 (16.1 %) | 33.8 % | 20.1 % | 77 | 543 (16.6 %) | 33.7 % | 22.7 % | 72 |
| + `0/\0`, GOSW | 573 (16.8 %) | 34.5 % | 19.4 % | 77 | 563 (17.2 %) | 34.4 % | 20.9 % | 72 |
| + skip return past several GOs (grammar path) | 573 (16.8 %) | 34.8 % | 19.2 % | 77 | 563 (17.2 %) | 34.7 % | 20.6 % | 72 |
| + K register | 578 (17.0 %) | 34.9 % | 18.9 % | 77 / 86 | 567 (17.3 %) | 34.8 % | 20.4 % | 72 / 104 |
| + routines in sections the marks leave out not scored | 578 / 3196 (18.1 %) | 37.2 % | 18.9 % | 77 / 83 | 567 / 3149 (18.0 %) | 36.3 % | 20.4 % | 72 / 99 |

No routine fails its proof. The last row only changes what is counted (8 routines out of the scores).

`*` kinds left in the grammar path's output, with the reason:

| shape | lines | reason |
|---|---|---|
| `*STZ L<n>`, `*STZ *+n` | 164 | a corpus fault: an ND-100 word the unit writes as a MAC name our mac does not know and the prelude does not define (`*PION`, `*STZTX`, `*LDATX`, `*STATX`) assembles as 000000 with no diagnostic. J06 BDOUT `*PION; POF; EXIT`: 000777 is 000000. Not looked into further |
| `*<number>` | 86 | words no flow reaches from the entries; which are data and which are code was not read (GUESS, NOT VALIDATED: J20 CHSIZ's after `MON 2XMSG` are code behind a skip return) |
| `*JPL I *+n`, `*JMP I *+n` | 67, 23 | a call or jump through a literal outside the routine's words; our npl keeps a routine's literals in its own words |
| `*IOF`, `*ION`, `*MST`, `*MCL`, `*POF`, `*PON`, `*IRW`, `*IRR` | 49, 45, 35, 16, 14, 8, 34, ... | our npl's code generator never writes them (only in `macwords.inc`); the sources write them as `*` lines too |
| `*LDX I (0`, `*LDA I (0` | 44, 20 | a global read through a literal hole that was not filled (step 4); the decompiler sees 0 |
| `*0` | 27 | data words of local declarations the data rule does not declare (J06 SETST `TRIPLE TADREG=TREG`, read by `LDF`/`STF`; J06 BDTOU `INTEGER POINTER LREG`); not looked into further |

Not done in this round: step 2 (DISP names from the load into B and X) and step 3 (local code words read or called,
`*JMP I (R<n>`).

## Round 18: a fresh corpus, B and X loads, the flow after EXITA and P+1, direct literal reads (same split, words only)

Every rule has a test that was seen failing against the round 17 code (`tools/npl/test_decompile_corpus.py` "B loads",
"B load names", "B load fields", "pool word after a call", "literal holes, direct read"; `tools/npl/test_disk_reverse.py`
"nothing falls through EXIT AD1", "P+1 skips the next word"). Our npl, our mac and `nplrev.c` were not changed.

**Step 0: the corpus made fresh after the matcher's tenth run (3d333035a), round 17's code.**
- J09 MC144 and U43 CATES make words now (the marks `8MT1`.. and `CAMA` are read); both are decompiled.
- The 164 `*STZ` lines: the ND-100 words the units write as MAC names (`*PION`, `*STZTX`, `*LDATX`, `*STATX`) now
  assemble to their symbol-list values. 86 `*STZ` lines are left; they are data words with small values (literal
  pools, local variables), not instructions. `*LDATX` (57) and `*STATX` (40) are new `*` kinds: our npl never writes
  these words (they are only in `macwords.inc`), the sources write them as `*` lines too.
- A new corpus fault, not fixed: a line `NAME/` sets the location counter to NAME's value. When NAME is a stand-in of
  the prelude (`98END=*;0`), that value is a small address in the unit itself, and the code after it is assembled over
  words already there. Our mac's `-L` listing prints each address's final word (`asm_list_flush` writes the image after
  every fixup), so the earlier lines get the later words: J12 ZXS12 `COPY SL DA` is listed as 000000. Addresses
  written twice per unit: J01 443, J04 597, J20 177, J21 88, J12 78, U30 76, U24 63 ... (U41 5, U42 10, U43 1, U44 2,
  J06 3, J09 1, J17 5, J23 8, J24 11, J25 3). The fix belongs to the prelude (`kernel-match.py`), not done here.

**Step 1: DISP names from the value B (and X) was loaded from** (`b_uses`, `bkey_fields`, `bkey_names`). The words
of each routine are read in address order; the key of B is the global it was loaded from (`LDA I (G` then `COPY SA DB`),
a literal (`LDA (4530`, `XSGRT=:B`), or a field of the datafield of an earlier key (`T:=DEDFA:=:B`); X the same. The
key is lost at a jump target and for the entry's B. A call keeps B (GUESS, NOT VALIDATED; only a key, the names are
checked by the score). The training units give **37 keys** only: a routine seldom loads B itself, the caller does.
Measured on the held-out units:

| DISP names | lines named | routines | U statements equal | J statements equal |
|---|---|---|---|---|
| family names (round 16) | 171 | 27 by family | 637 | 634 |
| B and X loads alone (+ round 15 unique names) | 40 | 6 by B load | 623 | 614 |
| only where both agree | 33 | 0 | 623 | 614 |
| both, a difference named by neither | 178 | 32 | 637 | 634 |

The two never name the same offset. The family names stay the default (`DC_DISP_MODE=fam`); the B-load names add 7
lines and no equal statement, so they are kept only as a switch (`DC_DISP_MODE=union`).

**Step 2: words that are read or called as local code.** Most `*JPL I L<n>` / `*LDA L<n>` were literal pool words the
flow took for code:
- after `EXIT AD1` (EXITA, `COPY AD1 SL DP`) and any other register operation into P, nothing falls through (U41/J06
  CBERS printed its literals as `*STZ *+55`, `*LDA L3`; now `A:=33513`, `A:=2000`);
- `P+1` (`RADD AD1 DP`) goes on two words further (U45 ITOFI `P+1; EXIT`: 38 `*` lines -> 13);
- the word after a call that the routine reads through I and that no jump goes to is the literal pool (the routine
  called does not return there: J06 TSTOW `L=:D; CALL ERRFATAL` as its last line).
Grammar path only: with the table path's literal pools the table's keys changed and J06 CTOBA and U44 DIALO got worse,
as the round 17 skip return did. `*JMP I (R<n>` (14) was not worked.

**Step 3: direct reads of a literal hole** (`LDA (NAME`): the literal holds NAME's address, so it is filled by the same
rule as the indirect reads (one value in the version's symbol lists). A direct read with no literal name of one value
leaves the word alone and does not stop an indirect read from filling it. Holes filled 588 -> 626, left 432 -> 394;
J17 HDLC is one run now and goes through the proved path (its `*` lines 9 -> 88: the table had guessed lines there).

**Joined statements.** UPDMB (U42, J20) now gives the proved `A=:T/\177400:=:T/\377+D` where the source writes
`A=:T; A/\177400; A:=:T; A/\377; A+D`, so fewer statements are equal although the words are right. Counted in the 40
training units: after `=:R` the operation is chained 50 times and starts a new statement 10 times; after `:=:R`, 9
and 8. So the layout by count is the chain the decompiler already writes; nothing changed.

| step | U41-U45 statements equal | names hidden | `*` share | proved | J statements equal | names hidden | `*` share | proved |
|---|---|---|---|---|---|---|---|---|
| round 17 (56176994d), old corpus | 578 / 3196 (18.1 %) | 37.2 % | 18.9 % | 77 / 83 | 567 / 3149 (18.0 %) | 36.3 % | 20.4 % | 72 / 99 |
| round 17 code, fresh corpus (3d333035a) | 637 (19.9 %) | 39.2 % | 20.9 % | 80 / 83 | 634 (20.1 %) | 37.0 % | 19.9 % | 74 / 99 |
| + B and X loads (default stays the family names) | 637 (19.9 %) | 39.2 % | 20.9 % | 80 | 634 (20.1 %) | 37.0 % | 19.9 % | 74 |
| + pool word after a call, EXITA | 633 (19.8 %) | 39.1 % | 20.6 % | 80 | 631 (20.0 %) | 37.0 % | 19.4 % | 74 |
| + P+1 | 638 (20.0 %) | 39.5 % | 20.1 % | 80 | 631 (20.0 %) | 37.0 % | 19.4 % | 74 |
| + direct literal reads | 638 / 3196 (20.0 %) | 39.5 % | 20.1 % | 80 / 83 | 614 / 3149 (19.5 %) | 36.5 % | 20.4 % | 75 / 99 |

No routine fails its proof. The last row's J loss is J17 HDLC alone, moved from the table's guesses to the proved path.

**`*` kinds left** (both paths, the side files of the last row), with the reason:

| shape | lines | reason |
|---|---|---|
| `*<number>` | 230 | words no flow reaches; some are the overwritten words of the `NAME/` fault above (GUESS, NOT VALIDATED: U42 001061 146105 beside `A:=0=:CURMES; EXIT`) |
| `*IRW`, `*IRR`, `*IOF`, `*ION`, `*MST`, `*MCL`, `*PON`, `*POF`, `*LDATX`, `*STATX`, `*2BANK`, `*SAT -n` ... | 71, 33, 57, 55, 20, 16, 23, ... | our npl's code generator never writes these words (only `macwords.inc`); the sources write them as `*` lines too |
| `*LDX I (n`, `*LDA I (n`, `*LDT I (n` | 70, 48, 18 | a read through a literal whose value has no single name (holes with no name in the symbol lists: MILLF, MODPI, SETST ...) |
| `*JPL I L<n>`, `*STZ L<n>`, `*MIN L<n>` | 59, 33, 19 | local words read, called or counted that are still not literals by the rules above; not read further |
| `*JPL I *+n`, `*JMP I *+n` | 45, 23 | a call or jump through a literal outside the routine's words; our npl keeps a routine's literals in its own words |
| `*BORA n Dr` | 52 | our npl's code generator never writes BORA |

## Round 19: the J listing quotes, made data names, GO FAR, the literal after a call (same split, words only)

Every rule has a check that was seen failing first: `tests/npl/test_nplrev_units.c` check_strip_listing_quotes,
`tests/npl/test_nplrev.c` words case 47, `tools/npl/test_decompile_corpus.py` "made data names" (five checks),
`tools/npl/test_disk_reverse.py` "the caller's data word after a call is the pool". Our npl and mac were not changed.

**Step 0: the J units compiled without the listing quotes.** `test_nplrev_units.c` now takes the leading quotes off
the unit lines that `prelude-L07.json` lists as `listing_quotes_removed`, after the prelude's lines, as the kernel
matcher does (`kernel-match.py` strip_listing_quotes). All 20 J units with a list are changed, with the same line
counts as the prelude (J07 32, J13 41, J25 37 ...). The U units have no list and do not change.

The J numbers fall. Measured with our npl on J17 alone (prelude, then one quote line at a time and all but one): with
the quote off line 406 (after `*"8DLP1+8DLP2+8DVE1+8DVE2`) or line 961 (`" @LIB OLDPIOC`), the compile ends in END OF
FILE inside a false `@LIB` (J17 407 `@LIB CXCPU-,` ...); the quote had made those lines text inside an NPL string. J17
keeps 6 of its 16 routines, J25 4 of 20. The cause is the `@` lines the J listings do not print (the @MAC / @LIB block
ends), which the kernel matcher is being fixed for; the decompiler takes the prelude as it is.

**Tried and withdrawn:** our mac's `-L` listing shows no word for a `)FILL` literal whose name is not defined at the
`)FILL` (mac_cmd.c cmd_fill writes it without emit(); U42 BDPUT 004220, the literal of BOSTAD). Filling those cells
from the image looked like a gain (J 464 -> 555 statements), but the image holds 0 there for a name the unit never
defines: the words were made up. They stay holes (`literal_holes`, as in round 18).

**Step 1, three rules:**
- **Made data names** (`made_data_names`): a variable read or written through a literal (an MRI with I, not JPL/JMP)
  whose value has not exactly one name in the version's symbol lists gets the outside variable `G<octal value>`; our
  npl writes a global scalar as `<mn> I (<name>` (OPND_FORM, npl.c:4078), and the proof takes the made name's one
  value as it takes a symbol-list name's. J06 MLVULOC `*LDA I (6` (MLVSAV, at the unit's address 6) is now `A:=G6`.
  Not for a value a call, a jump or a direct read also uses, nor past five characters. Switch: `DC_MADE_DATA=0`.
- **GO FAR** (nplrev.c, words only): `JMP I (NAME` to a name that is not an entry of the SUBR is `GO FAR NAME`
  (stmt.inc 1670-1675). Its `)KILL` line makes no word. J06 SETST `GO TSTOWFL` is now `GO FAR R36`.
- **The literal after a call that does not return** (`words_to_mac` reach_only_code): `code_kinds` already calls it
  data (round 18), but `words_to_mac` ran its own flow and fell through the JPL into it. It now takes the caller's
  kinds. J06 TSTOW: `*JPL I L1` three times and `*STZ *-163` -> `CALL R215` three times. Switch: `DC_REACH_CODE=0`.

| step | U41-U45 statements equal | names hidden | `*` share | proved | J statements equal | names hidden | `*` share | proved |
|---|---|---|---|---|---|---|---|---|
| round 18 code, today's prelude (HEAD) | 638 / 3196 (20.0 %) | 39.5 % | 999 / 4976 (20.1 %) | 80 / 83 | 604 / 3149 (19.2 %) | 36.2 % | 996 / 4651 (21.4 %) | 75 / 99 |
| step 0: listing quotes off | 638 (20.0 %) | 39.5 % | 999 / 4976 (20.1 %) | 80 | 464 / 3167 (14.7 %) | 30.9 % | 935 / 4319 (21.6 %) | 60 / 86 |
| + made data names | 638 (20.0 %) | 39.6 % | 907 / 4921 (18.4 %) | 80 | 464 (14.7 %) | 31.3 % | 917 / 4313 (21.3 %) | 60 |
| + GO FAR, the literal after a call | 638 / 3196 (20.0 %) | 39.6 % | 871 / 4921 (17.7 %) | 80 / 83 | 464 / 3167 (14.7 %) | 31.4 % | 911 / 4302 (21.2 %) | 60 / 86 |

No routine fails its proof. Statements equal do not move: the made names (`G6`, `R215`) are not the source's names.
The side files and `result.json` hold the last row.

**`*` kinds left** (last row, all held-out units), with the reason:

| shape | lines | reason |
|---|---|---|
| `*<number>` | 186 | words no flow reaches; step 2, not done this round |
| `*2BANK` | 115 | a SYMBOL-1 name the sources write as a MAC line (round 12); 126 with the J quotes off, 27 before: new J17/J22/J23 text, not read further |
| `*IRW`, `*IOF`, `*ION`, `*LDATX`, `*STATX`, `*MST`, `*PON` ... | 79, 52, 49, 49, 35, 38, 30 | our npl's code generator never writes these words |
| `*JPL I L<n>` | 39 | most in routines the grammar path refuses as "not one run" (table path, J20); not read further |
| `*JPL I *+n` | 48 | a call through a literal hole: the name has no single value, so the word is not in the corpus at all; no NPL can be proved for a word that is not there |
| `*BORA n Dr` | 52 | our npl never writes BORA |
| `*LDA I (n`, `*LDX I (n` left | 53, 28 (all LDA/LDX `*` lines) | among them `(0` reads in J06 that made_data_names did not take; not looked into |

Not done this round: step 2 (`*<number>` as declarations) and step 3 (layout).

## Round 20: the words no flow reached, the source layout, `*2BANK`, the J06 `(0` reads (same split, words only)

Every rule has a check that was seen failing with the rule switched off: `tools/npl/test_disk_reverse.py` "a call
through a literal into the routine reaches its target", "the local call target gets a label the literal names", "the
ELSE jump after a GO is code", "the ELSE jump after GO FAR is code", "statements after a GO are code", "the call table
after P+X is code", "a data word beside a variable gets a label"; `tests/npl/test_nplrev.c` words case 48;
`tools/npl/test_decompile_corpus.py` "a literal after CALL X; GO E is no skip return" and the "layout" checks. Every
form was compiled with our npl first. Our npl and mac were not changed.

**Step 0: the current tree.** U41-U45 638 / 3196 (20.0 %), names hidden 39.6 %, `*` 17.7 %, 80 / 83 proved: the same as
round 19. J 464 / 3179 (14.6 %), 31.3 %, 21.2 %, 60 / 87: J09 now has one more routine with words (12 statements),
nothing else moved. J17 and J25 still have no routine in the corpus. The measured `@LIB` rules (npl-lib-blocks-2026-12-20.md)
did not bring them back: the real NPL-1896D itself runs J17 to END OF FILE with the quotes off, and ours is byte-equal.
That loss comes from the corpus text, not from our npl, and it is not won back by changing the text.

**Step 1: the 216 `*<number>` lines.** Read one by one; most were not data but code no flow reached:

| what the words were | lines | rule | measured with our npl |
|---|---|---|---|
| code reached only through `CALL FAR LAB` / `GO FAR LAB` to a label of the same SUBR (U41 SPLRE: STPOTTABLE, MBCLBITS, ESPLRE) | 110 | the flow follows `JPL I` / `JMP I` through a literal whose value lies in the routine; the target gets a label and npl-rev reads `JPL I (,n` as `CALL FAR Ln`, `JMP I (,n` as `GO FAR Ln` | `BB: A:=1; EXIT` / `CALL FAR BB; GO FAR BB` gives `JPL I (,BB`, `JMP I (,BB` |
| data words in a run of local variables that nothing reads (U43 `INTEGER SAVT, SAVA, SAVD`; J24 STSLI's literal pool with unread words; J20 `INTEGER TREG,AREG,DREG,XREG`) | 23 | a run of data words in which the routine reads or writes a word: every word of the run gets a label, so npl-rev declares each one | the 40 training units declare data among code with INTEGER 713 times (no value) and 49 times (with one), with DATA 46 times, as a `*` number line 8 times |
| ELSE's jump after a GO (U43 `GO CLBF` / `ELSE`, `GO TO10Q` / `ELSE`) | 12 | a reached JMP, then a direct forward JMP nothing reaches, then a word the IF's false jump goes to | `IF A=0 THEN` / `GO CC` / `ELSE` / `A:=1` / `FI` gives `JAF ,1`, `JMP CC`, `JMP ,2`. With `GO CC ELSE` on one line the `JMP ,2` is left out: our npl drops ELSE's jump only when the GO is on the same line |
| statements after a GO that nothing jumps to (dead code in the source: J20/U42 BYTGE `GO CONT` / `A:=0=:CURMES; EXIT`) | 24 | a reached JMP or EXIT, then at most 8 words nothing reads or jumps into, the last an EXIT or a direct JMP: code | the source's own lines |
| the call table after `P+X` (U43 DDRIV `CALL RTACT; P+X` / `CALL ID10; GO DDRIVER` ...) | 13 | every JPL and JMP word right after `RADD SX DP` is reached, as the GOSW list was; the word after the last `CALL X; GO E` that the routine reads through I is the literal pool, not the skip return's code | `P+X` is `RADD SX DP`; each `CALL X; GO Y` is `JPL I (X`, `JMP I (Y` |

`*<number>` lines left: 34. Each with its reason:

| where | lines | reason |
|---|---|---|
| U41 SPLRE after `GO NOTSET`, after `GO NOVERLAP` | 4 + 8 | dead code that falls into the next label instead of ending in a jump; the same shape as a data run, so not taken. The second run holds `*2REMP`, `*2INSP`, `*LDASG`, `*STACM`: MAC names our corpus assembly gives 0 or a small number (not looked into further) |
| J20 CHPAR after `CALL WT10; IF T<0 GO DRIVER` | 9 | not reached after the JPL; why was not found (GUESS, NOT VALIDATED: the word after the call is read through I somewhere, so the round 18 rule calls it the pool) |
| J07 RTON | 4 | `JPL I *+0` words: literal holes, the call's literal is not in the words |
| one lone data word nothing reads (U41 SSSWP `INTEGER XREGG`, J06 BDTOU `INTEGER POINTER LREG`) | 2 | data, but a run with no read is not taken as data: dead code has the same shape |
| J11 NACCO after `GO SUITE` (`MIN X.S1; 0/\0`), J20 DRXAC after `GO RETU` (`MIN "LREG"`) | 2 + 1 | dead code that falls into a label |
| U42 CLODA `RETU: GO LREG` after `GO L3` | 1 | a label no jump of the routine goes to; not read further |
| U43 PHLOG `*2` after the last EXIT | 1 | a pool word nothing reads; not read further |
| U44 DIALO `LV11B; *TRA PGC` | 1 | a table-path routine ("not one run"); not read further |
| U45 ITOFI `P+1; EXIT` | 1 | the EXIT that `P+1` skips; the flow goes two words on, so nothing reaches it |

**Step 2: layout.** Counted in the 40 training units:

| form | in the training units | the other way |
|---|---|---|
| a label on the line of its statement (`NOTSET: MIN CCPOTADDR`) | 3846 | 273 on a line of their own |
| an IF with one statement in its THEN part and no ELSE on one line (`IF X.NLINK >< 0 THEN CALL ERRFATAL FI`) | 629 | 77 on three lines |
| `INTEGER V` with no value for a word 0 | 713 | 49 with `:=` |

`layout` (decompile-corpus.py) rewrites npl-rev's text; the text is proved again, and npl-rev's own lines are used when
that proof fails (none failed). Each form alone and together, same split:

| forms | U statements equal | names hidden | J statements equal | names hidden | kept |
|---|---|---|---|---|---|
| none (end of step 1) | 688 | 41.6 % | 470 | 31.6 % | |
| label | 682 | 42.4 % | 474 | 32.6 % | no: 6 fewer equal on U41-U45 (the made label `L5:` is not the source's name, so "L5: MIN X" no longer equals "NOTSET: MIN X" while "MIN X" did) |
| if1 | 689 | 41.6 % | 471 | 31.7 % | yes |
| int0 | 688 | 42.6 % | 470 | 31.8 % | yes |
| label, if1, int0 | 683 | 43.6 % | 475 | 33.0 % | |
| if1, int0 (default) | 689 | 42.6 % | 471 | 32.0 % | |

`DC_LAYOUT=label,if1,int0` switches the label form on. Not done: column 8 with +3 indents (the score takes blanks away,
so it cannot be measured here); `;` joins beyond what npl-rev already joins; `CALL X; GO ERR` was already one line
(npl-rev joins a GO to the statement before it).

**Step 3: `*2BANK`.** 2BANK is a name in SYMBOL-1 (L07 and J): `2BANK=174200`, `1BANK=174000`. 174200 is the word
`BSET ONE 0` (our decoder, proved over all 65536 words with our mac). Our npl can write it: `0 BONE 0` gives
`BSET ONE 0`, and `0 BZERO 0` gives `BSET ZRO 0` (= 1BANK), measured. The 40 training units write `*2BANK` 244 times and
`0 BONE 0` never, so the name is the sources' form; npl-rev was not changed. Of the 126 `*2BANK` lines in the output only
3 stand on a 174200 word. The other 123 are table-path guesses (J22 and J23 WIDIS, "no entry address", 94 of them): the
table maps `BSET ONE $1` to `*2BANK` 80 times of 141, but also `MIN $1` (10 of 61), `STA I $1` (7 of 50), `STATX` (4 of
14) and others. A training line `*2BANK` paired with a MIN or STA word is a fault in the training pairs (GUESS, NOT
VALIDATED: the round 18 `NAME/` fault, later code assembled over earlier words). Not fixed this round.

**Step 4: the J06 `(0` reads.** J06 SETST `*LDX I (0`, `*ADD I (0`, STOWF `*LDA I (0`: the literal is TSTADD. In
our corpus assembly the prelude declares it `TSTAD=*;0` as the unit's first word (J06.mac line 8), so the literal holds
0; the J symbol list has `TSTAD=000045`. `made_data_names` made `G1` for TSBANK (the next word) but not `G0`. Why was
not found (GUESS, NOT VALIDATED: value 0 also falls in its "calls" set, perhaps through another literal hole holding 0).

Measured after each step (same split):

| step | U41-U45 statements equal | names hidden | `*` share | proved | J statements equal | names hidden | `*` share | proved |
|---|---|---|---|---|---|---|---|---|
| step 0: round 19 code, today's tree | 638 / 3196 (20.0 %) | 39.6 % | 871 / 4921 (17.7 %) | 80 / 83 | 464 / 3179 (14.6 %) | 31.3 % | 911 / 4306 (21.2 %) | 60 / 87 |
| + CALL FAR / GO FAR to a local label | 669 (20.9 %) | 40.8 % | 777 / 4913 (15.8 %) | 80 | 465 (14.6 %) | 31.3 % | 911 / 4306 (21.2 %) | 60 |
| + data runs | 669 (20.9 %) | 40.8 % | 764 / 4914 (15.5 %) | 80 | 465 (14.6 %) | 31.3 % | 901 / 4307 (20.9 %) | 60 |
| + ELSE after GO | 676 (21.2 %) | 41.2 % | 755 / 4915 (15.4 %) | 80 | 465 (14.6 %) | 31.3 % | 901 / 4307 (20.9 %) | 60 |
| + P+X call table, literal after CALL; GO | 680 (21.3 %) | 41.3 % | 743 / 4908 (15.1 %) | 80 | 465 (14.6 %) | 31.4 % | 891 / 4297 (20.7 %) | 60 |
| + dead statements after a GO, ELSE after GO FAR (end of step 1) | 688 (21.5 %) | 41.6 % | 737 / 4910 (15.0 %) | 80 | 470 (14.8 %) | 31.6 % | 879 / 4308 (20.4 %) | 60 |
| + layout if1, int0 (step 2) | 689 / 3196 (21.6 %) | 42.6 % | 737 / 4846 (15.2 %) | 80 / 83 | 471 / 3179 (14.8 %) | 32.0 % | 879 / 4260 (20.6 %) | 60 / 87 |

No routine fails its proof. The `*` share rises a little in the last row only because the one-line IFs make fewer
statements; the `*` lines are the same 737 and 879. The side files and `result.json` hold the last row.

## Round 21: what differs in proved routines, four layout forms, the `*2BANK` pairs, the routines not proved (same split, words only)

Every rule has a check that was seen failing first (`tools/npl/test_decompile_corpus.py`: the "layout" checks of round
21 and "literal holes, a number"). Our npl, our mac and `nplrev.c` were not changed. `DC_DUMP=FILE` writes every scored
routine (source lines, output lines, which path) to FILE; it changes no output.

**Step 0.** The current tree gives round 20's numbers exactly: U41-U45 689 / 3196, J 471 / 3179.

**Step 1: the source statements of proved routines that are not equal.** Per routine, the source statements and ours are
lined up (longest common subsequence); in each gap they are lined up again with names hidden and blanks taken away.
A pair equal then is "name only"; a gap equal once joined is "joined/split"; every other source statement is counted by
its kind. After the step's rules (the default of the last row below):

| kind | U41-U45 | J |
|---|---|---|
| name only: our name is not the source's | 673 | 245 |
| differs: a plain statement | 614 | 329 |
| differs: an IF line | 245 | 104 |
| differs: a `*` line | 200 | 72 |
| differs: a GO | 98 | 46 |
| differs: a CALL | 84 | 66 |
| differs: a declaration | 65 | 52 |
| joined or split differently, same text | 37 | 8 |
| differs: a quoted word | 31 | 10 |
| differs: FI, OD, ELSE | 25 | 12 |
| differs: DO, WHILE | 15 | 1 |

"Name only" by the name we wrote:

| our name | U41-U45 | J |
|---|---|---|
| a made label `L<n>` | 365 | 105 |
| a made DISP name `D<n>` | 110 | 45 |
| the source name is longer than 5 characters (the words keep 5) | 84 | 43 |
| a made call name `R<n>` | 76 | 24 |
| another name chosen | 22 | 16 |
| a made data name `G<n>` | 14 | 12 |

None of these names is carried by a word, so counts in the training units cannot decide them. Among the "differs"
rows the most frequent shapes that the words do decide were counted in the 40 training units:

| form | in the training units | the other way | layout name |
|---|---|---|---|
| a statement starts with the name it loads (`TDBTPT=:D SHZ -1`) | 1295 | 37 with `A:=` written | `aload` |
| a condition starts with the name it loads (`IF BUFFID=0`) | 918 | 3 with `A:=` written | `aload` |
| a register copy written `D=:X` | 398 | 8 written `X:=D` | `rstore` |
| `DO WHILE c` on one line | 152 | 9 on two lines | `dowhile` |
| a run of 2 to 4 `*` instructions on one line (`*MST PID; MST PIE`) | 190 | 41 on more lines | `star4` |
| `IF c THEN x ELSE y FI` on one line | 49 | 64 on five lines | not decided |

Measured with our npl first: `A:=V` and `V` give the same `LDA V`; `X:=D` and `D=:X` give `COPY SD DX` and `COPY DX SD`,
one word; `DO` / `WHILE A><0` and `DO WHILE A><0` the same text; `*MST PID; MST PIE` is one MAC line our mac reads as two
words. Every laid-out routine is proved again, and npl-rev's own lines are used when that proof fails (none failed).

`star4` first joined every `*` line and lost 17 equal statements on the J units: it joined words our npl writes but
npl-rev could not read yet (`*STF L1`, `*LDX I (0`, `*JPL I *+13`), where the sources write NPL. It now joins only
words our npl's code generator never writes (not in the inventory below).

| layout forms | U statements equal | names hidden | J statements equal | names hidden | kept |
|---|---|---|---|---|---|
| if1, int0 (round 20) | 689 | 42.6 % | 471 | 32.0 % | |
| + dowhile | 693 | 42.8 % | 471 | 32.0 % | switch only: J does not move (one DO WHILE in the J output, its WHILE condition differs anyway) |
| + aload | 705 | 45.2 % | 479 | 32.7 % | yes |
| + rstore | 691 | 42.7 % | 485 | 32.4 % | yes |
| + star4 (machine-only words) | 710 | 43.3 % | 471 | 32.0 % | switch only: J does not move (one routine +1, one -1) |
| all six | 732 | 46.1 % | 493 | 33.2 % | |
| if1, int0, aload, rstore (default) | 707 | 45.3 % | 493 | 33.2 % | |

`DC_LAYOUT=if1,int0,aload,rstore,dowhile,star4` switches the two others on.

**Step 2: the `*2BANK` table pairs.** The round 20 guess (the `NAME/` overwrite fault) was checked and is wrong. Of the
118 training records whose source line is `*2BANK`, 71 have the word `BSET ONE 0`; 47 do not, and 44 of these are in U21
(also 3 in U20, U26, U35). Their MAC lines are not `2BANK` at all: U21 PRIMH line 1199 `*2BANK` carries
`JPL I (SUSPR`, and its `2BANK` MAC line is given to line 1200. From U21 line 1180 on, every line of the unit carries
the MAC lines of the line before it.

The cause, measured with our npl: U21 line 1179 is 128 characters long. The real compiler reads at most 127 characters
of a line and counts the rest as a line of its own (`npl.c` 637-660 and 1361-1365, `ts->extra_lines`; measured on
U02, U06, U21). Our npl's diagnostics take that extra line off again (`npl.c` 2495, `at->line - at->extra`), but its
line map does not: `stmt.inc` 3552 sets `c->curline = t->line`. Probes: a 126 or 127 character line leaves the next
statement on its own number; a 128 character line moves every later number up by one. So the map gives the compiler's
line count, not the text line. Lines of 128 or more characters are in U02, U06, U21 and J03 (one each). Only
U21 has corpus records after its long line: U02's and U06's long lines come after their last record, and J03 has none.
Corrected in round 22: this paragraph first said "1485 of the 26,914 corpus records are shifted". That number counted
every U21 record after line 1179 (all 37 routines), also the records with no MAC line. Recounted on round 22's corpus:
1484 records after that line, 1219 of them with MAC lines. No held-out routine is touched.

Not fixed: the fix belongs in our npl's line map (`src/npl/compiler`, outside this round's scope). Taking the
extra lines off in the corpus harness instead would hide the compiler's fault. The proposed fix (GUESS, NOT VALIDATED:
not compiled or run) is `c->curline = t->line - t->extra` at `stmt.inc` 3552, as the diagnostics do.

**Step 3: the routines not proved.** One rule: a literal written as an octal number holds that number
(`literal_holes`). U41 SGMTY's `)FILL` pools hold `(377`, `(17`, `(7400`, `(10` beside `(RTREF` and `(DECO`, which the
unit does not define; our mac lists no word for the whole pool (round 19), so the routine was no run. Holes filled
624 -> 714 (all units, training included), left 474 -> 384. SGMTY is now proved: U statements equal 707 -> 715. The J
statements stay at 493; three J table-path routines guess a little differently with the new words (J06 BISIZ loses one
names-hidden statement).

The reason for every routine still not proved:

| routine | reason |
|---|---|
| U41 SGAND | 4 literal cells with no word; the one read found comes from a word that is itself in a `)FILL` pool; not read further |
| U44 DIALO | 33 literal cells with no word: names the unit does not define (CCTAC, CABFU, CCDAD, XDLXD ...) |
| J06 CTIBA, CTOBA, BISIZ | literal cells of routines in other units (SNDBU, CREME, PUTPO, GETPO, LDAB, MLVUL ...) |
| J16 HODIN | 38 literal cells: MODPI and the driver tables (IBM1, HASP3 ... UTS0) |
| J20 (19 routines: CREME .. CTRME) | 1 to 7 literal cells each: SETST, STAB, STTB, LDTB, LDAB, T1BEX, MLVLO, BRSTA, IEDCH, CNVER, WORDP, GETPO, SNDRF, SNDRE |
| J22 WIDIS, J23 WIDIS | no entry address: the entry is the MAC line `WIDIS, JMP WISTA` before the SUBR (J22.mac line 82), outside the routine's own words |
| J09 PT3MC | one word, no entry address inside it; not read further |

The names of the literal cells are in neither of the version's symbol lists (`literal_hole_reads`: 596 reads of a name not
in the lists). On a disk those cells hold the linked value; in the corpus our mac assembles one unit and has none. None
of these is a form our npl's grammar cannot express. J17 and J25 are not counted (round 20).

| step | U41-U45 statements equal | names hidden | `*` share | proved | J statements equal | names hidden | `*` share | proved |
|---|---|---|---|---|---|---|---|---|
| step 0: round 20 code | 689 / 3196 (21.6 %) | 42.6 % | 737 / 4846 (15.2 %) | 80 / 83 | 471 / 3179 (14.8 %) | 32.0 % | 879 / 4260 (20.6 %) | 60 / 87 |
| step 1: aload, rstore | 707 (22.1 %) | 45.3 % | 737 / 4846 (15.2 %) | 80 | 493 (15.5 %) | 33.2 % | 879 / 4260 (20.6 %) | 60 |
| step 3: number literals | 715 / 3196 (22.4 %) | 46.2 % | 740 / 4944 (15.0 %) | 81 / 83 | 493 / 3179 (15.5 %) | 33.1 % | 881 / 4262 (20.7 %) | 60 / 87 |

No routine fails its proof. The side files and `result.json` hold the last row.

## Round 22: the line map fixed, names from the unit's entries and the training sources, stores split (same split, words only)

Every rule has a check that was seen failing first (`tools/npl/test_decompile_corpus.py`: "made call names unit
entry", "long names mined", "long names layout", "split after a memory store", "xload", "ifelse"). Our npl, our mac and
`nplrev.c` were not changed in this round. Each laid-out routine is proved again (128 proved, none fell back).

**Step 0: today's tree** (19f20d96b: our npl's line map after a line of 128 or more characters). The corpus was built
again: 26,913 records (26,914 in round 21). All 118 training records whose source line is `*2BANK` now have the MAC line
`2BANK`. The table's key `BSET ONE $1` now gives `*2BANK` 134 times of 141 (80 in round 21), and no other key gives
`*2BANK` among its 5 most used forms (40 times in round 21: `MIN $1`, `STA I $1`, `STATX` ...). `*2BANK` lines in the
output: 126 -> 9 (the side files). `*` lines in the output: J 881 -> 769, U41-U45 740 -> 738. Which routines the 117
fewer `*2BANK` lines came from was not counted (round 20 put 94 of them in J22 and J23 WIDIS).

**Step 1: names.** Measured on U41-U45 and the J units, in proved routines, our name against the source's in the
statements that differ only by a name:

| our name | how a name was looked for | right | wrong | kept |
|---|---|---|---|---|
| made call name `R<n>` | the called address is the entry of another routine of the same unit, and that entry's name is in the version's symbol lists (on a disk: the lists' name at that address) | U 65 (U42 CREMES, SNDBUF, WORDPUT ...) | U 11 (see below), J 0 right of 24 (J's call values are not entries of the unit) | yes |
| made label `L<n>` | address: the routine's entry gives the step from our assembly to the kernel address (entry address in the lists minus entry address in the words); a label at that kernel address with one name in the lists | training units 29 | training units 97 | no |
| made label `L<n>` | the entry of another routine of the same unit | 0 | 17 | no |
| made DISP name `D<n>` | the offset's value with one name in the symbol lists | none: every offset value has several names in the lists (U 81, J 43 cases) | | no |
| a name longer than 5 characters | the one long form in the 40 training units' sources whose first 5 characters no other long name shares and that is never a whole name itself (1617 such names) | U 27, J 17 | 0 | yes |

The symbol lists hold no name longer than 5 characters (SYMBOL-1/2, FILSYS, RTLO, XMSG; N500 holds 3: FP2ENT, CNVWADR,
CNVBYADR). Labels: the symbol lists hold global names only; our assembly of a unit does not lie at the kernel's distances
(the step from our address to the kernel's drifts inside a unit). So made labels stay made. The 11 "wrong" `R<n>` cases
were counted by lining up statements with names hidden, and every `CALL N` looks the same there. One was read: U42 BB4IN
`CALL R1267` lined up with the source's `CALL SNDREJ`, but 1267 is CNVER's entry (U42.mac line 933, `CNVER=*` at 001267)
and SNDREJ's is 3731. So at least that one is a pairing fault of the count, not a wrong name. The other 10 were not read.

**Step 2: what else differs.** Counted with the same pairing (DC_DUMP; proved routines). After step 1 the source
statements that differ, by kind (U41-U45 / J): a plain statement 692 / 336, name only 658 / 229, an IF line 273 / 104,
a `*` line 212 / 73. A plain statement that differs is:

| sub-kind | U41-U45 | J |
|---|---|---|
| a label on its line in the source (`EROUT: A=:DERROR`), and the statement after it differs too | 262 | 118 |
| a label on its line in the source; the statement itself is ours | 100 | 50 |
| a part of a longer chain of ours (`TDBTPT+2=:TDBTPT` inside `A=:CTTYP:=TDBTPT+2=:TDBTPT:=REMSIZ-2=:REMSIZ`) | 130 | 58 |
| a name where ours has a number | 15 | 5 |
| other | 181 | 104 |

The label rows wait for the source's label names (round 20: the made label breaks the equal statement). Counted in the
40 training units and kept:

| form | in the training units | the other way | layout name | kept |
|---|---|---|---|---|
| a store into memory, then a new load of A: two statements (`TDBTPT+2=:TDBTPT` / `REMSIZ-2=:REMSIZ`) | 479 | 108 written `=:V:=` in one chain | `split` | yes. After a store into a register the chain is kept (234 chained, 142 split); a chain in another register than A is not split (not counted) |
| a field through X or B starts its statement or condition (`IF X.NLINK >< 0 THEN`) | 223 statements, 221 conditions | 1 with `A:=` written | `xload` | yes (names hidden moves, equal statements do not: the field names are made) |

The IF lines that differ are mostly names (`X.NLINK` against `X.D5`), quoted constants (`BIT "0"` against our `BIT 0`:
the words carry 0), and conditions the source writes as an expression (`IF A+1<0` against our `A+1` / `IF A<0`). The
last kind was not counted.

**Step 3: `IF c THEN x ELSE y FI` on one line.** In the training units the length of the one-line text predicts it:

| shape (training units) | on one line | on five lines |
|---|---|---|
| at most 48 characters on one line, no `*` line, at most 2 statements in x and y | 37 | 17 |
| any other | 12 | 40 |

The rule (`ifelse`) is right on 77 of the 106 training IFs, against 57 for "always five lines". On the held-out units the
output has 24 (U41-U45) and 28 (J) fewer statements with it, and no equal statement changes (the joined IFs differ in names or in a statement),
so it stays a switch: `DC_LAYOUT=if1,int0,aload,rstore,long,split,xload,ifelse`.

Measured after each step (same split):

| step | U41-U45 statements equal | names hidden | `*` share | proved | J statements equal | names hidden | `*` share | proved |
|---|---|---|---|---|---|---|---|---|
| round 21 | 715 / 3196 (22.4 %) | 46.2 % | 740 / 4944 (15.0 %) | 81 / 83 | 493 / 3179 (15.5 %) | 33.1 % | 881 / 4262 (20.7 %) | 60 / 87 |
| step 0: line map fixed, corpus built again | 718 (22.5 %) | 46.4 % | 738 / 4951 (14.9 %) | 81 | 506 (15.9 %) | 34.7 % | 769 / 4280 (18.0 %) | 60 |
| + calls named by the unit's entries | 721 (22.6 %) | 46.5 % | 739 / 4965 (14.9 %) | 81 | 506 (15.9 %) | 34.7 % | 769 / 4280 (18.0 %) | 60 |
| + long names (`long`) | 744 (23.3 %) | 46.5 % | 739 / 4965 (14.9 %) | 81 | 523 (16.5 %) | 34.7 % | 769 / 4280 (18.0 %) | 60 |
| + `split` | 752 (23.5 %) | 47.3 % | 739 / 5015 (14.7 %) | 81 | 530 (16.7 %) | 35.0 % | 769 / 4296 (17.9 %) | 60 |
| + `xload` (default) | 752 / 3196 (23.5 %) | 47.4 % | 739 / 5015 (14.7 %) | 81 / 83 | 530 / 3179 (16.7 %) | 35.1 % | 769 / 4296 (17.9 %) | 60 / 87 |
| + `ifelse` (switch only) | 752 | 47.4 % | 739 / 4991 (14.8 %) | 81 | 530 | 35.1 % | 769 / 4268 (18.0 %) | 60 |

`DC_UNIT_ENTRIES=0` switches the call names off. The side files and `result.json` hold the default row.

## Round 23: a fault in our mac's listing, call names by address, labels, IF forms, the 006-S3FS bar

**Step 0: the call names, paired by address.** The side files give every word's address with the source line and our
line that start there. A source line's k-th JPL word is its k-th `CALL`, the same for our line. Our names were taken
from two runs, with and without `DC_UNIT_ENTRIES`, and the source name was compared at the same word.

Read on round 22's code: 116 calls are named by the unit's entries. 105 are right, BB4IN `CALL CNVER` among them.
The other 11 are no naming fault:
- 1 is right but cut: the side file shows only 50 characters of the source (`CALL LOA..`, LOADBYT).
- 10 come from a fault in our mac's listing: BISIZ `CALL CREME` for the source's PUTPOOL, and 9 in U42 CTOBA.

The fault: `src/mac/src/mac_cmd.c` cmd_fill writes the cell of a `)FILL` literal whose name is not yet defined
straight into memory, without `emit()`. So the `-L` row leaves it out, and that row prints only its first address and
then its words. Every word after such a cell was read one address too low. Example, U42 CTOBA:
- the row at 001551 lists 000000 000132 000014 ...;
- the image has 000000 at 001551, the cell of `(CLODA` at 001552 (patched with 001721 when CLODA is defined), and
  000132 (SNDBUF) at 001553;
- the reader put 000132 at 001552, so `JPL I (CLODA` read SNDBUF's address.

The real MAC's listing has no word column, so the rule is the object's. The fix is in cmd_fill: the cell is recorded
in the listing at its address, and the row shows the value patched in later. Test: `test_mac.c` [16], "row: )FILL lists
the forward cell" (failed first; mac_unit 800 of 800).

With every cell now a word, the corpus reader takes out the cells of names the unit does not define
(`outside_literals`, its check failed first). In one unit's assembly such a cell holds no linked value, so
`literal_holes` fills it from the symbol lists as before. Holes filled: 714 -> 563. Holes left: 384 -> 249.
After the fix: 124 calls named by the unit's entries, 122 right, and the other 2 are the cut source text (LOADBYT,
PUTPOOL). No naming rule changed.

The routines whose proof changed were proved before against words at the wrong addresses:
- U41 SGAND, U44 DIALO: now proved (U 83 of 83).
- J06 BBREC, BCESC, BDTOU, BSDAE, BSTTY, BTMOD, CTMOD and J20 CRHEO: now not one run. Their holes are outside names with
  no single value in the lists (SNDBU, CREME, LDAB, STAB ...).

**Step 1: labels** (proved routines; a source label lined up with ours at the same word, our label rows read with it):

| | U41-U45 | J |
|---|---|---|
| source labels | 287 | 120 |
| ours has a label at that word | 242 | 100 |
| ... with the source's name (the entries) | 103 | 73 |
| ... a made `L<n>` where the source has a name | 138 | 27 |
| no label of ours at that word (no jump goes there) | 45 | 20 |
| ours has a label where the source has none | 90 | 24 |

So the place is right for 242 of 287 and 100 of 120; only the name differs for the made ones. Training units: 1801
label lines. 452 are the routine's own entry name, 98 start with the routine's first 3-4 letters, and 197 are letters
then digits. 1438 names are distinct; the most used are OUT 62, ERR 43, L1 27, FELLS 20, RETU 16.

Behind the 138 made U labels the source has RETU 18, ECHEC 8, FELLS 5, ERR 5, CNXE 5 ...:
- none starts with its routine's first 3 letters, and 12 are letters then digits;
- J's 27: 14 letters then digits (MOSI1..MOSI6, MOS1..MOS7, one routine).

No pattern predicts the name, so the made names stay.

**Step 2: IF forms.** Counted in the training units:
- `BIT n` 140, `BIT name` 485, `BIT "n"` 22. The words carry only the number, and a name was the round 13 fault, so
  no change.
- `A+n` / `A-n` and then an IF on A: one condition (`IF A+1<0`) 29 times, two statements 7 times.
  - Our npl gives the same words for both (probe: `AAA 1`, `JAP`; `AAA 177775`, `SKP DA UEQ`, `JMP`).
  - Layout form `ifexpr` (A only; T and X not measured). Check "layout: A+n joins the IF that tests A" failed first.
  - Measured: U 750 -> 752 (U44 MONTH), J 515 -> 515. Not better on both sets, so a switch only: `DC_LAYOUT=...,ifexpr`.

**Step 3: 006-S3FS against the bar.** This is `npl-reverse-disk-2026-12-20/generated-disk-L07.json`. It was made by the
code of commit 2026-12-20 10:58. `disk-reverse.py` and `nplrev.c` have changed since, and the browser file it needs is
not on this machine, so it was not made again: the counts are that file's, not today's.

| shortfall against the bar | count |
|---|---|
| routines in the segment, each its own SUBR..RBUS | 240 |
| ... with `*` lines | 236 |
| no whole-segment text: gaps between the routine spans | 91 gaps, 24,805 words |
| spans that overlap the one before | 89 |
| data written as `*<number>`, not declarations | 1246 |
| location lines (`*+N/`, `N/`) | 771 |
| outside names as `*NAME=value`, not declarations | 265 |
| instructions as `*` lines (LDA 1596, STA 996, JPL 916, LDX 701, LDT 505, JMP 396 ...), none with a reason | 8879 |

Measured after each step (same split, words only):

| step | U41-U45 statements equal | names hidden | `*` share | proved | J statements equal | names hidden | `*` share | proved |
|---|---|---|---|---|---|---|---|---|
| round 22 | 752 / 3196 (23.5 %) | 47.4 % | 739 / 5015 (14.7 %) | 81 / 83 | 530 / 3179 (16.7 %) | 35.1 % | 769 / 4296 (17.9 %) | 60 / 87 |
| mac listing fixed, `outside_literals` | 750 (23.5 %) | 47.7 % | 810 / 5201 (15.6 %) | 83 / 83 | 515 (16.2 %) | 33.3 % | 715 / 4284 (16.7 %) | 52 / 87 |
| + `ifexpr` (switch only) | 752 | 47.8 % | 810 / 5193 | 83 | 515 | 33.3 % | 715 / 4282 | 52 |

The side files and `result.json` hold the second row. The J numbers are lower because the round 22 proofs of 8 J
routines were against words at the wrong addresses.

## Proof context re-check (2026-12-21)

`disk-reverse.py`'s `words_to_mac` (used here) now writes one literal text per pool word
(`npl-segment-006-S3FS-2026-12-21/README.md` section 3). Re-run on the same corpus, old code and new code, same
build: `result.json` byte-equal, so no number on this page changes because of it.

| | U41-U45 statements equal | `by_grammar` in result.json | J statements equal | `by_grammar` |
|---|---|---|---|---|
| old code, today | 748 / 3196 | 83 / 83 | 542 / 3179 | 60 / 87 |
| new code, today | 748 / 3196 | 83 / 83 | 542 / 3179 | 60 / 87 |

GUESS, NOT VALIDATED: `by_grammar` is the "proved" column of the tables above; not checked in the code. These are not the round 23 numbers (750 and 515 / 52) because the corpus was made again today from the current npl
and units. What else changed since round 23 was not looked into.

## Inventory: what our npl's code generator emits

Read from the code generator for round 13, and spot-checked against the code: the line numbers of REL_FORM, MEM_MN, small() and the RAND row were checked. The templates used by the round 13 rules were also measured with our npl (the table above). Rows marked GUESS were not validated.

Line numbers in stmt.inc sections 9 and 12 that cover a range are approximate to a few lines; single numbers were checked with grep. Read from src/npl/compiler (npl.c, expr.inc, stmt.inc) on 2026-12-20. Paths are repo-relative. Line numbers are those of the files as read.

### 0. Line layout and how fields are written

- One instruction line is an 80-char image (npl.c:1960-1996): mnemonic col 0, `,X` col 4, ` I` col 6 (so `I` at col 7), `,B` col 8, the "D/cc field" col 10, `(` col 13, argument col 14. Trailing blanks cut. `emit_zero_cmd(mn, f6, f10, arg)` (npl.c:4000) puts f6 at col 6, f10 at col 10, arg at col 14. Below `<S r>`/`<D r>` mean the text `S`/`D` + register name (rfield, expr.inc:5): SA SX ST SB SL SD SP, DA DX DT ... (REGNAME npl.c:138).
- Every number the generator writes is `octal()` = 16-bit two's complement octal, no sign (npl.c:1997): -1 -> `177777`, -3 -> `177775`.
- "small" = -128..127 decimal = octal -200..177 (npl.c:2002).
- Generated labels: `,%04o` (`,0001`, `,0010`), restart at 1 in every SUBR and after RBUS (npl.c:2013, stmt.inc:2600, 2849). Defined as 14 blanks + `,0007=*` (npl.c:2028).
- **Symbol vs number rule (important).** A SYMBOL constant, a `-SYMBOL`, and a DISP name used as a value are folded to O_CONST before code is made (npl.c:3545-3556, ~3840, 3856-3860; probe KB12: `A:=-FIVE` -> `SAA 177775`). So every *value* field in an instruction (SAx/AAx operand, `(literal` from a number, BSET/BSKP bit field, shift count, FOR step) is ALWAYS a plain octal number, never a name. Names appear only in: memory operands (variable, DISP field, `NAME-BASE`), quoted address literals `(text` (text may be a data expression with names, + and -), jump/call targets, data/declaration lines whose value is not constant, alias lines `A=B`, CALL argument lines.

### 1. Constants into a register (CONST_LOAD expr.inc:163-171, used by do_load expr.inc:193-246)

Value classes: ZERO_REG = the token `0` (TK_NUM 0 -> O_ZERO, npl.c:3532); V_0 = a constant whose value is 0 but is not the token 0 (e.g. a SYMBOL =0, a quoted "0"); V_1; SMALL; LARGE. First row that fits wins.

| NPL form | MAC template | conditions | source |
|---|---|---|---|
| `D:=0` / `L:=0` / `P:=0` (also V_0) | `COPY <D r>` (f10 only) | r in D L P, value 0 or token 0 | expr.inc:164, 227 |
| `D:=1` (L, P) | `COPY <D r> AD1` | r in D L P, value 1 | expr.inc:165, 227 |
| `A:=177777` (X, T; not B) | `LD<r> (<octal number>` | r in A X T, value not small | expr.inc:166, 230; emit_literal npl.c:4026 |
| `A:=5`, `B:=-3`, `A:=SYM` | `SA<r> <octal number>` (SAA SAX SAT SAB) | r in A X T B, value V_0, 1 or small | expr.inc:167, 234 |
| `A:=0` (token 0) on any 16-bit reg not D/L/P | `COPY <D r>` (zero register, no source field) | token `0`; A X T B; rows above do not take ZERO_REG for letters | expr.inc:168, 227 |
| `K:=1` (Z Q O C M) | `BSET ONE <SSK…SSM>` (f6=ONE, f10=SSK/SSZ/SSQ/SSO/SSC/SSM, no arg) | one-bit register, value 1 | expr.inc:169, 238; onebit_text expr.inc:71 |
| `K:=0` | `BSET ZRO <SSx>` | one-bit register, value 0 or token 0 | expr.inc:170, 238 |
| B:=large, D:=5 … | none: ILL. OPERATION | no row fits | expr.inc:244-246 |

Value field: number only.

### 2. Loads, stores, operations on memory (MEM_MN npl.c:4139-4151; do_load/do_store expr.inc)

MEM_MN (reg, op -> mnemonic): A: L LDA, S STA, + ADD, - SUB, * MPY, & AND, | ORA. T: LDT STT. X: LDX STX. AD: LDD STD FAD FSB FMU FDV. TAD: LDF STF FAD FSB FMU FDV. No row = ILL. OPERATION (A has no `/`; B D L P have no memory form). Width check REG_WIDTH (expr.inc:179): A/T/X need a 1-word variable, AD 2, TAD 3; a chain is not checked.

Primary register of a statement that starts with a variable: words 1 -> A, 2 -> AD, 3 -> TAD (expr.inc:758); a register name at the start is the primary (do_expr_stmt, expr.inc:538 onward).

| NPL form | MAC template | conditions | source |
|---|---|---|---|
| `A:=V`, `V` (starting a statement), `T:=V`… | `<LDx> <var operand>` (see §3 for the operand) | register has an 'L' row, width fits | expr.inc:262-281 (emit 280) |
| `A=:V` | `<STx> <var operand>` | 'S' row, width fits | expr.inc:348-368 (emit 368) |
| `0=:V` | `STZ <var operand>` | statement starts with token 0 followed by =: (zero_primary) | expr.inc:351, 693 |
| `A+V` `A-V` `A*V` `A/\V` `A\/V`; `AD+V`… | `<ADD/SUB/MPY/AND/ORA/FAD/FSB/FMU/FDV> <var operand>` | MEM_MN row for (reg, op) | expr.inc:1265-1281 (mem_mn 1267) |
| `A:="TEXT"` (quoted, not a pointer, not constant) | `LD<r> (<data expr text>` | r in A T X (not AD, TAD) | expr.inc:283-296 (emit 294) |
| `A+"TEXT"` (- * /\ \/) | `<ADD/SUB/MPY/AND/ORA> (<data expr text>` | A only | expr.inc:1201-1254 (emit 1252) |
| `A:="5"` quoted constant | as a constant (§1) | quote evaluates to constant | npl.c:3431-3435 |
| `A:="PT"` (PT a POINTER) / `"PT"` starting a stmt | `LDA <self operand>`; global PT starting a statement: `LDA I (PT` | O_PTRSELF | expr.inc:305, 664-676 (LDA I ( at 672); emit_self expr.inc:18 |
| `A=:"PT"` | `STA <self operand>`; `0=:"PT"` -> `STZ <self operand>` | O_PTRSELF | expr.inc:337-345 |
| `TAD:=[1.5]` (float constant) | `LDF ([<text>` (`([` at col 12, text col 14); `+ - * /` -> `FAD/FSB/FMU/FDV ([<text>` | TAD only; =: refused | npl.c:4170-4204; expr.inc:309, 1258 |

Self operand (emit_self expr.inc:18-36): local POINTER `<mn> PT`; DISP POINTER `<mn> ,B PT`; global POINTER `<mn> I (PT`.

### 3. The memory operand of a variable (OPND_FORM npl.c:4069-4084, emit_var npl.c:4091). First matching row wins.

| variable kind | template | source |
|---|---|---|
| caller forces literal | `<mn> (<name>` | 4070 |
| last name of a chain (X.D) | `<mn> ,X <name>` | 4071 |
| DISP ARRAY POINTER element | `<mn> ,X I,B <name>` (,X col4, I col7, ,B col8) | 4072 |
| DISP ARRAY element | `<mn> ,X ,B <name>` | 4073 |
| DISP POINTER (followed) | `<mn> I,B <name>` | 4074 |
| DISP scalar | `<mn> ,B <name>` | 4075 |
| ARRAY POINTER element (local) | `<mn> ,X I <name>` | 4076 |
| ARRAY element (not pointer) | `<mn> ,X I (<name>` | 4077 |
| global scalar (declared outside SUBR, no BASE) | `<mn> I (<name>` | 4078 |
| scalar under a BASE | `<mn> ,B <name>-<basename>` | 4079 |
| POINTER (local, followed) | `<mn> I <name>` | 4080 |
| local scalar | `<mn> <name>` | 4081 |

Name field: a symbol (variable or DISP field name). Global array pointer and global pointer followed are refused (npl.c:3985, 3990).

### 4. Index (array subscript) and chains

| NPL form | MAC template | conditions | source |
|---|---|---|---|
| `V(X)` | nothing before the access | index is X | expr.inc:42-46 |
| `V(A)` (any reg) | `COPY <S r> DX` | index register not X | expr.inc:47-48 |
| `V(5)` | `SAX <octal>` | small constant | expr.inc:52-55 |
| `V(1000)` | `LDX (<octal>` | large constant | expr.inc:56-59 |
| `V(0)` | `SAX 0` (not the zero register) | token 0 | expr.inc:61-64 |
| `V(W)` | `LDX <var operand of W>` | variable index | expr.inc:65-68 |
| `A.D1.D2` (register chain) | `COPY <S r> DX` (if r not X), `LDX ,X D1`, then `<mn> ,X D2` | O_CHAIN | expr.inc:96-111 |
| `V.D1` | `LDX <var operand of V>`, then `<mn> ,X D1` | V 1 word, not pointer | npl.c:3876-3889 |
| `"ADDR".D1` / `"5".D1` | `LDX (<text>` or `LDX (<octal>`, then chain | quote before a period | npl.c:3586-3606 |
| `SYM.D1` (SYMBOL) | `SAX <octal>`/`LDX (<octal>` (do_load X), then chain | SK_CONST before period | npl.c:3765-3782 |
| `X."DPTR"` (quoted DISP field) | DISP pointer: chain element; DISP plain field: becomes `(NAME` address | chain_quote | npl.c:3467-3512 |

Chain fields: DISP field names (symbols).

### 5. Register-to-register operations (do_expr_stmt loop, expr.inc)

| NPL form | MAC template | conditions | source |
|---|---|---|---|
| `A:=X` | `COPY <S src> <D dst>` | both 16-bit (A X T B L D P); A:=A writes nothing | expr.inc:249-257 (emit 255) |
| `A=:X` | `COPY <D dst> <S src>` (D field at col 6, S at col 10 - note the order) | both 16-bit | expr.inc:328-333 (emit 332) |
| `0=:T` | `COPY <D t>` (f6 only) | zero_primary, 16-bit target | expr.inc:321-326 (emit 325) |
| `A:=X+1` | `COPY <S X> <D A> AD1` | := register then `+ 1` (token 1) | expr.inc:958-967 |
| `A:=X+C` | `COPY <S X> <D A> ADC` | := register then `+C` | expr.inc:968-978 |
| `A+C` | `COPY <S A> <D A> ADC` | operand C, op + | expr.inc:1099-1105 |
| `A:=:X` | `SWAP <S X> <D A>` | both 16-bit | expr.inc:1036-1047 |
| `A+X` `A-X` `A/\X` `A\/X` | `RADD/RSUB/RAND/RORA <S X> <D A>` | both 16-bit; `*` `/` refused | expr.inc:1106-1140 |
| `A+X+1` | `RADD <S X> <D A> AD1` | + reg followed by + 1 | expr.inc:1125 |
| `A+X+C` | `RADD <S X> <D A> ADC` | + reg followed by +C | expr.inc:1134 |
| `A-` / `A-,` (negate) | `COPY <D A> <S A> CM2` / `... CM1` | minus followed by end, =:, *, relation, +, /\ \/, a shift word, DO FI THEN GO OD | expr.inc:897-912, neg_follow above do_expr_stmt |
| `A XOR X` | `REXO <S X> <D A>` | both 16-bit | expr.inc:819-829 |
| `0+X` (alone) | `RADD <S X>` (no D field) | start token 0, `+ reg`, then end | expr.inc:700-711 |
| `0/\0`, `0\/0` | `RAND` / `RORA` (no fields) | zero_primary and operand token 0 | expr.inc:1090-1097 |

### 6. Constant operands of + - * /\ \/ (expr.inc:1141-1200)

v = value, negated for `-`.

| NPL form | MAC template | conditions | source |
|---|---|---|---|
| `D+1` (L, P) | `RADD <D r> AD1` (f10) | r in D L P, `+1` | expr.inc:1150-1156 |
| `D-1` | `RADD <D r> CM1` | r in D L P, `-1` | expr.inc:1157-1164 |
| `A+0` / `A-0` (token 0) | `RADD <D r>` / `RSUB <D r>` | 16-bit reg | expr.inc:1165-1171 |
| `A+5`, `X-3`, `T+SYM` | `AA<r> <octal of ±v>` (AAA AAX AAT AAB) | r in A X T B, ±v small | expr.inc:1172-1177 |
| `A+1000` / `A-1000` | `ADD (<octal of value>` / `SUB (<octal of value as written, not negated>` | A only, not small | expr.inc:1178-1182 |
| `A*76` | `MPY (<octal>` | A only, any size | expr.inc:1186-1190 |
| `A/\17` / `A\/17` | `AND (<octal>` / `ORA (<octal>` | A only, any size (no short form) | expr.inc:1191-1195 |
| `A/5` and others | ILL. OPERATION | | expr.inc:1196-1198 |

### 7. Shifts and bit words in a statement (expr.inc:789-886; SHIFT_MN expr.inc:382)

| NPL form | MAC template | conditions | source |
|---|---|---|---|
| `A SH n` / `SHZ` / `SHR` / `SHL` | `SH<r> [ZIN/ROT/LIN] [SHR] <octal \|n\|>` : mnemonic col 0, type at col 6 (SH -> empty, SHZ -> ZIN, SHR -> ROT, SHL -> LIN), `SHR` at col 10 when n<0, magnitude col 14 | r: A -> SHA, T -> SHT, D -> SHD, AD -> SAD; count is a constant only | expr.inc:855-882 (SHR at 878) |
| `A BONE n` / `A BZERO n` | `BSET ONE/ZRO <D r> <octal(n*8)>` (bit 3 -> `30`) | 16-bit reg, n constant | expr.inc:830-853 (emit 851) |
| `0 BZERO n` | `BSET ZRO <octal(n*8)>` (no D field) | zero_primary | expr.inc:843-846 |
| `T:=V GOSW L1,L2` | `RADD <S r> DP`, then per label `JMP <label>` or `JMP I (<label>` | entry or FAR -> `I (` | expr.inc:888; stmt.inc:1753-1874 (RADD 1759, JMP 1855) |

Count and bit fields: plain numbers only (constant required, folded).

### 8. Conditions (cond_one stmt.inc:152-537; REL_FORM stmt.inc:54-58; JUMP_FORM stmt.inc:96-101)

on_true=0 (IF/AND/WHILE: jump to the false label when the test is false) uses cc_false; on_true=1 (before OR, and `IF cond GO L`) uses cc_true. The SKP always skips the following jump.

REL_FORM (rel: cc_true / cc_false / swap): `=` UEQ/EQL/0; `><` EQL/UEQ/0; `<` GRE/LST/0; `>=` LST/GRE/0; `>` GRE/LST/1; `<=` LST/GRE/1; `>>` MGRE/MLST/1; `<<` MGRE/MLST/0; `>>=` MLST/MGRE/0; `<<=` MLST/MGRE/1.

Left side: a register, or the primary of a loaded expression (`IF V=...` loads V into A/AD/TAD first by §2; `IF X:=V=...` loads then compares, stmt.inc:298-309). A relation with no left side is about A (stmt.inc:310-313). Right side: register kept as is, otherwise loaded into T by do_load (so `SAT <n>`, `LDT (<n>`, `LDT <var operand>`, `LDT (<text>`).

| NPL form | MAC template | conditions | source |
|---|---|---|---|
| `IF A <rel> B THEN` (right reg rr, or T after load) | swap=0: `SKP <S rr> <D l> <cc>`; swap=1: `SKP <S l> <D rr> <cc>`; then `JMP <target>` | right side not token 0 | stmt.inc:510-532 |
| `IF A <rel> 0` | first a JUMP_FORM row if one fits (below); else swap=0: `SKP <D l> <cc>` (no S field); swap=1: `SKP <S l> <cc>`; then `JMP <target>` | right side token 0 | stmt.inc:378-419 |
| JUMP_FORM, on_true=0 | A: `=` -> `JAF <t>`, `><` -> `JAZ`, `<` -> `JAP`, `>=` -> `JAN` (any target) | left is A, right 0 | stmt.inc:97-98 |
| JUMP_FORM, on_true=1 | A: `=` -> `JAZ` (near label or local variable target; with a variable nothing at all is written), `><` -> `JAF`, `<` -> `JAN`, `>=` -> `JAP` (near only); X: on_true=0 `><` -> `JXZ`, on_true=1 `=` -> `JXZ` (near only) | near = a label not seen yet, no label waiting before the jump, not far/pointer | stmt.inc:96-112, 384-404 |
| `IF 0=V` / `IF 0><V` | V into T (or the register named): `SKP <S rr> <UEQ/EQL>` then `JMP` | left token 0 and = or >< | stmt.inc:172-223 |
| `IF T=X:=7 ...` | load of X (§1), then SKP/JMP as above | right register then := | stmt.inc:428-453 |
| `IF A<T+3` | `AAT <octal ±n>` before the SKP | right reg is T, + or - number | stmt.inc:454-465 |
| `IF X<D+A` | `RADD/RSUB <S A> <D D>` before the SKP | right reg + reg | stmt.inc:466-479 |
| `IF A<V-3` | `LDT <V>`, `AAT <octal ±n>` | right side loaded into T then +/- constant | stmt.inc:490-510 |
| `IF A=V SHZ -10`, `... BZERO 17` | after T load: `SHT ZIN SHR 10`, `BSET ZRO DT <n*8>` (word_on_t) | right side in T, a shift/bit word follows | stmt.inc:511-515; word_on_t expr.inc:459-510 (BSET 481, SHR 504) |
| `IF A BIT n` / `NBIT n` | `BSKP ONE/ZRO <D r> <octal(n*8)>` + `JMP <target>`; ZRO when (NBIT xor on_true) | n constant | stmt.inc:316-338 |
| `IF K BIT/NBIT` / `IF K` (one-bit reg) | `BSKP ONE/ZRO <SSK…SSM>` + `JMP <target>` | one-bit register | stmt.inc:225-237, 341-345 |
| target forms in the JMP (emit_jmp stmt.inc:114-147) | `JMP <label>`; `JMP I (<name>` (entry, FAR, global var target); `JMP I <ptr>` (pointer); nothing (target a variable, `!`) | | stmt.inc:114-147 |

Bit and cc fields: numbers/keywords only.

### 9. IF / AND / OR / ELSE / FI / GO (do_if_body stmt.inc:633-991)

| NPL form | MAC template | source |
|---|---|---|
| `IF c THEN` | tests with on_true=0 to false label `,fl`; nothing else | stmt.inc:906-955 |
| `IF c1 AND c2 THEN` | each test jumps to `,fl` (on_true=0) | stmt.inc:788-807 |
| `IF c1 OR c2 THEN` | c1 on_true=1 jumps to true label `,tl`; last test on_true=0 to `,fl`; after THEN `,tl=*` | stmt.inc:762-787, 974-978 |
| `ELSE` | `JMP ,el` (left out when the previous statement was a GO), then `,fl=*` | stmt.inc:1000-1036 |
| `FI` | `,el=*` if ELSE, else `,fl=*` | stmt.inc:1038-1070 |
| `IF c GO L` / `GO FAR L` | test on_true=1 with target L (forms of §8), any waiting `,tl=*` before the JMP, then `,fl=*` (fl made if needed) | stmt.inc:808-935 |
| `IF c GO V` (V a variable) | the test is written without its jump, then ILL. OPERATION | stmt.inc:833-880 |

### 10. Loops (do_do, do_while_body, do_od, do_for: stmt.inc:1072-1550)

| NPL form | MAC template | conditions | source |
|---|---|---|---|
| `DO` | `,sl=*` (start label; end label `,el` reserved) | | stmt.inc:1072-1083 |
| `WHILE c` (inside DO/FOR) | tests on_true=0 to `,el` of the loop; OR -> on_true=1 to new `,tl`, `,tl=*` after | | stmt.inc:1163-1209 |
| `OD` (DO) | `JMP ,sl` then `,el=*` | | stmt.inc:1284-1287 |
| `FOR V DO … OD` | `,sl=*` … `MIN <var operand>`, `JMP ,sl`, `,el=*` | V a variable followed by DO | stmt.inc:1305-1345, OD 1256 |
| `FOR X DO … OD` | `,sl=*` … `JNC ,sl`, `,el=*` | primary X, step 1, DO | stmt.inc:1381-1396, OD 1247-1253 |
| `FOR r:=init TO lim [STEP s] DO` | init by §1/§2; `,sl=*`; then the end test (rows below); `JMP ,el` | | stmt.inc:1410-1546 |
| … lim token 0, step<0, r is X or A | `JXN ,el` / `JAN ,el` (no SKP) | | stmt.inc:1452-1458 |
| … lim token 0 | `SKP <S r> GRE`, `JMP ,el` | | stmt.inc:1462-1467 |
| … lim a 16-bit register not T | (optional load `lim:=v`) `SKP <S r> <D lim> GRE`, `JMP ,el` | | stmt.inc:1475-1495 |
| … lim T or other register | `COPY <S lim> DT` unless T | | stmt.inc:1503-1508 |
| … lim value/variable | load into T (§1/§2), then `AAT <octal ±n>` per `+n`/`-n` | | stmt.inc:1510-1539 |
| … common end test | `SKP <S r> DT GRE`, `JMP ,el` | | stmt.inc:1542-1544 |
| `OD` of FOR with a variable control | `LDA <var>`, `AAA <octal step>`, `STA <var>`, `JMP ,sl`, `,el=*` | FOR started from a variable (sym_out, expr.inc:751, 761) | stmt.inc:1260-1264 |
| `OD` of FOR, register D/L/P, step 1 | `RADD <D r> AD1`, `JMP ,sl`, `,el=*` | | stmt.inc:1269-1274 |
| `OD` of FOR, other register | `AA<r> <octal step>` (AAA when r has no letter), `JMP ,sl`, `,el=*` | | stmt.inc:1275-1280 |

Step field: number only.

### 11. GO / CALL / EXIT / MIN (stmt.inc:1552-1751, 3178-3293)

| NPL form | MAC template | conditions | source |
|---|---|---|---|
| `GO L` | `JMP <L>` | local label (seen or not) | stmt.inc:1653, 1676-1680 |
| `GO FAR L`, `GO ENTRY`, GO outside SUBR | `JMP I (<L>` | far, entry, or a new name outside a SUBR | stmt.inc:1670-1675 |
| `GO PTR` | `JMP I <ptr>`; DISP pointer `JMP I,B <ptr>` | local/DISP POINTER | stmt.inc:1654-1662 |
| `CALL X` | `JPL I (<X>` | default (entry, unknown, FAR) | stmt.inc:1670-1675 |
| `CALL L` (local label already defined, not FAR) | `JPL <L>` | | stmt.inc:1664-1667 |
| `CALL PTR` | `JPL I <ptr>` / `JPL I,B <ptr>` | POINTER | stmt.inc:1654-1662 |
| `CALL X(a,b,…)` | after the JPL one line per argument: first line 14 blanks + arg, later lines arg at col 0; arg = variable name, `(<data expr text>`, or octal number | arg is variable, quote, number | stmt.inc:1681-1749 (line 1729) |
| `CALL X; GO ERR` (skip return) | nothing special: the JPL, then the next statement's `JMP …` | | (no code; GUESS NOT VALIDATED that no special path exists elsewhere - none found in stmt.inc) |
| `EXIT` / `EXITA` | `EXIT` / `EXIT AD1` written as a plain line from col 0 (not the column image) | | stmt.inc:3289-3293 |
| `MIN V` | `MIN <var operand>` (§3) | | stmt.inc:3258 |
| `MIN X.D1` | chain prelude, `MIN ,X <D1>` | | stmt.inc:3201-3204 |
| `MIN V(i)` | index load (§4), `MIN ,X I (<V>` etc. | | stmt.inc:3217-3221 |
| `MIN "TEXT"` | `MIN (<text>` | quote address | stmt.inc:3247 |
| `MIN "PT"` | `MIN <self operand>` | pointer word | stmt.inc:3254 |

Target fields: names (labels, entries, pointers); argument lines: name, `(text` or number.

### 12. Declarations, data, framing (stmt.inc:1967-2865, 3051-3293; stmt.inc:4029, 4187-4190)

All written with out_line from col 0 unless said.

| NPL form | MAC text | conditions | source |
|---|---|---|---|
| `INTEGER V` / `DOUBLE V` / `TRIPLE V` / `REAL V` | `V=*;0` with one `;0` per word (1/2/3/3); a POINTER always one `;0` | no value | stmt.inc:2317-2324 |
| `INTEGER V:=5` | `V=*` then a line `5` (octal) or the data expr text when not constant | | stmt.inc:2142-2262 (V=* at 2144) |
| `INTEGER V:=(1,2,"X")` | `V=*` then one line per item: octal, text, or `(<octal>`/`(<text>` for a quoted item | | stmt.inc:2147-2210 |
| `INTEGER V:='TEXT'` | `V=*` then the string token text as the lexer holds it (form GUESS, NOT VALIDATED) | | stmt.inc:2213-2216 |
| `INTEGER ARRAY V(n)` | `V=*` then `*<octal n*words>/`; size not constant: `*0/` + error | | stmt.inc:2248-2282 |
| `INTEGER V=W` | `V=W` | alias to a known variable | stmt.inc:2075, 2136 |
| `INTEGER V=?` | nothing written (pending) | | stmt.inc:2118-2124 |
| declaration inside DISP | `V=<octal displacement>`; displacement grows by words (pointer 1, `(n)` gives n) | | stmt.inc:2085-2111 (line 2109) |
| `SYMBOL A=5, B` | `A=5` (octal), next without value = previous+1 | | stmt.inc:2370-2480 (line 2469) |
| `DATA(…)` | one line per item, as the := list above | | stmt.inc:2498-2573 (string 2513) |
| `BASE NAME` | `NAME=*200` | | stmt.inc:3065 |
| `DISP n` / `DISP D=n`, `PSID`, `ESAB` | nothing written | | stmt.inc:3097-3176, 3263-3288 |
| `SUBR A,B` | nothing written | | stmt.inc:2575-2673 |
| `NAME:` (label, entry) | 14 blanks + `NAME=*` | | stmt.inc:2862-2917 (line ~2905) |
| `RBUS` | `)FILL`, then `)KILL n1 n2 …` lines (max 8 names a line; user names sorted by kill_hash, a line break before an undefined name), then `)KILL ,0001 ,0002 …` for generated labels | | stmt.inc:2683-2790 ()KILL 2688, 2755, 2768), )FILL 2802 |
| `*text` lines | copied verbatim | TK_STAR | stmt.inc:3552 |
| MAC block | copied verbatim | TK_MACBLK | stmt.inc:3555-3592 |
| start of text | an empty line | | stmt.inc:4029 |
| end of text with no RBUS | `%` (14 blanks before it when inside a SUBR and the last line was an instruction), `)LINE`, `%`, form feed | | stmt.inc:4187-4190 |

### Unclassified / not fully read

- npl.c:3103 dexpr: the exact text it builds for a non-constant data expression (spacing, how `+`/`-`/`*` appear) was not read; templates above say `<data expr text>`.
- npl.c:3600-3760 chain parsing from a register and quoted chain elements: read only in part; the template in §4 comes from chain_prelude/OPND_FORM, not from every branch.
- stmt.inc:4040-4176 end-of-text branch when the text ended normally: no extra MAC writes found by grep (only 4029, 4187-4190), not read line by line.
- Error paths that still write code before the error (e.g. expr.inc:650-653 (do_load) then ERROR IN EXPR; expr.inc:~1060-1066 `COPY D S CM2` (the - with an unknown name in a condition) then error; stmt.inc:1420-1427 FOR end test then ILL. ELEM) - these emit the same templates as above.

## Not done yet

- The reads through a literal with no single name (`*LDA I (n` and the like).
- DISP field names where several training names share a base and offset: the datafield B points to is known only where the routine loads B (round 18).
- The `*` kinds of round 15's last table that are marked "not looked into".
- The 31 routines still not one run (literal holes with no single symbol-list value), and the 10 whose source has
  code our assembly of the corpus made no words for (J08 PANEL, J11 PRTDR, ...).
- DISP names from the load into B and X: built in round 18, 37 keys only; kept as a switch.
- The check against ND-60.047.03 section 3.
- The test is not registered as a ctest: `CMakeLists.txt` has other sessions' uncommitted changes. Run it by hand:
  `python3 -I tools/npl/test_decompile_corpus.py`.
- No disk segment has been decompiled with the table.
- A `NAME/` line with a prelude stand-in moves the location counter back and later code overwrites earlier words
  (round 18); the fix is in the prelude.
- Holes whose name is not in the symbol lists (537 reads in round 18).
- The local words of the last table that are still `*`.
- The 34 `*<number>` lines left in round 20 (reasons in its table), and why J06's value 0 gets no made data name
  (round 20 step 4).
- `IF c THEN x ELSE y FI` on one line: decided by length in the training units (round 22), but a switch only: it moves
  nothing on the held-out units.
- Layout: column 8 with +3 indents; the label form waits for names that are the source's.
- Names (round 22): made labels and DISP names have no unique match in the allowed inputs; J's made call names are not
  entries of the unit; 104 names longer than 5 characters have no long form in the training units. The 10 unread
  "wrong" `R<n>` pairs of round 22 step 1 were read in round 23 (none wrong).
- Conditions the source writes as one expression (`IF A+1<0`): counted in round 23, a switch only (`ifexpr`); T and X not measured.
- The J units lose routines with the listing quotes off until the @MAC / @LIB block ends are in the prelude (round 19).

Files: `npl-decompile-corpus-2026-12-20/result.json` (per-unit numbers, the 300 most used table keys with their forms,
the leftover `*` kinds), `not-compiled.txt`, and the `.side.txt` files.
