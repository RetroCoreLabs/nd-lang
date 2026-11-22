# 18. Monitor calls

## What you will learn

- the two ways to name a call: by number and by name;
- which spellings of a name the compiler takes, and which it refuses;
- what the parameters of `MONITOR_CALL` may be: numbers, `BYTES`, text constants;
- what a call that works does, and what a call that fails does;
- what could not be run.

Chapter 16 introduced `MONITOR_CALL` (RM 7.9) with one program. This chapter measures the
rest of what can be run here. Every program was compiled and run by the real PLANC-500 G tool
chain, with the Monitor Call Package installed (see the next section).

## The set-up

A call needs two files of the SINTRAN III Monitor Call Package: the names file (for the name
form) and the library with the routine `#MON_P`. The plain set-up of this tutorial has
neither (chapter 16). The programs here were run with a copy of the SINTRAN root that has
both, and a linker job that loads the library. In the list of programs they are marked
`needs=moncalls`; `tests/tutorial/run.sh` says how that root is named. Our own compiler finds
the names file with `-I tests/tutorial/ch18` (chapter 1, "Compiling and running it yourself").

There is **no real SINTRAN** behind the calls. The emulator answers the calls itself, and it
answers only some. Where this chapter says "the call did X", it means: in this emulator.

## By number and by name

<!-- file: ch18/T1801.PLNC -->
```text
MODULE monnames
INTEGER ARRAY : stack(0:300)
INTEGER : terminal := 1
PROGRAM : main
  INISTACK stack
  MONITOR_CALL(2B, terminal, #A)             % by number
  MONITOR_CALL('OutByte', terminal, #B)      % by the long name
  MONITOR_CALL('OUTBT', terminal, #C)        % by the short name
  MONITOR_CALL('outbyte', terminal, #D)      % small letters
  MONITOR_CALL('OutByt', terminal, #E)       % the start of one name
  MONITOR_CALL('OutByte ', terminal, #F)     % a blank at the end
  MONITOR_CALL(2B, terminal, 15B)
  MONITOR_CALL(2B, terminal, 12B)
  MONITOR_CALL('Msg', 'short name of OutMessage')
  MONITOR_CALL('Leave')
  OUTPUT(1,'A','not reached$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch18/T1801.diag -->
```text
     19 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch18/T1801.out -->
```text
ABCDEF
short name of OutMessage
```

All six ways to write call 2 (`OutByte`, send one character) sent their letter: A to F.

- The number is written in octal (`2B`), as in the SINTRAN manuals.
- A name is a text. It may be the long name (`OutByte`) or the short name (`OUTBT`); the
  names file lists both for most calls.
- Capital and small letters do not matter.
- A name may be cut short as long as exactly one name starts that way (`OutByt`).
- Blanks at the end do not count.
- The line end is sent as the two characters 15B and 12B (carriage return and line feed).
- `'Msg'` is the short name of `OutMessage`, call 32B. `'Leave'` is call 0, end of the program:
  the `OUTPUT` after it never ran.

## Names the compiler refuses

<!-- file: ch18/T1802.PLNC -->
```text
MODULE monbadnames
INTEGER ARRAY : stack(0:300)
INTEGER : terminal := 1
PROGRAM : main
  INISTACK stack
  MONITOR_CALL('Out', terminal, #A)          % the start of several names
  MONITOR_CALL('NoSuchCall', terminal, #A)
  MONITOR_CALL('OutByteX', terminal, #A)
  MONITOR_CALL('', terminal, #A)
  MONITOR_CALL(' OutByte', terminal, #A)
  MONITOR_CALL('UELOGIN', terminal, #A)
ENDROUTINE
ENDMODULE
```

<!-- file: ch18/T1802.diag -->
```text
      6/MAIN  *** ERROR   - INVALID MONITOR CALL NAME
      7/MAIN  *** ERROR   - INVALID MONITOR CALL NAME
      8/MAIN  *** ERROR   - INVALID MONITOR CALL NAME
      9/MAIN  *** ERROR   - INVALID MONITOR CALL NAME
     10/MAIN  *** ERROR   - INVALID MONITOR CALL NAME
     11/MAIN  *** ERROR   - INVALID MONITOR CALL NAME
     14 LINES COMPILED.       6 DIAGNOSTICS.
```

Six names, six identical messages, all at compile time:

- `'Out'` is the start of several names (`OutByte`, `OutMessage`, ...), so it is refused.
- `'NoSuchCall'` and `'OutByteX'` are not names, and not the start of one.
- `''` (nothing) and `' OutByte'` (a blank in front) are refused.
- `'UELOGIN'` is refused although the call exists. The names file holds that name with
  small letters (`UELogin`), and the name you write is turned into capitals before it is
  looked up, the file's is not (`docs/measurements/backend-2026-10-11.md`, 1.19).

A program with such an error is not linked, so it printed nothing.

## What the parameters may be

After the call number come the parameters of that call, as the SINTRAN manual lists them.
`BYTES` and text constants are accepted where the call wants a text:

<!-- file: ch18/T1805.PLNC -->
```text
MODULE monoperands
INTEGER ARRAY : stack(0:300)
BYTES : text := 'a BYTES data-element'
PROGRAM : main
  INISTACK stack
  MONITOR_CALL('OutMessage', text)
  MONITOR_CALL(2B, 1, 15B)
  MONITOR_CALL(2B, 1, 12B)
  MONITOR_CALL('OutMessage', 'a text constant')
ENDROUTINE
ENDMODULE
```

<!-- file: ch18/T1805.diag -->
```text
     12 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch18/T1805.out -->
```text
a BYTES data-element
a text constant
```

Whole-number constants (`1`, `15B`) and variables are accepted too, as in the programs above.
The compiler passes each parameter by its address, as it does for other library routines
(`docs/measurements/backend-2026-10-11.md`, 1.19). A text counts as three of the call's
parameters, not one; for `OutMessage` that is what the call wants.

## Calls that answer

Three more calls were tried, and each did something:

<!-- file: ch18/T1803.PLNC -->
```text
MODULE montime
INTEGER ARRAY : stack(0:300)
INTEGER4 : t1 := 12345, t2 := 12345
PROGRAM : main
  INISTACK stack
  MONITOR_CALL('GetBasicTime', t1)
  MONITOR_CALL('GetBasicTime', t2)
  OUTPUT(1,'A','t1 = ') ; OUTPUT(1,'I10',t1) ; OUTPUT(1,'A','$')
  OUTPUT(1,'A','t2 = ') ; OUTPUT(1,'I10',t2) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch18/T1803.diag -->
```text
     12 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch18/T1803.out -->
```text
t1 =          0
t2 =          0
```

`GetBasicTime` wrote into the variable: 12345 became 0. It is **not a clock reading**: both
calls give 0. The emulator answers this call only so that it returns. On a real SINTRAN the
value would be the time. The parameter list of the call was not checked against the manual
here.

<!-- file: ch18/T1804.PLNC -->
```text
MODULE monanswers
INTEGER ARRAY : stack(0:300)
INTEGER : terminal := 1, kind := 7
PROGRAM : main
  INISTACK stack
  ON ROUTINEERROR DO
    OUTPUT(1,'A','  (error exit, code') ; OUTPUT(1,'I4',ERRCODE)
    OUTPUT(1,'A',')$')
  ENDON
  OUTPUT(1,'A','OutByte:') ; MONITOR_CALL('OutByte', terminal, #X)
  OUTPUT(1,'A','$ClearInBuffer:')
  MONITOR_CALL('ClearInBuffer', terminal)
  OUTPUT(1,'A','$GetTerminalType:')
  MONITOR_CALL('GetTerminalType', terminal, kind)
  OUTPUT(1,'A','$kind =') ; OUTPUT(1,'I4',kind)
  OUTPUT(1,'A','$the program goes on$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch18/T1804.diag -->
```text
     19 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch18/T1804.out -->
```text
OutByte:X
ClearInBuffer:
GetTerminalType:
kind =   6
the program goes on
```

- `ClearInBuffer` returned and printed nothing. The handler did not run.
- `GetTerminalType` returned, and `kind` changed from 7 to 6. What 6 means was not looked up.
  It is what the emulator answered.

## A call that fails

<!-- file: ch18/T1806.PLNC -->
```text
MODULE monclose
INTEGER ARRAY : stack(0:300)
INTEGER : file := 5
PROGRAM : main
  INISTACK stack
  ON ROUTINEERROR DO
    OUTPUT(1,'A','  (error exit, code') ; OUTPUT(1,'I4',ERRCODE)
    OUTPUT(1,'A',')$')
  ENDON
  OUTPUT(1,'A','Close file 5:')
  MONITOR_CALL('CloseFile', file)
  OUTPUT(1,'A','$back from the call$')
  OUTPUT(1,'A','OutNumber:')
  MONITOR_CALL('OutNumber', 1, 42)
  OUTPUT(1,'A','$back from the call$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch18/T1806.diag -->
```text
     18 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch18/T1806.out -->
```text
Close file 5:  (error exit, code  87)

back from the call
OutNumber:42
back from the call
```

- Closing file 5, which was never opened, **failed**. The handler of chapter 11 ran with
  `ERRCODE` 87, and the program went on at the line after the call. This is the first
  failing monitor call in this tutorial, and it behaves like a failing routine: the compiled
  code tests for the error exit after every monitor call.
- What 87 means in SINTRAN (the program printed it with `I4`, so it is the decimal number)
  was not looked up.
- `OutNumber` printed 42 and returned.
- The blank line after the first line comes from the `$` at the end of the handler text
  followed by the `$` that starts the next text: two line ends.

## What could not be checked

- **Every other call.** Only the calls named in this chapter and chapter 16 were run:
  `Leave` (0), `OutByte` (2), `ClearInBuffer`, `GetTerminalType`, `GetBasicTime` (11B),
  `OutMessage` (32B), `OutNumber` and `CloseFile`. The names file has 498 lines, one for
  each name. Files, terminals read, timing and other programs were **not run**.
- **Reading.** `InByte` and the input calls were not run; no program here reads a character
  through a monitor call.
- **Opening files.** No call that opens a file was run. A chapter on files needs a real
  SINTRAN or a much more complete emulator (`PLAN.md`, G2).
- **What the numbers returned mean.** The 0, the 6 and the 87 above are what the emulator
  returned. They were not compared with the SINTRAN III Monitor Calls manual.
- **Our own compiler.** The programs of this chapter that have an output (`T1801`, `T1803`
  to `T1806`) pass both gates, `tutorial_nd500` and `tutorial_host`: what our compiler's
  program prints is what the real compiler's program printed. `T1802` has only messages.
  Two more facts on names - the parity bit of the characters in the names file, and a
  `BYTES` data-element as the first parameter being taken as a parameter and not as a name -
  are in `docs/measurements/backend-2026-10-11.md`, 1.19.
