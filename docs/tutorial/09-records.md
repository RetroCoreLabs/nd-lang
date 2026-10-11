# 9. Records

## What you will learn

- how to put values of different types together in a record;
- the dot, to reach one part of a record;
- records inside records, and arrays of records;
- start values for records;
- `PACKED`, to make a record as small as it can be;
- `USING`, to save writing;
- why the names of the parts must be chosen with care.

## The idea

A **record** is a group of data-elements with one name. Its parts are called **components**.
A record type is made with `TYPE`, and data-elements of the type are then declared with the
type name (RM 4.2.1):

<!-- file: ch09/T0901.PLNC -->
```text
MODULE people
TYPE person = RECORD
  BYTES : pname(1:8)
  INTEGER : born
  BOOLEAN : member
ENDRECORD
INTEGER ARRAY : stack(0:300)
person : p1, p2
PROGRAM : main
  INISTACK stack
  'Kari    ' =: p1.pname
  1962 =: p1.born
  TRUE =: p1.member
  p1 =: p2                   % the whole record is copied
  'Ola     ' =: p2.pname
  p2.born + 3 =: p2.born
  OUTPUT(1,'A',p1.pname) ; OUTPUT(1,'I5',p1.born) ; OUTPUT(1,'L1',p1.member)
  OUTPUT(1,'A','$')
  OUTPUT(1,'A',p2.pname) ; OUTPUT(1,'I5',p2.born) ; OUTPUT(1,'L1',p2.member)
  OUTPUT(1,'A','$bytes in a person:') ; OUTPUT(1,'I3',SIZE(person)) ; OUTPUT(1,'A','$')
  IF p1 = p2 THEN OUTPUT(1,'A','the same$') ELSE OUTPUT(1,'A','not the same$') ENDIF
  p1 =: p2
  IF p1 = p2 THEN OUTPUT(1,'A','the same$') ELSE OUTPUT(1,'A','not the same$') ENDIF
ENDROUTINE
ENDMODULE
```

<!-- file: ch09/T0901.out -->
```text
Kari     1962 T
Ola      1965 T
bytes in a person: 16
not the same
the same
```

- Between `RECORD` and `ENDRECORD` stand ordinary declarations.
- `p1.born` is the component `born` of the record `p1` (RM 4.2.3).
- `p1 =: p2` copies the whole record (RM 4.2.4).
- Two records of the same type can be compared with `=` and `><`.
- A `person` takes 16 bytes: 8 for the name, 4 for the year - and 4 for the BOOLEAN. On the
  ND-500 a BOOLEAN takes as much room as an INTEGER.

## Records in records, arrays of records, start values

<!-- file: ch09/T0902.PLNC -->
```text
MODULE nested
TYPE date = RECORD
  INTEGER2 : year
  INTEGER1 : month, dayno
ENDRECORD
TYPE book = RECORD
  BYTES : title(1:12)
  date : bought
  INTEGER : pages
ENDRECORD
INTEGER ARRAY : stack(0:300)
book : b1 := ('PLANC manual', (1986, 5, 17), 310)
book ARRAY : shelf(1:3)
INTEGER : i
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A',b1.title) ; OUTPUT(1,'I6',b1.bought.year)
  OUTPUT(1,'I3',b1.bought.month) ; OUTPUT(1,'I3',b1.bought.dayno)
  OUTPUT(1,'I5',b1.pages) ; OUTPUT(1,'A','$')
  FOR i IN 1:3 DO
    b1 =: shelf(i)
    i * 100 =: shelf(i).pages
    1986 + i =: shelf(i).bought.year
  ENDFOR
  FOR i IN 1:3 DO
    OUTPUT(1,'A',shelf(i).title) ; OUTPUT(1,'I6',shelf(i).bought.year)
    OUTPUT(1,'I5',shelf(i).pages) ; OUTPUT(1,'A','$')
  ENDFOR
ENDROUTINE
ENDMODULE
```

<!-- file: ch09/T0902.out -->
```text
PLANC manual  1986  5 17  310
PLANC manual  1987  100
PLANC manual  1988  200
PLANC manual  1989  300
```

- A component may be a record: `b1.bought.year`.
- An array of records is indexed first, then dotted: `shelf(i).pages`.
- A start value is a list in parentheses, in the order of the components, with inner
  parentheses for an inner record (RM 4.2.1).

A start value must give **every** component. This one gives one of two:

<!-- file: ch09/T0908.PLNC -->
```text
MODULE half
TYPE pair = RECORD
  INTEGER : first, second
ENDRECORD
INTEGER ARRAY : stack(0:300)
pair : pa := (1)
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'I3',pa.first) ; OUTPUT(1,'I3',pa.second)
ENDROUTINE
ENDMODULE
```

<!-- file: ch09/T0908.diag -->
```text
      6  *** ERROR   - ILLEGAL SYNTAX ")"
      6  *** ERROR   - ILLEGAL SYNTAX ")"
     12 LINES COMPILED.       2 DIAGNOSTICS.
```

An array of records takes one group for each record:

<!-- file: ch09/T0909.PLNC -->
```text
MODULE pairs
TYPE pair = RECORD
  INTEGER : first, second
ENDRECORD
INTEGER ARRAY : stack(0:300)
pair ARRAY : pt(1:2) := ((1, 2), (3, 4))
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'I3',pt(1).first) ; OUTPUT(1,'I3',pt(1).second)
  OUTPUT(1,'I3',pt(2).first) ; OUTPUT(1,'I3',pt(2).second)
ENDROUTINE
ENDMODULE
```

<!-- file: ch09/T0909.out -->
```text
  1  2  3  4
```

## What to notice: component names are not private

In most languages the names inside a record belong to the record. **In PLANC-500 they are
names of the place where the record type stands** - here, the module. That has three
effects (`docs/measurements/types-2026-10-12.md`, section 1):

<!-- file: ch09/T0905.PLNC -->
```text
MODULE dotless
TYPE point = RECORD
  INTEGER : x, y
ENDRECORD
INTEGER ARRAY : stack(0:300)
point : here
INTEGER : y
PROGRAM : main
  INISTACK stack
  3 =: here.x
  4 =: x
  5 =: here.z
ENDROUTINE
ENDMODULE
```

<!-- file: ch09/T0905.diag -->
```text
      7  *** WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED "Y"
     11/MAIN  *** ERROR   - QUALIFIER REQUIRED FOR THIS RECORD COMPONENT "X"
     12/MAIN  *** ERROR   - ILLEGAL SYNTAX "Z"
     15 LINES COMPILED.       3 DIAGNOSTICS.
```

- Line 7: `INTEGER : y` after a record type with a component `y` is a warning, "already
  declared". From there on the name `y` alone means the data-element.
- Line 11: a component named without its record is an error with a clear message.
- Line 12: a component that does not exist is only `ILLEGAL SYNTAX`.

Worse: a routine *parameter* with the name of a component is an **error**. So short names
like `x`, `n`, `a` inside a record will collide with half of your program. This tutorial
gives the components of each record a mark of their own: `px`, `py` for a point, `pname` for
a person. Two record types may share a component name; that is allowed.

## PACKED

`RECORD PACKED` asks the compiler to make the record as small as it can (RM 4.2.5):

<!-- file: ch09/T0903.PLNC -->
```text
MODULE packing
TYPE loose = RECORD
  INTEGER1 : la
  INTEGER  : lb
  INTEGER1 : lc
  BOOLEAN  : ld, le
  INTEGER RANGE (0:7) : lf
ENDRECORD
TYPE tight = RECORD PACKED
  INTEGER1 : ta
  INTEGER  : tb
  INTEGER1 : tc
  BOOLEAN  : td, te
  INTEGER RANGE (0:7) : tf
ENDRECORD
INTEGER ARRAY : stack(0:300)
tight : t1
BOOLEAN ARRAY : flags(1:16)
BOOLEAN ARRAY PACKED : pflags(1:16)
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','bytes in loose:') ; OUTPUT(1,'I3',SIZE(loose))
  OUTPUT(1,'A','$bytes in tight:') ; OUTPUT(1,'I3',SIZE(tight))
  OUTPUT(1,'A','$16 BOOLEANs:') ; OUTPUT(1,'I3',SIZE(flags))
  OUTPUT(1,'A','  packed:') ; OUTPUT(1,'I3',SIZE(pflags))
  -5 =: t1.ta ; 123456 =: t1.tb ; TRUE =: t1.td ; FALSE =: t1.te ; 6 =: t1.tf
  OUTPUT(1,'A','$') ; OUTPUT(1,'I4',t1.ta) ; OUTPUT(1,'I8',t1.tb)
  OUTPUT(1,'L1',t1.td) ; OUTPUT(1,'L1',t1.te) ; OUTPUT(1,'I3',t1.tf)
  TRUE =: pflags(3)
  OUTPUT(1,'L1',pflags(3)) ; OUTPUT(1,'L1',pflags(4)) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch09/T0903.out -->
```text
bytes in loose: 21
bytes in tight:  7
16 BOOLEANs: 64  packed:  3
  -5  123456 T F  6 T F
```

The same six components take 21 bytes loose and 7 bytes packed. Their own sizes add up to 15
(1 + 4 + 1 + 4 + 4 + 1), so the loose record has unused room between its components, and the
packed one has squeezed the two BOOLEANs and the range `(0:7)` into a single byte. The values
still come out right. The manual warns that packed data may be slower to reach.

`ARRAY PACKED` does the same for an array: 16 BOOLEANs take 64 bytes loose and 3 bytes
packed. (Why 3 and not 2 was not looked into.)

Use `PACKED` when the layout matters - a record that mirrors a block on a disk, or the
status word of a device - and leave it out otherwise.

## Variants

A record type can be built on another. It then has the components of the base type first,
then its own (RM 4.2.2):

<!-- file: ch09/T0906.PLNC -->
```text
MODULE variants
TYPE vehicle = RECORD
  INTEGER : wheels, weight
ENDRECORD
TYPE bus = vehicle RECORD
  INTEGER : seats
ENDRECORD
INTEGER ARRAY : stack(0:300)
vehicle : bike := (2, 15)
bus : b9 := (6, 12000, 48)
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','bike:') ; OUTPUT(1,'I3',bike.wheels) ; OUTPUT(1,'I7',bike.weight)
  OUTPUT(1,'A','$bus: ') ; OUTPUT(1,'I3',b9.wheels) ; OUTPUT(1,'I7',b9.weight)
  OUTPUT(1,'I4',b9.seats)
  OUTPUT(1,'A','$bytes:') ; OUTPUT(1,'I3',SIZE(vehicle)) ; OUTPUT(1,'I3',SIZE(bus))
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch09/T0906.out -->
```text
bike:  2     15
bus:   6  12000  48
bytes:  8 12
```

## USING

`USING record` opens a block in which the components of that record can be written without
the record and the dot (RM 5.6):

<!-- file: ch09/T0904.PLNC -->
```text
MODULE shorter
TYPE part = RECORD
  BYTES : partname(1:12)
  INTEGER : partno, instock
ENDRECORD
INTEGER ARRAY : stack(0:300)
part ARRAY : store(1:2)
INTEGER : i
PROGRAM : main
  INISTACK stack
  USING store(1)
    'Power supply' =: partname
    19 =: partno
    4 =: instock
  ENDUSING
  USING store(2)
    'Fan         ' =: partname
    20 =: partno
    store(1).instock + 10 =: instock
  ENDUSING
  FOR i IN 1:2 DO
    USING store(i)
      OUTPUT(1,'A',partname) ; OUTPUT(1,'I4',partno) ; OUTPUT(1,'I4',instock)
      OUTPUT(1,'A','$')
    ENDUSING
  ENDFOR
ENDROUTINE
ENDMODULE
```

<!-- file: ch09/T0904.out -->
```text
Power supply  19   4
Fan           20  14
```

Inside `USING store(2)`, `instock` means `store(2).instock`. Another record is still reached
in the long way: `store(1).instock`.

The record is picked **once**, at the `USING`. If the index changes inside the block, the
block still works on the record it started with
(`docs/measurements/macros-using-2026-10-12.md`, section 2).

`USING` came late to the language ("available from version G", RM 5.6), and the words
`USING` and `ENDUSING` are missing from the manual's own list of keywords.

## Try it yourself

1. Make a table of four people with name and year of birth. Find the oldest.

<!-- file: ch09/T0907.PLNC -->
```text
MODULE oldest
% Exercise: a table of people; find the one who was born first.
TYPE human = RECORD
  BYTES : hname(1:6)
  INTEGER : hborn
ENDRECORD
INTEGER ARRAY : stack(0:300)
human ARRAY : folk(1:4)
INTEGER : i, best
PROGRAM : main
  INISTACK stack
  'Anne  ' =: folk(1).hname ; 1971 =: folk(1).hborn
  'Bjorn ' =: folk(2).hname ; 1958 =: folk(2).hborn
  'Cecil ' =: folk(3).hname ; 1990 =: folk(3).hborn
  'Dag   ' =: folk(4).hname ; 1963 =: folk(4).hborn
  1 =: best
  FOR i IN 2:4 DO
    IF folk(i).hborn < folk(best).hborn THEN i =: best ENDIF
  ENDFOR
  USING folk(best)
    OUTPUT(1,'A','the oldest is ') ; OUTPUT(1,'A',hname)
    OUTPUT(1,'A',' born') ; OUTPUT(1,'I5',hborn) ; OUTPUT(1,'A','$')
  ENDUSING
ENDROUTINE
ENDMODULE
```

<!-- file: ch09/T0907.out -->
```text
the oldest is Bjorn  born 1958
```

2. Two record types that both have a component `hborn`: does the compiler mind? And a
   data-element `hborn` after them?

<!-- file: ch09/T0910.PLNC -->
```text
MODULE shared
TYPE human = RECORD
  BYTES : hname(1:6)
  INTEGER : hborn
ENDRECORD
TYPE horse = RECORD
  INTEGER : hborn, hands
ENDRECORD
INTEGER ARRAY : stack(0:300)
INTEGER : hborn
human : h1
horse : h2
PROGRAM : main
  INISTACK stack
  1970 =: h1.hborn
  1980 =: h2.hborn
ENDROUTINE
ENDMODULE
```

<!-- file: ch09/T0910.diag -->
```text
     10  *** WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED "HBORN"
     19 LINES COMPILED.       1 DIAGNOSTICS.
```

   The two record types are fine. The data-element on line 10 is the one that gets the
   warning.
