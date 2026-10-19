# The 32-bit REAL of PLANC-500 G, second slice: literals, parameters, arrays, `**`, `++`, INPUT

Measured 2026-10-19 on the real PLANC-500 G under nd500x (`tools/oracle/run-probes.sh`),
judged by the OBJECT the real compiler writes. Probes in `tests/oracle/real`: `RL14`, `RL15`
(literals), `RP01` to `RP05` (parameters), `RA01` to `RA03` (arrays), `RX01` to `RX09`
(`**`, `++`/`--`, `:=:`, INPUT). Open parts: `BUGS.md` B3.

## 1. Literals: no rule to copy

45 literals in `RL14` and `RL15` (whole and fractional, negative, with exponents, REAL8
targets). The real compiler writes `F MOVE n,place` (`D MOVE` for REAL8) with a one-byte whole
number, or `F STZ`. `1.5`, `2.5`, `0.5`, `0.25` all give 5; `-1.5` gives -5; `0.1` gives 1;
`3.14159` gives 9; `123.456` gives 6; `1.5E1` gives 8; `1.0`, `2.0`, `10.0`, `1000.0` and every
`1.0E..` give `F STZ`. Mostly the last digit of the text survives. This looks like broken
floating-point arithmetic while the compiler converts the text (not verified: the cause is not
known), so the bits of a real literal cannot be derived from these objects. Literals and start
values stay refused by name. A literal that starts with a dot (`.5`) is `ILLEGAL SYNTAX "."`.

## 2. Parameters (all byte for byte, also run)

| Source | Code | Probes |
|---|---|---|
| REAL read parameter | four-byte slot like an INTEGER, `F1 := B.24B:S` | RP01 |
| REAL out-value | `RETURN` leaves it in F1; the caller takes F1 | RP01, RP04 |
| REAL in-value | caller loads F1; the routine stores `F1 =: B.slot` on entry | RP03 |
| REAL WRITE, READ WRITE | the copy back is `F MOVE R.slot,place` | RP02 |
| REAL local, recursion | as for INTEGER | RP04, RP05 |

## 3. Arrays (all byte for byte, also run)

`REAL ARRAY` of the module and of a routine, one and two dimensions: the element is four bytes,
the index is in a W register, the value in F (`F MOVE v(W1),s`, `F1 =: w(W2)`); as an
argument, as a WRITE argument, and `REAL ARRAY` as a parameter with `MININDEX`/`MAXINDEX`.
RA01, RA02, RA03.

## 4. `**`, `++`, `--`, `:=:`, INPUT

- `r ** n` (INTEGER exponent): `F2 AXI F1,2B` (opcode two bytes). A REAL exponent, whatever the
  base: `ILLEGAL DATA TYPE "**"` (RX07: REAL ** REAL, INTEGER ** REAL). RX01, RX07.
- `++ r`: `F INCR r` (one opcode byte), `-- r`: `F DECR r` (two). RX02.
- `r :=: s`: `F1 := r ; F SWAP s,F1` (opcode two bytes); a register that holds `r` is used
  without a load. RX09. When no register holds `r` the real compiler picks F1 where our stamp
  rule gives F2 (RX06, RX08): refused by name.
- INPUT of a REAL: `CALL #INRE ; F MOVE R.44B:S,place`. RX03, RX04, RX05.

## 5. Gates

| Gate | Before | After |
|---|---|---|
| `planc_unit_tests` | 204 of 204 | 204 of 204 |
| `bytes_nd500` | 521 of 527 probes, 6 open | 535 of 541, 6 open |
| `domains_nd500` | 530 equal (PLAN.md) | 544 equal, 1 refused (PKA01) |
| `e2e_nd500` | 465 of 465 | 475 of 475 |
| `tutorial_nd500` | 138 of 188, 6 open | 139 of 188, 5 open (T1705 passes) |
| `ctest -E "npl|mac|e2e_nd100"` | 100 percent | 100 percent |

`e2e_nd100` was not run: nothing of the ND-100 back end changed.
