# The four "not verified" items of byte-differences.md 16.6, measured (PLAN row D12)

Measured 2026-10-18 on the real PLANC-500 G under nd500x (`tools/oracle/run-probes.sh`). Probes in `tests/oracle/be`
(`NAME.PLNC`, `NAME.diag`, `NAME.out`; the real object and listing are `tests/bytes/golden/NAME.NRF` and `.LIST`).
Ours is compared with `bytes_nd500` (object bytes, address fields by target).

| Item of 16.6 | Probe | Result |
|---|---|---|
| 1. what the register memory holds behind the store that ends a round of a FOR over a variable that is never negative | `FX01` | ours is the real object. No change. |
| 2. a routine inside a routine whose frame holds a front-end word that is not in `ir_hidden` | `NH01`, `NH02`, `NH06` | not separable, section 3. Open: `BUGS.md` PD6. |
| 3. a FOR over a list inside such a routine | `NH03`, `NH04` | `NH03` (no such word) is the real object. `NH04` has the word and stops at the same place as item 2. |
| 4. a control variable with sign and a limit without sign, variable not four bytes; a wider limit without sign | `FX02` | measured; ours differed in 11 of 15 loops; built; now the real object. Section 2. |

## 1. FOR over a never-negative variable, then a read of the variable (`FX01`)

Ten loops: `u1` (0:255) and `v1` (0:65535), limit a constant, a data-element, an operation, and REVERSE; after each
loop a read of the variable (`u1 =: t`, `u1 + 2 =: s`, `u1 * 3`, `IF u1 > 4`). The real object and ours are the same
byte for byte, so what the compiler keeps in the register memory after the loop is what ours keeps (the variable is read
again). `FX01` goes on `tests/bytes/MATCH`.

## 2. A variable with sign and a limit without sign (`FX02`)

Variables `b1` INTEGER1, `h1` INTEGER2, `s1` RANGE (-100:100), `i` INTEGER; limits `u2` RANGE (0:255), `v2` RANGE
(0:65535), `w2` RANGE (0:100000) (four bytes), each named as a plain variable; and three REVERSE loops.
Rules the real compiler follows (it never writes `LOOPI` here):

| Limit size against the variable | In front of the first round | End of a round |
|---|---|---|
| equal (`b1`:`u2`, `h1`:`v2`, `i`:`w2`) | `X COMP2 var,lim; IF >> GO` | `X WCONV var,R1; W1 + 1B; X1 =: var; X1 COMP lim; IF <<= GO` (`i`: `W INCR i; W COMP2 i,lim; IF <<= GO`) |
| bigger (`b1`:`v2`, `b1`:`w2`, `h1`:`w2`) | variable widened by sign into R1, `Y1 COMP lim; IF >> GO` | the same add, then `X WCONV R1,R2; Y2 COMP lim; IF <<= GO` |
| smaller (`h1`:`u2`, `i`:`u2`, `i`:`v2`) | `BY1 := u2; H COMP2 h1,R1; IF > GO` (the limit loaded without sign, a compare WITH sign) | `...; BY2 := u2; H1 COMP R2; IF <= GO` |

So the compare is without sign (`>>`, `<<=`) when the limit has no sign and is as big or bigger than the variable;
with a smaller limit it is with sign. The limit counts as "without sign" by its TYPE: `w2` (four bytes) too, though
the `nonneg` mark of the expression is off for a four-byte range on the ND-500. A limit INTEGER (with sign) keeps
the old rule (`LOOPI` for the same size). REVERSE with a constant lower bound is not changed (three loops, already equal).
Built in `src/fe/lower.c` (`for_limit_type_has_no_sign`, `lower_for_range`: `cmp_nosign`; this is a front-end change
because the choice of the loop form is made there); the back end is unchanged. Before: 11 of the 15 loops differed.
After: `FX02` is the real object, and no other probe changed (437 probes: 433 match, see the gate numbers in the commit).
`FX02` goes on `tests/bytes/MATCH`.

Odd: with `b1` INTEGER1 and `u2` = 200 the unsigned compare lets `b1` run through 128 to 200 (as -128 to -56), because
the variable is stored back as a byte and compared as a byte without sign. Not run (`FX02` uses limits 3, 4, 5).

## 3. Set relation with a worked-out side, in and out of a routine inside a routine (`NH01`, `NH02`, `NH04`, `NH06`)

The only front-end words that are not in `ir_hidden` are the two words `set_relation` makes for a side that is
worked out (`lower.c`, the `new_local` in front of `IRX_SETREL`; read from the calls of `frame_alloc`). To get one into a
routine inside a routine a set relation had to be written, and then the first difference is the relation itself, in a
plain routine too (`NH06`):

- real: `W1 := odds; W1 OR evens` (the side stays in a register); `W STZ flag`; `W1 =: B.34B`; `W STZ count`;
  flag at B.2CB, count at B.30B, the operand word at B.34B. With two sides worked out the right side's register is stored at
  B.34B and the left side's at B.38B (`NH06`, third relation: `W1 =: B.34B; W4 =: B.38B`, the left side was
  worked out first into W4).
- ours: both sides stored first into words that stay; flag and count come behind them (B.3CB and B.40B).
- the real operand words are pool temporaries: in `NH02` the limit of the FOR behind the relation lies at B.34B, the
  word of the flag.

That is a rule, but how the registers are chosen (W1 on the left in line 1, W4 in lines 2 and 3) and the order of the
two stores are from one case each. Not built; `BUGS.md` PD6. Because of this the question of item 2 - does the pool of
a routine inside a routine start behind such a word - has no probe that ends in a match or a clean difference.
`NH03` (the same nest, FOR over a list with `1:d, 7, 10:11`, no set word) is the real object; it goes on `MATCH`.

## 4. A crash of the real compiler (`NH05`)

`IF d IN (odds OR evens) THEN ...` in a plain routine: PLANC-500 G stops after the line (nd500x prints "No data
capability" MMU traps) and writes no summary. `NH05.diag` is empty and there is no golden object, as for `PKM03`.
`docs/real-compiler-faults.md` 4.12.
