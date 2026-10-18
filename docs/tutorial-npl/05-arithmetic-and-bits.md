# 5. Arithmetic and bits

## What you will learn

- add, subtract and multiply;
- why `V+5*W` is not what school taught you;
- shifts, and, or, and setting one bit;
- adding one to a variable in memory.

## Add and subtract

<!-- file: ch05/T0501.npl -->
```text
SUBR S
INTEGER V,W
A:=V+W
A-5
RBUS
```

<!-- file: ch05/T0501.mac -->
```text
V=*;0
W=*;0
LDA           V
ADD           W
AAA           177773
)FILL
)KILL V W
```

`A:=V+W` is a load and an add: `LDA V`, `ADD W`. The next statement starts with the register `A`, so `A` goes
on from where it is. There is no subtract-a-number instruction here: `A-5` is written as an add of -5, the
16-bit octal `177773`.

## No priority: left to right

In a statement every operator has the same rank. The compiler works from left to right, and there are no
parentheses.

<!-- file: ch05/T0502.npl -->
```text
SUBR S
INTEGER V,W
A:=V+5*W
RBUS
```

<!-- file: ch05/T0502.mac -->
```text
V=*;0
W=*;0
LDA           V
AAA           5
MPY           W
)FILL
)KILL V W
```

`V+5*W` is not `V+(5*W)`. It is `(V+5)*W`: load `V`, add 5, multiply by `W`. If you want the other order,
write two statements.

Multiply (`MPY`) takes a variable, a number or a symbol on its right, not a register (manual 3.2.1).

## Shifts

`SHZ`, `SH`, `SHR` and `SHL` shift a register by a number of places. They differ in what comes in from the
end:

| Operator | Fills with |
|---|---|
| `SHZ` | zeros |
| `SH` | the sign (an arithmetic shift) |
| `SHR` | the bits that fell off (a rotate) |
| `SHL` | the link bit |

<!-- file: ch05/T0503.npl -->
```text
SUBR S
INTEGER V
A:=V
A SHZ 3
A SHR 1
RBUS
```

<!-- file: ch05/T0503.mac -->
```text
V=*;0
LDA           V
SHA   ZIN     3
SHA   ROT     1
)FILL
)KILL V
```

`A SHZ 3` becomes `SHA ZIN 3` and `A SHR 1` becomes `SHA ROT 1`. A shift works on `A`, `D`, `T` or `AD`,
and a negative count shifts to the right (manual 3.2.1).

## And, or

`/\` is **and**, `\/` is **or**, and `XOR` is exclusive or:

<!-- file: ch05/T0504.npl -->
```text
SUBR S
INTEGER V
A:=V /\ 377
A \/ 1
RBUS
```

<!-- file: ch05/T0504.mac -->
```text
V=*;0
LDA           V
AND          (377
ORA          (1
)FILL
)KILL V
```

A number used with `/\` or `\/` is written as `(377`, a **literal**: the assembler puts the value in a word of its
own and the instruction points at it. That is why `(1` looks the same.

## One bit at a time

`BONE n` sets bit number `n` and `BZERO n` clears it:

<!-- file: ch05/T0505.npl -->
```text
SUBR S
A BONE 3
A BZERO 5
RBUS
```

<!-- file: ch05/T0505.mac -->
```text
BSET  ONE DA  30
BSET  ZRO DA  50
)FILL
```

The bit number is written times 8 in octal in the MAC text: bit 3 is `30`, bit 5 is `50`.

## Adding one in memory

`MIN V` adds 1 to the word `V` in memory, without going through `A`:

<!-- file: ch05/T0506.npl -->
```text
SUBR S
INTEGER V
MIN V
RBUS
```

<!-- file: ch05/T0506.mac -->
```text
V=*;0
MIN           V
)FILL
)KILL V
```

`MIN` is one of the two operators a statement can start with (the other is `GOSW`).

## Try it

Write `A:=V+5*W` and then `A:=W*5+V`. Which one gives `(V+5)*W`, and what does the other give?
