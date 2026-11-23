# 10. Routines

## What you will learn

- how to write a routine with parameters and a result;
- the **in-value**, PLANC's own idea: a value that flows *into* a routine from the left;
- `@`, the name of the in-value inside the routine;
- `RETURN` and the **out-value**;
- parameters that carry values back (`WRITE`);
- local data, routines inside routines, routines that call themselves;
- how to use a routine before it is written (`?`).

## The idea

A routine heading names everything in one line (RM 7.1):

```text
ROUTINE in-type, out-type (parameter types) : name(parameter names)
```

Take the first routine of the program below:

```text
ROUTINE VOID,INTEGER (INTEGER, INTEGER) : larger(a, b)
```

- `VOID` - it takes no in-value (more about that soon);
- `INTEGER` - it gives an INTEGER back, its **out-value**;
- `(INTEGER, INTEGER)` - it has two parameters, both INTEGER;
- `larger` is its name, and `a` and `b` are the names of the parameters.

The types and the names of the parameters stand in two separate lists. `VOID` means "none".

<!-- file: ch10/T1001.PLNC -->
```text
MODULE routines
INTEGER ARRAY : stack(0:300)
INTEGER : m

ROUTINE VOID,INTEGER (INTEGER, INTEGER) : larger(a, b)
  IF a > b THEN a RETURN ENDIF
  b RETURN
ENDROUTINE

ROUTINE VOID,VOID (INTEGER) : show(n)
  OUTPUT(1,'I6',n)
ENDROUTINE

ROUTINE VOID,VOID : newline
  OUTPUT(1,'A','$')
ENDROUTINE

PROGRAM : main
  INISTACK stack
  larger(3, 9) =: m
  show(m)
  show(larger(m, 20) + 1)
  show(larger(2, 1) * larger(5, 6))
  newline
ENDROUTINE
ENDMODULE
```

<!-- file: ch10/T1001.out -->
```text
     9    21    12
```

- `value RETURN` leaves the routine and hands the value back (RM 7.5). The value comes
  *before* the word, as with `=:`.
- A routine without an out-value ends at `RETURN` alone or at its `ENDROUTINE`.
- A routine without parameters is called by its name alone: `newline`. No empty parentheses.
- A call with an out-value can stand anywhere in an expression.
- `PROGRAM : main` is itself a routine, and so it ends with `ENDROUTINE`.

A routine must be declared **before** the line that calls it. The compiler reads the file
once, from the top.

## The in-value

In PLANC a value can flow into a routine from the left, the way it flows into `=:`. That
value is the **in-value**. Inside the routine it is called `@` (RM 7.2).

<!-- file: ch10/T1002.PLNC -->
```text
MODULE invalue
INTEGER ARRAY : stack(0:300)
INTEGER : n

ROUTINE INTEGER,INTEGER : twice
  @ * 2 RETURN
ENDROUTINE

ROUTINE INTEGER,VOID : show
  OUTPUT(1,'I6',@)
ENDROUTINE

ROUTINE INTEGER,INTEGER (INTEGER) : plus(k)
  @ + k RETURN
ENDROUTINE

PROGRAM : main
  INISTACK stack
  5 twice =: n
  n show
  5 twice twice show
  2 + 3 twice =: n ; n show  % only the 3 is the in-value of twice
  (2 + 3) twice show
  10 plus(4) show
  10 plus 4 show             % one parameter: the parentheses may go
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch10/T1002.out -->
```text
    10    20     8    10    14    14
```

- `ROUTINE INTEGER,INTEGER : twice` takes an INTEGER in and gives an INTEGER out. `5 twice`
  is 10.
- Calls chain from left to right: `5 twice twice show` is "take 5, double it, double it,
  show it". This is the same left-to-right reading as `2 + 3 =: a`.
- A routine can have an in-value *and* parameters: `10 plus(4)`.
- **With exactly one parameter the parentheses may be left out**: `10 plus 4`. Such a routine
  works like an operator of your own. You have used this form since chapter 1:
  `INISTACK stack` is a call with one parameter and no parentheses.

### What to notice: the in-value is only the nearest value

A call binds as tightly as `**`, strength 11 (RM 7.3). So in `2 + 3 twice` the in-value of
`twice` is 3 alone, and the result is 8. For "(2 + 3) doubled" you need the parentheses.

The same rule makes this line an error:

<!-- file: ch10/T1013.PLNC -->
```text
MODULE tootight
INTEGER ARRAY : stack(0:300)

ROUTINE INTEGER,INTEGER : twice
  @ * 2 RETURN
ENDROUTINE

ROUTINE INTEGER,VOID : show
  OUTPUT(1,'I6',@)
ENDROUTINE

PROGRAM : main
  INISTACK stack
  2 + 3 twice show
ENDROUTINE
ENDMODULE
```

<!-- file: ch10/T1013.diag -->
```text
     14/MAIN  *** ERROR   - ILLEGAL DATA TYPE "+"
     17 LINES COMPILED.       1 DIAGNOSTICS.
```

It is read as `2 + ((3 twice) show)`. `show` gives nothing back, so `+` has nothing to add.
Store the sum first and show it afterwards, as the program above does.

## Parameters that carry values back

A parameter is a copy. The routine works on its own copy and the caller's data-element is
not touched (RM 7.4). To get a value *back* through a parameter, declare it `WRITE`, or
`READ WRITE` if the routine also needs the value it had:

<!-- file: ch10/T1003.PLNC -->
```text
MODULE outparams
INTEGER ARRAY : stack(0:300)
INTEGER : q, r, x

ROUTINE VOID,VOID (INTEGER, INTEGER, INTEGER WRITE, INTEGER WRITE) : divide(a, b, quot, rest)
  a / b =: quot
  a MOD b =: rest
ENDROUTINE

ROUTINE VOID,VOID (INTEGER READ WRITE) : treble(v)
  v * 3 =: v
ENDROUTINE

PROGRAM : main
  INISTACK stack
  divide(47, 5, q, r)
  OUTPUT(1,'I4',q) ; OUTPUT(1,'I4',r)
  7 =: x
  treble(x)
  OUTPUT(1,'I4',x)
  treble x
  OUTPUT(1,'I4',x)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch10/T1003.out -->
```text
   9   2  21  63
```

`divide` gives two results back through `quot` and `rest`. `treble` reads `v`, changes it,
and the caller's `x` changes with it.

A plain parameter cannot even be stored into inside the routine. That and four other
mistakes:

<!-- file: ch10/T1004.PLNC -->
```text
MODULE badparams
INTEGER ARRAY : stack(0:300)
INTEGER : x

ROUTINE VOID,VOID (INTEGER) : readonly(v)
  v * 3 =: v
ENDROUTINE

ROUTINE VOID,VOID (INTEGER READ WRITE) : treble(v)
  v * 3 =: v
ENDROUTINE

ROUTINE VOID,INTEGER (INTEGER, INTEGER) : larger(a, b)
  IF a > b THEN a RETURN ENDIF
ENDROUTINE

PROGRAM : main
  INISTACK stack
  treble(7)
  treble(x + 1)
  larger(1) =: x
  larger(1, 2, 3) =: x
  larger =: x
ENDROUTINE
ENDMODULE
```

<!-- file: ch10/T1004.diag -->
```text
      6/READONLY  *** ERROR   - ILLEGAL DATA TYPE "V"
     15/LARGER  *** WARNING - ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN
     19/MAIN  *** ERROR   - INVALID ACTUAL PARAMETER, FORMAL PARAMETER DECLARED AS WRITE
     20/MAIN  *** ERROR   - INVALID ACTUAL PARAMETER, FORMAL PARAMETER DECLARED AS WRITE
     21/MAIN  *** ERROR   - INVALID PARAMETER LIST "LARGER"
     22/MAIN  *** ERROR   - INVALID PARAMETER LIST "LARGER"
     23/MAIN  *** ERROR   - EXPECTS "(" ILLEGAL SYNTAX "=:"
     23/MAIN  *** ERROR   - ILLEGAL SYNTAX "=:"
     26 LINES COMPILED.       8 DIAGNOSTICS.
```

- Line 6: a store into a parameter that is not `WRITE`.
- Line 15: `larger` has an out-value, but one way through it ends without a `RETURN`. Only a
  warning - and the caller would get rubbish.
- Lines 19 and 20: a `WRITE` parameter needs a data-element to write back into. A number or
  a sum will not do.
- Lines 21 and 22: too few and too many parameters.
- Line 23: the parentheses forgotten altogether.

## Local data, and routines that call themselves

Declarations at the top of a routine make data-elements that live only while the routine
runs. Each call gets fresh ones, on the stack (RM 8.6). That is what the stack array is for.

<!-- file: ch10/T1005.PLNC -->
```text
MODULE locals
INTEGER ARRAY : stack(0:300)

ROUTINE VOID,INTEGER (INTEGER) : factorial(n)
  IF n <= 1 THEN 1 RETURN ENDIF
  n * factorial(n - 1) RETURN
ENDROUTINE

ROUTINE VOID,INTEGER (INTEGER) : sumto(n)
  INTEGER : i, total         % these two live only while sumto runs
  0 =: total
  FOR i IN 1:n DO
    total + i =: total
  ENDFOR
  total RETURN
ENDROUTINE

PROGRAM : main
  INISTACK stack
  OUTPUT(1,'I8',factorial(10))
  OUTPUT(1,'I8',sumto(100))
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch10/T1005.out -->
```text
 3628800    5050
```

`factorial` calls itself (RM 7.7). Each call takes a little of the stack, so how deep a
routine may call itself depends on the size of the stack array.

### What to notice: a stack that is too small is not caught

This program has a stack of only 61 INTEGERs and calls 40 deep:

<!-- file: ch10/T1014.PLNC -->
```text
MODULE toodeep
INTEGER ARRAY : guard1(1:4) := (11, 22, 33, 44)
INTEGER ARRAY : stack(0:60)
INTEGER ARRAY : guard2(1:4) := (55, 66, 77, 88)
INTEGER : i

ROUTINE VOID,INTEGER (INTEGER) : depth(n)
  IF n = 0 THEN 0 RETURN ENDIF
  depth(n - 1) + 1 RETURN
ENDROUTINE

PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','5 calls deep:  ') ; OUTPUT(1,'I4',depth(5))
  OUTPUT(1,'A','$40 calls deep: ') ; OUTPUT(1,'I4',depth(40))
  OUTPUT(1,'A','$the array after the stack now holds:')
  FOR i IN guard2 DO OUTPUT(1,'I12',guard2(i)) ENDFOR
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch10/T1014.diag -->
```text
     21 LINES COMPILED.       0 DIAGNOSTICS.
```

The compiler has nothing to say. Run under the emulator, the program prints:

<!-- file: ch10/T1014.out -->
```text
5 calls deep:     5
40 calls deep: /100000/0
```

The 5-deep call gives 5. The 40-deep call runs past the end of the stack array: the
ND-500 sets its stack overflow status bit and, since no trap is switched on for it, builds
the routine's frame anyway, over whatever follows the stack. The second number comes out
as nonsense and the program stops before it prints the guard array. Nothing reported that
the stack was full. The manual says as much: the error condition `STACKERROR` is "not
implemented" (RM 6.8). Make the stack array generous.

### What to notice: no name hides another

In most languages a local name may be the same as an outer one and hides it. Not here
(RM 7.8, `docs/measurements/types-2026-10-12.md`, section 1):

<!-- file: ch10/T1010.PLNC -->
```text
MODULE hiding
INTEGER ARRAY : stack(0:300)
INTEGER : count, size

ROUTINE VOID,VOID : work
  INTEGER : count
  1 =: count
ENDROUTINE

ROUTINE VOID,VOID (INTEGER) : work2(count)
  OUTPUT(1,'I4',count)
ENDROUTINE

PROGRAM : main
  INISTACK stack
  work
ENDROUTINE
ENDMODULE
```

<!-- file: ch10/T1010.diag -->
```text
      3  *** WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED "SIZE"
      6/WORK  *** WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED "COUNT"
     10/WORK2  *** ERROR   - IDENTIFIER ALREADY SPECIFIED/DECLARED "COUNT"
     19 LINES COMPILED.       3 DIAGNOSTICS.
```

- Line 6: a local `count` when the module has a `count`: a warning.
- Line 10: a *parameter* `count`: an error.
- Line 3 is a bonus. `size` is taken too: `SIZE` is a routine of the language.

Two routines side by side may use the same local names and parameter names. Only a name
from *outside* is in the way.

## Arrays, records and text as parameters

<!-- file: ch10/T1009.PLNC -->
```text
MODULE bigparams
TYPE point = RECORD
  INTEGER : px, py
ENDRECORD
INTEGER ARRAY : stack(0:300)
INTEGER ARRAY : marks(1:8) := (4, 8, 15, 16, 23, 42, 1, 2)
point : corner
BYTES : word := 'planc'

ROUTINE VOID,INTEGER (INTEGER ARRAY) : total(v)
  INTEGER : k, t
  0 =: t
  FOR k IN v DO t + v(k) =: t ENDFOR
  OUTPUT(1,'A','[') ; OUTPUT(1,'I',MININDEX(v,1)) ; OUTPUT(1,'A',':')
  OUTPUT(1,'I',MAXINDEX(v,1)) ; OUTPUT(1,'A',']')
  t RETURN
ENDROUTINE

ROUTINE VOID,VOID (INTEGER ARRAY) : clear(v)
  INTEGER : k
  FOR k IN v DO 0 =: v(k) ENDFOR
ENDROUTINE

ROUTINE VOID,VOID (point WRITE, INTEGER) : place(pt, n)
  n =: pt.px
  n * 2 =: pt.py
ENDROUTINE

ROUTINE VOID,VOID (BYTES) : shout(t)
  INTEGER : k
  FOR k IN t DO OUTPUT(1,'B',t(k) - 32) ENDFOR
ENDROUTINE

PROGRAM : main
  INISTACK stack
  OUTPUT(1,'I5',total(marks)) ; OUTPUT(1,'A','$')
  OUTPUT(1,'I5',total(marks(2:4))) ; OUTPUT(1,'A','$')
  clear(marks(3:8))
  OUTPUT(1,'I5',total(marks)) ; OUTPUT(1,'A','$')
  place(corner, 21)
  OUTPUT(1,'I5',corner.px) ; OUTPUT(1,'I5',corner.py) ; OUTPUT(1,'A','$')
  shout(word) ; shout('abc') ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch10/T1009.out -->
```text
[1:8]  111
[2:4]   39
[1:8]   12
   21   42
PLANCABC
```

- An array parameter is written without bounds: `INTEGER ARRAY`. The routine finds the bounds
  of what it was given with `MININDEX` and `MAXINDEX`, or just uses `FOR k IN v`.
- A **part** of an array can be passed, and it keeps its index numbers: inside `total` the
  part `marks(2:4)` runs from 2 to 4, not from 1
  (`docs/measurements/backend-2026-10-11.md`, 1.15).
- Arrays and records are **not** copied. The routine works on the caller's own data
  (RM 7.4): `clear` sets six elements of `marks` to 0 although its parameter is not `WRITE`.
- A text literal can be passed where `BYTES` is expected.

## Routines inside routines

A routine may be declared inside another one. It can use the parameters and the local data
of the routine around it (RM 7.1):

<!-- file: ch10/T1006.PLNC -->
```text
MODULE inner
INTEGER ARRAY : stack(0:300)

ROUTINE VOID,VOID (INTEGER) : box(width)
  INTEGER : i

  ROUTINE VOID,VOID : edge
    INTEGER : k
    OUTPUT(1,'A','+')
    FOR k IN 1:width DO OUTPUT(1,'A','-') ENDFOR
    OUTPUT(1,'A','+$')
  ENDROUTINE

  ROUTINE VOID,VOID (INTEGER) : middle(rowno)
    OUTPUT(1,'A','|')
    OUTPUT(1,'I',rowno)
    OUTPUT(1,'A6','|')
    OUTPUT(1,'A','$')
  ENDROUTINE

  edge
  FOR i IN 1:2 DO middle(i) ENDFOR
  edge
ENDROUTINE

PROGRAM : main
  INISTACK stack
  box(6)
ENDROUTINE
ENDMODULE
```

<!-- file: ch10/T1006.out -->
```text
+------+
|1     |
|2     |
+------+
```

`edge` uses `width`, the parameter of `box`. The inner routines stand after the declarations
of `box` and before its first statement. The manual lists limits for inner routines: they
must not call themselves, and they cannot be reached through a pointer (RM 7.7; chapter 12).

## Using a routine before it is written: `?`

When two routines call each other, one of them must be called before its body has been seen.
A **predeclaration** tells the compiler the heading in advance: the heading with `?` after
the name, and no body (RM 3.16).

<!-- file: ch10/T1007.PLNC -->
```text
MODULE before
INTEGER ARRAY : stack(0:300)

ROUTINE VOID,BOOLEAN (INTEGER) : odd?

ROUTINE VOID,BOOLEAN (INTEGER) : even(n)
  IF n = 0 THEN TRUE RETURN ENDIF
  odd(n - 1) RETURN
ENDROUTINE

ROUTINE VOID,BOOLEAN (INTEGER) : odd(n)
  IF n = 0 THEN FALSE RETURN ENDIF
  even(n - 1) RETURN
ENDROUTINE

PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','10 is even: ') ; OUTPUT(1,'L',even(10))
  OUTPUT(1,'A','$7 is even:  ') ; OUTPUT(1,'L',even(7))
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch10/T1007.out -->
```text
10 is even: T
7 is even:  F
```

Without the predeclaration:

<!-- file: ch10/T1008.PLNC -->
```text
MODULE toosoon
INTEGER ARRAY : stack(0:300)

ROUTINE VOID,BOOLEAN (INTEGER) : even(n)
  IF n = 0 THEN TRUE RETURN ENDIF
  odd(n - 1) RETURN
ENDROUTINE

ROUTINE VOID,BOOLEAN (INTEGER) : odd(n)
  IF n = 0 THEN FALSE RETURN ENDIF
  even(n - 1) RETURN
ENDROUTINE

PROGRAM : main
  INISTACK stack
  OUTPUT(1,'L',even(10))
ENDROUTINE
ENDMODULE
```

<!-- file: ch10/T1008.diag -->
```text
      6/EVEN  *** ERROR   - ILLEGAL SYNTAX "ODD"
      7/EVEN  *** WARNING - ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN
     19 LINES COMPILED.       2 DIAGNOSTICS.
```

The message for a routine that is not known yet is `ILLEGAL SYNTAX` with its name.

## Names made of signs

A routine name may be made of operator characters only (RM 7.1). With an in-value and one
parameter such a routine is a new operator:

<!-- file: ch10/T1012.PLNC -->
```text
MODULE opnames
INTEGER ARRAY : stack(0:300)
INTEGER : n

ROUTINE INTEGER,INTEGER (INTEGER) : +++(k)
  @ * 10 + k RETURN
ENDROUTINE

ROUTINE VOID,INTEGER (INTEGER, INTEGER) : larger(a, b)
  IF a > b THEN a RETURN ENDIF
  b RETURN
ENDROUTINE

PROGRAM : main
  INISTACK stack
  1 +++ 2 +++ 3 =: n
  OUTPUT(1,'I6',n)
  larger(1, 2)               % the result is not used: no message
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch10/T1012.out -->
```text
   123
```

`1 +++ 2 +++ 3` builds 123. The call of `larger` on the next line throws its out-value away.
For a routine of your own that is allowed, and no message is given.

## Try it yourself

1. Write the greatest common divisor of two numbers twice: with a loop, and as a routine
   that calls itself.
2. Write `n choose k` (how many ways to pick k things out of n) as a routine with an
   in-value, so that it can be called as `5 choose 2`.

<!-- file: ch10/T1011.PLNC -->
```text
MODULE gcds
% Exercise: the greatest common divisor, once with a loop and once by a
% routine that calls itself. And a routine with an in-value: n choose.
INTEGER ARRAY : stack(0:300)

ROUTINE VOID,INTEGER (INTEGER, INTEGER) : gcdloop(a, b)
  INTEGER : p, q
  a =: p ; b =: q
  DO
    WHILE q >< 0
    p MOD q :=: q =: p       % q gets the rest, p gets the old q
  ENDDO
  p RETURN
ENDROUTINE

ROUTINE VOID,INTEGER (INTEGER, INTEGER) : gcd(a, b)
  IF b = 0 THEN a RETURN ENDIF
  gcd(b, a MOD b) RETURN
ENDROUTINE

ROUTINE INTEGER,INTEGER (INTEGER) : choose(k)
  INTEGER : i, c
  1 =: c
  FOR i IN 1:k DO
    c * (@ - k + i) / i =: c
  ENDFOR
  c RETURN
ENDROUTINE

PROGRAM : main
  INISTACK stack
  OUTPUT(1,'I6',gcdloop(1071, 462))
  OUTPUT(1,'I6',gcd(1071, 462))
  OUTPUT(1,'I6',5 choose 2)
  OUTPUT(1,'I6',10 choose 3)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch10/T1011.out -->
```text
    21    21    10   120
```

   Look at the line `p MOD q :=: q =: p` in `gcdloop`. It is the swap of chapter 3, doing two
   jobs in one statement.
