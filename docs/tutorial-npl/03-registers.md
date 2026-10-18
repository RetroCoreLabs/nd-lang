# 3. Registers

## What you will learn

- the registers of the ND-100 as NPL sees them;
- how to load a register, copy one to another, and swap two;
- the zero register, and the one-bit registers that take only 1;
- what a refused operation looks like.

## The idea

NPL does not hide the machine. Most of what you write works on **registers**, the small fast stores inside
the CPU. The names are reserved words, you cannot use them for variables:

| Register | Name in the manual |
|---|---|
| `A` | accumulator |
| `T` | T register |
| `D` | D register |
| `X` | index register |
| `B` | base register (takes small numbers only, -200 to 177 octal) |
| `L` | link register |
| `P` | program counter |
| `AD` | double accumulator |
| `TAD` | floating accumulator |
| `K` | one bit accumulator |
| `Z` | one bit floating point overflow |
| `Q` | one bit dynamic overflow |
| `O` | one bit static overflow |
| `C` | one bit carry |
| `M` | one bit multishift link |
| `0` | zero register |

(Manual `ND-60.047.03`, section 2.1.1.2; all reserved words are in appendix A.2.)

## Loading and copying

`:=` loads the register on its left. The value on its right is a number, a variable or another register.

<!-- file: ch03/T0301.npl -->
```text
SUBR S
T:=A
X:=5
L:=A
A:=D
RBUS
```

<!-- file: ch03/T0301.mac -->
```text
COPY  SA  DT
SAX           5
COPY  SA  DL
COPY  SD  DA
)FILL
```

| NPL | MAC text | What it does |
|---|---|---|
| `T:=A` | `COPY  SA  DT` | copy register A to register T (`S` names the source, `D` the destination) |
| `X:=5` | `SAX  5` | put the number 5 in X |
| `L:=A` | `COPY  SA  DL` | copy A to L |
| `A:=D` | `COPY  SD  DA` | copy D to A |

A number goes into a register with a "set" instruction (`SAA`, `SAX`, `SAT`, `SAB`) when it is small, and
through a literal otherwise ("small" is what fits the instruction: -200 to 177 octal, manual 3.2.1). You do not
choose; the compiler does.

## Swapping two registers

`:=:` swaps two registers:

<!-- file: ch03/T0302.npl -->
```text
SUBR S
A:=:T
RBUS
```

<!-- file: ch03/T0302.mac -->
```text
SWAP  ST  DA
)FILL
```

Only 16-bit registers can be swapped (manual 3.2.1).

## The zero register

A bare `0` in a statement is not a number. It is the **zero register**, a register that always holds 0. A
number zero is written `"0"` with quotation marks (chapter 11 explains why).

<!-- file: ch03/T0304.npl -->
```text
SUBR S
0=:T
"0"=:T
RBUS
```

<!-- file: ch03/T0304.mac -->
```text
COPY  DT
SAA           0
COPY  DT  SA
)FILL
```

`0=:T` copies the zero register into `T`, so `T` becomes 0 with one instruction. The MAC line `COPY  DT` names no
source register: the zero register is the source when none is named. `"0"=:T` has a number on the
left, so it first loads `A` with 0 (`SAA 0`) and then stores `A` into `T`. The first is cheaper and does not
touch `A`.

## A one-bit register takes only 1

The registers `K Z Q O C M` are single bits, so `K:=5` makes no sense and the compiler says so:

<!-- file: ch03/T0303.npl -->
```text
SUBR S
K:=5
RBUS
```

<!-- file: ch03/T0303.diag -->
```text
3 IN S ERROR, ILL. OPERATION  -K-

- END OF COMPILATION
1 ERRORS DETECTED
```

The message gives a line number (one more than the source line, in all the examples here), the routine
(`S`) and the word that was refused (`K`). Nothing is written for the line. `K:=1` is allowed (manual 3.2.1).

## Try it

Write `B:=100` and `B:=300` (octal) in a routine. One is inside the range of `B` and one is not. Compile and
read the messages.

**Answer.**

<!-- file: ch03/T0305.npl -->
```text
SUBR S
B:=100
B:=300
RBUS
```

<!-- file: ch03/T0305.mac -->
```text
SAB           100

)FILL
```

<!-- file: ch03/T0305.diag -->
```text
4 IN S ERROR, ILL. OPERATION  -B-

- END OF COMPILATION
1 ERRORS DETECTED
```

`B:=100` is `SAB 100`. `B:=300` is refused with `ILL. OPERATION -B-`, and no line is written for it: 300 octal is
outside -200 to 177.
