# The 32-bit REAL of PLANC-500 G: what the real compiler writes, and what is built from it

Measured 2026-10-19 on the real PLANC-500 G under nd500x (`tools/oracle/run-probes.sh`,
`tools/oracle/planc500-oracle.sh`), judged by the OBJECT the real compiler writes (listing and
NRF in `tests/bytes/golden`, the real domain in `tests/ndlink/order`). Thirteen probes in
`tests/oracle/real` (`RL01` to `RL13`; each has `NAME.PLNC`, `NAME.diag`, `NAME.out`). Built from
this: `src/fe/lower.c` (`real_type`, `real_misplaced`), `src/ir/ir.h` (`ir_expr.real`,
`IRX_ITOR`, `IRX_RTOI`, `IRS_OUTPUT_REAL`), `src/be-nd500/regs.inc` (the register file F1 to F4),
`src/be-nd500/jumps.c` (the lengths of the F instructions). Open parts: `BUGS.md` B3, B4.

The real compiler under nd500x makes wrong values for a REAL LITERAL (`BUGS.md` B3, probes
`LEX46`, `GEN01`). No literal is built here, and no probe uses one. What the compiler writes for
`+ - * /`, the relations, stores and conversions does not depend on that, and it matches (the
bytes of every probe below are the real compiler's).

## 1. What the real compiler writes (all measured)

| Source | Code | Probes |
|---|---|---|
| `REAL : r, s, t` at the module level | 4 bytes each, as the INTEGER (declaration only) | RL01 |
| `i CONVERT REAL =: r` | `W FCONV i,F1 ; F1 =: r` | RL01, RL09 |
| `r =: s` with `r` in F1 | `F1 =: s` (the register memory holds `r`); with `r` in no register `F MOVE r,s` | RL01, RL07 |
| `r + s =: t`, `-`, `*`, `/` | `F1 := r ; F1 + s ; F1 =: t`; the next one takes F2 (smallest stamp, the same rule as W1 to W4) | RL02 |
| `-r`, `ABS r` | `F1 := r ; F1 NEG`, `F2 ABS` | RL02, RL08 |
| `r + s * t` and nested | `F2 * s ; F2 + r`; a right operand in a register: `F2 * F1` (+ and * change places) | RL02 |
| five live values | `F1 =: B.24B:S` and later `F1 * B.24B:S` (SAVRG, as for W) | RL08 |
| `a =: b =: c` | `F1 := a ; F1 =: b ; F1 =: c` | RL08 |
| `r + s =: r`, `-`, `*`, `/` | in place: `F ADD2 r,s`, `F SUB2`, `F MUL2`, `F DIV2` (identical to the INTEGER probe RL05) | RL04, RL05 |
| `r + r =: r` with `r` in a register | `F ADD2 r,r` from MEMORY: the place is forgotten before the operand is read; the INTEGER does the same | RL02, RL06 |
| `r < s =: f` | `W STZ B.24B:S ; F COMP2 r,s ; IF >= GO ; W SET1 B.24B:S ; W MOVE B.24B:S,f` (F COMP when the left one is in F1) | RL03, RL07 |
| `IF r < s` | `F COMP2 r,s ; IF >= GO`; `AND` stops as soon as the answer is known | RL03, RL09 |
| `r CONVERT INTEGER =: n` | `F WCONV r,W1 ; W1 =: n` | RL01 |
| `h CONVERT REAL` (INTEGER2, INTEGER1) | `H FCONV h,F1`, `BY FCONV b,F2` | RL10 |
| `r CONVERT INTEGER2`, `INTEGER1` | `F HCONV F1,H1`, `F BYCONV F1,BY2` | RL10 |
| `7 CONVERT REAL` | `BY FCONV 7B,F2`: the constant is converted when the program runs, in the smallest UNSIGNED size: 0 a word, 1 to 255 a byte, 256 to 65535 a halfword, more a word | RL11 |
| `-3 CONVERT REAL` | the negation of `3 CONVERT REAL`: `BY FCONV 3B,F1 ; F1 NEG` | RL11 |
| `n CONVERT REAL` after a call | `W FCONV W1,F1` (the source is the register) | RL09 |
| a routine with REAL locals | `F1 := B.24B:S` and so on, the same rules in the frame | RL07 |
| `OUTPUT(1,'F8.3',r)` | as for an INTEGER, `F MOVE r,R.44B:S` or `F1 =: R.44B:S`, then `CALL #UTRE` | RL12 |

The registers are entries 8 to 11 of the tables of the real compiler (12 entries; entries 4 to 7 are
W1 to W4). Each file is given out among itself, by the stamp, as W1 to W4 (`giveout_in`).

## 2. A fault of the real compiler (copied)

`128 CONVERT REAL` is -128.0, `200 CONVERT REAL` -56.0, `255 CONVERT REAL` -1.0, `32768 CONVERT REAL`
-32768.0, `65535 CONVERT REAL` -1.0 under nd500x (`RL13`): the constant is written without sign
and read back with a sign. `docs/real-compiler-faults.md` 1.30. Our object is the real one, so ours is
wrong in the same way. `RL13` is therefore in `bytes_nd500` and NOT in `e2e_nd500`.

## 3. Built, and refused by name

Built (ND-500 only): a plain 32-bit REAL data-element of the module or of a routine, with no start
value; `+ - * /`, unary minus, `ABS`; the six relations in values and conditions; `=:` between two
REALs; `CONVERT` between INTEGER1, INTEGER2, INTEGER4 and REAL, and from a constant that is not
negative; OUTPUT of a REAL.

Refused by name (message `not compiled yet: ...`): every REAL literal and a start value; REAL8 and
`REAL PRECISION`; a REAL as parameter, in-value, out-value, array element or record component;
`**`, `++`, `--`, `:=:` on a REAL; INPUT of a REAL; `CASE` and `FOR` on a REAL. A REAL that reaches
any other integer path (the net `real_misplaced`) is refused as `a REAL in this place (line n)`. The
host back end and the ND-100 back end refuse every unit with a REAL (`not compiled yet: REAL on this
back end`); that is B4.

## 4. Gates

| Gate | Before | After |
|---|---|---|
| `planc_unit_tests` | 204 of 204 | 204 of 204 |
| `bytes_nd500` | 508 of 514 probes match, 6 open | 521 of 527 probes match, 6 open (the 13 new probes `RL01` to `RL13` all match) |
| `bytes_nd500_lengths` | 514 | 527 |
| `e2e_nd500` | 464 of 464 | 465 of 465 |
| `tutorial_nd500` | 135 of 188, 9 open | 138 of 188, 6 open (T1701, T1703, T1706 take their line out of `tests/tutorial/OPEN`) |
| `ctest -E "npl|mac|e2e_nd100"` | 100 percent | 100 percent (`e2e_chat_host` failed once under load and passed alone) |

`e2e_nd100` was not run: nothing of the ND-100 back end changed.
