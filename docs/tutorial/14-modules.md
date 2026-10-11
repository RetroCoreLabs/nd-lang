# 14. Modules

## What you will learn

- how to split a program into several modules;
- `EXPORT`, to let other modules use a name;
- `IMPORT`, to use a name of another module;
- where `CONSTANT` and `TYPE` go when several modules need them;
- what the compiler checks between modules, and what it leaves to the linker.

## The idea

So far every program was one module. A real program is many, and each can be compiled on its
own (RM 8.1, 8.5). A module is also a wall: **what is declared in a module is known only
there**, unless the module exports it.

- `EXPORT name, name ...` at the top of a module says: these names may be used from outside
  (RM 8.3).
- `IMPORT (declaration), (declaration) ...` in another module says: these names come from
  elsewhere, and this is what they look like.

<!-- file: ch14/T1401.PLNC -->
```text
MODULE counter
EXPORT count, bump, reset
INTEGER : count
INTEGER : steps              % not exported: only this module can use it

ROUTINE VOID,VOID (INTEGER) : bump(by)
  count + by =: count
  steps + 1 =: steps
ENDROUTINE

ROUTINE VOID,INTEGER : reset
  INTEGER : was
  steps =: was
  0 =: count =: steps
  was RETURN
ENDROUTINE
ENDMODULE

MODULE user
IMPORT (INTEGER : count), (ROUTINE VOID,VOID (INTEGER) : bump)
IMPORT (ROUTINE VOID,INTEGER : reset)
INTEGER ARRAY : stack(0:300)
INTEGER : n
PROGRAM : main
  INISTACK stack
  bump(5) ; bump(10) ; bump(1)
  OUTPUT(1,'A','count is') ; OUTPUT(1,'I4',count)
  reset =: n
  OUTPUT(1,'A','$it took') ; OUTPUT(1,'I2',n) ; OUTPUT(1,'A',' steps')
  OUTPUT(1,'A','$count is now') ; OUTPUT(1,'I2',count) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch14/T1401.out -->
```text
count is  16
it took 3 steps
count is now 0
```

- The module `counter` has no `PROGRAM`. Only one module of a program has the main program.
- `counter` exports a data-element and two routines. `steps` is not exported: nothing
  outside can touch it. That is how a module keeps its own data safe.
- In the `IMPORT`, each thing is written as it was declared, in its own parentheses. A
  routine is imported with its heading, but **without** the names of its parameters:
  `(ROUTINE VOID,VOID (INTEGER) : bump)`.
- An imported array must be given with its bounds
  (`docs/measurements/backend-2026-10-11.md`, 1.21).

Here the two modules stand in one file. They could as well be two files, compiled apart and
put together by the linker (`docs/measurements/backend-2026-10-11.md`, 1.11).

## What to notice

### The order at the top of a module

<!-- file: ch14/T1403.PLNC -->
```text
MODULE counter
EXPORT count, missing
INTEGER : count
INTEGER : steps
ENDMODULE

MODULE user
INTEGER ARRAY : stack(0:300)
IMPORT (INTEGER : count)
INTEGER : n
PROGRAM : main
  INISTACK stack
  steps =: n
ENDROUTINE
ENDMODULE
```

<!-- file: ch14/T1403.diag -->
```text
      5  *** WARNING - IDENTIFIER IN EXPORT, BUT NO DECLARATION "MISSING"
      9  *** ERROR   - MISPLACED STATEMENT "IMPORT"
     13/MAIN  *** ERROR   - NOT PREVIOUSLY DECLARED "STEPS"
     13/MAIN  *** ERROR   - EXPECTS ":" ILLEGAL SYNTAX "=:"
     13/MAIN  *** WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED "=:"
     13/MAIN  *** WARNING - EXPRESSION DOES NOT STORE A VALUE
     16 LINES COMPILED.       6 DIAGNOSTICS.
```

- Line 5 (reported at the `ENDMODULE`): `missing` is exported but never declared. Only a
  warning.
- Line 9: `IMPORT` after a data declaration is misplaced. The order is: `EXPORT`, then
  `TYPE` and `IMPORT`, then data, then routines
  (`docs/measurements/backend-2026-10-11.md`, 1.17).
- Line 13: `steps` belongs to the other module and was not exported. In `user` it does not
  exist.

### Nobody checks that the two sides agree

The compiler believes the `IMPORT`. It does not look into the other module to see whether
the name is exported there, or whether the types match; for modules compiled apart it could
not (RM 8.3). A name that no module exports is found only when the program is linked:

<!-- file: ch14/T1404.PLNC -->
```text
MODULE user
IMPORT (INTEGER : nowhere), (ROUTINE VOID,VOID : nobody)
INTEGER ARRAY : stack(0:300)
PROGRAM : main
  INISTACK stack
  nobody
  OUTPUT(1,'I4',nowhere)
ENDROUTINE
ENDMODULE
```

<!-- file: ch14/T1404.diag -->
```text
     10 LINES COMPILED.       0 DIAGNOSTICS.
```

No complaint from the compiler. The linker then said:

<!-- file: ch14/T1404.link -->
```text
2 undefined entries on current domain.
Undefined entries: 2
NOBODY............./pppp.......22B P01
NOWHERE............/pppp.......47B P01
```

and no program was made. Note the capitals: outside the compiler, names are in upper case.

A wrong *type* in an `IMPORT` is found by nobody, not even when both modules stand in the
same file. Here an INTEGER is imported as an `INTEGER1`, and a routine with two parameters
as a routine with one:

<!-- file: ch14/T1406.PLNC -->
```text
MODULE owner
EXPORT amount, addto
INTEGER : amount := 1000
ROUTINE VOID,VOID (INTEGER, INTEGER) : addto(a, b)
  amount + a + b =: amount
ENDROUTINE
ENDMODULE

MODULE wrong
IMPORT (INTEGER1 : amount), (ROUTINE VOID,VOID (INTEGER) : addto)
INTEGER ARRAY : stack(0:300)
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','amount, read as one byte:') ; OUTPUT(1,'I5',amount)
  addto(1)
  OUTPUT(1,'A','$after addto(1), one parameter short:') ; OUTPUT(1,'I5',amount)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch14/T1406.diag -->
```text
     20 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch14/T1406.out -->
```text
amount, read as one byte:    0
after addto(1), one parameter short:    8
```

No message from the compiler, none from the linker, and two wrong numbers: `amount` holds
1000, and 1000 + 1 is not 8. Keep the import declarations of a module in one include file
that is written once and used by everybody (chapter 15).

## CONSTANT and TYPE for all modules

A `TYPE` made inside one module is not known in the next module of the file
(`docs/measurements/backend-2026-10-11.md`, 1.17). But `TYPE` and `CONSTANT` may stand
**before the first module**. Then every module of the file knows them (RM 8.5):

<!-- file: ch14/T1402.PLNC -->
```text
CONSTANT rows = 3
TYPE point = RECORD
  INTEGER : px, py
ENDRECORD

MODULE geometry
EXPORT moveby, origin
point : origin
ROUTINE VOID,VOID (point WRITE, INTEGER) : moveby(pt, by)
  pt.px + by =: pt.px
  pt.py + by =: pt.py
ENDROUTINE
ENDMODULE

MODULE drawing
IMPORT (ROUTINE VOID,VOID (point WRITE, INTEGER) : moveby), (point : origin)
INTEGER ARRAY : stack(0:300)
point ARRAY : dots(1:rows)
INTEGER : i
PROGRAM : main
  INISTACK stack
  FOR i IN 1:rows DO
    origin =: dots(i)
    moveby(dots(i), i * 10)
    OUTPUT(1,'I4',dots(i).px) ; OUTPUT(1,'I4',dots(i).py) ; OUTPUT(1,'A','$')
  ENDFOR
ENDROUTINE
ENDMODULE
```

<!-- file: ch14/T1402.out -->
```text
  10  10
  20  20
  30  30
```

`point` and `rows` are written once and used in both modules. Remember from chapter 10 that
a record parameter is not copied: `moveby` changes the record of the caller.

That routine was first called `shift`. `SHIFT` is an operator of the language, so the name
was taken, and one wrong name gave twenty messages. The list of names that the language
uses for itself is long: `BITS`, `CONVERT`, `OVERFLOW`, `SHIFT`, `SIZE`, `INPUT` were all
run into while this tutorial was written. Chapter 15 comes back to it.

## Try it yourself

1. Write a stack of numbers as a module of its own. Export `push`, `pop` and `depth`, and
   keep the array and its top inside. `pop` from an empty stack shall fail with an error
   code.

<!-- file: ch14/T1405.PLNC -->
```text
MODULE stackmod
% Exercise: a stack of numbers in a module of its own. Only push, pop and
% depth are exported; the array and its top are hidden.
EXPORT push, pop, depth
INTEGER ARRAY : items(1:10)
INTEGER : top := 0

ROUTINE VOID,VOID (INTEGER) : push(v)
  IF top >= 10 THEN 1 ERRETURN ENDIF
  top + 1 =: top
  v =: items(top)
ENDROUTINE

ROUTINE VOID,INTEGER : pop
  IF top = 0 THEN 2 ERRETURN ENDIF
  top - 1 =: top
  items(top + 1) RETURN
ENDROUTINE

ROUTINE VOID,INTEGER : depth
  top RETURN
ENDROUTINE
ENDMODULE

MODULE usestack
IMPORT (ROUTINE VOID,VOID (INTEGER) : push), (ROUTINE VOID,INTEGER : pop)
IMPORT (ROUTINE VOID,INTEGER : depth)
INTEGER ARRAY : stack(0:300)
INTEGER : i, v
PROGRAM : main
  LABEL : empty
  INISTACK stack
  ON ROUTINEERROR DO
    OUTPUT(1,'A','$the stack is empty (error') ; OUTPUT(1,'I2',ERRCODE)
    OUTPUT(1,'A',')$')
    GO empty
  ENDON
  FOR i IN 1:4 DO push(i * i) ENDFOR
  OUTPUT(1,'A','depth') ; OUTPUT(1,'I2',depth) ; OUTPUT(1,'A',':')
  DO
    pop =: v
    OUTPUT(1,'I4',v)
  ENDDO
  empty : ;
ENDROUTINE
ENDMODULE
```

<!-- file: ch14/T1405.out -->
```text
depth 4:  16   9   4   1
the stack is empty (error 2)
```

   The main program does not know how the numbers are kept, and cannot break it. It pops
   until `pop` fails, and its handler jumps out of the loop.

2. Add a routine `peek` to the module that gives the top number without taking it off. What
   are the three places you must touch?

<!-- file: ch14/T1407.PLNC -->
```text
MODULE stackmod2
% Exercise: the stack module with a routine peek. The three places: the
% EXPORT, the routine itself, and the IMPORT of the module that uses it.
EXPORT push, pop, depth, peek
INTEGER ARRAY : items(1:10)
INTEGER : top := 0

ROUTINE VOID,VOID (INTEGER) : push(v)
  IF top >= 10 THEN 1 ERRETURN ENDIF
  top + 1 =: top
  v =: items(top)
ENDROUTINE

ROUTINE VOID,INTEGER : pop
  IF top = 0 THEN 2 ERRETURN ENDIF
  top - 1 =: top
  items(top + 1) RETURN
ENDROUTINE

ROUTINE VOID,INTEGER : peek
  IF top = 0 THEN 2 ERRETURN ENDIF
  items(top) RETURN
ENDROUTINE

ROUTINE VOID,INTEGER : depth
  top RETURN
ENDROUTINE
ENDMODULE

MODULE usepeek
IMPORT (ROUTINE VOID,VOID (INTEGER) : push), (ROUTINE VOID,INTEGER : pop)
IMPORT (ROUTINE VOID,INTEGER : depth), (ROUTINE VOID,INTEGER : peek)
INTEGER ARRAY : stack(0:300)
INTEGER : i, v
PROGRAM : main
  LABEL : empty
  INISTACK stack
  ON ROUTINEERROR DO
    OUTPUT(1,'A','$the stack is empty (error') ; OUTPUT(1,'I2',ERRCODE)
    OUTPUT(1,'A',')$')
    GO empty
  ENDON
  FOR i IN 1:4 DO push(i * i) ENDFOR
  OUTPUT(1,'A','on top:') ; OUTPUT(1,'I3',peek) ; OUTPUT(1,'I3',peek)
  OUTPUT(1,'A','$depth') ; OUTPUT(1,'I2',depth) ; OUTPUT(1,'A',':')
  DO
    pop =: v
    OUTPUT(1,'I4',v)
  ENDDO
  empty : ;
ENDROUTINE
ENDMODULE
```

<!-- file: ch14/T1407.out -->
```text
on top: 16 16
depth 4:  16   9   4   1
the stack is empty (error 2)
```
