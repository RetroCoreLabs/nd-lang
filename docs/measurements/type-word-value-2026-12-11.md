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

## 3. Settled later the same day (traces of the compiles of FIC11, FIC12, FB22, FB23)

- FB22, FB23: after the first message `080091A9` takes the word's type word from its entry (+14H) and
  `0800B455` reads the class through it (`0800B45F`, `getbf 4(R1)`). In both traces R1 is 0: the entry of the
  end of the statement (`0801486A`) and the entry of an unknown name (`08011608`) have type word 0. The read
  of address 4 in segment 0 traps under nd500x (`No data capability! domain=1 segment=0 vaddr=0x00000004`);
  the next instruction in the trace is the compiler's own trap handler `08021A4B`, and the compile ends with
  no more message and no summary line. SINTRAN III on nd100x with its ND-5000 traps such reads too (BUGS.md
  H18); these two probes were not run there. Written in `docs/real-compiler-faults.md` 4.18.
- FIC11: the operator loop takes `,` (kind 34) as a binary operator when the flag at b.18H is 0 (`0800F158`,
  `0800F15D`, then `0800F185` to `0800F1B3`); its right operand `T` is an unknown name: ILLEGAL SYNTAX "T".
- FIC12: the inner statement list (dispatch `080048CE` through the table `080094E4`) sends `)` (kind 31) to
  `080049F2`: put back, the list ends with no message. The IF then wants ENDIF (EXPECTS "ENDIF" ILLEGAL SYNTAX
  ")"), the body list reads the `)` (ILLEGAL SYNTAX ")", skip to the end of the statement) and the ENDIF of
  line 14 stands alone (ILLEGAL SYNTAX "ENDIF").
- Still not followed: a string or `(` after `INTEGER ARRAY`, a constant or ADDR after `INTEGER POINTER`, other
  type words before ARRAY (a set, a record, BYTES, a RANGE type), `,` after an array value before anything but an
  unknown name.

## 3b. PLANC-100 F and FIB23 (`INTEGER POINTER t`), read and measured the same day

Read in `nd100/PLANC-100-F00.PROG` (bank 1 starts at word 100H of the file; the words were byte-swapped and
disassembled with `nd100-dis`; addresses below are the program's word addresses) and measured with three
instruction breakpoints under nd100x (`nd100x -d`, the debugger attached, `tools/oracle/planc100-oracle.sh` on
FIB23; each breakpoint had a condition on its two code words so SINTRAN's own code at the same address did not
stop it):

- The only use of the text INCOMPATIBLE DATA TYPES (`20AC` in bank 2) is in the pool of the routine `3D68`:
  F's pointer value reader. It calls `54E8` with kind 4 (a data-element wanted, `3D6C`-`3D6F`): that gives
  ILLEGAL SYNTAX "T" and puts the word back. Then (`3D70`-`3D76`) it takes the word's entry from its frame
  (B-170B), the class from word 1 of the entry (`SHR 12B`) and the type word from word 9, and calls `4C24`.
- `4C24` is the class check: X = the type word, class = word 1 of it, compared with the class wanted; not
  equal: ILLEGAL DATA TYPE (`4C2F`-`4C35`, text `1C76`), named by the type entry X.
- Measured at the stop on `3D70`: the entry is `2EE1`, words `0000 1000 0901 0001 5400` (name `T`, class 1),
  and its word 9 (`2EEA`) is 0. At the stop on `4C2F`: X = 0, A = 0 (word 1 of address 0, which is 0), T = 1.
  So F reads the class through the zero type word just as PLANC-500 G does, but on the ND-100 the read of
  address 1 does not trap; the class 0 is not 1 and the message is named by the entry at address 0, which
  has no name: `ILLEGAL DATA TYPE` with nothing behind it. The stop on `3D7D` (behind the type comparison
  that gives INCOMPATIBLE DATA TYPES) was not reached: the error goes up from `4C24`.
- The compile printed the two messages of the real `.diag` and its summary line.

## 4. Ours

`type_value_operand` in `src/fe/parse.c` (called from `parse_operand_keyword` and for a type name in
`parse_name_operand`), the `:` after an array value in `binary_step`, and the warning in the expression
statement. Only the measured cases above are taken; the others keep the old path. Added after section 3:
`array_value_comma` (FIC11), `)` in `stmt_list_closers` (FIC12), and the stop of FB22, FB23 on the ND-500
(`stop_as_the_real_compiler`; one message of ours, then the compile is left as `leave_compile` leaves it).
FIB23 on the ND-100 (section 3b): ILLEGAL SYNTAX "T", then ILLEGAL DATA TYPE with no name, the statement ends;
in the compiler, the linter and the language server alike (it is a message, not a stop).
