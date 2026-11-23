# 17. Real numbers

## What you will learn

- how the compiler reads a real literal, and the two ways to get a real number into a program;
- the operators on reals, and `CONVERT` both ways;
- what the formats `F`, `E` and `D` print, and what they do when the field is too narrow;
- `REAL`, `REAL8` and `REAL PRECISION`: what was measured about their size and digits;
- reading a real with `INPUT`;
- two results that look wrong, written down as measured.

Chapter 16 showed what the compiler accepts. This chapter shows what a real program prints:
with literals, and with reals made from whole numbers.

## Real literals

A real literal is a number with a point or an exponent: `1.5`, `0.5`, `1.0E-3`. The first
version of this chapter said they came out as zero. That was an error of the emulator the
real compiler ran in (nd500x passed the short constants of the floating point instructions
as plain integers); it was found and fixed on 2026-10-19 (`BUGS.md` B3), and the outputs below
were recorded again on the fixed emulator. This program has four literals:

<!-- file: ch17/T1707.PLNC -->
```text
MODULE realliteral
INTEGER ARRAY : stack(0:300)
REAL : a, b
PROGRAM : main
  INISTACK stack
  1.5 =: a
  2.5 =: b
  OUTPUT(1,'A','a: ') ; OUTPUT(1,'F8.3',a) ; OUTPUT(1,'A','$')
  OUTPUT(1,'A','b: ') ; OUTPUT(1,'F8.3',b) ; OUTPUT(1,'A','$')
  a + b =: a
  OUTPUT(1,'A','a + b: ') ; OUTPUT(1,'F8.3',a) ; OUTPUT(1,'A','$')
  4 CONVERT REAL * 0.5 =: b
  OUTPUT(1,'A','4 * 0.5: ') ; OUTPUT(1,'F8.3',b) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch17/T1707.diag -->
```text
     16 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch17/T1707.out -->
```text
a:    1.500
b:    2.500
a + b:    4.000
4 * 0.5:    2.000
```

The values are right. How the real compiler makes the number from the text (measured, all in
`docs/measurements/real-literals-2026-10-19.md`):

- It reads at most 17 digits (integer and fraction digits together, leading zeros count) and
  drops the rest without changing the size of the number: `12345678901234567890.0` is
  1.2345677E16.
- A literal in a statement is cut to 32 bits, not rounded: `3.14159` is `0x40A487E7`, one
  step below the nearest value `0x40A487E8`. A START VALUE (`REAL : h := 3.14159`) is rounded
  to the nearest value instead, `0x40A487E8`.
- A literal that is a whole number from -32767 to 32767 is written as an integer operand;
  the machine converts it to a real.
- An exponent above 76 or below -76 is `Exponent is too large`; `1.0E+5` (a plus sign in the
  exponent) is `ILLEGAL CHARACTER`.

You can still make reals from whole numbers: `n CONVERT REAL` is worked out when the program
runs. Every other program in this chapter does that.

## The four operators and the rest

<!-- file: ch17/T1701.PLNC -->
```text
MODULE realcalc
INTEGER ARRAY : stack(0:300)
REAL : a, b, c
INTEGER : n := 7, m := 2
PROGRAM : main
  INISTACK stack
  n CONVERT REAL =: a
  m CONVERT REAL =: b
  a + b =: c
  OUTPUT(1,'A','a + b: ') ; OUTPUT(1,'F8.3',c) ; OUTPUT(1,'A','$')
  a - b =: c
  OUTPUT(1,'A','a - b: ') ; OUTPUT(1,'F8.3',c) ; OUTPUT(1,'A','$')
  a * b =: c
  OUTPUT(1,'A','a * b: ') ; OUTPUT(1,'F8.3',c) ; OUTPUT(1,'A','$')
  a / b =: c
  OUTPUT(1,'A','a / b: ') ; OUTPUT(1,'F8.3',c) ; OUTPUT(1,'A','$')
  -a =: c
  OUTPUT(1,'A','-a:    ') ; OUTPUT(1,'F8.3',c) ; OUTPUT(1,'A','$')
  ABS c =: c
  OUTPUT(1,'A','ABS:   ') ; OUTPUT(1,'F8.3',c) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch17/T1701.diag -->
```text
     23 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch17/T1701.out -->
```text
a + b:    9.000
a - b:    5.000
a * b:   14.000
a / b:    3.500
-a:      -7.000
ABS:      7.000
```

- `7 / 2` on whole numbers is 3 (chapter 3). On reals it is `3.500`: the division keeps the
  fraction.
- `-a` and `ABS` work on reals. Like everywhere in PLANC, `ABS` comes before its operand and
  the work goes from left to right: `ABS c =: c` takes the absolute value of `c` and stores
  it back into `c`.

## Back to whole numbers

`x CONVERT INTEGER` goes the other way. The program also compares reals:

<!-- file: ch17/T1703.PLNC -->
```text
MODULE realconv
INTEGER ARRAY : stack(0:300)
REAL : x, two
INTEGER : n, k
PROGRAM : main
  INISTACK stack
  2 CONVERT REAL =: two
  FOR k IN 1:4 DO
    k CONVERT REAL * two + k CONVERT REAL =: x
    x / two =: x
    x CONVERT INTEGER =: n
    OUTPUT(1,'F6.2',x) ; OUTPUT(1,'I4',n)
    IF x > two THEN OUTPUT(1,'A','  more than 2') ENDIF
    IF x = two THEN OUTPUT(1,'A','  equal to 2') ENDIF
    IF x < two THEN OUTPUT(1,'A','  less than 2') ENDIF
    OUTPUT(1,'A','$')
  ENDFOR
  -3 CONVERT REAL / two =: x
  x CONVERT INTEGER =: n
  OUTPUT(1,'F6.2',x) ; OUTPUT(1,'I4',n) ; OUTPUT(1,'A','$')
  5 CONVERT REAL / two =: x
  x CONVERT INTEGER =: n
  OUTPUT(1,'F6.2',x) ; OUTPUT(1,'I4',n) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch17/T1703.diag -->
```text
     26 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch17/T1703.out -->
```text
  1.50   1  less than 2
  3.00   3  more than 2
  4.50   4  more than 2
  6.00   6  more than 2
 -1.50  -1
  2.50   2
```

- `CONVERT INTEGER` **cuts off the fraction**: `4.50` gives 4, `2.50` gives 2, `-1.50` gives
  -1. It does not round (in these six values; no value with a fraction above one half was
  tried).
- The comparisons `>`, `=` and `<` work on reals. No line printed `equal to 2`, because no
  value was exactly 2; that branch was **not run**.
- The expression `k CONVERT REAL * two + k CONVERT REAL` is read from left to right like all
  of PLANC: convert `k`, multiply by `two`, add the converted `k`.
- `CONVERT REAL8` is used in the next programs, and `CONVERT INTEGER` of a `REAL8` in
  none of them: that was **not run**.

## The formats F, E and D

`OUTPUT(device, 'Fw.d', x)` prints `x` in `w` places with `d` digits after the point;
`Ew.d` and `Dw.d` print it with an exponent (RM 9.3.3 to 9.3.5).

<!-- file: ch17/T1702.PLNC -->
```text
MODULE realfmt
INTEGER ARRAY : stack(0:300)
REAL : x, ten
REAL8 : y
INTEGER : n := 12345
PROGRAM : main
  INISTACK stack
  10 CONVERT REAL =: ten
  n CONVERT REAL / ten =: x
  OUTPUT(1,'A','F10.2:  ') ; OUTPUT(1,'F10.2',x) ; OUTPUT(1,'A','$')
  OUTPUT(1,'A','F10.0:  ') ; OUTPUT(1,'F10.0',x) ; OUTPUT(1,'A','$')
  OUTPUT(1,'A','F6.3:   ') ; OUTPUT(1,'F6.3',x) ; OUTPUT(1,'A','$')
  OUTPUT(1,'A','E14.6:  ') ; OUTPUT(1,'E14.6',x) ; OUTPUT(1,'A','$')
  OUTPUT(1,'A','E10.2:  ') ; OUTPUT(1,'E10.2',x) ; OUTPUT(1,'A','$')
  x CONVERT REAL8 =: y
  OUTPUT(1,'A','D14.6:  ') ; OUTPUT(1,'D14.6',y) ; OUTPUT(1,'A','$')
  -x =: x
  OUTPUT(1,'A','F10.2:  ') ; OUTPUT(1,'F10.2',x) ; OUTPUT(1,'A','$')
  OUTPUT(1,'A','E14.6:  ') ; OUTPUT(1,'E14.6',x) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch17/T1702.diag -->
```text
     22 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch17/T1702.out -->
```text
F10.2:     1234.50
F10.0:       1234.
F6.3:    *****
E14.6:    1.234500E+03
E10.2:    1.23E+03
D14.6:    1.234500E+03
F10.2:    -1234.50
E14.6:   -1.234500E+03
```

The value is 12345 divided by 10, so 1234.5. Read the lines one by one. In each, the text
before the number is the label the program printed with `'A'`; the rest, up to the end of the
line, is the number in its field.

- `F10.2` fills 10 places and prints `1234.50` with blanks in front.
- `F10.0` prints `1234.` - the point is there, no digits follow it, and the 1234.5 became
  1234. Whether that is rounding to even or cutting was not told apart by this one value.
- `F6.3` needs at least 8 places (`1234.500`) and the field has 6. The field is filled with
  stars: `*****`. The field of 6 places holds a blank and five stars; **no message is given**, and
  the program goes on.
- `E14.6` prints `1.234500E+03`: one digit, the point, six digits, then `E` and the power of
  ten. `E10.2` prints `1.23E+03`.
- `D14.6` of a `REAL8` prints the same text as the `E` format did, with `E` and not `D` in the
  exponent.
- A minus sign takes one place of the field and stands directly in front of the first digit.

## REAL, REAL8 and the digits

The manual says `REAL8` has about 15 digits (RM 3.3). This program computes one third in both
and prints it with more digits than a `REAL` can have:

<!-- file: ch17/T1704.PLNC -->
```text
MODULE realdigits
INTEGER ARRAY : stack(0:300)
REAL : r, three
REAL8 : d, three8
PROGRAM : main
  INISTACK stack
  3 CONVERT REAL =: three
  1 CONVERT REAL / three =: r
  3 CONVERT REAL8 =: three8
  1 CONVERT REAL8 / three8 =: d
  OUTPUT(1,'A','REAL   1/3: ') ; OUTPUT(1,'F22.18',r) ; OUTPUT(1,'A','$')
  OUTPUT(1,'A','REAL8  1/3: ') ; OUTPUT(1,'F22.18',d) ; OUTPUT(1,'A','$')
  OUTPUT(1,'A','REAL   1/3: ') ; OUTPUT(1,'E22.14',r) ; OUTPUT(1,'A','$')
  OUTPUT(1,'A','REAL8  1/3: ') ; OUTPUT(1,'D22.14',d) ; OUTPUT(1,'A','$')
  r * three =: r
  d * three8 =: d
  OUTPUT(1,'A','REAL   *3:  ') ; OUTPUT(1,'F22.18',r) ; OUTPUT(1,'A','$')
  OUTPUT(1,'A','REAL8  *3:  ') ; OUTPUT(1,'F22.18',d) ; OUTPUT(1,'A','$')
  three ** 2 =: r
  OUTPUT(1,'A','3 ** 2:     ') ; OUTPUT(1,'F8.3',r) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch17/T1704.diag -->
```text
     23 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch17/T1704.out -->
```text
REAL   1/3:   0.333333313465118408
REAL8  1/3:   0.333333313465118408
REAL   1/3:   3.33333313465118E-01
REAL8  1/3:   3.33333313465118E-01
REAL   *3:    1.000000000000000003
REAL8  *3:    1.000000000000000003
3 ** 2:        9.000
```

What the output shows, and what it does not:

- `**` on a real works: 3 ** 2 is `9.000`.
- Both thirds are right in about the first 7 digits (`0.3333333`) and print the same.
  A `REAL8` that holds about 15 digits (as the manual says) would give
  `0.333333333333333`. **This result is not that:** `OUTPUT` of a `REAL8` turns it into a
  `REAL` first (`D FCONR`, rounded as ND-05.009.4 7.2.7 says), so only the digits of a `REAL`
  are printed (`real-compiler-faults.md` 1.37). Recorded again 2026-11-23, after the
  emulator's rounding of that step was fixed; before, the `REAL8` line printed
  `0.333333373069763183`, one unit higher in the last bit (`BUGS.md` H21 item 5).
- The digits far out in the line (`...465118408`, the `...000003` of the last two lines)
  are what the print routine writes when asked for more places than the number has. Do not
  take them as part of the value.
- Both products `r * three` and `d * three8` print the same text, `1.000000000000000003`.
  What the number really is, the output does not tell.

**Rule of thumb for now:** ask for no more digits than 6 or 7, and do not trust the extra
digits of a `REAL8` on this lane.

## REAL PRECISION

`REAL PRECISION (n)` asks for a real with at least `n` digits (RM 3.11.2). The compiler
picks `REAL` or `REAL8` from the number:

<!-- file: ch17/T1708.PLNC -->
```text
MODULE realprec
INTEGER ARRAY : stack(0:300)
REAL PRECISION (6) : p6
REAL PRECISION (15) : p15
PROGRAM : main
  INISTACK stack
  1 CONVERT REAL / 3 CONVERT REAL =: p6
  1 CONVERT REAL8 / 3 CONVERT REAL8 =: p15
  OUTPUT(1,'A','size of p6:  ') ; OUTPUT(1,'I3',SIZE(p6)) ; OUTPUT(1,'A','$')
  OUTPUT(1,'A','size of p15: ') ; OUTPUT(1,'I3',SIZE(p15)) ; OUTPUT(1,'A','$')
  OUTPUT(1,'A','p6:  ') ; OUTPUT(1,'F14.10',p6) ; OUTPUT(1,'A','$')
  OUTPUT(1,'A','p15: ') ; OUTPUT(1,'F14.10',p15) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch17/T1708.diag -->
```text
     15 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch17/T1708.out -->
```text
size of p6:    4
size of p15:   8
p6:    0.3333333135
p15:   0.3333333135
```

`REAL PRECISION (6)` takes 4 bytes, like `REAL`, and `REAL PRECISION (15)` takes 8, like
`REAL8`. Where the border lies between 6 and 15 was not tried. The two digit strings are the
same as in the program before.

## Reading a real

`INPUT` with an `F` format reads a real. The value is stored without going through a literal
in the program, so it is not hit by the fault above:

<!-- file: ch17/T1705.PLNC -->
```text
MODULE realinput
INTEGER ARRAY : stack(0:300)
REAL : x, two
INTEGER : got
PROGRAM : main
  INISTACK stack
  2 CONVERT REAL =: two
  INPUT(1,'F8.2',x) =: got
  OUTPUT(1,'A','read: ') ; OUTPUT(1,'F8.3',x)
  OUTPUT(1,'A','  got ') ; OUTPUT(1,'I3',got) ; OUTPUT(1,'A','$')
  x * two =: x
  OUTPUT(1,'A','twice: ') ; OUTPUT(1,'F8.3',x) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch17/T1705.diag -->
```text
     15 LINES COMPILED.       0 DIAGNOSTICS.
```

The program was given the line `2.75` (the list of programs says `input=2.75`).

<!-- file: ch17/T1705.out -->
```text
read:    2.750  got   5
twice:    5.500
```

`INPUT` gave back 5, the number of characters
it read (chapter 4). The real was read right, and the arithmetic on it is right. Other
formats for `INPUT`, and a line that is not a number, were not run.

## Dividing by zero

A whole number divided by zero is a run-time error (chapter 3). For reals:

<!-- file: ch17/T1706.PLNC -->
```text
MODULE realzero
INTEGER ARRAY : stack(0:300)
REAL : x, zero
PROGRAM : main
  INISTACK stack
  1 CONVERT REAL =: x
  0 CONVERT REAL =: zero
  OUTPUT(1,'A','before$')
  x / zero =: x
  OUTPUT(1,'A','after: ') ; OUTPUT(1,'F8.3',x) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch17/T1706.diag -->
```text
     13 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch17/T1706.out -->
```text
before
after:  *******
```

The division gives the largest REAL value with the sign of the dividend. The manual says so
(ND-05.009.4, section 6.5.1, DZ). `F8.3` is too narrow for that value, so the field is filled
with stars. The first version of this chapter showed `1.000` here: that came from an error in the
nd500x emulator (a divide by zero left the destination unchanged), which is fixed now; the
output above was recorded again on the fixed emulator. Do not rely on the result: test the
divisor yourself.

## What to carry away

1. Real literals work (since the emulator was fixed). In a statement they are cut to 32
   bits; as start values they are rounded.
2. `+ - * /`, `-`, `ABS`, `**`, the comparisons and `CONVERT INTEGER` (which cuts) all work.
3. `F` fills with stars when the field is too narrow, and says nothing.
4. Ask for 6 or 7 digits. `REAL8` did not give more than 8 right digits here.
5. Our own compiler builds the 32-bit `REAL` (T1701, T1703, T1705, T1706, T1707 pass). The
   programs that use `REAL8` or `REAL PRECISION` (T1702, T1704, T1708) are on the list of open
   ones (`BUGS.md` B3). The outputs above are the real compiler's.
