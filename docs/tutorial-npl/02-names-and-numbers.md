# 2. Names and numbers

## What you will learn

- how to declare variables of different sizes and give them a start value;
- how names are cut to five characters;
- how numbers are written (octal and decimal);
- what a `SYMBOL` is.

## Variables

A variable is usually declared inside a routine, with its type (chapter 10 shows the other places). `INTEGER` is one word (16 bits).

<!-- file: ch02/T0201.npl -->
```text
SUBR S
INTEGER V,W:=5
A:=W
RBUS
```

<!-- file: ch02/T0201.mac -->
```text
V=*;0
W=*
5
LDA           W
)FILL
)KILL V W
```

`V` has no start value, so the compiler writes `V=*;0` (a word with 0). `W:=5` gives `W` the start value 5:
the name `W` stands at the place, and the next line `5` is the word. Declarations do not run. They only
lay out memory when the routine is assembled, so the start value is there when the program is loaded, not
set at run time.

`INTEGER V:=-5,W=V` shows two more things:

<!-- file: ch02/T0206.npl -->
```text
SUBR S
INTEGER V:=-5,W=V
A:=W
RBUS
```

<!-- file: ch02/T0206.mac -->
```text
V=*
177773
W=V
LDA           W
)FILL
)KILL V W
```

A negative number is written as its 16-bit octal value: -5 is `177773`. `W=V` (a plain `=`, no colon) gives
`W` **the same address** as `V`: the two names are one word. `:=` in a declaration gives a value, `=` gives
an address (manual 3.1.1). For a `POINTER` the value is an address (chapter 9).

## Bigger variables

`DOUBLE` takes two words and `TRIPLE` three. To work on a double you use the register `AD` (A and D
together):

<!-- file: ch02/T0203.npl -->
```text
SUBR S
DOUBLE DBL
TRIPLE TRP
AD:=DBL
RBUS
```

<!-- file: ch02/T0203.mac -->
```text
DBL=*;0;0
TRP=*;0;0;0
LDD           DBL
)FILL
)KILL TRP DBL
```

`AD:=DBL` is `LDD DBL`, a load of two words. A double does not fit in the one-word register `A`, and the
compiler refuses it:

<!-- file: ch02/T0207.npl -->
```text
SUBR S
DOUBLE DBL
A:=DBL
RBUS
```

<!-- file: ch02/T0207.diag -->
```text
4 IN S ERROR, ILL. OPERATION  -DBL-

- END OF COMPILATION
1 ERRORS DETECTED
```

`ILL. OPERATION -DBL-` means "an operation that cannot be done, with the name DBL". It is the message that
appears most often in this tutorial. A `TRIPLE` goes in the register `TAD` (manual 3.2).

## Names are cut at five characters

<!-- file: ch02/T0205.npl -->
```text
SUBR S
INTEGER LONGNAME
A:=LONGNAME
RBUS
```

<!-- file: ch02/T0205.mac -->
```text
LONGN=*;0
LDA           LONGN
)FILL
)KILL LONGN
```

Only the first five characters of a name count. `LONGNAME` and `LONGNOTHER` are the same name, `LONGN`.
A name is letters and digits, and at least one of the first five must be a letter, so `5MONI` is a name
(manual 2.1.1).

## Numbers

Numbers are **octal** (base 8) when the compiler starts. `@DEC` makes plain digit strings decimal and
`@OCT` makes them octal again. A number that starts with `&` is always octal.

<!-- file: ch02/T0202.npl -->
```text
SUBR S
A:=10
@DEC
A:=10
@OCT
A:=10
A:=&10
RBUS
```

<!-- file: ch02/T0202.mac -->
```text
SAA           10
SAA           12
SAA           10
SAA           10
)FILL
```

The first `10` is octal 10, written `10` in the MAC text. After `@DEC` the same digits are decimal ten, and
the MAC text, which is always octal, writes `12`. After `@OCT` it is octal again, and `&10` is octal at all
times.

## Symbols

A `SYMBOL` is a name for a number, fixed when the program is compiled. The first one without a value is 0,
and each next one is the one before plus 1:

<!-- file: ch02/T0204.npl -->
```text
SUBR S
SYMBOL S0,S1=S0+1,S2
A:=S2
RBUS
```

<!-- file: ch02/T0204.mac -->
```text
S0=0
S1=1
S2=2
SAA           2
)FILL
)KILL S0 S1 S2
```

A symbol uses no memory. `A:=S2` is `SAA 2`: the number 2, not a load from memory. Real programs use them a lot: 582 lines of the
first SINTRAN source set mention `SYMBOL` (`docs/npl/language.md`, section 2).

## Try it

Declare `INTEGER ONE:=1, TWO:=2` and load both. Write `A:=17` with `@DEC` and without, and compare the two MAC lines.

**Answer.**

<!-- file: ch02/T0208.npl -->
```text
SUBR S
INTEGER ONE:=1,TWO:=2
A:=ONE
T:=TWO
RBUS
```

<!-- file: ch02/T0208.mac -->
```text
,ONE=*
1
TWO=*
2
LDA           ,ONE
LDT           TWO
)FILL
)KILL ,ONE TWO
```

`TWO` is an ordinary name, but `ONE` is a word of MAC (it is used in the bit instruction `BSET ONE`), so the compiler
writes it as `,ONE`, with a comma in front (chapter 9 explains the comma). You write `ONE` in NPL as usual.

<!-- file: ch02/T0209.npl -->
```text
SUBR S
A:=17
@DEC
A:=17
RBUS
```

<!-- file: ch02/T0209.mac -->
```text
SAA           17
SAA           21
)FILL
```

Without `@DEC`, `17` is octal seventeen and the MAC text says `17`. With `@DEC` it is decimal seventeen, and the MAC text
says `21`, which is seventeen in octal.
