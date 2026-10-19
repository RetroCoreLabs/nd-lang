# 16. Real numbers, monitor calls, inline assembly

## What you will learn

- what PLANC offers for numbers with a fraction;
- how a program asks the operating system for a service: `MONITOR_CALL`;
- how to write machine instructions in the middle of a PLANC routine;
- for each of the three: what could be checked here, and what could not.

This chapter is different from the others. Its three subjects sit at the edge of what the
test lane behind this tutorial can show. Each section says plainly where the edge is.

## Real numbers

### What the language offers

| Type | Meaning | Manual |
|---|---|---|
| `REAL` | a number with a fraction, in the machine's normal size | RM 3.3 |
| `REAL8` | the same in 64 bits, about 15 digits | RM 3.3 |
| `REAL PRECISION (n)` | a real with at least `n` digits | RM 3.11.2 |

A real number is written with a point and digits on both sides of it, and may have an
exponent: `2.5`, `3.14159`, `1.0E-3` (RM 2.7.2). The operators `+ - * /` and the comparisons
work on reals. `OUTPUT` has the formats `Fw.d` (fixed point: `w` places, `d` of them after
the point), `Ew.d` and `Dw.d` (with an exponent) (RM 9.3.3 to 9.3.5).

**Reals and whole numbers do not mix.** There is no silent change from one to the other. A
whole number must be turned into a real with `CONVERT REAL` (RM 5.2, 5.5).

### What could be checked: the compiler's messages

This program is accepted by the real compiler without a message:

<!-- file: ch16/T1601.PLNC -->
```text
MODULE reals
INTEGER ARRAY : stack(0:300)
REAL : radius := 2.5, area, half
REAL8 : exact
INTEGER : n := 7
CONSTANT pi = 3.14159
PROGRAM : main
  INISTACK stack
  pi * radius * radius =: area
  OUTPUT(1,'F10.3',area)
  n CONVERT REAL / 2.0 =: half
  OUTPUT(1,'F10.3',half)
  1.0E-3 =: exact
  OUTPUT(1,'E14.6',exact)
  IF area > 19.0 THEN OUTPUT(1,'A','  big') ENDIF
  OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch16/T1601.diag -->
```text
     19 LINES COMPILED.       0 DIAGNOSTICS.
```

And this one shows four things the compiler refuses:

<!-- file: ch16/T1602.PLNC -->
```text
MODULE realmix
INTEGER ARRAY : stack(0:300)
REAL : r
INTEGER : n := 7
PROGRAM : main
  INISTACK stack
  n =: r
  r + n =: r
  .5 =: r
  1.5E+2 =: r
ENDROUTINE
ENDMODULE
```

<!-- file: ch16/T1602.diag -->
```text
      7/MAIN  *** ERROR   - ILLEGAL DATA TYPE "R"
      8/MAIN  *** ERROR   - ILLEGAL DATA TYPE "+"
      9/MAIN  *** ERROR   - ILLEGAL SYNTAX "."
     10/MAIN  *** ERROR   - ILLEGAL CHARACTER
     13 LINES COMPILED.       4 DIAGNOSTICS.
```

- Line 7: a whole number stored into a REAL.
- Line 8: a REAL plus a whole number.
- Line 9: `.5` - a real literal needs a digit before the point.
- Line 10: `1.5E+2` - a plus sign in the exponent is not allowed. A minus sign is.

(`docs/measurements/lexer-2026-10-11.md`, "Numbers"; `docs/measurements/types-2026-10-12.md`,
sections 4 and 5.)

### What could not be checked: every value

**No output of a REAL program is shown in this tutorial as correct, because none can be
trusted on this lane.** When the real compiler runs under the emulator used here, it turns
real literals into the wrong bits: `1.5` and `2.5` come out as the same four bytes
(`BUGS.md` B3). It is not known whether the compiler or the emulator's floating point is at
fault.

Chapter 17 goes on from here: it makes reals from whole numbers, which avoids the fault, and
measures what arithmetic, `CONVERT` and the formats print.

So that you can see what "cannot be trusted" means, this is what the first program above
printed. **It is wrong**, and it is here only as evidence:

<!-- file: ch16/T1601.out -->
```text
     0.000     7.000  0.000000E+00
```

The area of a circle of radius 2.5 is not 0, 7 halved is not 7, and one thousandth is not 0.

What stands in the first part of this section is therefore taken from the manual and from
what the compiler accepts, not from a run. What arithmetic, `CONVERT` and the `F`, `E` and
`D` formats print when no literal is used is measured in chapter 17. (The `7.000` above fits
chapter 17's `T1706`: `2.0` became 0, and a real divided by a real zero stored its own
value. That is a match of two results, not a proof of the cause.)

## Monitor calls

### The idea

The operating system of the Norsk Data machines is SINTRAN. A program asks SINTRAN for a
service - send a character, read the clock, open a file, end the program - with a **monitor
call**. Each call has a number, written in octal by tradition, and most have a name.

PLANC has a routine for it (RM 7.9):

```text
MONITOR_CALL(number, parameters ...)
MONITOR_CALL('Name', parameters ...)
```

The first thing in the parentheses is the number of the call, or its name as a text. The
rest are the parameters of that call, as its description in the SINTRAN manuals lists them.

### What the default set-up says

The compiler and the linker need two files of the SINTRAN Monitor Call Package for this: a
file with the names, and a library with the routine that makes the call. The plain set-up
used for the rest of this tutorial has neither:

<!-- file: ch16/T1604.PLNC -->
```text
MODULE nopackage
INTEGER ARRAY : stack(0:300)
INTEGER : terminal := 1
PROGRAM : main
  INISTACK stack
  MONITOR_CALL('OutByte', terminal, #A)
ENDROUTINE
ENDMODULE
```

<!-- file: ch16/T1604.diag -->
```text
      6/MAIN  *** ERROR   - THE MON-CALL-NAMES FILE WAS NOT FOUND
      9 LINES COMPILED.       1 DIAGNOSTICS.
```

With the number in place of the name the program compiles, and then fails in the linker,
which cannot find the routine `#MON_P` (`docs/measurements/backend-2026-10-11.md`, 1.19).

### A run with the package

The next program was run with a second set-up that has the two files. It is marked
`needs=moncalls` in the list of programs.

<!-- file: ch16/T1603.PLNC -->
```text
MODULE moncall
INTEGER ARRAY : stack(0:300)
INTEGER : terminal := 1, ch
BYTES : msg := 'sent with OutMessage'
PROGRAM : main
  INISTACK stack
  FOR ch IN #A:#E DO
    MONITOR_CALL(2B, terminal, ch)            % monitor call 2: send one character
  ENDFOR
  MONITOR_CALL('OutByte', terminal, #!)       % the same call, by its name
  MONITOR_CALL(2B, terminal, 15B)
  MONITOR_CALL(2B, terminal, 12B)             % carriage return, line feed
  MONITOR_CALL('OutMessage', msg)
  MONITOR_CALL(0B)                            % monitor call 0: leave the program
  OUTPUT(1,'A','this line is never printed$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch16/T1603.diag -->
```text
     18 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch16/T1603.out -->
```text
ABCDE!
sent with OutMessage
```

- Call 2 sends one character to a device. Its name is `OutByte`.
- Capital and small letters in the name do not matter, and a name may be cut short as long
  as only one name starts that way
  (`docs/measurements/backend-2026-10-11.md`, 1.19).
- `OutMessage` sends a text.
- Call 0 ends the program. The `OUTPUT` after it was never reached.

### What could not be checked

The emulator answers the monitor calls itself; there is no real SINTRAN behind it. It
answers only some of them. Chapter 18 measures more of them, names and parameters, and shows
a failing call reaching an `ON ROUTINEERROR` handler. Files, reading from terminals, timing
and other programs **could not be run here**, and nothing is claimed about them.

For real work you need the SINTRAN III Monitor Calls manual for the list of calls and their
parameters, and a real SINTRAN to try them on.

## Inline assembly

### The idea

A line that starts with `$*` holds instructions for the machine itself, in the assembly
language of the machine the compiler makes code for (RM 10.19). Several instructions on one
line have `;` between them. The names of the program's data-elements can be used as
operands; the compiler fills in how they are reached.

<!-- file: ch16/T1605.PLNC -->
```text
MODULE assembly
INTEGER ARRAY : stack(0:300)
INTEGER : n, m
PROGRAM : main
  INISTACK stack
  20 =: n
$* W1 := n; W1 + 1; W1 =: m
  OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch16/T1605.diag -->
```text
     11 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch16/T1605.out -->
```text
  21
```

`W1` is a register of the ND-500. The line loads `n` into it, adds 1, and stores it into
`m` - in the same left-to-right order as PLANC itself.

### What to know before you use it

- It ties the program to one machine. The line above means nothing on an ND-100. Put such
  lines inside `$IF $TARGET-MACHINE = 500 $THEN` (chapter 15).
- The compiler keeps values in registers between statements, and it does not know what your
  instructions do to them. This tutorial has not measured which registers may be used
  freely.
- The manual says the inline assembler is "90 - 95 percent" like the real one, that record
  components cannot be reached with the dot, and that a PLANC name can clash with an
  instruction name (RM 10.19).

### What could not be checked

One line was run. Nothing else about inline assembly was measured: not the instructions
that are missing, not labels, not what the ND-100 and MC68000 forms do. Those two machines
have no test lane here at all.

## The end of the tour

That is the whole language: sixteen chapters, from `Hello, world!` to the machine's own
instructions. Chapters 17 (real numbers) and 18 (monitor calls) measure two of the thin
parts of this chapter further. Three things are worth carrying away.

1. **Read from left to right.** A value is worked out and flows on - into a place (`=:`),
   into a routine (the in-value), into the next operator.
2. **Nothing is checked for you.** Not an index, not a range, not a pointer, not an
   overflow, not the stack. PLANC trusts the programmer the way an assembler does.
3. **Trust a run, not a page.** The manuals are good, but they are scanned and partly
   damaged, they describe several compiler versions at once, and in a dozen places the real
   compiler does something else. Every program in this tutorial was run for that reason.
