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

## Round two (2026-10-21): INTEGER and INTEGER2 elements, IF, OUTPUT, call arguments

### A 32-bit product stored into an INTEGER or INTEGER2 element (QS11, QS12, QS29)

The measurement above said "the index is worked out first, at -161". That was wrong: -161 is the
variable `i` itself. The real object (read word for word from the listing) is the product first,
then the index loaded from its variable:

    b * i =: ia(i)    LDA ,B i ; SAD SHR 20 ; LDX ,B -176 ; STD ,X 6 ; LDD ,B b ; JPL I (5IMU ;
                      JPL I (5ERET ; COPY SD DA ; LDX ,B i ; STA ,X I ,B ia

`i * 70000 =: h(i)` is the same with the pair kept for the widened `i` (STD ,B -157) as in the table
above. They run and print as the source says (QS11 ia(2) = 6, QS29 h(2) = 8928, the low 16 bits
of 140000). Built in `elem_store_head` (`emit100_data.inc`): a 32-bit value with a call in it
goes through the ordinary element store when the index is a constant or a variable; the value is
worked out into A (`COPY SD DA`), the index is loaded into X after it. All three give the real
object. Not measured: an index that needs A (`ia(i + j)`, `ia(q2(i))`) behind a product; those
stay refused.

### The pair in an IF condition, an OUTPUT number and a call argument (QS40 to QS50)

Eleven probes with a later slot in the statement; real object compared with ours:

| Probe | Statement | Result |
|---|---|---|
| QS40 | `IF i * 70000 + j * 70000 > a THEN` | same as before the change |
| QS41 | `IF i * 70000 > a THEN ... ENDIF` then `i * 70000 =: c` (next statement starts at -157 again) | same |
| QS42 | `IF (a + 1) * b > i * 70000 THEN` | same |
| QS43 | `OUTPUT(1,'I11', i * 70000 + j * 70000)` | differed: fixed |
| QS44 | `OUTPUT` of `(a + 1) * b + a * b`, then of `i * 70000` | differed: fixed |
| QS45 | `IF q(i) + i * 70000 > a THEN` | same |
| QS46 | `show(i * 70000 + j * 70000)` | same |
| QS47 | `show(i * 70000)` then `show(j * 70000)` | same |
| QS48 | `add4(i * 70000, j * 70000) =: c` | differed: fixed |
| QS49 | `show(add4(i * 70000, a * b))` | same |
| QS50 | `show(a * b + i * 70000)` | same |

The kept-pair rule holds in all three places: the pair of the widened left operand stays taken
to the end of the statement. Two things were different, both inside an argument that is not the
first (where FREES is moved past the words already written):

1. A left operand that has to be worked out is worked out BEFORE FREES moves. `add4(i * 70000,
   j * 70000)` is `... STD ,X 6 ; LDA ,B j ; SAD SHR 20 ; STD ,B -156 ; COPY SX DA ; AAA 10 ; STA ,B -176
   ; LDD * 70000 ; ...` (ours moved FREES first).
2. The product that waits while FREES goes back stays in its pair and is loaded from there by the
   user: `OUTPUT(1,'I11', i * 70000 + j * 70000)` is first product `STD ,B -156`, second `STD ,B
   -152`, then `LDD ,B -156 ; COPY SD DT ; COPY SA DL ; LDD ,B -152 ; RADD ; RADD`. Ours reloaded
   the product into A,D right after FREES and then stored it again, and added in the other order.

Built in `long_muldiv` (`emit100_long.inc`): the product stays an operand of kind "waited in a
pair" (`product_temp`). A call that takes the product as the argument still gives the same code
(`LDD ,B t ; LDX ,B -176 ; STD ,X k`). Not measured: a left operand that is a sum or another call in
such an argument; the order for it follows the same rule (worked out first) but is **not verified**.
