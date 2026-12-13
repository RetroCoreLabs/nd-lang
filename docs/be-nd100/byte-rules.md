# The rules behind PLANC-100 F's bytes: register memory and the lists of address words

Written 2026-10-12. `src/planc/be-nd100/emit100_regs.inc` cites this file as "BR n".

Every row below is a line of a `NAME.CODE` file: the real BRF-LINKER's `LIST-BRF-CODE` of the
object the real PLANC-100 F wrote for `tests/oracle100/NAME.PLNC` (run
`tools/oracle/run-probes100.sh` on the probe; the file is `oracle-out/nd100/NAME/NAME.CODE`).
Addresses and words are octal, distances are decimal unless they end in B. `a b c d` are
INTEGER data-elements of the module. A probe named RG.. was designed for the register
memory, one named P.. for the lists; N100A..D are the first four probes.

Each rule is marked **mechanism understood** (the rule follows from one cause that explains
every row, and the back end is built as that cause) or **fits N probes** (the rule gives the
right bytes for the rows, and why the real compiler does it this way was not found).

No rule here was read from the code of PLANC-100 F itself: section 4 says what was looked at
in that program and what was found (the register tables were NOT found).

Round two (sections 1.9 to 1.13, 2.7) added the probes RL.. (words of the frame), RX.. (X),
RZ01 (the STZ memory), RC.. (register forms), PR.., PE.., PT10 (lists in routines).

## 1. The register memory

### 1.1 A is remembered as ONE data-element: the last one loaded or stored

| probe, lines | source | code | what it shows |
|---|---|---|---|
| RG01 501-503 | `5 =: a` `a =: b` | `SAA 5 ; STA I a ; STA I b` | a store leaves the data-element in A |
| N100A 502-505 | `300 =: b` `a + b =: c` | `LDA * ; STA I b ; ADD I a ; STA I c` | the same, used by the next statement |
| RG05 522-526 | `a + 1 =: a` `a + 2 =: b` | `LDA I a ; AAA 1 ; STA I a ; AAA 2 ; STA I b` | |
| RG01 562-566 | `a =: b` `a + 1 =: c` | `LDA I a ; STA I b ; LDA I a ; AAA 1 ; STA I c` | after the store A is `b`, no longer `a` |
| RG05 563-570 | `a =: b` `b =: c` `c =: d` `a =: d` | `LDA I a ; STA I b ; STA I c ; STA I d ; LDA I a ; STA I d` | one data-element, not a set |
| RG02 546-551 | `b =: c` `b - a =: d` | `LDA I b ; STA I c ; LDA I b ; SUB I a` | the same |
| RG08 613-623 | `DO WHILE a < 10 ... ENDDO` `a + 2 =: b` | `LDA I a ; SAT 12 ; SKP ; JMP out` ... out: `AAA 2` | a LOAD is remembered too |
| N100C 541-545 | `WHILE a > 0` `a - 1 =: a` | `LDA I a ; SKP LST SA ; JMP ; AAA - 1 ; STA I a` | the same |
| RG01 520-523 | `5 =: a` `5 =: b` | `SAA 5 ; STA I a ; SAA 5 ; STA I b` | a constant is NOT remembered |
| RG05 543-546 | `300 =: a` `300 =: b` | `LDA * ; STA I a ; LDA * ; STA I b` | the same, and each use has its own word |
| N100A 505-515 | `... =: c` `OUTPUT(1,'I8',c)` | `STA I c ; SAA 1 ; ... ; LDA I c` | anything that changes A makes it forget |

Rule: `LDA I v` and `STA I v` leave A known to hold `v`; every other instruction that can
change A makes A unknown; a call makes everything unknown. **Mechanism understood**, with one
part that is ours: WHICH instructions keep A is taken from the ND-100 Reference Manual (an
instruction is on the list only if it cannot change A), not from the real compiler. Built in
`regs_insn`, `regs_ref`, and used in `eval` (`emit100.c`, case IRX_VAR).

### 1.2 What is in A is used where it stands

| probe, lines | source (A holds) | code |
|---|---|---|
| RG06 525-530 | `b =: c` `c + 5 =: d` (c) | `AAA 5 ; STA I d` |
| RG06 545-550 | `c * 2 =: d` (c) | `SHA 1` |
| RG07 570-573 | `- c =: d` (c) | `COPY CM2 SA DA` |
| N100A 1143-1147 | `-300 =: b` `b / a =: c` (b) | `SAD SHR 20 ; LDT I a ; RDIV ST` |
| RG09 531-540 | `b =: c` `(a + c) * (c - a) =: d` (c) | `ADD I a ; STA ,B - 172 ; LDA I c ; SUB I a ; MPY ,B - 172` |

Follows from 1.1; nothing more is built for it.

### 1.3 `+` and `*` with the RIGHT side in A take the left side from memory

| probe, lines | source (A holds) | code |
|---|---|---|
| N100A 504 | `a + b =: c` (b) | `ADD I a` |
| RG06 565-570 | `b =: c` `a + c =: d` (c) | `ADD I a ; STA I d` |
| RG07 505-507 | `b =: c` `a * c =: d` (c) | `MPY I a ; STA I d` |
| RG07 524-530 | `b =: c` `a - c =: d` (c) | `LDA I a ; SUB I c` - not for `-` |
| RG07 545-553 | `b =: c` `a / c =: d` (c) | `LDA I a ; SAD SHR 20 ; LDT I c ; RDIV ST` - not for `/` |
| RG09 555-557 | `300 + a =: c` (nothing) | `LDA * ; ADD I a` - without memory the sides stay as written |
| RG09 574-576, 613-615 | `5 + a`, `5 * a` (nothing) | `SAA 5 ; ADD I a`, `SAA 5 ; MPY I a` |

A constant on the left with the right side in A is worked out the other way round too (RC01,
RC02; c in A):

| source | code | the form of |
|---|---|---|
| `5 + c`, `-5 + c` | `AAA 5`, `AAA -5` | `c + 5` |
| `300 + c` | `ADD *` (a constant word) | `c + 300` |
| `5 * c` | `MPY *` (a constant word) | `c * 5` |
| `2 * c` | `SHA 1` | `c * 2` |

**Fits 5 probes** (N100A, RG06, RG07, RC01, RC02; RL01 for words of the frame), mechanism not
found in the real compiler; the reading that explains every row: for `+` and `*`, when the
right operand is what A holds, A is kept and the left operand becomes the operand of the
instruction. Built in `binary`.

`v + v` and `v - v` (D10, closed): the value of v, then `RADD SA DA` 146055B, `RSUB SA DA`
146655B - with c in A (RG09 632-635) and with nothing known (`a + a` is `LDA I a ; RADD SA DA`,
`a - a` is `LDA I a ; RSUB SA DA`, RC01), a parameter the same (RC01 r1). `c + c + c` is `RADD
SA DA ; ADD I c`. `c * c` is `MPY I c` (RG10 610-613). **Mechanism understood** as far as: the
second operand is found in A, where the first one is; built in `binary`.

### 1.4 A relation with its RIGHT side in A: A goes to T, the left side is loaded

| probe, lines | source (A holds) | code |
|---|---|---|
| PS116 654-657 | `a + 1 =: b` `IF a < b` (b) | `STA I b ; COPY SA DT ; LDA I a ; SKP DA LST ST` |
| RG07 633-637 | `b =: c` `IF a > c` (c) | `STA I c ; COPY SA DT ; LDA I a ; SKP DT LST SA` |
| RG07 610-613 | `b =: c` `IF c > a` (c) | `LDT I a ; SKP DT LST SA` - the left side in A: 1.1 |
| RG03 531-534 | `a =: c` `IF c < b` (c) | `LDT I b ; SKP DA LST ST` |
| RG03 633-637 | `b =: c` `IF a < b` (c) | `LDA I a ; LDT I b` - c is not b |

**Fits 2 probes**, mechanism not found (the same length as `LDA ; LDT`). Built in `cond_jump`
for two data-elements of the module.

### 1.5 What is NOT remembered across a call

Every `OUTPUT` starts with `SAA 1 ; LDX ,B - 176` and loads its number again (N100A 506-515
and every other). X holding FREES is used again when no call came between (BE02 615-621);
that belongs to routines and is in `emit100_routines.inc` (`need_x`).

### 1.6 T is remembered after `LDT I v`

| probe, lines | source | code | what it shows |
|---|---|---|---|
| RG09 505-514 | `b / a =: c` `b / a =: d` | `SAD SHR 20 ; LDT I a ; RDIV ST ; STA I c ; LDA I b ; SAD SHR 20 ; RDIV ST ; STA I d` | one `LDT I a` |
| RG10 505-512 | `b / a =: c` `IF c < a` | `... LDT I a ; RDIV ST ; STA I c ; SKP DA LST ST` | used by a relation |
| RG10 531-544 | `b / a =: c` `5 =: a` `b / a =: d` | `LDT I a` at 533 and again at 542 | a store into `a` makes T forget it |
| RG10 561-571 | `IF c < a THEN 2 =: d ENDIF` `b / a =: c` | `LDT I a` at 562 and again at 571 | not carried over a label |

Rule: `LDT I v` leaves T known to hold `v` until a store into `v`, a label, a call or an
instruction that can change T. **Mechanism understood** for these four rows; which
instructions keep T is again taken from the reference manual. Built in `regs_insn`,
`regs_ref`, used in `op_simple`.

No case was found where the real compiler's memory changes what a program computes: the one
place where it could (the store into `a` in RG10) it forgets as it must.

### 1.7 At a label: A is known only if every way to the label leaves the same in A

| probe, lines | source | code | what it shows |
|---|---|---|---|
| RG03 604-616 | `IF a < b THEN 5 =: d ELSE 6 =: d ENDIF` `d + 1 =: c` | `SAA 5 ; STA I d ; JMP ; SAA 6 ; STA I d ; AAA 1 ; STA I c` | both ways leave `d`: used |
| RG08 505-515 | `1 =: d` `IF d < b THEN 2 =: d ENDIF` `d + 1 =: c` | `SAA 1 ; STA I d ; LDT I b ; SKP ; JMP ; SAA 2 ; STA I d ; AAA 1` | the jump and the THEN part both leave `d` |
| RG08 532-545 | `IF a < b THEN 5 =: d ELSE 6 =: c ENDIF` `d + 1 =: c` | ... `LDA I d ; AAA 1` | `d` one way, `c` the other: loaded |
| RG03 554-563 | `IF a < b THEN 3 =: d ENDIF` `IF a < b` | `LDA I a ; LDT I b` twice | `a` one way, `d` the other |
| RG08 562-564 | `5 =: a` `DO` `a + 1 =: a` | `SAA 5 ; STA I a ; LDA I a ; AAA 1` | the start of a loop: nothing known |
| RG08 566-574 | `a + 1 =: a` `WHILE a < 10` `ENDDO` `a + 2 =: b` | `STA I a ; SAT 12 ; SKP ; JMP out ; JMP back ; out: AAA 2` | the way out of a loop has one way in |

**Mechanism understood**: the state is carried by every jump to its label and joined there
with the state of the code in front; a label that a later statement jumps to cannot be
joined (its last way in is not compiled yet). Built in `regs_jump`, `regs_label`,
`label_only_from_before`, `regs_dead`. Not measured: a label of a `GO` statement.

### 1.8 A comparison with 0

| probe, lines | source | code |
|---|---|---|
| N100B 1152-1153, RG04 516-520 | `IF a < 0`, `IF b - a < 0` | `JAP` over the THEN part (130xxx) |
| N100B 1177-1200 | `IF a >= 0` | `JAN` (1304xx) |
| N100B 1210-1211, RG04 511-513 | `IF a = 0`, `IF a - 7 = 0` | `JAF` (1314xx) |
| N100B 1214-1215, RG04 541-542 | `IF a >< 0`, `WHILE a >< 0` | `JAZ` (1310xx) |
| N100B 1156-1160, RG04 504-506 | `IF a > 0`, `IF a + b > 0` | `SKP LST SA` 143050 `; JMP` |
| N100B 1203-1205, RG04 563-564 | `IF a <= 0`, `WHILE a <= 0` | `SKP GRE SA` 141050 `; JMP` |
| PZ1 503-505 | `IF a < 0 THEN` 135 words | `LDA I a ; SKP DA LST` 143005 `; JMP I` |
| PZ2, PZ3, PZ4 504 | `= 0`, `>< 0`, `>= 0`, far | `SKP DA EQL` 140005, `SKP DA UEQ` 142005, `SKP DA GRE` 141005, then `JMP I` |
| N100B 1076-1100 | `IF 0 = a` | `SAA 0 ; LDT I a ; SKP DA EQL ST` - the 0 on the left: the general form |

Rule: with the constant 0 on the right the compiler writes a skip on A alone and a jump;
when the jump is short and the ND-100 has a jump on A for the relation, the two words become
that one instruction. That the two-word form comes first is measured: the lists stand where
they would with two words (2.5). **Mechanism understood.** Built in `cond_jump` (the skip and
the jump) and `pool_shorten` (one word taken away).

### 1.9 A word of the frame is a data-element like one of the module

`p q` parameters at B-172, B-171; `x y` locals; `g h k` data-elements of the module.

| probe | source | code | what it shows |
|---|---|---|---|
| RL01 463-466 | `p =: x` `x + 1 =: y` | `LDA ,B p ; STA ,B x ; AAA 1 ; STA ,B y` | a store leaves the local in A |
| RL01 503-507 | `p =: x` `p + 2 =: y` | `LDA p ; STA x ; LDA p ; AAA 2` | A is x, no longer p: one data-element |
| RL01 524-526 | `5 =: x` `x =: y` | `SAA 5 ; STA x ; STA y` | |
| RL01 543-545, 604-606 | `q =: y` `x + y`, `x * y` | `ADD ,B x`, `MPY ,B x` | 1.3 for two locals |
| RL01 563-566, 624-631 | `q =: y` `x - y`, `x / y` | `LDA ,B x ; SUB ,B y`; `LDA x ; SAD SHR 20 ; LDT y` | not for `-` and `/` |
| RL01 647-652, 704-707 | `q =: g` `x + g`; `q =: y` `g + y` | `ADD ,B x`; `ADD I g` | 1.3, a local and a module data-element either way (N100E 623-626, N100F 606) |
| RL02 | `p =: x` `q =: y` `IF x < y` | `STA y ; COPY SA DT ; LDA x ; SKP DA LST ST` | 1.4 for locals (N100I 734-737) |
| RL02 | `q =: y` `IF y < x` | `LDT ,B x ; SKP DA LST ST` | |
| RL02 | `g / x =: y` `g / x =: h` | one `LDT ,B x` | 1.6: T remembers a local |
| RL02 | `g / x =: y` `5 =: x` `g / x =: h` | `LDT ,B x` twice | the store makes T forget |
| RL02 | `g / k =: x` `g / k =: h` | one `LDT I k` | T is kept over `STA ,B` |
| RL03 | `IF p < q THEN 5 =: x ELSE 6 =: x ENDIF` `x + 1` | `AAA 1` | 1.7 for locals |
| RL03 | the same with `6 =: y` in the ELSE part | `LDA ,B x ; AAA 1` | |
| BE01 536-537 | a routine with an in-value: `@ * 2` | `STA ,B in ; SHA 1` | the store of the in-value at the entry counts |
| BE02 546-551; RL05 | `mix(x, y, x)`; `v2(g, g)` | `LDA x ; STA ,X 6 ; LDA x ; STA ,X 10`; `LDA I g` twice | a store through X makes A forget |
| RX02 | `rw(y)` `v(y)` | `LDA ,X 6 ; STA ,B y ; STA ,X 6` | the copy-back leaves y in A |

**Mechanism understood**: it is the memory of 1.1, 1.6 and 1.7 with one more kind of name.
Built in `emit100_regs.inc` (`frame_var`, `regs_insn`) and `place_var` in `emit100.c`. Not
named: the words the back end takes for values that wait.

RETURN: the call of 5LEAV (in the main program: 5QUIT) leaves the memory as it was, and the
label behind joins as always.

| probe | source | code |
|---|---|---|
| RL03; BE04 461-464 | `IF p = 0 THEN RETURN ENDIF` `p + 1 =: g` | `LDA ,B p ; JAF ; JPL I (5LEAV ; AAA 1` |
| RL05 720-723 | main program: `IF g = 0 THEN RETURN ENDIF` `g + 1 =: h` | `LDA I g ; JAF ; JPL I (5QUIT ; AAA 1` |
| BE01 562-565; N100E 620-622 | `IF n <= 1 THEN 1 RETURN ENDIF` `n * ...` | `SAA 1 ; JPL I (5LEAV ; LDA ,B n` |
| PR2 463-466 | `IF n = 0 THEN n RETURN ENDIF` `n =: x` | `LDA ,B n ; JAF ; JPL I (5LEAV ; LDA ,B n` - the value of a RETURN makes A unknown though no instruction was written for it |
| RL05 | `IF p = 0 THEN p ERRETURN ENDIF` `p + 1 =: g` | `LDA ,B p` again: 5ERET forgets like a call |

**Fits 6 probes**, mechanism not found. Built in `routine_return` and at `IRS_RETURN`.

### 1.10 An operand that T holds is taken from T

| probe | source (T holds a) | code |
|---|---|---|
| RC02 | `b / a =: c` `c + a =: d` | `RADD ST DA` 146065B |
| RC02 | `b / a =: c` `c - a =: d` | `RSUB ST DA` 146665B |
| RC02 | `b / a =: c` `a + 1 =: d` | `COPY AD1 ST DA` 146565B: A := T + 1 |
| RC02 | `b / a =: c` `c * a =: d` | `MPY I a`: no multiply between registers |
| RL05 | `g / x =: h` `x + 1 =: g`, x a local | `COPY AD1 ST DA` |
| RL06 | `b / a =: c` then `a + 2`, `a - 1`, `a =: d` | `COPY ST DA` 146165B (the load from T), then `AAA 2`, `AAA -1`, `STA I d` |
| RL06 | `b / a =: c` `1 + a =: d` | `SAA 1 ; RADD ST DA` |

**Mechanism understood** as far as: the operand is looked up in the registers first. Built in
`reg_operand` and `binary` (`emit100.c`). The load from T (`COPY ST DA`) was found by the work
on BOOLEAN (`docs/be-nd100/data-patterns.md`).

A case where the real compiler's memory CHANGES THE RESULT (`BUGS.md` nd100 D12, probe RC03):
`b =: c` `c / c =: d` is `LDA I b ; STA I c ; SAD SHR 20 ; COPY SA DT ; RDIV ST`. The divisor
is taken from A because A is known to hold c - but `SAD SHR 20` has just made A the sign of
the dividend. The division is by 0 and the program prints 0 for 300 / 300. Ours writes `LDT I
c` and prints 1; the object differs for good.

### 1.11 The data-element last set to 0 (STZ)

| probe (RZ01) | source | code | what it shows |
|---|---|---|---|
| | `0 =: a` `a =: b` | `STZ I a ; STZ I b` | a is known to be 0 |
| | `0 =: a` `a =: b` `b =: c` | three `STZ` | the name moves on |
| | `0 =: a` `0 =: b` `a =: c`; `0 =: a` `a =: b` `a =: c` | `LDA I a ; STA I c` | one data-element, the last |
| | `0 =: a` `5 =: b` `a =: c` | `STZ a ; SAA 5 ; STA b ; STZ c` | kept over a load and a store of another |
| | `0 =: a` `v(a)` | `STZ I a ; LDX ,B -176 ; STZ ,X 6` | an argument too |
| | `0 =: a` `IF d > 0 THEN 1 =: c ENDIF` `a =: b` | `LDA I a ; STA I b` | not carried over a label |
| | `0 =: a` `5 =: a` `a =: b` | `STA I a ; STA I b` | a store into it: A has it |
| | `0 =: a` `d + a =: c`; `IF a = 0` | `LDA I d ; ADD I a`; `LDA I a ; JAF` | used for a store only |
| RL04 | `5 =: a` `0 =: b` `a + 1 =: c` | `STA a ; STZ b ; AAA 1` | STZ keeps A (and T: `b / a` twice with `0 =: d` between has one `LDT`) |
| RL04 | `5 =: a` `0 =: a` `a + 1` | `LDA I a` | STZ of the data-element A holds: forgotten |
| RL06 | a local: `0 =: x` `x =: y`; `0 =: x` `v(x)` | `STZ ,B y`; `STZ ,X 6` | the same for a word of the frame |

**Mechanism understood** as a fourth register in the memory, "zero", that holds one
data-element like A. Built in `regs_insn`, `regs_ref` (`z_var`), `is_zero_store`,
`call_routine`. `0 =: a ; a + 1 =: b ; a =: c` is `STZ I c`
(RL06): kept over a load and arithmetic too. Not measured: a data-element that A and "zero"
both hold at the store; ours then takes A.

### 1.12 X: what a call needs is loaded once

| probe | source | code | what it shows |
|---|---|---|---|
| RX01 | `rw(g)` `v(3)` | `LDX ,B -176 ; LDA ,X 6 ; STA I g ; SAA 3 ; STA ,X 6` | X holds FREES from the copy-back on |
| RX01; BE02 617-620 | the same with `5 =: h` or `k / g =: h` between; an OUTPUT behind | no `LDX` | kept over statements |
| RX01 | `rw(g)` `IF g > 0 THEN 1 =: h ENDIF` `v(3)` | no `LDX` | joined at a label |
| RX01 | `rw(g)` `IF g > 0 THEN v(1) ENDIF` `v(3)` | `STA ,X 6` in the THEN part, `LDX` behind the label | a call on one way: forgotten |
| RX02 | `rw(x)` `DO WHILE x < 8 ; v(x)` | `LDX` in the loop | the start of a loop |
| N100E 1533-1537 | a call inside the second argument | `COPY SX DA ; AAA 7 ; STA ,B -176 ; SAA 1 ; LDX ,B -176` | a store into FREES: forgotten |
| PE2 1115-1121; DB4 1126 | `OUTPUT(1,'I6',r1(0))` | `COPY SX DA ; AAA 12 ; STA ,B -176 ; COPY SA DX ; STZ ,X 6` | A holds FREES after its store: X is loaded from A, 146157B |

**Mechanism understood**: X is one more register of the memory, and FREES one more word of
the frame. Built in `regs_insn`, `regs_ref`, `regs_jump`, `regs_label` (`x_frees`, `lab_x`)
and `need_x`. The routines file has no X state of its own any more.

### 1.13 What a call and the entry leave known

A call (`JPL I`) forgets A, T, X and "zero"; so does the call of 5ERET. 5ENTR and 5INIT leave
nothing known: the first call of a routine loads X (BE04 475-477, 531). The store of
the in-value at the entry leaves it in A (1.9).

### 1.14 Found by comparing a real program (the chat library module, 2026-10-12)

Two rules that no designed probe had and the first real program showed (`BUGS.md` nd100
D21); both are held by the probe RL07, which is on the `must` list.

A word of the frame that T holds is loaded from T, `COPY ST DA`, as a data-element of the
module is (1.10). `IF 3 + nl > room THEN room - 3 =: r ENDIF` with two parameters and a
local (RL07):

```
475    170403 SAA 3
476     60606 ADD ,B - 172
477     50607 LDT ,B - 171
500    143056 SKP DT LST SA
501    124004 JMP * 4
502    146165 COPY ST DA
503    172775 AAA - 3
504      4611 STA ,B - 167
```

X is kept over `LDF ,B`: the second array argument of a call has no second `LDX ,B -176`.
`two(v, k + 1, w)` with v and w BYTES parameters (RL07):

```
514     34606 LDF ,B - 172
515     54602 LDX ,B - 176
516     32006 STF ,X 6
517     44611 LDA ,B - 167
520    172401 AAA 1
521      6011 STA ,X 11
522     34612 LDF ,B - 166
523     32012 STF ,X 12
524    135004 JPL I * 4
525    135004 JPL I * 4
```

More of the same kind, on the probes EL1 and EM2 (`data-patterns.md` 2.10): X is
remembered as an index; `v + 1` with v in X is `COPY AD1 SX DA`; `element + v` with v in A
is `ADD ,X I`; a store into an element of a word array leaves A known.

## 2. The lists of address words

An instruction reaches 127 words forward and 128 back, so the words it needs (the address of
a data-element or of a library routine, a constant, the address of a text) stand in lists
inside the code.

### 2.1 What goes on a list, and in which order

Words stand in a list in the order in which the instructions that need them were made.

| probe, lines | what it shows |
|---|---|
| N100A 667-705 | 5INIT, a, 300, b, c, text, 5UTI4, 5ERET, text ... : the order of first use |
| N100A 670 | the address of `a`: one word for 14 instructions before and behind it |
| PL01 672, 675 | the constant 300 twice in one list: a constant has a word of its own every time |
| N100A 1115, 1120 | the constant 1000 twice |
| N100B 671-673 | `LDD *` : a constant pair is two words; every `OUTPUT` of a constant has its own |
| N100A 674, 677 ... | every text has its own word |

### 2.2 A word already written is used from behind while it is at most 127 words back

| probe, lines | what it shows |
|---|---|
| N100A 1072 | `LDA I * - 177`: `c` at 673, 127 back |
| N100D 2207 | `JPL I * - 177`: 5UTI4, 127 back |
| N100A 1075 | 5UTI4 at 675 is 128 back: not used |
| PX1 1072, 1074 | `a` and `b`, 128 and 129 back: new words |

### 2.3 A call puts its word on the list even when it uses an older one

| probe, lines | what it shows |
|---|---|
| N100A 715, 1106 | the first call after the list at 666 uses 5UTI4 at 675 (16 back) and still has a word in the next list, at the place of that call: between the text of 710 and the constant of 717 |
| N100A 1075, 1205 | the call at 1075 cannot reach 675. It uses the word at 1205, in the list AFTER the next, which stands at the place of the call at 1141 - not the one at 1106, which it could reach too |
| N100B 723, 1074, 1120, 1236; N100D 2053, 2224, 2250, 2347 | the same |
| N100D 1354, 1532, 1550 | here only one later word is in reach of 1532, and it is used |
| N100D 716, 1103-1121 | all calls between two lists reach the old word: no word in the list |
| BE06 764, 1160 | such a word that is not written still counts as the oldest: the list comes 124 after it |
| RG/N100 probes | the address of a data-element is NOT put on the list by an instruction that reaches an old word (N100A 737, 1122) |

Rule as built (`pool_first`, `pool_write`): a call puts a word on the list if none is there;
when the list is written the word is written only if a call before it cannot use an older
one and reaches this one, and every such call is moved to the newest word it reaches.
**Fits 5 probes**, mechanism not found.

### 2.4 A jump forward has a word on the list until its target is known

| probe, lines | what it shows |
|---|---|
| N100D 1123, 1317 | the jump of `IF a = 128` (its target comes 3 words later) is the oldest thing on the list: the list is written 124 words after it, though the oldest word in it is from 1135 |
| PF01 675, 1071 | the same with nothing else on the list: 124 words after the jump stands `JMP * 1`, a list with no word |
| N100B 652, 664, 726 | the list is written between the jump and its target, 44 words apart: the jump is short, no word |
| PJ120 663-674 | the same with a jump on A over the list |
| PT4, PT5 642 | the same, 126 words: `JMP * 176` |
| PT6, PT7 642, 675 | the target would be 128 words on: `JMP I` through a word at the END of the list written in between |
| N100D 1267, 1335; PZ1 505, 673 | a long jump: its word stands in the list at the place of the jump |
| N100D 2343, 2355 | a jump back over more than 128 words: `JMP I` through a word with the address |

Rule as built: the word is put on the list at the jump. A list written before the target
comes holds the word; if the target then comes within 127 words (counted with that word
still there) the jump is short and the word is taken away, else the jump goes through it.
**Fits 9 probes**; that the word is first written and then taken away is the reading that
explains 2.5, not something seen. Not measured: a target exactly 127 words on with the list
in between (`BUGS.md` nd100 D9).

### 2.5 Where a list is written

`t` = how far the instruction in front of which the list is written stands behind the
instruction that put the OLDEST thing on the list.

| probe, list at | t | in front of | |
|---|---|---|---|
| N100A 666, 1104; N100B 1117; N100D 666, 1544, 2247 | 124 | any instruction, also inside a statement | |
| PL01 667; PS116..PS121 667; PD01 1067; PX1 1070 | 124 | any instruction | |
| N100B 664; BE05 1141; PD01 665 | 122 | a call and the call of 5ERET behind it | not parted |
| N100D 2005 | 123 | the same | |
| N100D 1314 | 121 | a call: NO list | |
| PS123 666 | 123 | a skip and its jump | not parted |
| PS121 664 | 121 | a skip: NO list | |
| PJ122 665 | 122 | `JAP` (as first made: a skip and a jump) | |
| PJ121 666 | 123 | `STA` behind a `JAP` | counted with the skip that was taken away: 124 |
| PJ120 666 | 123 | the instruction behind the label of a `JAP` | the same |
| N100D 1102 | 121 | a skip, with a `JAP` 11 words before | the same: 122 |
| R8N16 713 | 122 | `SKP DA EQL` and the `BSET` behind it | a skip and an instruction that is no jump: a pair too |

Rule: in front of every instruction, if t >= 124 the list is written there with a jump round
it; in front of a skip with its jump (or with the one instruction behind it, R8N16), and of a call with its error exit, the limit is 122.
The distances are those of the code BEFORE a comparison with 0 was made one word (1.8) and
before a jump's word was taken away (2.4). **Fits every list in 43 probes**; mechanism
understood as far as: the real compiler decides while it counts addresses and shortens the
code afterwards. Built as two passes, `pool_first` and `pool_last`.

A label belongs to the instruction behind it: a list written there stands in front of the
label (PJ120 666-674: `JAP * 11` jumps over the list).

### 2.6 What is not measured (`BUGS.md` nd100 D9)

- whether a word left out of a list (2.3, 2.4) still counts when the next instruction
  measures 127 words back to an older word;
- the address of a BYTES data-element used by two `OUTPUT` statements.

### 2.7 Corners measured in round two

| probe, lines | what it shows |
|---|---|
| PT10 | a jump whose target is exactly 127 words on with a list in between is short, its word taken away: the rule of 2.4 as built |
| PE1 663-1062 | a list that held nothing but the word of a jump that turned out short is its jump alone, `JMP * 1` 124001B (at 1060; `JMP * 176` at 664, target 1062) - the list with nothing to write of PF01 |
| PE2 | one statement more: the target is 129 on, `JMP I` through the word |
| RL06 1023-1046 | `JPL I (5UTI4 ; JPL I (5ERET ; JPL I (5QUIT` at t = 121, 122, 123: no list in front of any. So a call of 5ERET with another call behind it is no pair, and a single `JPL I` has the limit 124 |
| RL06 1026 | the END of the routine at t = 124: the last list has a jump round it, `JMP * 21`, like a list in the middle |
| PR1..PR5, N100E 1007 | a list in the middle of a routine, behind `IF .. RETURN ENDIF`, an IF without RETURN, two of them: t = 124 counted before the shortenings, as in a main program - no rule of its own |

Built in `pool_group`, `pool_first` (P7) and `pool_last` (`emit100_regs.inc`).

## 3. Where the probes stand

Byte for byte the real compiler's object and program file: HELLO, N100A..N100I, N100K, BE01
to BE04, GEN05 (and the BOOLEAN probes of `data-patterns.md`); every designed probe of this
file at object level and, loaded with `E2E100_LOAD_ALL`, at program-file level. Open: RC03
(1.10: the real compiler's result is wrong). The test is `src/planc/be-nd100/tests/e2e_nd100.c`.

## 4. What was read in the real compilers

- PLANC-100 F (`PLANC-100-F00:PROG`): taken off a COPY of the pack image with `ndtool -x`
  and disassembled with `nd100-dis` (working files outside the repository). **The code
  generator's register tables and its list routine were not found**; every rule above still
  comes from probes. What was established, all addresses octal:
  - the file is a two-bank program: header word 0 and 1 are 752 (start), word 3 is 167465
    (the last address of the code bank); the data bank follows in the file from word
    170000 on (file word = data address + 170000) [re-read 2026-10-12 on the same file: the
    data bank (header words 4 and 5: 0 and 045015) starts at BYTE 20000H of the file, that
    is file word 200000 octal counted from the start of the file, so the line above does not
    say which word count it means; see section 17.2 fact 1 of `docs/ndlink/measurements.md`. The header
    has eight words: BRF-LINKER C01 `PROGRAM-INFORMATION` prints words 2, 3 as `Program`, 4, 5 as
    `Data` and 6, 7 as `Debug` (section 17.3 of `docs/ndlink/measurements.md`)];
  - it is compiled PLANC itself: `LDX ,B -176` (054602) stands 205 times in its code bank,
    `SAD SHR 20` (154760) 139 times, `RDIV ST` (141660) 60 times;
  - the limits are not there as plain numbers: no `SAA`, `SAT`, `AAA`, `AAT` or `AAX` with
    174 or -174, no word 000174 in either bank; `SAT 176` stands at 135205, 135501, 137141,
    `SAA 176` at 145020, `AAA -172` 16 times between 162072 and 166557 (those are the
    compiler's own frame, B-172);
  - the instruction words it writes are not there as plain numbers either: 146055 (`RADD SA
    DA`) and 146655 never occur, so they are put together from parts; 124001 (`JMP * 1`)
    occurs at 3016, 3632, 12341, 17760, 35775, 43274, 106234, 132105, 133177, 141600, 144161
    - not told apart from the compiler's own jumps;
  - the names of the runtime routines are in the data bank without their digit: a table at
    data address 34037 holds the word 140134, a zero word and `ENTR`, then 140135, a zero
    word and `LEAV`; message texts are
    there too (`FOR-ENDFOR` at 26570, the banner at 30664);
  - the next step is to follow the code that takes the words 140134 / 140135 from that table to
    the routine that writes a `JPL I`, and from there to what it clears: that is where the
    tables must be. Not done.
- PLANC-500 G (`nd500/planc-500-g00.asm`): not read by this work; the lists of address
  words have no counterpart on the ND-500. What the ND-500 work read there
  (`docs/be-nd500/byte-differences.md` section 6, "A jump and a label") is the same
  mechanism as 1.7, found there in the code and here by probes: the first jump to a label
  copies what the registers hold into a record on the label, every later jump clears what
  differs, a label with no record (a loop head) clears everything, and a label right behind
  an unconditional jump takes the record whole. Two things differ and were measured on
  PLANC-100: T is not carried over a label at all (1.6, RG10 561-571), and A is one
  data-element where PLANC-500 G keeps an entry per register. One lead from that code was
  not measured here: there a label that is never jumped to clears everything, also when it
  is not a loop head.

## 5. Round nine: what reading the real chat objects in order showed

The chat server (`CHATSV`, 44201 words), the monitor program, the test program, the user
interface and the key probe are the real PLANC-100 F objects since round nine (`BUGS.md` D36,
D37, D38). Each rule is a block in the code with its evidence; this is the list, with the
probe that settles it where there is one.

### 5.1 Two counts of a distance (the lists of address words)

The real compiler counts two ways at once, and the second rule of section 2.3 above was
read with the wrong one:
- WHERE A LIST STANDS (section 2.5) is decided with the first count: comparisons with 0
  are two words, a word kept for a jump is on the list.
- WHO REACHES A WORD of a CALL is decided in the addresses as they are when the words that
  are already known to go are gone: the skip in front of a jump on A whose jump turned out
  short, and the word of a jump that turned out short (`pool_compact` in
  `emit100_regs.inc`).
Evidence: `histOpen` of the chat server (PQ2): its early `RETURN` is 126 words from the
last list as written and 128 in the first count; the real object has the word there. A
call that reaches an older word of the same routine as written needs no new word (real
object at 32037, 40162). The address of a data-element is the exception: its second word
exists when the first count says 128 (DB3), and `pool_aim` aims with the written addresses.
Whether a call needs a word is settled when the list is WRITTEN, not at the call.

### 5.2 Two jumps to one label share one word

While the word of a jump forward is on the list and not written, a second jump to the
same label uses it (real object at 42634 and 42637). It is taken away again only when every
jump that has it turned out short.

### 5.3 The register memory

- `COPY SX DA` leaves A known to hold the data-element it loaded.
- `STZ ,X I` keeps A, like `STA ,X I`.
- `COPY SA DD` changes D alone: X is kept over it.
- `JPL I (5LEAV` and `(5QUIT` leave what X holds as they leave A.
- A label behind a jump that is always taken has what X held at the jumps that lead to it
  (`rec_scan`): the finding of PLANC-500 G on the ND-100. The loads of X are kept per
  routine, so a jump written in front of a later load of X still brings what X held
  at that jump.
- The two labels of a relation as a value (`SAA 1 ; JMP ; SAA 0`) are joined like the label
  of an IF: X is known behind them (CHATTST at 15254).
- The out-value of a call that is saved in a word because FREES has to be restored waits
  in that word (no load back, no second store); behind the restore A holds FREES and the
  next `FREES + n` makes no load (CC1).

### 5.4 Constants

- A constant the source writes as a CONSTANT NAME has ONE word of a list for all its
  uses; a number a word of its own every time (CP2 against CP1).
- T and A are known to hold a named constant behind `SAT`, `SAA` or `LDT` of it: the second
  compare has no `LDT`, a later load is `COPY ST DA`, `x - k` is `RSUB ST DA` (CHATUI at
  31647, 31756, 31776, 32433). A number is not remembered this way (CP1: the second
  `a = 16896` loads T again).
- `k + w` with k a small constant and w worked out is `AAA k` (CHATSV at 43216).
- MAXINDEX and MININDEX of an array of the module are constants in a part between constants
  (`MAXINDEX(buf,1) - 3` is the one constant 252; FM1).
- An empty text as an argument has the bounds 0 and -1 (ET1).

### 5.5 32-bit AND, OR, XOR

`RAND`, `RORA`, `REXO` with `ST DD` and `SL DA` on the pair A,D with the left side in L,T and the
right side in A,D, a constant as a pair from the list; the side that stands in A,D already
goes into L,T from there (`long_bitop` in `emit100_long.inc`; LW1, LW2).

### 5.6 A call as the left operand of a relation

The right operand, a BYTES element, is described first and A is saved in a word only in front
of the `LBYT` (`emit100_pair.inc`; CE1; CHATMON at 6043).

## 6. Round eleven: the five places of `CHAT`, and the control variable of a FOR

The chat client (`CHAT`, 25 968 words) is the real PLANC-100 F object since round eleven
(`BUGS.md` D42 closed), and loaded by the real BRF-LINKER from our objects it is the real
`CHAT:PROG` (md5 5819a6d0..., 108 544 bytes). The five places of round ten were found by
reading the real object in order (`tools/oracle/nd100-diff/lst.py`), and each one was a rule
of the lists or of the register memory, not a rule of CHAT.

### 6.1 A jump to a label whose word is already written uses that word (P4b)

The nine `INCASE` groups of `showStatus` end with a jump to the end of the routine. The
first five stand in front of a list that holds the word of that label, the other nine behind
it. Ours made a new word at the next list for the nine; the real object has ONE word for all
fourteen: the nine jump BACK to the word of the earlier list (real object at 5427, 5445, 5463:
`JMP I -142`, `-160`, `-176` octal, all to 5265), the last one 126 words back. So a jump to a
label that has not come yet uses a word written earlier while it is in reach (127 words in the
first count, `pool_first`, P4b in `emit100_regs.inc`). Not measured at exactly 127 and 128.

### 6.2 The call of the handler is a call of the list, not a jump back (K_BACK)

Under `ON ROUTINEERROR` the word behind a call is `JPL handler`; when the handler is more than
128 words back it goes through a word with the address of the handler. These words follow the
rule of the words of a CALL (section 2.3): a call that reaches an older word of the same label
uses it, and a word on a list is written only if an instruction in front of it needs it; the
instruction is then moved to the newest word it can reach. Real object at 62241 to 62432 (the
main program of CHAT): the three calls in front of the first list have their word in the SECOND
list (124 words ahead), all the calls behind the first list have their word in the first
(backwards, 76 words), and nothing is "the nearest". `pool_write` (kind K_BACK) and `pool_aim`.

### 6.3 A relation with the right side in A, and the element on the left

"`wantForRow(i) =: want` ... `IF rowShown(i) >< want`" is `STA ,B want ; COPY SA DT ; LDX ,B i
; LDA ,X I rowShown ; SKP DA UEQ ST` (real object at 44001): the right side goes from A to T
BEFORE the element is loaded, as it does for two plain places (section 1.4). T still holds
`want` behind the element's load, so the next use of `want` is `COPY ST DA` (44006): `LDA ,X I`
keeps T like `LDA`.

### 6.4 X holds an index behind a label that only the jump from the load reaches

"`LDA ,B a ; RADD SX DA`" at the ELSE label of an IF whose THEN part is a loop with another
index (real object at 44025): the last load of X is in the loop, but the label is reached by one
jump only, and at that jump X held `p`. The scan of `rec_scan` is run from the last load of X
WITH THE INDEX ASKED FOR, not from the last load of X (`idx_x_holds`).

### 6.5 An index that waits in X is saved before the way into X of the next index is chosen

"`IF a(i - 1) >< b(i - 1)`" with two BYTES: `COPY SA DX ; AAX -1 ; STX ,B t ; LDX ,B i ; AAX -1 ;
STX ,B u` (real object at 44237): the save of the first index (STX) comes first and it forgets
A, so the second index is loaded with `LDX ,B i`, not `COPY SA DX` (`index_to_x`).

### 6.6 The control variable of a FOR is never forgotten over a store through X (D39)

Probes DQ1 to DQ14 (real objects and program files in `tests/nd100-golden`): a store of a
variable into an element of an array of the routine is `LDA ,B v ; SAX 0 ; STA ,X I ,B q`.
A reload of `v` behind it is written for an ordinary variable (DQ1: a parameter, DQ2: a local
set before) and NOT for a variable that is the control variable of a FOR - the loop being the
one around the statement (DQ6), an outer one (DQ7), one that has ended already (DQ8), one that
comes LATER in the routine (DQ10), or one of another routine, in front of or behind it (DQ11,
DQ12). The step of a loop whose last statement is such a store is `COPY SA DX ; COPY AD1 SX DA`
(DQ3, LVT). A module array behaves as before (DQ9). Behind the end of a FOR the control
variable is loaded again, A is not known to hold it (DQ13, DQ14). Why the real compiler does
this is not known; that the loop may stand behind the use or in another routine says the
variable carries the property for the whole module. `ctl_var` in `emit100_regs.inc`.

### 6.7 `element + value` with a call in the value

"`p(1) + (p(2) * q(3) + inc1(p(3))) + s`" (LVU): the value, with its call, is worked out first
and `p(1)` is added last with `SAX 1 ; ADD I ,X p` - the rule of the head comment of
`emit100_pair.inc` for + and * with the element on the left, now also with a call inside the
value on the right (`pair_wanted`).
Ours kept `p(1)` waiting in a word of its own: one word more in the frame, the next word taken
for the product.

### 6.8 OUTPUT of a part of a BYTES (D40)

`OUTPUT(1,'A1',lineb(k:k))` (LA1, the chat client's `putNum`) hands the part over as the part of
an array as an argument (`emit100_part.inc`): highest index into D, lowest into A, the word for
index 0 into T, `STF ,B t ; LDF ,B t ; STF ,X 12`, then the call of 5UTBY.

## 7. Round twelve: the edges of the rules of section 6 (`BUGS.md` D43)

Every row is a probe of `tests/oracle100` made by `tools/oracle/probes100/genp13.py`, run on
PLANC-100 F and compared with ours as a loaded image (`tools/oracle/nd100-diff/cmp.sh`). A
family is one program with one number scanned, so the edge is seen as the place where the real
object changes.

### 7.1 A jump forward to a word written earlier: 127 words in the first count, and the jump still has a word (EA, EB)

A CASE with group 0 (`0 =: b`), group 1 (T words of filler) and an ELSE group of 150 words:
the end jump of group 0 has its word in the list in front of group 1's filler, the end jump of
group 1 is the one that reaches back. EA00 to EA19 are T = 222 to 241.

| probe, line | what it shows |
|---|---|
| EA08 1074 | `JMP I * - 176`: 126 words back from the written word: used |
| EA09 1075 | `JMP I * - 177`: 127 back: used |
| EA10 1076 | `JMP I * 175`: 128 back: a new word, in the next list |
| EB06 1073, EB07 1074 | the same with two `IF c = 0 THEN 0 =: d ENDIF` (a comparison with 0 is two words in the first count and one in the written) in the filler: the edge moves from T = 232 to T = 223; `JMP I * - 177` at EB06, `JMP I * 175` (a new word) at EB07. Ours gives the real object at all 28 values (EB00 to EB27), with the reach counted as in 2.2 |
| EA09 1271 | the last list stands 124 words behind the jump that used the older word (ours had it at 127): that jump still puts a word of its own on the list. The word is not written (the list has two words, `JMP * 3`), but it is the oldest thing on the list, as the word of a call that uses an older one (2.3) |

Built: `emit100_regs.inc` P4b, the entry flag `ghost`. Not measured: a third jump to the same
label whose older word is out of reach while the second one's word is still on the list (ours
writes that word); the jumps are then 128 words apart on one list.

### 7.2 `element OP value` with a call in the value, every operator (ED)

`p(1) - (p(2) * q(3) + inc1(p(3))) + s` (ED1), `p(3) / inc1(p(1))` (ED2), `MOD` (ED3), `IF p(1) <
inc1(p(3))` (ED4), `=` (ED5), a BYTES element on the left with `*` (ED6), `+` (ED7), `-` (ED8),
`/` (ED9) and `<` (EDA): the value is worked out first, with the call, and waits in a word
(`STA ,B t`); then `SAX k ; LDA ,X I p` (or `LDT base ; LBYT`) and `LDT ,B t` and the operator
(ED2: `JPL ; JPL ; STA ,B - 166 ; SAX 3 ; LDA ,X I p ; LDT ,B - 166 ; RDIV ST`). It is the rule
of 6.7 for + and *, now for all operators (`pair_wanted`).

### 7.3 A relation with the right side in A and an element on the left (EF)

`wnt(k) =: w ; IF x >< w` with the element x:

| probe | left side | code behind `STA ,B w` |
|---|---|---|
| EF1 to EF3 | BYTES of the module, `bs(i)` with `><`, `<`, `=` | `COPY SA DT ; LDX ,B i ; LDT * ; LBYT ; LDT ,B w ; SKP DA UEQ ST` |
| EF6 | BYTES parameter `s(i)` | the same with `LDT ,B base` |
| EF4 | word array `p(i + 1)` | `LDX ,B i ; AAX 1 ; COPY SA DT ; LDA ,X I p ; SKP` |
| EF7 | BYTES `bs(i + 1)` | `LDX ,B i ; AAX 1 ; COPY SA DT ; LDT * ; LBYT ; LDT ,B w ; SKP` |
| EF5 | BYTES of the ROUTINE `lb(i)` | no `COPY SA DT`: `LDX ,B i ; LDT ,B base ; LBYT ; LDT ,B w` |

The `COPY SA DT` is written even where the base of a BYTES element overwrites T at once. With an
index "data-element plus or minus a constant" the index goes into X first, with a plain index
the copy comes first (6.3). `rel_left_elem` in `emit100_data.inc`.

### 7.4 The control variable of a FOR: what is not remembered (EC)

The rule of 6.6 (`ctl_var`) holds only for `STA ,X I ,B`. Real objects, the same as ours:

| probe | what it shows |
|---|---|
| EC1 | `add(i, i)` in the loop: `LDA ,B i ; LDX ,B -176 ; STA ,X 6 ; LDA ,B i ; STA ,X 7`: the control variable is loaded again behind `STA ,X 6`, as any variable |
| EC2 | `i =: r ; 0 =: q(1) ; i + s`: `STZ ,X I ,B` forgets A: `LDA ,B i` again |
| EC3, EC4 | the loop ends with `i =: g` (a data-element of the module) or `i =: s` (a local), a plain store that leaves A holding the variable: the object is the one ours writes (the step as ours writes it; the rows of EC1 `LDX ,B i ; COPY AD1 SX DA ; STA ,B i ; LDT ,B limit ; SKP DX EQL ST`) |
| EC5 | `p(k) =: s ; FOR ... ENDFOR ; p(k)`: X is loaded again behind the loop (`LDX ,B k`) |
| EC6 | an IMPORTed data-element as the control variable: the same object as ours |

### 7.5 OUTPUT of a part with two bounds, and of a part of a BYTES parameter (EE)

`lineb(j:k)` (EE1), `lineb(2:5)` (EE2), `lineb(j:15)` (EE3), `lineb(3:k)` (EE4) and `s(a:b)`,
`s(a:7)` of a BYTES parameter (EE5): the real objects are the ones ours writes with the rule of
6.8 (highest index into D, lowest into A, base into T).

### 7.6 The word of a call of a handler: 127 words back (EK, EO)

A routine with `ON ROUTINEERROR` at its top, 135 words of filler, the call of `mayfail`, T words
of filler and a second call (EK00 to EK100 are T = 60, 62 ... 260; EO1 to EO4 are 237, 239, 241,
243). Behind each call stands the word that jumps to the handler (`JPL I *`).

| probes | what the second call's word is |
|---|---|
| EK00 to EK27 (T up to 114) | a word in the NEXT list, behind it (positive displacement), the same word as the first call's |
| EK28 to EK90 (T = 116 to 240) | the word written in the first list, BEHIND the call: `JPL I * - 7` (EK28) to `JPL I * - 177` (EK90, 127 words back); both words of the call and its error exit |
| EO2 (T = 239) | `JPL I * - 176` |
| EO3 (T = 241), EK91 (T = 242) to EK100 | 128 back and further: a new word in a list ahead |

So the reach is 127 words, like every word of a list (2.2), and one word serves all the calls
that reach it (6.2). Ours was the real object at all 105 values; the counts of words taken away
between the two ends were not varied here.
