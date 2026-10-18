# A component of some bits in an element of an array of records: the registers (PLAN.md D6b, BUGS.md PD4)

Measured 2026-10-19 on PLANC-500 G under nd500x, probes `tests/oracle/be/PKV33` to `PKV38` (the
real listings and objects are in `tests/bytes/golden`, the real domains in `tests/ndlink/order`,
the run output next to each probe as `.out`). All seven are now byte for byte the real object.

## What the real compiler does

PKV33 had one difference left: when one expression read a component of an element twice, ours
gave the second read other registers. Reading the real listing of each read:

| Place of the read | Real order | Example (PKV33) |
|---|---|---|
| left operand, or alone (value loaded into a chosen register) | the register of the VALUE first, then the index in the next | line 19: `W4 := 4B; BY RLADDR va(W4); W3 GETBF` |
| right operand of an instruction (`BY3 + BY2`, `BY3 COMP BY1`) | the INDEX first, then the register of the value | line 19: `W1 := 4B; BY RLADDR va(W1); W2 GETBF` |

(The same two orders were already measured for a SIGNED component in PKR06; the right-operand
order holds for an unsigned one too.) GIREG is unchanged: the register with the smallest stamp,
ties to the lowest number.

Second rule, from line 22 `IF va(2).py = va(i).py`: when two places packed by bits are compared,
the index of the right one that is an operation (`i * 2`) is worked out BEFORE the left one is read:

```
W2 := i; W2 * 2B; W4 := 4B; BY RLADDR va(W4); W3 GETBF ..; BY RLADDR va(W2); W1 GETBF ..; BY3 COMP BY1
```

In a `+` (line 20) the index was already worked out first in ours; only the compare read the left
one first.

Third rule, from `PKV38` (compares and a subtraction) and `PKV39` (ten statements, signed component
`ps` as left and right operand of `+ - *` and `n + ..`, with constant, data-element and worked-out
index): a SIGNED component of an element as the LEFT operand of an operator or of a compare takes
the register of the VALUE first and the index behind it (`W4 := 4B; BY RLADDR va(W4); W3 GETBF ..`
with W3 the register of the smallest stamp). Where the component is a call parameter
(`p(arr(3).ps)`, PKR06) the index still comes first. The right operand is index first in both.

## What was built

- `src/be-nd500/packed.inc`: `packed_operand` takes the index of a component of an element first
  for an unsigned component as well (`packed_place_is_elem`).
- `src/be-nd500/regs.inc`, `val_jump`, relation: when both sides are places packed by bits, the
  right side is set up (`val_operand`) before the left one is read.
- `regs.inc`, `val_binary` and `val_jump`: the left operand is loaded with `pk_value_first`, so
  `load_value` does not use the index-first order of a signed component (`packed_base_first`).

## Index that is worked out (the other half of D6b)

`PKV34` (read, `+ 1`, compare, store, signed, two reads), `PKV35` (`++` and `--`, value used or not),
`PKV36` (`WRITE` and `READ WRITE` parameter), `PKV37` (FOR up and IN REVERSE with a sign), all with
the index `i + 1`: ours was equal at once, nothing to build. `PKV38`: compares with constant,
data-element and worked-out indexes on both sides, equal.

Not measured: an element of a record behind a pointer or in the frame with a worked-out index in
these places; a component of ONE bit with a worked-out index.
