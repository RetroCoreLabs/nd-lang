# REAL literals and start values of PLANC-500 G (B3, third slice)

Measured 2026-10-19 on the real PLANC-500 G under nd500x WITH the Table 13 fix (binary built
2026-10-19 13:59, see `nd500x-real-literal-fault-2026-10-19.md`). Judged by the object the
real compiler writes. Probes in `tests/oracle/real`: `RL14` to `RL27` (real `.diag`, `.out`
beside them; the real code listing is in `tests/bytes/golden` for the ones in `MATCH`).
Open parts: `BUGS.md` B3.

## 1. Question: does the compiler truncate, or does the emulator have a second error?

Answer: the compiler's own algorithm truncates a literal, and no emulator error was found.

Evidence, in order.

1. Instruction trace of the compile of `3.14159 =: r` (`TRACEF`, 366732 lines). The only
   floating point instructions in the whole compile are `W DCONV`, `D MUL2`, `D ADD2`,
   `D DIV2`, `D MOVE`, `D COMP2`. There is NO `D FCONV`, `D FCONR` or any other double to float
   instruction. The 32-bit word is therefore not made by a conversion instruction. (Which
   integer instructions take it from the double is NOT verified; the word equals the top 32
   bits of the double, see 3.)
2. The text-to-number routine (compile addresses `0x08000FB2` to `0x0800127E`), per literal:
   the first digit `W DCONV` to D1 and stored; every further digit: `D MUL2 v,$10`, `W DCONV
   digit`, `D ADD2 v,D1`; then `D MOVE $1,scale`; for each digit behind the dot `D MUL2
   scale,$10`; then `D DIV2 v,scale`. With an exponent the net exponent is `e - (digits behind
   the dot)`: if it is zero or more, `D MUL2 v,$10` that many times and no division; if
   negative, `scale` is multiplied that many times and `D DIV2 v,scale` follows. Seen for
   `1.5E3` (two multiplications) and `2.5E-3` (four on the scale, one division).
3. Manual ND-05.009.4 section 7.2.7 (Floating point rounding), quoted: "Rounding up is done by
   adding one to the least significant bit of the mantissa. Rounding down is done by ignoring
   bits beyond the least significant bit." and Figure 20: "if G=1 and (St=1 or L=1) then add
   one to the least significant bit of mantissa". The conversion instruction text (CONV, page
   269): "The result is not rounded." and CONR: "The result is rounded."
4. nd500x against that text, instruction by instruction: 110 cases of `D DIV2`, `D MUL2` and
   `D ADD2` (the digit chain forms, 10^k divisors, random 55-bit operands) were run with
   `nd500x --aout ... --debug` and the 64-bit result compared with the rule of 7.2.7 worked out
   in exact fractions (script not kept in the repository; the cases were: 10 hand-picked
   quotients such as 314159/100000 and 1/3, 30 integer divided by 10^k, and 20 random operand
   pairs each for the three operations, 10 random operands times 10). Result: 110 of 110 equal, 0
   differ. `W DCONV` of a digit is exact (a 32-bit integer fits the 55-bit significand).
5. Whole chain against the real objects: the same chain in exact fractions with the rule of
   7.2.7 at every `D` step, then the top 32 bits of the double (cut, not rounded), gives
   the real compiler's word for every literal of `RL14` to `RL18` and `RL24` (positive,
   negative, fractions, exponents, `1.0E30`, `1.0E-76`, `65536.7`), with the digit rule of
   section 3 for the long ones. The one the question named: `3.14159` is `0x40A487E7` because
   the compiler writes the top word of the double; correctly rounded would be `E8`. No
   instruction result differed from the manual, so there is no emulator error to report.

Conclusion: copy the truncation. Two other ends of the range follow the manual too: a double
too large gives the largest value (`5.9E76` gives `0x7FFFFFFF`), and manual 6.5.1 (floating
overflow): "The largest possible floating point value will be stored in the destination".

## 2. The two ways the real compiler turns the double into 32 bits

| Where | Rule | Evidence |
|---|---|---|
| a literal in a statement or an expression (`1.5 =: r`, `r + 2.5`) | top 32 bits of the double, cut | `3.14159` `+10051103747B`, `65536.7` `+10420000054B` (fraction 44.8 gives 44) |
| a START VALUE (`REAL : h := 3.14159`, and arrays) | the double rounded to nearest, ties to even (the rule of 7.2.7; the trace of a start value shows integer instructions on the bytes of the double: bit 7 of byte 4 tested, bytes 5 to 7 ORed, `w1 + $1` on the word. Not followed to the end; the rule is taken from the data) | `3.14159` `10051103750B`; `RL25`, `RL27`: 8388609.0 gives ..000, 8388611.0 gives ..002, -8388611.0 gives ..002 with the sign, 8388610.5 gives ..001; the largest value `5.8E76` gives `20000000000B` (= 0x80000000: the word is incremented as a whole, the carry runs into the sign; a fault of the real compiler, `real-compiler-faults.md`) |

A START VALUE is always the 32-bit word, also for `2.0`, `1E3`, `-7.0`, `0.0` (`DATA 0B`). A
REAL8 start value is the whole double, high word then low word.

## 3. The digits: at most 17 are read

The real compiler reads the first 17 digits of the text (integer and fraction digits together,
leading zeros count) and drops the rest WITHOUT changing the magnitude. So:

- `12345678901234567890.0` is `12345678901234567` (1.2345677e16, three powers of ten too small);
  the same for 18 and 25 digits (`RL18`, and one-off runs).
- `0.000000000000000012345` (21 digits, 16 zeros) is zero: the first 17 digits are `0` and 16
  zeros. `0.00000000000000012345` is `1.0E-16` (digits `0`, 15 zeros, `1`).
- `00000000000000001.5` is `1` (17 integer digits, the `.5` is dropped); `000000000000000001.5`
  is zero.

An exponent range error: a decimal exponent above 76, or below -76, in the text gives
`Exponent is too large` (`1.0E77`, `1.0E-77`, `1E-80`, `8.6E-78`); `1.0E-76` and `1.0E76` are
accepted. `1.0E+5` (a plus sign in the exponent) is `ILLEGAL CHARACTER`. After four messages of
this kind in one module (`RL23` in its first form) the compiler printed `ILLEGAL MODULE
TERMINATION` and no summary; with three messages it finishes (cause not verified).

## 4. The operand form of a literal in code

The decision is taken on the 32-bit word AFTER the cut:

| Value (as the cut word) | Operand |
|---|---|
| zero | `F STZ` (`D STZ` for REAL8) |
| a whole number from -32 to 31 | the 6-bit short constant, `F MOVE 7B,place` (`-2B`) |
| a whole number from -128 to 127 | one byte constant (`63.0` is `77B`, `-33.0` is `337B`) |
| a whole number from -32767 to 32767 | two byte constant (`-32767.0` is `100001B`; `-32768.0` is NOT a whole number operand but the word) |
| anything else | the 4-byte float word, written `+10030000000B` |

`1.0000001` and `2.0000001` are cut to exactly `1.0` and `2.0` and are written as `1B` and `2B`.
For REAL8 (D) the same integer forms, and the non-whole values are the 8-byte pair high word
then low word (`D MOVE 10030000000B'0B,`).

## 5. In place, and with a literal on the left

`s + 1.0 =: s` is `F ADD2 s,1B` and `s - 1.0 =: s` is `F SUB2 s,1B`; there is no `F INCR` or
`F DECR` for a literal 1 (for an INTEGER the compiler writes `W INCR`). `s * 3.0`, `s / 2.0`,
`s + 0.0`, `s * 1.0`, `s / 1.0` are `F MUL2`, `F DIV2`, `F ADD2` with the integer operand. `1.0
+ s =: s` is not in place: `F1 := s; F1 + 1B; F1 =: s`. `RL29`.

## 6. What the real compiler does that is not built

- Arithmetic between two literals is worked out by the compiler (`0.1 + 0.2` is the constant
  0.3, `(1.5 + 2.5) * 2.0` is `F MOVE 10B`, `7.0 / 2.0` is 3.5; `RL28`), but `1.5 < 2.5` is
  `F COMP2 +10030000000B,+10044000000B` (both operands as constants). In which arithmetic it
  folds is not measured. Ours refuses these by name (`arithmetic on two REAL literals`).
- A START VALUE inside a routine is `INITIAL VALUE ILLEGAL HERE` (`RL26`); ours says the same.
- REAL8: `D MOVE` with the integer operand forms, else an 8-byte constant (`RL15`, `RL19`);
  the start value is the two words of the double (`RL21`, `RL27`). `nd500-as` writes an 8-byte
  constant only from decimal text through the host double, so the low word differs from the
  real one (`3.14159`: `B8` against the real `B9`). REAL8 arithmetic needs D1 to D4 (`RD01`).
  Not built.

## 7. Built, with the probes

| What | Probes (byte for byte, also the real domain) |
|---|---|
| a REAL literal in code: the cut word, the operand form, `F STZ`, the minus | `RL14`, `RL16`, `RL17`, `RL18`, `RL24` |
| literals as operands of `+ - * /`, relations, arguments, array elements | `RL22` |
| in place with a literal | `RL29` |
| start values of REAL and REAL ARRAY (rounded) | `RL20`, `RL25` |
| printed values right on nd500x | `RL20`, `RL22` (also in `e2e_nd500`) |

Unit tests: `tests/unit/test_realnum.c` holds 150 literal rows, 26 REAL8 rows, 58 start value
rows and 110 `D MUL2`/`ADD2`/`DIV2` rows, every one a measurement. Tutorial: `T1707` passes;
`T1601.out` and `T1707.out` were recorded again, `T1705.out` was not (it needs input; the
old file is right).

## 8. Gates

| Gate | Before | After |
|---|---|---|
| `planc_unit_tests` | 204 of 204 | 209 of 209 |
| `bytes_nd500` | 535 of 541, 6 open | 544 of 550, 6 open |
| `domains_nd500` | 544 equal, 1 refused | 553 equal, 1 refused |
| `e2e_nd500` | 475 of 475 | 477 of 477 |
| `tutorial_nd500` | 139 of 188, 5 open | 140 of 188, 4 open |
| `ndlink_oracle` | 490 links | 499 links |
| `ctest -E "npl\|mac\|e2e_nd100"` | 100 percent | 100 percent (23 tests) |

`e2e_nd100` was not run: nothing of the ND-100 back end changed (`jumps.c` is the ND-500 pass).
