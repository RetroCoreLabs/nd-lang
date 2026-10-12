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
@@ HN1 477 532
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
@@ HN1 540 577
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
@@ MC1 503 523
```

`MONITOR_CALL('OutByte', 1, ch + 1)` - the name gives the same number 2; the value `ch +
1` is worked out into a third word:

```
@@ MC1 524 546
```

`MONITOR_CALL(11B, a, b)` with two data-elements:

```
@@ MC1 550 563
```

Behind the call stands `JPL I (5ERET` like behind every call. The program prints `AB`
and then 65. Not measured: an array or BYTES as an operand (the chat server has
`MONITOR_CALL(221B, nameBuf, startAddr, noOfPages)`), a 32-bit operand, a monitor call
while a handler is in force.
