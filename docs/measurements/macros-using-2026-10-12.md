# Macros and USING blocks - PLANC-500 G, measured 2026-10-12

Probes: `tests/oracle/pre/MACnn.PLNC` (macros), `tests/oracle/exp/USEnn.PLNC` (USING). Each
was run through the real compiler with `tools/oracle/run-probes.sh`; the `.diag` and `.out`
files beside a probe are what it said and what the program printed. "Listing" below is
`oracle-out/NAME/NAME.LIST`, which shows the text of every macro call under the line of the
call.

The manual's page on macros is RM 10790-10850 (rules C-016 to C-024 of
`docs/spec/routines-modules-commands.md`); on USING, RM 7663-7740 (rules S-062 to S-065 of
`docs/spec/expressions-statements.md`). Where the real compiler does something else than the
manual says, the measurement is what our front end follows.

## 1. Macros

### 1.1 The text of a call is put into the source and read as source

| Fact | Probe | Evidence |
|---|---|---|
| The parameters are put in as text and the result is read again from its first character: `INTEGER` and `2` make the word `INTEGER2` | MAC20 | `ex(INTEGER,2) : i,j` declares two 2-byte data-elements (data at 2264B and 2266B); the program prints 4464 for 70000 |
| A call may stand anywhere in a statement | MAC06, MAC07 | `m1(5) * 2 =: a` prints 12 |
| A call in the text of a call is carried out too, also a call of the macro itself | MAC13, MAC16 | `p("f(1)","f(2)")` prints 101 and 102; `cnt(3)` with a `$IF` in the body prints 6 |
| A compiler command in the body is carried out when the macro is called | MAC16, MAC04 | `$IF "n" = 1 $THEN` chooses the branch per call |
| The end of the text of a call is a token boundary: what follows the call is not joined to it | MAC25 | `ex(1,2)3 =: a` is the statement `12` (warning `EXPRESSION DOES NOT STORE A VALUE`) and then `3 =: a` |
| Macro names are not looked for inside a string or a comment | MAC26 | `OUTPUT(1,'A','nm ')    % nm in a comment` prints `nm`; `nm =: a` on the next line stores 77 |
| Only the first ten characters of a macro name count | MAC15 | `verylongname2` calls the macro `verylongname1` |
| The listing shows the text of each call, in upper case outside strings, and `$ENDMACRO` at its end. Letters in a string keep their case in what is compiled | MAC13 | `sh('Hello')` prints `Hello` |

### 1.2 The body keeps its line ends - the manual's own example does not compile

The body is the text from the line after `$MACRO` up to the `$ENDMACRO`. **Every line end
in it is part of the text, also the one of the last body line.** So a macro written as the
manual prints its example (RM 10818),

```text
$MACRO exmac (param1,param2)
"param1""param2"
$ENDMACRO
exmac(INTEGER,2) : i,j
```

gives `INTEGER2`, a line end, and then ` : i,j`: the statement ends after `INTEGER2` and the
real compiler answers `EXPECTS ":" ILLEGAL SYNTAX "END OF STATEMENT"` (probe MAC01, nine
messages for that one line). For the same reason `two =: j` with a body `2` is the statement
`2` and then `=: j`.

Two forms give a text without a line end, and with them a call can be part of a statement:

| Form | Probe | Evidence |
|---|---|---|
| `$ENDMACRO` on the last line of the body: `("x"+2) $ENDMACRO` | MAC07 | prints 14 |
| `&` at the end of the last body line: `("x"+1) &` and `$ENDMACRO` on the next | MAC06, MAC20 | prints 12; `"p1""p2"&` makes `INTEGER2` |

A comment may stand after the name and the parameters on the `$MACRO` line, in the body and
after `$ENDMACRO` (probe MAC23).

**Never finishes:** an operator character directly in front of the `$ENDMACRO` - the body
line `-&` with `$ENDMACRO` on the next line (probe MAC24). The compiler reads to the end of
the file and ends without a summary line. Our front end refuses that shape with a message of
its own.

### 1.3 Lines

| Fact | Probe | Evidence |
|---|---|---|
| A message about the text of a call carries the line of the call | MAC03 | `undef2` is in the second line of the body; the error is on line 11 and on line 13, the two calls |
| The lines of the text are not counted | MAC03 | `17 LINES COMPILED` for a file of 16 lines |

### 1.4 The call

| Fact | Probe | Evidence |
|---|---|---|
| A macro without formal parameters is called by its name alone. A `()` after it is left in the source | MAC10 | `none` works; `none()` gives `ILLEGAL SYNTAX ")"` |
| A macro with formal parameters needs `(` after the name; blanks may stand between | MAC01 | `show (i)` is taken as a call |
| Without the `(`: `EXPECTS "(" ILLEGAL SYNTAX "END OF STATEMENT"`, and then the compiler never finishes | MAC05 | no summary line |
| `()` is one empty parameter | MAC10 | `one()` with the body `2"x" =: b` stores 2 |
| Blanks around a parameter are part of it | MAC13 | listing: ` 7   =:  A` |
| A parameter in double quotes may hold `,` and `)` | MAC13 | `sh("'a,b)'")` prints `a,b)` |
| Without the quotes a `)` ends the list: `p(1,f(2))` has the parameters `1` and `f(2`, and the call `f(2` in the text is not closed on its line: `ILLEGAL CHARACTER` | MAC14 | one message |
| A statement with a call may be followed by `;` and another statement, and may follow one | MAC22 | `5 =: b; m; OUTPUT(1,'I8',a+b)` prints 7. (RM 14591 says nothing may follow the semicolon.) |

### 1.5 The wrong number of parameters

`INVALID PARAMETER LIST` is a **warning**, and it is followed by the error
`ILLEGAL CHARACTER`: the compiler goes on and compiles the body with something in the place
of one parameter that it cannot read.

| Call, for a macro with the formals `(x,y)` | Probe | What the listing shows |
|---|---|---|
| `p(7)` | MAC17 | `7 =: A` is compiled, the line with `"y"` is the illegal character |
| `p(7,8,9)` | MAC18 | the line with `"x"` is the illegal character, `8 =: B` is compiled |
| `one(1,2)` for a macro with one formal | MAC05 | warning and `ILLEGAL CHARACTER` |

Which parameter is lost depends on the numbers in a way that was not worked out. Our front
end gives the two messages and compiles nothing of the body.

### 1.6 The double quote

The double quote is an operator character in the real compiler, like `+`: `3+"Y"` is
reported as `ILLEGAL SYNTAX "+""` (the `+` and the quote are one token, probe MAC11), and a
quote standing alone is named `"""` (probe MAC12). The lexer follows that.

In a macro body:

| Text | Probe | What happens |
|---|---|---|
| `"x"`, x a formal parameter | MAC01 | the parameter. Two references may touch: `"param1""param2"` |
| `"q"`, q no formal parameter | MAC12 | warning `ILLEGAL FORMAL PARAMETER IN MACRO` on the body line; one quote is left in the body, and the call then gives `ILLEGAL SYNTAX """` |
| a quote in a string or in a comment of the body: `'say "x" now'` | MAC27 to MAC30 | plain text: nothing is replaced, no message; the string prints with the quotes and the name (measured 2026-10-12, `frontend-2026-10-12.md` section 8) |
| a quote directly after an operator character: `("x"+"y")` | MAC11 | the quote after `+` is no reference. The body keeps `+"Y`; the next quote, in front of `)`, gives `ILLEGAL FORMAL PARAMETER IN MACRO` and then `ILLEGAL PARAMETER REFERENCE IN MACRO BODY`, stays in the body, and the `)` is gone. Write `"x" + "y"` |

The names of the formal parameters do not clash with data-elements or with the formals of
other macros (probe MAC08: four macros that share `x` and `y`, one with a formal named like
a data-element; all work). What RM 11369 means by a formal that "clashes" was not found.

Not measured, and refused by our front end with a message of its own: a double quote in a
string, in a comment or after `#` in a body; a quote followed by a blank, a digit or a line
end; a double quote inside an actual parameter that does not start with one; text between
the closing quote of a parameter and the `,` or `)`.

### 1.7 Names, scope, nesting

| Fact | Probe | Evidence |
|---|---|---|
| A macro shares its name space with data-elements: a name that is taken is the **error** `IDENTIFIER ALREADY SPECIFIED/DECLARED "ABC"`. The command line, the body and the `$ENDMACRO` are then compiled as the source text they are, ending with `MISPLACED ENDMACRO COMMAND` | MAC04 | six messages |
| The same for a name that is already a macro; the name on the `$MACRO` line is then itself expanded | MAC19 | the listing shows `1` under the `$MACRO m` line |
| A macro defined inside a routine is gone after its `ENDROUTINE` | MAC15 | `loc(2)` in the next routine: `ILLEGAL SYNTAX "LOC"` |
| A definition in text that `$IF` skips is not made; a call in such text is not looked at | MAC22 | two definitions of `m` in the two branches, no message; `nomacro(1,2` in a skipped line, no message |
| A definition ends at the first `$ENDMACRO`. A `$MACRO` inside a body is not noticed then; when the outer macro is called, the call gives `ILLEGAL NESTED MACRO DEFINITION` and the rest of the text is not read | MAC09 | the second `$ENDMACRO` is `MISPLACED ENDMACRO COMMAND` on its own line; the error is on the line of the call |
| A stray `$ENDMACRO` is `MISPLACED ENDMACRO COMMAND` - without the `$` the manual prints (RM 11469) | MAC04, MAC09, MAC10 | |
| Fifteen calls inside each other are carried out; the sixteenth is `TOO MANY NESTED INCLUDES, MACRO/INLINE EXPANSIONS`, followed by `ILLEGAL CHARACTER` | MAC21 | the listing shows the body fifteen times |

Not measured: how an `$INCLUDE` counts towards the fifteen; `MACRO` written without `$`; a
definition on one line; a parameter list that goes on after `&`; `$ENDMACRO` inside a string.

### 1.8 Messages in passing

Three things the macro probes showed about messages in general:

- A number has no name in a message: `MISPLACED STATEMENT ""` for a statement that starts
  with `5`, `ILLEGAL SYNTAX ""` (probes MAC04, MAC19; LEX02 and LEX03 match word for word
  since this was built).
- After `MISPLACED STATEMENT` at the outer level of a module the statement is still read as
  an expression: `abc` and `5` get the warning `EXPRESSION DOES NOT STORE A VALUE` after the
  error, `2 =: a` gets none (probes MAC04, MAC19).
- The warning about a statement that stores nothing is given when the statement is done,
  after the errors found inside it (probe MAC11).

## 2. USING ... ENDUSING

`USING` and `ENDUSING` are not in the manual's list of keywords. Version G knows them as
predeclared words (probes KW38, KW39: declaring one gives the warning
`IDENTIFIER ALREADY SPECIFIED/DECLARED`).

### 2.1 What it does

| Fact | Probe | Evidence |
|---|---|---|
| The form of the manual works: `USING item`, statements on the following lines, `ENDUSING`; the items may be a record, an element of an array of records, or a record pointer | USE01 | prints 11 12 21 22 31 32 63 |
| Every item is turned into a pointer once, at the `USING`. Changing the index (`3 =: i` inside `USING ra(i)`) or the pointer (`ADDR(r1) =: pp` inside `USING pp`) changes nothing inside the block (S-065) | USE01 | 22 goes to `ra(2).cnt`, 32 to `ra(3).cnt` |
| A component is an ordinary operand inside the block: `num + cnt =: i`, `num + loc RETURN` | USE01, USE06 | |
| With a list, a component name that two records share means the record written LAST; the other is reached with its qualifier (S-064) | USE02 | `USING v1, v2` / `5 =: f` / `8 =: v1.f` gives `v2.f` = 5, `v1.f` = 8 |
| Blocks nest; the inner one hides the outer one's names, and they are back after its `ENDUSING` | USE02 | `USING v2` / `USING v1` / `9 =: f` / `ENDUSING` / `10 =: f` gives `v1.f` = 9, `v2.f` = 10 |
| A block may stand inside an `IF`, and a `RETURN` may leave it | USE06 | prints 1005 1109 7 8 1100 |

### 2.2 The code

For every item the real compiler takes four bytes in the frame of the routine and stores the
address there (listing of USE01 and USE06):

```text
  14  USING r1          W1 := <address of r1>      W1 =: B.24B
  15    11 =: num       W MOVE 13B,IND(B.24B)
  16    12 =: cnt       H MOVE 14B,W1.4B           W1 still holds the address
  19  USING ra(i)       W2 := i   W2 * 16B   BY3 LADDR ra-16B(W2)   W3 =: B.30B
  25  USING pp          W4 =: B.34B                the value of the pointer
```

- The places come after the declared data-elements of the routine, one per item, in the order
  the `USING`s stand in the routine; a place is not used again after `ENDUSING` (USE06: the
  parameters at B.24B and B.30B, the local at B.40B, the three items at B.44B, B.50B, B.54B).
- For a record that is a parameter the address is the word the caller passed
  (`W2 := B.24B` / `W2 =: B.44B`).
- A component is reached through the stored pointer (`IND(B.24B)`, or `R := B.50B` and
  `R.0B`), or through a register the compiler remembers to hold it. Our compiler always
  loads the pointer.

### 2.3 Messages

| Source | Probe | Real compiler |
|---|---|---|
| `USING i`, i an INTEGER | USE03 | warning `MUST BE A RECORD OR RECORD POINTER "INTEGER"`. The item still gets its place, which is cleared (`W STZ B.24B`); it brings no names; the statements inside are compiled as they stand |
| `ENDUSING` with no `USING` open | USE04 | warning `ILLEGAL USING-ENDUSING NESTING` on its line, nothing else |
| `USING` with no `ENDUSING` before `ENDROUTINE` | USE05 | the same warning on the line of the `ENDROUTINE`; the code is as if the `ENDUSING` stood there |
| a component name used after the `ENDUSING` | DCL43 | `QUALIFIER REQUIRED FOR THIS RECORD COMPONENT "<name>"`, as for a component named alone anywhere outside a block |

A data-element declared at the outer level of a module with the name of a component of a
record type declared before it gets the warning `IDENTIFIER ALREADY SPECIFIED/DECLARED`
(first forms of USE02, with the component `h` and `INTEGER : h`); the rule is in `docs/measurements/types-2026-10-12.md` section 1.

Not measured, and refused by our front end with a message of its own: an item that is no
record, no record pointer and no INTEGER (how its type is named in the warning); a
declaration inside the block. Not measured and not refused: a `GO` into or out of a block
(D-79); a block closed by `ENDIF` or another end word before its `ENDUSING`.
