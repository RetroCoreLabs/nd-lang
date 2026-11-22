# 20. Inline assembly

## What you will learn

- what a line that starts with `$*` is, and that each compiler reads it as the assembly
  language of its own machine;
- on the ND-500: the register forms, the typed instructions, the jumps and the numbers that
  were run;
- on the ND-100: the memory instructions, constants and register pairs that were run;
- what the compiler says when the line is wrong;
- what happens when the line is for the other machine.

Chapter 16 showed one `$*` line. This chapter shows what was run, and how far it reaches.
Every program was compiled by the real compiler of its machine and run: the ND-500 programs
by PLANC-500 G, the real linker and the real library on nd500x; the ND-100 programs by
PLANC-100 F, the real BRF linker and the real library `PLANC-1BANK`, on nd100x
(`tools/oracle/run-probes100.sh`). No real Norsk Data machine was used.

## What a `$*` line is

A line that starts with `$*` is not PLANC. The rest of the line is an instruction, or several
parted by `;`, in the assembly language of the machine. The compiler translates it itself
(it has an assembler inside it) and puts the machine code in the middle of the code it writes
for the statements around it. It is a way to write one instruction that the language has no
statement for.

In every program of this chapter the `$*` stands at the start of the line, and the routine it
is in is the main program. The line is allowed only inside a routine; what the compiler says
outside one was not run for this chapter.

Two things to remember about the compiler's own code around the line:

- The compiler does not know what the line did. It forgets what it kept in registers before
  the line, and loads a value again if it needs it behind the line. (This is why `m` comes out
  right in the programs below: the next PLANC statement reads `m` from memory.)
- Everything that is not an instruction or a name of the program is an error with a message.
  Look at the messages at the end of each part.

## On the ND-500

### The first line

<!-- file: ch20/T2001.PLNC -->
```text
MODULE asmfirst
INTEGER ARRAY : stack(0:300)
INTEGER : n, m, k
PROGRAM : main
  INISTACK stack
  20 =: n
  0 =: m
$* W1 := n; W1 + 1; W1 =: m
  OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* w1 := n; w1 - 5; w1 =: m ;
  OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* W1 := n; W1 =: m
$* W1 + 7; W1 =: k
  OUTPUT(1,'I4',m) ; OUTPUT(1,'I4',k) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch20/T2001.diag -->
```text
     17 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch20/T2001.out -->
```text
  21
  15
  20  27
```

- `W1 := n` loads the register W1 (a word register) from the data-element `n`. `W1 + 1` adds
  1. `W1 =: m` stores W1 into `m`. The store sign is the same `=:` as in PLANC.
- `:=` is "put into the register", `=:` is "put from the register".
- Upper and lower case do not matter (`w1`, second line). A `;` at the end of the line is
  allowed.
- The names are those of PLANC: `n` and `m` are the `INTEGER` variables of the module.
- Two `$*` lines in a row are two lines (third and fourth). The second one goes on with W1,
  which the first one left (the registers are not touched between them).

### The operators

<!-- file: ch20/T2002.PLNC -->
```text
MODULE asmops
INTEGER ARRAY : stack(0:300)
INTEGER : n, k, m
PROGRAM : main
  INISTACK stack
  20 =: n
  6 =: k
$* W1 := n; W1 + k; W1 =: m
  OUTPUT(1,'A','+  ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* W1 := n; W1 - k; W1 =: m
  OUTPUT(1,'A','-  ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* W1 := n; W1 * k; W1 =: m
  OUTPUT(1,'A','*  ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* W1 := n; W1 / k; W1 =: m
  OUTPUT(1,'A','/  ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* W1 := n; W1 AND k; W1 =: m
  OUTPUT(1,'A','AND') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* W1 := n; W1 OR k; W1 =: m
  OUTPUT(1,'A','OR ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* W1 := n; W1 XOR k; W1 =: m
  OUTPUT(1,'A','XOR') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* W1 := n; W2 := k; W1 + W2; W1 =: m
  OUTPUT(1,'A','W2 ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch20/T2002.diag -->
```text
     26 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch20/T2002.out -->
```text
+    26
-    14
*   120
/     3
AND   4
OR   22
XOR  18
W2   26
```

`+`, `-`, `*`, `/`, `AND`, `OR` and `XOR` work on a register and a data-element, a number, or
a second register (`W1 + W2`). With 20 and 6 they gave 26, 14, 120, 3, 4, 22 and 18. `/`
is whole-number division. Only `W` registers were run; the manual of the assembler also has
half-word (`H`) and byte (`BY`) registers, not run here.

### The instructions with a type letter

<!-- file: ch20/T2003.PLNC -->
```text
MODULE asmtyped
INTEGER ARRAY : stack(0:300)
INTEGER : n, m, k
PROGRAM : main
  INISTACK stack
  20 =: n
  7 =: m
$* W STZ m
  OUTPUT(1,'A','STZ  ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* W INCR m
$* W INCR m
  OUTPUT(1,'A','INCR ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* W MOVE n,m
  OUTPUT(1,'A','MOVE ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* W ADD2 m,n
  OUTPUT(1,'A','ADD2 ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* W1 := n; W SHA W1,2; W1 =: m
  OUTPUT(1,'A','SHA 2') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* W1 := n; W SHA W1,-2; W1 =: m
  OUTPUT(1,'A','SHA-2') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch20/T2003.diag -->
```text
     23 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch20/T2003.out -->
```text
STZ     0
INCR    2
MOVE   20
ADD2   40
SHA 2  80
SHA-2   5
```

`W` in front of an instruction says it works on a word. It was the only type letter run.

- `W STZ m` stores zero in `m`. `W INCR m` adds one to `m`.
- `W MOVE n,m` copies `n` to `m`. `W ADD2 m,n` adds `n` to `m`.
- `W SHA W1,2` shifts the register left by 2 (20 becomes 80); with `-2` it shifts right (20
  becomes 5).

### Jumps and labels

<!-- file: ch20/T2004.PLNC -->
```text
MODULE asmjump
INTEGER ARRAY : stack(0:300)
INTEGER : n, m, k
PROGRAM : main
LABEL : skip, big, again
  INISTACK stack
  20 =: n
  0 =: m
$* GO skip
  99 =: m
skip : OUTPUT(1,'A','GO       ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* W COMP2 n,m; IF > GO big
  99 =: m
big : OUTPUT(1,'A','IF > GO  ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
  5 =: k
  0 =: m
again : m + k =: m
  k - 1 =: k
$* W TEST k; IF > GO again
  OUTPUT(1,'A','loop     ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch20/T2004.diag -->
```text
     23 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch20/T2004.out -->
```text
GO          0
IF > GO     0
loop       15
```

- A label is declared with `LABEL : name` inside the routine, and stands in front of a
  statement as `name : statement`, as in chapter 6.
- `GO skip` jumps to the label.
- `W COMP2 n,m` compares the two; `IF > GO big` jumps when the first was greater (20 against
  0, so the `99 =: m` was skipped and `m` stayed 0). The measurement document lists more
  conditions (`=`, `><`, `<`, `>=`, `<=`, probes ASM17 and ASM31 to ASM39); this chapter's
  programs use `>` only.
- `W TEST k` tests `k` against zero, so `IF > GO again` jumps while `k` is above zero. The
  loop adds 5, 4, 3, 2 and 1 and gives 15, so a jump backwards works too.
- A jump out of the line to a label that other PLANC statements also reach (an ordinary `GO`
  to the same label) was not run.

### The numbers

<!-- file: ch20/T2005.PLNC -->
```text
MODULE asmnumbers
INTEGER ARRAY : stack(0:300)
INTEGER : n, m
PROGRAM : main
  INISTACK stack
  20 =: n
$* W1 := n; W1 + 10; W1 =: m
  OUTPUT(1,'A','+ 10      ') ; OUTPUT(1,'I11',m) ; OUTPUT(1,'A','$')
$* W1 := n; W1 + 10B; W1 =: m
  OUTPUT(1,'A','+ 10B     ') ; OUTPUT(1,'I11',m) ; OUTPUT(1,'A','$')
$* W1 := n; W1 + -3; W1 =: m
  OUTPUT(1,'A','+ -3      ') ; OUTPUT(1,'I11',m) ; OUTPUT(1,'A','$')
$* W1 := n; W1 + 5+1; W1 =: m
  OUTPUT(1,'A','+ 5+1     ') ; OUTPUT(1,'I11',m) ; OUTPUT(1,'A','$')
$* W1 := n; W1 + 3*4; W1 =: m
  OUTPUT(1,'A','+ 3*4     ') ; OUTPUT(1,'I11',m) ; OUTPUT(1,'A','$')
$* W1 := n; W1 + 99999999999; W1 =: m
  OUTPUT(1,'A','+ 99999999999') ; OUTPUT(1,'I11',m) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch20/T2005.diag -->
```text
     21 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch20/T2005.out -->
```text
+ 10               30
+ 10B              28
+ -3               17
+ 5+1              26
+ 3*4              32
+ 99999999999 1215752211
```

- A number is decimal. With `B` behind it, it is octal (`10B` is 8).
- A sign in front is taken (`-3`).
- Two numbers with `+` or `*` between are worked out by the assembler (`5+1` is 6, `3*4` is
  12). A name with a sign, as in `n+1`, is not allowed (see the messages).
- A number that is too big is cut to 32 bits and there is no message: 99999999999 is
  1215752191 once it is cut, and 20 + 1215752191 = 1215752211.

### The messages

<!-- file: ch20/T2006.PLNC -->
```text
MODULE asmerrors
INTEGER ARRAY : stack(0:300)
INTEGER : n, m
PROGRAM : main
  INISTACK stack
  20 =: n
  0 =: m
$* W1 := nosuch; W1 =: m
$* W1 := n+1; W1 =: m
$* W COMP2 n,m; IF = GO 10B
$* W1 := n; W1 =: m; W1 =: oops
  OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch20/T2006.diag -->
```text
      8/MAIN  *** ERROR   - ILLEGAL REFERENCE(S)
      9/MAIN  *** ERROR   - OPERATION   UPON WRONG DATA TYPE
     10/MAIN  *** ERROR   - ILLEGAL GO DESTINATION
     11/MAIN  *** ERROR   - ILLEGAL REFERENCE(S)
     15 LINES COMPILED.       4 DIAGNOSTICS.
```

Every line has one message, on its own line number:

| line | the line | message |
|---|---|---|
| 8 | `W1 := nosuch` | a name that is not declared: `ILLEGAL REFERENCE(S)` |
| 9 | `W1 := n+1` | `OPERATION   UPON WRONG DATA TYPE` |
| 10 | `IF = GO 10B` | the jump goes to a number, not a label: `ILLEGAL GO DESTINATION` |
| 11 | `W1 =: oops` | `ILLEGAL REFERENCE(S)` |

A word that is no instruction is another message:

<!-- file: ch20/T2007.PLNC -->
```text
MODULE asmunknown
INTEGER ARRAY : stack(0:300)
INTEGER : n, m
PROGRAM : main
  INISTACK stack
  20 =: n
  0 =: m
$* NOSUCH n
$* W1 := n; W1 MOD 7; W1 =: m
  OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch20/T2007.diag -->
```text
      8/MAIN  *** ERROR   - OPERATION   NOT RECOGNIZED
      9/MAIN  *** ERROR   - OPERATION   NOT RECOGNIZED
     13 LINES COMPILED.       2 DIAGNOSTICS.
```

`NOSUCH` and `MOD` are not ND-500 instructions here (there is no `MOD` in the table of
forms of this chapter), and the compiler says `OPERATION   NOT RECOGNIZED` for both. The
three blanks after `OPERATION` are in the real message.

## On the ND-100

PLANC-100 F has the assembler of the ND-100 inside, MAC. Its instructions are the ND-100
instructions: `LDA`, `STA`, `ADD` and the rest. Every program was run on PLANC-100 F. The
sources are the `F` files and are in `tests/tutorial/ND100`; they are not in the list of
programs that the ND-500 gates run.

### The first line

<!-- file: ch20/T2011F.PLNC -->
```text
MODULE asm100first
INTEGER ARRAY : stack(0:300)
INTEGER : n, m, k
PROGRAM : main
  INISTACK stack
  20 =: n
  0 =: m
$* LDA n; AAA 1; STA m
  OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* lda n; aaa 5; sta m ;
  OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* LDA n
$* AAA 7; STA k
  OUTPUT(1,'I4',k) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch20/T2011F.diag -->
```text
     17 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch20/T2011F.out -->
```text
  21
  25
  27
```

- `LDA n` loads the A register from `n`. `AAA 1` adds the number 1 to A. `STA m` stores A.
- The registers are fixed by the instruction (A here), there is no `W1`.
- Case does not matter, and a `;` at the end is allowed.
- A new `$*` line goes on with A: the third line, `AAA 7`, worked on the 20 that the line
  before it loaded.

### The memory instructions

<!-- file: ch20/T2012F.PLNC -->
```text
MODULE asm100ops
INTEGER ARRAY : stack(0:300)
INTEGER : n, k, m
PROGRAM : main
  INISTACK stack
  20 =: n
  6 =: k
$* LDA n; ADD k; STA m
  OUTPUT(1,'A','ADD ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* LDA n; SUB k; STA m
  OUTPUT(1,'A','SUB ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* LDA n; AND k; STA m
  OUTPUT(1,'A','AND ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* LDA n; ORA k; STA m
  OUTPUT(1,'A','ORA ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* LDA n; MPY k; STA m
  OUTPUT(1,'A','MPY ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* STZ m
  OUTPUT(1,'A','STZ ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* MIN m
$* MIN m
  OUTPUT(1,'A','MIN ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch20/T2012F.diag -->
```text
     25 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch20/T2012F.out -->
```text
ADD   26
SUB   14
AND    4
ORA   22
MPY  120
STZ    0
MIN    2
```

With `n` = 20 and `k` = 6, `ADD`, `SUB`, `AND`, `ORA` and `MPY` gave 26, 14, 4, 22 and 120.
`STZ m` stores zero, and `MIN m` adds one to `m` (twice here). The name of a data-element
of the module is accepted as the operand. The compiler writes the address word for it, the
same as for an ordinary statement.

### Constants and register pairs

<!-- file: ch20/T2013F.PLNC -->
```text
MODULE asm100regs
INTEGER ARRAY : stack(0:300)
INTEGER : n, m
PROGRAM : main
  INISTACK stack
  20 =: n
$* SAA 5; STA m
  OUTPUT(1,'A','SAA 5       ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* SAA -5; STA m
  OUTPUT(1,'A','SAA -5      ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* LDA n; COPY SA DT; AAA 5; RADD ST DA; STA m
  OUTPUT(1,'A','RADD ST DA  ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* LDA n; COPY SA DX; SAA 3; RSUB SX DA; STA m
  OUTPUT(1,'A','RSUB SX DA  ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
$* LDA n; COPY SA DT; SAA 12; RAND ST DA; STA m
  OUTPUT(1,'A','RAND ST DA  ') ; OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch20/T2013F.diag -->
```text
     19 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch20/T2013F.out -->
```text
SAA 5          5
SAA -5        -5
RADD ST DA    45
RSUB SX DA   -17
RAND ST DA     0
```

- `SAA 5` puts a constant in A (`SAA -5` as well).
- `COPY SA DT` copies A to T. `RADD ST DA` adds T to A. `RSUB SX DA` subtracts X from A. `RAND
  ST DA` ANDs T into A. The letters are `S` for the source register and `D` for the
  destination.
- **A number is octal on the ND-100.** `SAA 12` is 10. That is why the last line gives 0 and
  not 4: 20 AND 10 is 0, while 20 AND 12 would be 4. The measurements of this repository say
  the same (`docs/measurements/inline-asm100-2026-10-18.md`: a number is octal, the digits 8 and
  9 are a mistake). On the ND-500 a number is decimal.

### The messages

<!-- file: ch20/T2014F.PLNC -->
```text
MODULE asm100errors
INTEGER ARRAY : stack(0:300)
INTEGER : n, m
PROGRAM : main
  INISTACK stack
  20 =: n
$* NOSUCH n
$* LDA zz; STA m
$* LDA n m
$* LDA n+n
$* LDA 5B; STA m
$* SAA 8; STA m
$* SAA 200
$* LDA n, X; STA m
  OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

<!-- file: ch20/T2014F.diag -->
```text
      7/MAIN  *** ERROR   - ILL. REFERENCE(S)
      8/MAIN  *** ERROR   - ILL. REFERENCE(S)
      9/MAIN  *** ERROR   - ILL. INSTRUCTION/EXPRESSION
     10/MAIN  *** ERROR   - ILL. INSTRUCTION/EXPRESSION
     11/MAIN  *** ERROR   - ILL. REFERENCE(S)
     12/MAIN  *** ERROR   - ILL. CHARACTER
     13/MAIN  *** ERROR   - ILL. INSTRUCTION/EXPRESSION
     14/MAIN  *** ERROR   - ILL. INSTRUCTION/EXPRESSION
     18 LINES COMPILED.       8 DIAGNOSTICS.
```

| line | the line | message |
|---|---|---|
| 7 | `NOSUCH n` | a word that is not an instruction: `ILL. REFERENCE(S)` |
| 8 | `LDA zz` | a name that is not declared: `ILL. REFERENCE(S)` |
| 9 | `LDA n m` | two names: `ILL. INSTRUCTION/EXPRESSION` |
| 10 | `LDA n+n` | the same |
| 11 | `LDA 5B` | a letter behind the number: `ILL. REFERENCE(S)` |
| 12 | `SAA 8` | 8 is not an octal digit: `ILL. CHARACTER` |
| 13 | `SAA 200` | octal 200 is too big for the constant of `SAA`: `ILL. INSTRUCTION/EXPRESSION` |
| 14 | `LDA n, X` | a blank after the comma: `ILL. INSTRUCTION/EXPRESSION` |

The text is not the one of the ND-500 compiler: `ILL. REFERENCE(S)` against `ILLEGAL
REFERENCE(S)`, and `OPERATION   NOT RECOGNIZED` did not occur in any F run here.

## A line for the other machine

An ND-500 line on the ND-100 compiler, and the other way round. The source is the same on
both compilers:

<!-- file: ch20/T2015.PLNC -->
```text
MODULE asmcross500
INTEGER ARRAY : stack(0:300)
INTEGER : n, m
PROGRAM : main
  INISTACK stack
  20 =: n
  0 =: m
$* W1 := n; W1 + 1; W1 =: m
  OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

On PLANC-500 G, the ND-500 line works:

<!-- file: ch20/T2015.diag -->
```text
     12 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch20/T2015.out -->
```text
  21
```

On PLANC-100 F (`T2015F`, the same source):

<!-- file: ch20/T2015F.diag -->
```text
      8/MAIN  *** ERROR   - ILL. REFERENCE(S)
     12 LINES COMPILED.       1 DIAGNOSTICS.
```

The ND-100 line, on both:

<!-- file: ch20/T2016.PLNC -->
```text
MODULE asmcross100
INTEGER ARRAY : stack(0:300)
INTEGER : n, m
PROGRAM : main
  INISTACK stack
  20 =: n
  0 =: m
$* LDA n; AAA 1; STA m
  OUTPUT(1,'I4',m) ; OUTPUT(1,'A','$')
ENDROUTINE
ENDMODULE
```

On PLANC-500 G:

<!-- file: ch20/T2016.diag -->
```text
      8/MAIN  *** ERROR   - OPERATION   NOT RECOGNIZED
     12 LINES COMPILED.       1 DIAGNOSTICS.
```

On PLANC-100 F (`T2016F`, the same source):

<!-- file: ch20/T2016F.diag -->
```text
     12 LINES COMPILED.       0 DIAGNOSTICS.
```

<!-- file: ch20/T2016F.out -->
```text
  21
```

Each compiler takes its own machine's lines and gives one message for the other's. The
messages differ: G says `OPERATION   NOT RECOGNIZED` for `LDA`, and F says `ILL. REFERENCE(S)`
for `W1`. A program with `$*` lines is therefore a program for one machine. The rest of the
language is the same, as long as the program does not use a `$*` line.

## What could not be checked

- **Every form that is not in a program of this chapter.** The measurement documents list
  more: on the ND-500 the half-word and byte registers, the forms that were refused, the
  bare `$*`; on the ND-100 the whole instruction set and its messages. Those that were run
  are in `docs/measurements/inline-asm500-2026-10-19.md` and
  `docs/measurements/inline-asm100-2026-10-18.md`. This chapter does not repeat them.
- **Our own compiler.** It builds only the forms that were measured and refuses the rest by
  name (`BUGS.md` A1). On the ND-500 the programs `T2001` to `T2005` and `T2015` are built
  and pass `tutorial_nd500`. The host back end refuses every `$*` line, so they are on
  `HOST-OPEN`. For `T2006`, which has only messages, the unit case
  `diag_text.messages_match_tutorial_without_output` holds that ours gives the same. For `T2007`
  and `T2016` ours gives the same `OPERATION   NOT RECOGNIZED` messages as G, on the same lines.
  The ND-100 programs are not run by any of the tutorial gates; by hand, ours refuses the line
  of `T2015F` (`not compiled yet: an inline assembly instruction of a form that was not
  measured`) where F says `ILL. REFERENCE(S)`.
- **A `$*` outside a routine, and a `$*` line that is not at the start of the line.**
  Not run.

## What to carry away

1. A `$*` line is assembly for the machine of the compiler. A program that has one is not
   portable.
2. On the ND-500 the words are `W1`, `:=`, `=:`, and the numbers are decimal. On the ND-100 they
   are `LDA`, `STA`, and the numbers are octal.
3. The compiler forgets what it held in registers before the line.
4. Every mistake in a line is one message at the line, and the program is not linked.
