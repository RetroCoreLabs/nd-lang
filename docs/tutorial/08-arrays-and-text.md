# 8. Arrays and text

## What you will learn

- arrays with a lowest and a highest index of your choice;
- arrays with two dimensions;
- `BYTES`, the type for text;
- parts of arrays, and operations on a whole array;
- `MININDEX` and `MAXINDEX`;
- that nothing checks an index.

## The idea

An array is a row of data-elements of one type, reached by a number, the **index**. You write
the element type, the word `ARRAY`, and after the name the lowest and the highest index
(RM 4.1.1):

```text
INTEGER ARRAY : rain(1:6)
```

The index is written in **round** parentheses, in the declaration and in use: `rain(4)`.
The lowest index is whatever you say - 1, 0, or -2.

<!-- file: ch08/T0801.PLNC -->
```text
MODULE arrays
INTEGER ARRAY : stack(0:300)
INTEGER ARRAY : rain(1:6) := (12, 30, 7, 0, 45, 21)
INTEGER ARRAY : primes := (2, 3, 5, 7, 11)
INTEGER ARRAY : temp(-2:2)
INTEGER : i, sum
PROGRAM : main
  INISTACK stack
  0 =: sum
  FOR i IN 1:6 DO
    sum + rain(i) =: sum
  ENDFOR
  OUTPUT(1,'A','rain in all:') ; OUTPUT(1,'I4',sum)
  99 =: rain(4)
  OUTPUT(1,'A','$rain(4) is now') ; OUTPUT(1,'I3',rain(4))
  OUTPUT(1,'A','$primes runs from') ; OUTPUT(1,'I2',MININDEX(primes,1))
  OUTPUT(1,'A',' to') ; OUTPUT(1,'I2',MAXINDEX(primes,1)) ; OUTPUT(1,'A',':')
  FOR i IN primes DO
    OUTPUT(1,'I3',primes(i))
  ENDFOR
  FOR i IN temp DO
    i * 10 =: temp(i)
  ENDFOR
  OUTPUT(1,'A','$temp:')
  FOR i IN REVERSE temp DO
    OUTPUT(1,'I4',temp(i))
  ENDFOR
  OUTPUT(1,'A','$bytes in rain:') ; OUTPUT(1,'I3',SIZE(rain)) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch08/T0801.out -->
```text
rain in all: 115
rain(4) is now 99
primes runs from 0 to 4:  2  3  5  7 11
temp:  20  10   0 -10 -20
bytes in rain: 24
```

- Start values come in parentheses after `:=`.
- With start values you may leave the bounds out. The array then runs from **0**: `primes`
  has the indexes 0 to 4.
- `MININDEX(a,1)` and `MAXINDEX(a,1)` give the lowest and the highest index. The `1` means
  "the first dimension" and must be written, even for an array with one dimension (RM 4.1.5).
- `FOR i IN a` runs `i` through all the indexes of `a`, `FOR i IN REVERSE a` from the top
  down (RM 6.5). This is the safe way to walk an array: no bounds to get wrong.
- `SIZE` gives the bytes of the whole array: 6 INTEGERs are 24 bytes.

You have used an array since chapter 1: `stack(0:300)`.

## Two dimensions

For two dimensions the word `ARRAY` is written **twice**, and the name gets two pairs of
bounds (RM 4.1.1):

<!-- file: ch08/T0802.PLNC -->
```text
MODULE grid
INTEGER ARRAY : stack(0:300)
INTEGER ARRAY ARRAY : m(1:3,1:4)
INTEGER ARRAY ARRAY : k(1:2,1:3) := ((1,2,3),(4,5,6))
INTEGER : row, col
PROGRAM : main
  INISTACK stack
  FOR row IN 1:3 DO
    FOR col IN 1:4 DO
      row * 10 + col =: m(row,col)
    ENDFOR
  ENDFOR
  FOR row IN 1:3 DO
    FOR col IN 1:4 DO
      OUTPUT(1,'I4',m(row,col))
    ENDFOR
    OUTPUT(1,'A','$')
  ENDFOR
  OUTPUT(1,'A','k(2,1) is') ; OUTPUT(1,'I2',k(2,1))
  OUTPUT(1,'A','$rows') ; OUTPUT(1,'I2',MAXINDEX(m,1))
  OUTPUT(1,'A',', columns') ; OUTPUT(1,'I2',MAXINDEX(m,2)) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch08/T0802.out -->
```text
  11  12  13  14
  21  22  23  24
  31  32  33  34
k(2,1) is 4
rows 3, columns 4
```

Start values for two dimensions have parentheses inside parentheses, one group for each row.

## What to notice

### Three ways to get it wrong

<!-- file: ch08/T0803.PLNC -->
```text
MODULE grid2
INTEGER ARRAY : stack(0:300)
INTEGER ARRAY : m(1:3,1:4)
INTEGER ARRAY : v(1:5)
INTEGER : n
PROGRAM : main
  INISTACK stack
  MAXINDEX(v) =: n
  v[1] =: n
ENDROUTINE
ENDMODULE
```

<!-- file: ch08/T0803.diag -->
```text
      3  *** ERROR   - EXPECTS ")" ILLEGAL SYNTAX ","
      3  *** WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED ""
      3  *** ERROR   - ARRAY BOUNDS MISSING ""
      8/MAIN  *** ERROR   - EXPECTS "," ILLEGAL SYNTAX ")"
      8/MAIN  *** ERROR   - ILLEGAL SYNTAX ")"
      9/MAIN  *** WARNING - EXPRESSION DOES NOT STORE A VALUE
      9/MAIN  *** ERROR   - ILLEGAL SYNTAX "["
     12 LINES COMPILED.       7 DIAGNOSTICS.
```

- Line 3: two pairs of bounds but only one `ARRAY`. The messages talk about `)` and a
  missing name; none of them says "one ARRAY too few"
  (`docs/measurements/types-2026-10-12.md`, section 3).
- Line 8: `MAXINDEX(v)` without the dimension.
- Line 9: square brackets. PLANC has none. (The scanned manual prints square brackets and
  braces in many examples. That is damage from the scan, not the language.)

### Nothing checks an index

<!-- file: ch08/T0808.PLNC -->
```text
MODULE outside
INTEGER ARRAY : stack(0:300)
INTEGER ARRAY : a(1:3) := (1, 2, 3)
INTEGER ARRAY : b(1:3) := (10, 20, 30)
INTEGER : i
PROGRAM : main
  INISTACK stack
  777 =: a(4)
  888 =: a(0)
  OUTPUT(1,'A','a:') ; FOR i IN a DO OUTPUT(1,'I5',a(i)) ENDFOR
  OUTPUT(1,'A','$b:') ; FOR i IN b DO OUTPUT(1,'I5',b(i)) ENDFOR
  OUTPUT(1,'A','$a(4) reads') ; OUTPUT(1,'I5',a(4)) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch08/T0808.out -->
```text
a:    1    2    3
b:  777   20   30
a(4) reads  777
```

`a` has the indexes 1 to 3. The program stores into `a(4)` and `a(0)`. The compiler says
nothing, and the running program says nothing. `a(4)` is simply the next place in memory,
which is where `b(1)` lives: the 10 in `b` became 777. The 888 went into whatever lies in
front of `a`.

The manual lists a compiler option for index checking, `ARRAY-INDEX-CHECK` (RM 10.14 and
10.22, under the options for the ND-100). It was not tried here. Without a check, a wrong
index quietly ruins other data. Use `FOR i IN a`.

## Text: BYTES

Text is an array of characters, and a character is a `BYTE`, a number from 0 to 255. The
type `BYTES` is such an array, ready-made (RM 3.12.2, 4.1.7):

<!-- file: ch08/T0804.PLNC -->
```text
MODULE texts
INTEGER ARRAY : stack(0:300)
BYTES : greeting := 'Hello'
BYTES : name(1:10)
INTEGER : i
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A',greeting)
  OUTPUT(1,'A','$greeting runs from') ; OUTPUT(1,'I2',MININDEX(greeting,1))
  OUTPUT(1,'A',' to') ; OUTPUT(1,'I2',MAXINDEX(greeting,1))
  '..........' =: name
  'Ada' =: name
  OUTPUT(1,'A','$[') ; OUTPUT(1,'A',name) ; OUTPUT(1,'A',']')
  'A much too long name' =: name
  OUTPUT(1,'A','$[') ; OUTPUT(1,'A',name) ; OUTPUT(1,'A',']')
  OUTPUT(1,'A','$the letters of the greeting as numbers:')
  FOR i IN greeting DO
    OUTPUT(1,'I4',greeting(i))
  ENDFOR
  #J =: greeting(0)
  greeting(4) + 10 =: greeting(4)
  OUTPUT(1,'A','$') ; OUTPUT(1,'A',greeting) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch08/T0804.out -->
```text
Hello
greeting runs from 0 to 4
[Ada.......]
[A much too]
the letters of the greeting as numbers:  72 101 108 108 111
Jelly
```

- `BYTES : greeting := 'Hello'` gets its length from the text. Its indexes run from 0.
- `BYTES : name(1:10)` is room for ten characters.
- **Storing a short text does not fill up with blanks.** `'Ada'` into `name` changes three
  characters and leaves the other seven as they were
  (`docs/measurements/backend-2026-10-11.md`, 1.8). A text is not ended by a zero or by
  anything else: a `BYTES` is always as long as it was declared.
- A text that is too long is cut at the end, without a message.
- An element is a number. You can print it, compare it, and do arithmetic with it: `'o'` plus
  10 is `'y'`.

### One character fills the whole text

<!-- file: ch08/T0807.PLNC -->
```text
MODULE fill
INTEGER ARRAY : stack(0:300)
BYTES : line(1:12)
BYTES : two(0:1)
PROGRAM : main
  INISTACK stack
  #- =: line
  OUTPUT(1,'A',line) ; OUTPUT(1,'A','$')
  'xy' =: two
  #h =: two
  OUTPUT(1,'A',two) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch08/T0807.out -->
```text
------------
hh
```

A single value stored into a whole `BYTES` goes into **every** element. `#- =: line` makes a
line of twelve dashes. That is handy - and a trap, if you meant to set only the first
character: `#h =: two` gave `hh`. To set one character, give the index: `#h =: two(0)`
(`docs/measurements/backend-2026-10-11.md`, 1.20).

The same is true of every array (RM 4.1.4):

<!-- file: ch08/T0806.PLNC -->
```text
MODULE whole
INTEGER ARRAY : stack(0:300)
INTEGER ARRAY : a(1:4) := (1, 2, 3, 4)
INTEGER ARRAY : b(1:4)
INTEGER : i
PROGRAM : main
  INISTACK stack
  a =: b
  OUTPUT(1,'A','b after a =: b:')
  FOR i IN b DO OUTPUT(1,'I3',b(i)) ENDFOR
  7 =: a
  OUTPUT(1,'A','$a after 7 =: a:')
  FOR i IN a DO OUTPUT(1,'I3',a(i)) ENDFOR
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch08/T0806.out -->
```text
b after a =: b:  1  2  3  4
a after 7 =: a:  7  7  7  7
```

`a =: b` copies a whole array into another of the same shape. `7 =: a` sets every element
to 7.

### Parts of arrays

`name(low:high)` is a part of an array, and can be used like an array (RM 4.1.6):

<!-- file: ch08/T0805.PLNC -->
```text
MODULE parts
INTEGER ARRAY : stack(0:300)
BYTES : magic(1:20)
BYTES : word(1:5)
PROGRAM : main
  INISTACK stack
  '....................' =: magic
  'abracadabra' =: magic(5:15)
  OUTPUT(1,'A','[') ; OUTPUT(1,'A',magic) ; OUTPUT(1,'A',']$')
  OUTPUT(1,'A','[') ; OUTPUT(1,'A',magic(5:8)) ; OUTPUT(1,'A',']$')
  magic(9:13) =: word
  OUTPUT(1,'A','[') ; OUTPUT(1,'A',word) ; OUTPUT(1,'A',']$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch08/T0805.out -->
```text
[....abracadabra.....]
[abra]
[cadab]
```

### Comparing text

<!-- file: ch08/T0809.PLNC -->
```text
MODULE compare
INTEGER ARRAY : stack(0:300)
BYTES : p(1:5), q(1:5)
PROGRAM : main
  INISTACK stack
  'apple' =: p ; 'apply' =: q
  OUTPUT(1,'A','apple = apply  ') ; OUTPUT(1,'L',p = q)
  OUTPUT(1,'A','$apple < apply  ') ; OUTPUT(1,'L',p < q)
  OUTPUT(1,'A','$apple = ''apple''') ; OUTPUT(1,'L',p = 'apple')
  OUTPUT(1,'A','$apple >< apply ') ; OUTPUT(1,'L',p >< q)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch08/T0809.out -->
```text
apple = apply  F
apple < apply  T
apple = 'apple'T
apple >< apply T
```

`=`, `><`, `<` and the others work on `BYTES`, character by character (RM 4.1.7). Storing
and comparing are the only text operations the language has. There is no "length of the
text", no joining, no searching. You write those yourself, with loops.

### A table of texts

`BYTES ARRAY` is an array of texts. With one index you get a whole text, with two a single
character (RM 4.1.3):

<!-- file: ch08/T0810.PLNC -->
```text
MODULE names
INTEGER ARRAY : stack(0:300)
BYTES ARRAY : town(1:3,1:6) := ('Oslo  ','Bergen','Tromso')
INTEGER : i
PROGRAM : main
  INISTACK stack
  FOR i IN 1:3 DO
    OUTPUT(1,'I2',i) ; OUTPUT(1,'A',' ') ; OUTPUT(1,'A',town(i)) ; OUTPUT(1,'A','$')
  ENDFOR
  OUTPUT(1,'A','third letter of town 2: ') ; OUTPUT(1,'B',town(2,3)) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch08/T0810.out -->
```text
 1 Oslo  
 2 Bergen
 3 Tromso
third letter of town 2: r
```

All texts of the table have the same length, here 6. `'Oslo  '` is filled up with blanks by
hand.

### Reading a text

<!-- file: ch08/T0811.PLNC -->
```text
MODULE readname
INTEGER ARRAY : stack(0:300)
BYTES : who(1:8)
INTEGER : got
PROGRAM : main
  INISTACK stack
  '********' =: who
  OUTPUT(1,'A','your name: ')
  INPUT(1,'A8',who) =: got
  OUTPUT(1,'A','$hello [') ; OUTPUT(1,'A',who) ; OUTPUT(1,'A',']')
  OUTPUT(1,'A','$characters read:') ; OUTPUT(1,'I2',got) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

The program was given the line `Kari`:

<!-- file: ch08/T0811.out -->
```text
your name: 
hello [Kari    ]
characters read: 4
```

`INPUT` with the format `'A8'` read 4 characters, and the rest of `who` was filled with
blanks: the eight asterisks are gone. So `INPUT` fills up, where a store does not.

## Try it yourself

1. Print the primes below 50. Use an array of BOOLEAN and strike out the multiples.

<!-- file: ch08/T0812.PLNC -->
```text
MODULE sieve
% Exercise: the primes below 50 with the sieve of Eratosthenes.
INTEGER ARRAY : stack(0:300)
BOOLEAN ARRAY : gone(2:49)
INTEGER : i, j
PROGRAM : main
  INISTACK stack
  FOR i IN gone DO FALSE =: gone(i) ENDFOR
  FOR i IN 2:7 DO
    IF NOT gone(i) THEN
      i * i =: j
      DO
        WHILE j <= 49
        TRUE =: gone(j)
        j + i =: j
      ENDDO
    ENDIF
  ENDFOR
  FOR i IN gone DO
    IF NOT gone(i) THEN OUTPUT(1,'I3',i) ENDIF
  ENDFOR
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch08/T0812.out -->
```text
  2  3  5  7 11 13 17 19 23 29 31 37 41 43 47
```

2. Turn the small letters of a text into capitals, and count how many you changed. (A small
   letter is 32 more than its capital.)

<!-- file: ch08/T0813.PLNC -->
```text
MODULE capitals
% Exercise: turn the small letters of a text into capitals, and count them.
INTEGER ARRAY : stack(0:300)
BYTES : t := 'PLANC was made at Norsk Data.'
INTEGER : i, changed
PROGRAM : main
  INISTACK stack
  0 =: changed
  FOR i IN t DO
    IF t(i) >= #a AND t(i) <= #z THEN
      t(i) - 32 =: t(i)
      ++ changed
    ENDIF
  ENDFOR
  OUTPUT(1,'A',t) ; OUTPUT(1,'A','$')
  OUTPUT(1,'I3',changed) ; OUTPUT(1,'A',' letters changed$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch08/T0813.out -->
```text
PLANC WAS MADE AT NORSK DATA.
 16 letters changed
```
