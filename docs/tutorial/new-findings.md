# What the tutorial turned up - for the compiler's owners

Written 2026-10-12, while the programs of `docs/tutorial` were run through the real
PLANC-500 G compiler, ND Linker B01 and `PLANC-LIB` under nd500x
(`tests/tutorial/run.sh`). Listed here is what was **not** in `docs/measurements/`,
`docs/host/measurements.md` or `BUGS.md` at that time. Each finding names the program that
shows it; the program, its `.diag` and its `.out` lie under `tests/tutorial/`.

Nothing here was looked up in a manual of the machine or traced in the emulator. These are
observations of what the tool chain did, and each says so where a cause is only a guess.
"Emulator only" marks a fact that may belong to nd500x and not to a real ND-500.

## A. Faults: the compiler stops, or makes a program that cannot work

### 5. `ABS` of a set after a text value stops the compiler

`ABS set =: n` makes PLANC-500 G stop without a summary line (nd500x prints
`[MMU] TRAP: No data capability! domain=1 segment=17`) when a text literal has been used as
a **value** earlier in the module - the third parameter of an `OUTPUT`, in this routine or in
one before it. A text used as a *format* (`'I2'`) does no harm, and neither does a text
after the `ABS`. These two programs differ in the order of two lines; the first compiles and
prints `abc 7`, the second stops:

- `ch13/T1309` (works), `ch13/T1308` (stops; its `.diag` is empty).

Shapes tried while narrowing it down (not kept as files): the text in another routine
declared before the main program - stops; an INTEGER store or an `OUTPUT(1,'I2',5)` before
the `ABS` - works; `ABS` as first statement, texts after it - works.

This is very likely the open item of `docs/measurements/declarations-2026-10-11.md`
("the first version of probe 14 made the compiler stop": it had `OUTPUT(1,'I8',ABS odds)`
after other statements). Whether the fault is the compiler's or the emulator's is not known.
`tests/oracle/be/BE21` and `BE22` use `ABS set =: i` and work; they print numbers only.

### 6. An array named `input` breaks the compiler

`INTEGER ARRAY : input := (42, 7, 19)` gives the warning for a taken name and then
`MISPLACED STATEMENT ""`:

<!-- file: ch12/T1211.PLNC -->
```text
MODULE badname2
INTEGER ARRAY : stack(0:300)
INTEGER ARRAY : input := (42, 7, 19)
PROGRAM : main
  INISTACK stack
  OUTPUT(1,'I4',input(0))
ENDROUTINE
ENDMODULE
```

<!-- file: ch12/T1211.diag -->
```text
      3  *** WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED "INPUT"
      3  *** ERROR   - MISPLACED STATEMENT ""
      9 LINES COMPILED.       2 DIAGNOSTICS.
```

In a longer program the same declaration, followed by `FOR i IN input DO`, ends the
compilation with a trap message of the compiler itself and no summary line:

<!-- file: ch12/T1212.diag -->
```text
     10  *** WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED "INPUT"
     10  *** ERROR   - MISPLACED STATEMENT ""
     16/MAIN  *** ERROR   - ND 500 TRAP NO. 00000007633B  AT ADDR. 01000327565B
     16/MAIN  *** ERROR   - ND 500 TRAP NO. 00000007633B  AT ADDR. 01000327565B
```

(`ch12/T1212.PLNC` is the program; `ch12/T1209` is the same text with the array called
`numbers`, and it runs.) `docs/measurements/preprocessor-keywords-2026-10-11.md` has the
declaration of `OUTPUT` as an `INTEGER2` (a warning only); the array form with a start value
is new, and so is the trap.

### 7. `x IN (set OR set)` compiles clean and cannot be linked

<!-- file: ch13/T1311.PLNC -->
```text
MODULE noname
TYPE day = ENUMERATION (mon, tue, wed, thu, fri, sat, sun)
TYPE days = day SET
INTEGER ARRAY : stack(0:300)
days : early := (mon, tue, wed), middle := (wed, thu)
day : d
PROGRAM : main
  INISTACK stack
  FOR d IN mon:sun DO
    OUTPUT(1,'A','day') ; OUTPUT(1,'I2',d CONVERT INTEGER)
    IF d IN early AND d IN middle THEN
      OUTPUT(1,'A',' in both$')
    ELSIF d IN (early OR middle) THEN
      OUTPUT(1,'A',' in one$')
    ELSE
      OUTPUT(1,'A',' in neither$')
    ENDIF
  ENDFOR
ENDROUTINE
ENDMODULE
```

<!-- file: ch13/T1311.diag -->
```text
     21 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch13/T1311.link -->
```text
1 undefined entries on current domain.
Undefined entries: 1
.................../pppp......223B P01
```

The object file has a reference to a symbol with an **empty name**. `ch13/T1310` is the same
program with the union stored in a set data-element first; it links and runs. So a set
expression as the right operand of `IN` is not just "not measured"
(`docs/measurements/backend-2026-10-11.md`, 1.14, refused list): the real compiler makes a
broken object for it. The NRF of T1311 was not taken apart.

### 8. `NEW ... IN array` in a full array gives `NIL`; a `ROUTINEERROR` handler does not run

`ch12/T1207`: a heap of 50 INTEGERs (200 bytes), an `ON ROUTINEERROR` handler in force, and
a loop of `NEW node IN heap` (a record of 8 bytes). Seven records are made, at bytes 80, 96,
... 176 of the array. The eighth `NEW` returns `NIL`. The handler prints nothing.

The manual promises `ROUTINEERROR` (RM 6.8). `docs/host/measurements.md` section 5 reads
`#NEW` as "no room: `RETK` with W1 = 0". The run shows the `NIL`; it does not show an error
exit being taken. SETTLED (probe `be/ND01`, 2026-10-13): K is set and the compiler does not
call the handler after the call - behind `CALL #NEW`, `#DEMAND` and `#DISPOSE` it writes
`IF K RET`, which does nothing in the main program (`docs/be-nd500/byte-differences.md` 36).
Both of our back ends write the same since 2026-10-14. An earlier form of the program stored through the `NIL`
pointer (`made =: q.num`) 1000 times with no trap (emulator only).

### 9. A stack array that is too small: no message, a wrong answer

`ch10/T1014`: `stack(0:60)` and a routine that calls itself 40 deep. The program prints the
result of a 5-deep call, then `/100000/0` for the 40-deep one, and stops before its last lines.
No message. The frames are built past the end of the stack (the ND-500 does that when stack
overflow is not switched on, `docs/BUGS.md` P7). What they overwrote was not looked at. `STACKERROR` is "not
implemented" (RM 6.8).

### 10. A wrong type in an `IMPORT` is not caught, also inside one file

`ch14/T1406`: one file, two modules that are not nested. `INTEGER : amount` is imported as
`INTEGER1`, and `ROUTINE VOID,VOID (INTEGER, INTEGER) : addto` as a routine with one
parameter. No message from the compiler or the linker; the program prints 0 and 8 where
1000 and a sum were meant. The manual says the pair is compared only when both modules are
nested in another module (RM 8.3); this run fits that.

## B. Messages and rules

### 1. An undeclared name as the target of a store

`30 =: pears` with no declaration of `pears` is
`ILLEGAL OPERAND FOR STORE OPERATOR "PEARS"` (`ch02/T0208`). A number as the target
(`b =: 7`) is the same message with `""`; `a := 5` in a statement is
`ILLEGAL SYNTAX ":="` after the warning `EXPRESSION DOES NOT STORE A VALUE`
(`ch03/T0312`). A constant as the target is the same message with the constant's name
(`ch07/T0707`), and so is a predeclared name that was declared again:
`1 =: size` after `INTEGER : size` (`ch15/T1508`).

### 2. A module name is a name like any other

`MODULE bits` is the error `IDENTIFIER ALREADY SPECIFIED/DECLARED "BITS"`, and the compiler
ends with `MISPLACED STATEMENT "ENDMODULE"` and **no summary line** (`ch05/T0508`). The same
happened with `MODULE convert` and `MODULE overflow` while the tutorial was written.

### 3. A main program without `INISTACK`

`INISTACK INVOCATION MISSING` is given **twice**, on the line of the statement and on the
line of the `ENDROUTINE`, then `MISPLACED STATEMENT "ENDMODULE"`, and there is no summary line
(`ch01/T0104`). (This first said "on the line of `PROGRAM` and on the line of the first
statement"; the `.diag` has lines 3 and 4. The rule, with nine more probes:
`docs/measurements/frontend-2026-10-12.md` section 3.)

### 4. `AND` and `OR` skip their right operand

`IF a = 1 OR (5 =: c) > 3 THEN` with `a` = 1 leaves `c` unchanged, and
`IF a = 2 AND (5 =: d) > 3 THEN` leaves `d` unchanged (`ch05/T0510`). The manual allows it
(RM 5.3, rule E-042 of `docs/spec/expressions-statements.md`); this is the measurement that
the real compiler does it, for a condition of an `IF`. As a value (`a = 1 OR ... =: flag`)
it was not tried.

### 11. An in-value call binds before `+`, also for a routine without an out-value

`2 + 3 twice show` (`show` takes an in-value and gives nothing back) is
`ILLEGAL DATA TYPE "+"`: it is read as `2 + ((3 twice) show)` (`ch10/T1013`).
`2 + 3 twice =: n` gives 8 and `10 plus 4 show` (one parameter without parentheses, then a
second call) prints 14 (`ch10/T1002`).

### 12. Smaller things

| Fact | Program |
|---|---|
| `LINES COMPILED` is the number of lines in the file plus one, for every program. (MAC03's "17 for a file of 16 lines" fits this as well as it fits the macro.) | every `.diag` |
| A label on an empty statement, `next : ;`, is taken, also as the last statement of a `FOR` body | `ch11/T1108` |
| A record start value that leaves a component out, `pair : pa := (1)`, is `ILLEGAL SYNTAX ")"`, twice | `ch09/T0908` |
| `(1, 3) =: picked` (a member list without the set type) is `ILLEGAL SYNTAX ","` | `ch13/T1304` |
| A parameter of a macro call that is itself a macro call, `show(square(a))`, fails as in MAC14; in double quotes it works | `ch15/T1511`, `ch15/T1504` |
| Inside a string in a macro body, `"name"` is **not** replaced; the same parameter outside the string is | `ch15/T1510` |
| `$IF` inside a macro body with a CONSTANT decides per compilation; with the constant FALSE the call leaves nothing | `ch15/T1512` |
| `$DATE` works in version G (it is not in the compiler's HELP list) and gives the year with four digits: `OCTOBER 12, 2026`. The manual prints `month dd, 19yy` | `ch15/T1509` |

## C. Things that were listed as "not measured", and what the real compiler does

| Was open in | Fact | Program |
|---|---|---|
| backend 1.20 ("a single value into a whole array that is not BYTES") | `7 =: a` with `INTEGER ARRAY : a(1:4)` puts 7 into every element | `ch08/T0806` |
| backend 1.15 ("a part of an array anywhere but as a parameter or as the text of OUTPUT") | `'abracadabra' =: magic(5:15)` stores into the part, and `magic(9:13) =: word` reads from one | `ch08/T0805` |
| backend 5 ("comparing BYTES") | `p < q`, `p = q`, `p >< q` and `p = 'apple'` on `BYTES (1:5)` give T, F, T, T for `apple` and `apply` | `ch08/T0809` |
| backend 1.14 ("FOR over a set") | `FOR d IN free DO` runs `d` through the members, in rising order | `ch13/T1306` |
| backend 5 ("FOR ... IN REVERSE over a list") | `REVERSE 1:3, 7, 10:12` gives 3 2 1 7 12 11 10, as RM 6.5 says | `ch06/T0603` |
| backend 1.22 ("a start value for an array of records") | `pair ARRAY : pt(1:2) := ((1, 2), (3, 4))` is taken and gives the four values | `ch09/T0909` |
| backend 5 ("the inline assembler") | `$* W1 := n; W1 + 1; W1 =: m` is taken and `m` is `n + 1` | `ch16/T1605` |
| host measurements 5 ("the input routines") | `INPUT(1,'I8',n)` reads `21` and returns 2. `INPUT(1,'A8',who)` with the line `Kari` returns 4 and **fills the other four bytes with blanks** | `ch04/T0407`, `ch08/T0811` |
| spec D-28 (`++` on a pointer) | `++ ip` on an `INTEGER POINTER` into an array moves to the next element; `FOR ip IN ia` gives the address of each element | `ch12/T1206` |

## D. Sizes and layout seen with `SIZE`

| Fact | Program |
|---|---|
| An enumeration data-element is 4 bytes | `ch07/T0708` |
| A record of `INTEGER1, INTEGER, INTEGER1, BOOLEAN, BOOLEAN, INTEGER RANGE (0:7)` is 21 bytes; the same with `RECORD PACKED` is 7, and all six values read back right | `ch09/T0903` |
| `BOOLEAN ARRAY (1:16)` is 64 bytes; `BOOLEAN ARRAY PACKED (1:16)` is **3**, not 2 | `ch09/T0903` |
| A variant record: base 8 bytes, variant with one more INTEGER 12 | `ch09/T0906` |
| Sets: 7 names 4 bytes, `(0:20)` 4 bytes, `(0:99)` 16 bytes; `ABS` 7, 32, 128 (as backend 1.14) | `ch13/T1307` |
| `a(4)` for `a(1:3)` is the first element of the array declared next; a store there changes it, with no message at compile time or at run time | `ch08/T0808` |

## E. OUTPUT and the terminal (beside `docs/host/measurements.md` section 2)

| Fact | Program |
|---|---|
| The out-value of `OUTPUT` for a star field: `I4` of 12345 prints ` ***` and returns -4 | `ch04/T0405` |
| `I1` of 1234 prints `1234` (the digits, width ignored) | `ch04/T0401` |
| An INTEGER with the format `'A'` or `'L'` prints in decimal with no field (the routine is chosen by the type of the value) | `ch04/T0409` |
| `'I4$'` prints as `'I4'` | `ch04/T0406` |
| `AL17` of an 18-character text: the first 17 characters, then a blank and 16 asterisks | seen while writing `ch13/T1302`; `ch04/T0403` has the `AL3` case |
| Device 2 prints on the terminal like device 1; device 0 prints nothing under SINTRAN III (it printed on the older nd500x without SINTRAN) | `ch04/T0411` |
| A failed `ASSERT` without a handler: the log holds `ASSERT VIOLATION AT 01000000103` (until 2026-11-30 nd500x added its own `[ENTF]` debug line behind it; nd500x 85c2af6 prints it only with the trace on) | `ch11/T1106` |

## F. Not followed up

- Finding 5, 6 and 7 need the compiler's listing or its disassembly to find the cause.
- An untracked folder `SCRATCH` with an empty file `SCRATCH64.DATA` appeared in the root of
  the repository during the runs. Which run made it was not found.
