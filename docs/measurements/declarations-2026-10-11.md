# Declarations in PLANC-500 G, measured 2026-10-11

Probes are `tests/oracle/dcl/DCLnn.PLNC`; beside each is `.diag` (what the compiler said) and,
when it ran, `.out` (what the program printed). The "X-nn" numbers are the doubtful items of
`docs/spec/declarations.md` that the row settles.

| Fact | Probe | Evidence | Settles |
|---|---|---|---|
| A start value `:=` is accepted for INTEGER/1/2/4, BOOLEAN, INTEGER RANGE, ENUMERATION (bare and by type name), INTEGER ARRAY, BYTES, BYTE, POINTER (`NIL`) | 01 | clean; prints the values | X-01 |
| `CONSTANT four = 4, five, six, ten = 10, eleven` counts on from the last value | 01 | five 5, six 6, eleven 11 | X-10 |
| `CONSTANT zero, rl2=1.1, one, bl2=FALSE, two`: the count starts at 0 and skips over the real and the boolean | 02 | 0, 1, 2 | X-10 |
| `TYPEOF i1 : t1` and `TYPEOF(i1) : t1` are both accepted | 03, 04 | clean; `SIZE t1` is 2 for an INTEGER2 | X-15 |
| `[ ]` and `{ }` are not brackets | 05, 06 | `ILLEGAL SYNTAX "["` (the `{` is folded to `[`), then a string of follow-on messages | X-03 |
| A READ declaration without a start value is fine | 07, 08 | clean | X-02 |
| Storing into a READ data-element | 08 | `ILLEGAL DATA TYPE "RW"` (the name of the element) | - |
| Equivalence `INTEGER : e1 = i2` shares the storage | 09 | storing 7 in `e1` changes `i2` | X-42 (partly) |
| Predeclaration `INTEGER : later?` followed by the real declaration | 10 | clean | X-43 (partly) |
| The same name twice in one list | 11 | `WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED "X"` | X-07 |
| `TYPE t = RECORD ... ENDRECORD`, start value `(33,'Fredrik ')`, dot notation | 12 | prints 33, the name, then 44 after a store | - |
| A RECORD written straight into a declaration: `RECORD ... ENDRECORD : dbl` | 13 | clean | X-16 |
| Set of an enumeration and of `INTEGER RANGE (0:10)` with start values | 14, 21 | clean | X-05 |
| `ABS set` is the size of the base type, not the number of members now in it | 22 | 4 for an empty set over a 4-name enumeration | X-21 |
| A start-value list may run over several lines without `&` | 15 | `(1,2,` / `3,4)` clean | X-51 |
| An expression may NOT: an open bracket does not carry a statement to the next line | 25 | `ILLEGAL SYNTAX "END OF STATEMENT"` | X-51 |
| `ARRAY PACKED READ` and `ARRAY READ PACKED` are both accepted | 17, 18 | clean | X-22 |
| No blanks are needed round `:` and `(`: `INTEGER:i9:=3`, `INTEGER RANGE(0:3):q:=2` | 19 | clean | X-50 |
| A declaration by type name as first statement of a routine (`mychar : ch1`) | 16 | no message for that line | X-24 |
| A declaration after an executable statement in a routine | 20 | `ILLEGAL SYNTAX ":"` | - |
| A label used without a LABEL declaration | 16 | `ILLEGAL SYNTAX "LAB"` | X-63 |
| `LABEL : lab` at module level | 24 | `MISPLACED STATEMENT "LABEL"` | X-63 |
| A store or an OUTPUT call closes the declaration part of a routine; `INISTACK` does not | 20, 26, 27, 28, 16 | `ILLEGAL SYNTAX ":"` for a declaration after `2 =: g` or after OUTPUT; a declaration after `INISTACK stack` is accepted | - |
| A routine name written after a value on the same line is taken as a call with that value as in-value, also when the routine takes none | 28 | `OUTPUT(1,'I8',l1) OUTPUT(1,'I8',l2)`: `ILLEGAL DATA TYPE "OUTPUT"` | - |

## Statements need nothing between them

Where an expression cannot go on, the next statement starts - on the same line, with no `;`.
`a ++ b` is the statement `a` followed by `++ b` (probe LEX44: one warning, for `a`); `a @ b` is
three statements (three warnings); `IF n < 3 THEN GO lab ENDIF` sits on one line (probe DCL16).
A token that cannot start a statement gives `ILLEGAL SYNTAX "<token>"`.

## Open

- The first version of probe 14 made the compiler stop without a summary line (the emulator
  printed MMU traps). It had `OUTPUT(1,'I8',ABS odds)` and `IF 3 IN odds THEN ...` on an
  `INTEGER RANGE (0:10) SET`. Which of the two does it, and whether the fault is the compiler's
  or the emulator's, is not found yet.
- Where a LABEL declaration must stand (inside the routine, presumably) - probe next.
