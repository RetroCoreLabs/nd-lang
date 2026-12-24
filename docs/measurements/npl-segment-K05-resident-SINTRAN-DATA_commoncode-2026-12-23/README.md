# K05 resident common code (SINTRAN-DATA_commoncode) as one NPL text, 2026-12-23 (round 2: equal)

Goal: the K05 resident common code as ONE NPL text, made as the K05 segments (overview:
`docs/measurements/npl-segment-K05-003-S3COM-2026-12-23/README.md`). Round 1 was not equal; round 2 is.

Files: `resident-SINTRAN-DATA_commoncode.npl`, `.json`, `.symbols.txt` (SYMBOL-1-LIST and SYMBOL-2-LIST of K05, 5,903
addresses), `walk-summary.json`, `walk-not-reached.txt`.

## What the tools take from the K05 data

| fact | value | source |
|---|---|---|
| base | 000000 | kernel-match.py `load_images` (base 0 for the resident common code) |
| length | 64,512 words | the .bin size |
| segment table record | none: no MCTAB slot is taken (entry_table_starts) | |
| symbol list | SYMBOL-1-LIST, SYMBOL-2-LIST (as L07's resident list), `SINTRAN/NPL-SOURCE/SYMBOLS/K05` | tools/npl/segment-symbols.py `--tables` |

## Round 1's failure: the cause

Round 1 had 4 npl errors (DOUBLE DEF 9ERR, 9FLEA, FYLLI; ILL. ELEM 9FLER), and from there our npl stopped placing
words (34,817 of 64,512 differed). Read in the text and the list: K05's two lists give nine names two addresses each,
all inside the resident's placed range:

| name | addresses |
|---|---|
| 9ERR | 013261, 013361 |
| 9ERRA | 013253, 013352 |
| 9FLEA | 013326, 013404 |
| 9FLER | 013333, 013412 |
| FYLLI | 013451, 013673 |
| NW9ER | 013555, 013672 |
| CHMEM | 016342, 026472 |
| FMCOM | 003176, 003260 |
| NSTOP | 050412, 114173 |

An NPL text defines a name once. The first address took the name as a SUBR or a data piece (`used`); the second got
the same name as a label inside another routine (segment_label reads the list, not the whole text): 9ERR at 013361
inside T2IML, FYLLI at 013673 inside 9ERR9, 9FLER at 013412 after `INTEGER ARRAY 9FLER`.

## The rule (tools/npl/disk-reverse.py `drop_names_with_two_addresses`)

A name the segment's own list gives two or more addresses names NONE of them; both words get the names any word
with no list name gets. Why: nothing in the words or the lists says which address is right for the name. Both values
come from K05's own lists, both are inside the placed range, and the lists are of the same version. Keeping the first
address, or the one in a given piece, would be a choice with no proof. An address outside the segment is not in the
segment's list at all (segment-symbols.py writes the placed range only), so a name inside once and outside once keeps
its one inside name. The names dropped are listed in the .json, `list names with two addresses (no name at either)`
(the key is written only when there is one).

Test: tools/npl/test_disk_reverse.py "a list name with two addresses names neither" and "a list with no such name is
unchanged": both failed on HEAD's disk-reverse.py (no such function), pass now.

L07's resident list has three such names too (MINBT 055110 and 146345, MSTOR 062400 and 074577, ST 000007 and 172000).
Measured: the rule changes the L07 resident text (ST at 000007 becomes ZPREG, the other list name there; the words
at 055110, 062400 and 074577 join the data piece before them). It stays 64,512 words equal, 0 npl errors, 0 mac
diagnostics, 358 of 358 routines proved. The new text is written; see that folder's README, round 3.

## The counts

| | resident |
|---|---|
| words equal | **64,512 of 64,512** |
| npl errors / mac diagnostics | **0 / 0** |
| line check | 13,593 lines, 0 segment words in no line, **0 mismatches** |
| routines / proved / failing | **308 / 308 / 0** |
| pieces / data pieces (named from the list) | 5,022 / 4,714 (4,228) |
| `*` statements | 2,406 |
| gaps / overlaps | 0 / 0 |
| proved walk: entries / list starts accepted / refused / open | 252 / 799 / 5,104 / 167 |
| proved walk code words | 4,883 |
| number word runs not reached | 89 (595 words, walk-not-reached.txt) |

The not-reached run's walk JSON is byte-equal to walk-summary.json.

## What is not proved

1. Which of the two addresses each of the nine names belongs to (above).
2. Every list start that was refused is a GUESS as an entry. It is kept only when its own walk is clean.
3. Source links: not tried (no `--sources`, overview README).
