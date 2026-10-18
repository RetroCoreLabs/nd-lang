# NPL, step by step

A tutorial for NPL (NORD PL), the system language of SINTRAN III on the ND-100, from the first line to
fields, pointers and MAC mixed into the program. It is for a reader who can program in some language and has
never seen NPL or a Norsk Data machine.

Published by RetroCore Labs together with the NPL compiler of this repository.

## How this tutorial was made and checked

Nothing in these chapters was written from memory of the language. Every program is a real file under
`tests/npl/tutorial/`, and each one was run through the **real** NPL compiler, NPL-1896D, on an ND-100 in an
emulator. Beside each source (`.npl`) lie what the real compiler wrote: the MAC text (`.mac`), the console
messages (`.diag`) and the listing (`.list`). The chapters do not hold typed-in copies: a script puts the
files themselves into the text, and the same script checks that our compiler `npl` writes exactly the same
bytes as the real one for every example:

```text
node tests/npl/tutorial/check.js --npl PATH_TO_NPL          check
node tests/npl/tutorial/check.js --npl PATH_TO_NPL --fill   put the files into the chapters
```

The check also runs as the test `npl_tutorial` of the build.

Where a chapter says something about the language that is not in an example, it names its source: "manual
n.n" is the NORD PL User's Guide, ND-60.047.03, section n.n. What the tutorial does not know, it does not
say.

Three things to know when you read the outputs:

- A `.mac` file starts with an empty line and ends with the three lines `%`, `)LINE`, `%`. The blocks leave
  them out.
- Numbers in the MAC text are octal.
- The classic message line number is one more than the source line for an error in one statement. A message that is
  found at the end of a routine (a missing `FI`, chapter 6) carries the number of the line after the `RBUS`.

## The chapters

| | Chapter | You learn |
|---|---|---|
| 1 | [Hello, NPL](01-hello.md) | a routine, compiling, the MAC text |
| 2 | [Names and numbers](02-names-and-numbers.md) | variables, sizes, octal and decimal, symbols |
| 3 | [Registers](03-registers.md) | the registers, `:=`, swap, the zero register |
| 4 | [Load and store](04-load-and-store.md) | `:=` and `=:`, chains, and the variable-first rule |
| 5 | [Arithmetic and bits](05-arithmetic-and-bits.md) | add, multiply, shifts, and, or, one bit |
| 6 | [Choices](06-choices.md) | `IF`, `ELSE`, `AND`, `OR`, bit tests |
| 7 | [Loops and jumps](07-loops.md) | `DO`, `WHILE`, `FOR`, labels, `GO` |
| 8 | [Routines](08-routines.md) | `CALL`, parameters, entries, `GO FAR` |
| 9 | [Arrays, pointers and data](09-arrays-and-pointers.md) | arrays, `POINTER`, `DATA` |
| 10 | [DISP and BASE](10-disp-and-base.md) | fields, static variables |
| 11 | [Quotes](11-quotes.md) | addresses and constants |
| 12 | [MAC inside NPL](12-mac-inside-npl.md) | the star line, `@MAC` |
| 13 | [Messages and the listing](13-messages-and-listing.md) | reading what the compiler says |
| 14 | [Working in VS Code](14-the-editor.md) | colouring, problems, compile, run, debug |
| 15 | [A jump table, a counting variable, exclusive or](15-more-statements.md) | `GOSW`, `FOR` with a variable, `XOR` |
| 16 | [The traps in one place](16-traps.md) | the nine things that catch everyone |
| 17 | [Real numbers](17-real-numbers.md) | `REAL`, `TAD`, the four calculations |

## Where the tutorial stops

Not covered: the real-time and `BRF` commands, `@LIB` and `@ELIB` (their rules are subtle and are written
down in `docs/npl/compiler-internals.md`), the less common operators. The reference for all of NPL is
`docs/npl/language.md`; how the compiler itself works is in `docs/npl/architecture.md` and
`docs/npl/compiler-internals.md`.
