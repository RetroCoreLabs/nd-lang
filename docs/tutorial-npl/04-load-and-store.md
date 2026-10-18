# 4. Load and store, and the rule that catches everyone

## What you will learn

- how to move a value from memory into a register (`:=`) and from a register into memory (`=:`);
- how to chain several operations in one statement;
- the **variable-first rule**: a statement that starts with a variable loads it into `A` first;
- why `V:=A` does not store anything.

## The two arrows

The colon sits on the side that **receives** the value, and the equals sign on the side it comes from:

| Written | Reads as | MAC instruction |
|---|---|---|
| `A:=V` | A receives V | load: `LDA V` |
| `A=:W` | W receives A | store: `STA W` |

<!-- file: ch04/T0401.npl -->
```text
SUBR S
INTEGER V,W
A:=V
A=:W
RBUS
```

<!-- file: ch04/T0401.mac -->
```text
V=*;0
W=*;0
LDA           V
STA           W
)FILL
)KILL V W
```

The manual calls `:=` "Load" and `=:` "Store". One end of an arrow is a register: you load a register from memory and store a register into memory. When the
statement starts with a variable or a number, the register is `A`, taken for you (see "The rule" below).

## A chain

A statement is a **chain** of operations on one register, read from left to right. The arrows can follow each
other:

<!-- file: ch04/T0402.npl -->
```text
SUBR S
INTEGER V,W
A:=V=:W
RBUS
```

<!-- file: ch04/T0402.mac -->
```text
V=*;0
W=*;0
LDA           V
STA           W
)FILL
)KILL V W
```

`A:=V=:W` loads `A` from `V`, then stores `A` into `W`: two instructions, no more. The chain keeps working on
`A` from the first operation to the last.

## The rule

> A statement that starts with a **variable** (or a constant) and not with a register uses `A` as its register,
> and its first operation is a load of that variable into `A`. (Manual 3.2: "An expression may also start
> with a constant, a symbolic constant or a variable. Then the A, AD or TAD register will be the primary
> operand ... The first operation is then assumed to be a load.")

The register is `A` for an `INTEGER`, `AD` for a `DOUBLE` and `TAD` for a `TRIPLE`. This is why the next
statement works without naming `A`:

<!-- file: ch04/T0403.npl -->
```text
SUBR S
INTEGER V,W
V=:W
RBUS
```

<!-- file: ch04/T0403.mac -->
```text
V=*;0
W=*;0
LDA           V
STA           W
)FILL
)KILL V W
```

`V=:W` starts with the variable `V`. The compiler loads `V` into `A` and then stores `A` into `W`. It is the
same text as `A:=V=:W`. The real SINTRAN sources are full of this form; `5P-P2-MON60.NPL` has `RTREF=:NSPREF` and `MX5PROCS+1=:5NPM60BUF`
(names there are cut at five characters, as chapter 2 says: `MX5PROCS` is `MX5PR`).

A variable alone on a line is just the load:

<!-- file: ch04/T0407.npl -->
```text
SUBR S
INTEGER V
V
RBUS
```

<!-- file: ch04/T0407.mac -->
```text
V=*;0
LDA           V
)FILL
)KILL V
```

## The trap: a variable on the left of `:=`

You read the colon as "the left side receives the value". So you may write `V:=A` and expect it to put `A`
into `V`. **It does not.** Look at what the real compiler writes:

<!-- file: ch04/T0404.npl -->
```text
SUBR S
INTEGER V
V:=A
RBUS
```

<!-- file: ch04/T0404.mac -->
```text
V=*;0
LDA           V
)FILL
)KILL V
```

There is no store. The statement starts with a variable, so the rule above applies: load `V` into `A`. What
is left is `:=A`, a load of `A` from `A`, which needs no instruction. The result is a plain `LDA V`.

The compiler reports no error. The program compiles and then does something else than you meant.

It gets stranger when the right side is not `A`:

<!-- file: ch04/T0405.npl -->
```text
SUBR S
INTEGER V
V:=5
RBUS
```

<!-- file: ch04/T0405.mac -->
```text
V=*;0
LDA           V
SAA           5
)FILL
)KILL V
```

`V:=5` is `LDA V` (the first-operation load) followed by `SAA 5` (load `A` with 5). `V` was never changed.

<!-- file: ch04/T0406.npl -->
```text
SUBR S
INTEGER V
V:=T
RBUS
```

<!-- file: ch04/T0406.mac -->
```text
V=*;0
LDA           V
COPY  ST  DA
)FILL
)KILL V
```

`V:=T` loads `V` into `A`, and then copies `T` into `A`. At the end `A` holds `T`, and `V` is untouched.

**What to write instead.** To store into a variable, put the register (or the value) on the left and use `=:`.

<!-- file: ch04/T0409.npl -->
```text
SUBR S
INTEGER V
5=:V
RBUS
```

<!-- file: ch04/T0409.mac -->
```text
V=*;0
SAA           5
STA           V
)FILL
)KILL V
```

`5=:V` starts with a number, so `A` is loaded with 5 (`SAA 5`) and then stored into `V` (`STA V`).

<!-- file: ch04/T0410.npl -->
```text
SUBR S
INTEGER V
T=:V
RBUS
```

<!-- file: ch04/T0410.mac -->
```text
V=*;0
STT           V
)FILL
)KILL V
```

`T=:V` starts with a register, so that register is the one stored: `STT V`, store `T`. `A` is not used.

And `A=:V` stores `A` (the first example of this chapter, `A=:W`).

Remember it as: **the register is always on the left of `:=`, and the variable is on the right of `=:`.**

The manual's own exercises list forms like `I1 := T` and `V2 + 1 := V1` without saying they do not work as
they look. The real compiler follows the manual's rule to the letter and never warns. It is recorded as a
fault in `docs/real-compiler-faults.md` (1.26). Our `npl` does exactly the same as the real compiler, on
purpose.

## Storing zero

`0=:V` stores the zero register into `V` with one instruction:

<!-- file: ch04/T0408.npl -->
```text
SUBR S
INTEGER V
0=:V
RBUS
```

<!-- file: ch04/T0408.mac -->
```text
V=*;0
STZ           V
)FILL
)KILL V
```

`STZ` means "store zero". It does not touch `A`.

## Try it

Write the statement `V:=A+1` and, next to it, `A=:V`. Compile both and compare. Which one changes `V`?

**Answer.**

<!-- file: ch04/T0411.npl -->
```text
SUBR S
INTEGER V
V:=A+1
A=:V
RBUS
```

<!-- file: ch04/T0411.mac -->
```text
V=*;0
LDA           V
COPY  SA  DA  AD1
STA           V
)FILL
)KILL V
```

Only `A=:V` changes `V` (`STA V`). `V:=A+1` loads `V` (`LDA V`) and then adds 1 to `A` (`COPY SA DA AD1`); `V` stays as it was.
