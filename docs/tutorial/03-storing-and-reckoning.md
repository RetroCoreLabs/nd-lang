# 3. Storing and reckoning

## What you will learn

- the store operator `=:` and why a PLANC statement is read from left to right;
- how one statement can store several times;
- the change operator `:=:` and how to swap two values;
- the arithmetic operators and which of them is done first;
- what whole-number division does with negative numbers;
- what happens when a number gets too big, or when you divide by zero.

## The idea

Most languages write "place = value". PLANC writes it the other way round:

```text
2 + 3 =: a
```

Read it as it stands: *take 2, add 3, store the result in `a`.* The statement tells the
story in the order the machine does it. That is the whole trick, and after a day it reads
naturally.

PLANC has no "assignment statement". A statement is an **expression** - a sum that is worked
out - and `=:` is an operator inside it, like `+`. It stores the value that has been worked
out so far, and *the value stays there* for whatever comes next (RM 5.1). So a statement can
store more than once.

## Storing

<!-- file: ch03/T0301.PLNC -->
```text
MODULE store
INTEGER ARRAY : stack(0:300)
INTEGER : a, b, c
PROGRAM : main
  INISTACK stack
  2 + 3 =: a                 % work out 2 + 3, then put it in a
  OUTPUT(1,'I4',a)
  9 =: a =: b                % one value, two places
  OUTPUT(1,'I4',a) ; OUTPUT(1,'I4',b)
  5 =: a
  a =: b + 1 =: c            % b gets 5, then 5 + 1 goes on to c
  OUTPUT(1,'I4',b) ; OUTPUT(1,'I4',c)
  2 * a =: b + 1 =: c        % b gets 10, c gets 11
  OUTPUT(1,'I4',b) ; OUTPUT(1,'I4',c)
  (a =: b) + 1 =: c          % the same thing with parentheses
  OUTPUT(1,'I4',b) ; OUTPUT(1,'I4',c)
ENDROUTINE
ENDMODULE
```

<!-- file: ch03/T0301.out -->
```text
   5   9   9   5   6  10  11   5   6
```

Take the third statement slowly, with `a` = 5:

```text
a =: b + 1 =: c
```

1. The value is `a`, that is 5.
2. `=: b` stores 5 in `b`. The value is still 5.
3. `+ 1` makes it 6.
4. `=: c` stores 6 in `c`.

So `b` is 5 and `c` is 6. The store takes exactly **one** name on its right. It does not
swallow the `+ 1` (`docs/measurements/expressions-2026-10-11.md`, probe EXP01).

Everything to the *left* of `=:` is worked out before the store: `2 * a =: b` stores 10.

## The change operator and the swap

`:=:` stores just like `=:`. The difference is what value goes on afterwards: it is the value
the place held **before** the store (RM 5.1).

<!-- file: ch03/T0302.PLNC -->
```text
MODULE change
INTEGER ARRAY : stack(0:300)
INTEGER : a, b, c
PROGRAM : main
  INISTACK stack
  3 =: a ; 4 =: b
  a :=: b                    % b gets 3; the old 4 is not stored anywhere
  OUTPUT(1,'I4',a) ; OUTPUT(1,'I4',b)
  3 =: a ; 4 =: b
  a :=: b =: a               % b gets 3, the old 4 goes on into a: a swap
  OUTPUT(1,'I4',a) ; OUTPUT(1,'I4',b)
  1 =: a ; 2 =: b ; 3 =: c
  a :=: b :=: c =: a         % turn three values round
  OUTPUT(1,'I4',a) ; OUTPUT(1,'I4',b) ; OUTPUT(1,'I4',c)
ENDROUTINE
ENDMODULE
```

<!-- file: ch03/T0302.out -->
```text
   3   3   4   3   3   1   2
```

- `a :=: b` alone is **not** a swap. `b` gets 3. The old 4 is the value that goes on - and
  nothing takes it. `a` is still 3. The compiler gives no warning.
- `a :=: b =: a` is the swap. `b` gets 3, the old 4 goes on, `=: a` stores it.
- The chain can be longer: `a :=: b :=: c =: a` moves three values one place round.

## Arithmetic

| Operator | Meaning | Strength |
|---|---|---|
| `**` | to the power of | 11 |
| `MOD` | remainder after division | 11 |
| `ABS` | value without its sign | 11 |
| `-` in front of a value | minus | 10 |
| `++` `--` in front of a name | add one, take one away | 10 |
| `*` `/` | times, divided by | 9 |
| `+` `-` | plus, minus | 8 |
| `SHIFT` | move the bits left (or right, for a negative count) | 8 |
| `=:` `:=:` | store, change | 1 |

The stronger operator is done first. Operators of the same strength are done from left to
right. Parentheses come before everything (RM 5.2).

<!-- file: ch03/T0303.PLNC -->
```text
MODULE strength
INTEGER ARRAY : stack(0:300)
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','2+3*4       ') ; OUTPUT(1,'I6',2+3*4)
  OUTPUT(1,'A','$(2+3)*4     ') ; OUTPUT(1,'I6',(2+3)*4)
  OUTPUT(1,'A','$10-4-3      ') ; OUTPUT(1,'I6',10-4-3)
  OUTPUT(1,'A','$2*3**2      ') ; OUTPUT(1,'I6',2*3**2)
  OUTPUT(1,'A','$2**3**2     ') ; OUTPUT(1,'I6',2**3**2)
  OUTPUT(1,'A','$7 MOD 4 * 2 ') ; OUTPUT(1,'I6',7 MOD 4 * 2)
  OUTPUT(1,'A','$-2**2       ') ; OUTPUT(1,'I6',-2**2)
  OUTPUT(1,'A','$-27 MOD 5   ') ; OUTPUT(1,'I6',-27 MOD 5)
  OUTPUT(1,'A','$1 SHIFT 2+1 ') ; OUTPUT(1,'I6',1 SHIFT 2+1)
  OUTPUT(1,'A','$100 SHIFT -2') ; OUTPUT(1,'I6',100 SHIFT -2)
  OUTPUT(1,'A','$ABS -3 + 1  ') ; OUTPUT(1,'I6',ABS -3 + 1)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch03/T0303.out -->
```text
2+3*4           14
(2+3)*4         20
10-4-3           3
2*3**2          18
2**3**2         64
7 MOD 4 * 2      6
-2**2           -4
-27 MOD 5       -2
1 SHIFT 2+1      5
100 SHIFT -2    25
ABS -3 + 1       4
```

Most lines are what you expect. These are not:

- `2**3**2` is 64, not 512. `**` is done from left to right like everything else: 8, then 8
  squared.
- `7 MOD 4 * 2` is 6. `MOD` is stronger than `*`: 3, then times 2.
- `-2**2` is -4 and `-27 MOD 5` is -2. The minus in front is *weaker* than `**` and `MOD`, so
  it is done last.
- `1 SHIFT 2+1` is 5. `SHIFT` and `+` have the same strength, so it is `(1 SHIFT 2) + 1`.

All of these were measured on the real compiler
(`docs/measurements/expressions-2026-10-11.md`, probes EXP02 and EXP03).

`++` and `--` stand **in front** of a name. They change the data-element and give the new
value:

<!-- file: ch03/T0308.PLNC -->
```text
MODULE updown
INTEGER ARRAY : stack(0:300)
INTEGER : a, b
PROGRAM : main
  INISTACK stack
  3 =: a
  ++ a                       % a whole statement: a is now 4
  OUTPUT(1,'I4',a)
  -- a ; -- a                % down twice
  OUTPUT(1,'I4',a)
  2 * (++ a) =: b            % a goes up first, then the new value is used
  OUTPUT(1,'I4',a) ; OUTPUT(1,'I4',b)
ENDROUTINE
ENDMODULE
```

<!-- file: ch03/T0308.out -->
```text
   4   2   3   6
```

There is no `a ++`:

<!-- file: ch03/T0310.PLNC -->
```text
MODULE postfix
INTEGER ARRAY : stack(0:300)
INTEGER : a
PROGRAM : main
  INISTACK stack
  3 =: a
  a ++
  OUTPUT(1,'I4',a)
ENDROUTINE
ENDMODULE
```

<!-- file: ch03/T0310.diag -->
```text
      7/MAIN  *** WARNING - EXPRESSION DOES NOT STORE A VALUE
      7/MAIN  *** ERROR   - ILLEGAL SYNTAX "END OF STATEMENT"
     11 LINES COMPILED.       2 DIAGNOSTICS.
```

## What to notice

### `a*-1` is an error

The compiler gathers operator characters that touch each other into **one** operator. `*-`
is no operator it knows:

<!-- file: ch03/T0304.PLNC -->
```text
MODULE minus
INTEGER ARRAY : stack(0:300)
INTEGER : a, b
PROGRAM : main
  INISTACK stack
  5 =: a
  a*-1 =: b
  a+-1 =: b
  OUTPUT(1,'I4',b)
ENDROUTINE
ENDMODULE
```

<!-- file: ch03/T0304.diag -->
```text
      7/MAIN  *** WARNING - EXPRESSION DOES NOT STORE A VALUE
      7/MAIN  *** ERROR   - ILLEGAL SYNTAX "*-"
      8/MAIN  *** WARNING - EXPRESSION DOES NOT STORE A VALUE
      8/MAIN  *** ERROR   - ILLEGAL SYNTAX "+-"
     12 LINES COMPILED.       4 DIAGNOSTICS.
```

Put a blank or a parenthesis between the two:

<!-- file: ch03/T0305.PLNC -->
```text
MODULE minusok
INTEGER ARRAY : stack(0:300)
INTEGER : a, b
PROGRAM : main
  INISTACK stack
  5 =: a
  a* -1 =: b
  OUTPUT(1,'I4',b)
  a+ -1 =: b
  OUTPUT(1,'I4',b)
  a - -1 =: b
  OUTPUT(1,'I4',b)
  a*(-1) =: b
  OUTPUT(1,'I4',b)
  a -1 =: b
  OUTPUT(1,'I4',b)
ENDROUTINE
ENDMODULE
```

<!-- file: ch03/T0305.out -->
```text
  -5   4   6  -5   4
```

The same goes for `a=-1`, `a=:-1` and every other pair
(`docs/measurements/lexer-2026-10-11.md`, probes LEX41 and LEX42). Look at the last line of
the program too: `a -1` is plain "a minus 1". A minus sign is never part of a number.

### Old habits

If you come from another language, your fingers will write these:

<!-- file: ch03/T0312.PLNC -->
```text
MODULE rightleft
INTEGER ARRAY : stack(0:300)
INTEGER : a, b
PROGRAM : main
  INISTACK stack
  a := 5
  b =: 7
  OUTPUT(1,'I4',a)
ENDROUTINE
ENDMODULE
```

<!-- file: ch03/T0312.diag -->
```text
      6/MAIN  *** WARNING - EXPRESSION DOES NOT STORE A VALUE
      6/MAIN  *** ERROR   - ILLEGAL SYNTAX ":="
      7/MAIN  *** ERROR   - ILLEGAL OPERAND FOR STORE OPERATOR ""
     11 LINES COMPILED.       3 DIAGNOSTICS.
```

`a := 5` is wrong twice: `:=` is not allowed in a statement, and the value must be on the
left. `b =: 7` is "store b into 7", and 7 is no place to store into.

### A statement that stores nothing

<!-- file: ch03/T0309.PLNC -->
```text
MODULE nostore
INTEGER ARRAY : stack(0:300)
INTEGER : a, b
PROGRAM : main
  INISTACK stack
  3 =: a
  a + 1
  b = a + 1
  OUTPUT(1,'I4',a)
ENDROUTINE
ENDMODULE
```

<!-- file: ch03/T0309.diag -->
```text
      7/MAIN  *** WARNING - EXPRESSION DOES NOT STORE A VALUE
      8/MAIN  *** WARNING - EXPRESSION DOES NOT STORE A VALUE
     12 LINES COMPILED.       2 DIAGNOSTICS.
```

`a + 1` is worked out and thrown away. `b = a + 1` is not a store. A single `=` means "is
equal to" (chapter 5), so this line asks a question and throws the answer away. The compiler
warns about both. Take the warning seriously: it is nearly always a `=` that should have been
`=:`.

### Division cuts towards zero

<!-- file: ch03/T0306.PLNC -->
```text
MODULE divide
INTEGER ARRAY : stack(0:300)
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A',' 7 / 2      ') ; OUTPUT(1,'I4', 7 / 2)
  OUTPUT(1,'A','$-7 / 2      ') ; OUTPUT(1,'I4', -7 / 2)
  OUTPUT(1,'A','$ 7 / -2     ') ; OUTPUT(1,'I4', 7 / -2)
  OUTPUT(1,'A','$ 7 MOD 2    ') ; OUTPUT(1,'I4', 7 MOD 2)
  OUTPUT(1,'A','$(-7) MOD 2  ') ; OUTPUT(1,'I4', (-7) MOD 2)
  OUTPUT(1,'A','$-7 MOD 2    ') ; OUTPUT(1,'I4', -7 MOD 2)
  OUTPUT(1,'A','$ 7 MOD -2   ') ; OUTPUT(1,'I4', 7 MOD -2)
  OUTPUT(1,'A','$(-7) MOD -2 ') ; OUTPUT(1,'I4', (-7) MOD -2)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch03/T0306.out -->
```text
 7 / 2         3
-7 / 2        -3
 7 / -2       -3
 7 MOD 2       1
(-7) MOD 2    -1
-7 MOD 2      -1
 7 MOD -2      1
(-7) MOD -2   -1
```

`/` between whole numbers gives a whole number and drops the rest. For negative numbers it
cuts towards zero: -7 / 2 is -3, not -4. `MOD` gives the rest that was dropped, and it has
the sign of the number on the left.

### Too big, and divided by zero

<!-- file: ch03/T0307.PLNC -->
```text
MODULE edges
INTEGER ARRAY : stack(0:300)
INTEGER : big, zero, n
PROGRAM : main
  INISTACK stack
  2147483647 =: big
  0 =: zero
  OUTPUT(1,'A','largest + 1      ') ; OUTPUT(1,'I12', big + 1)
  OUTPUT(1,'A','$largest * 2      ') ; OUTPUT(1,'I12', big * 2)
  OUTPUT(1,'A','$65536 * 65536    ') ; 65536 =: n ; OUTPUT(1,'I12', n * n)
  OUTPUT(1,'A','$ 10 / 0          ') ; 10 =: n ; OUTPUT(1,'I12', n / zero)
  OUTPUT(1,'A','$-10 / 0          ') ; -10 =: n ; OUTPUT(1,'I12', n / zero)
  OUTPUT(1,'A','$  0 / 0          ') ; 0 =: n ; OUTPUT(1,'I12', n / zero)
  OUTPUT(1,'A','$ 10 MOD 0        ') ; 10 =: n ; OUTPUT(1,'I12', n MOD zero)
  OUTPUT(1,'A','$and the program is still running$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch03/T0307.out -->
```text
largest + 1      -2147483648
largest * 2                -2
65536 * 65536               0
 10 / 0            2147483647
-10 / 0          -2147483648
  0 / 0                     0
 10 MOD 0                   0
and the program is still running
```

Nothing stops the program. This is how an ND-500 program behaves when it is linked in the
normal way:

- A result that does not fit in 32 bits loses its upper bits. The largest number plus 1 is
  the lowest number.
- A number divided by zero gives the largest number there is, with the sign of the number
  that was divided. Zero divided by zero is zero.
- `MOD 0` gave 0 here. For this one line there is no word in a manual to back it; it is what
  the emulator did (`docs/host/measurements.md`, section 1).

The machine *can* stop a program at such a point (a "trap"), but a PLANC program is linked
with these traps switched off. The full story, with the pages of the machine's manual, is in
`docs/measurements/nd500-traps-2026-10-11.md`. Chapter 11 comes back to it.

## Try it yourself

1. 200 minutes is how many hours and minutes?
2. Swap two numbers without using a third data-element.

One program answers both:

<!-- file: ch03/T0311.PLNC -->
```text
MODULE answer3
% Exercise: 200 minutes is how many hours and minutes?
% And: swap two numbers without a third.
INTEGER ARRAY : stack(0:300)
INTEGER : minutes := 200, hours, rest, p := 11, q := 22
PROGRAM : main
  INISTACK stack
  minutes / 60 =: hours
  minutes MOD 60 =: rest
  OUTPUT(1,'I4',hours) ; OUTPUT(1,'A',' hours and')
  OUTPUT(1,'I3',rest) ; OUTPUT(1,'A',' minutes$')
  p :=: q =: p
  OUTPUT(1,'I4',p) ; OUTPUT(1,'I4',q) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch03/T0311.out -->
```text
   3 hours and 20 minutes
  22  11
```

3. Before you run it: what does `10 - 2 * 3 =: a + 1 =: b` leave in `a` and in `b`?

<!-- file: ch03/T0313.PLNC -->
```text
MODULE answer3b
INTEGER ARRAY : stack(0:300)
INTEGER : a, b
PROGRAM : main
  INISTACK stack
  10 - 2 * 3 =: a + 1 =: b
  OUTPUT(1,'I4',a) ; OUTPUT(1,'I4',b)
ENDROUTINE
ENDMODULE
```

<!-- file: ch03/T0313.out -->
```text
   4   5
```

   `2 * 3` first, then `10 - 6`, store that, add 1, store again.
