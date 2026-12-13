### 2.10 X as an index is remembered - built (was open as D14)

After `LDX I i` (or `COPY SA DX` with i in A) the real compiler knows that X holds the
data-element i and writes no second load. `ia(j) =: iz(i) ; iz(i) + 1 =: iz(i)` has one
`LDX I i` for three uses, over the store through X; `#B =: s(i) ; s(i + 1) =: x` goes on
with `AAX 1` (DA9, on the `must` list since this was built). More of it, each line
measured on the probes EL1 and EM2 (`tests/oracle100`, both on the `must` list):

The end of a FOR whose last statement used the control variable as an index has no `LDX
I i`: `FOR i IN 0:4 DO i * 3 =: ia(i) ENDFOR` (EL1):

```
@@ EL1 544 555
```

Kept over a whole division and over SBYT: `tl / 256 =: buf(at) ; tl MOD 256 =: buf(at +
1)` (EM2) - the second statement has `AAX 1` and no load:

```
@@ EM2 523 541
```

After `AAX` the index is no longer known: `0 =: buf(at + 1) ; #C =: buf(at + 2)` loads X
again for the second (EM2):

```
@@ EM2 606 616
```

Given up at a store into the data-element, and at a call; kept over an IF. `3 =: n ;
ia(n) =: k ; ib(n) + k =: k ; n + 1 =: n ; ia(n) =: k ; nop(1) ; ib(n) =: k ; IF k > 0
THEN 1 =: ia(n) ENDIF ; ib(n) =: k` (EL1):

```
@@ EL1 567 620
```

Two more things stand in those lines. `ib(n) + k =: k` with k in A is `ADD ,X I` (574):
the element is added to A, k is not loaded again. And `n + 1 =: n` with n in X and not in
A is `COPY AD1 SX DA` (576): A := X + 1, the instruction the end of a FOR has.

The rule and its limits are at the top of `src/planc/be-nd100/emit100_idx.inc`: the memory is
answered by reading every line written since the load (the way `emit100_rec.inc` asks
for a record's address), so anything this back end does not know makes X unknown. A
store into an ARRAY ELEMENT does not give it up, as measured; with an index outside the
bounds such a store could hit the index itself - the manual does not define that
program, and nothing checks an index (2.5).

A store into an element of a word array of the module also leaves A known: `k =: ia(at +
1) ; k + 1 =: ia(at + 2)` has `AAA 1` straight behind the store (EM2; `regs_ref` in
`emit100_regs.inc`):

```
@@ EM2 636 644
```

### 2.11 MOD - built

`a MOD b` is the division and then `COPY SD DA`: RDIV ST leaves the remainder in D. `tl
MOD 7 =: k`, `k MOD at =: k`, and a divisor that is worked out, `tl MOD (at + 3) =: k`
(EM1; the program prints -1 for `-7 MOD 3`):

```
@@ EM1 523 530
@@ EM1 545 552
@@ EM1 635 645
```

MOD of two values that are never negative was not measured and is refused.

### 2.12 A store into an element: which comes first, the index or the value - built

A constant or a plain data-element stored into an element whose index is "data-element
+ or - a constant" is written index first; with a plain data-element or a constant as
the index, and with a value that is worked out, the value comes first (EM2):

```
@@ EM2 602 605
@@ EM2 612 623
@@ EM2 633 635
@@ EM2 645 653
```

(602: `65 =: buf(at)`; 612: `#C =: buf(at + 2)`; 617: `k =: buf(at + 3)`; 633: `7 =:
ia(at)`; 645: `300 =: ia(at + 3)`; 651: `tl =: ia(at)`.) Read as one rule: an index that
needs AAX is worked out when the statement is reached, a plain index is loaded where it
is used, and a constant or a data-element as the value is loaded last.

### 2.13 An element stored into an element with such an index - built (store-patterns.md)

When the value is itself an element (it needs X) and the target's index needs AAX, the
index is worked out first and SAVED with `STX` in a word of the stack element; then the
value; then `LDX` of the saved word. `FOR i IN 0:3 DO sb(i) =: sa(i + 2) ENDFOR` and, with
an index that needs A, `sb(i) =: sa(2 + i)` (EL2):

```
@@ EL2 537 547
@@ EL2 557 567
```

Word arrays the same, `ia(n) =: ib(n + 1)`; and with an index that needs AAX on BOTH
sides the two indexes are worked out and saved in the order written, value first: `ia(k
- 1) =: ib(n + 2)` with k in A (EL2):

```
@@ EL2 603 611
@@ EL2 614 625
```

Built 2026-10-13 (`elem_store` in `src/planc/be-nd100/emit100_data.inc`): these orders, the
ones of 2.9 and 2.12 and every other pairing of value and index follow from one rule -
each part is described first, and what stands in A or X is saved when something else
needs the register. The rule, with the probes EL3 and EL4, is `store-patterns.md`.

### 2.14 What does not match yet

Nothing of this section: DA9 matches since 2.10 was built.
