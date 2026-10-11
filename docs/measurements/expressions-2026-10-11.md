# Expressions in PLANC-500 G, measured 2026-10-11

Probes are `tests/oracle/exp/EXPnn.PLNC` with `.diag` and `.out` beside them. "D-nn" is the
doubtful item of `docs/spec/expressions-statements.md` that the row settles.

| Fact | Probe | Evidence | Settles |
|---|---|---|---|
| `2+a =: b` stores `2+a` | 01 | a = 5 gives b = 7 | D-04 |
| `a =: b + 1 =: c`: the store takes ONE operand on its right, then the value goes on | 01 | b = 5, c = 6 | D-04 |
| `9 =: a =: b` | 01 | a = 9, b = 9 | - |
| `i :=: j =: i` swaps | 01 | i = 3, j = 4 becomes i = 4, j = 3 | D-01..03 |
| `x * a =: b + 1 =: c` | 01 | x = 2, a = 5: b = 10, c = 11 | D-04 |
| `2 + a =: b * 3 =: c` | 01 | b = 7, c = 21 | D-04 |
| `2+3*4` = 14, `2*3**2` = 18, `10-4-3` = 3 | 02 | printed | - |
| `**` binds to the left: `2**3**2` = 64 | 02 | printed | - |
| `7 MOD 4 * 2` = 6: MOD binds tighter than `*` | 02 | printed | - |
| `1 SHIFT 2 + 1` = 5: SHIFT and `+` are equal, left to right | 02 | printed | - |
| `-27 MOD 5` = -2 and `-2**2` = -4: unary minus is weaker than MOD and `**` | 02, 03 | printed | D-29 |
| `27 MOD -5` = 2; `-7/2` = -3; `7/ -2` = -3 (division cuts towards zero) | 02 | printed | - |
| `77B SHIFT -3` = 7 | 02 | printed | - |
| `ABS -3`, `ABS(-3)`, `ABS a` all work; `0 - ABS a` = -3 | 04 | printed | - |
| `++ a` is a prefix and a whole statement (no warning) | 06 | a = 3 becomes 4 | - |
| `a ++` is not a form | 05, 07 | `ILLEGAL SYNTAX "END OF STATEMENT"`, `ILLEGAL SYNTAX "=:"` | - |
| `f OR g AND h`, `1 < 2 AND 3 < 4`, `f AND NOT g`, `NOT g`, `f XOR f`, relations | 08 | 1 1 1 1 0 1 0 1 1 (f true, g and h false) | - |
| `AND OR XOR NOT` on integers work on the bits: 6 AND 3 = 2, 6 OR 3 = 7, 6 XOR 3 = 5, NOT 0 = -1 | 09 | printed | D-33 |
| A boolean and an integer do not mix under AND | 09 (first version) | `ILLEGAL DATA TYPE "AND"` | - |
| Parentheses: `(a + 1) * 2`, `(a =: b) + 1`, `((a))` | 10 | 12, 6, 5 | - |

## The parse model these fit

One loop of precedence climbing where every infix thing has a strength on its left and a
strength for its right operand (higher binds tighter):

- ordinary binary operators: left strength p, right operand parsed at p + 1 (left to right);
- `=:` and `:=:`: left strength 1, right operand parsed at strength 12 - so it is a single
  operand - and the result then carries on as the left operand of whatever follows;
- unary `-`, `++`, `--`: operand parsed at 10; `NOT`: at 4; `ABS` and the other prefix routines
  with one parameter: at 11.
