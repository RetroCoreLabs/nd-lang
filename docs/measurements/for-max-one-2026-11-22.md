# FOR-ENDFOR LOOP WITH MAXIMUM 1 ITERATION, and ND-500 register words in a `$*` line (PLANC-100 F, 2026-11-22)

Measured by running probes through the real PLANC-100 F under nd100x (`tools/oracle/planc100-oracle.sh
--batch`). The probes and the real messages are in `tests/oracle100-fe` (ZF1 to ZF8, ZG1 to ZG8, ZH1 to
ZH8; the `.diag` files are the oracle's `diagnostics.txt`, `.out` the program's output). All except ZF5
are in that folder's MANIFEST, so `planc_unit_tests` compares ours with them word for word.

## 1. The FOR warning

Each probe is a main program with one `FOR <control> DO OUTPUT(1,'A','x$') ENDFOR`; `n` holds 3.

| probe | control part | real messages |
|---|---|---|
| ZF1 | `i IN 1:1` | WARNING FOR-ENDFOR LOOP WITH MAXIMUM 1 ITERATION |
| ZF2 | `i IN REVERSE 3:1` | the warning |
| ZF3 | `i IN 2:1` | the warning |
| ZF4 | `i IN 3:1,5` | the warning |
| ZF5 | `i IN 0:-5` | EXPECTS "DO" ILLEGAL SYNTAX ":-"; the warning; ILLEGAL SYNTAX ":-"; line 8 EXPECTS "ENDDO" ILLEGAL SYNTAX "ENDFOR" |
| ZF6 | `i IN 1:2` | none (prints x twice) |
| ZF7 | `i IN REVERSE 1:1` | the warning |
| ZF8 | `i IN 5` | the warning |
| ZH1 | `i IN 1:3,5:5` | the warning |
| ZH2 | `i IN 3:1,5,6` | the warning |
| ZH3 | `i IN n` | the warning |
| ZH4 | `i IN 5,6` | none |
| ZH5 | `i IN n:n` | none |
| ZH6 | `i IN 1:1,2` | the warning |
| ZH7 | `i IN 2:1,1:1` | the warning TWICE |
| ZH8 | `i IN 5,n` | none |

Already in the tree: XF13 (`k4 IN 5:3`, INTEGER4, warning), XF05 (`REVERSE 1:3`) and XF22
(`REVERSE -2:2`) without it, BE09 of tests/oracle100 (line 180 `3:1` warns; `1,5,15`, `1:3,7,n`,
`n:n+3` and `FOR i IN arr` do not).

The rule read from these: one warning for each range in the list whose two bounds are constants and the
first is not below the second, and one when the list is a single value that is no array. The warning
stands at the line of the FOR, after an EXPECTS "DO" message of the same FOR (ZF5). PLANC-500 G gives none
of these (tests/oracle/be BE09, tests/tutorial/ch21/T2105).

Not measured: a single SET value (ours gives no warning, as for the array); a FOR whose list has a type
error (ours gives no warning then); a FOR that spreads over several lines (ours puts the warning at the
line of the word FOR).

## 2. `W1` and `W2` in a `$*` line

| probe | line | real message |
|---|---|---|
| ZG1 | `$* NOSUCH := n` | ILL. REFERENCE(S) |
| ZG2 | `$* W1` | ILL. REFERENCE(S) |
| ZG3 | `$* W1 := zz` (zz not declared) | ILL. REFERENCE(S) |
| ZG4 | `$* W2 := n` | ILL. REFERENCE(S) |
| ZG5 | `$* W1 + 1` | ILL. REFERENCE(S) |
| ZG6 | `$* W1 =: m` | ILL. REFERENCE(S) |
| ZG7 | `$* NOSUCH =: m` | ILL. REFERENCE(S) |
| ZG8 | `$* W1 := 5` | ILL. REFERENCE(S) |

With FASM1 to FASM5 (`W1 := n; W1 + 1; W1 =: m` and the like): a word that is no ND-100 instruction
is ILL. REFERENCE(S) whatever of these shapes follows it. Ours (`src/fe/asm100.inc`) has W1 and W2 in
its table of such words and takes `:=`, `=:` and `+` with one name or number behind such a word.
