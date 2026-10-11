# 7. The sizes of things

## What you will learn

- whole numbers of 1, 2 and 4 bytes, and `BYTE`;
- `INTEGER RANGE`, a whole number with a lowest and a highest value;
- what a narrow type does to arithmetic - the part of PLANC with the most surprises;
- `CONSTANT`, for values that never change;
- `ENUMERATION`, for a value that is one of a list of names;
- `TYPE`, to give a type a name of your own.

## The idea

A systems language must let you say how much room a value takes, because the tables of an
operating system and the registers of a device have fixed layouts. PLANC has three sizes of
whole number (RM 3.2):

| Type | Bytes | Values |
|---|---|---|
| `INTEGER1` | 1 | -128 to 127 |
| `INTEGER2` | 2 | -32768 to 32767 |
| `INTEGER4` | 4 | -2147483648 to 2147483647 |

Plain `INTEGER` is one of these, chosen by the machine. On the ND-500 it has 32 bits. On the
ND-100 it has 16 (`docs/be-nd100/nd100-vs-nd500.md`, 3.1), so a program that is meant for
both must not assume either.

`SIZE(x)` gives the number of bytes of a data-element or a type (RM 3.17).

<!-- file: ch07/T0701.PLNC -->
```text
MODULE sizes
INTEGER ARRAY : stack(0:300)
INTEGER1 : one
INTEGER2 : two
INTEGER4 : four
INTEGER  : plain
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','bytes: INTEGER1') ; OUTPUT(1,'I2',SIZE(one))
  OUTPUT(1,'A','  INTEGER2')      ; OUTPUT(1,'I2',SIZE(two))
  OUTPUT(1,'A','  INTEGER4')      ; OUTPUT(1,'I2',SIZE(four))
  OUTPUT(1,'A','  INTEGER')       ; OUTPUT(1,'I2',SIZE(plain))
  127 =: one ; 32767 =: two ; 2147483647 =: four
  OUTPUT(1,'A','$largest: ') ; OUTPUT(1,'I4',one) ; OUTPUT(1,'I6',two) ; OUTPUT(1,'I11',four)
  300 =: one ; 70000 =: two
  OUTPUT(1,'A','$300 in an INTEGER1:  ') ; OUTPUT(1,'I6',one)
  OUTPUT(1,'A','$70000 in an INTEGER2:') ; OUTPUT(1,'I6',two)
  200 =: one
  OUTPUT(1,'A','$200 in an INTEGER1:  ') ; OUTPUT(1,'I6',one)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch07/T0701.out -->
```text
bytes: INTEGER1 1  INTEGER2 2  INTEGER4 4  INTEGER 4
largest:  127 32767 2147483647
300 in an INTEGER1:      44
70000 in an INTEGER2:  4464
200 in an INTEGER1:     -56
```

**A value that does not fit is cut, and nobody tells you.** 300 in an `INTEGER1` becomes 44:
the low 8 bits of 300. 70000 in an `INTEGER2` becomes 4464. 200 in an `INTEGER1` becomes -56,
because the top bit of a byte with a sign means "negative". The manual says so in one line:
"no runtime error indication will be given" (RM 5.1).

## INTEGER RANGE and BYTE

You can also say which values you need and let the compiler choose the size (RM 3.11.1):

```text
INTEGER RANGE (0:9) : digit
```

`BYTE` is a ready-made name for `INTEGER RANGE (0:255)` (RM 3.12.1).

<!-- file: ch07/T0703.PLNC -->
```text
MODULE ranges
INTEGER ARRAY : stack(0:300)
INTEGER RANGE (0:9)        : digit
INTEGER RANGE (0:255)      : small
INTEGER RANGE (0:65535)    : medium
INTEGER RANGE (-100:100)   : signed
INTEGER RANGE (-10:990000) : large
BYTE : ch
INTEGER : w
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','bytes: (0:9)') ; OUTPUT(1,'I2',SIZE(digit))
  OUTPUT(1,'A','  (0:255)')    ; OUTPUT(1,'I2',SIZE(small))
  OUTPUT(1,'A','  (0:65535)')  ; OUTPUT(1,'I2',SIZE(medium))
  OUTPUT(1,'A','  (-100:100)') ; OUTPUT(1,'I2',SIZE(signed))
  OUTPUT(1,'A','  (-10:990000)') ; OUTPUT(1,'I2',SIZE(large))
  OUTPUT(1,'A','  BYTE')       ; OUTPUT(1,'I2',SIZE(ch))
  200 =: small ; 200 =: ch
  OUTPUT(1,'A','$200 in (0:255):') ; OUTPUT(1,'I5',small)
  OUTPUT(1,'A','   200 in a BYTE:') ; OUTPUT(1,'I5',ch)
  12 =: digit
  OUTPUT(1,'A','$12 in (0:9):') ; OUTPUT(1,'I5',digit)
  300 =: digit
  OUTPUT(1,'A','   300 in (0:9):') ; OUTPUT(1,'I5',digit)
  255 =: small
  small + 1 =: w
  OUTPUT(1,'A','$255 + 1 worked out in (0:255):') ; OUTPUT(1,'I5',w)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch07/T0703.out -->
```text
bytes: (0:9) 1  (0:255) 1  (0:65535) 2  (-100:100) 1  (-10:990000) 4  BYTE 1
200 in (0:255):  200   200 in a BYTE:  200
12 in (0:9):   12   300 in (0:9):   44
255 + 1 worked out in (0:255):    0
```

- The compiler takes the smallest size that holds the range: 1, 2 or 4 bytes.
- A range from 0 up has **no sign**. `(0:255)` holds 200 in one byte, where `INTEGER1` could
  not.
- **The range is not checked.** `digit` is declared `(0:9)` and takes 12 without a word. The
  range only decides the size. 300 is cut to 44 as before. The manual: no check "beyond what
  the hardware gives" (RM 3.11.1) - and the hardware gives none.

## What to notice: arithmetic in a narrow type

This is where PLANC bites. When both sides of an operator are narrow, the sum is worked out
*in the narrow size*, and the upper bits are lost before the result is stored anywhere:

<!-- file: ch07/T0702.PLNC -->
```text
MODULE narrow
INTEGER ARRAY : stack(0:300)
INTEGER1 : b1
INTEGER2 : h1
INTEGER  : w, hundred
PROGRAM : main
  INISTACK stack
  100 =: b1 ; 100 =: hundred ; 30000 =: h1
  OUTPUT(1,'A','b1 + 100      ') ; b1 + 100 =: w     ; OUTPUT(1,'I8',w)
  OUTPUT(1,'A','$b1 + 1000     ') ; b1 + 1000 =: w    ; OUTPUT(1,'I8',w)
  OUTPUT(1,'A','$b1 + hundred  ') ; b1 + hundred =: w ; OUTPUT(1,'I8',w)
  OUTPUT(1,'A','$b1 * 3        ') ; b1 * 3 =: w       ; OUTPUT(1,'I8',w)
  OUTPUT(1,'A','$b1 ** 2       ') ; b1 ** 2 =: w      ; OUTPUT(1,'I8',w)
  OUTPUT(1,'A','$h1 + h1       ') ; h1 + h1 =: w      ; OUTPUT(1,'I8',w)
  OUTPUT(1,'A','$h1 + 30000    ') ; h1 + 30000 =: w   ; OUTPUT(1,'I8',w)
  OUTPUT(1,'A','$h1 + 100000   ') ; h1 + 100000 =: w  ; OUTPUT(1,'I8',w)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch07/T0702.out -->
```text
b1 + 100           -56
b1 + 1000         1100
b1 + hundred       200
b1 * 3              44
b1 ** 2          10000
h1 + h1          -5536
h1 + 30000       -5536
h1 + 100000     130000
```

`b1` is an `INTEGER1` holding 100, `h1` an `INTEGER2` holding 30000, `w` a full INTEGER.

- `b1 + 100` is -56. The constant 100 fits in a byte, so the compiler adds in one byte, and
  200 does not fit in a byte with a sign. Storing into the wide `w` afterwards does not help.
- `b1 + 1000` is right, 1100: 1000 does not fit in a byte, so the sum is done wider.
- `b1 + hundred` is right, 200: `hundred` is an INTEGER, and the wider side decides.
- `b1 * 3` is 44, the low byte of 300.
- `b1 ** 2` is right, 10000: `**` is always done in the full size.
- `h1 + h1` and `h1 + 30000` are -5536: two bytes are not enough for 60000.

The rule, as it was measured (`docs/measurements/backend-2026-10-11.md`, 1.2 and 1.3): the
operation is done in the size of the wider operand, and **a constant takes the size of the
other operand whenever it fits there**. If the result may be bigger than the narrow type,
make one side wide first, with `CONVERT INTEGER`. Exercise 2 at the end shows it.

### Signed against unsigned

<!-- file: ch07/T0704.PLNC -->
```text
MODULE nosign
INTEGER ARRAY : stack(0:300)
INTEGER RANGE (0:255)    : u
INTEGER RANGE (-100:100) : s
INTEGER1 : b
PROGRAM : main
  INISTACK stack
  200 =: u ; -50 =: s ; 100 =: b
  OUTPUT(1,'A','200 > 100, range against INTEGER1: ') ; OUTPUT(1,'L',u > b)
  OUTPUT(1,'A','$200 > -50, range against range:    ') ; OUTPUT(1,'L',u > s)
  OUTPUT(1,'A','$-50 < 200, the other way round:     ') ; OUTPUT(1,'L',s < u)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch07/T0704.out -->
```text
200 > 100, range against INTEGER1: T
200 > -50, range against range:    F
-50 < 200, the other way round:     F
```

`u` is a range from 0 up, holding 200. `s` can be negative and holds -50. The second and the
third line are both wrong as arithmetic: 200 *is* greater than -50. When one side of a
comparison has no sign, the compiler compares both as numbers without a sign, and -50 read
without a sign is 206 (`docs/measurements/backend-2026-10-11.md`, 1.4). Do not compare a
value that can be negative with a `BYTE` or a range from 0 up.

### The value that was not cut

<!-- file: ch07/T0705.PLNC -->
```text
MODULE remember
INTEGER ARRAY : stack(0:300)
INTEGER : w
INTEGER RANGE (0:255) : u
INTEGER1 : b
PROGRAM : main
  INISTACK stack
  300 =: w
  w =: u                     % 300 does not fit: u gets the low 8 bits, 44
  u =: w                     % ... and w gets u back
  OUTPUT(1,'A','through the range:   ') ; OUTPUT(1,'I5',w)
  OUTPUT(1,'A','   u itself:') ; OUTPUT(1,'I5',u)
  300 =: w
  w =: b
  b =: w
  OUTPUT(1,'A','$through the INTEGER1:') ; OUTPUT(1,'I5',w)
  OUTPUT(1,'A','   b itself:') ; OUTPUT(1,'I5',b)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch07/T0705.out -->
```text
through the range:     300   u itself:   44
through the INTEGER1:   44   b itself:   44
```

300 is stored into the one-byte range `u`, and `u` is stored back into `w`. `u` holds 44, as
it must - yet `w` gets 300. The compiler still had the 300 in a register, "knew" that this
register held `u`, and stored the whole register. Through an `INTEGER1` the same two
statements give 44.

This is a fault of the real PLANC-500 G compiler, not a rule of the language. It is written
up as `BUGS.md` C1, and the new compiler in this repository gives 44 both times, as the
manual says. It is shown here because you may meet it on a real machine.

## CONSTANT

A constant is a name for a value that is fixed when the program is compiled (RM 3.5). It
takes no room in the program.

<!-- file: ch07/T0706.PLNC -->
```text
MODULE consts
CONSTANT maxrows = 24, maxcols = 80, cells = maxrows * maxcols
CONSTANT first, second, third, tenth = 10, eleventh
CONSTANT debug = FALSE
INTEGER ARRAY : stack(0:300)
INTEGER READ : limit := 99
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','cells:') ; OUTPUT(1,'I6',cells)
  OUTPUT(1,'A','$counted:') ; OUTPUT(1,'I3',first) ; OUTPUT(1,'I3',second)
  OUTPUT(1,'I3',third) ; OUTPUT(1,'I3',tenth) ; OUTPUT(1,'I3',eleventh)
  OUTPUT(1,'A','$limit:') ; OUTPUT(1,'I4',limit)
  IF debug THEN OUTPUT(1,'A','$debugging') ENDIF
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch07/T0706.out -->
```text
cells:  1920
counted:  0  1  2 10 11
limit:  99
```

- The sign is `=`, not `:=`, and there is no type word. The type is that of the value.
- A constant may be worked out from earlier ones: `cells = maxrows * maxcols`.
- **A name without a value counts on from the one before.** `first, second, third` are 0, 1,
  2. After `tenth = 10` comes `eleventh` = 11.
- A data-element declared `READ` is the other way to make something fixed: it takes room, it
  has a start value, and it cannot be stored into (RM 3.11.3).

Trying to change either:

<!-- file: ch07/T0707.PLNC -->
```text
MODULE fixed
CONSTANT maxrows = 24
INTEGER ARRAY : stack(0:300)
INTEGER READ : limit := 99
PROGRAM : main
  INISTACK stack
  25 =: maxrows
  100 =: limit
ENDROUTINE
ENDMODULE
```

<!-- file: ch07/T0707.diag -->
```text
      7/MAIN  *** ERROR   - ILLEGAL OPERAND FOR STORE OPERATOR "MAXROWS"
      8/MAIN  *** ERROR   - ILLEGAL DATA TYPE "LIMIT"
     11 LINES COMPILED.       2 DIAGNOSTICS.
```

## ENUMERATION

An enumeration is a type whose values are names that you list (RM 3.6).

<!-- file: ch07/T0708.PLNC -->
```text
MODULE colours
TYPE colour = ENUMERATION (red, amber, green, blue)
INTEGER ARRAY : stack(0:300)
colour : light, c
PROGRAM : main
  INISTACK stack
  amber =: light
  IF light = amber THEN OUTPUT(1,'A','the light is amber$') ENDIF
  IF light > red THEN OUTPUT(1,'A','amber comes after red$') ENDIF
  SUCC light =: light
  IF light = green THEN OUTPUT(1,'A','after amber comes green$') ENDIF
  PRED light =: light
  IF light = amber THEN OUTPUT(1,'A','before green comes amber$') ENDIF
  FOR c IN red:blue DO
    OUTPUT(1,'I2',c CONVERT INTEGER)
    CASE c
    INCASE red         ; OUTPUT(1,'A',' stop$')
    INCASE amber       ; OUTPUT(1,'A',' wait$')
    INCASE green, blue ; OUTPUT(1,'A',' go$')
    ENDCASE
  ENDFOR
  OUTPUT(1,'A','bytes:') ; OUTPUT(1,'I2',SIZE(light)) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch07/T0708.out -->
```text
the light is amber
amber comes after red
after amber comes green
before green comes amber
 0 stop
 1 wait
 2 go
 3 go
bytes: 4
```

- The order of the list is the order of the values: `red < amber < green < blue`.
- `SUCC` gives the next value and `PRED` the one before.
- A range of names works in `FOR` and in `INCASE`.
- An enumeration is a good value for a `CASE`. If the `INCASE` lists do not name every value
  and there is no `ELSE`, the compiler warns.
- To print one, turn it into a number with `CONVERT INTEGER`. The first name is 0.
- On the ND-500 an enumeration takes 4 bytes.

An enumeration is a type of its own. It does not mix with numbers or with other
enumerations:

<!-- file: ch07/T0709.PLNC -->
```text
MODULE colours2
TYPE colour = ENUMERATION (red, amber, green, blue)
TYPE fruit  = ENUMERATION (apple, pear)
INTEGER ARRAY : stack(0:300)
colour : light
fruit : f
INTEGER : n
PROGRAM : main
  INISTACK stack
  1 =: light
  light =: n
  apple =: light
  light + 1 =: light
  OUTPUT(1,'I4',light)
  IF light = apple THEN OUTPUT(1,'A','x$') ENDIF
  CASE light
  INCASE red ; OUTPUT(1,'A','stop$')
  ENDCASE
ENDROUTINE
ENDMODULE
```

<!-- file: ch07/T0709.diag -->
```text
     10/MAIN  *** ERROR   - ILLEGAL DATA TYPE "LIGHT"
     11/MAIN  *** ERROR   - ILLEGAL DATA TYPE "N"
     12/MAIN  *** ERROR   - ILLEGAL DATA TYPE "LIGHT"
     13/MAIN  *** ERROR   - ILLEGAL DATA TYPE "+"
     14/MAIN  *** ERROR   - ILLEGAL DATA TYPE "OUTPUT"
     15/MAIN  *** ERROR   - ILLEGAL DATA TYPE "="
     18/MAIN  *** WARNING - REQUIRE ELSE OR ALL POSSIBLE VALUES USED IN INCASE PARTS
     21 LINES COMPILED.       7 DIAGNOSTICS.
```

Every line from 10 to 15 is refused, and line 18 is the warning for a `CASE` that leaves
values out.

## TYPE

`TYPE` gives a type a name (RM 3.13). It makes no data-element; you then use the name where a
type word stands. `TYPEOF x` means "the same type as `x`" (RM 3.14).

<!-- file: ch07/T0710.PLNC -->
```text
MODULE ownertype
TYPE percent = INTEGER RANGE (0:100)
TYPE counter = INTEGER
INTEGER ARRAY : stack(0:300)
percent : done, left
counter : visits
TYPEOF done : third
PROGRAM : main
  INISTACK stack
  40 =: done
  100 - done =: left
  7 =: visits
  33 =: third
  OUTPUT(1,'I4',done) ; OUTPUT(1,'I4',left) ; OUTPUT(1,'I4',visits) ; OUTPUT(1,'I4',third)
  OUTPUT(1,'A','$bytes:') ; OUTPUT(1,'I2',SIZE(percent)) ; OUTPUT(1,'I2',SIZE(counter))
  OUTPUT(1,'I2',SIZE(third)) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch07/T0710.out -->
```text
  40  60   7  33
bytes: 1 4 1
```

## CONVERT and FORCE

`value CONVERT type` changes a number into another number type. `value FORCE type` takes the
bits as they are and calls them another type; both types must have the same size (RM 5.5).

<!-- file: ch07/T0711.PLNC -->
```text
MODULE changing
INTEGER ARRAY : stack(0:300)
INTEGER : w
INTEGER1 : b
INTEGER2 : h
TYPE colour = ENUMERATION (red, amber, green)
colour : c
PROGRAM : main
  INISTACK stack
  1000 =: w
  w CONVERT INTEGER1 =: b
  w CONVERT INTEGER2 =: h
  OUTPUT(1,'I6',b) ; OUTPUT(1,'I6',h)
  -3 =: b
  b CONVERT INTEGER =: w
  OUTPUT(1,'I6',w)
  green =: c
  c CONVERT INTEGER =: w
  OUTPUT(1,'I6',w)
  1 =: w
  w FORCE colour =: c
  IF c = amber THEN OUTPUT(1,'A','  number 1 is amber') ENDIF
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch07/T0711.out -->
```text
   -24  1000    -3     2  number 1 is amber
```

1000 as an `INTEGER1` is -24 (cut again). -3 widens to -3. `green` is number 2. And the
number 1, forced into a `colour`, is `amber`.

## Try it yourself

1. Name the days of the week. For each, print whether it is a working day, and count them.

<!-- file: ch07/T0712.PLNC -->
```text
MODULE week
% Exercise: name the days of the week, and say for each one whether it is a
% working day.
TYPE day = ENUMERATION (monday, tuesday, wednesday, thursday, friday, saturday, sunday)
INTEGER ARRAY : stack(0:300)
day : d
INTEGER : working
PROGRAM : main
  INISTACK stack
  0 =: working
  FOR d IN monday:sunday DO
    OUTPUT(1,'A','day') ; OUTPUT(1,'I2',d CONVERT INTEGER)
    IF d IN (saturday, sunday) THEN
      OUTPUT(1,'A',' free$')
    ELSE
      OUTPUT(1,'A',' work$')
      ++ working
    ENDIF
  ENDFOR
  OUTPUT(1,'I2',working) ; OUTPUT(1,'A',' working days$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch07/T0712.out -->
```text
day 0 work
day 1 work
day 2 work
day 3 work
day 4 work
day 5 free
day 6 free
 5 working days
```

2. `INTEGER1 : x` holds 100. Before you run it: what does `x + x =: w` give for an INTEGER
   `w`? And how do you get 200?

<!-- file: ch07/T0713.PLNC -->
```text
MODULE widen
INTEGER ARRAY : stack(0:300)
INTEGER1 : x := 100
INTEGER : w
PROGRAM : main
  INISTACK stack
  x + x =: w
  OUTPUT(1,'A','x + x:                    ') ; OUTPUT(1,'I5',w)
  x CONVERT INTEGER + x =: w
  OUTPUT(1,'A','$x CONVERT INTEGER + x:    ') ; OUTPUT(1,'I5',w)
  x CONVERT INTEGER + 100 =: w
  OUTPUT(1,'A','$x CONVERT INTEGER + 100:  ') ; OUTPUT(1,'I5',w)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch07/T0713.out -->
```text
x + x:                      -56
x CONVERT INTEGER + x:      200
x CONVERT INTEGER + 100:    200
```
