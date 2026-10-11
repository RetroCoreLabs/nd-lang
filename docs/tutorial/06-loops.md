# 6. Loops

## What you will learn

- `DO` ... `ENDDO`, the loop that goes on until you leave it;
- `WHILE`, the way out of a loop;
- `FOR` over a range, over a list, and backwards;
- `EXITWHILE` and `EXITFOR`, for "what to do on the way out";
- `GO` and labels.

## The idea

PLANC has two loops. `DO` ... `ENDDO` runs its statements again and again and has no end of
its own (RM 6.4). `FOR` ... `ENDFOR` runs them once for each value of a list (RM 6.5).

The way out of either is the statement `WHILE`. It is not the start of a loop, as in other
languages. It is a gate **inside** a loop: when its condition is true the loop goes on, when
it is false the loop is left (RM 6.6). It can stand at the top, at the bottom, in the middle,
and more than once.

## DO and WHILE

<!-- file: ch06/T0601.PLNC -->
```text
MODULE doloop
INTEGER ARRAY : stack(0:300)
INTEGER : n
PROGRAM : main
  INISTACK stack
  1 =: n
  DO
    WHILE n < 100            % test first: leave when n has grown past 99
    OUTPUT(1,'I4',n)
    n * 2 =: n
  ENDDO
  OUTPUT(1,'A','$stopped at') ; OUTPUT(1,'I4',n) ; OUTPUT(1,'A','$')
  DO
    OUTPUT(1,'I4',n)
    n / 3 =: n
    WHILE n > 0              % test last: the body always runs once
  ENDDO
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch06/T0601.out -->
```text
   1   2   4   8  16  32  64
stopped at 128
 128  42  14   4   1
```

The first loop tests before it prints, so it may run zero times. The second tests at the
bottom, so it runs at least once. It is the same statement in a different place.

A `DO` loop with no `WHILE` and no `GO` out of it never ends.

`WHILE` belongs to a loop. Outside one it is an error:

<!-- file: ch06/T0610.PLNC -->
```text
MODULE nowhile
INTEGER ARRAY : stack(0:300)
INTEGER : n := 3
PROGRAM : main
  INISTACK stack
  WHILE n > 0
  n - 1 =: n
  EXITFOR
  ENDDO
ENDROUTINE
ENDMODULE
```

<!-- file: ch06/T0610.diag -->
```text
      6/MAIN  *** ERROR   - MISPLACED STATEMENT "WHILE"
      8/MAIN  *** ERROR   - ILLEGAL SYNTAX "EXITFOR"
      9/MAIN  *** ERROR   - ILLEGAL SYNTAX "ENDDO"
     12 LINES COMPILED.       3 DIAGNOSTICS.
```

## FOR

```text
FOR name IN list DO
  statements
ENDFOR
```

The simplest list is a range, `first:last`:

<!-- file: ch06/T0602.PLNC -->
```text
MODULE forloop
INTEGER ARRAY : stack(0:300)
INTEGER : i, n, sum
PROGRAM : main
  INISTACK stack
  0 =: sum
  FOR i IN 1:10 DO
    sum + i =: sum
  ENDFOR
  OUTPUT(1,'A','sum of 1 to 10:') ; OUTPUT(1,'I4',sum)
  OUTPUT(1,'A','$i after the loop:') ; OUTPUT(1,'I4',i)
  4 =: n
  OUTPUT(1,'A','$n to n+3:')
  FOR i IN n:n+3 DO
    OUTPUT(1,'I3',i)
    100 =: n                 % changing n now does not change the loop
  ENDFOR
  OUTPUT(1,'A','$5 to 1:')
  FOR i IN 5:1 DO
    OUTPUT(1,'I3',i)
  ENDFOR
  OUTPUT(1,'A',' (nothing: the range is empty)$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch06/T0602.out -->
```text
sum of 1 to 10:  55
i after the loop:  11
n to n+3:  4  5  6  7
5 to 1: (nothing: the range is empty)
```

- The control data-element (`i` here) is an ordinary data-element. You declare it yourself.
- The ends of the range may be worked out: `n:n+3`. They are worked out **once**, when the
  loop starts. Setting `n` to 100 inside the loop changes nothing.
- A range whose end is below its start is empty. The statements are not run at all.

The list can hold single values and several ranges, in any order. `REVERSE` runs each range
backwards:

<!-- file: ch06/T0603.PLNC -->
```text
MODULE forlist
INTEGER ARRAY : stack(0:300)
INTEGER : i, n := 40
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','a list:        ')
  FOR i IN 1, 5, 15, 3 DO OUTPUT(1,'I3',i) ENDFOR
  OUTPUT(1,'A','$mixed:         ')
  FOR i IN 1:3, 7, n, 10:12 DO OUTPUT(1,'I3',i) ENDFOR
  OUTPUT(1,'A','$backwards:     ')
  FOR i IN REVERSE 1:5 DO OUTPUT(1,'I3',i) ENDFOR
  OUTPUT(1,'A','$i after it:    ') ; OUTPUT(1,'I3',i)
  OUTPUT(1,'A','$mixed backwards:')
  FOR i IN REVERSE 1:3, 7, 10:12 DO OUTPUT(1,'I3',i) ENDFOR
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch06/T0603.out -->
```text
a list:          1  5 15  3
mixed:           1  2  3  7 40 10 11 12
backwards:       5  4  3  2  1
i after it:      0
mixed backwards:  3  2  1  7 12 11 10
```

Look at the last line. `REVERSE` turned each *range* round - `1:3` became 3 2 1, `10:12`
became 12 11 10 - but the items of the list are still taken from left to right (RM 6.5).

## What to notice

**The control data-element after the loop.** The manual says its value is then
"unpredictable" (RM 6.5). On this compiler it was 11 after `FOR i IN 1:10` and 0 after
`REVERSE 1:5`: one step past the end
(`docs/measurements/backend-2026-10-11.md`, 1.9). Do not build on it.

**`WHILE` works in a `FOR` too**, and it leaves the whole loop, not just one turn.

## On the way out: EXITWHILE and EXITFOR

A loop can end in two ways: a `WHILE` said stop, or the `FOR` list ran out. Often you want
to do one thing in the first case and another in the second. Each case has its own group of
statements at the end of the loop (RM 6.5, 6.6):

<!-- file: ch06/T0604.PLNC -->
```text
MODULE exits
INTEGER ARRAY : stack(0:300)
INTEGER : n, d
PROGRAM : main
  INISTACK stack
  FOR n IN 91, 97 DO
    OUTPUT(1,'I4',n)
    FOR d IN 2:n-1 DO
      WHILE n MOD d >< 0     % go on only while d does not divide n
    EXITWHILE
      OUTPUT(1,'A',' can be divided by') ; OUTPUT(1,'I3',d) ; OUTPUT(1,'A','$')
    EXITFOR
      OUTPUT(1,'A',' is a prime$')
    ENDFOR
  ENDFOR
ENDROUTINE
ENDMODULE
```

<!-- file: ch06/T0604.out -->
```text
  91 can be divided by  7
  97 is a prime
```

For 91 the `WHILE` stopped the inner loop at `d` = 7, so the `EXITWHILE` group ran. For 97 no
`d` divided, the list ran out, and the `EXITFOR` group ran. Only one of the two groups ever
runs. Here `EXITWHILE` is written first. The real compiler also took the two groups in the
other order (probe `tests/oracle/be/BE09.PLNC`).

A loop may have several `WHILE` statements, also inside an `IF`. They share the one
`EXITWHILE` group:

<!-- file: ch06/T0605.PLNC -->
```text
MODULE whiles
INTEGER ARRAY : stack(0:300)
INTEGER : i, sum
PROGRAM : main
  INISTACK stack
  0 =: sum ; 0 =: i
  DO
    i + 1 =: i
    WHILE i <= 20            % first way out
    IF i MOD 2 = 0 THEN
      sum + i =: sum
      WHILE sum < 30         % second way out, inside an IF
    ENDIF
  EXITWHILE
    OUTPUT(1,'A','left the loop with i =') ; OUTPUT(1,'I3',i)
    OUTPUT(1,'A',' and sum =') ; OUTPUT(1,'I3',sum) ; OUTPUT(1,'A','$')
  ENDDO
ENDROUTINE
ENDMODULE
```

<!-- file: ch06/T0605.out -->
```text
left the loop with i = 10 and sum = 30
```

## Loops inside loops

<!-- file: ch06/T0608.PLNC -->
```text
MODULE times
INTEGER ARRAY : stack(0:300)
INTEGER : row, col
PROGRAM : main
  INISTACK stack
  FOR row IN 1:5 DO
    FOR col IN 1:5 DO
      OUTPUT(1,'I4',row * col)
    ENDFOR
    OUTPUT(1,'A','$')
  ENDFOR
ENDROUTINE
ENDMODULE
```

<!-- file: ch06/T0608.out -->
```text
   1   2   3   4   5
   2   4   6   8  10
   3   6   9  12  15
   4   8  12  16  20
   5  10  15  20  25
```

## GO and labels

`GO name` jumps to the statement that carries the label `name` (RM 6.1). A label is a name
and a colon in front of a statement. Labels must be declared, with `LABEL`, among the
declarations of the routine (RM 3.9):

<!-- file: ch06/T0606.PLNC -->
```text
MODULE jumps
INTEGER ARRAY : stack(0:300)
INTEGER : n
PROGRAM : main
  LABEL : again, done
  INISTACK stack
  0 =: n
  again : n + 1 =: n
  OUTPUT(1,'I3',n)
  IF n < 5 THEN GO again ENDIF
  DO
    n + 10 =: n
    IF n > 30 THEN GO done ENDIF
  ENDDO
  OUTPUT(1,'A','$this line is jumped over')
  done : OUTPUT(1,'A','$done at') ; OUTPUT(1,'I3',n) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch06/T0606.out -->
```text
  1  2  3  4  5
done at 35
```

`GO` is the third way out of a loop. The `LABEL` declaration stands before `INISTACK`, with
the other declarations of the routine.

Forget the declaration and the messages do not say what is missing:

<!-- file: ch06/T0607.PLNC -->
```text
MODULE nolabel
INTEGER ARRAY : stack(0:300)
INTEGER : n
PROGRAM : main
  INISTACK stack
  0 =: n
  again : n + 1 =: n
  IF n < 5 THEN GO again ENDIF
ENDROUTINE
ENDMODULE
```

<!-- file: ch06/T0607.diag -->
```text
      7/MAIN  *** ERROR   - ILLEGAL SYNTAX "AGAIN"
      8/MAIN  *** ERROR   - ILLEGAL SYNTAX "AGAIN"
      8/MAIN  *** ERROR   - ILLEGAL DATA TYPE "GO"
      8/MAIN  *** ERROR   - EXPECTS "ENDIF" ILLEGAL SYNTAX "GO"
      8/MAIN  *** ERROR   - ILLEGAL SYNTAX "AGAIN"
      8/MAIN  *** ERROR   - ILLEGAL DATA TYPE "GO"
     11 LINES COMPILED.       6 DIAGNOSTICS.
```

`ILLEGAL SYNTAX "AGAIN"` on a line that starts with `again :` means "I do not know this
label".

## Try it yourself

1. Print n! (1 * 2 * ... * n) for n = 1 to 14. Where does it go wrong, and why?

<!-- file: ch06/T0609.PLNC -->
```text
MODULE factor
% Exercise: print n! for n = 1 to 14. Where does it go wrong, and why?
INTEGER ARRAY : stack(0:300)
INTEGER : n, f
PROGRAM : main
  INISTACK stack
  1 =: f
  FOR n IN 1:14 DO
    f * n =: f
    OUTPUT(1,'I3',n) ; OUTPUT(1,'I14',f) ; OUTPUT(1,'A','$')
  ENDFOR
ENDROUTINE
ENDMODULE
```

<!-- file: ch06/T0609.out -->
```text
  1             1
  2             2
  3             6
  4            24
  5           120
  6           720
  7          5040
  8         40320
  9        362880
 10       3628800
 11      39916800
 12     479001600
 13    1932053504
 14    1278945280
```

   12! is right. 13! is 6227020800, which does not fit in 32 bits, and no error is given:
   the program prints what is left of the number (chapter 3).

2. Start at 27. If the number is even, halve it. If it is odd, treble it and add 1. How many
   steps until you reach 1, and how high does it climb?

<!-- file: ch06/T0611.PLNC -->
```text
MODULE collatz
% Exercise: start at 27; halve an even number, treble an odd one and add 1.
% How many steps until 1, and how high does it climb?
INTEGER ARRAY : stack(0:300)
INTEGER : n, steps, top
PROGRAM : main
  INISTACK stack
  27 =: n =: top
  0 =: steps
  DO
    WHILE n >< 1
    IF n MOD 2 = 0 THEN n / 2 =: n ELSE 3 * n + 1 =: n ENDIF
    IF n > top THEN n =: top ENDIF
    ++ steps
  ENDDO
  OUTPUT(1,'I4',steps) ; OUTPUT(1,'A',' steps, highest value') ; OUTPUT(1,'I5',top)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch06/T0611.out -->
```text
 111 steps, highest value 9232
```
