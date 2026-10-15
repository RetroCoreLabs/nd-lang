# The front end of PLANC-500 G against src/fe (plan K1, 2026-10-15)

The map for phase K: every routine of the real compiler's front end (`nd500/planc-500-g00.asm`,
addresses in hex), what it does, and the `src/fe` code that stands for it today:

- **READ**: `src/fe` follows the real code as it was read.
- **FITTED**: built from probe output or the manual; no real routine was read behind it.
- **MISSING**: the real compiler has it and `src/fe` has nothing like it.

Read only; nothing was run. The scanner is in `lexer-real-2026-10-15.md`, the error catchers,
parse states and message routines in `recovery-2026-10-15.md`. Part 1 (statements,
declarations, symbol table, messages) is added when that map is finished; part 2 is below.

## Part 2 - Expressions and type checks

### Structure

- ONE parser routine: `0800E416` (`ents $A0`), running to `0800FC17`. After each call an error
  goes to the catcher `0800E41E`.
- Called from itself (recursion), the IF condition `0800D56D`, CASE `080097C9`, `08009D72`, the
  expression statement `0800D3F4`, `0800D2A7`, `0800D2C2`, `0800D629`, `0800D6E1`, `0800D80D`,
  and the `$` compile-time expression in the symbol reader (`0800C097`).
- What the symbol reader (`0800BF1A`, table `0800A284`) hands it:

| Token | Symbol kind |
|---|---|
| integer number | 02 (`0800B69B`) |
| real number | 02 (`0800B79A`) |
| string | 3C |
| scanner kind 6 (not identified) | 37 |
| `(` `)` `,` end of statement | 30, 31, 34, 2F |
| `@` | 04 |
| unknown name | 1 |
| found name | the entry's +4 bits 0-6 |

- Symbol entries are 30H bytes. +14H and +18H are the operand types of a version, +28H links to
  the next version of the same operator, and for a type entry +24H is its size (INTEGER 4,
  REAL8 8, INTEGER2 2).
- A message descriptor is address, 0, last index (length minus 1).

### 1. Driver and loop

| Real routine | Does | src/fe today | Status |
|---|---|---|---|
| `0800E416` / `0800E45A` | read a symbol, jump on its kind through `0800A55C` | `parse_expr`, `parse_operand` | FITTED |
| `0800E41E` | catcher: skip to kind 18H-2FH, put it back, pass the error on | none (only `expression_catcher_skip` for IF conditions and refused statements, built 2026-10-15) | MISSING in general |
| `0800F143` | operator loop: read a symbol; `(`, kind 4 class B, kinds 33, 34, 35, 39, 3A, 3B, 3F, 40, 41, 44-46 go on, anything else ends | `parse_expr` loop | FITTED |
| `0800F1B3`-`0800F1BC` | goes on only if the entry's priority is above the current minimum (strict, so left to right). Priority 2-4 also needs `08008F9C` set (meaning not settled) | `binary_strength`, `y->prio < min` | FITTED |
| `0800F15D` | `,` ends the expression inside a list (`B.18`); otherwise `,` is a binary operator, priority 6, op code 2E | `parse_list` (`,` is never an operator) | MISSING |
| `0800F1D8`-`0800F1F6` | left operand of class 2 (VOID): ILLEGAL DATA TYPE "<operator>" | `check_binary`, C_VOID | FITTED |
| `0800FBE2` | puts the symbol back; a result with no type: MISPLACED STATEMENT "" (`0800FBFB`) | none | MISSING |
| `0800FB98` | kind 0 or 1 after an operand: NOT PREVIOUSLY DECLARED (`0800FBA2`); inside `$` (`08008E2C`) it takes FALSE and goes on | `parse_expr` stops at an identifier that is not a routine | MISSING |
| `0800F104` | no operand start: ILLEGAL SYNTAX "<symbol>" (`0800F10E`); inside `$`: FALSE | `parse_operand` | not checked |

### 2. Operand-start table `0800A55C` (kinds 00-57)

| Kind | Routine | Does | src/fe today | Status |
|---|---|---|---|---|
| 02 constant, 03 type, 04 value or operator word, 07 SET, 10 TYPEOF, 36 (not identified), 3C string, 3F IND | `0800E63B` | general operand: IND to `08011170`; record or qualifier `0801097A`; versions `0800A1BA`; MONITOR_CALL `0800FC5B` | `parse_operand`, `parse_prefix_call` | FITTED |
| 30 `(` | `0800E475` | E416 again, expect `)` (`0800C67E`) | `parse_operand` | FITTED |
| 54 `++`, 55 `--` | `0800E4A4` | INVALID PARAMETER LIST (`0800E4BF`), ILLEGAL SYNTAX (`0800E511`), ILLEGAL DATA TYPE unless class 4, 5 or 8 (`0800E56B`, `0800E5AD`) | strength 10 only | FITTED |
| 3E ADDR | `0800E8EB` | ILLEGAL SYNTAX (`0800E92C`) | `parse_prefix_call`, `is_addr` | FITTED |
| 42, 43 MININDEX, MAXINDEX | `0800E9F0` | UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME (`0800EA9C`), INCONSISTENT DIMENSIONS (`0800EAD0`) | `parse_prefix_call`; both messages absent | FITTED; messages MISSING |
| 49 BIT_POSITION | `0800EB0E` | INVALID PARAMETER LIST (`0800EB29`) | `predeclare` | FITTED |
| 47 SIZE, 48 BIT_SIZE | `0800EC68` | INVALID PARAMETER LIST (`0800EC4C`, `0800EE13`) | `predeclare`, `check_std` | FITTED |
| 4A NEW | `0800EF74` | ILLEGAL DATA TYPE (`0800F0E3`) | `predeclare` | FITTED |
| all others | `0800F104` | ILLEGAL SYNTAX | see section 1 | not checked |

Where NOT PREVIOUSLY DECLARED for an unknown name AS AN OPERAND comes from is not settled:
kind 1 goes to `0800F104`, and `08008130` (called at `0800E716`) has that message at
`0800823A`.

### 3. After-operand table `0800A758`

| Kind | Routine | Does | src/fe today | Status |
|---|---|---|---|---|
| 30 `(` | `0800F20C` | node kind 8, E416 for the list; op 2F (`:`) to `080105EF` (INCONSISTENT DIMENSIONS `0801071D`), else `08010075` | `parse_postfix` | FITTED |
| index | `08010075` | MORE SUBSCRIPTS THAN IN THE ARRAY DECLARATION (`08010327`); ARRAY INDEX OUT OF RANGE (`0801055E`, `080105A5`) | `parse_postfix` (first message only) | FITTED; second MISSING |
| index | `08011249` | MULTIDIMENSIONAL ARRAY NOT ALLOWED HERE (`080113F1`) | none | MISSING |
| 04, 33, 34, 3B, 3F | `0800F2B5` | binary operator or routine; RETURN / ERRETURN (`08011470`, `080114E8`): ILLEGAL SYNTAX as a warning (`0800F30A`); calls `0800A1BA` | `infix_routine`, `parse_expr` | FITTED |
| 39 `=:`, 3A `:=:` | `0800F451` | store and exchange: ILLEGAL OPERAND FOR STORE OPERATOR (`0800F502`), ILLEGAL SYNTAX (`0800F621`), ILLEGAL DATA TYPE (`0800F81D`, `0800F86D`); an operator word as target: `0800F52A` + `0800FE10` | `parse_expr` store branch, `check_store` | FITTED; the operator-word target is READ (STO05, 2026-10-15) |
| `0800FE10` | helper: the operand read above the operator's priority (`0800E416` with a higher minimum) | same | READ |
| 35 `.` | `0800F8C4` to `0800B32E` | IDENTIFIER USED IN DOT NOTATION IS NOT A RECORD (`0800B36B`); ... NOT A RECORD COMPONENT (`0800B341`, `0800B442`) | `parse_postfix` (first text only) | FITTED; component message MISSING |
| (qualifier) | `0801097A` | QUALIFIER REQUIRED FOR THIS RECORD COMPONENT (`08010A86`) | `parse.c` (about line 2125) | FITTED |
| 40 FORCE | `0800F96A` | warning ILLEGAL DATA-ELEMENT TO BE CONVERTED (`0800F989`) | `check_force` | FITTED |
| 41 CONVERT | `0800F9C8` | the same warning (`0800FA3F`) | `lower.c` (about line 3225) | FITTED |
| 44-46 INSERT, REMOVE, APPEND | `0800FAD3` | ILLEGAL DATA TYPE (`0800FB6E`) | `parse_expr`, `p->ranges` | FITTED |

`:` is kind 33 and a binary operator of priority 7 (`0800F18A`): `parse_expr` takes it that way
since 2026-10-15 (LEX40) - READ for that one case.

### 4. Versions, type rules, calls, constants

| Real routine | Does | src/fe today | Status |
|---|---|---|---|
| `0800A1BA` (from E416 twice, `0801076E`) | operator version selection: walks the versions (+28H), for each the parameters (+1CH), scores the match (`B.24`: 0 none, 2 fit), keeps the best with tie-breaks on conversion counts (`0800A6EF`-`0800A711`). No fit: ILLEGAL DATA TYPE "<operator>" if the entry's +9 bit 0 is set (`0800A731`), otherwise ILLEGAL DATA TYPE with NO name (`0800A74A`) | `check_binary`, `check_unary`, `check_std`, `check_user_call` (class rules) | MISSING |
| `0800AA14`, `0800ACB0` | operand against parameter: ILLEGAL DATA TYPE (`0800AAE0`, `0800AB59`, `0800ABF3`) | `value_fits` | MISSING |
| `0800AE7A` (21 callers) | type walk, recursive | `class_of`, `same_type` | FITTED |
| `0800B100` | compatibility: ILLEGAL DATA TYPE (`0800B1E9`), warning path `080050C9` | `value_fits` | FITTED |
| `0800B455` (12 callers) | ILLEGAL DATA TYPE (`0800B46B`) | not identified | not read |
| `0800FEC8` | index check: ILLEGAL DATA TYPE (`0800FEE8`) | not checked | not checked |
| `0800FC5B` | MONITOR_CALL: INVALID MONITOR CALL NAME (`0800FCF2`), THE MON-CALL-NAMES FILE WAS NOT FOUND (`0800FD0C`), INVALID PARAMETER LIST (`0800FDE6`) | `monitor_call_name` | FITTED |
| `0800CFB4` | set constant: SET MEMBER OVERLAP (`0800D115`) | `check_set_constant`, `check_members` | FITTED |
| `0800B69B` (38 callers), `0800B79A` (49), `0800C16C`, `0800B6D1` | integer constant node, typed node (real = entry `080114AC`), string node | lexer + `parse_operand` | FITTED |
| compile-time folding | where the real compiler folds: not read | `eval` (`parse.c` about line 975), `fold_constants` (`lower.c` about line 1020) | FITTED |

### 5. Which expression statements escape EXPRESSION DOES NOT STORE A VALUE

Read in `0800D33C` (tests at `0800D440`-`0800D4CC`): no warning when the top of the tree is `++`
or `--` (kinds 54, 55), a class-B node, or an operation code 01, 02, 1B, 1C, 2B, 2C, 27, 1D-1F,
33 or 30. Those are `=:`, `:=:`, RETURN, both ERRETURNs, OUTPUT, INPUT, OPEN, CALL and the other
op-27 routines, INSERT, APPEND, REMOVE, DISPOSE and BIT. A candidate, not traced to a probe:
LEX54's ILLEGAL DATA TYPE without a name is the no-name branch `0800A74A` of version selection.

### 6. The operator table, from the symbol entries of the .dom

Priority is +24H bits 1A-1D, operation code bits 14-19; "xn" is the number of versions on the
+28H chain. The scan that found these entries can miss some (it missed SUCC, BIT_SIZE, `++` and
`--` until they were looked for by name), so the table may be incomplete.

| Name | Kind | Class | Prio | Op |
|---|---|---|---|---|
| `=:` | 39 | B | 1 | 01 |
| `:=:` | 3A | B | 1 | 02 |
| RETURN | 04 | B | 1 | 1B |
| ERRETURN (two entries) | 04 | B | 1 | 1C, 2C |
| OR x5 | 04 | B | 2 | 0D |
| XOR x5 | 04 | B | 2 | 0B |
| AND x5 | 04 | B | 3 | 0C |
| NOT x5 | 04 | B | 4 | 0E |
| IN x3, NIN x3, NIP | 04 | B | 5 | 17, 18, 18 |
| INSERT, APPEND, REMOVE | 44, 46, 45 | B | 5 | 1D, 1E, 1F |
| `>` x9 | 04 | B | 6 | 0F |
| `<` x9 | 04 | B | 6 | 10 |
| `=` x10 (first entry kind 3B) | 3B, 04 | B | 6 | 11 |
| `>=` x9 | 04 | B | 6 | 12 |
| `<=` x9 | 04 | B | 6 | 13 |
| `><` x10 | 04 | B | 6 | 14 |
| `,` | 34 | B | 6 | 2E |
| `:` | 33 | B | 7 | 2F |
| `+` x5 | 04 | B | 8 | 03 |
| `-` x5 | 04 | B | 8 | 04 |
| SHIFT x3 | 04 | B | 8 | 0A |
| `*` x5 | 04 | B | 9 | 05 |
| `/` x5 | 04 | B | 9 | 06 |
| prefix `-` | 04 | B | 10 | 07 |
| `++`, `--` | 54, 55 | B | 10 | 03, 04 |
| `**` x4 | 04 | B | 11 | 34 |
| MOD x3 | 04 | B | 11 | 08 |
| ABS x6 | 04 | B | 11 | 09 |
| FORCE, CONVERT | 40, 41 | B | 11 | 00 |
| MININDEX, MAXINDEX, DIMCONST | 42, 43, 04 | B | 11 | 20, 21, 22 |
| NEW | 4A | B | 11 | 23 |
| SIZE, BIT_SIZE, BIT_POSITION | 47, 48, 49 | B | 11 | 25 |
| OUTPUT x5, INPUT x4, OPEN, CLOSE, BLOCKSIZE, FILESIZE x2, MARKSTACK x2, MONITOR_CALL | 04 | B | 11 | 27 |
| BIT | 04 | B | 11 | 30 and 15 |
| NBIT x2 | 04 | B | 11 | 16 |
| SUCC, PRED, DISPOSE | 04 | B | 11 | 31, 32, 33 |
| `(` | 30 | 0 | 13 | 00 |
| `.` | 35 | B | 13 | 1A |
| ADDR, IND | 3E, 3F | B | 14 | 19, 29 |
| CALL, ARRAY, ASSERTFA | 04 | B | 14 | 27, 2D, 28 |
| `:=` | 38 | 0 | 0 | 00 |

Types (all kind 03), by class: 2 VOID, 4 INTEGER, INTEGER1, INTEGER2, INTEGER4, BYTE; 5 REAL,
REAL8; 6 BOOLEAN; 7 ENUMERATION; 9 BITS, BYTES; A record; D LABEL; B PROGRAM. Constants: TRUE and
FALSE (class 6), NIL (class 8). ERRCODE is kind 04, class 4.

Where `src/fe` differs from this table:
- INISTACK is keyword kind 11 in the real compiler, not a priority-14 routine as in `predeclare`.
- `,`, `++` and `--`, RETURN and ERRETURN, CALL, ARRAY, ASSERTFA, NIN, NIP, NBIT and DIMCONST are
  not in `predeclare` (`parse.c`, about line 934).

### 7. Count and gaps

Over the rows above: READ 2, FITTED 27, MISSING 11, not read or not checked 4. The MISSING ones
that matter most: version selection `0800A1BA` with the match `0800AA14`, the catcher
`0800E41E`, the end-of-expression check `0800FBE2`, `,` as an operator, and the messages ARRAY
INDEX OUT OF RANGE, INCONSISTENT DIMENSIONS, MULTIDIMENSIONAL ARRAY NOT ALLOWED HERE and DOT
NOTATION ... NOT A RECORD COMPONENT.

Not covered: the inside of `0800E63B`, `0800F451` (all but the operator-word target), `08010075`
and `0800A1BA` past the structure above; what `08008F9C` and `08008E2C` mean (the second looks
like the `$` expression); symbol kinds 36 and 37; `0800B455` and `080213A4` (21 callers); where
the real compiler folds constants.
