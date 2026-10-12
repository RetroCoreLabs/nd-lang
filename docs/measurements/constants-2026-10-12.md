# Arithmetic between two constants - measured 2026-10-12

Asked because of `BUGS.md` A16 and A17: what do the real compilers do with an operator whose
two operands are constants (`4 * 2` in `a + 4 * 2 =: b`)? Probes: `tests/oracle/exp/KC01`
(PLANC-500 G) and `tests/oracle100-fe/KC01`, `KC02`, `KC03` (PLANC-100 F).

## Both compilers work the part out when they compile

PLANC-100 F, the generated code (the linker's `LIST-BRF-CODE` of KC02 and KC03):

```text
a + 4 * 2 =: b        LDA I a ; AAA 10        ; STA I b     (10B = 8)
a + 200 * 200 =: b    LDA I a ; ADD (116100B) ; STA I b     (116100B = 40000)
```

No multiply is in the object. PLANC-500 G: `5 + 1 * 2` is one constant in its object
(`W MOVE 14B,a`, probe MAC06 line 9, `docs/be-nd500/byte-differences.md`).

## The arithmetic is 32 bits wide on both; the result is cut where it is used

PLANC-100 F, `INTEGER : a, b` (16 bits), `a` = 1 (KC01):

| Statement | Prints | Reading |
|---|---|---|
| `a + 4 * 2 =: b` | 9 | |
| `300 * 300 =: b` | 24464 | 90000 cut to 16 bits |
| `a + 200 * 200 =: b` | -25535 | 40000 as a 16-bit word is -25536 |
| `1000 * 1000 / 1000 =: b` | 1000 | 1000000 / 1000: NOT worked out in 16 bits (that gives 16) |
| `30000 + 30000 =: b` | -5536 | 60000 cut to 16 bits |
| `a + (30000 + 30000) / 2 =: b` | 30001 | 60000 / 2 = 30000: not in 16 bits (that gives -2768) |

PLANC-500 G, `INTEGER : w, a`, `INTEGER2 : h1`, `INTEGER1 : b1`, all three set to 1 (KC01):

| Statement | Prints | Reading |
|---|---|---|
| `a + 4 * 2 =: w` | 9 | |
| `h1 + 200 * 200 =: w` | -25535 | the constant 40000 fits two bytes, so the add is a halfword add |
| `b1 + 20 * 20 =: w` | 401 | 400 does not fit a byte: `b1` is widened to a halfword |
| `100000 * 100000 =: w` | 1410065408 | ten thousand million cut to 32 bits |
| `200 * 200 =: h1` | -25536 | |
| `h1 + 300 * 300 =: w` (h1 = -25536) | 64464 | 90000 needs four bytes: `h1` is widened to four |

Every line fits one rule: the part between constants is worked out at compile time in 32-bit
arithmetic that wraps (the same arithmetic as `CONSTANT` values, probes LEX37, LEX45, EXP02 -
`eval` in `src/fe/directives.inc`), and the ONE constant that comes out then behaves like a
constant written in the source: it takes the size of the operand beside it when it fits
there (`const_size` and `unify` in `src/fe/lower.c`; probes BE05, BE06).

Not measured: a divide by zero between constants, `**`, `MOD`, `SHIFT` and the word operators
between constants, a part with a `CONSTANT` name in it, and whether PLANC-100 F ever keeps
more than 32 bits (no probe overflowed 32 bits there).

## Measured later the same day: every operator, on PLANC-500 G

Probes `tests/oracle/be/KF01` to `KF09` (real listings in `tests/bytes/golden`): in every
line the store is ONE `W MOVE` / `W SET1` / `W STZ` of the value, so the part was worked out
by the compiler. No probe gave a diagnostic.

| Source | Value | Source | Value |
|---|---|---|---|
| `7 + 3`, `7 - 3`, `7 * 3` | 10, 4, 21 | `2147483647 + 1` | -2147483648 |
| `7 / 3`, `-7 / 3`, `7 / (-3)` | 2, -2, -2 | `-2147483647 - 2` | 2147483647 |
| `7 / 0`, `-7 / 0`, `0 / 0` | 2147483647, -2147483648, 0 | `(-2147483647 - 1) / (-1)` | -2147483648 |
| `7 MOD 3`, `-7 MOD 3`, `7 MOD (-3)`, `-7 MOD (-3)` | 1, -1, 1, -1 | `7 MOD 0`, `-7 MOD 0`, `(-2147483647 - 1) MOD (-1)` | 0, 0, 0 |
| `2 ** 10`, `2 ** 31`, `2 ** 32`, `2 ** 40` | 1024, -2147483648, 0, 0 | `3 ** 40`, `(-2) ** 31`, `0 ** 0`, `2 ** 0` | 689956897, -2147483648, 1, 1 |
| `2 ** (-1)`, `0 ** (-1)`, `2 ** (-2)`, `(-2) ** (-1)`, `3 ** (-1)` | 0 each | `1 ** (-1)`, `1 ** (-2)`, `(-1) ** (-1)`, `(-1) ** (-2)`, `(-1) ** (-3)` | 1, 1, -1, 1, -1 |
| `7 SHIFT 2`, `-8 SHIFT -1`, `1 SHIFT -1` | 28, -4, 0 | `1 SHIFT 31`, `-8 SHIFT -31` | -2147483648, -1 |
| `1 SHIFT 32`, `33`, `40`, `127`, `200` | 1 each (no shift) | `-8 SHIFT -32`, `-33`; `1 SHIFT -40` | -8, -8; 1 |
| `64 SHIFT 250`, `1 SHIFT 257`, `1 SHIFT -250` | 1, 2, 64 (the count is its low byte with sign) | `64 SHIFT 224`, `64 SHIFT 225`, `1 SHIFT -225`, `1 SHIFT -224`, `1 SHIFT -129` | 64, 0, -2147483648, 1, 1 |
| `6 AND 3`, `6 OR 3`, `6 XOR 3`, `NOT 6` | 2, 7, 5, -7 | `- 7`, `ABS (3 - 7)`, `ABS (-2147483647 - 1)`, `-(-2147483647 - 1)` | -7, 4, -2147483648, -2147483648 |
| `k7 + k3` (CONSTANT names), `17B + 1` | 10, 16 | `3 = 3`, `3 > 4`, `-1 < 1`, `TRUE AND FALSE`, `NOT TRUE`, `kt AND FALSE` | T, F, T, F, F, F |

Mixed with a data-element `a`: only a part whose operands are ALL constants is worked out.
`k7 * 2 + a` is `W2 := 16B; W2 + a`; `a + 4 * 2` is `W2 := a; W2 + 10B`; `2 + 4 + a` is
`W2 := 6B; W2 + a`; `a + 4 + 2` stays `W2 + 4B; W2 + 2B`; `a - 2 * 3` is `W2 - 6B`. One
operator disappears with a constant operand: `a + 0` and `a + (3 - 3)` write no add
(`W2 := a; W2 =: w`; with a halfword `H WCONV h1,W2; W2 =: w`). `0 + a`, `a - 0`, `a * 1`,
`a * 0`, `0 * a`, `a OR 0` and `a / (2 - 2)` are all written out (`W2 / 0B`).

A condition between constants has no compare: `IF 3 > 4 THEN x ELSE y ENDIF` is `GO` over x, x,
`GO`, y; `IF k7 > k3 THEN x ENDIF` is only x; `DO WHILE 3 > 4` is `GO` out, the body, `GO` back.

Not measured: a character constant, an enumeration value or `SIZE(...)` as an operand;
`TRUE = FALSE`; all of it on PLANC-100 F.

## What ours does - done for both machines (`BUGS.md` A17, nd100 D22)

Since round three of the byte work `src/fe/lower.c` (`fold_constants`) makes the constant for
the ND-500 sizes, exactly as in the table above; the nine probes match the real object byte
for byte and print what the real programs print. Since 2026-10-13 it makes the constant
for the ND-100 too: every operator was measured on PLANC-100 F (probes `tests/oracle100`
KG1 to KGJ; all values in `docs/be-nd100/const-patterns.md`), and `/`, MOD, `**` and SHIFT
give OTHER values there than in the table above (`7 / 0` is 1, `7 MOD 0` is 7, the
exponent is 16 bits, the shift count 6 bits) - they are worked out per machine in
`src/fe/fold100.inc`. The paragraphs below describe what `lower.c` did before.

`lower.c` makes an operation for the two constants and `unify` gives it four bytes on every
target. So:

- ND-500: `h1 + 200 * 200 =: w` is worked out in four bytes at run time and gives 40001,
  where the real program prints -25535. The program computes something else, not only other
  bytes. (Not run through our tool chain for this file; it follows from the widths `unify`
  gives. KC01 is not in the run list of `e2e_nd500`.)
- ND-100: the four-byte operation is refused by the back end ("arithmetic on 32-bit values"),
  so `a + 4 * 2 =: b` does not compile. Giving the operation two bytes there instead would
  compile it and make `1000 * 1000 / 1000` give 16 where PLANC-100 F gives 1000: a width
  alone cannot be right, on either machine.

The fix is one thing for both targets: work the part out when compiling, as measured above.
