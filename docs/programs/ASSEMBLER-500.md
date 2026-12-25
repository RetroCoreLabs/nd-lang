# ASSEMBLER-500 - the ND-500 assembler

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Manual:** ND-60.113.02, the NORD-500 Assembler Reference Manual. Section 3.4 describes
`ASSEMBLE <source file> <list file> <object file>`. The floppy is ND-10311A ("Assembler for
ND-500"). Which assembler version the manual describes is NOT VALIDATED.

**What it is for:** it turns ND-500 assembly source into an NRF object file and a listing. The
program calls itself `ND-500 ASSEMBLER 2.15, 13 JANUARY 1982.` Its prompt is `$`. The object is
linked into an ND-500 program (a domain) with [LINKER-B01](LINKER-B01.md).

**Status in sintranx:** assemble, link and run work. Not compared with real SINTRAN III.

## Where it is

`(SYSTEM)ASSEMBLER-500:PROG` in the test root.

## The program

`HELLOA:SYMB`, 12 lines. It writes one line to the terminal with monitor call 162B and leaves with
monitor call 0B. The source is in the NDInsight repository, `Developer/ND500/examples/assembler-500/HELLO.SYMB`.
It must be a SINTRAN text file (each line ends with CR, parity on); see the test plan, step 0.1b.

```
MODULE HELLO
  MAIN START
OUTSTR: EQU 37B9 + 162B   % MONITOR CALL 162B, OUTSTRING
LEAVE: EQU 37B9 + 0B      % MONITOR CALL 0B, EXIT
STK: STACK FIXED
TERM: W DATA 1            % FILE NUMBER 1 = THE TERMINAL
MSG: STRINGDATA 'HELLO FROM THE ND-500 ASSEMBLER'''
ENDSTACK
START: INIT STK,#SCLC,100
  CALLG OUTSTR,2,B.TERM,B.MSG
  CALLG LEAVE,0
ENDMODULE
```

## Assemble

```
@ASSEMBLER-500
ND-500 ASSEMBLER 2.15, 13 JANUARY 1982.
$ASSEMBLE HELLOA,"HELLOA","HELLOA"
NO ERRORS DETECTED
TIME USED IS LESS THAN 1 SEC.
$EXIT
@
```

This makes `HELLOA:LIST` and `HELLOA:NRF`.

## Link and run

```
@ND LINKER-B01
- ND LINKER, Version B01 ...
NDL: LINKER:INIT
NDL: SET-ADVANCED-MODE
NDL(ADV): OPEN-DOMAIN "HELLOA-D"
NDL(ADV): LOAD HELLOA
Program:.........35B P01   Data:...........104B D01
NDL(ADV): LIST-ENTRIES
Entry selection (Undefined,Defined,All): UNDEFINED
Undefined entries: None
NDL(ADV): CLOSE
*** WARNING - "LINKER-AUTO-5ASM:JOB"
 No such file name                                                   (0000:56)
NDL(ADV): LINKER-AUTO:JOB
NDL(ADV): EXIT
@ND HELLOA-D
HELLO FROM THE ND-500 ASSEMBLER
@
```

## A bigger example: a counting loop

This program prints 1 to 5, one number on each line. It uses MON 2B (write a byte), `COMP` and
`IF < GO`. It is `Developer/ND500/examples/assembler-500/COUNT.SYMB` in the NDInsight
repository; put it in a file `APPAC:SYMB`:

```
MODULE COUNT
  MAIN START
OUTBYT: EQU 37B9 + 2B     % MONITOR CALL 2B, OUTBYTE
LEAVE: EQU 37B9 + 0B      % MONITOR CALL 0B, EXIT
STK: STACK FIXED
TERM: W DATA 1            % FILE NUMBER 1 = THE TERMINAL
N: W DATA 0               % THE COUNTER
CH: W DATA 0              % THE DIGIT TO PRINT
CR: W DATA 15B
LF: W DATA 12B
ENDSTACK
START: INIT STK,#SCLC,100
AGAIN: W1 := B.N
  W1 + 1
  W1 =: B.N
  W1 + 60B                % THE CHARACTER CODE OF 0
  W1 =: B.CH
  CALLG OUTBYT,2,B.TERM,B.CH
  CALLG OUTBYT,2,B.TERM,B.CR
  CALLG OUTBYT,2,B.TERM,B.LF
  W1 := B.N
  W1 COMP 5
  IF < GO AGAIN
  CALLG LEAVE,0
ENDMODULE
```

```
@ASSEMBLER-500
ASSEMBLE APPAC,"APPAC","APPAC"
NO ERRORS DETECTED
EXIT
@ND LINKER-B01
NDL: SET-ADVANCED-MODE
NDL(ADV): OPEN-DOMAIN "APPAC-D"
NDL(ADV): LOAD APPAC
Program:........100B P01   Data:............54B D01
NDL(ADV): CLOSE
*** WARNING - "LINKER-AUTO-5ASM:JOB"
 No such file name                                                   (0000:56)
NDL(ADV): LINKER-AUTO:JOB
NDL(ADV): EXIT
@ND APPAC-D
1
2
3
4
5
@
```

The warning is the same one as above. Not compared with real SINTRAN III.

## Things to know

- **The warning at CLOSE is expected with the test root.** The linker looks for a job file
  `LINKER-AUTO-5ASM:JOB` for assembler objects. The test root has `LINKER-AUTO:JOB` and the
  `-C`, `-FORT` and `-PLNC` ones, but no `-5ASM` one. The linker then runs `LINKER-AUTO:JOB` and
  the domain is made. What `LINKER-AUTO-5ASM:JOB` would add, and where it comes from, is NOT
  VALIDATED.
