# A type word with ARRAY or POINTER where an operand is wanted (PLAN C7, BUGS.md B4, 2026-12-11)

What PLANC-500 G does with `INTEGER ARRAY : t` and `INTEGER POINTER : t` when the line is read as a
statement (first line of an inner block, or after a statement). Read in `nd500/planc-500-g00.asm` and
followed with nd500x instruction traces of the compile (`TRACEF=<stem>` of `tools/oracle/planc500-oracle.sh`;
the call stack at every symbol read and every message was rebuilt from the trace). Addresses are hex.

## 1. The path

The inner statement list sends a type word (symbol kind 03) to the expression statement `0800D33C`, which calls
the expression routine `0800E416` (from `0800D3F4`). The operand table `0800A55C` sends kind 03 to `0800E6FE`:

1. `0800E708`: the type word is put back (`0800C618`).
2. `0800E716`: `08008130` reads the whole type: the type word (`08008149`), then in a loop (`08008388`) each
   ARRAY, POINTER, ... (kinds 05-0C, 0F). The first symbol that is none of them is put back (`08008682`).
3. `0800E72A`: `08009377` with that type, which calls `08008C70` (from `080093E8`): read a VALUE of the type,
   the reader a start value has. It goes by the type's class:
   - plain INTEGER: `08008D5B` (jump table at `08009E68`) to `08008DF0`, `0800D60D`, `0800E416`: an expression.
     For `INTEGER : t` that expression starts with `:`: ILLEGAL SYNTAX ":" (`0800F119`), the catcher
     `0800E41E` skips to the end of the statement, the error goes up. One message (probe FIB24).
   - an array (class 9): `08008CFC` calls `08008F46`. It reads a symbol (`08008F67`). `(` starts a list of
     values. Anything else is put back (`08008FC5`) and `0800C67E` is asked for kind 3CH, a string
     (`08008FD2`). `0800C67E` finds another kind, prints ILLEGAL SYNTAX "<symbol>" (`0800C777`; kind 3CH has
     no word to name, so no EXPECTS), puts the symbol back (`0800C738`) and returns with no error. Then
     `0800B455` (called at `08008FE4`) checks that the element type has class 4: if not, ILLEGAL DATA TYPE
     "<element type>" (`0800B474`), the error goes up to the catcher of `0800E72A` (`0800E732`, `0800E41E`)
     and the rest of the statement is skipped.
   - a pointer (class 8): `08008D41`, `08008DC3`, `080091EB`. It reads a symbol (`080091F6`). A constant
     (kind 02) and ADDR (kind 3E) go other ways (not followed). Anything else: `080092E6` calls the local
     piece `08009181`: the symbol is put back, `0800C67E` is asked for kind 4, a data-element (`08009194`):
     ILLEGAL SYNTAX "<symbol>", put back, no error. Then `0800B455` with the symbol's type and class
     (`080091AB`), and `0800AE7A` compares the symbol's type with the pointer's target (`080091BE`); not
     fitting (`08011464`), INCOMPATIBLE DATA TYPES "<symbol>" (`080091DD`). The error goes up; the rest of
     the statement is skipped.
4. With no error the array value is the operand. The operator loop `0800F143` reads the symbol that was put
   back:
   - `:` (kind 33, priority 7): a binary operator (`0800F2B5`, `0800F3D0`); its right operand is read by
     `0800FD73`, `0800FE4D`, `0800E45A`. An unknown name there is ILLEGAL SYNTAX "T" (`0800F119`, the
     operand table's default `0800F104`); the catcher skips to the end of the statement. A number or a
     data-element is read; then the version check of `:` (`0800A1BA`, called at `0800F3E3`) asks `0800B455`
     for class 8 (a pointer) on the left (`0800AC2F`) and names the left operand's type, an array type with no
     name: ILLEGAL DATA TYPE "".
   - an identifier (`INTEGER ARRAY t`): not an operator, the expression ends, the statement ends with the
     warning EXPRESSION DOES NOT STORE A VALUE (`0800D467`), and the name starts the next statement
     (`080049E2`): ILLEGAL SYNTAX "T".
   - the end of the statement (`INTEGER ARRAY`): the expression ends, the warning follows.

## 2. Measured on PLANC-500 G (nd500x), the same as PLANC-100 F where both were run

| Line 12 of the probe | Messages |
|---|---|
| `INTEGER ARRAY : t(0:3)`, `: t`, `: t : u`, `: t(0:3), u(0:2)`, `: (t)` (FB13, FB15-FB17, FB21, FB27, FIC09) | `":"`, `"T"` |
| `INTEGER2`, `INTEGER4`, `INTEGER1`, `BYTE ARRAY : t` (FIC01, FIC02, FIC07, FIC04) | `":"`, `"T"` |
| `BOOLEAN`, `REAL`, `REAL8`, `day ARRAY : t` (FIC03, FB26, FIC05, FIC06) | `":"`, ILLEGAL DATA TYPE "<element type>" |
| `INTEGER ARRAY : 5`, `: n`, `: 5 + 1` (FB28, FB29, FIC08) | `":"`, ILLEGAL DATA TYPE "" |
| `INTEGER ARRAY` (FB19) | `"END OF STATEMENT"`, warning EXPRESSION DOES NOT STORE A VALUE |
| `INTEGER ARRAY t` (FB20) | `"T"`, the warning, `"T"` |
| `INTEGER POINTER : t`, `: n`, `: t, u` (FB18, FB30, FB31) | `":"`, INCOMPATIBLE DATA TYPES ":" |
| `INTEGER POINTER , t` (FIC10) | `","`, INCOMPATIBLE DATA TYPES "," |
| `INTEGER ARRAY , t` (FIC11) | `","`, `"T"` |
| `INTEGER ARRAY ) t` (FIC12) | `")"`, the warning, EXPECTS "ENDIF" ILLEGAL SYNTAX ")", `")"`, line 14 `"ENDIF"` |
| `INTEGER POINTER` (FB22) | `"END OF STATEMENT"`, then the compiler stops: no summary line |
| `INTEGER POINTER t` (FB23) | `"T"`, then the compiler stops: no summary line |

The tests/oracle100-fe FIB probes (PLANC-100 F) have the same messages, except FIB22 and FIB23, where
PLANC-100 F goes on: `INCOMPATIBLE DATA TYPES "END OF STATEMENT"` and `ILLEGAL DATA TYPE` with no name.

## 3. Read but not settled

- FB22, FB23: after the first message `0800B455` reads the class of the symbol's type (`080091AB`); for the end
  of the statement and for an unknown name that type word looks to be 0 - NOT PROVED: the trace stops being
  useful after the stop, and the memory word was not dumped. A zero there would make PLANC-500 G read through
  address 4. PLANC-100 F prints ILLEGAL DATA TYPE with no name for T; in PLANC-500 G a message with no name is
  what `0800500A` gives for a zero entry (`08005032`), but PLANC-100 F's code was not read. Under nd500x the
  compile ends with no summary line. Whether a real ND-500 does the same (the read of word 4 of the data
  segment) is not known, so neither PLANC-500 G nor PLANC-100 F is copied for these two.
- FIC11 (`,` after the array value): `,` is a binary operator in a statement (`0800F15D`); ours never takes `,`
  as an operator, so this case is not built.
- FIC12 (`)` after the array value): the statement list's handling of `)` was not read.
- A string or `(` after `INTEGER ARRAY`, a constant or ADDR after `INTEGER POINTER`, and other type words
  before ARRAY (a set, a record, BYTES, a RANGE type) were not followed.

## 4. Ours

`type_value_operand` in `src/fe/parse.c` (called from `parse_operand_keyword` and for a type name in
`parse_name_operand`), the `:` after an array value in `binary_step`, and the warning in the expression
statement. Only the measured cases above are taken; the others keep the old path.
