# Which open files survive a program's end (2026-12-09)

The question: when an ND-100 program ends with MON 0, which open files does SINTRAN III close? ndmonlib's
`mon_end_program` closed every file but the scratch file, the files of a running MODE job included. A job that
ran a program and then `@MODE INNER` gave the inner job the same file number, and its OUTPUT FILE: question
read the ended file: `MODE: not carried out (the job's file has no line left for the question)`.

## 1. How it was measured

Lane 2: SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, a private copy of ND5000.IMG, logged in as
SYSTEM on terminal 1.

- `tools/image/lane2-nd100.sh` assembled and linked the two probes with the real FMAC-1408D and BRF-LINKER-C01
  (0 diagnostics each) and ran them once:
  - `tools/image/nd100-probes/PEA.MAC` prints `A` and ends at once with MON 0. It opens no file.
    Printed: `A`.
  - `tools/image/nd100-probes/PEB.MAC` opens the new file `"PEBF":DATA` with 50B (access 0), prints S (skip
    return) or N and the A register in octal, and ends with MON 0 without closing the file.
    Printed: `S000101`.
- `tools/image/lane2-commands.sh` (ND_WORK_USER=SYSTEM) then put PPEA:PROG, PPEB:PROG and the job files below
  on a fresh pack copy and typed the commands of `tools/image/lane2-commands/PE1.cmds` (sections a to d) and,
  in a second run, `PE2.cmds` (section e). The job files are in `tools/image/lane2-commands/` too, with even
  parity in bit 7 and CR line ends:

| File | Lines |
|---|---|
| PEJ0:MODE | `@LIST-OPEN-FILES,,` `@MODE PEI` |
| PEJ1:MODE | `@LIST-OPEN-FILES,,` `@PPEA` `@LIST-OPEN-FILES,,` `@MODE PEI` |
| PEJ2:MODE | `@PPEB` `@LIST-OPEN-FILES,,` `@CLOSE-FILE -1` `@LIST-OPEN-FILES,,` |
| PEJ3:MODE | `@LIST-OPEN-FILES,,` `@PPEA` `@LIST-OPEN-FILES,,` `@CLOSE-FILE -1` `@LIST-OPEN-FILES,,` `@CC PEJ3 END` |
| PEI:MODE | `@TERMINAL` `@CC INNER LINE` `@LIST-OPEN-FILES,,` |

## 2. Results, as the console printed them

(a) A program in a job, then an inner MODE. Control without a program first:

```
MODE PEJ0,TERMINAL
@LIST-OPEN-FILES,,
FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1
FILE NUMBER 000101 : (PACK-ONE:SYSTEM)PEJ0:MODE;1
@MODE PEI
OUTPUT FILE: @TERMINAL
@CC INNER LINE
@LIST-OPEN-FILES,,
FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1
FILE NUMBER 000101 : (PACK-ONE:SYSTEM)PEJ0:MODE;1
FILE NUMBER 000102 : (PACK-ONE:SYSTEM)PEI:MODE;1
@
```

With the program:

```
MODE PEJ1,TERMINAL
@LIST-OPEN-FILES,,
FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1
FILE NUMBER 000101 : (PACK-ONE:SYSTEM)PEJ1:MODE;1
@PPEA
A
@LIST-OPEN-FILES,,
FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1
FILE NUMBER 000101 : (PACK-ONE:SYSTEM)PEJ1:MODE;1
@MODE PEI
OUTPUT FILE: @TERMINAL
@CC INNER LINE
@LIST-OPEN-FILES,,
FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1
FILE NUMBER 000101 : (PACK-ONE:SYSTEM)PEJ1:MODE;1
FILE NUMBER 000102 : (PACK-ONE:SYSTEM)PEI:MODE;1
@
```

The job file 101B is still open after PPEA ended. The inner job gets 102B and reads its OUTPUT FILE: answer
`@TERMINAL` from PEI, as without the program.

(b) A file opened with @OPEN-FILE at the prompt, then a program:

```
CREATE-FILE PEX:DATA,0
@
OPEN-FILE PEX:DATA,W
FILE NUMBER IS 000101
@
LIST-OPEN-FILES,,
FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1
FILE NUMBER 000101 : (PACK-ONE:SYSTEM)PEX:DATA;1
@
PPEA
A
@
LIST-OPEN-FILES,,
FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1
@
```

The @OPEN-FILE file is closed when the program ends.

(c) A file the program opened itself:

```
PPEB
S000101
@
LIST-OPEN-FILES,,
FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1
@
CLOSE-FILE -1
@
LIST-OPEN-FILES,,
FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1
@
```

The program's file 101B is closed at its end. @CLOSE-FILE -1 at the prompt left the scratch file 100B open.

(d) @CLOSE-FILE -1 inside a job (PEJ2, output to the terminal):

```
MODE PEJ2,TERMINAL
@PPEB
N000076
@LIST-OPEN-FILES,,
FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1
FILE NUMBER 000101 : (PACK-ONE:SYSTEM)PEJ2:MODE;1
@CLOSE-FILE -1
@LIST-OPEN-FILES,,
FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1
FILE NUMBER 000101 : (PACK-ONE:SYSTEM)PEJ2:MODE;1
@
LIST-OPEN-FILES,,
FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1
@
```

PPEB's open gave the error return this time with A = 76B (PEBF:DATA was made by the run before; what error 76B
means was not looked up here). @CLOSE-FILE -1 in the job did not close the job file. After the job, the job
file is closed.

(e) The job's output file (a separate run, `MODE PEJ3,"PEO"`; the console showed only the empty line and `@`;
PEO:SYMB taken back off the pack, parity bit removed for reading):

```
@LIST-OPEN-FILES,,
FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1
FILE NUMBER 000101 : (PACK-ONE:SYSTEM)PEJ3:MODE;1
FILE NUMBER 000102 : (PACK-ONE:SYSTEM)PEO:SYMB;1
@PPEA
A
@LIST-OPEN-FILES,,
FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1
FILE NUMBER 000101 : (PACK-ONE:SYSTEM)PEJ3:MODE;1
FILE NUMBER 000102 : (PACK-ONE:SYSTEM)PEO:SYMB;1
@CLOSE-FILE -1
@LIST-OPEN-FILES,,
FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1
FILE NUMBER 000101 : (PACK-ONE:SYSTEM)PEJ3:MODE;1
FILE NUMBER 000102 : (PACK-ONE:SYSTEM)PEO:SYMB;1
@CC PEJ3 END
```

After the job, LIST-OPEN-FILES at the prompt showed only 100B.

## 3. The rule

- A program's end closes the files the program opened and files opened with @OPEN-FILE at the prompt.
- The scratch file 100B stays open.
- The input and output files of a running MODE job stay open: after a program's end, and after
  @CLOSE-FILE -1 inside the job. The job closes them itself when it ends.

## 4. The carve

Not found. The MON 0B page (NDInsight `re/mon-analysis/0B-ExitFromProgram/README.md`) has only the manual's
sentence: background programs close all files not set permanently open, marked "inferred (manual)"; its
region in the carve is zero-filled. The 43B page (`re/mon-analysis/43B-CloseFile/README.md`) has the CLOSF
worker in 006-S3FS but not how -1 picks the files. How SINTRAN marks a job file so that neither close-all
touches it was not found in the carve; the rule above is from the measurement only.

## 5. What was changed

ndmonlib 36672d1: `OpenFileEntry.job_file`, set by `mon_mode` for the job's input (RIFIL) and output (ROFIL)
files; the close-all of a program's end and of 43B -1 (`mon_file_table_close_all_but_scratch`) passes those
files over. Test `mode_program_end_keeps_job_file` in `test/unit/test_command_line.c` (2 checks failed
before the change).

Not changed: ndmonlib's CLOSE-FILE -1 command still stops by name when the scratch file is open ("not
measured"); (c) and (d) above now measure that case.
