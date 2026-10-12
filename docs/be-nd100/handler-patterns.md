# ON ROUTINEERROR and MONITOR_CALL on the ND-100: measured, NOT built

Measured 2026-10-13 on the real PLANC-100 F with the probes `tests/oracle100/HN1`
(handlers) and `MC1` (monitor calls), written by `tools/oracle/probes100/genp10.py`; the
listing lines are copied out of the linker's `LIST-BRF-CODE` by
`tools/oracle/gendoc100.py` from `tools/oracle/doc-templates/handler-patterns.tpl`.
Nothing of this is built: the ND-100 back end refuses a handler (`a handler, a routine
inside a routine or a FOR over a list of values`) and a `MONITOR_CALL` (`a statement that
is not a store or a call`). Both stop the chat client and the chat server (`BUGS.md`
nd100 D27, D28). The real objects are in `tests/nd100-golden` (on no list of the gate).

## 1. ON ROUTINEERROR DO ... ENDON (HN1)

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
477         6 AFR 2,463
477        24 LNF 34
477    146547 COPY AD1 SL DX
500    135033 JPL I * 33
501         0 STZ *
502       610 STZ ,B - 170
503    124012 JMP * 12
504    146147 COPY SL DX
505     14611 STX ,B - 167
506      4605 STA ,B - 173
507     45025 LDA I * 25
510    172401 AAA 1
511      5023 STA I * 23
512     44605 LDA ,B - 173
513      5022 STA I * 22
514    125611 JMP I ,B - 167
515     44606 LDA ,B - 172
516     54602 LDX ,B - 176
517      6006 STA ,X 6
520    135016 JPL I * 16
521    134363 JPL * - 15
522      4610 STA ,B - 170
523     44606 LDA ,B - 172
524    172404 AAA 4
525     54602 LDX ,B - 176
526      6006 STA ,X 6
527    135007 JPL I * 7
530    134354 JPL * - 24
531      4610 STA ,B - 170
532    135005 JPL I * 5
```

What the lines say:

- **The handler is code in line, with a jump round it** (`JMP * 12` at 503).
- **It is entered with JPL**: the word behind a call, which is `JPL I (5ERET` without a
  handler (`routine-patterns.md` 3), is `JPL` straight to the handler (521, 530: `JPL * -
  15`, `JPL * - 24`). A callee that leaves by its error exit runs that word.
- **The handler starts by saving its return address**: `COPY SL DX ; STX ,B - 167` - the
  L register, which the `JPL` set, into a word of the stack element that belongs to
  this handler. Then `STA ,B - 173`: the error value the callee left in A goes into
  ERRCODE, word 5 of the stack element (`routine-patterns.md` 1).
- **`ERRCODE` in the handler** is that word: `LDA ,B - 173` (512).
- **ENDON is `JMP I ,B - 167`**: back to the word behind the call that failed. The
  statement goes on there with whatever A holds: `mayfail(7) =: loc` stores the error
  value 7 (the handler's last load), so `guard(3)` gives 7 in the probe. The out-value
  is not repaired, which is what the manual says of a handler.
- **The words of the stack element**: `p` at -172, the value word -171, `loc` -170, the
  handler's word -167; the count word behind the call of `5ENTR` is 4.

Two handlers in one routine (`two`): each has a word of its own (-172, -171; the count
word is 2), and a call takes the handler that stands textually in front of it:

```
540         6 AFR 4,501
540        24 LNF 40
540    146547 COPY AD1 SL DX
541    135037 JPL I * 37
542         0 STZ *
543    124010 JMP * 10
544    146147 COPY SL DX
545     14606 STX ,B - 172
546      4605 STA ,B - 173
547     45032 LDA I * 32
550    172412 AAA 12
551      5030 STA I * 30
552    125606 JMP I ,B - 172
553    170411 SAA 11
554     54602 LDX ,B - 176
555      6006 STA ,X 6
556    135024 JPL I * 24
557    134365 JPL * - 13
560      5023 STA I * 23
561    124010 JMP * 10
562    146147 COPY SL DX
563     14607 STX ,B - 171
564      4605 STA ,B - 173
565     45014 LDA I * 14
566    172544 AAA 144
567      5012 STA I * 12
570    125607 JMP I ,B - 171
571    170411 SAA 11
572     54602 LDX ,B - 176
573      6006 STA ,X 6
574    135006 JPL I * 6
575    134365 JPL * - 13
576      5005 STA I * 5
577    135005 JPL I * 5
```

Not measured: a handler inside a handler (the chat sources have it), a handler more
than 128 words in front of the call (a routine that calls itself from that far goes
through an address word: `routine-patterns.md` 3), an `OUTPUT` while a handler is in
force, what the real compiler remembers in A, T and X across a handler.

How it maps to the intermediate form (`src/ir/ir.h`): `IRS_SUB_ENTRY` is the label and
`COPY SL DX ; STX ,B slot` (and `STA ,B - 173` for a handler), `IRS_SUB_RETURN` is `JMP I
,B slot`, and a call with `handler` set has `JPL` to that label where it has `JPL I
(5ERET` today.

## 2. MONITOR_CALL (MC1)

Every operand is handed over as an ADDRESS, the call number first, to the routine
`5MON_P` of the Monitor Call Package (`MON-CALL-1B-A00:BRF`; the program is loaded with
it in front of the runtime). A constant or a value that is worked out goes into a word
of the stack element first, and `COPY SB DA ; AAA d` makes the address of that word; a
data-element hands its address word over as it is (`LDA *`).

`65 =: ch ; MONITOR_CALL(2B, 1, ch)`:

```
503    170501 SAA 101
504      5076 STA I * 76
505    170402 SAA 2
506      4606 STA ,B - 172
507    146135 COPY SB DA
510    172606 AAA - 172
511     54602 LDX ,B - 176
512      6006 STA ,X 6
513    170401 SAA 1
514      4607 STA ,B - 171
515    146135 COPY SB DA
516    172607 AAA - 171
517      6007 STA ,X 7
520     44062 LDA * 62
521      6010 STA ,X 10
522    135061 JPL I * 61
523    135061 JPL I * 61
```

`MONITOR_CALL('OutByte', 1, ch + 1)` - the name gives the same number 2; the value `ch +
1` is worked out into a third word:

```
524    170402 SAA 2
525      4606 STA ,B - 172
526    146135 COPY SB DA
527    172606 AAA - 172
530     54602 LDX ,B - 176
531      6006 STA ,X 6
532    170401 SAA 1
533      4607 STA ,B - 171
534    146135 COPY SB DA
535    172607 AAA - 171
536      6007 STA ,X 7
537     45043 LDA I * 43
540    172401 AAA 1
541      4610 STA ,B - 170
542    146135 COPY SB DA
543    172610 AAA - 170
544      6010 STA ,X 10
545    135036 JPL I * 36
546    135036 JPL I * 36
```

`MONITOR_CALL(11B, a, b)` with two data-elements:

```
550    170411 SAA 11
551      4606 STA ,B - 172
552    146135 COPY SB DA
553    172606 AAA - 172
554     54602 LDX ,B - 176
555      6006 STA ,X 6
556     44027 LDA * 27
557      6007 STA ,X 7
560     44026 LDA * 26
561      6010 STA ,X 10
562    135021 JPL I * 21
563    135021 JPL I * 21
```

Behind the call stands `JPL I (5ERET` like behind every call. The program prints `AB`
and then 65. Not measured: an array or BYTES as an operand (the chat server has
`MONITOR_CALL(221B, nameBuf, startAddr, noOfPages)`), a 32-bit operand, a monitor call
while a handler is in force.
