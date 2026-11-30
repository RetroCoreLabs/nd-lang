# 4. OUTPUT in depth

## What you will learn

- the formats `OUTPUT` knows, and what each one really prints;
- what happens when a number does not fit its field;
- that `OUTPUT` gives a number back;
- how to read a number from the terminal with `INPUT`.

## The idea

```text
OUTPUT(device, format, value)
```

`OUTPUT` prints **one** value. The format is a short text: a letter that says what kind of
printing you want, and after it the **width**, the number of places the value shall take
(RM 9.3). Without a width the value takes as many places as it needs.

| Format | Prints | Manual |
|---|---|---|
| `I` | a whole number in decimal | RM 9.3.1 |
| `O` | a whole number in octal | RM 9.3.2 |
| `Z` | a whole number in octal, with zeros in front | RM 9.3.2 |
| `A` | a text, pushed to the right of its field | RM 9.3.6 |
| `AL` | a text, pushed to the left of its field | RM 9.3.6 |
| `L` | a BOOLEAN (chapter 5) as `T` or `F` | RM 9.3.7 |
| `F`, `E`, `D` | a real number - see chapter 16 | RM 9.3.3 to 9.3.5 |

The manual and the real library do not agree in every detail. Where they differ, this
chapter shows what the library did. All differences are listed in `docs/host/measurements.md`,
section 5.

The programs below print `[` and `]` round each value, so that you can see the blanks.

## Whole numbers in decimal: `I`

<!-- file: ch04/T0401.PLNC -->
```text
MODULE fmti
INTEGER ARRAY : stack(0:300)
INTEGER : n
PROGRAM : main
  INISTACK stack
  1234 =: n
  OUTPUT(1,'A','[') ; OUTPUT(1,'I8',n)  ; OUTPUT(1,'A',']  I8$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'I4',n)  ; OUTPUT(1,'A',']  I4$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'I',n)   ; OUTPUT(1,'A',']  I$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'I0',n)  ; OUTPUT(1,'A',']  I0$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'I3',n)  ; OUTPUT(1,'A',']  I3, too small$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'I2',n)  ; OUTPUT(1,'A',']  I2, too small$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'I1',n)  ; OUTPUT(1,'A',']  I1, too small$')
  -15 =: n
  OUTPUT(1,'A','[') ; OUTPUT(1,'I5',n)  ; OUTPUT(1,'A',']  I5 of -15$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'I3',n)  ; OUTPUT(1,'A',']  I3 of -15$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'I2',n)  ; OUTPUT(1,'A',']  I2 of -15, too small$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'I1',n)  ; OUTPUT(1,'A',']  I1 of -15, too small$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'I',n)   ; OUTPUT(1,'A',']  I of -15$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch04/T0401.out -->
```text
[    1234]  I8
[1234]  I4
[1234]  I
[1234]  I0
[ **]  I3, too small
[ *]  I2, too small
[1234]  I1, too small
[  -15]  I5 of -15
[-15]  I3 of -15
[ *]  I2 of -15, too small
[15]  I1 of -15, too small
[-15]  I of -15
```

- `I8` and `I4`: the number stands at the right end of the field, with blanks in front.
- `I` and `I0`: no field. Just the digits, and a minus sign if there is one.
- A minus sign takes one place: -15 needs `I3`.

**A field that is too small** gives a blank and then asterisks: `I3` of 1234 is ` **`, not
`***` as the manual says. And `I1` is a case of its own: the digits are printed anyway, all
of them, *without the minus sign*. -15 with `I1` prints `15`. Never use `I1` for a number
that can be negative.

## Whole numbers in octal: `O` and `Z`

<!-- file: ch04/T0402.PLNC -->
```text
MODULE fmtoz
INTEGER ARRAY : stack(0:300)
INTEGER : n
PROGRAM : main
  INISTACK stack
  8 =: n
  OUTPUT(1,'A','[') ; OUTPUT(1,'O6',n)  ; OUTPUT(1,'A',']  O6 of 8$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'Z6',n)  ; OUTPUT(1,'A',']  Z6 of 8$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'O',n)   ; OUTPUT(1,'A',']  O of 8$')
  4095 =: n
  OUTPUT(1,'A','[') ; OUTPUT(1,'O3',n)  ; OUTPUT(1,'A',']  O3 of 4095, too small$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'Z3',n)  ; OUTPUT(1,'A',']  Z3 of 4095, too small$')
  0 =: n
  OUTPUT(1,'A','[') ; OUTPUT(1,'O4',n)  ; OUTPUT(1,'A',']  O4 of 0$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'Z4',n)  ; OUTPUT(1,'A',']  Z4 of 0$')
  -1 =: n
  OUTPUT(1,'A','[') ; OUTPUT(1,'O12',n) ; OUTPUT(1,'A',']  O12 of -1$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'I12',n) ; OUTPUT(1,'A',']  I12 of -1$')
  255 =: n
  OUTPUT(1,'A','[') ; OUTPUT(1,'H8',n)  ; OUTPUT(1,'A',']  H8 of 255: there is no hexadecimal$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch04/T0402.out -->
```text
[    10]  O6 of 8
[000010]  Z6 of 8
[10]  O of 8
[ **]  O3 of 4095, too small
[777]  Z3 of 4095, too small
[   0]  O4 of 0
[0000]  Z4 of 0
[ 37777777777]  O12 of -1
[          -1]  I12 of -1
[255]  H8 of 255: there is no hexadecimal
```

- `O` fills with blanks, `Z` fills with zeros.
- When the field is too small, `O` gives the blank and the asterisks. `Z` gives the *lowest*
  digits and no sign that something is missing: 4095 is 7777 in octal, and `Z3` prints `777`.
- Octal printing has no minus sign. -1 comes out as its 32 bits, `37777777777`.
- There is no hexadecimal format. An unknown letter such as `H` prints the number in decimal
  with no field at all.

## Text: `A` and `AL`

<!-- file: ch04/T0403.PLNC -->
```text
MODULE fmta
INTEGER ARRAY : stack(0:300)
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','[') ; OUTPUT(1,'A','abc')     ; OUTPUT(1,'A',']  A$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'A6','abc')    ; OUTPUT(1,'A',']  A6$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'AL6','abc')   ; OUTPUT(1,'A',']  AL6$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'A3','abcdef') ; OUTPUT(1,'A',']  A3 of abcdef$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'AL3','abcdef'); OUTPUT(1,'A',']  AL3 of abcdef$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'A0','abc')    ; OUTPUT(1,'A',']  A0$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'','abc')      ; OUTPUT(1,'A',']  empty format$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'X','abc')     ; OUTPUT(1,'A',']  X$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch04/T0403.out -->
```text
[abc]  A
[   abc]  A6
[abc   ]  AL6
[abc]  A3 of abcdef
[abc **]  AL3 of abcdef
[]  A0
[abc]  empty format
[abc]  X
```

- `A6` puts the text at the right end of 6 places. `AL6` puts it at the left end.
- A text longer than the field is cut. `AL` then adds a blank and two asterisks, so `AL3`
  printed 6 characters. `A` cuts in silence.
- `A0` prints nothing.
- With an empty format, or a letter that is not `A`, a text is printed as it is.

A `$` in the *value* is a line end, as chapter 1 showed. It takes one place of the field but
sends two characters, carriage return and line feed:

<!-- file: ch04/T0406.PLNC -->
```text
MODULE dollar
INTEGER ARRAY : stack(0:300)
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','first$second$')
  OUTPUT(1,'A','cost: 5$$$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'A6','a$b') ; OUTPUT(1,'A',']$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'I4$',7) ; OUTPUT(1,'A',']$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch04/T0406.out -->
```text
first
second
cost: 5$
[   a
b]
[   7]
```

Three dollar signs are a dollar and a line end. `A6` of `a$b` is three blanks, `a`, the line
end, `b`. The last line shows that a `$` after the width in the *format* changed nothing
here.

## BOOLEAN: `L`, and raw characters: `B`

<!-- file: ch04/T0404.PLNC -->
```text
MODULE fmtlb
INTEGER ARRAY : stack(0:300)
BOOLEAN : yes := TRUE, no := FALSE
INTEGER : n
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','[') ; OUTPUT(1,'L',yes)   ; OUTPUT(1,'A',']  L of TRUE$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'L',no)    ; OUTPUT(1,'A',']  L of FALSE$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'L1',yes)  ; OUTPUT(1,'A',']  L1$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'L5',yes)  ; OUTPUT(1,'A',']  L5$')
  72 =: n
  OUTPUT(1,'A','[') ; OUTPUT(1,'B',n)     ; OUTPUT(1,'A',']  B of 72$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'B1',n)    ; OUTPUT(1,'A',']  B1 of 72$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch04/T0404.out -->
```text
[T]  L of TRUE
[F]  L of FALSE
[ T]  L1
[     T]  L5
[H]  B of 72
[H]  B1 of 72
```

- `L` prints `T` or `F`.
- `L1` prints *two* characters and `L5` prints six: the library prints as many blanks as the
  width says and then the letter. The manual counts the letter as part of the field.
- `B` is not in the manual. It sends the number as a character: 72 is the letter H.

## The format follows the value, not the other way round

Which printing routine is used depends on the **type of the value**, not on the letter. A
whole number given to `'A'` or `'L'` is still printed by the whole-number routine. That
routine does not know those letters and prints plain decimal:

<!-- file: ch04/T0409.PLNC -->
```text
MODULE wrongfmt
INTEGER ARRAY : stack(0:300)
INTEGER : n
PROGRAM : main
  INISTACK stack
  65 =: n
  OUTPUT(1,'A','[') ; OUTPUT(1,'A',n)      ; OUTPUT(1,'A',']  A with a number$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'L',n)      ; OUTPUT(1,'A',']  L with a number$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch04/T0409.out -->
```text
[65]  A with a number
[65]  L with a number
```

## One value for each call

<!-- file: ch04/T0408.PLNC -->
```text
MODULE twoitems
INTEGER ARRAY : stack(0:300)
INTEGER : a, b
PROGRAM : main
  INISTACK stack
  1 =: a ; 2 =: b
  OUTPUT(1,'I4',a,b)
ENDROUTINE
ENDMODULE
```

<!-- file: ch04/T0408.diag -->
```text
      7/MAIN  *** ERROR   - INVALID PARAMETER LIST "OUTPUT"
     10 LINES COMPILED.       1 DIAGNOSTICS.
```

There is no way to print two values with one call (RM 9). The manual says why: big projects
were expected to write their own printing routines.

## OUTPUT gives a number back

`OUTPUT` is a routine with a result: the number of characters it sent (RM 9.3). You may
store it or let it go.

<!-- file: ch04/T0405.PLNC -->
```text
MODULE count
INTEGER ARRAY : stack(0:300)
INTEGER : n
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'I',12345) =: n
  OUTPUT(1,'A',' took') ; OUTPUT(1,'I3',n) ; OUTPUT(1,'A',' places$')
  OUTPUT(1,'I8',12345) =: n
  OUTPUT(1,'A',' took') ; OUTPUT(1,'I3',n) ; OUTPUT(1,'A',' places$')
  OUTPUT(1,'I4',12345) =: n
  OUTPUT(1,'A',' gave') ; OUTPUT(1,'I3',n) ; OUTPUT(1,'A','$')
  OUTPUT(1,'A','hello') =: n
  OUTPUT(1,'A',' took') ; OUTPUT(1,'I3',n) ; OUTPUT(1,'A',' places$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch04/T0405.out -->
```text
12345 took  5 places
   12345 took  8 places
 *** gave -4
hello took  5 places
```

When the field was too small the result is **negative**: minus the number of characters of
the star field. That is the only way a program can find out that a number did not fit. The
manual promises an error here; the library gives none.

## The device number

The first value in the parentheses says where the text goes. `1` is the terminal (RM 1.11).
Other numbers are file numbers you get from the routine `OPEN` (RM 9.4).
This tutorial does not open files.

<!-- file: ch04/T0411.PLNC -->
```text
MODULE device
INTEGER ARRAY : stack(0:300)
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','to device 1$')
  OUTPUT(0,'A','to device 0$')
  OUTPUT(1,'A','after device 0$')
  OUTPUT(2,'A','to device 2$')
  OUTPUT(1,'A','after device 2$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch04/T0411.out -->
```text
to device 1
after device 0
to device 2
after device 2
```

Under SINTRAN III (VSX/500 L on the nd100x emulator with its ND-5000) device 0 took the text
and printed nothing, and device 2 printed on the terminal. Device 0 printing nothing is what
the monitor call `OutByte` (2B) does with device 0 (`docs/measurements/moncall-t1-2b-2026-11-30.md`).
Under the older emulator that first ran these programs (nd500x without SINTRAN), device 0
printed too; the output above is SINTRAN III's
(`docs/measurements/tutorial-sintran-2026-11-30.md`). Do not rely on devices other than 1.

## Reading: INPUT

`INPUT` is `OUTPUT` the other way round: device, format, and the *name* of the data-element
that shall get the value (RM 9.2). Its result is the number of characters it read.

<!-- file: ch04/T0407.PLNC -->
```text
MODULE readnum
INTEGER ARRAY : stack(0:300)
INTEGER : n, got
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','give a number: ')
  INPUT(1,'I8',n) =: got
  OUTPUT(1,'A','$twice that is ')
  OUTPUT(1,'I',n * 2)
  OUTPUT(1,'A','$characters read: ')
  OUTPUT(1,'I',got)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

The program was given the line `21`:

<!-- file: ch04/T0407.out -->
```text
give a number: 
twice that is 42
characters read: 2
```

The typed `21` is not in the output: the program does not echo what it reads. `I8` means "at
most 8 characters"; the number ends earlier at the end of the line.

## Try it yourself

1. Print a small table: a heading, then three numbers in decimal and in octal, in straight
   columns.

<!-- file: ch04/T0410.PLNC -->
```text
MODULE table
% Exercise: print a small table with a heading, numbers in decimal and octal.
INTEGER ARRAY : stack(0:300)
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','decimal   octal$')
  OUTPUT(1,'I7',8)    ; OUTPUT(1,'O8',8)    ; OUTPUT(1,'A','$')
  OUTPUT(1,'I7',64)   ; OUTPUT(1,'O8',64)   ; OUTPUT(1,'A','$')
  OUTPUT(1,'I7',1000) ; OUTPUT(1,'O8',1000) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch04/T0410.out -->
```text
decimal   octal
      8      10
     64     100
   1000    1750
```

2. Change the program so that the octal column has zeros in front.

<!-- file: ch04/T0412.PLNC -->
```text
MODULE table2
INTEGER ARRAY : stack(0:300)
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','decimal    octal$')
  OUTPUT(1,'I7',8)    ; OUTPUT(1,'A','   ') ; OUTPUT(1,'Z6',8)    ; OUTPUT(1,'A','$')
  OUTPUT(1,'I7',64)   ; OUTPUT(1,'A','   ') ; OUTPUT(1,'Z6',64)   ; OUTPUT(1,'A','$')
  OUTPUT(1,'I7',1000) ; OUTPUT(1,'A','   ') ; OUTPUT(1,'Z6',1000) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch04/T0412.out -->
```text
decimal    octal
      8   000010
     64   000100
   1000   001750
```
