# 12. Pointers and lists

## What you will learn

- pointers: `POINTER`, `ADDR`, `IND` and `NIL`;
- how to make data while the program runs: `NEW` and `DISPOSE`;
- linked lists with `INSERT`, `APPEND` and `REMOVE`, and `FOR` over a list;
- pointers to routines;
- what happens when the room runs out - and what does not happen.

## The idea

A **pointer** holds the address of a data-element: it says where something is, not what it
is. A pointer type names what it points at (RM 3.7):

```text
INTEGER POINTER : ip
```

| Word | Meaning |
|---|---|
| `ADDR(x)` | the address of `x` - a pointer value |
| `IND(p)` | the data-element that `p` points at |
| `NIL` | the pointer value that points at nothing |

<!-- file: ch12/T1201.PLNC -->
```text
MODULE pointing
TYPE point = RECORD
  INTEGER : px, py
ENDRECORD
INTEGER ARRAY : stack(0:300)
INTEGER : apples := 5, pears := 8
INTEGER POINTER : ip
point : corner
point POINTER : pp
PROGRAM : main
  INISTACK stack
  ADDR(apples) =: ip         % ip now points at apples
  OUTPUT(1,'I4',IND(ip))     % the value ip points at
  IND(ip) + 1 =: IND(ip)     % store through the pointer
  OUTPUT(1,'I4',apples)
  ADDR(pears) =: ip          % the same pointer, another target
  100 =: IND(ip)
  OUTPUT(1,'I4',pears)
  ADDR(corner) =: pp
  3 =: pp.px                 % a record pointer needs no IND before the dot
  4 =: pp.py
  OUTPUT(1,'I4',corner.px) ; OUTPUT(1,'I4',corner.py)
  NIL =: ip
  IF ip = NIL THEN OUTPUT(1,'A','  ip points at nothing') ENDIF
  OUTPUT(1,'A','$bytes in a pointer:') ; OUTPUT(1,'I2',SIZE(ip)) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch12/T1201.out -->
```text
   5   6 100   3   4  ip points at nothing
bytes in a pointer: 4
```

- `IND(ip)` can be read and stored into, like the data-element itself.
- A pointer to a **record** needs no `IND` before the dot: `pp.px` (RM 4.2.3).
- A pointer takes 4 bytes on the ND-500.
- Pointers can be compared with `=` and `><`, and with `NIL`.

## What to notice

### ADDR takes the name alone

`ADDR` binds tighter than the dot and the index. `ADDR corner.py` is read as
`(ADDR corner).py` - and that is just the component `py` again, an INTEGER, not its address.
For the address of a component or an element, put it in parentheses
(`docs/measurements/types-2026-10-12.md`, section 3):

<!-- file: ch12/T1205.PLNC -->
```text
MODULE addrtrap
TYPE point = RECORD
  INTEGER : px, py
ENDRECORD
INTEGER ARRAY : stack(0:300)
INTEGER ARRAY : ia(1:5) := (10, 20, 30, 40, 50)
point : corner
INTEGER POINTER : ip
INTEGER : i := 2
PROGRAM : main
  INISTACK stack
  ADDR corner.py =: ip
  ADDR ia(i) =: ip
  5 =: ip
  0 =: ip
ENDROUTINE
ENDMODULE
```

<!-- file: ch12/T1205.diag -->
```text
     12/MAIN  *** ERROR   - ILLEGAL DATA TYPE "IP"
     13/MAIN  *** ERROR   - ILLEGAL SYNTAX ")"
     14/MAIN  *** ERROR   - ILLEGAL DATA TYPE "IP"
     15/MAIN  *** ERROR   - ILLEGAL DATA TYPE "IP"
     18 LINES COMPILED.       4 DIAGNOSTICS.
```

Lines 12 and 13 are the two traps. Lines 14 and 15 show that a number is not a pointer, not
even 0: the only "no address" is `NIL`.

The right forms, and two more things a pointer can do:

<!-- file: ch12/T1206.PLNC -->
```text
MODULE walking
TYPE point = RECORD
  INTEGER : px, py
ENDRECORD
INTEGER ARRAY : stack(0:300)
INTEGER ARRAY : ia(1:5) := (10, 20, 30, 40, 50)
point : corner
INTEGER POINTER : ip
INTEGER : i
PROGRAM : main
  INISTACK stack
  7 =: corner.px ; 8 =: corner.py
  ADDR(corner.py) =: ip      % the address of one component
  OUTPUT(1,'I4',IND(ip))
  ADDR(ia(2)) =: ip          % the address of one element
  OUTPUT(1,'I4',IND(ip))
  ++ ip                      % on to the next element
  OUTPUT(1,'I4',IND(ip))
  OUTPUT(1,'A','$')
  FOR ip IN ia DO            % a pointer as the control of a FOR
    IND(ip) + 1 =: IND(ip)
  ENDFOR
  FOR i IN ia DO OUTPUT(1,'I4',ia(i)) ENDFOR
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch12/T1206.out -->
```text
   8  20  30
  11  21  31  41  51
```

- `++ ip` moves a pointer to the **next element**: it adds the size of what the pointer
  points at, not 1.
- A pointer can be the control of a `FOR` over an array. It then points at each element in
  turn (RM 6.5).

### Nothing checks a pointer

Using `IND` on a pointer that is `NIL`, or on one that points at room that was given back, is
not caught. The condition `POINTERERROR` exists in the language and is "not implemented"
(RM 6.8). Nothing in the language stops such a program.

## Making data while the program runs

`NEW type` makes a new data-element and gives a pointer to it (RM 4.5). Where the room
comes from is your choice:

- `NEW type IN array` takes it from an INTEGER array of yours - a **heap** that you set
  aside, as you set aside the stack. `DISPOSE pointer` gives the room back.
- `NEW type` alone takes it from the stack. It is gone when the routine returns.

<!-- file: ch12/T1202.PLNC -->
```text
MODULE making
TYPE point = RECORD
  INTEGER : px, py
ENDRECORD
INTEGER ARRAY : stack(0:300)
INTEGER ARRAY : heap(0:99)
point POINTER : p1, p2, p3
PROGRAM : main
  INISTACK stack
  NEW point IN heap =: p1
  NEW point IN heap =: p2
  1 =: p1.px ; 2 =: p1.py
  p1.px + 10 =: p2.px ; p1.py + 10 =: p2.py
  OUTPUT(1,'I4',p1.px) ; OUTPUT(1,'I4',p1.py)
  OUTPUT(1,'I4',p2.px) ; OUTPUT(1,'I4',p2.py)
  IF p1 = p2 THEN OUTPUT(1,'A','  one record') ELSE OUTPUT(1,'A','  two records') ENDIF
  OUTPUT(1,'A','$a new record holds:')
  NEW point IN heap =: p3
  OUTPUT(1,'I4',p3.px) ; OUTPUT(1,'I4',p3.py)
  77 =: p3.px
  DISPOSE p3                 % give the room back
  NEW point IN heap =: p2
  IF p2 = p3 THEN OUTPUT(1,'A','$the room of p3 was used again, it holds') ENDIF
  OUTPUT(1,'I4',p2.px) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch12/T1202.out -->
```text
   1   2  11  12  two records
a new record holds:   0   0
the room of p3 was used again, it holds   0
```

- Each `NEW` gives a different record.
- A new record is cleared: all zeros.
- After `DISPOSE p3`, the next `NEW` of the same size got the same room again - and it was
  cleared again, the 77 is gone. `p3` itself still holds the old address. Using it now would
  be a mistake that nothing catches.

`NEW` from the stack:

<!-- file: ch12/T1210.PLNC -->
```text
MODULE onstack
TYPE point = RECORD
  INTEGER : px, py
ENDRECORD
INTEGER ARRAY : stack(0:300)

ROUTINE VOID,INTEGER (INTEGER) : work(n)
  point POINTER : p
  NEW point =: p             % no IN: the room is taken from the stack
  n =: p.px ; n * n =: p.py
  p.px + p.py RETURN         % the room is given back when work returns
ENDROUTINE

PROGRAM : main
  INISTACK stack
  OUTPUT(1,'I5',work(3)) ; OUTPUT(1,'I5',work(10)) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch12/T1210.out -->
```text
   12  110
```

### When the heap is full

The manual says that `NEW ... IN` raises `ROUTINEERROR` when the array is too small
(RM 6.8). This program has a handler waiting and makes records until something happens:

<!-- file: ch12/T1207.PLNC -->
```text
MODULE fullheap
TYPE node = RECORD
  INTEGER : num
  node POINTER : link
ENDRECORD
INTEGER ARRAY : stack(0:300)
INTEGER ARRAY : heap(0:49)
node POINTER : q
INTEGER : made, first
PROGRAM : main
  INISTACK stack
  ON ROUTINEERROR DO
    OUTPUT(1,'A','$handler: error code') ; OUTPUT(1,'I3',ERRCODE)
  ENDON
  ADDR(heap(0)) FORCE INTEGER =: first
  OUTPUT(1,'A','the heap has 200 bytes; the records start at byte')
  0 =: made
  DO
    NEW node IN heap =: q
    WHILE q >< NIL
    ++ made
    OUTPUT(1,'I4',(q FORCE INTEGER) - first)
  ENDDO
  OUTPUT(1,'A','$records made:') ; OUTPUT(1,'I2',made)
  OUTPUT(1,'A','; then NEW gave NIL$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch12/T1207.out -->
```text
the heap has 200 bytes; the records start at byte  80  96 112 128 144 160 176
records made: 7; then NEW gave NIL
```

The handler never ran. When the room was used up, `NEW` simply gave back `NIL`. So **test
the pointer after every `NEW ... IN`**, as this program does with `WHILE q >< NIL`.

The numbers also show what the library keeps for itself. The array has 200 bytes. The first
record lies at byte 80, and each record of 8 bytes takes 16. Seven records fit.

## Linked lists

A linked list is a chain of records in which each record holds a pointer to the next one.
The record type names itself for that pointer (RM 4.6):

```text
TYPE node = RECORD
  INTEGER : num
  node POINTER : link
ENDRECORD
```

A list is known by two things: a pointer to its first record (the **head**), and the *name*
of the component that links the records. PLANC writes the pair as `head:link`, and has three
operators for it:

| Statement | What it does |
|---|---|
| `q INSERT head:link` | puts the record `q` points at in front of the list |
| `q APPEND head:link` | puts it at the end |
| `q REMOVE head:link` | takes it out |

`FOR cur IN head:link DO` walks the list: `cur` points at each record in turn (RM 6.5).

<!-- file: ch12/T1203.PLNC -->
```text
MODULE chain
TYPE node = RECORD
  INTEGER : num
  node POINTER : link
ENDRECORD
INTEGER ARRAY : stack(0:300)
INTEGER ARRAY : heap(0:199)
node POINTER : head, cur, q, three
INTEGER : i

ROUTINE VOID,VOID : show
  FOR cur IN head:link DO
    OUTPUT(1,'I4',cur.num)
  ENDFOR
  OUTPUT(1,'A','$')
ENDROUTINE

PROGRAM : main
  INISTACK stack
  NIL =: head                % an empty list
  FOR i IN 1:4 DO
    NEW node IN heap =: q
    i =: q.num
    q APPEND head:link       % at the end
    IF i = 3 THEN q =: three ENDIF
  ENDFOR
  show
  NEW node IN heap =: q
  99 =: q.num
  q INSERT head:link         % at the front
  show
  three REMOVE head:link     % take the record with 3 out
  show
  head REMOVE head:link      % take the first one out
  show
ENDROUTINE
ENDMODULE
```

<!-- file: ch12/T1203.out -->
```text
   1   2   3   4
  99   1   2   3   4
  99   1   2   4
   1   2   4
```

An empty list is a head that is `NIL`. `head REMOVE head:link` takes out the first record;
the head then points at the second.

### REMOVE of a record that is not in the list ends the program

<!-- file: ch12/T1208.PLNC -->
```text
MODULE notthere
TYPE node = RECORD
  INTEGER : num
  node POINTER : link
ENDRECORD
INTEGER ARRAY : stack(0:300)
node : n1, n2, stranger
node POINTER : head, q
PROGRAM : main
  INISTACK stack
  NIL =: head
  ADDR n1 =: q ; q APPEND head:link
  ADDR n2 =: q ; q APPEND head:link
  OUTPUT(1,'A','two records in the list$')
  NIL =: q
  q REMOVE head:link
  OUTPUT(1,'A','removing NIL did nothing$')
  ADDR stranger =: q
  q REMOVE head:link
  OUTPUT(1,'A','this line is never printed$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch12/T1208.out -->
```text
two records in the list
```

The manual says that removing with a `NIL` pointer does nothing (RM 4.6). The real library
does something else: it walks the list looking for the record, takes the `NIL` at the end of
the list for it, and reads and clears the word at address 4 - the `link` of a record at
address 0. On the machine that address is outside the program, and the program stops with
`PROTECT VIOLATION` (measured under SINTRAN III; `docs/real-compiler-faults.md` 3.8a). So
the second line is never printed: **do not REMOVE a `NIL` pointer.**

Removing a record that is not in the list **stops the program on the spot** too, with no
message: the library ends the program itself, and there is no error exit that a handler
could catch (`docs/host/measurements.md`, section 4). The same document reads from the
library's code that `APPEND` of a record that is already in the list ends the program in the
same way; that was not run here.

## Pointers to routines

A pointer can point at a routine. First a routine *type* is made with `TYPE`; `ADDR` takes
the routine's name **without parentheses**; the call is `IND(pointer)(parameters)`
(RM 7.1, 7.6):

<!-- file: ch12/T1204.PLNC -->
```text
MODULE rpointer
TYPE mathrtn = ROUTINE VOID,INTEGER (INTEGER)
INTEGER ARRAY : stack(0:300)
mathrtn POINTER : fp
INTEGER : i

ROUTINE VOID,INTEGER (INTEGER) : double(v)
  v * 2 RETURN
ENDROUTINE

ROUTINE VOID,INTEGER (INTEGER) : square(v)
  v * v RETURN
ENDROUTINE

ROUTINE VOID,VOID (mathrtn POINTER) : table(f)
  INTEGER : k
  FOR k IN 1:5 DO
    OUTPUT(1,'I4',IND(f)(k))
  ENDFOR
  OUTPUT(1,'A','$')
ENDROUTINE

PROGRAM : main
  INISTACK stack
  ADDR double =: fp
  OUTPUT(1,'I4',IND(fp)(21)) ; OUTPUT(1,'A','$')
  table(fp)
  ADDR square =: fp
  table(fp)
ENDROUTINE
ENDMODULE
```

<!-- file: ch12/T1204.out -->
```text
  42
   2   4   6   8  10
   1   4   9  16  25
```

`table` gets a routine as its parameter and calls it five times. Only routines at the outer
level of a module can be called this way, and not routines with an in-value (RM 7.3).

## Try it yourself

1. Take the numbers 42, 7, 19, 3, 25 and build a linked list that is in rising order at
   every moment. Print it.

<!-- file: ch12/T1209.PLNC -->
```text
MODULE sorted
% Exercise: read numbers from an array and build a list that is kept in
% rising order; then print it.
TYPE node = RECORD
  INTEGER : num
  node POINTER : link
ENDRECORD
INTEGER ARRAY : stack(0:300)
INTEGER ARRAY : heap(0:199)
INTEGER ARRAY : numbers := (42, 7, 19, 3, 25)
node POINTER : head, cur, last, q
INTEGER : i
PROGRAM : main
  INISTACK stack
  NIL =: head
  FOR i IN numbers DO
    NEW node IN heap =: q
    numbers(i) =: q.num
    NIL =: last
    FOR cur IN head:link DO
      WHILE cur.num < q.num
      cur =: last            % last = the record the new one goes behind
    ENDFOR
    IF last = NIL THEN
      q INSERT head:link
    ELSE
      last.link =: q.link
      q =: last.link
    ENDIF
  ENDFOR
  FOR cur IN head:link DO OUTPUT(1,'I4',cur.num) ENDFOR
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch12/T1209.out -->
```text
   3   7  19  25  42
```

   The inner `FOR` with a `WHILE` finds the last record that is smaller than the new one. If
   there is none, the new record goes to the front with `INSERT`. Otherwise it is linked in
   by hand, with two stores.

   This program was first written with an array called `input`. That is the name of a
   routine of the language, and the result was worse than a message: the compiler itself
   broke down. See `new-findings.md`, finding 6.

2. Build a list of the squares of 1 to 6 with `APPEND`. Then count the records and add
   them up with a `FOR` over the list.

<!-- file: ch12/T1213.PLNC -->
```text
MODULE counting
TYPE node = RECORD
  INTEGER : num
  node POINTER : link
ENDRECORD
INTEGER ARRAY : stack(0:300)
INTEGER ARRAY : heap(0:199)
node POINTER : head, cur, q
INTEGER : i, count, sum
PROGRAM : main
  INISTACK stack
  NIL =: head
  FOR i IN 1:6 DO
    NEW node IN heap =: q
    ASSERT q >< NIL
    i * i =: q.num
    q APPEND head:link
  ENDFOR
  0 =: count =: sum
  FOR cur IN head:link DO
    ++ count
    sum + cur.num =: sum
  ENDFOR
  OUTPUT(1,'I3',count) ; OUTPUT(1,'A',' records, sum') ; OUTPUT(1,'I4',sum)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch12/T1213.out -->
```text
  6 records, sum  91
```
