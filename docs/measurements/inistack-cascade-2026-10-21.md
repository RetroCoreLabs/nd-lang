# INISTACK cascade and the argument checks of standard words (BUGS.md A6, PLAN C9)

Date 2026-10-21. Oracle: the `.diag` files kept next to the probes in `tests/oracle/dcl` (PLANC-500 G;
the same sources on PLANC-100 F are in `tests/oracle100-fe`). All 23 probes were compared with our
messages first; 22 differed in the way BUGS.md A6 said, STD06 too.

## What the real compiler does (read from all probes of the groups STI, STJ, STK, STL, STM, STN)

INISTACK, second statement of the main program (a second INISTACK straight after the first is taken):

| text after the word | messages (line of the statement) |
|---|---|
| `stack` (an array) | none |
| `n`, `(n)` (a scalar name) | INVALID ARRAY FOR INISTACK INVOCATION "N" |
| `+`, `-` | INVALID ARRAY ... "+" (built before) |
| `=:`, a number, end of statement | EXPECTS "(" ILLEGAL SYNTAX "x"; ILLEGAL SYNTAX "x"; EXPECTS ")" ILLEGAL SYNTAX "x"; INVALID ARRAY ... "INISTACK" (x is the token: `=:`, empty for a number, END OF STATEMENT) |
| `(n + 1)` | EXPECTS ")" ILLEGAL SYNTAX "+"; INVALID ARRAY ... "N" |
| `(stack, n)` | EXPECTS ")" ILLEGAL SYNTAX ","; ILLEGAL SYNTAX "," |
| `stack, stack` | ILLEGAL SYNTAX "," |
| `stack(0)` | WARNING EXPRESSION DOES NOT STORE A VALUE |
| the word in `OUTPUT(1,'I4',inistack)` | ILLEGAL SYNTAX "INISTACK" |

Reading: the bracket is optional, the name is read, `)` is asked for at the next token (message,
reading goes on), the array is checked at once (so INVALID ARRAY stands before what is left of the
statement), and a message that fails the statement drops the rest. With nothing readable as a name the
four messages come in a fixed order and the last names the word, not a token. Declared again
(`INTEGER : inistack`) gives the same (STI03 against STJ16, STI11 against STI13).

Standard words with brackets first in a statement (`word(n) =: n`, n an INTEGER):

| word | real message |
|---|---|
| OR XOR AND IN SHIFT MOD BLOCKSIZE (they take a left value) | ILLEGAL DATA TYPE "word" |
| DISPOSE CLOSE (no out-value) | ILLEGAL DATA TYPE "word" - on the store, because `CLOSE(f)` alone is taken (file/FI02, FI07) |
| OPEN (one parameter) | INVALID PARAMETER LIST "OPEN" |
| BIT_POSITION (a plain INTEGER, no component) | INVALID PARAMETER LIST "BIT_POSITI" (cut to ten letters; SIZE and BIT_SIZE take the same text without a message, STL17, STL18) |

INSERT APPEND REMOVE CONVERT FORCE were built before (ILLEGAL SYNTAX with the word).

## What was built

`src/fe/parse.c`: `prefix_inistack` (the table above), `inistack_array_error` (the array check, now also
called when the argument is read), the comma after an INISTACK statement, the infix words with a bracket,
`check_store` (DISPOSE and CLOSE as a source), OPEN with one parameter. `src/fe/types.inc`: BIT_POSITION in
`check_std`. First try put DISPOSE and CLOSE into `check_std`; file/FI02 and FI07 (`CLOSE(f)` taken by the real
compiler) failed, so the rule was moved to the store.

## What is not built, and what is not verified

- STD06 (`2 mod 3 =: n` with MOD declared): EXPECTS "(" ILLEGAL SYNTAX "" and INVALID PARAMETER LIST
  "MOD". The same shape with MOD not declared gives no message (tests/oracle/be/BE05). One probe; what the
  declaration changes is not known. BUGS.md A6.
- Not verified: tokens other than `=:`, a number and the end of the statement behind INISTACK; an element
  of an array other than `stack(0)` (a scalar with an index, a two-dimensional element); DISPOSE of a
  pointer or CLOSE of a file stored; OPEN with two or three parameters; BIT_POSITION of a component or of
  a non-INTEGER name; the infix words with a bracket in the middle of a statement; PLANC-100 F for the
  words not in `tests/oracle100-fe`.

## Gates

`planc_unit_tests`: 216 of 216 (before: 216). Message texts G: 1670 match, 1 open (before: 1648).
