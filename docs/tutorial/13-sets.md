# 13. Sets

## What you will learn

- the type `SET`, for "some of these values";
- how to put a value in, take it out, and ask whether it is there;
- the set operators (`AND`, `OR`, `XOR`, `NOT`) and the comparisons;
- set constants;
- which types a set can be made of, and what `ABS` says about a set.

## The idea

A **set** holds any number of the values of a small type - each value is either in the set
or not. It is the natural type for "which days", "which options", "which characters". A set
type is made from an enumeration or from a small range of whole numbers (RM 4.3.1):

```text
TYPE day  = ENUMERATION (mon, tue, wed, thu, fri, sat, sun)
TYPE days = day SET
```

| Written | Meaning | Manual |
|---|---|---|
| `value IN set` | is the value in the set? | RM 4.3.3 |
| `value INSERT set` | put the value in | RM 4.3.3 |
| `value REMOVE set` | take the value out | RM 4.3.3 |
| `set =: set` | copy all of it | RM 4.3.3 |

<!-- file: ch13/T1301.PLNC -->
```text
MODULE sets
TYPE day = ENUMERATION (mon, tue, wed, thu, fri, sat, sun)
TYPE days = day SET
INTEGER ARRAY : stack(0:300)
days : work := (mon:fri), free := (sat, sun), mine
day : d


ROUTINE VOID,VOID (BYTES) : show(title)
  OUTPUT(1,'AL10',title)
  FOR d IN mon:sun DO
    IF d IN mine THEN OUTPUT(1,'A',' x') ELSE OUTPUT(1,'A',' .') ENDIF
  ENDFOR
  OUTPUT(1,'A','$')
ENDROUTINE

PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','           m t w t f s s$')
  work =: mine          ; show('work')
  free =: mine          ; show('free')
  wed REMOVE mine       ; show('no change')   % wed was not in it: no error
  sat REMOVE mine       ; show('- sat')
  mon INSERT mine       ; show('+ mon')
  mon INSERT mine       ; show('+ mon')       % twice does no harm
ENDROUTINE
ENDMODULE
```

<!-- file: ch13/T1301.out -->
```text
           m t w t f s s
work       x x x x x . .
free       . . . . . x x
no change  . . . . . x x
- sat      . . . . . . x
+ mon      x . . . . . x
+ mon      x . . . . . x
```

- A start value is a list of members in parentheses. `mon:fri` is a range.
- A set with no start value is empty.
- Taking out a value that is not there, and putting in one that is, are not errors.

## Set operators

The four logical operators work on whole sets, and the comparisons ask about "is a part of"
(RM 4.3.3):

| Operator | On sets |
|---|---|
| `a OR b` | everything that is in either |
| `a AND b` | what is in both |
| `a XOR b` | what is in exactly one of them |
| `NOT a` | everything that is *not* in `a` |
| `a <= b` | every member of `a` is in `b` |
| `a < b` | ... and `b` has more |
| `a = b`, `a >< b` | the same members, or not |

<!-- file: ch13/T1302.PLNC -->
```text
MODULE setops
TYPE day = ENUMERATION (mon, tue, wed, thu, fri, sat, sun)
TYPE days = day SET
INTEGER ARRAY : stack(0:300)
days : early := (mon, tue, wed), middle := (wed, thu), week := (mon:sun), mine
day : d

ROUTINE VOID,VOID (BYTES) : show(title)
  OUTPUT(1,'AL19',title)
  FOR d IN mon:sun DO
    IF d IN mine THEN OUTPUT(1,'A',' x') ELSE OUTPUT(1,'A',' .') ENDIF
  ENDFOR
  OUTPUT(1,'A','$')
ENDROUTINE

PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','                    m t w t f s s$')
  early =: mine              ; show('early')
  middle =: mine             ; show('middle')
  early OR middle =: mine    ; show('early OR middle')
  early AND middle =: mine   ; show('early AND middle')
  early XOR middle =: mine   ; show('early XOR middle')
  NOT early =: mine          ; show('NOT early')
  NOT early AND week =: mine ; show('NOT early AND week')
  OUTPUT(1,'A','early <= week   ') ; OUTPUT(1,'L',early <= week)
  OUTPUT(1,'A','$early <= middle ') ; OUTPUT(1,'L',early <= middle)
  OUTPUT(1,'A','$week > early    ') ; OUTPUT(1,'L',week > early)
  OUTPUT(1,'A','$early = middle  ') ; OUTPUT(1,'L',early = middle)
  OUTPUT(1,'A','$early >< middle ') ; OUTPUT(1,'L',early >< middle)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch13/T1302.out -->
```text
                    m t w t f s s
early               x x x . . . .
middle              . . x x . . .
early OR middle     x x x x . . .
early AND middle    . . x . . . .
early XOR middle    x x . x . . .
NOT early           . . . x x x x
NOT early AND week  . . . x x x x
early <= week   T
early <= middle F
week > early    T
early = middle  F
early >< middle T
```

`NOT early AND week` is `(NOT early) AND week`: `NOT` is stronger than `AND`, as in
chapter 5.

## Sets of numbers, and set constants

<!-- file: ch13/T1303.PLNC -->
```text
MODULE numsets
TYPE small = INTEGER RANGE (0:31)
TYPE smalls = small SET
INTEGER ARRAY : stack(0:300)
smalls : odds := (1, 3, 5, 7, 9), picked
INTEGER : i

ROUTINE VOID,VOID : show
  FOR i IN 0:12 DO
    IF i IN picked THEN OUTPUT(1,'I3',i) ENDIF
  ENDFOR
  OUTPUT(1,'A','$')
ENDROUTINE

PROGRAM : main
  INISTACK stack
  odds =: picked                    ; show
  (smalls (2, 4, 10:12) =: picked)  ; show
  picked OR odds =: picked          ; show
  smalls () =: picked               ; show
  FOR i IN 1:4 DO
    i * 3 INSERT picked
  ENDFOR
  show
ENDROUTINE
ENDMODULE
```

<!-- file: ch13/T1303.out -->
```text
  1  3  5  7  9
  2  4 10 11 12
  1  2  3  4  5  7  9 10 11 12

  3  6  9 12
```

A set constant in a statement is the **type name** followed by the members in parentheses:
`smalls (2, 4, 10:12)`. `smalls ()` is the empty set, and the fourth line of the output is
empty because of it. The member in front of `INSERT` may be worked out while the program
runs: `i * 3 INSERT picked`.

## What to notice

### Three ways to get a set constant wrong

<!-- file: ch13/T1304.PLNC -->
```text
MODULE settraps
TYPE smalls = INTEGER RANGE (0:31) SET
TYPE teens = INTEGER RANGE (13:19) SET
INTEGER ARRAY : stack(0:300)
smalls : picked
PROGRAM : main
  INISTACK stack
  smalls (2, 4) =: picked
  (1, 3) =: picked
  smalls (2, 2) =: picked
ENDROUTINE
ENDMODULE
```

<!-- file: ch13/T1304.diag -->
```text
      3  *** WARNING - OUT OF RANGE
      3  *** WARNING - OUT OF RANGE
      8/MAIN  *** ERROR   - EXPECTS ":" ILLEGAL SYNTAX "("
      8/MAIN  *** WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED "("
      8/MAIN  *** WARNING - EXPRESSION DOES NOT STORE A VALUE
      8/MAIN  *** ERROR   - ILLEGAL SYNTAX ")"
      9/MAIN  *** ERROR   - ILLEGAL SYNTAX ","
     10/MAIN  *** WARNING - SET MEMBER OVERLAP
     13 LINES COMPILED.       8 DIAGNOSTICS.
```

- Line 8: a set constant as the **first statement** of a routine. The compiler takes a line
  that starts with a type name for a declaration, and here that reading fails. The manual
  knows about it: put the whole statement in parentheses (RM 4.3.3). The program above
  writes its constant that way: `(smalls (2, 4, 10:12) =: picked)`.
- Line 9: the list without the type name. A bare list is allowed only as a start value in a
  declaration.
- Line 10: the same member twice. A warning, `SET MEMBER OVERLAP`.

### The range must start at 0 or 1

Line 3 of that program is `INTEGER RANGE (13:19) SET`, and it gets the warning
`OUT OF RANGE`, twice. The members of a set must be an enumeration, or whole numbers that
start at 0 or 1 and end at 255 or below (`docs/measurements/types-2026-10-12.md`, section 2).
The manual says "from 0" (RM 4.3.1). For the numbers 13 to 19, make a set of `(0:19)` and
leave the low numbers unused.

### ABS does not count the members

`ABS set` sounds like "how many are in it". It is not. It is a fixed number for the type:

<!-- file: ch13/T1307.PLNC -->
```text
MODULE howbig
TYPE day = ENUMERATION (mon, tue, wed, thu, fri, sat, sun)
TYPE days = day SET
TYPE upto20 = INTEGER RANGE (0:20) SET
TYPE upto99 = INTEGER RANGE (0:99) SET
INTEGER ARRAY : stack(0:300)
days : free := (sat, sun)
upto20 : few
upto99 : many
INTEGER : n1, n2, n3
PROGRAM : main
  INISTACK stack
  ABS free =: n1
  ABS few =: n2
  ABS many =: n3
  OUTPUT(1,'A','ABS of a set of 7 days, holding 2:') ; OUTPUT(1,'I4',n1)
  OUTPUT(1,'A','$ABS of an empty set of 0 to 20:   ') ; OUTPUT(1,'I4',n2)
  OUTPUT(1,'A','$ABS of an empty set of 0 to 99:   ') ; OUTPUT(1,'I4',n3)
  OUTPUT(1,'A','$bytes:') ; OUTPUT(1,'I3',SIZE(free)) ; OUTPUT(1,'I3',SIZE(few))
  OUTPUT(1,'I3',SIZE(many)) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch13/T1307.out -->
```text
ABS of a set of 7 days, holding 2:   7
ABS of an empty set of 0 to 20:     32
ABS of an empty set of 0 to 99:    128
bytes:  4  4 16
```

- For a set of an enumeration, `ABS` is the number of names in the enumeration: 7, whether
  the set holds two days or none. The manual says so: "the maximum number of members"
  (RM 4.3.3).
- For a set of numbers it is the number of **bits** the set has room for: 32 for a set of 0
  to 20 (which has 21 possible members), 128 for 0 to 99. That does not fit the manual's
  words (`docs/measurements/backend-2026-10-11.md`, 1.14).

To count the members of a set, loop over the possible values and test each with `IN`.

The last line shows the room a set takes: one bit for each possible member, in whole words
of 4 bytes.

### A set program that breaks the compiler

While this chapter was written, a program much like the first one made the real compiler
stop in the middle of the compilation, with no message of its own. It took a while to find
the cause. These two programs differ only in the order of two lines:

<!-- file: ch13/T1309.PLNC -->
```text
MODULE absfine
TYPE day = ENUMERATION (mon, tue, wed, thu, fri, sat, sun)
TYPE days = day SET
INTEGER ARRAY : stack(0:300)
days : free := (sat, sun)
INTEGER : n
PROGRAM : main
  INISTACK stack
  ABS free =: n
  OUTPUT(1,'A','abc')
  OUTPUT(1,'I2',n)
ENDROUTINE
ENDMODULE
```

<!-- file: ch13/T1309.diag -->
```text
     14 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch13/T1309.out -->
```text
abc 7
```

<!-- file: ch13/T1308.PLNC -->
```text
MODULE abscrash
TYPE day = ENUMERATION (mon, tue, wed, thu, fri, sat, sun)
TYPE days = day SET
INTEGER ARRAY : stack(0:300)
days : free := (sat, sun)
INTEGER : n
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','abc')
  ABS free =: n
  OUTPUT(1,'I2',n)
ENDROUTINE
ENDMODULE
```

For the second one the compiler printed nothing at all, not even its last line, so its file
of messages is empty; the emulator reported a memory fault inside the compiler. In every case
that was tried, `ABS` of a set failed like this when a text had been used as a *value*
earlier in the module, and worked when it came before all such texts. The fault is the
compiler's: it reads a word past the end of one of its own table entries, and whether that
word happens to be zero depends on what was in memory before (`real-compiler-faults.md` 4.1). The program
`T1307` above therefore takes its three `ABS` values first and prints afterwards.

## FOR over a set

A `FOR` can run through the members of a set:

<!-- file: ch13/T1306.PLNC -->
```text
MODULE forset
TYPE day = ENUMERATION (mon, tue, wed, thu, fri, sat, sun)
TYPE days = day SET
INTEGER ARRAY : stack(0:300)
days : free := (wed, sat, sun)
day : d
PROGRAM : main
  INISTACK stack
  FOR d IN free DO
    OUTPUT(1,'I3',d CONVERT INTEGER)
  ENDFOR
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch13/T1306.out -->
```text
  2  5  6
```

It prints the numbers of the days that are in the set: 2 is `wed`, 5 and 6 are `sat` and
`sun`. The reference manual does not describe this form in its text on `FOR` (RM 6.5); the
later User Guide has an example of it. PLANC-500 G takes it.

## Try it yourself

1. Which different capital letters are in the text `'NORSK DATA NORD COMPUTER'`, and how
   many? Use a set of the character numbers 0 to 255.

<!-- file: ch13/T1305.PLNC -->
```text
MODULE letters
% Exercise: which different capital letters are in a text, and how many?
TYPE chars = INTEGER RANGE (0:255) SET
INTEGER ARRAY : stack(0:300)
BYTES : t := 'NORSK DATA NORD COMPUTER'
chars : seen
INTEGER : i, count
PROGRAM : main
  INISTACK stack
  FOR i IN t DO
    t(i) INSERT seen
  ENDFOR
  0 =: count
  FOR i IN #A:#Z DO
    IF i IN seen THEN
      OUTPUT(1,'B',i)
      ++ count
    ENDIF
  ENDFOR
  OUTPUT(1,'A','$') ; OUTPUT(1,'I3',count) ; OUTPUT(1,'A',' different letters$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch13/T1305.out -->
```text
ACDEKMNOPRSTU
 13 different letters
```

2. With the sets `early` and `middle` of the second program: for each day, is it in both
   sets, in one of them, or in neither?

<!-- file: ch13/T1310.PLNC -->
```text
MODULE bothsets
TYPE day = ENUMERATION (mon, tue, wed, thu, fri, sat, sun)
TYPE days = day SET
INTEGER ARRAY : stack(0:300)
days : early := (mon, tue, wed), middle := (wed, thu), either
day : d
PROGRAM : main
  INISTACK stack
  early OR middle =: either
  FOR d IN mon:sun DO
    OUTPUT(1,'A','day') ; OUTPUT(1,'I2',d CONVERT INTEGER)
    IF d IN early AND d IN middle THEN
      OUTPUT(1,'A',' in both$')
    ELSIF d IN either THEN
      OUTPUT(1,'A',' in one$')
    ELSE
      OUTPUT(1,'A',' in neither$')
    ENDIF
  ENDFOR
ENDROUTINE
ENDMODULE
```

<!-- file: ch13/T1310.out -->
```text
day 0 in one
day 1 in one
day 2 in both
day 3 in one
day 4 in neither
day 5 in neither
day 6 in neither
```

   The answer stores `early OR middle` in a set of its own before it asks `IN`. The first
   try had the test `d IN (early OR middle)`:

<!-- file: ch13/T1311.PLNC -->
```text
MODULE noname
TYPE day = ENUMERATION (mon, tue, wed, thu, fri, sat, sun)
TYPE days = day SET
INTEGER ARRAY : stack(0:300)
days : early := (mon, tue, wed), middle := (wed, thu)
day : d
PROGRAM : main
  INISTACK stack
  FOR d IN mon:sun DO
    OUTPUT(1,'A','day') ; OUTPUT(1,'I2',d CONVERT INTEGER)
    IF d IN early AND d IN middle THEN
      OUTPUT(1,'A',' in both$')
    ELSIF d IN (early OR middle) THEN
      OUTPUT(1,'A',' in one$')
    ELSE
      OUTPUT(1,'A',' in neither$')
    ENDIF
  ENDFOR
ENDROUTINE
ENDMODULE
```

<!-- file: ch13/T1311.diag -->
```text
     21 LINES COMPILED.       0 DIAGNOSTICS.
```

   The compiler is content, but the program cannot be linked. This is what the linker said:

<!-- file: ch13/T1311.link -->
```text
1 undefined entries on current domain.
Undefined entries: 1
.................../pppp......223B P01
```

   The object file asks for a routine *without a name*, which no library has
   (`new-findings.md`, finding 7). The compiler reads that name through an empty pointer; on
   an emulator that stops a read of address zero, as the machine does, the compiler now stops
   with no last line instead (`real-compiler-faults.md` 4.10). Give `IN` a set data-element on its right, not a set
   expression.
