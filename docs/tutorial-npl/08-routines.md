# 8. Routines

## What you will learn

- how one routine calls another with `CALL`;
- how to hand it variables;
- entry points other than the first line, and `EXIT`;
- `GO FAR`, a jump to a routine that is not in this file.

## CALL

A routine is `SUBR name ... RBUS`. `CALL name` runs another routine and comes back when that routine
returns.

<!-- file: ch08/T0801.npl -->
```text
SUBR S
CALL OTHER
RBUS
SUBR OTHER
A:=1
RBUS
```

<!-- file: ch08/T0801.mac -->
```text
JPL    I     (OTHER
)FILL
SAA           1
)FILL
```

`CALL OTHER` becomes `JPL I (OTHER`: jump and link to the entry `OTHER`. The `(OTHER` is a literal holding the address of `OTHER`, and the `I` means "through that
word". The second routine writes its code straight after the first, so one NPL file is one stream of MAC text.

## Handing over variables

Names in brackets after the entry are **parameters**. The compiler lays them out as words right after the
call:

<!-- file: ch08/T0802.npl -->
```text
SUBR S
INTEGER V,W
CALL OTHER (V,W)
RBUS
```

<!-- file: ch08/T0802.mac -->
```text
V=*;0
W=*;0
JPL    I     (OTHER
              V
W
)FILL
)KILL V W
```

After `JPL I (OTHER` come the addresses of `V` and `W`. Each parameter word holds the address of a variable, and the
words lie behind the call (manual 3.2.5).

## More than one entry, and EXIT

`SUBR S,E2` gives the routine two entry points: the first at the start, `E2` where a label `E2:` stands.

<!-- file: ch08/T0803.npl -->
```text
SUBR S,E2
A:=1
EXIT
E2: A:=2
RBUS
```

<!-- file: ch08/T0803.mac -->
```text
SAA           1
EXIT
              E2=*
SAA           2
)FILL
```

`EXIT` is the return from the routine. Code after it, up to the label `E2`, is reached only by calling the
entry `E2`.

## A jump to another file: GO FAR

`GO FAR name` jumps to an entry that is defined somewhere else. The name is not known here, so the compiler
takes it as an external entry:

<!-- file: ch08/T0804.npl -->
```text
SUBR S
GO FAR OTHER
RBUS
```

<!-- file: ch08/T0804.mac -->
```text
JMP    I     (OTHER
)FILL

)KILL OTHER
```

`JMP I (OTHER` jumps through a literal that holds the address of `OTHER`. `FAR` makes the jump go through
the literal, so it reaches a place far away (manual 3.2.5).

## Try it

Put two routines in a file where the first calls the second with two variables, then add a third routine
that the first calls too. Compare how each `JPL` is written.
