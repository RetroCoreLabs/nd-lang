# The slot of the product in `i * 70000 =: q(i)`: what PLANC-100 F does, 25 probes

Measured 2026-10-21 on the real PLANC-100 F, BRF-LINKER C01 and PLANC-1BANK, on nd100x with the
32-place right shift (`tools/oracle/run-probes100.sh`; object read with `LIST-BRF-CODE`).
Probes `tests/oracle100/QS01.PLNC` and following (22 numbers, 3 more refused by ours, see
below) and the two older ones `LX2P`, `LX2M`; the real results are beside them (`.diag`,
`.out`). Closes `BUGS.md` nd100 D13c. All values in octal, B displacements as the listing
writes them.

## The rule

The left operand of a 32-bit `*`, `/` or `MOD` is an in-value in A,D when the library routine
(`5IMU`, `5IDV`, `5IMOD`) is called. When that operand had to wait in a pair of words of the
stack element (a widened INTEGER, a sum, the product of an earlier call), the pair is loaded
with `LDD ,B t` just in front of the call and is NOT given back: it stays taken to the end of
the statement. The product that comes back goes to the next free pair, and the doubled index
of an element target to the next free word:

    i * 70000 =: q(i)     SAD SHR 20 ; STD ,B -157 ; LDD * 70000 ; LDX ,B -176 ; STD ,X 6 ;
                          LDD ,B -157 ; JPL I (5IMU ; JPL I (5ERET ; STD ,B -155 ;
                          LDA ,B -161 ; SHA 1 ; STA ,B -153 ; LDD ,B -155 ; LDX ,B -153 ;
                          STD ,X I ,B -172

(the widened `i` in -157, the product in -155, the index in -153; ours gave the product the
pair -157 again and the index -155). The next statement starts again at -157 (QS28: two such
statements, the same three words twice).

What does NOT keep its words, as before: a word that held the doubled index of an element
operand (`q(j) * b =: q(i)`, QS15: the index word -157 is free after `LDX ,B -157`, the product
takes -156, the new index -157 again); a pair that held the sum of `+` or `-` (QS30: the sum
-157 is loaded for the subtraction, then the result goes to -157 again and the index to -155);
the pair of an operand that never waited (a variable or a constant on the left: nothing to keep).

## Table: probe, source, what was measured (routine locals, `i`=2, `j`=3, `a`=70000, `b`=3)

| Probe | Statement | Left operand waits in | Product | Index of target | Ours before |
|---|---|---|---|---|---|
| QS01 (LX2P) | `i * 70000 =: q(i)` | -157 (widened i) | -155 | -153 | differs |
| QS02 | `70000 * i =: q(i)` | nothing (i is the in-value) | -157 | -155 | same |
| QS03 | `a * i =: q(i)` | nothing | -157 | -155 | same |
| QS04 | `i * a =: q(i)` | -157 | -155 | -153 | differs |
| QS08 | `i * 70000 =: q(j)` | -157 | -155 | -153 | differs |
| QS09 | `i * 70000 =: q(2)` | -157 | stays in A,D (`SAX 4 ; STD ,X I ,B -172`) | - | same |
| QS13 | `a + i =: q(i)` | no call | - | - | same |
| QS15 | `q(j) * b =: q(i)` | index word -157, freed at LDX | -156 | -157 | same |
| QS17 | `i * 70000 + a =: q(i)` | -157 | -155 | -153 | differs |
| QS18 | `a + i * 70000 =: q(i)` | -157 | -155 | -153 | differs |
| QS19 | `i * 70000 =: q(i + 1)` | -157 | -155 | -153 | differs |
| QS20 | the same in the main program | -172 | -170 | -166 | differs |
| QS22 (LX2M) | arrays of the module, `i` local | -170 | -166 | -164 | differs |
| QS23 | `(a + 1) * b =: q(i)` | -157 (the sum) | -155 | -153 | differs |
| QS24 | `(a + i) * b =: q(i)` | -157 (the sum) | -155 | -153 | differs |
| QS25 | `a * b * a =: q(i)` | -157 (first product) | -155 | -153 | differs |
| QS26 | `i * 70000 + a * b =: q(i)` | -157 for the first call, the product of it -155 waits for the sum | next free | next free | differs |
| QS27 | `i * 70000 + a =: c` | -157 | (plain target: nothing after) | - | same |
| QS28 | `i * 70000 =: q(i)` twice | -157 each time | -155 | -153 | differs |
| QS30 | `(a + 1) - (b - 2) =: q(i)` | -157 (sum, no call) | -157 again | -155 | same |
| QS31 | `(a + 1) / b =: q(i)` | -157 | -155 | -153 | differs |
| QS32 | `(a + 1) MOD b =: q(i)` | -157 | -155 | -153 | differs |

QS10 (`i * 70000 =: c`, removed again from the set) and QS27 show nothing, since no word is taken
after the call when the target is a plain data-element. Offsets of the main program and of module-level arrays differ only in
where the first free word is (-172/-170 and -170/-166); the rule is the same.

## Built

`long_muldiv` (`src/be-nd100/emit100_long.inc`): a left operand that waited in a pair is loaded
without giving the pair back; the pair is put on `deferred` and `statement()` gives it back at the
start of the next statement. After the change all 22 compilable probes and `LX2P`, `LX2M` give the
real object word for word (`tools/oracle/nd100-diff/cmp.sh`); they are in the `must_object` list of
`e2e_nd100`.

## Not measured, left as it is

- Contexts other than an assignment: the same product in an `IF` condition, in an `OUTPUT`
  number, in a call argument. The older probes LR (OUTPUT, call arguments) pass with the rule
  because no word is taken after the call there; whether the real compiler keeps the pair to the
  end of THAT statement is **not verified**.
- INTEGER and INTEGER2 elements as the target of a 32-bit product (QS11 `b * i =: ia(i)`, QS12
  `b * i =: h(i)`, QS29 `i * 70000 =: h(i)`): the real compiler works the index out FIRST (a word
  at -161), then the product, then `COPY SD DA ; LDX ,B -161 ; STA ,X I ,B -170` (the low word is
  stored). They run and print as the source says (QS29 stores 8928, the low 16 bits of 140000).
  Ours refuses them (`a call or a store in the value stored into an array element`); not built.