# 17. Real numbers

## What you will learn

- how to declare a real number and give it a start value;
- the register that holds a real, and the four calculations;
- what the compiler says when a real is put in the wrong place.

## Declaring a REAL

A `REAL` is a floating point number. With the default floating format it takes three words, so it is the
same size as a `TRIPLE`; the manual says that with the 32-bit format (`@FLO32`) it is two words, like a
`DOUBLE` (manual 3.1.1). A number with a decimal point is written with a point. The exponent mark is `#`
(manual 2.1.2.1).

<!-- file: ch17/T1701.npl -->
```text
SUBR S
REAL R:=3.5
TAD:=R
RBUS
```

<!-- file: ch17/T1701.mac -->
```text
R=*
[3.5
LDF           R
)FILL
)KILL R
```

`REAL R:=3.5` is the name `R`, and then the number as MAC writes a floating constant, `[3.5`. `TAD:=R` loads
the real into the register `TAD`, the floating accumulator, with `LDF` ("load floating").

**Do not call a variable `Q`.** `Q` is the name of a one-bit register, and so are `K Z O C M`. When I declared
`REAL R,Q` the compiler answered `DOUBLE DEF` for the second name (chapter 3 lists the registers).

## The four calculations

<!-- file: ch17/T1702.npl -->
```text
SUBR S
REAL RA,RB
TAD:=RA+RB
TAD=:RB
RBUS
```

<!-- file: ch17/T1702.mac -->
```text
RA=*;0;0;0
RB=*;0;0;0
LDF           RA
FAD           RB
STF           RB
)FILL
)KILL RA RB
```

`TAD:=RA+RB` is a load and an add, `LDF RA` and `FAD RB`. `TAD=:RB` stores the result into `RB`, `STF RB`.

<!-- file: ch17/T1703.npl -->
```text
SUBR S
REAL RA,RB
TAD:=RA*RB
TAD:=RA/RB
TAD:=RA-RB
RBUS
```

<!-- file: ch17/T1703.mac -->
```text
RA=*;0;0;0
RB=*;0;0;0
LDF           RA
FMU           RB
LDF           RA
FDV           RB
LDF           RA
FSB           RB
)FILL
)KILL RA RB
```

Multiply is `FMU`, divide is `FDV` and subtract is `FSB`. In NPL the divide `/` is only for reals, and a real
cannot be multiplied by a register (manual 3.2.1).

## A real does not fit in A

<!-- file: ch17/T1704.npl -->
```text
SUBR S
REAL RA
TAD:=RA
A:=RA
RBUS
```

<!-- file: ch17/T1704.diag -->
```text
5 IN S ERROR, ILL. OPERATION  -RA-

- END OF COMPILATION
1 ERRORS DETECTED
```

`TAD:=RA` is fine. `A:=RA` is `ILL. OPERATION`, the same message as for a `DOUBLE` in chapter 2. A real goes
in `TAD`, a double in `AD`, a single word in `A`.

## Try it

Declare `REAL PI:=3.1415` and a second real, and write `TAD:=PI*TWO` in a routine. What is the MAC text?

**Answer.**

<!-- file: ch17/T1705.npl -->
```text
SUBR S
REAL PI:=3.1415
REAL TWO:=2.0
TAD:=PI*TWO
RBUS
```

<!-- file: ch17/T1705.mac -->
```text
PI=*
[3.1415
TWO=*
[2.0
LDF           PI
FMU           TWO
)FILL
)KILL PI TWO
```

`LDF PI` loads the first real into `TAD` and `FMU TWO` multiplies it by the second. Each real is written as
`name=*` and then the floating constant (`[3.1415`).
