# 11. When things go wrong

## What you will learn

- `ERRETURN`, the second way out of a routine: "I failed";
- `ERRCODE`, the number that says why;
- `ON ROUTINEERROR DO` ... `ENDON`, the handler that catches a failure;
- the ways out of a handler;
- what happens when nobody catches a failure;
- `ASSERT`;
- why `ON OVERFLOW` never runs in a normal program.

## The idea

Every PLANC routine has **two exits**. `RETURN` is the normal one. `ERRETURN` is the error
exit, and it takes a whole number with it - the error code (RM 7.5):

```text
IF people = 0 THEN 77 ERRETURN ENDIF
```

The caller can prepare for this with a **handler**, a block of statements that runs when a
called routine leaves through its error exit (RM 6.8):

```text
ON ROUTINEERROR DO
  statements
ENDON
```

Inside the handler, `ERRCODE` is the number the failing routine gave.

This is not the "exception" of newer languages. Nothing is thrown, and no stack is unwound.
A handler works like a small routine that is called at the place of the failure. When it
reaches `ENDON`, the program **goes on after the call that failed**.

<!-- file: ch11/T1101.PLNC -->
```text
MODULE errors
INTEGER ARRAY : stack(0:300)
INTEGER : q

ROUTINE VOID,INTEGER (INTEGER, INTEGER) : share(cakes, people)
  IF people = 0 THEN 77 ERRETURN ENDIF
  cakes / people RETURN
ENDROUTINE

PROGRAM : main
  INISTACK stack
  ON ROUTINEERROR DO
    OUTPUT(1,'A','  (a routine failed, error code') ; OUTPUT(1,'I3',ERRCODE)
    OUTPUT(1,'A',')')
  ENDON
  OUTPUT(1,'A','12 cakes, 4 people:')
  share(12, 4) =: q
  OUTPUT(1,'I3',q)
  OUTPUT(1,'A','$12 cakes, 0 people:')
  share(12, 0) =: q
  OUTPUT(1,'A','$the program goes on after the call$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch11/T1101.out -->
```text
12 cakes, 4 people:  3
12 cakes, 0 people:  (a routine failed, error code 77)
the program goes on after the call
```

Read the output with the program beside it:

- The handler is written first, but it does not run at that point. `ON` ... `ENDON` only
  *sets it up*.
- `share(12, 4)` returns normally. The handler stays silent.
- `share(12, 0)` leaves through `77 ERRETURN`. The handler runs and prints the code.
- After `ENDON` the program carries on with the statement after the failed call.

One thing the program is careful *not* to do: use `q` after the failed call. The manual says
the out-value of a call that failed is "unpredictable" when the handler ends at `ENDON`
(RM 7.5). The routine never produced one.

## What to notice

### A handler works for the lines below it

A handler is in force from its `ENDON` to the end of the routine, or until another handler
for the same condition comes. When a routine has several, the one **nearest above** the
failing call is used (RM 6.8):

<!-- file: ch11/T1102.PLNC -->
```text
MODULE nearest
INTEGER ARRAY : stack(0:300)

ROUTINE VOID,VOID (INTEGER) : fail(code)
  code ERRETURN
ENDROUTINE

PROGRAM : main
  INISTACK stack
  ON ROUTINEERROR DO
    OUTPUT(1,'A','first handler, code') ; OUTPUT(1,'I3',ERRCODE) ; OUTPUT(1,'A','$')
  ENDON
  fail(1)
  ON ROUTINEERROR DO
    OUTPUT(1,'A','second handler, code') ; OUTPUT(1,'I3',ERRCODE) ; OUTPUT(1,'A','$')
  ENDON
  fail(2)
  fail(3)
ENDROUTINE
ENDMODULE
```

<!-- file: ch11/T1102.out -->
```text
first handler, code  1
second handler, code  2
second handler, code  3
```

And a handler written *below* the call is too late:

<!-- file: ch11/T1109.PLNC -->
```text
MODULE toolate
INTEGER ARRAY : stack(0:300)

ROUTINE VOID,VOID (INTEGER) : fail(code)
  code ERRETURN
ENDROUTINE

PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','before the call$')
  fail(4)
  OUTPUT(1,'A','after the call$')
  ON ROUTINEERROR DO
    OUTPUT(1,'A','handler, code') ; OUTPUT(1,'I3',ERRCODE) ; OUTPUT(1,'A','$')
  ENDON
  OUTPUT(1,'A','end$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch11/T1109.out -->
```text
before the call
after the call
end
```

`fail(4)` failed with no handler above it. Nothing was printed about it and the program went
on. The next section is about that.

### Three ways out of a handler

A handler can end at `ENDON`, jump away with `GO`, or leave the whole routine with `RETURN`
or `ERRETURN` (RM 7.5):

<!-- file: ch11/T1103.PLNC -->
```text
MODULE wayout
INTEGER ARRAY : stack(0:300)

ROUTINE VOID,VOID (INTEGER) : fail(code)
  IF code = 0 THEN RETURN ENDIF
  code ERRETURN
ENDROUTINE

ROUTINE VOID,VOID (INTEGER) : careful(code)
  LABEL : giveup
  ON ROUTINEERROR DO
    OUTPUT(1,'A',' careful: error') ; OUTPUT(1,'I3',ERRCODE)
    GO giveup
  ENDON
  fail(code)
  OUTPUT(1,'A',' careful: all went well$')
  RETURN
  giveup : OUTPUT(1,'A',', gave up$')
ENDROUTINE

ROUTINE VOID,VOID (INTEGER) : passon(code)
  ON ROUTINEERROR DO
    OUTPUT(1,'A',' passon: error') ; OUTPUT(1,'I3',ERRCODE)
    OUTPUT(1,'A',', sent up as') ; OUTPUT(1,'I4',ERRCODE + 100) ; OUTPUT(1,'A','$')
    ERRCODE + 100 ERRETURN
  ENDON
  fail(code)
  OUTPUT(1,'A',' passon: all went well$')
ENDROUTINE

ROUTINE VOID,VOID (INTEGER) : blind(code)
  fail(code)
  OUTPUT(1,'A',' blind: all went well$')
ENDROUTINE

PROGRAM : main
  INISTACK stack
  ON ROUTINEERROR DO
    OUTPUT(1,'A',' main: error') ; OUTPUT(1,'I4',ERRCODE) ; OUTPUT(1,'A','$')
  ENDON
  careful(0)
  careful(5)
  passon(6)
  blind(0)
  blind(7)
ENDROUTINE
ENDMODULE
```

<!-- file: ch11/T1103.out -->
```text
 careful: all went well
 careful: error  5, gave up
 passon: error  6, sent up as 106
 main: error 106
 blind: all went well
 main: error   7
```

- `careful` jumps to a label. The statements between the failed call and the label are
  skipped. This is the usual shape: try, and on failure go to the clean-up.
- `passon` adds 100 to the code and fails in turn, with `ERRETURN` inside the handler. Its
  caller, the main program, gets code 106.
- `blind` has no handler at all. When `fail(7)` fails inside it, `blind` is left at once -
  its "all went well" line is not printed - and the failure goes up to the main program with
  the code unchanged, 7.

So a failure climbs up the chain of callers until it meets a handler (RM 7.5).

### When nobody catches it

<!-- file: ch11/T1104.PLNC -->
```text
MODULE nobody
INTEGER ARRAY : stack(0:300)

ROUTINE VOID,VOID (INTEGER) : fail(code)
  code ERRETURN
ENDROUTINE

ROUTINE VOID,VOID : middle
  OUTPUT(1,'A','middle: before the call$')
  fail(9)
  OUTPUT(1,'A','middle: after the call$')
ENDROUTINE

PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','main: before the call$')
  middle
  OUTPUT(1,'A','main: after the call$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch11/T1104.out -->
```text
main: before the call
middle: before the call
main: after the call
```

`fail` failed. `middle` had no handler, so it was left at once: "middle: after the call" is
missing. The main program had no handler either - and it **just went on**. "main: after the
call" is printed, and the program ended as if nothing had happened.

The manual promises something else: at the outer level "the program execution will terminate
... and a runtime error message will be issued" (RM 7.5). That did not happen in these runs,
which were made with the real compiler, linker and library under an emulator that stands in
for the operating system. What a real SINTRAN does at this point was not measured
(`docs/host/measurements.md`, sections 3 and 7).

The safe rule: **put an `ON ROUTINEERROR` handler at the top of the main program**, so that a
failure nobody expected at least says so.

### Errors from the library

The routines of the language fail in the same way. `OUTPUT` and `INPUT` use the error exit
when the operating system reports a problem, and `ERRCODE` is then the system's error number
(RM 9). So the handler at the top of the main program catches those too.

## ASSERT

`ASSERT condition` says "this must be true here" (RM 6.7). When it is false, the handler for
`ASSERTFALSE` runs:

<!-- file: ch11/T1105.PLNC -->
```text
MODULE asserts
INTEGER ARRAY : stack(0:300)
INTEGER : age

PROGRAM : main
  INISTACK stack
  ON ASSERTFALSE DO
    OUTPUT(1,'A','  an ASSERT was false, age is') ; OUTPUT(1,'I5',age)
    OUTPUT(1,'A','$')
  ENDON
  30 =: age
  ASSERT age >= 0 AND age < 150
  OUTPUT(1,'A','30 passed$')
  -4 =: age
  ASSERT age >= 0 AND age < 150
  OUTPUT(1,'A','the program goes on after the ASSERT$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch11/T1105.out -->
```text
30 passed
  an ASSERT was false, age is   -4
the program goes on after the ASSERT
```

As with `ROUTINEERROR`, the program goes on after `ENDON`.

Without a handler a false `ASSERT` ends the program, with a message from the library:

<!-- file: ch11/T1106.PLNC -->
```text
MODULE fatal
INTEGER ARRAY : stack(0:300)
INTEGER : age

PROGRAM : main
  INISTACK stack
  -4 =: age
  OUTPUT(1,'A','before the ASSERT$')
  ASSERT age >= 0
  OUTPUT(1,'A','after the ASSERT$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch11/T1106.out -->
```text
before the ASSERT
ASSERT VIOLATION AT 01000000103[ENTF] Using fixed data area at B=0x08000530, args=0, ret=0x08000043
```

The program's own part of that line is `ASSERT VIOLATION AT ` and eleven octal digits, an
address in the program (`docs/host/measurements.md`, section 5). The text from `[ENTF]` on is the emulator
talking, not the program. "after the ASSERT" was never printed.

## Why ON OVERFLOW never runs

The language has more conditions than these two (RM 6.8):

| Condition | Meaning | The manual says |
|---|---|---|
| `ROUTINEERROR` | a called routine left through `ERRETURN` | (no remark) |
| `ASSERTFALSE` | an `ASSERT` was false | (no remark) |
| `OVERFLOW` | a number got too big | "hardware checks only" |
| `RANGEERROR` | an index or a range was broken | "not implemented" |
| `POINTERERROR` | a pointer was used that points at nothing | "not implemented" |
| `STACKERROR` | the stack ran out | "not implemented" |

So three of the six do nothing at all. `OVERFLOW` looks as if it should work:

<!-- file: ch11/T1107.PLNC -->
```text
MODULE wraps
INTEGER ARRAY : stack(0:300)
INTEGER : big, zero, n

PROGRAM : main
  INISTACK stack
  ON OVERFLOW DO
    OUTPUT(1,'A','  OVERFLOW handler$')
  ENDON
  2147483647 =: big
  0 =: zero
  big + 1 =: n
  OUTPUT(1,'A','largest + 1 =') ; OUTPUT(1,'I12',n)
  big / zero =: n
  OUTPUT(1,'A','$largest / 0 =') ; OUTPUT(1,'I12',n)
  OUTPUT(1,'A','$the handler never ran$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch11/T1107.out -->
```text
largest + 1 =-2147483648
largest / 0 =  2147483647
the handler never ran
```

The sum overflowed, the division was by zero, and the handler stayed silent. The compiler
did compile the handler - but nothing in the program ever leads to it.

The reason is in the machine and the linker, not in the language. The ND-500 can raise a
"trap" on overflow and on division by zero, but only if the program has switched that trap
on. A PLANC program linked in the normal way has every such trap switched off, and the PLANC
library has no code to receive one. The full evidence - the linked program's header, the
library's contents, the pages of the machine's manual - is in
`docs/measurements/nd500-traps-2026-10-11.md`.

So in a normal PLANC-500 program, overflow and division by zero pass in silence (chapter 3),
and it is your job to test before you divide.

## Try it yourself

1. Add up the digits in the text `'4a71?9'`. Write a routine that turns one character into
   its digit value and fails, with the character as the error code, when it is no digit. The
   caller counts the failures and carries on with the next character.

<!-- file: ch11/T1108.PLNC -->
```text
MODULE digits
% Exercise: add up the digits in a text. A character that is no digit makes
% the routine fail; the caller counts the failures and carries on.
INTEGER ARRAY : stack(0:300)
BYTES : t := '4a71?9'
INTEGER : i, sum, bad, d

ROUTINE VOID,INTEGER (INTEGER) : digit(ch)
  IF ch < #0 OR ch > #9 THEN ch ERRETURN ENDIF
  ch - #0 RETURN
ENDROUTINE

PROGRAM : main
  LABEL : next
  INISTACK stack
  ON ROUTINEERROR DO
    ++ bad
    OUTPUT(1,'A','no digit: character number') ; OUTPUT(1,'I4',ERRCODE)
    OUTPUT(1,'A','$')
    GO next
  ENDON
  0 =: sum ; 0 =: bad
  FOR i IN t DO
    digit(t(i)) =: d
    sum + d =: sum
    next : ;
  ENDFOR
  OUTPUT(1,'A','sum') ; OUTPUT(1,'I4',sum)
  OUTPUT(1,'A',', not digits') ; OUTPUT(1,'I2',bad) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch11/T1108.out -->
```text
no digit: character number  97
no digit: character number  63
sum  21, not digits 2
```

   The handler leaves with `GO next`, so that the sum is not touched for a bad character.
   `next : ;` is a label on an empty statement.

2. Take the program `T1104` and give the main program a handler. Which lines are printed
   now?

<!-- file: ch11/T1110.PLNC -->
```text
MODULE somebody
INTEGER ARRAY : stack(0:300)

ROUTINE VOID,VOID (INTEGER) : fail(code)
  code ERRETURN
ENDROUTINE

ROUTINE VOID,VOID : middle
  OUTPUT(1,'A','middle: before the call$')
  fail(9)
  OUTPUT(1,'A','middle: after the call$')
ENDROUTINE

PROGRAM : main
  INISTACK stack
  ON ROUTINEERROR DO
    OUTPUT(1,'A','main: a routine failed, code') ; OUTPUT(1,'I3',ERRCODE)
    OUTPUT(1,'A','$')
  ENDON
  OUTPUT(1,'A','main: before the call$')
  middle
  OUTPUT(1,'A','main: after the call$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch11/T1110.out -->
```text
main: before the call
middle: before the call
main: a routine failed, code  9
main: after the call
```
