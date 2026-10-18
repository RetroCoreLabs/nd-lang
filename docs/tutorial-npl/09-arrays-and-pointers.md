# 9. Arrays, pointers and data

## What you will learn

- how to declare an array and use one element;
- why a variable called `I` is written `,I`;
- what a pointer is and how to read through one;
- how to lay out a table of values.

## Arrays

<!-- file: ch09/T0901.npl -->
```text
SUBR S
INTEGER ARRAY AR(10)
INTEGER I
A:=AR(I)
A=:AR(3)
RBUS
```

<!-- file: ch09/T0901.mac -->
```text
AR=*
*10/
,I=*;0
LDX           ,I
LDA ,X I     (AR
SAX           3
STA ,X I     (AR
)FILL
)KILL AR ,I
```

`INTEGER ARRAY AR(10)` reserves room for the array: `AR=*` names the place and `*10/` skips ten octal words, which is eight. The
number in the brackets is a number like any other, so it is octal. There is no check
that an index is inside the array (manual 3.2.3).

To use an element, the index goes into `X`, and the element is read with an index-relative instruction:

| NPL | MAC text |
|---|---|
| `A:=AR(I)` | `LDX ,I` then `LDA ,X I (AR` |
| `A=:AR(3)` | `SAX 3` then `STA ,X I (AR` |

The index can be a variable (`LDX`) or a number (`SAX`). Either way the index goes into `X`, so an array access
overwrites `X`. `,X` means "add `X` to the address" (a different use of the comma than in `,I`), and `(AR` is
the address of the array.

The variable `I` is written `,I` in the MAC text. `I` is a word of MAC itself (it is the "indirect" mark),
so the compiler puts a comma in front of the names that MAC would take for its own words. You write `I`
in NPL and need not think about it.

## Pointers

A pointer is a variable that holds the address of another variable. In memory it is one word.

<!-- file: ch09/T0902.npl -->
```text
SUBR S
INTEGER V
INTEGER POINTER PT:=V
A:=PT
RBUS
```

<!-- file: ch09/T0902.mac -->
```text
V=*;0
PT=*
V
LDA    I      PT
)FILL
)KILL PT V
```

`INTEGER POINTER PT:=V` makes `PT` and gives it the address of `V` as start value: the line `V` after `PT=*`
is that address. `A:=PT` reads **through** the pointer, `LDA I PT` (`I` is the indirect mark): `A` gets the word
`PT` points at, here `V`. This is the opposite of an ordinary variable, which loads its own word.

## Lists of values

A list after `:=` fills an array, and `DATA` puts words into the program without any name:

<!-- file: ch09/T0903.npl -->
```text
SUBR S
INTEGER ARRAY TAB:=(1,2,3)
DATA (44,5)
RBUS
```

<!-- file: ch09/T0903.mac -->
```text
TAB=*
1
2
3
44
5
)FILL
)KILL TAB
```

`TAB` names the first of its three words. The two `DATA` words follow directly, with no name. The numbers 44 and 5 are octal, like all numbers.

## Try it

Declare an array of 20 and read element 7 into `A` with `A:=AR(7)`. What do you see in the MAC text?

**Answer.**

<!-- file: ch09/T0904.npl -->
```text
SUBR S
INTEGER ARRAY AR(20)
A:=AR(7)
RBUS
```

<!-- file: ch09/T0904.mac -->
```text
AR=*
*20/
SAX           7
LDA ,X I     (AR
)FILL
)KILL AR
```

`SAX 7` puts the index in `X`, and `LDA ,X I (AR` reads the element. The array takes `*20/` words: 20 in octal, which is
sixteen, because the size is a number like any other.
