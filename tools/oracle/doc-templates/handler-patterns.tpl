# ON ROUTINEERROR, MONITOR_CALL and what the chat sources needed behind them: the ND-100 patterns

Measured on the real PLANC-100 F with the probes of `tests/oracle100` named below, written
by `tools/oracle/probes100/genp10.py`, `genp11.py` and `genp12.py`; the listing lines are
copied out of the linker's `LIST-BRF-CODE` by `tools/oracle/gendoc100.py` from
`tools/oracle/doc-templates/handler-patterns.tpl` (run `tools/oracle/run-probes100.sh` on
the probes first; MC1 and MC2 with `ORACLE_LIBS=MON-CALL-1B-A00`). Built in
`src/planc/be-nd100/emit100_on.inc` (handlers, the word behind a call, the words of the stack
element), `emit100_mon.inc` (MONITOR_CALL), `emit100_bits.inc` (AND, OR, XOR),
`emit100_fill.inc` (a value into a whole BYTES), `emit100_part.inc` (a part of an array as
an argument) and `emit_data` of `emit100.c` (data-elements between the routines). What is
measured and not built says so, with its `BUGS.md` entry.

## 1. ON ROUTINEERROR DO ... ENDON

### 1.1 One handler (HN1)

```
ROUTINE VOID, INTEGER (INTEGER) : guard(p)
  INTEGER : loc
  0 =: loc
  ON ROUTINEERROR DO
    cnt + 1 =: cnt
    ERRCODE =: h
  ENDON
  mayfail(p) =: loc
  mayfail(p + 4) =: loc
  loc RETURN
ENDROUTINE
```

```
@@ HN1 477 532
```

- **The handler is code in line, with a jump round it** (`JMP * 12` at 503).
- **It is entered with JPL**: the word behind a call, which is `JPL I (5ERET` without a
  handler (`routine-patterns.md` 3), is `JPL` straight to the handler (521, 530). A callee
  that leaves by its error exit runs that word.
- **The handler starts by saving its return address**: `COPY SL DX ; STX ,B - 167` - the L
  register, which the `JPL` set, into a word of the stack element that belongs to this
  handler. Then `STA ,B - 173`: the error value the callee left in A goes into ERRCODE,
  word 5 of the stack element.
- **`ERRCODE` in the handler** is that word: `LDA ,B - 173` (512). As the FIRST statement
  of a handler it needs no load: A still holds it (HN3 `errfirst`: `STA ,B - 173 ; STA I h`;
  HN4 `entrya`: `ERRCODE + 1` is `AAA 1`).

```
@@ HN3 507 526
```

- **ENDON is `JMP I ,B - 167`**: back to the word behind the call that failed. The statement
  goes on there with whatever A holds: `mayfail(7) =: loc` stores what the handler left in
  A, so `guard(3)` gives 7 in the probe.
- An empty handler is its three entry lines and the `JMP I` (HN3 `empty`):

```
@@ HN3 607 625
```

### 1.2 Which handler is in force where (HN2)

The text alone decides. Behind an ENDON its handler is in force to the end of the routine,
also behind the ENDIF of an IF the ON stands in; inside the body of a handler the one that
was in force in front of its ON: none in the first handler, the earlier one in a later
handler. That is PLANC-500 G's rule too (`src/planc/fe/lower.c`, `N_ON`).

`first`: a call inside the first handler is followed by `JPL I (5ERET` (514-515):

```
@@ HN2 477 526
```

`second`: the call inside the second handler is followed by `JPL` to the FIRST (563-564),
and each handler has a jump round it of its own (541 goes to 551, the second jump):

```
@@ HN2 536 575
```

`inif`: a handler declared inside an IF is in force behind the ENDIF too (645: `JPL` to
the handler at 624):

```
@@ HN2 604 647
```

### 1.3 The word behind a library call (HN3, HN7)

With a handler in force the word behind the call of 5UTI4, 5UTBY, 5UTBO, 5IMU, 5IDV, 5IMOD
and 5MON_P is `JPL` to the handler - but behind **5MOVE** it stays `JPL I (5ERET` (710-711:
the two words at 760 and 761 are 5MOVE and 5ERET). An OUTPUT inside the first handler has
`JPL I (5ERET` (HN3 `inside`, 561-562).

```
@@ HN3 645 743
```

### 1.4 What is remembered (HN4)

Nothing is known behind the jump round a handler - not A (`p =: g ; ON ... ENDON ; g + 1`
loads g again, 525), not X (`keepx`), not the data-element last set to 0 (`keepz`), not T:

```
@@ HN4 510 530
```

At the entry A is known to hold ERRCODE and nothing else; behind a call a handler is in
force for, the store of the out-value leaves A known as after any call (`behind`, 754-755:
`STA I g ; AAA 1`).

### 1.5 The words of the stack element (HN4, HN7, HN8)

PLANC-100 F has one list of words behind the parameters, the value word and the locals. A
value that waits takes the first free word of its size and gives it back; the word of a
handler, the limit of a FOR that is worked out and the value of a store into a whole
BYTES take the first free SINGLE word at their statement and keep it. `waits` (the local
at -172; two waiting values at -171, -170; the first handler at -171; the values then at
-170, -167; the second handler at -170):

```
@@ HN4 1000 1057
```

`forlim` of HN7 (i at -171; the first limit at -170 stays taken behind its loop; the
handler at -167; the next limit at -166):

```
@@ HN7 712 760
```

`hist` of HN8: an index waits in -165; the first handler takes -165; the three words of an
array part are -164 to -162; the second handler takes -161, not a word of the free three;
the count word is 10:

```
@@ HN8 511 623
```

### 1.6 A handler far in front of its call (HN5)

At most 128 words back the word is `JPL *` (667); further back it goes through a word with
the handler's address, `JPL I *` (767 and the word at 773):

```
@@ HN5 663 670
@@ HN5 765 773
```

### 1.7 Measured, not built

**A value that waits inside a handler** (`BUGS.md` nd100 D32). The body of a handler takes
the same words for waiting values as the statements round it: `share` of HN7 keeps `g + 3`
in -170 inside the handler and `g + 1` in -170 while the call that fails runs, so the
handler writes over the waiting value and the probe prints 16 where 11 - (-3) is 14. Ours
refuses such a handler.

```
@@ HN7 524 561
```

**RETURN and ERRETURN inside a handler** (the front end refuses both; HN6). They are the
ordinary calls of 5LEAV and 5ERET, and the `JMP I` of the ENDON is still written behind:

```
@@ HN6 477 517
@@ HN6 524 544
```

**ON OVERFLOW** (`BUGS.md` nd100 D31; the front end refuses it for the ND-100). The
handler has the same entry; behind an arithmetic instruction that can overflow stand `BSKP
ZRO SSQ` and `JPL` to the handler (567-570), and a call under it keeps `JPL I (5ERET`
(575-576). The probe prints 1001: the handler ran.

```
@@ HN6 552 600
```

## 2. MONITOR_CALL (MC1, MC2)

Every operand is handed over as an ADDRESS, the call number first, to the routine `5MON_P`
of the Monitor Call Package (`MON-CALL-1B-A00:BRF`; the program is loaded with it in front
of the runtime). A constant or a value that is worked out goes into a word of the stack
element first, and `COPY SB DA ; AAA d` makes the address of that word; a data-element of
the module hands its address word over as it is (`LDA *`).

`65 =: ch ; MONITOR_CALL(2B, 1, ch)`:

```
@@ MC1 503 523
```

`MONITOR_CALL('OutByte', 1, ch + 1)` - the name gives the same number 2; the value `ch + 1`
is worked out into a third word:

```
@@ MC1 524 546
```

`MONITOR_CALL(11B, a, b)` with two data-elements:

```
@@ MC1 550 563
```

Locals and a parameter are `COPY SB DA ; AAA d` - `MONITOR_CALL('ExecutionInfo', x, y, p,
a)` with x, y locals and p a parameter; the number 143B fits `SAA`:

```
@@ MC2 554 576
```

A 32-bit local is the address of its first word (`MONITOR_CALL(11B, l4, x)`):

```
@@ MC2 577 614
```

An element of a word array with a constant index is the address for index 0 and `AAA`;
a constant operand that does not fit `SAA` comes through a word of the list
(`MONITOR_CALL(11B, ia(2), 300)`):

```
@@ MC2 615 634
```

BYTES is the three words of its descriptor, like an argument of a call, and a 32-bit
data-element of the module its address word; the number 221B does not fit `SAA`; with a
handler in force the word behind the call is `JPL` to it
(`MONITOR_CALL(221B, nm, s4, n4)`):

```
@@ MC2 664 703
```

`MONITOR_CALL('TimeOut', a, b, x)` under the same handler:

```
@@ MC2 704 722
```

The words taken for the number, constants and values are given back behind the call.
Not measured, refused (`BUGS.md` nd100 D28): a number that is no constant, a 32-bit
constant or value, a BYTES element, an element with another index, a record, an imported
data-element, a part of an array, a call inside an operand.

**The file with the names.** A name in place of a number is looked up in
the file `(SYSTEM)MON-CALL-NAMES-A:DATA`, which comes with the Monitor Call Package and is
on the oracle's pack. Ours reads `MON-CALL-NAMES.DATA` from a directory given with `-I`
(its copy is `tests/corpus/include/MON-CALL-NAMES.DATA`). Without the file both compilers
say the same at the line of the first NAME, and a call with a number compiles. Measured
2026-10-13 on PLANC-100 F with MC1 on a copy of the pack from which the file was taken
(`ndtool --rm SYSTEM/MON-CALL-NAMES-A:DATA`):

```
      9/MAIN  *** ERROR   - THE MON-CALL-NAMES FILE WAS NOT FOUND
     15 LINES COMPILED.       1 DIAGNOSTICS.
```

and `planc --target 100 tests/oracle100/MC1.PLNC` without `-I` says `MC1.PLNC:9: THE
MON-CALL-NAMES FILE WAS NOT FOUND`.

## 3. AND, OR, XOR between 16-bit values (WO1, WO2)

AND and OR are the machine's AND and ORA with the operand in memory; a constant is always
a word of the list, also 127, -1 and 0. In a routine (`p AND q`, `c AND m`, `c OR q`, `c XOR
p`, `c AND 127`):

```
@@ WO1 465 501
```

`x AND 127`, `x AND m`, `x OR 7`:

```
@@ WO1 531 533
@@ WO1 567 571
@@ WO1 606 610
```

XOR has no operand in memory: the right operand goes into T and `REXO ST DA` follows
(`x XOR 7`, `x XOR m`):

```
@@ WO1 663 666
@@ WO1 750 753
```

A side that is worked out: `x AND (m + 1)` works the right side out first; two worked-out
sides keep the left one in a word (`(x + 1) OR (m - 1)`, `(x + 1) XOR (m - 1)`):

```
@@ WO1 1010 1013
@@ WO1 1030 1036
@@ WO1 1053 1062
```

With elements (`x AND ia(i)`, `ia(i) AND m`, `bs(i) AND 95`):

```
@@ WO2 576 601
@@ WO2 616 621
@@ WO2 636 642
```

Measured, not built (`BUGS.md` nd100 D33): a BYTES element as the RIGHT operand - the left
operand is loaded, lost in the `LBYT` and taken from memory after it (`x OR bs(i)`):

```
@@ WO3 507 514
```

## 4. A value stored into a whole BYTES (FI1 to FI4)

`value =: bytes` gives EVERY element the value (the probe prints HHHHH for `72 =: five`).
PLANC-100 F writes a loop in line: a counter in a word of the stack element, the value
stored with `SBYT` in every round. A value that is more than a constant or a data-element
is worked out once into a word that is never used again (`buf(i) =: one`):

```
@@ FI1 513 531
```

`x =: one` and `72 =: five` keep no word for the value:

```
@@ FI1 642 654
@@ FI1 766 1000
```

The loop takes two words while it lasts, the counter and one behind it that no instruction
names: the count word is 2 in FI2 (`72 =: one` alone) and 3 in FI3 (`buf(i) =: one` alone).
Refused (`BUGS.md` nd100 D34): BYTES that do not start at index 0, BYTES longer than 128,
a BYTES parameter or one declared in a routine, a constant that does not fit `SAA`.

## 5. A part of an array as an argument (SA1)

The descriptor - address for index 0, lowest index, highest index - is made in T, A, D,
stored into three words of the stack element with `STF`, loaded back with `LDF` and stored
into the new stack element. `len(bs(0:10))` and `len(bs(0:n - 1))`:

```
@@ SA1 621 627
@@ SA1 647 656
```

A lowest index that is a data-element is loaded after the highest (`bs(lo:n - 1)`); one
that has to be worked out comes first and waits in a word behind the three (`bs(lo + 1:15)`):

```
@@ SA1 724 734
@@ SA1 1024 1036
```

A highest index that does not fit `SAA` (`bs(2:300)`), two parts in one call (the same
three words, X loaded once), a word array (`ia(2:4)`):

```
@@ SA1 1056 1065
@@ SA1 1105 1122
@@ SA1 1142 1151
```

A part of a BYTES parameter takes the address word of the parameter's own descriptor, and
BYTES with an odd lowest index its word for index 0 (`s(0:k)`, `b1(1:n - 2)`):

```
@@ SA1 555 563
@@ SA1 1232 1240
```

## 6. Data-elements declared between the routines (DP1)

A data-element of the module lies where it is declared: straight behind the address words
of the routine in front of it, and those behind the last routine in front of the eight
zero words of the main program. `a` at 456, `r1`, then `b` and the text `t1` (470-474),
`r2`, then `c`, an array and BYTES (507-514), `r3`, then `d` (526):

```
@@ DP1 456 537
```

## 7. Three rules of the register memory found in the chat sources

- **A is still known behind a load of T, also through X** (`LDT ,X I`; RM1): `ia(t) =: h ;
  IF h > ib(t) THEN ib(t) =: h ENDIF ; h RETURN` has no load of h behind the ENDIF.
- **A word of the descriptor of an array parameter (MININDEX, MAXINDEX) is no
  data-element to the real compiler**: it is loaded again where a parameter is not (HN8,
  476-502), and `v + MAXINDEX(s,1)` loads the word first and adds v (RM2, 474-475).
- **X and A are joined at the label in the middle of a condition with AND and OR**: `IF st
  >< 0 AND (st < 11 OR st > 16) THEN show('abc', st)` behind a call that copied a WRITE
  parameter back has no `LDX ,B - 176` in the THEN part (RM2).

## 8. Open: which word of 5LEAV an early RETURN takes (PQ2)

`BUGS.md` nd100 D36. The routine `histOpen` of the chat server, alone in the probe PQ2. In
the real object the early `hdev(t) RETURN` takes a word of 5LEAV in the LAST list of the
routine, 126 words on, though one stands in the list in the middle, nearer; the last `JPL
I` takes the one in the middle. Ours lets the early call keep the word in the middle and
writes no word of 5LEAV in the last list: in our first count the last list is out of its
reach. The lines of the real listing with 5LEAV:

```
@@ PQ2 ~ 5LEAV
```

Five other shapes with a list in the middle are the real object (PQ1). What differs in
`histOpen`: the list in the middle stands between the load of a BOOLEAN and the jump on it
(`LDA ,B failed ; JMP round the list ; ... ; JAZ`). The cause is not found.
