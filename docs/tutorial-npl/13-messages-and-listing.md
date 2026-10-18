# 13. Messages and the listing

## What you will learn

- how to read the compiler's messages;
- what the listing shows;
- the messages you will meet first, with a program that causes each.

## Anatomy of a message

<!-- file: ch13/T1301.npl -->
```text
SUBR S
A:=
RBUS
```

<!-- file: ch13/T1301.diag -->
```text
3 IN S ERROR, ILL. OPERATION  -A-

- END OF COMPILATION
1 ERRORS DETECTED
```

The line `3 IN S ERROR, ILL. OPERATION  -A-` has four parts:

| Part | Meaning |
|---|---|
| `3` | a line number. In these examples it is one more than the source line (the statement is on line 2). |
| `IN S` | the routine, `S`. A message before any routine has no `IN` (`docs/npl/language.md` section 9). |
| `ERROR, ILL. OPERATION` | what is wrong: an operation that cannot be done. |
| `-A-` | the word the compiler was looking at when it saw the error. |

After the messages come `- END OF COMPILATION` and the error count.

## The listing

With `--list=FILE` the compiler also writes the source lines with each message below the line where it was
found:

<!-- file: ch13/T1301.list -->
```text
SUBR S
A:=
***** ERROR, ILL. OPERATION  -A-

RBUS
@EOF
```

The listing starts with an empty line and ends with `@EOF`, the end command. The message line begins with
five stars. The empty line after the message separates it from the next source line.

## The same message in plain words

The real compiler's words are short and old. `npl` can also print the message in a form that an editor or a
`make` run understands, with the file, the **source** line and column (here line 2, column 4: this position is the place in your file, not the
line count of the classic message) and a plain sentence, and the real text in brackets
at the end:

```text
npl --messages=modern tests/npl/tutorial/ch13/T1304.npl
tests/npl/tutorial/ch13/T1304.npl:2:4: error: this operation cannot be done with this operand: 'UNDEF' (in routine S) [NPL009; NPL-1896D: ERROR, ILL. OPERATION  -UNDEF-]
1 error
```

`npl --list-errors` prints the whole table of messages: the code, the real text and a plain explanation.

## The messages you will meet first

**A name that is not known.** In `A:=UNDEF` the compiler gives the same `ILL. OPERATION` as before, with the
name, and not an "undefined" message:

<!-- file: ch13/T1304.npl -->
```text
SUBR S
A:=UNDEF
RBUS
```

<!-- file: ch13/T1304.diag -->
```text
3 IN S ERROR, ILL. OPERATION  -UNDEF-

- END OF COMPILATION
1 ERRORS DETECTED
```

**A name declared twice:**

<!-- file: ch13/T1302.npl -->
```text
SUBR S
INTEGER V
INTEGER V
RBUS
```

<!-- file: ch13/T1302.diag -->
```text
4 IN S ERROR IN DECL  -V-

- END OF COMPILATION
1 ERRORS DETECTED
```

`ERROR IN DECL` says the declaration is wrong. The second `INTEGER V` has no effect: the MAC text of this example
has the single line `V=*;0` (the file `tests/npl/tutorial/ch13/T1302.mac`).

**An `ELSE` or `FI` that does not belong:**

<!-- file: ch13/T1303.npl -->
```text
SUBR S
IF A=0 THEN A:=1 ELSE FI FI
RBUS
```

<!-- file: ch13/T1303.diag -->
```text
3 IN S ERROR, ILL. ELSE/FI/OD

- END OF COMPILATION
1 ERRORS DETECTED
```

`ILL. ELSE/FI/OD` is a second `FI` with no `IF` left to close. The compiler still wrote MAC text for it (see
`tests/npl/tutorial/ch13/T1303.mac`), but the program is not what you meant.

**A missing `FI`** is `NO FI/OD` (chapter 6). **A register that cannot take a value** is `ILL. OPERATION`
(chapter 3). **A store that was a load** gives no message at all (chapter 4).

## Try it

Make an error on purpose in each chapter's example, one at a time, and write down the message. A short
table of your own is the best way to learn them.
