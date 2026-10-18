# 15. A jump table, a counting variable, exclusive or

## What you will learn

- `GOSW`, a jump chosen by a number;
- `FOR` with an ordinary variable instead of a register;
- `XOR`.

## GOSW: jump by number

`GOSW` takes a list of labels and jumps to the one whose position in the list is the number in `A`: 0 for the
first, 1 for the second. It is a `switch` or `case` statement without the words.

<!-- file: ch15/T1501.npl -->
```text
SUBR S
GOSW L1,L2
L1: A:=1
EXIT
L2: A:=2
RBUS
```

<!-- file: ch15/T1501.mac -->
```text
RADD  SA  DP
JMP           L1
JMP           L2
              L1=*
SAA           1
EXIT
              L2=*
SAA           2
)FILL
)KILL L1 L2
```

`RADD SA DP` adds `A` to `P`, the program counter (the ND-100 Reference Manual calls it a "computed GO TO"), so
the program steps forward over as many words as `A` says. Directly after it come one `JMP` per label. Because every `JMP` is one word, `A=0` lands on the first
and `A=1` on the second. `GOSW` is one of the only two operators an expression may start with (the other is `MIN`, chapter 5).

I ran this in `nd100x` under the debugger (`tests/npl/tutorial/measured/RESULTS.txt`): with `A:=1` before the `GOSW` the program reaches the `L2` body, with
`A:=0` it reaches the `L1` body. The compiler writes no check that `A` is inside the list, so a number past the
end runs on into the code after the table.

## FOR with a variable

The control of a `FOR` can be an integer variable in memory. Then the compiler reads it into `A` and writes it
back.

<!-- file: ch15/T1502.npl -->
```text
SUBR S
INTEGER V
FOR V:=0 TO 5 DO
  A:=A+1
OD
RBUS
```

<!-- file: ch15/T1502.mac -->
```text
V=*;0
LDA           V
COPY      DA
              ,0001=*
SAT           5
SKP   SA  DT  GRE
JMP           ,0002
COPY  SA  DA  AD1
LDA           V
AAA           1
STA           V
JMP           ,0001
              ,0002=*
)FILL
)KILL V
)KILL ,0001 ,0002
```

Look at the start. `FOR V:=0` starts with a variable, so the rule of chapter 4 applies: the compiler loads `V` into `A`
(`LDA V`) and then puts 0 into `A` (`COPY DA`). **No instruction stores 0 into `V`.** The test compares `A` with the limit
in `T` (`SKP SA DT GRE`). At the end of each round the compiler loads `V`, adds one and stores it again (`LDA V`,
`AAA 1`, `STA V`), so from the second round on the loop counts from whatever `V` held before the loop.

I ran two versions in `nd100x` under the debugger (`tests/npl/tutorial/measured/RESULTS.txt`), with `FOR V:=0 TO 2 DO`:

| `V` before the loop | `A` in the body |
|---|---|
| 0 | 0, 1, 2 (three rounds) |
| 7 | 0 (one round, then the loop ends) |

So set the variable yourself before the loop: `0=:V` (chapter 4). The loop also takes more instructions per round than
one on a register such as `X`.

## XOR

`XOR` is exclusive or between two registers:

<!-- file: ch15/T1503.npl -->
```text
SUBR S
A XOR T
RBUS
```

<!-- file: ch15/T1503.mac -->
```text
REXO  ST  DA
)FILL
```

`REXO ST DA` is the register exclusive-or (ND-100 Reference Manual: `REXO`, "register logical exclusive OR"). Like `/\` and `\/` it works on 16-bit registers (manual 3.2.1).

## Try it

Write a `GOSW` with three labels and check that the table has three `JMP` words.

**Answer.**

<!-- file: ch15/T1504.npl -->
```text
SUBR S
GOSW L1,L2,L3
L1: A:=1
L2: A:=2
L3: A:=3
RBUS
```

<!-- file: ch15/T1504.mac -->
```text
RADD  SA  DP
JMP           L1
JMP           L2
JMP           L3
              L1=*
SAA           1
              L2=*
SAA           2
              L3=*
SAA           3
)FILL
)KILL L1 L2 L3
```

`RADD SA DP` is followed by three `JMP` lines, one per label.
