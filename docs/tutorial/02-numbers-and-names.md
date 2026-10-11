# 2. Numbers and names

## What you will learn

- how to make a place for a whole number and give it a name;
- how numbers are written, in decimal and in octal;
- the rules for names;
- comments, several statements on a line, and a statement over several lines.

## The idea

A place in memory that holds a value is called a **data-element** in the PLANC manuals. Other
languages say "variable". You make one with a **declaration**: the kind of value, a colon,
and the name.

```text
INTEGER : apples
```

`INTEGER` is a whole number. On the ND-500 it has 32 bits, so it can hold values from
-2147483648 to 2147483647 (RM 3.2).

In this tutorial the data-elements of a module are declared at its top, before the routines.
Inside a routine the rule is strict: all its declarations come before its first statement
(`docs/measurements/declarations-2026-10-11.md`, probe DCL20).

## A program with numbers

<!-- file: ch02/T0201.PLNC -->
```text
MODULE numbers
INTEGER ARRAY : stack(0:300)
INTEGER : apples, pears
PROGRAM : main
  INISTACK stack
  12 =: apples
  30 =: pears
  OUTPUT(1,'A','apples ')
  OUTPUT(1,'I4',apples)
  OUTPUT(1,'A','$pears  ')
  OUTPUT(1,'I4',pears)
  OUTPUT(1,'A','$both   ')
  OUTPUT(1,'I4',apples + pears)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch02/T0201.out -->
```text
apples   12
pears    30
both     42
```

New things here:

- `INTEGER : apples, pears` makes two data-elements in one declaration.
- `12 =: apples` puts 12 into `apples`. The value is on the **left**, the place on the
  **right**. Chapter 3 is about this.
- `OUTPUT(1,'I4',apples)` prints a whole number. The format `'I4'` means "as a whole number,
  4 characters wide". The number is pushed to the right of its 4 places.
- The value to print may be worked out on the spot: `apples + pears`.

## How numbers are written

A number is decimal unless a `B` follows it. With a `B` it is **octal**, base 8 (RM 2.7.1).
Norsk Data machines are octal machines: their manuals, addresses and error numbers are all in
octal, so you will meet this often.

A single character can stand for its own number: `#A` is the number of the letter A (RM 2.9).

<!-- file: ch02/T0202.PLNC -->
```text
MODULE octal
INTEGER ARRAY : stack(0:300)
INTEGER : n
PROGRAM : main
  INISTACK stack
  10 =: n
  OUTPUT(1,'I8',n)
  10B =: n
  OUTPUT(1,'I8',n)
  777B =: n
  OUTPUT(1,'I8',n)
  10b =: n
  OUTPUT(1,'I8',n)
  #A =: n
  OUTPUT(1,'I8',n)
  #a =: n
  OUTPUT(1,'I8',n)
ENDROUTINE
ENDMODULE
```

<!-- file: ch02/T0202.out -->
```text
      10       8     511       8      65      97
```

`10B` is 8, `777B` is 511. The `B` may be a small `b`. After `#` the case of the letter
counts: `#A` is 65 and `#a` is 97.

A data-element can get its first value in the declaration, with `:=` (RM 3.1):

<!-- file: ch02/T0206.PLNC -->
```text
MODULE startval
INTEGER ARRAY : stack(0:300)
INTEGER : small := 7, big := 2147483647, toobig := 2147483648, minus := -40
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'I12',small)
  OUTPUT(1,'I12',big)
  OUTPUT(1,'I12',toobig)
  OUTPUT(1,'I12',minus)
  OUTPUT(1,'I12',4294967297)
ENDROUTINE
ENDMODULE
```

<!-- file: ch02/T0206.out -->
```text
           7  2147483647-2147483648         -40           1
```

## What to notice

**`:=` belongs to declarations only.** It gives the value the data-element has when the
program starts. In a statement you use `=:`. They look alike and point in opposite ways.

**A number that is too big is not an error.** 2147483648 is one more than an INTEGER can
hold. The compiler says nothing, and the program prints -2147483648. 4294967297 comes out as
1. The compiler keeps the lowest 32 bits and drops the rest
(`docs/measurements/lexer-2026-10-11.md`, probes LEX37, LEX38, LEX45). The manual says only
that "some form of truncation will occur" (RM 3.2).

**The lowest number breaks the field.** All four numbers above are printed with `'I12'`, yet
-2147483648 stands directly against the number before it. It takes 11 places where 12 were
asked for. Chapter 4 has more about formats.

**An `8` or a `9` in an octal number is an error**, and not a clear one:

<!-- file: ch02/T0207.PLNC -->
```text
MODULE badnum
INTEGER ARRAY : stack(0:300)
INTEGER : n
PROGRAM : main
  INISTACK stack
  78B =: n
  OUTPUT(1,'I8',n)
ENDROUTINE
ENDMODULE
```

<!-- file: ch02/T0207.diag -->
```text
      6/MAIN  *** ERROR   - ILLEGAL CHARACTER
     10 LINES COMPILED.       1 DIAGNOSTICS.
```

`ILLEGAL CHARACTER` is what the compiler says about every number or name that is formed
wrongly.

## Names

A name starts with a letter and goes on with letters, digits and `_` (RM 2.11). Capital and
small letters are the same:

<!-- file: ch02/T0203.PLNC -->
```text
MODULE names
INTEGER ARRAY : stack(0:300)
INTEGER : Total_Sum, x2, a_b_c
PROGRAM : main
  INISTACK stack
  5 =: total_sum
  TOTAL_SUM + 1 =: X2
  x2 + 1 =: A_B_C
  OUTPUT(1,'I4',Total_Sum)
  output(1,'i4',x2)
  Output(1,'I4',a_b_c)
ENDROUTINE
ENDMODULE
```

<!-- file: ch02/T0203.out -->
```text
   5   6   7
```

`Total_Sum`, `total_sum` and `TOTAL_SUM` are one data-element. So are `OUTPUT`, `output` and
`Output`.

**Only the first 10 characters of a name count.** You may write longer names, but two names
that start with the same 10 characters are the same name:

<!-- file: ch02/T0204.PLNC -->
```text
MODULE longname
INTEGER ARRAY : stack(0:300)
INTEGER : temperature_inside, temperature_outside
PROGRAM : main
  INISTACK stack
  20 =: temperature_inside
  -5 =: temperature_outside
  OUTPUT(1,'I4',temperature_inside)
ENDROUTINE
ENDMODULE
```

<!-- file: ch02/T0204.diag -->
```text
      3  *** WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED "TEMPERATUR"
     11 LINES COMPILED.       1 DIAGNOSTICS.
```

The message shows the 10 characters the compiler kept: `TEMPERATUR`. It is only a warning,
and the program would run with *one* data-element where you meant two. Choose names that
differ early: `in_temp` and `out_temp`.

**A name must not end with `_`:**

<!-- file: ch02/T0209.PLNC -->
```text
MODULE badname
INTEGER ARRAY : stack(0:300)
INTEGER : count_
PROGRAM : main
  INISTACK stack
  1 =: count_
ENDROUTINE
ENDMODULE
```

<!-- file: ch02/T0209.diag -->
```text
      3  *** ERROR   - ILLEGAL CHARACTER
      5  *** ERROR   - MISPLACED STATEMENT "INISTACK"
      6  *** ERROR   - MISPLACED STATEMENT ""
      6  *** ERROR   - ILLEGAL CHARACTER
      7  *** ERROR   - MISPLACED STATEMENT "ENDROUTINE"
      9 LINES COMPILED.       5 DIAGNOSTICS.
```

One wrong character gives five messages. After `ILLEGAL CHARACTER` the compiler throws away
the rest of that line *and the line after it* - here the line `PROGRAM : main` - so everything
that follows looks misplaced to it (`docs/measurements/lexer-2026-10-11.md`, "What the
compiler does after ILLEGAL CHARACTER"). When you see a heap of `MISPLACED STATEMENT`
messages, look at the first message only.

**A name that was never declared** gives a message that does not say so:

<!-- file: ch02/T0208.PLNC -->
```text
MODULE noname
INTEGER ARRAY : stack(0:300)
INTEGER : apples
PROGRAM : main
  INISTACK stack
  12 =: apples
  30 =: pears
  OUTPUT(1,'I8',apples)
ENDROUTINE
ENDMODULE
```

<!-- file: ch02/T0208.diag -->
```text
      7/MAIN  *** ERROR   - ILLEGAL OPERAND FOR STORE OPERATOR "PEARS"
     11 LINES COMPILED.       1 DIAGNOSTICS.
```

`pears` has no declaration, so it is not something a value can be stored into.

## Comments and lines

<!-- file: ch02/T0205.PLNC -->
```text
MODULE layout
% A comment starts with a percent sign and runs to the end of the line.
INTEGER ARRAY : stack(0:300)
INTEGER : a, b, c      % three whole numbers
PROGRAM : main
  INISTACK stack
  1 =: a ; 2 =: b ; 3 =: c      % three statements on one line
  a + b + &                     % this statement goes on ...
      c =: a                    % ... on the next line
  OUTPUT(1,'I4',a)
  3=:a;a+4=:b                   % no blanks are needed
  OUTPUT(1,'I4',b)
  ;;;
ENDROUTINE
ENDMODULE
```

<!-- file: ch02/T0205.out -->
```text
   6   7
```

- `%` starts a comment. It runs to the end of the line (RM 2.6).
- `;` between statements lets them share a line. Empty statements (`;;;`) do no harm (RM 2.4).
- `&` at the end of a line means "this statement goes on, on the next line". A comment may
  follow the `&`; nothing else may (RM 2.5).
- Blanks are not needed around `=:`, `+` and `;`. `3=:a;a+4=:b` is two statements.

One trap: `&` joins the *very next* line. If that line is empty, the statement ends there
and the line after it is an error (`docs/measurements/lexer-2026-10-11.md`, probe LEX32).

## Try it yourself

1. What is `100B + 100`? What is the number of the letter `Z`? Work it out by hand, then let
   a program tell you.

<!-- file: ch02/T0210.PLNC -->
```text
MODULE answer2
% Exercise: what is 100B + 100, and what is the number of the letter Z?
INTEGER ARRAY : stack(0:300)
INTEGER : sum, letter := #Z
PROGRAM : main
  INISTACK stack
  100B + 100 =: sum
  OUTPUT(1,'A','100B + 100 = ') ; OUTPUT(1,'I4',sum)
  OUTPUT(1,'A','$Z is number ') ; OUTPUT(1,'I4',letter)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch02/T0210.out -->
```text
100B + 100 =  164
Z is number   90
```

2. This program stores 1 in `total_count_a` and 2 in `total_count_b`. What will the compiler
   say, and which 10 characters will it show?

<!-- file: ch02/T0211.PLNC -->
```text
MODULE twonames
INTEGER ARRAY : stack(0:300)
INTEGER : total_count_a, total_count_b
PROGRAM : main
  INISTACK stack
  1 =: total_count_a
  2 =: total_count_b
  OUTPUT(1,'I4',total_count_a)
ENDROUTINE
ENDMODULE
```

<!-- file: ch02/T0211.diag -->
```text
      3  *** WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED "TOTAL_COUN"
     11 LINES COMPILED.       1 DIAGNOSTICS.
```
