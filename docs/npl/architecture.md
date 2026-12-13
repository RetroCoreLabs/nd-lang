# The NPL compiler - what each part must do

Written 2026-10-12 with `plan.md` and `language.md`. This is the design for OUR compiler, whose
output must be the MAC text the real `NPL-1896D` writes. The language facts it relies on are in
`language.md` with their sources; a fact that is only a guess is marked "probe".

## 0. The shape, in one picture

```
NAME.NPL --lexer--> tokens --parser--> statement tree --checker--> bound tree --emitter--> NAME.MAC
                                                            |                       |
                                                        symbol table           listing, messages
```

One pass, like the real compiler (manual 1.4: "The text is compiled in one pass"). There is no
intermediate form between the tree and the text, and there is no optimizer: NPL is a notation
for instructions, the programmer chose every register, and the goal is the same text as the real
compiler, which has no optimizer either (its whole output vocabulary is the 70-word mnemonic
table found in the binary, `language.md` section 9). An optional later pass that changes the
text would have to stand behind a flag that is off in every test.

The compiler is written in C99 like the rest of this repository, in `src/npl/compiler/`, and shares no
code with `src/planc/fe` (the PLANC front end): the lexical rules, the statement model and the symbol
rules are different in every detail that matters (5-character names, octal mode, the zero
register, `"..."` and `.` chains, statements as operator chains on one register). What it shares
is below, section 8.

## 1. Lexer

Input: a text file, CR LF or LF line ends, 7-bit (the real pack files carry even parity;
`ndtool -p` strips it on the way out and sets it on the way in).

State the lexer keeps: the number base (octal at start; `@OCT`, `@DEC`; `&` forces octal in
decimal mode), the carriage-return mode (`@ICR`: a line end is a blank; `@CR`: a line end ends a
statement), and the raw mode after `@MAC` (every line goes through unchanged until a line that
holds `@`).

Tokens:

| Token | Rule |
|---|---|
| line-level | a line whose first non-blank is `*`: the rest, without the `*`, is one RAW token for the emitter; first non-blank `@`: one COMMAND token with the rest; `%`: comment to end of line |
| NAME | letters and digits with at least one letter in the first five; the token carries the full text AND the 5-character key; a NAME that is a reserved word becomes that word (the list of `language.md` section 1). "At least one letter in the first five" means `450 SLC` with a blank is still one name per the manual: probe what the real lexer does with the blank |
| NUMBER | digits in the current base; a leading `&` forces octal; `#`-exponent floats start with a digit |
| CHAR | `##x` one character, `#xy` two characters packed (MAC rules) |
| STRING | `'...'`: the closing quote belongs to the string |
| QUOTE | `"` opens and closes a quoted data expression; inside it only names, numbers, `+ - * \` |
| operators | `:=` `=:` `:=:` `+` `-` `*` `/` `/\` `\/` `=` `>` `<` `>=` `<=` `><` `>>` `<<` `>>=` `<<=` `:` `;` `.` `(` `)` `,` `?` and the two complement marks (their exact characters: probe, the OCR shows a dash for both) |
| END | `;` or a line end in @CR mode |

The lexer must be able to say for every token which line it came from and how many lines have
passed since the last label (the real error text counts "lines after the label",
`language.md` section 9).

## 2. Parser

Recursive descent over statements; the grammar is small and flat (no nesting of subroutines,
no expression priority).

Program structure:

```
program     := { declaration | SUBR entry-list { declaration | labelled-statement } RBUS | command | raw }
declaration := type [ARRAY] [POINTER] decl-item { , decl-item }
             | SYMBOL sym-item { , sym-item }
             | DATA ( data-list )
             | BASE name  { declaration } ESAB
             | DISP (number | name [= number]) { declaration } PSID
decl-item   := name [ ( number ) | := data-expr | := ( data-list ) | := string | = name | = ? ]
statement   := [ label : ] ( expression-statement | GO [FAR] target | CALL target [ ( data-list ) ]
             | EXIT | EXITA | IF conditions THEN stmts [ ELSE stmts ] FI | IF conditions GO target
             | FOR control [ STEP number ] [ TO expression ] DO stmts OD | DO stmts OD
             | WHILE conditions | MIN name | [primary] GOSW target-list )
expression  := [ primary ] operation { operation }
operation   := load | store | swap | arith | shift | logical | bit | complement
operand     := register | name | name ( index ) | chain | number | symbol | quoted-expr | 0
chain       := operand . name { . name }
conditions  := condition { (AND | OR) condition }
condition   := [ expression ] relop [ expression ] | [ expression ] (BIT | NBIT) number | one-bit-register [NBIT]
```

What the parser must produce for the emitter: for every statement, the ordered list of
operations with, for each, the operator, the operand kind and the operand's symbol; for every
operand the "reference level" (`"..."` one level less). The primary register is decided by the
first operand (a register names itself; a constant, symbol or variable means A, AD or TAD by its
type; MIN and GOSW may start a statement without one).

Error recovery: the real compiler reports one message per statement and goes on with the next
(manual 8.5.1); what it does with the rest of a bad statement is a probe family of its own, as
`BUGS.md` B1 and B2 were for PLANC.

Commands are handled where they stand, in order, because `@OCT`/`@DEC`/`@ICR`/`@CR` change the
lexer and `@LIB`/`@ELIB` skip text: the parser owns the include-flag stack (a flag per symbol,
true while the symbol is undefined, or set by `@STLIB`/`@NSLIB`; the expression operators
`/\ \/ -`; the trailing comma and the "new @LIB ends the old one" behaviour of the sources are
probes).

## 3. Symbol table and semantic check

Key: the 5-character key, upper case. Two tables as in MAC: defined and undefined (forward
references to labels and entries are allowed and resolved by MAC, not by us; the real compiler
only reports LOCAL symbols still not defined when a subroutine ends).

An entry holds: kind (integer, double, triple, real, each as variable, array, pointer, array
pointer; symbol constant; label; entry; DISP name; BASE field name; command name is NOT a
symbol), the addressing attribute (global, local, base, disp), the scope (global or local to the
current SUBR), whether it is still delayed (`=?`), its value for symbols and DISP names, and the
BASE field it belongs to (for `K-BA,B`).

Checks the real compiler makes (each becomes a message, `language.md` section 9): a statement
outside a SUBR; a double definition; a load/store between a register and a variable of the
wrong width; an operation the hardware has not got (`ILL. OPERATION  -VAR-` names the element);
`MIN` on something that is not an integer; bad THEN/ELSE/FI and DO/OD nesting; a missing `(`
of a data list; a data expression with a label followed by `*`; a one-bit register loaded with
anything but 0 or 1.

At RBUS: local labels and local variables are killed (the emitter writes `)KILL` for them -
when, is a probe), undefined local labels are reported.

DISP arithmetic is done here: `DISP DV=10; INTEGER A,B; PSID` makes A=10, B=11 and DV=12 for
the next `DISP DV`.

## 4. Register state and "what the emitter needs to know"

There is no register allocation and no register memory: every register in the output was named
by the programmer or is fixed by the rule of the construct (X for an index and for chains, T for
the second side of a relation and for a FOR limit, A for the first side, AD/TAD by type). What
the emitter tracks inside ONE statement is:

- the primary register (set by the first operand, changed by a store into a register? - probe:
  `A+5=:T-2` is "AAA 5; COPY SA DT; AAT -2" by the manual's `X+5=:L-10` example, so a register
  store moves the primary);
- whether the next `-` is a sign (directly after `:=`) or a subtraction;
- the pending X loaded by a chain or an index (so that `A.NEXT.D3` is `COPY SA DX; LDX NEXT,X;
  LDT D3,X`).

Across statements nothing is remembered. (This is the big difference from `src/planc/be-nd100`,
whose register memory decides whether a load is written at all; here every load is written.)

## 5. Emitter (MAC text)

Writes one MAC statement per operation, from the mnemonic table, with the addressing form from
the symbol's attribute:

| attribute | load form |
|---|---|
| global variable | `LDA I (K` |
| local variable | `LDA K` |
| base variable | `LDA K-BA,B` |
| disp variable | `LDA K,B` |
| quoted name | `LDA (K` ; quoted pointer `LDA K` |
| pointer | `LDA I K` (local) - the global form is a probe |
| array element | `LDX idx` then `LDA K,X` / `LDA I (K,X` |
| constant | `SAA n` for A (range?), `LDA (n` otherwise: the ranges are probes |

Declarations: `K=*;0` was measured for a local integer (the manual says `K,0`); arrays
`K=*;*+n/`; lists as `;`-separated words; strings as `'...'`; aliases `K=OTHER`; `BASE BA` as
`BA=*+200`; DISP names as `K=n`. Each is a probe before it is written.

Structure: `NAME=*` for a label (measured `SU1=*`), `)FILL` at RBUS, `)KILL names` at RBUS when
there are locals (probe), `)LINE` at `@EOF`. Jumps for IF/FOR/WHILE use generated labels; their
names and numbering are the biggest unknown of the text comparison (the manual writes `BYPAS`
and `NEXT` as placeholders only). The conditional jumps are `JAF JAN JAZ JAP JXN JXZ JNC` for a
compare with zero and `SKP IF ... ; JMP` otherwise (manual 3.2.5.4).

Layout: the real compiler builds every line as a 64-word character image with the pieces at
fixed positions (`compiler-internals.md` section 5e: mnemonic at character 0, `,X` at 4, ` I`
or the shift type at 6, register fields at 8, ` (` at 12, operand at 14). Ours does the same -
one array per line, pieces stored at those positions, printed as characters - so the columns
are never computed. What the probes measure is only what the image does not fix: trailing
blanks, `;` versus a new line between the words of a declaration, the indent of label lines
(`              SU1=*` against `VAR=*;0`), written down in `docs/npl/text-format.md` and held
by the text comparison.

Raw lines and `@MAC` blocks: written unchanged, in place.

## 6. Listing and messages

The real compiler writes the listing to the list device: the source, and under a bad line its
message; when the list device is 0 the message goes to the terminal as `label+n ERROR, ...`.
Both forms are built from the pieces of `language.md` section 9. `@XREF` adds line numbers
and a cross-reference list: measured later, low priority.

Ours: `npl FILE.NPL -o FILE.MAC [-l FILE.LIST]`, messages on stderr in the terminal form, the
count `n ERRORS DETECTED` at the end, exit status 1 when n is not 0.

## 7. Tests

- `npl_unit`: lexer and parser cases (one C file per area, the pattern of `tests/unit/`).
- `npl_text`: every probe of `tests/npl/oracle/` compiled by ours and compared with its `.mac`
  golden file WORD FOR WORD after the same normalisation (trailing blanks, CR), with an `OPEN`
  list that names a `BUGS.md` entry per allowed difference and fails when a listed probe starts
  to match (the pattern of `tests/oracle/TEXT-OPEN` and `tests/bytes/OPEN`).
- `npl_diag`: the messages, word for word, against `.diag`.
- `npl_object` (phase 5): our MAC text assembled by the real MAC on the oracle lane, the BRF
  compared with the BRF of the real compiler's text through the same MAC, with `brfdump`.
- The SINTRAN units (phase 6): each unit of `NPL-SOURCE` through both compilers, text compared.

## 8. What is reused from this repository and what is not

| Reused | How |
|---|---|
| `tools/oracle/planc100-oracle.sh` | copied to `tools/oracle/npl-oracle.sh` and changed: the stages are NPL (`@DEV`) and MAC (`)9ASSM`), the files `:NPL`, `:MAC`, `:BRF`; the boot, log in, fifo driving, prompt waiting, PID handling and `ndtool` put/get stay as they are |
| `tools/oracle/run-probes100.sh` | the same twin: `run-probes-npl.sh` writes `NAME.mac`, `NAME.diag`, `NAME.brf` beside each probe |
| `src/ndtools/brf/main_brfdump.c` | prints both BRF files group by group for the object comparison (phase 5) |
| `tools/oracle/nd100-diff/lst.py` | lays two objects side by side; usable as it is on two BRFs |
| `tests/unit/test_main.c` and the ctest layout, `CMakeLists.txt` | the new targets are added the same way |
| `docs/measurements/`, `BUGS.md` numbering (a new letter, `P`), `tests/.../OPEN` lists | the same working method |
| the nd100x lane and the pack `BIGDISK0-K-100.IMG` | NPL and MAC are already dumped reentrant there (measured 2026-10-12) |

| Not reused | Why |
|---|---|
| `src/planc/fe/lexer.c`, `parse.c`, `types.inc`, `layout.inc`, `lower.c` | PLANC lexical and type rules; nothing of NPL fits (section 0) |
| `src/planc/ir/ir.h` | an IR of values and statements; an NPL statement is an instruction list already |
| `src/planc/be-nd100/*` | writes nd100-as text from the IR with a register memory that decides what NOT to write; NPL writes everything the programmer wrote |
| `src/ndtools/brf/aout2brf.c` | only needed if nd100-as is ever used for NPL output (owner question Q-NPL3 in `plan.md`) |

## 8b. What the real compiler's structure says for the design (read from the binary)

`compiler-internals.md` section 5b is the model. Three things to copy, one to keep as data:

- **Symbols at first sight.** The real LOOKUP makes an entry for every unknown name with
  "undefined" flags; later declarations fill it. Our symbol table does the same, so forward
  CALL/GO and `=?` need no second pass and the RBUS check lists exactly the entries still
  undefined and local.
- **A nesting stack with a legality table.** The real loop keeps seven words per IF/DO level
  and refuses a word by a table lookup (`ILL. STATEMENT`, `ILL. ELSE/FI/OD`). Ours keeps the
  same stack; the table of which word may follow which is a probe family of phase 4.
- **Element classes, not tokens.** The reader returns a class (integer constant, double
  constant, floating constant, string, reference, colon, name, reserved word with its code,
  register with its width flags 1/2/3 words) and the symbol entry. Our lexer should return the
  same classes so that the error messages fall out of the same decisions.
- **Tables as data.** The reserved words with their codes, the registers with their widths,
  the mnemonic strings and the class names are tables in the real compiler. Keep them as C
  tables in one file (`src/npl/compiler/tables.c`), because the reverse program of `reverse-npl.md`
  reads the same tables backwards.

## 9. Sizes to expect

The real compiler is 31 144 words of ND-100 code and data including its text buffers (the
BPUN); the manual says 6.5K words plus the symbol table. Ours: a lexer of about 400 lines, a
parser of 800, the symbol table 300, the emitter 900, the driver 150, the tests as much again -
about the size of `src/ndtools/brf` plus `src/planc/be-nd100/emit100_data.inc`. The work is not the code; it
is the probes that settle what text the real compiler writes for each form.
