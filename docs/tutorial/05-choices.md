# 5. Choices

## What you will learn

- the type BOOLEAN, for true and false;
- the operators that compare (`><` is "not equal");
- `AND`, `OR`, `XOR` and `NOT`;
- `IF` ... `ELSIF` ... `ELSE` ... `ENDIF`;
- `IN`, for "is it one of these";
- `CASE` ... `INCASE` ... `ENDCASE`.

## The idea

A **BOOLEAN** data-element holds one of two values, `TRUE` or `FALSE` (RM 3.4). You get such
a value when you compare two things:

| Operator | Meaning |
|---|---|
| `=` | equal |
| `><` | not equal |
| `<` `>` | less than, greater than |
| `<=` `>=` | less than or equal, greater than or equal |

(RM 5.4.) Note `><` for "not equal". PLANC has no `<>`, no `!=`, and no `=<`.

The comparing operators are weaker than the arithmetic ones, and `NOT`, `AND`, `OR` are
weaker still (RM 5.3):

| Operator | Strength |
|---|---|
| arithmetic (`+`, `*`, ...) | 8 and up |
| `=` `><` `<` `>` `<=` `>=` | 6 |
| `IN` | 5 |
| `NOT` | 4 |
| `AND` | 3 |
| `OR` `XOR` | 2 |
| `=:` | 1 |

So `a < b AND b < 9` needs no parentheses, and `AND` is done before `OR`.

<!-- file: ch05/T0501.PLNC -->
```text
MODULE truth
INTEGER ARRAY : stack(0:300)
INTEGER : a := 3, b := 4
BOOLEAN : yes, no, t
PROGRAM : main
  INISTACK stack
  TRUE =: yes ; FALSE =: no
  OUTPUT(1,'A','a < b       ') ; a < b =: t   ; OUTPUT(1,'L',t)
  OUTPUT(1,'A','$a > b       ') ; a > b =: t   ; OUTPUT(1,'L',t)
  OUTPUT(1,'A','$a = b       ') ; a = b =: t   ; OUTPUT(1,'L',t)
  OUTPUT(1,'A','$a >< b      ') ; a >< b =: t  ; OUTPUT(1,'L',t)
  OUTPUT(1,'A','$a <= 3      ') ; a <= 3 =: t  ; OUTPUT(1,'L',t)
  OUTPUT(1,'A','$a >= 4      ') ; a >= 4 =: t  ; OUTPUT(1,'L',t)
  OUTPUT(1,'A','$yes AND no  ') ; OUTPUT(1,'L',yes AND no)
  OUTPUT(1,'A','$yes OR no   ') ; OUTPUT(1,'L',yes OR no)
  OUTPUT(1,'A','$yes XOR yes ') ; OUTPUT(1,'L',yes XOR yes)
  OUTPUT(1,'A','$NOT yes     ') ; OUTPUT(1,'L',NOT yes)
  OUTPUT(1,'A','$a<b AND b<9 ') ; OUTPUT(1,'L',a < b AND b < 9)
  OUTPUT(1,'A','$no OR yes AND no ') ; OUTPUT(1,'L',no OR yes AND no)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch05/T0501.out -->
```text
a < b       T
a > b       F
a = b       F
a >< b      T
a <= 3      T
a >= 4      F
yes AND no  F
yes OR no   T
yes XOR yes F
NOT yes     F
a<b AND b<9 T
no OR yes AND no F
```

The format `'L'` prints a BOOLEAN as `T` or `F`. The last line shows that `AND` goes first:
`no OR yes AND no` is `no OR (yes AND no)`.

## IF

```text
IF condition THEN
  statements
ELSIF condition THEN
  statements
ELSE
  statements
ENDIF
```

`ELSIF` may come any number of times, also not at all. `ELSE` is optional. `ENDIF` is always
needed (RM 6.2).

<!-- file: ch05/T0502.PLNC -->
```text
MODULE choose
INTEGER ARRAY : stack(0:300)
INTEGER : temp
PROGRAM : main
  INISTACK stack
  17 =: temp
  IF temp < 0 THEN
    OUTPUT(1,'A','frost$')
  ELSIF temp < 15 THEN
    OUTPUT(1,'A','cold$')
  ELSIF temp < 25 THEN
    OUTPUT(1,'A','fine$')
  ELSE
    OUTPUT(1,'A','hot$')
  ENDIF
  IF temp >< 17 THEN
    OUTPUT(1,'A','not seventeen$')
  ENDIF
  IF temp > 10 AND temp < 20 THEN OUTPUT(1,'A','between ten and twenty$') ENDIF
ENDROUTINE
ENDMODULE
```

<!-- file: ch05/T0502.out -->
```text
fine
between ten and twenty
```

The conditions are tried from the top. The first one that is true has its statements run,
and the rest are skipped. A whole `IF` may stand on one line, as the last one does: no `;` is
needed after `THEN` or before `ENDIF`.

## What to notice

### The messages for a wrong IF

Each of these five lines has one mistake:

<!-- file: ch05/T0503.PLNC -->
```text
MODULE wrongif
INTEGER ARRAY : stack(0:300)
INTEGER : n := 5
PROGRAM : main
  INISTACK stack
  IF n <> 5 THEN OUTPUT(1,'A','a$') ENDIF
  IF n =< 5 THEN OUTPUT(1,'A','b$') ENDIF
  IF n THEN OUTPUT(1,'A','c$') ENDIF
  IF n = 5 OUTPUT(1,'A','d$') ENDIF
  IF n = 5 THEN OUTPUT(1,'A','e$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch05/T0503.diag -->
```text
      6/MAIN  *** ERROR   - INVALID CONDITIONAL EXPRESSION "N"
      6/MAIN  *** ERROR   - EXPECTS "THEN" ILLEGAL SYNTAX "<>"
      6/MAIN  *** ERROR   - ILLEGAL SYNTAX "<>"
      6/MAIN  *** ERROR   - EXPECTS "ENDIF" ILLEGAL SYNTAX "THEN"
      6/MAIN  *** ERROR   - ILLEGAL SYNTAX "THEN"
      7/MAIN  *** ERROR   - INVALID CONDITIONAL EXPRESSION "N"
      7/MAIN  *** ERROR   - EXPECTS "THEN" ILLEGAL SYNTAX "=<"
      7/MAIN  *** ERROR   - ILLEGAL SYNTAX "=<"
      7/MAIN  *** ERROR   - EXPECTS "ENDIF" ILLEGAL SYNTAX "THEN"
      7/MAIN  *** ERROR   - ILLEGAL SYNTAX "THEN"
      8/MAIN  *** ERROR   - INVALID CONDITIONAL EXPRESSION "N"
      9/MAIN  *** ERROR   - ILLEGAL DATA TYPE "OUTPUT"
      9/MAIN  *** ERROR   - EXPECTS "THEN" ILLEGAL SYNTAX "ENDIF"
     11/MAIN  *** ERROR   - MISSING KEYWORD, ENDIF/ENDCASE/ENDFOR/ENDDO OR ENDON
     13 LINES COMPILED.      14 DIAGNOSTICS.
```

- Lines 6 and 7: `<>` and `=<` are not operators. One wrong operator gives five messages. The
  first, `INVALID CONDITIONAL EXPRESSION "N"`, is misleading: the compiler read as far as `n`
  and took *that* for the whole condition.
- Line 8: `IF n THEN`. A number is not a condition. In PLANC only a BOOLEAN is true or false.
  Write `IF n >< 0 THEN`.
- Line 9: `THEN` is missing. The first message is about `OUTPUT`: a routine name written
  after a value is read as a call that takes that value in (chapter 10 explains such calls).
- Line 10: `ENDIF` is missing. The message comes on line 11, at `ENDROUTINE`, where the
  compiler found out.

### BOOLEAN and INTEGER do not mix

<!-- file: ch05/T0509.PLNC -->
```text
MODULE mixed
INTEGER ARRAY : stack(0:300)
INTEGER : a := 6, n
BOOLEAN : t := TRUE
PROGRAM : main
  INISTACK stack
  a > 3 =: n
  1 =: t
  IF t AND a THEN OUTPUT(1,'A','x$') ENDIF
  IF t = 1 THEN OUTPUT(1,'A','y$') ENDIF
ENDROUTINE
ENDMODULE
```

<!-- file: ch05/T0509.diag -->
```text
      7/MAIN  *** ERROR   - ILLEGAL DATA TYPE "N"
      8/MAIN  *** ERROR   - ILLEGAL DATA TYPE "T"
      9/MAIN  *** ERROR   - ILLEGAL DATA TYPE "AND"
     10/MAIN  *** ERROR   - ILLEGAL DATA TYPE "="
     13 LINES COMPILED.       4 DIAGNOSTICS.
```

A comparison cannot be stored in an INTEGER. A number cannot be stored in a BOOLEAN. `AND`
will not take one of each. `t = 1` cannot be compared. The message names the place or the
operator that got the wrong kind of value (`docs/measurements/types-2026-10-12.md`, sections 4
and 5).

### AND, OR and NOT also work on whole numbers

Between two INTEGERs they work on each bit by itself (RM 5.3):

<!-- file: ch05/T0513.PLNC -->
```text
MODULE bitwise
INTEGER ARRAY : stack(0:300)
INTEGER : a := 6, b := 3
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','6 AND 3 ') ; OUTPUT(1,'I4',a AND b)
  OUTPUT(1,'A','$6 OR 3  ') ; OUTPUT(1,'I4',a OR b)
  OUTPUT(1,'A','$6 XOR 3 ') ; OUTPUT(1,'I4',a XOR b)
  OUTPUT(1,'A','$NOT 0   ') ; OUTPUT(1,'I4',NOT 0)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch05/T0513.out -->
```text
6 AND 3    2
6 OR 3     7
6 XOR 3    5
NOT 0     -1
```

6 is `110` in bits and 3 is `011`. `NOT 0` turns all 32 bits on, which is the number -1.

That program was first written with the name `MODULE bits`. This is what the compiler said:

<!-- file: ch05/T0508.PLNC -->
```text
MODULE bits
INTEGER ARRAY : stack(0:300)
INTEGER : a := 6, b := 3
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','6 AND 3 ') ; OUTPUT(1,'I4',a AND b)
  OUTPUT(1,'A','$6 OR 3  ') ; OUTPUT(1,'I4',a OR b)
  OUTPUT(1,'A','$6 XOR 3 ') ; OUTPUT(1,'I4',a XOR b)
  OUTPUT(1,'A','$NOT 0   ') ; OUTPUT(1,'I4',NOT 0)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch05/T0508.diag -->
```text
      1  *** ERROR   - IDENTIFIER ALREADY SPECIFIED/DECLARED "BITS"
     12  *** ERROR   - MISPLACED STATEMENT "ENDMODULE"
```

`BITS` is the name of a type that is built into the language (RM 3.12.3), and a module may
not take a name that is in use. The compiler also gave up without its last line. Module names
live in the same pot as all other names.

### The right-hand side may be skipped

When the left side of `OR` is true, the answer is known. The real compiler then does not
work out the right side at all - and a store that stands there does not happen. The same goes
for `AND` with a false left side:

<!-- file: ch05/T0510.PLNC -->
```text
MODULE skipped
INTEGER ARRAY : stack(0:300)
INTEGER : a := 1, c := 0, d := 0
PROGRAM : main
  INISTACK stack
  IF a = 1 OR (5 =: c) > 3 THEN OUTPUT(1,'A','first test: yes$') ENDIF
  OUTPUT(1,'A','c is ') ; OUTPUT(1,'I2',c) ; OUTPUT(1,'A','$')
  IF a = 2 AND (5 =: d) > 3 THEN OUTPUT(1,'A','second test: yes$') ENDIF
  OUTPUT(1,'A','d is ') ; OUTPUT(1,'I2',d) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch05/T0510.out -->
```text
first test: yes
c is  0
d is  0
```

Neither `c` nor `d` got its 5. The manual says this may happen (RM 5.3). Do not hide a store
or a routine call with a job to do on the right-hand side of `AND` or `OR`.

## IN: is it one of these?

`value IN list` is true when the value is in the list. The list may hold single values and
ranges `low:high` (RM 5.4):

<!-- file: ch05/T0507.PLNC -->
```text
MODULE member
INTEGER ARRAY : stack(0:300)
INTEGER : n
PROGRAM : main
  INISTACK stack
  FOR n IN 1:10 DO
    OUTPUT(1,'I3',n)
    IF n IN (2, 3, 5, 7) THEN OUTPUT(1,'A',' prime') ENDIF
    IF n IN 4:6 THEN OUTPUT(1,'A',' middle') ENDIF
    IF n IN (1, 8:10) THEN OUTPUT(1,'A',' edge') ENDIF
    OUTPUT(1,'A','$')
  ENDFOR
ENDROUTINE
ENDMODULE
```

<!-- file: ch05/T0507.out -->
```text
  1 edge
  2 prime
  3 prime
  4 middle
  5 prime middle
  6 middle
  7 prime
  8 edge
  9 edge
 10 edge
```

Put a list with commas in parentheses. (`FOR` is the subject of the next chapter. Here it
just runs the lines down to `ENDFOR` for `n` = 1, 2, ... 10.)

## CASE

`CASE` picks one group of statements by a value (RM 6.3):

<!-- file: ch05/T0512.PLNC -->
```text
MODULE cases3
INTEGER ARRAY : stack(0:300)
INTEGER RANGE (0:9) : digit
PROGRAM : main
  INISTACK stack
  FOR digit IN 0:9 DO
    OUTPUT(1,'I2',digit)
    CASE digit
    INCASE 0
      OUTPUT(1,'A',' nothing$')
    INCASE 1, 3, 5, 7, 9
      OUTPUT(1,'A',' odd$')
    INCASE 2, 4
      OUTPUT(1,'A',' two or four$')
    ELSE
      OUTPUT(1,'A',' something else$')
    ENDCASE
  ENDFOR
ENDROUTINE
ENDMODULE
```

<!-- file: ch05/T0512.out -->
```text
 0 nothing
 1 odd
 2 two or four
 3 odd
 4 two or four
 5 odd
 6 something else
 7 odd
 8 something else
 9 odd
```

- After `INCASE` comes a list of values. A range `2:4` is allowed too.
- Only one group runs. There is no "fall through" to the next group and no `break`.
- `ELSE` takes every value that no `INCASE` names.

Without `ELSE`, a value that no `INCASE` names runs no group at all. Here 2 and 4 are not
named:

<!-- file: ch05/T0505.PLNC -->
```text
MODULE cases2
INTEGER ARRAY : stack(0:300)
INTEGER RANGE (0:5) : digit
PROGRAM : main
  INISTACK stack
  FOR digit IN 0:5 DO
    OUTPUT(1,'I2',digit)
    CASE digit
    INCASE 0
      OUTPUT(1,'A',' nothing')
    INCASE 1, 3, 5
      OUTPUT(1,'A',' odd')
    ENDCASE
    OUTPUT(1,'A','$')
  ENDFOR
ENDROUTINE
ENDMODULE
```

<!-- file: ch05/T0505.out -->
```text
 0 nothing
 1 odd
 2
 3 odd
 4
 5 odd
```

### A value may be named only once

<!-- file: ch05/T0504.PLNC -->
```text
MODULE cases
INTEGER ARRAY : stack(0:300)
INTEGER RANGE (0:9) : digit
PROGRAM : main
  INISTACK stack
  FOR digit IN 0:9 DO
    OUTPUT(1,'I2',digit)
    CASE digit
    INCASE 0
      OUTPUT(1,'A',' nothing$')
    INCASE 1, 3, 5, 7, 9
      OUTPUT(1,'A',' odd$')
    INCASE 2:4
      OUTPUT(1,'A',' two or four$')
    ELSE
      OUTPUT(1,'A',' something else$')
    ENDCASE
  ENDFOR
ENDROUTINE
ENDMODULE
```

<!-- file: ch05/T0504.diag -->
```text
     13/MAIN  *** ERROR   - INCASE CONTAINS INVALID VALUE
     13/MAIN  *** ERROR   - EXPECTS "ENDFOR" ILLEGAL SYNTAX ""
     13/MAIN  *** WARNING - EXPRESSION DOES NOT STORE A VALUE
     15/MAIN  *** ERROR   - ILLEGAL SYNTAX "ELSE"
     17/MAIN  *** ERROR   - ILLEGAL SYNTAX "ENDCASE"
     18/MAIN  *** ERROR   - ILLEGAL SYNTAX "ENDFOR"
     21 LINES COMPILED.       6 DIAGNOSTICS.
```

`INCASE 2:4` holds the 3 that `INCASE 1, 3, 5, 7, 9` already has. After this error the
compiler gives the whole `CASE` up, so its `ELSE` and `ENDCASE` become errors as well
(`docs/measurements/types-2026-10-12.md`, section 2).

### The value must be small - and a plain INTEGER is not

`digit` above is declared `INTEGER RANGE (0:9)`: a whole number that only takes the values 0
to 9. Chapter 7 explains the declaration. It is there for a reason. Watch what happens with a
plain INTEGER:

<!-- file: ch05/T0506.PLNC -->
```text
MODULE caseint
INTEGER ARRAY : stack(0:300)
INTEGER : n
PROGRAM : main
  INISTACK stack
  2 =: n
  CASE n
  INCASE 1
    OUTPUT(1,'A','one$')
  INCASE 2
    OUTPUT(1,'A','two$')
  ELSE
    OUTPUT(1,'A','many$')
  ENDCASE
ENDROUTINE
ENDMODULE
```

<!-- file: ch05/T0506.diag -->
```text
      7/MAIN  *** WARNING - OUT OF RANGE
     17 LINES COMPILED.       1 DIAGNOSTICS.
```

The value a `CASE` chooses by must be of a type that starts at 0 or 1 and ends at 255 or
below (RM 6.3 says 0 to 255; the measured rule is in `docs/measurements/types-2026-10-12.md`,
section 2). It is "only" a warning, but the code the compiler makes jumps through a table
with the value as index, and a negative value lands in front of the table
(`docs/measurements/backend-2026-10-11.md`, 1.10). Give the `CASE` a value with a range.

## Try it yourself

1. Is a year a leap year? Every fourth year is, but not the full hundreds, except every
   fourth hundred. Try 1900, 1984, 1987 and 2000.

<!-- file: ch05/T0511.PLNC -->
```text
MODULE leap
% Exercise: is a year a leap year?
INTEGER ARRAY : stack(0:300)
INTEGER : year
BOOLEAN : leap
PROGRAM : main
  INISTACK stack
  FOR year IN 1900, 1984, 1987, 2000 DO
    year MOD 4 = 0 AND year MOD 100 >< 0 OR year MOD 400 = 0 =: leap
    OUTPUT(1,'I5',year)
    IF leap THEN
      OUTPUT(1,'A',' is a leap year$')
    ELSE
      OUTPUT(1,'A',' is not a leap year$')
    ENDIF
  ENDFOR
ENDROUTINE
ENDMODULE
```

<!-- file: ch05/T0511.out -->
```text
 1900 is not a leap year
 1984 is a leap year
 1987 is not a leap year
 2000 is a leap year
```

   The long line needs no parentheses: `MOD` first, then `=` and `><`, then `AND`, then `OR`,
   and the store last.

2. Write the temperature program with a `CASE` on the tens of the temperature instead of the
   `IF`. What type must the value have?

<!-- file: ch05/T0514.PLNC -->
```text
MODULE tens
% Exercise: the temperature program with CASE. The CASE needs a value with a
% small range, so the tens are stored in such a data-element first.
INTEGER ARRAY : stack(0:300)
INTEGER : temp
INTEGER RANGE (0:9) : tens
PROGRAM : main
  INISTACK stack
  FOR temp IN 3, 12, 17, 31 DO
    OUTPUT(1,'I3',temp)
    temp / 10 =: tens
    CASE tens
    INCASE 0
      OUTPUT(1,'A',' cold$')
    INCASE 1
      OUTPUT(1,'A',' fine$')
    ELSE
      OUTPUT(1,'A',' hot$')
    ENDCASE
  ENDFOR
ENDROUTINE
ENDMODULE
```

<!-- file: ch05/T0514.out -->
```text
  3 cold
 12 fine
 17 fine
 31 hot
```

   `CASE temp / 10` would get the warning `OUT OF RANGE`, because `temp / 10` is a plain
   INTEGER (`docs/measurements/types-2026-10-12.md`, section 2: `x + 1`).
