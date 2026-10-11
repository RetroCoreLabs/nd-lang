# 15. The compiler's commands

## What you will learn

- commands to the compiler that are written in the source text, with a `$` in front;
- `$INCLUDE`, to read another file in;
- `$IF` ... `$ENDIF`, to compile a part or leave it out;
- `$CONSTANT` and `$TARGET-MACHINE`;
- `$MACRO`, to give a piece of text a name;
- which words of the language are reserved - fewer than you would think.

## The idea

A line whose first character (after blanks) is `$` is not PLANC. It is an order to the
compiler (RM 10.1). The compiler carries it out while it reads the source, before the lines
around it are compiled. Remember from chapter 1 that a `$` *inside a text* is something else:
there it is the line end.

## $INCLUDE

`$INCLUDE name` reads the file `name` in at this place (RM 10.8). The file is looked for with
the type `SYMB`. This is the file `T15INC1`:

<!-- file: ch15/T15INC1.SYMB -->
```text
% T15INC1 - a file that other programs include.
CONSTANT shelves = 4
INTEGER : boxes := 25
ROUTINE VOID,VOID : newline
  OUTPUT(1,'A','$')
ENDROUTINE
$EOF
```

and this program uses it:

<!-- file: ch15/T1501.PLNC -->
```text
MODULE including
INTEGER ARRAY : stack(0:300)
$INCLUDE T15INC1
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'I4',shelves) ; OUTPUT(1,'I4',boxes) ; OUTPUT(1,'I4',shelves * boxes)
  newline
ENDROUTINE
ENDMODULE
```

<!-- file: ch15/T1501.out -->
```text
   4  25 100
```

Declarations that many modules need - constants, types, the `IMPORT` lines of a module - are
kept in an include file, written once.

**The include file must end with `$EOF`.** Without it the compiler never comes back to the
file that included it (`docs/measurements/preprocessor-keywords-2026-10-11.md`).

**Line numbers count every line read.** Compare the two numbers: the program has 9 lines and
the include file 7, and the compiler reports `17 LINES COMPILED`. A message for a line after
the `$INCLUDE` shows both counts:

<!-- file: ch15/T1502.PLNC -->
```text
MODULE lineno
INTEGER ARRAY : stack(0:300)
$INCLUDE T15INC1
PROGRAM : main
  INISTACK stack
  1 =: nosuchname
ENDROUTINE
ENDMODULE
```

<!-- file: ch15/T1502.diag -->
```text
     13     (6)/MAIN  *** ERROR   - ILLEGAL OPERAND FOR STORE OPERATOR "NOSUCHNAME"
     16 LINES COMPILED.       1 DIAGNOSTICS.
```

`13` is the line counted through the include file. `(6)` is the line in the program's own
file, and that is where you look.

## $IF and $CONSTANT

`$IF condition $THEN` ... `$ELSIF` ... `$ELSE` ... `$ENDIF` chooses which lines are compiled
at all (RM 10.10). The condition is worked out by the compiler, so it can only use constants.

<!-- file: ch15/T1503.PLNC -->
```text
$CONSTANT language = 2
MODULE choosing
CONSTANT verbose = TRUE
INTEGER ARRAY : stack(0:300)
PROGRAM : main
  INISTACK stack
$IF language = 1 $THEN
  OUTPUT(1,'A','God dag$')
$ELSIF language = 2 $THEN
  OUTPUT(1,'A','Good day$')
$ELSE
  OUTPUT(1,'A','?$')
$ENDIF
$IF verbose AND NOT (language = 1) $THEN
  OUTPUT(1,'A','(the long form, not in Norwegian)$')
$ENDIF
$IF $TARGET-MACHINE = 500 $THEN
  OUTPUT(1,'A','compiled for the ND-500$')
$ELSE
  this line is not PLANC at all, and nobody minds
$ENDIF
  OUTPUT(1,'A','target machine:') ; OUTPUT(1,'I6',$TARGET-MACHINE ) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch15/T1503.out -->
```text
Good day
(the long form, not in Norwegian)
compiled for the ND-500
target machine:   500
```

- `$CONSTANT language = 2` makes a constant from a command line. It may stand before the
  first module (RM 10.9). An ordinary `CONSTANT` works in `$IF` just as well.
- The lines that are left out are not looked at. The `$ELSE` part above holds a line that is
  no PLANC at all, and the compiler does not mind.
- `$TARGET-MACHINE` stands for the number of the machine the compiler makes code for: 100,
  500 or 68000 (RM 10.21). It can be used in a `$IF` and in an ordinary expression. A blank
  must follow it. With it, one source text can serve two machines.

Do not mix this up with the `IF` of chapter 5. `IF` is decided each time the program runs.
`$IF` is decided once, when the program is compiled, and the part not chosen is not in the
program at all.

## $MACRO

A macro is a named piece of source text. Where the name is written, the compiler puts the
text in (RM 10.11):

```text
$MACRO name (parameters)
  the body: the text
$ENDMACRO
```

In the body a parameter is written between double quotes: `"text"`.

<!-- file: ch15/T1504.PLNC -->
```text
MODULE macros
INTEGER ARRAY : stack(0:300)
INTEGER : a, b

$MACRO say (text)
  OUTPUT(1,'A',"text")
  OUTPUT(1,'A','$')
$ENDMACRO

$MACRO show (title, value)
  OUTPUT(1,'A',"title")
  OUTPUT(1,'I6',"value")
  OUTPUT(1,'A','$')
$ENDMACRO

$MACRO square (x)
(("x") * ("x")) $ENDMACRO

$MACRO limit
100 $ENDMACRO

PROGRAM : main
  INISTACK stack
  say('macros work')
  7 =: a
  show('a is', a)
  show('a + 1 squared is', "square(a + 1)")
  square(3) + limit =: b
  show('b is', b)
  say("'a comma, and a parenthesis )'")
ENDROUTINE
ENDMODULE
```

<!-- file: ch15/T1504.out -->
```text
macros work
a is     7
a + 1 squared is    64
b is   109
a comma, and a parenthesis )
```

- `say` and `show` are macros made of whole statements. They are called on a line of their
  own.
- `square` and `limit` are macros for a part of a statement. They are written differently -
  see below.
- A macro is text, not a routine. `square(a + 1)` puts the text `a + 1` in twice. That is why
  the body has the parentheses round `"x"`: without them `a + 1 * a + 1` would be worked out.
- A macro without parameters is called by its name alone: `limit`.

### What to notice

**The body keeps its line ends.** The text of a macro is everything from the line after
`$MACRO` to the `$ENDMACRO`, with the end of every line - also of the last one. For a macro
of whole statements that is just right. For a macro *inside* a statement it is fatal: the
line end ends the statement. The manual's own example is of this kind, and it does not
compile:

<!-- file: ch15/T1505.PLNC -->
```text
MODULE manualmac
INTEGER ARRAY : stack(0:300)
$MACRO exmac (param1,param2)
"param1""param2"
$ENDMACRO
exmac(INTEGER,2) : i,j
PROGRAM : main
  INISTACK stack
  1 =: i
ENDROUTINE
ENDMODULE
```

<!-- file: ch15/T1505.diag -->
```text
      6  *** ERROR   - EXPECTS ":" ILLEGAL SYNTAX "END OF STATEMENT"
      6  *** WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED "END OF STATEMENT"
      6  *** ERROR   - ILLEGAL SYNTAX ":"
      6  *** ERROR   - NOT PREVIOUSLY DECLARED "I"
      6  *** ERROR   - EXPECTS ":" ILLEGAL SYNTAX ","
      6  *** WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED ","
      6  *** ERROR   - NOT PREVIOUSLY DECLARED "J"
      6  *** ERROR   - EXPECTS ":" ILLEGAL SYNTAX "END OF STATEMENT"
      6  *** WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED "END OF STATEMENT"
      9/MAIN  *** ERROR   - ILLEGAL OPERAND FOR STORE OPERATOR "I"
     12 LINES COMPILED.      10 DIAGNOSTICS.
```

The call becomes `INTEGER2`, a line end, and then ` : i,j`. There are two ways to end a
body without a line end: put `$ENDMACRO` on the last line of the body, as `square` does
above, or end the last line with `&`:

<!-- file: ch15/T1506.PLNC -->
```text
MODULE manualfix
INTEGER ARRAY : stack(0:300)
$MACRO exmac (param1,param2)
"param1""param2"&
$ENDMACRO
exmac(INTEGER,2) : i,j
PROGRAM : main
  INISTACK stack
  70000 =: i
  OUTPUT(1,'I8',i) ; OUTPUT(1,'I3',SIZE(j)) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch15/T1506.out -->
```text
    4464  2
```

Now the two parameters are joined to the word `INTEGER2`, and `i` and `j` are 2-byte numbers:
70000 was cut to 4464. (`docs/measurements/macros-using-2026-10-12.md`, 1.2.)

**A parameter with a comma or a `)` in it needs double quotes.** The last line of the first
macro program passes a text with both, as `"'a comma, and a parenthesis )'"`. The same goes
for a macro call inside a parameter, because it ends with `)`:

<!-- file: ch15/T1511.PLNC -->
```text
MODULE macparen
INTEGER ARRAY : stack(0:300)
INTEGER : a := 7

$MACRO show (value)
  OUTPUT(1,'I6',"value")
$ENDMACRO

$MACRO square (x)
(("x") * ("x")) $ENDMACRO

PROGRAM : main
  INISTACK stack
  show(square(a))
ENDROUTINE
ENDMODULE
```

<!-- file: ch15/T1511.diag -->
```text
     14/MAIN  *** ERROR   - EXPECTS ")" ILLEGAL SYNTAX "END OF STATEMENT"
     14/MAIN  *** ERROR   - ILLEGAL SYNTAX ")"
     17 LINES COMPILED.       2 DIAGNOSTICS.
```

`show(square(a))` hands `show` the parameter `square(a` and stops there. Put the inner call
in double quotes, as the first macro program does with `"square(a + 1)"`.

**In the body, `"x" + "y"` needs its blanks.** A double quote directly after an operator
character is not taken as the start of a parameter
(`docs/measurements/macros-using-2026-10-12.md`, 1.6).

**A parameter name between quotes inside a text is left alone.** The exercise below has
`'  trace: "name" ='` in its body, and that is printed as it stands.

## Words that are not reserved

The manual lists 71 keywords (RM 2.3). The real compiler treats them in three ways
(`docs/measurements/preprocessor-keywords-2026-10-11.md`):

**Six of them are ordinary names.** `COMMON`, `INLINE`, `REFERENCE`, `SPECIAL`, `STANDARD`
and `SYSTEM` mean something only in a routine heading or an `IMPORT`. Elsewhere they are
free:

<!-- file: ch15/T1507.PLNC -->
```text
MODULE freewords
INTEGER ARRAY : stack(0:300)
INTEGER : system, common, standard, special, inline, reference
PROGRAM : main
  INISTACK stack
  1 =: system ; 2 =: common ; 3 =: standard
  4 =: special ; 5 =: inline ; 6 =: reference
  OUTPUT(1,'I4',system + common + standard + special + inline + reference)
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch15/T1507.diag -->
```text
     12 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch15/T1507.out -->
```text
  21
```

**The others, and the routines and operators of the language, are names that are already
declared.** Declaring one again is only a warning - and then the word has lost its meaning
or, as here, the new declaration does not work either:

<!-- file: ch15/T1508.PLNC -->
```text
MODULE takenwords
INTEGER ARRAY : stack(0:300)
INTEGER : size, output, mod
PROGRAM : main
  INISTACK stack
  1 =: size
ENDROUTINE
ENDMODULE
```

<!-- file: ch15/T1508.diag -->
```text
      3  *** WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED "SIZE"
      3  *** WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED "OUTPUT"
      3  *** WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED "MOD"
      6/MAIN  *** ERROR   - ILLEGAL OPERAND FOR STORE OPERATOR "SIZE"
      9 LINES COMPILED.       4 DIAGNOSTICS.
```

**A few break the compiler.** Declaring `NIL`, `TRUE`, `OVERFLOW` or `INTEGER1` as a name
makes PLANC-500 G never finish. So does, as chapter 12 found, an array called `input`.

The rule for your own programs is simple. Do not use a word of the language as a name, and
when a line that looks right gives `IDENTIFIER ALREADY SPECIFIED/DECLARED` or a heap of
`MISPLACED STATEMENT`, look for a name that the language owns. Module names count too:
`MODULE bits` in chapter 5.

## One more: $DATE

<!-- file: ch15/T1509.PLNC -->
```text
MODULE dated
INTEGER ARRAY : stack(0:300)
BYTES : built := $DATE
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A',built) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch15/T1509.out -->
```text
OCTOBER 12, 2026
```

`$DATE` stands for a text with the day the program was compiled (RM 10.20). The output above
is from the day this chapter's programs were last run, so it changes with every run. The
manual gives the form as `month dd, 19yy`; the compiler printed the year in full.

## Try it yourself

1. Write a macro `trace(name)` that prints the name of a data-element and its value when a
   constant `tracing` is TRUE, and leaves nothing in the program when it is FALSE.

<!-- file: ch15/T1510.PLNC -->
```text
MODULE debugmac
% Exercise: a macro "trace" that prints a name and a value when the constant
% tracing is TRUE, and compiles to nothing when it is FALSE.
CONSTANT tracing = TRUE
INTEGER ARRAY : stack(0:300)
INTEGER : total, i

$MACRO trace (name)
$IF tracing $THEN
  OUTPUT(1,'A','  trace: "name" =')
  OUTPUT(1,'I5',"name")
  OUTPUT(1,'A','$')
$ENDIF
$ENDMACRO

PROGRAM : main
  INISTACK stack
  0 =: total
  FOR i IN 1:3 DO
    total + i * i =: total
    trace(total)
  ENDFOR
  OUTPUT(1,'A','total') ; OUTPUT(1,'I5',total) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch15/T1510.out -->
```text
  trace: "name" =    1
  trace: "name" =    5
  trace: "name" =   14
total   14
```

   The `$IF` inside the body is carried out each time the macro is used. And the output
   shows the trap named above: inside the text the parameter was *not* put in, so every line
   says `"name"` where `total` was meant.

2. Set `tracing` to FALSE and compile again. What is printed?

<!-- file: ch15/T1512.PLNC -->
```text
MODULE quietmac
% The trace macro again, with tracing switched off.
CONSTANT tracing = FALSE
INTEGER ARRAY : stack(0:300)
INTEGER : total, i

$MACRO trace (name)
$IF tracing $THEN
  OUTPUT(1,'A','  trace: "name" =')
  OUTPUT(1,'I5',"name")
  OUTPUT(1,'A','$')
$ENDIF
$ENDMACRO

PROGRAM : main
  INISTACK stack
  0 =: total
  FOR i IN 1:3 DO
    total + i * i =: total
    trace(total)
  ENDFOR
  OUTPUT(1,'A','total') ; OUTPUT(1,'I5',total) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch15/T1512.out -->
```text
total   14
```
