# 11. Quotes

## What you will learn

- what a quotation mark around a name or number changes;
- how to take the address of a variable;
- how a constant is made from a number, and why the zero register needs `"0"`.

## One level less indirect

A name in quotes means "one step less indirect" (manual 3.2.2). For an ordinary variable, that is its **address**
instead of the word it holds.

<!-- file: ch11/T1101.npl -->
```text
SUBR S
INTEGER V
A:=V
A:="V"
RBUS
```

<!-- file: ch11/T1101.mac -->
```text
V=*;0
LDA           V
LDA          (V
)FILL
)KILL V
```

`A:=V` is `LDA V`, the word. `A:="V"` is `LDA (V`, the address of `V`, written as a literal. This is how a
routine hands an address to another routine, or fills a pointer.

For a pointer, the quoted name is the pointer's own word, where `A:=PT` reads through it (chapter 9; manual 3.2.2:
`"P"` is `LDA P` where `P` alone is `LDA I P`).

## Quoted numbers and expressions

A number in quotes is a plain constant. A whole expression of names and numbers can stand inside the
quotes; it is worked out by the assembler (a "data expression", manual 2.3).

<!-- file: ch11/T1102.npl -->
```text
SUBR S
A:="100"
T:="V1-V0+5"
RBUS
```

<!-- file: ch11/T1102.mac -->
```text
SAA           100
LDT          (V1-V0+5
)FILL
```

`A:="100"` is `SAA 100`: the number, not the address of anything. `"V1-V0+5"` is passed to MAC as
written (`LDT (V1-V0+5`). `V1` and `V0` are not declared in this file; the compiler gave `0 ERRORS DETECTED` for it and wrote them as they stand.
The `(` is the same literal mark as in `(377` of chapter 5: the instruction points at a word that holds the value,
here the value of the expression, which for a name in quotes is its address.

A data expression has no priority either: it is worked out from left to right. It uses `+`, `-` and `*`, and a
backslash `\` that builds a word from two bytes (`1\1` is 401 octal; manual 2.3).

## Zero

A bare `0` in a statement is the zero register (chapter 3). The number zero is `"0"`:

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

`0=:T` is one `COPY`. `"0"=:T` is `SAA 0` and then a store, because the quotes made it a number.

## Try it

Declare `INTEGER V,W` and write `A:="V"` and `T:="W-V"`. Read the MAC lines. What is the second one?

**Answer.**

<!-- file: ch11/T1103.npl -->
```text
SUBR S
INTEGER V,W
A:="V"
T:="W-V"
RBUS
```

<!-- file: ch11/T1103.mac -->
```text
V=*;0
W=*;0
LDA          (V
LDT          (W-V
)FILL
)KILL V W
```

The second is `LDT (W-V`: `T` gets the value of the expression `W-V`, the distance between the two variables, worked
out by the assembler.
