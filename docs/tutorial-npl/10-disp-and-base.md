# 10. Fields and static variables: DISP and BASE

## What you will learn

- how to name the fields of a record in memory with `DISP`;
- how to read a field through a register with `X.name`;
- how static variables are grouped with `BASE`.

## DISP: names that are distances

Operating system code works on tables and records that already exist in memory. `DISP` gives names to
**distances** from the start of such a record. It reserves no memory: it only makes names.

<!-- file: ch10/T1001.npl -->
```text
SUBR S
DISP -6; INTEGER DV; INTEGER DW; PSID
A:=X.DW
RBUS
```

<!-- file: ch10/T1001.mac -->
```text
DV=177772
DW=177773
LDA ,X        DW
)FILL
)KILL DV DW
```

`DISP -6` sets the first distance to -6. Each field takes the next distance after the size of the one before:
`DV` is -6 and `DW` is -5 (`177772` and `177773` in the MAC text, in 16-bit octal). `PSID` ends the list.

To read a field you say which record you mean by putting its address in a register, and write the register,
a period and the field name: `A:=X.DW`. The compiler writes `LDA ,X DW`, a load from the address in `X` plus
the distance `DW`. In a longer chain like `A.NEXT.D3`, the thing before the first period goes into `X`, every name between
periods is an `LDX name,X`, and the last name is the load of `A` (manual 3.2.4).

## BASE: static variables

Variables declared between `BASE` and `ESAB` are **static** and are reached through the `B` register.

<!-- file: ch10/T1002.npl -->
```text
BASE B1
INTEGER K1,K2
ESAB
SUBR S
A:=K1
RBUS
```

<!-- file: ch10/T1002.mac -->
```text
B1=*200
K1=*;0
K2=*;0
LDA     ,B    K1-B1
)FILL
```

`B1=*200` is the line that names the group (`docs/npl/language.md` section 2 has the rule for `BASE`). `ESAB` ends
the group, as `PSID` ends a `DISP` list. `K1` and `K2` are words after it. `A:=K1` is `LDA ,B K1-B1`: a load
from the address in `B` plus the distance of `K1` from the start.

## Where a variable is declared decides how it is reached

| Declared | Reached as | Example |
|---|---|---|
| inside `SUBR` | direct | `LDA V` |
| outside every `SUBR` | through a literal, indirect | `LDA I (K` |
| in `BASE` | `,B` relative | `LDA ,B K1-B1` |
| in `DISP` | `,X` relative | `LDA ,X DW` |

(The second row is the probe `D14-GLOBAL-INT` of the compiler tests; the others are the examples of this and earlier chapters.)

## Try it

Declare `INTEGER G` before the `SUBR` and read it with `A:=G`. Compare the MAC line with `A:=V` for a
variable inside the routine.

**Answer.**

<!-- file: ch10/T1003.npl -->
```text
INTEGER G
SUBR S
INTEGER V
A:=G
A:=V
RBUS
```

<!-- file: ch10/T1003.mac -->
```text
G=*;0
V=*;0
LDA    I     (G
LDA           V
)FILL
)KILL V
```

The global `G` is read through a literal, `LDA I (G`; the variable `V` inside the routine is read directly, `LDA V`.
Also, `)KILL` removes only `V` at the end of the routine; `G` stays.
