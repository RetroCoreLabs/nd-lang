# 8. Routines

## What you will learn

- how one routine calls another with `CALL`;
- how to hand it variables;
- entry points other than the first line, and `EXIT`;
- `GO FAR`, a jump to a routine that is not in this file.

## CALL

A routine is `SUBR name ... RBUS`. Its entry is a label (chapter 1): `OTHER: A:=1`. `CALL name` runs the routine
at that label, and the routine goes back with `EXIT`.

<!-- file: ch08/T0801.npl -->
```text
SUBR S
S: CALL OTHER
EXIT
RBUS
SUBR OTHER
OTHER: A:=1
EXIT
RBUS
```

<!-- file: ch08/T0801.mac -->
```text
              S=*
JPL    I     (OTHER
EXIT
)FILL
              OTHER=*
SAA           1
EXIT
)FILL
```

`CALL OTHER` becomes `JPL I (OTHER`: "transfer P to L and jump" (ND-100 Reference Manual): the return address goes into the link register `L`, and the program jumps to `OTHER`. The `(OTHER` is a literal
holding the address of `OTHER`, and the `I` means "through that word". Each routine ends with `EXIT`, which copies
`L` back into `P`. The second routine writes its code straight after the first (`OTHER=*` is its entry label), so
one NPL file is one stream of MAC text.

## Handing over variables

Names in parentheses after the entry are **parameters**. The compiler lays them out as words right after the
call:

<!-- file: ch08/T0802.npl -->
```text
SUBR S
INTEGER V,W
S: CALL OTHER (V,W)
EXIT
RBUS
```

<!-- file: ch08/T0802.mac -->
```text
V=*;0
W=*;0
              S=*
JPL    I     (OTHER
              V
W
EXIT
)FILL
)KILL V W
```

After `JPL I (OTHER` come the addresses of `V` and `W`. Each parameter word holds the address of a variable, and the
words lie behind the call (manual 3.2.5). (In the MAC text the first parameter line is indented and the next one is
not; that is only how the compiler lays out its lines.)

## More than one entry, and EXIT

`SUBR S,E2` gives the routine two entry points: the first at the start, `E2` where a label `E2:` stands.

<!-- file: ch08/T0803.npl -->
```text
SUBR S,E2
S: A:=1
EXIT
E2: A:=2
EXIT
RBUS
```

<!-- file: ch08/T0803.mac -->
```text
              S=*
SAA           1
EXIT
              E2=*
SAA           2
EXIT
)FILL
```

`EXIT` is the return from the routine. Code after it, up to the label `E2`, is reached only by calling the
entry `E2`. Both entries have their label in the MAC text: `S=*` and `E2=*`.

## A jump to another file: GO FAR

`GO FAR name` jumps to an entry that is defined somewhere else. The name is not known here, so the compiler
takes it as an external entry:

<!-- file: ch08/T0804.npl -->
```text
SUBR S
S: GO FAR OTHER
RBUS
```

<!-- file: ch08/T0804.mac -->
```text
              S=*
JMP    I     (OTHER
)FILL

)KILL OTHER
```

`JMP I (OTHER` jumps through a literal that holds the address of `OTHER`. A plain `GO label` is a `JMP label`; `GO FAR label` is
`JMP I (label` (manual 3.2.5). `OTHER` is not defined in this file, and the compiler lists it in `)KILL OTHER`.

## Try it

Put two routines in a file where the first calls the second with two variables, then add a third routine
that the first calls too. Compare how each `JPL` is written.

**Answer.**

<!-- file: ch08/T0805.npl -->
```text
SUBR S
INTEGER V,W
S: CALL OTHER (V,W)
CALL THIRD
EXIT
RBUS
```

<!-- file: ch08/T0805.mac -->
```text
V=*;0
W=*;0
              S=*
JPL    I     (OTHER
              V
W
JPL    I     (THIRD
EXIT
)FILL
)KILL V W
```

Both calls are `JPL I (name`. The call with parameters is followed by the two parameter words (`V`, `W`); the call
without parameters has nothing after it. (`OTHER` and `THIRD` are not defined in this file, so only the calls show.)
