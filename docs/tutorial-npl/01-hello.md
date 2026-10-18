# 1. Hello, NPL

## What you will learn

- what an NPL program looks like and how to compile one;
- what the compiler gives back: MAC text, messages and a listing;
- how to read the first lines of MAC text.

## The idea

NPL (NORD PL) is the language Norsk Data used to write SINTRAN III and other system programs for the
ND-100. It is close to the machine. A line of NPL names a register or a variable and says what to do
with it. The NPL compiler does not make machine code. It writes **MAC text**, the assembly language of the
ND-100, and the MAC assembler turns that into an object file. So in NPL you can always look at what the
compiler wrote, one NPL line against a few MAC lines. This tutorial shows that text for every example.

An NPL program is made of **routines**. A routine starts with `SUBR` and ends with `RBUS`. Statements
(the lines that do something) can only stand inside a routine.

## The smallest program

<!-- file: ch01/T0101.npl -->
```text
SUBR S
A:=5
RBUS
```

The compiler writes this MAC text for it:

<!-- file: ch01/T0101.mac -->
```text
SAA           5
)FILL
```

and this on the console:

<!-- file: ch01/T0101.diag -->
```text
- END OF COMPILATION
0 ERRORS DETECTED
```

| Line | What it is |
|---|---|
| `SUBR S` | A routine called `S` starts. It writes no line of its own into the MAC text. |
| `A:=5` | Put the number 5 into register `A`. In MAC text this is `SAA 5` ("set A"). |
| `RBUS` | The routine ends in the source. The compiler writes `)FILL`, a command to the MAC assembler about literals (MAC manual ND-60.096.01, ")FILL (and literals)"). It writes **no return instruction**. |

Every number in the MAC text is octal, as in MAC. `5` is 5 in both.

## How a routine starts and ends

Two things that the first examples leave out, so that they stay short:

- **A routine returns only through `EXIT`.** `RBUS` marks the end of the routine in the source, but it writes no
  return. `EXIT` is the MAC instruction `COPY SL DP`, "return from subroutine" (ND-100 Reference Manual
  ND-06.014.2A): it copies the link register `L` into the program counter `P`. Chapter 8 shows a call and a return.
- **A routine has an entry label.** `SUBR S` writes nothing. The place where `S` starts is made by a **label**, a
  name and a colon in front of a statement: `S: A:=5` gives the MAC line `S=*`. Without the label `S` is not
  defined anywhere. The examples of the first chapters have no label, because they are only there to show
  the MAC text of one statement. A program that is to run needs the label and the `EXIT` (chapters 7 and 8).

The line `V=*;0` is MAC: `V=*` gives `V` the address where the assembler is now (`*`), and `;0` puts a word with
the value 0 there. Variables and code share one stream. A program must therefore be started at its entry label,
not at the first word, or the CPU would run the data word. The tools can do that: `mac -e S` sets the start address.

## How to compile it

Save the program in a file, for example `hello.npl`, and give the compiler the names of the files to write:

```text
npl hello.npl hello.mac hello.diag
```

`hello.mac` is the MAC text, `hello.diag` is what the compiler prints on the console. With
`--list=hello.list` in front you also get the **listing**: your source lines, with each message under the
line where it was found. Chapter 13 shows listings. If you leave out the output names, the MAC text goes to
the screen.

The real compiler wants a source to end with `@EOF` (manual 7.1). `npl` does not need it.

## A routine with a variable

<!-- file: ch01/T0102.npl -->
```text
SUBR S
INTEGER V
A:=V
RBUS
```

<!-- file: ch01/T0102.mac -->
```text
V=*;0
LDA           V
)FILL
)KILL V
```

`INTEGER V` makes a variable called `V`, one word of memory. It becomes the line `V=*;0`: the name `V`
stands at the place where the assembler is now (`*`), and the word holds 0. `A:=V` loads the word into `A`
with `LDA V`. At the end of the routine `)KILL V` tells the assembler to forget the name `V`, because it
belonged to this routine.

## Comments and more than one statement on a line

<!-- file: ch01/T0103.npl -->
```text
% a comment runs to the end of the line
SUBR S
A:=5; T:=A
RBUS
```

<!-- file: ch01/T0103.mac -->
```text
SAA           5
COPY  SA  DT
)FILL
```

`%` starts a comment that runs to the end of the line. A semicolon ends a statement, so two statements can
share a line. `T:=A` copies register `A` into register `T`: `COPY SA DT` (copy from A to T).

## Things to know about the MAC files in this tutorial

- The compiler starts every `.mac` file with an empty line and ends it with the three lines `%`, `)LINE`,
  `%`. The blocks in this tutorial leave them out.
- Every example in this tutorial is a real file in `tests/npl/tutorial`, and the MAC text and messages were
  written by the **real** NPL compiler, NPL-1896D, running on an ND-100 in an emulator. Our `npl` program
  writes the same bytes; a test checks that (`tests/npl/tutorial/check.js`).

## Try it

Change `A:=5` to `A:=7` and compile. Which line of the MAC text changes? Then write `T:=5` too. What
does the compiler write? (Chapter 3 shows `X:=5`.)

**Answer.**

<!-- file: ch01/T0104.npl -->
```text
SUBR S
A:=7
T:=5
RBUS
```

<!-- file: ch01/T0104.mac -->
```text
SAA           7
SAT           5
)FILL
```

Only the number in the `SAA` line changes. `T:=5` is `SAT 5`: the same "set" instruction with the register in the
last letter (`SAA` for `A`, `SAT` for `T`, `SAX` for `X`).
