# Compiler commands in the source, and reserved words - PLANC-500 G, measured 2026-10-11

Probes: `tests/oracle/pre/PREnn.PLNC` (their include files `PREINCn.SYMB` lie beside them),
`tests/oracle/kw/KWnn.PLNC`, `tests/oracle/dcl/DCL29-31.PLNC`.

## `$INCLUDE`, `$IF`, `$TARGET-MACHINE`

| Fact | Probe | Evidence |
|---|---|---|
| The line number in messages and in the listing counts every line read, through includes | PRE02 | include on line 3; its 4 lines are 4-7; the next line of the main file is 8 |
| After the first include every line is printed as `global (line in its own file)`, and a message as `12     (8)/MAIN  *** ERROR` | PRE02, PRE04 | listing and messages |
| An include file must end with `$EOF`. Without it the compiler never returns to the including file | PRE02 (first version) | `ILLEGAL MODULE TERMINATION` after the last include line |
| A malformed token in an include file ends the reading of that file: the listing goes on with the line after `$INCLUDE` | PRE04 | include lines 3 and 4 are never listed; the next line is numbered 6 |
| A missing include file stops the compile | PRE05 | `[SINTRAN ERROR 56B]`, no summary line |
| Lines skipped by `$IF` still count as lines; the listing marks them with a `.` | PRE01 | error on line 14 after a skipped `$ELSE` branch |
| `$IF` groups nest; the test may use CONSTANT names, `AND`, `NOT`, relations | PRE06 | prints 22 and 2 |
| `$CONSTANT name=value` before the module is seen by `$IF` | PRE01 | the `$THEN` branch is compiled |
| `$TARGET-MACHINE` is 500 and may stand in an expression; `$TA-MA` is the same command | PRE03 | prints 500, 500, 1 |
| The commands the compiler itself lists with HELP | - | CALL-HIERARCHY, COMPILE, CONSTANT, CROSS-REFERENCE, DEBUG-MODE, EXIT, INCLUDE, LIBRARY-MODE, LINE-BIAS, LINKAGE-REFERENCE, LIST, MODULE-LIBRARY-MODE, MESSAGE-TO-TERMINAL, CPU-EXTENSION, OPTION, REAL-PRECISION |

## Reserved words are not reserved

The manual lists 71 keywords (RM 3389-3407). Each was declared as a data-element
(`INTEGER2 : <word>`).

| Fact | Probe | Evidence |
|---|---|---|
| `COMMON INLINE REFERENCE SPECIAL STANDARD SYSTEM` are ordinary names | KW01, KW02, KW21, KW27, KW29, KW30, DCL30 | no message at all; the program runs. A parameter named `system` works |
| `UNSIGNED` and `PUBLIC` (words of later compiler versions) are ordinary names too | KW40, KW41 | no message |
| Every other keyword is a predeclared name: declaring it gives only `WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED "<first 10 characters>"` | DCL31, KW03-KW36 | one warning each |
| `PACK`, `USING` and `ENDUSING` are predeclared in version G as well | KW37-KW39 | the same warning |
| `RECORD PACK` is accepted as `RECORD PACKED` | DCL29 | clean; `SIZE` of two INTEGER1 components is 2 |
| After `PROGRAM`, `MODULE` or `TYPE` was declared as a data-element, a later `PROGRAM : main` still compiles | KW14, KW06, KW33 | one diagnostic in all |
| Declaring `NIL`, `TRUE`, `OVERFLOW`, `POINTERERROR`, `RANGEERROR`, `ROUTINEERROR`, `STACKERROR` or `INTEGER1` makes the compiler never finish | KW07, KW09, KW12, KW16, KW25, KW28, KW32, DCL31 | the warning, then no summary line (the emulator hits its step limit). A fault of the compiler |

What a redeclared keyword means in the lines after it is not measured, except that
`PROGRAM`, `MODULE` and `TYPE` keep working at the start of a statement.
