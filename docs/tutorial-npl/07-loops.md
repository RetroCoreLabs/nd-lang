# 7. Loops and jumps

## What you will learn

- `DO ... OD`, the loop without end, and how to leave it;
- `WHILE`, the test inside a loop;
- `FOR`, the counting loop;
- labels and `GO`.

## DO ... OD, and EXIT

`DO ... OD` repeats what is between them, forever, until something leaves the loop.

<!-- file: ch07/T0701.npl -->
```text
SUBR S
INTEGER V
DO
  A:=V
  IF A=0 THEN EXIT FI
  MIN V
OD
RBUS
```

<!-- file: ch07/T0701.mac -->
```text
V=*;0
              ,0001=*
LDA           V
JAF           ,0003
EXIT
              ,0003=*
MIN           V
JMP           ,0001
              ,0002=*
)FILL
)KILL V
)KILL ,0001 ,0002 ,0003
```

The loop is the label `,0001` at the top and the `JMP ,0001` at the bottom. In the middle, `IF A=0 THEN EXIT FI`
is the usual condition test.

`EXIT` is **not** "leave the loop". It is the MAC instruction `EXIT`, the return from the routine. In a loop
you leave with `WHILE` (below) or with `GO`.

## WHILE

`WHILE` goes inside a `DO ... OD`. If the condition is false, the program jumps past the nearest `OD`:

<!-- file: ch07/T0702.npl -->
```text
SUBR S
INTEGER V
DO
  A:=V
  WHILE A<10
  MIN V
OD
RBUS
```

<!-- file: ch07/T0702.mac -->
```text
V=*;0
              ,0001=*
LDA           V
SAT           10
SKP   ST  DA  LST
JMP           ,0002
MIN           V
JMP           ,0001
              ,0002=*
)FILL
)KILL V
)KILL ,0001 ,0002
```

The test is `SKP ST DA LST` and then `JMP ,0002`; label `,0002` stands after the `JMP ,0001` that closes the
loop.

## FOR

`FOR` counts with a register or an integer variable:

<!-- file: ch07/T0703.npl -->
```text
SUBR S
FOR X:=0 TO 5 DO
  A:=A+1
OD
RBUS
```

<!-- file: ch07/T0703.mac -->
```text
COPY      DX
              ,0001=*
SAT           5
SKP   SX  DT  GRE
JMP           ,0002
COPY  SA  DA  AD1
AAX           1
JMP           ,0001
              ,0002=*
)FILL
)KILL ,0001 ,0002
```

The compiler writes this:

1. `COPY DX` puts the zero register in `X`, which is `X:=0`.
2. At the top (`,0001`), the limit is put in `T` (`SAT 5`) and compared with `X`. `SKP SX DT GRE` skips if `T` is
   greater than or equal to `X` (chapter 6 explains the line). So while `X` has not passed the limit the skip happens and
   the body runs; once `X` is past the limit there is no skip and `JMP ,0002` leaves the loop.
3. The body.
4. `AAX 1` adds 1 to `X` and `JMP ,0001` goes back to the test.

The limit is evaluated again before **every** round (manual 3.2.5), so a limit that is a variable can
change in the loop.

`STEP` gives another step:

<!-- file: ch07/T0704.npl -->
```text
SUBR S
FOR X:=0 STEP 2 TO 10 DO
  A:=A+1
OD
RBUS
```

<!-- file: ch07/T0704.mac -->
```text
COPY      DX
              ,0001=*
SAT           10
SKP   SX  DT  GRE
JMP           ,0002
COPY  SA  DA  AD1
AAX           2
JMP           ,0001
              ,0002=*
)FILL
)KILL ,0001 ,0002
```

The only difference is `AAX 2`.

## What values does X take?

I ran both loops in the emulator `nd100x` under its debugger and read `X` at every pass through the body. The
programs and the result are in `tests/npl/tutorial/measured/` (`RESULTS.txt` is the output of `measure.js` there; it needs an
`nd100x` built with the debugger, so it is not part of the automatic check):

| Loop | `X` in the body | Rounds |
|---|---|---|
| `FOR X:=0 TO 5` | 0, 1, 2, 3, 4, 5 | 6 |
| `FOR X:=0 STEP 2 TO 10` | 0, 2, 4, 6, 10 (octal) | 5 |

The limit is **included**: with `TO 5` the body also runs with `X=5`. In the second loop `TO 10` is octal ten, which
is eight, so `X` goes 0, 2, 4, 6 and 8, and the last value is written `10` in octal.

## Labels and GO

A label is a name followed by a colon at the start of a statement. `GO` jumps to it:

<!-- file: ch07/T0705.npl -->
```text
SUBR S
L1: A:=A+1
IF A<10 GO L1
RBUS
```

<!-- file: ch07/T0705.mac -->
```text
              L1=*
COPY  SA  DA  AD1
SAT           10
SKP   ST  DA  GRE
JMP           L1
              ,0001=*
)FILL
)KILL L1
)KILL ,0001
```

`IF A<10 GO L1` is short for `IF A<10 THEN GO L1 FI`. The label `L1` is written in the MAC text as `L1=*`. A
label only exists inside a routine and is removed at its end (manual 3.1.1).

## Try it

Rewrite the `FOR` loop of the first example as a `DO ... WHILE ... OD` loop and compare the MAC text of the
two. Are they the same?

**Answer.**

<!-- file: ch07/T0706.npl -->
```text
SUBR S
X:=0
DO
  WHILE X<=5
  A:=A+1
  X:=X+1
OD
RBUS
```

<!-- file: ch07/T0706.mac -->
```text
COPY      DX
              ,0001=*
SAT           5
SKP   SX  DT  GRE
JMP           ,0002
COPY  SA  DA  AD1
COPY  SX  DX  AD1
JMP           ,0001
              ,0002=*
)FILL
)KILL ,0001 ,0002
```

The loop has the same shape as the `FOR` (the same labels, the same `SKP SX DT GRE` test), but not the same text: the
`FOR` steps with `AAX 1`, and `X:=X+1` is `COPY SX DX AD1`. The start is the same, `COPY DX`. (The `FOR` example used
`X:=0`; this one repeats the `X:=0` before the `DO`.)
