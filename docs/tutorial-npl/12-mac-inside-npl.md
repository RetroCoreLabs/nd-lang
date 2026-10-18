# 12. MAC inside NPL

## What you will learn

- how to write one line of MAC in the middle of NPL;
- how to write a block of MAC lines;
- why real NPL programs do this all the time.

## Why

NPL does not have a word for every ND-100 instruction. Where it has none, or where the programmer wants
exactly one instruction, MAC is written straight into the program. In the real SINTRAN sources this is
everywhere: 2813 lines start with `*` in the 45 SINTRAN source files of the first source set
(`SINTRAN/NPL-SOURCE/NPL/` of the NDInsight repository; `docs/npl/language.md` has the counts).

## One line: the star

A statement that starts with `*` is copied to the MAC text with the star taken off. The compiler does not
look at it:

<!-- file: ch12/T1201.npl -->
```text
SUBR S
A:=1
*LDT 5
A:=2
RBUS
```

<!-- file: ch12/T1201.mac -->
```text
SAA           1
LDT 5
SAA           2
)FILL
```

`*LDT 5` became the line `LDT 5` between the two NPL statements. The NPL compiler does not check the line (manual 7.3).

## A block: @MAC

`@MAC` starts a block of raw MAC text and a line with only `@` ends it:

<!-- file: ch12/T1202.npl -->
```text
SUBR S
A:=1
@MAC
  LDT 5
@
A:=2
RBUS
```

<!-- file: ch12/T1202.mac -->
```text
SAA           1
  LDT 5
SAA           2
)FILL
```

The lines between are copied as they stand, with their leading blanks. The block above is one line, `LDT 5`.

## What to watch for

- NPL does not know what the MAC lines do. If a MAC line changes `A` and the next NPL statement counts on
  the old value, the program is wrong and nobody warns you.
- The MAC text of a unit ends up in one stream: your lines are in the order you wrote them, between the code
  the compiler writes for the NPL statements around them.

## Try it

Write `*LDA 5` and `A:=5` in a row and compare the MAC text. Both load something into `A`; are the
instructions the same?

**Answer.**

<!-- file: ch12/T1203.npl -->
```text
SUBR S
*LDA 5
A:=5
RBUS
```

<!-- file: ch12/T1203.mac -->
```text
LDA 5
SAA           5
)FILL
```

No. `*LDA 5` is the MAC instruction `LDA 5`: load `A` from the memory word at address 5. `A:=5` is `SAA 5`: put the number 5
in `A`.
