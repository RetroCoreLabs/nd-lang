# 1. Hello world

## What you will learn

- the parts every PLANC program has;
- how to print a text on the terminal;
- how to end a line.

## The idea

A PLANC program is made of **modules**. A module is a box with a name. It holds data and
routines. One module of a program holds the **main program**, the routine that runs when the
program is started.

PLANC was made for writing operating systems, so it gives you nothing for free. Two things
that other languages hide must be written out:

1. **The stack.** Every routine needs working room while it runs. In PLANC *you* set this
   room aside, as an array of whole numbers, and the first thing the main program does is to
   say "use this array as the stack". That is the statement `INISTACK`.
2. **Output.** There is no `print`. There is a routine called `OUTPUT` that prints *one* value
   each time it is called.

## The smallest program

<!-- file: ch01/T0101.PLNC -->
```text
MODULE hello
INTEGER ARRAY : stack(0:300)
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','Hello, world!')
ENDROUTINE
ENDMODULE
```

The real compiler says this about it:

<!-- file: ch01/T0101.diag -->
```text
      8 LINES COMPILED.       0 DIAGNOSTICS.
```

and the program prints:

<!-- file: ch01/T0101.out -->
```text
Hello, world!
```

Line by line:

| Line | What it is |
|---|---|
| `MODULE hello` | A module starts here. `hello` is its name. (RM 8.1) |
| `INTEGER ARRAY : stack(0:300)` | An array of 301 whole numbers, numbered 0 to 300. This is the room for the stack. The name `stack` is our choice. (RM 8.6) |
| `PROGRAM : main` | The main program starts here. `main` is its name, also our choice. (RM 8.2) |
| `INISTACK stack` | "Use the array `stack` as the stack." (RM 8.6) |
| `OUTPUT(1,'A','Hello, world!')` | Print a text. (RM 9.3) |
| `ENDROUTINE` | The main program ends here. When the program gets here, it stops. |
| `ENDMODULE` | The module ends here. |

`OUTPUT` takes three things in the parentheses:

1. a number that says *where* to print. `1` is the terminal;
2. a short text that says *how* to print - the **format**. `'A'` means "as text";
3. the value to print.

Text is written between apostrophes: `'Hello, world!'`.

## What to notice

**The compiler counts one line more than the file has.** The file has 7 lines and the
compiler says `8 LINES COMPILED`. Almost every program in this tutorial shows the same. Six
do not: four stop before the compiler prints its last line (`T0104` below is one), and the
two of chapter 15 that use `$INCLUDE` count the lines of the included file too.

**The line end is not printed for you.** `OUTPUT` prints the text and nothing more. The next
`OUTPUT` goes on at the same place on the same line. To end a line, put a dollar sign in the
text:

<!-- file: ch01/T0102.PLNC -->
```text
MODULE lines
INTEGER ARRAY : stack(0:300)
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','one ')
  OUTPUT(1,'A','two')
  OUTPUT(1,'A','$')
  OUTPUT(1,'A','three$four$')
  OUTPUT(1,'A','price: 5$$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch01/T0102.out -->
```text
one two
three
four
price: 5$
```

- `'one '` and `'two'` end up on one line.
- `'$'` alone ends the line.
- A `$` may stand anywhere in a text, more than once.
- To print a real dollar sign, write two: `$$`.

The compiler itself does not know about this. It stores the `$` in the program as it is. It
is `OUTPUT`, while the program runs, that turns `$` into a line end
(`docs/measurements/lexer-2026-10-11.md`, probe LEX18).

**Capital and small letters are the same** outside texts, and the layout is free. Several
statements may share a line with `;` between them. This is the first program again, and the
compiler takes it without a word:

<!-- file: ch01/T0103.PLNC -->
```text
% The same program as T0101, written the way the compiler does not mind.
module hello ; integer array : stack(0:300)
program : main ; inistack stack
output(1,'A','Hello, world!') ; endroutine ; endmodule
```

<!-- file: ch01/T0103.diag -->
```text
      5 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch01/T0103.out -->
```text
Hello, world!
```

The line that starts with `%` is a comment. This tutorial writes the words of the language in
capitals and its own names in small letters, as the manuals do.

**You cannot leave `INISTACK` out.** This program has no stack:

<!-- file: ch01/T0104.PLNC -->
```text
MODULE nostack
PROGRAM : main
  OUTPUT(1,'A','Hello, world!')
ENDROUTINE
ENDMODULE
```

<!-- file: ch01/T0104.diag -->
```text
      3/MAIN  *** ERROR   - INISTACK INVOCATION MISSING
      4/MAIN  *** ERROR   - INISTACK INVOCATION MISSING
      5/MAIN  *** ERROR   - MISPLACED STATEMENT "ENDMODULE"
```

Read a message like this: `3` is the line, `MAIN` is the routine the line is in, then comes
`ERROR` or `WARNING`, then the text. The rule is in the manual (RM 8.6, and the message list
in RM 11). Two things are odd. The message comes twice. And the compiler prints no last line
with the number of lines and diagnostics, as it does for every other program in this chapter.

**Three characters need care inside a text.** An apostrophe ends the text, a `%` starts a
comment *even inside a text*, and `&` joins the next line to this one. To get one of them
printed, write it twice:

<!-- file: ch01/T0105.PLNC -->
```text
MODULE verse
INTEGER ARRAY : stack(0:300)
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'A','Roses are red,$')
  OUTPUT(1,'A','violets are blue,$')
  OUTPUT(1,'A','it''s 100%% true.$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch01/T0105.out -->
```text
Roses are red,
violets are blue,
it's 100% true.
```

## Compiling and running it yourself

The messages above are those of the real compiler, PLANC-500 G, run on the emulator nd500x.
This repository has a compiler of its own, `planc`, and a tool that compiles a program and
runs it, `planc-run`. Both are made by the build (`planc` lies in the build folder,
`planc-run` in its `src/planc/run`). From the top of the repository:

```text
planc tests/tutorial/ch01/T0101.PLNC -o T0101.o       compile only: prints the messages, if any
planc-run --on host tests/tutorial/ch01/T0101.PLNC    compile and run on this computer
```

The second prints `Hello, world!`. `--on host` makes a program for the computer you sit at,
not for an ND machine; `--on 500` and `--on 100` run it on the emulators instead and need
them set up (`src/planc/run/planc_run.c` says what each needs).

Programs that use monitor calls (chapters 16, 18 and 19) need the names file of the calls,
`MON-CALL-NAMES.DATA`. Without it `planc` stops with the real compiler's message
`THE MON-CALL-NAMES FILE WAS NOT FOUND`. A copy lies in `tests/tutorial/ch18`; tell the
compiler where it is with `-I`:

```text
planc-run --on host -I tests/tutorial/ch18 tests/tutorial/ch16/T1603.PLNC
```

## Try it yourself

1. Change the first program so that it prints your name on one line and your town on the
   next.
2. Print a verse of three lines, with an apostrophe and a percent sign somewhere in it.
   (One answer is the program `T0105` above.)
