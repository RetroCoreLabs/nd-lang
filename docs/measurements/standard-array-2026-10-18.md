# An array passed to a STANDARD routine (PLAN.md D10, BUGS.md PD2)

Measured 2026-10-18 on PLANC-500 G under nd500x, probes `tests/oracle/be/SA01` to `SA04` (the
real listings and objects are in `tests/bytes/golden`, the real domains in `tests/ndlink/order`).

## What the real compiler does

| Probe | Source | Real output |
|---|---|---|
| SA01 | `INTEGER ARRAY` of the module and of the frame; `MININDEX(a,1)` in the callee | `24     6     2` |
| SA02 | scalar then array, two arrays, array then a worked-out value (`n + 1`), arrays from 0 and from 1 | `8     8     2     6     6     7` |
| SA03 | the array parameter passed on to another STANDARD routine | `48` |
| SA04 | `BYTES` as the parameter | `66` |

Rules, all read from the listings:

- The parameter is ONE word of the callee frame (offset `B.24B` when it is the first one). It holds
  the address for index 0. No bounds travel.
- The callee reads `a(k)` as `Wn := k; W1 := IND(B.24B)(Wn)` (`BY1 := IND(B.24B)(Wn)` for BYTES).
- The caller puts the address into a temporary of THREE words and passes `IND(B.t)` in the CALL
  list; only the first word is used, but the demand of the routine (`ENTS`) counts all three
  (SA01 routine `fr`: `ENTS $0x2C`, the array ends at `B.40B` octal and the temporary takes 12).
  - module array: `W MOVE address,B.t`
  - array of the frame: `Wn LADDR B.y; Wn =: B.t` (register as for any address, GIREG)
  - a parameter passed on (SA03): `W MOVE B.24B,B.t`
- The three words are used again by the next descriptor of the routine, as for a descriptor
  (`desc_take`); nothing else in the frame is different from the call of a STANDARD routine
  with scalar parameters (no `IF K RET`).
- `MININDEX(a,1)` is `W1 := B.30B`, the word behind the parameter (real-compiler fault 2.20).

## What ours does now

The four probes equal the real object and the real domain, byte for byte (`bytes_nd500`,
`domains_nd500`). Front end: `lay_out_signature` gives a one-dimensional INTEGER or BYTES array
parameter of a STANDARD routine one word and marks it `is_desc`; the callee names it as `F_DESC`
with `one_word`, so the element and `MININDEX` code of an array parameter is used unchanged (the
word behind the parameter is read by `MININDEX`, as the real compiler does). Back end: `std_arg`
writes the three forms above.

## Not measured, refused by name

INTEGER2 and other element types, two-dimensional arrays, a WRITE array, a part of an array,
a row of a BYTES ARRAY as the argument. An array parameter of an ordinary routine passed on to a
STANDARD routine is refused too (its descriptor is three words; not measured).
