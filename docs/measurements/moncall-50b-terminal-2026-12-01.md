# 50B OpenFile on the name TERMINAL; FILE-COMPARE on both lanes (2026-12-01)

Who and where: Claude. Lane 2 = SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, a private
copy of ND5000.IMG, user LANE2. Lane 1 = nd500x `--monitor`, a private root. No real ND hardware.

## Why

FILE-COMPARE `COMPARE FA:SYMB FB:SYMB TERMINAL` printed the compare on the terminal on lane 2 and
`"TERMINAL"` / `NO SUCH FILE NAME` in nd500x. The call: 50B with the name `TERMINAL`, type SYMB,
access 2.

## Probe G5TM (`tools/image/nd500-probes/G5TM.PLNC`)

Each case prints case, N or R, error number, file number (octal); after a normal open it writes X, Y,
CR, LF with 2B to that number and prints `W` and the error number.

| case | open | lane 2 | lane 1 before | lane 1 now (ndmonlib 45144ef) |
|---|---|---|---|---|
| 1 | TERMINAL:SYMB access 2 | N 0 1, XY written | R 56 | N 0 1, XY written |
| 2 | the same again, case 1 not closed | N 0 130, XY written | R 56 | stops by name |
| 3 | after 43B -1: TERMINAL access 0 | N 0 1 | R 56 | N 0 1 |
| 4 | TERM access 2 | N 0 1 | R 56 | N 0 1 |
| 5 | TERMINAL:DATA access 2 | N 0 1 | R 56 | N 0 1 |
| 6 | (SYSTEM)TERMINAL access 2 | N 0 1 | R 56 | N 0 1 |

- File number 1 is the own terminal. What 130B in case 2 is, is not known; ndmonlib stops there.
- TERM: taken as an abbreviation of TERMINAL when no file of the user or of SYSTEM has the name
  (inference; which wins when a file starts the same way was not measured).
- A quoted "TERMINAL" was not measured and stops by name. That an ND-100 program gets the same is
  inference.

## FILE-COMPARE (`COMPARE` commands, two 3-line files, line 2 different)

| command | lane 2 | lane 1 now |
|---|---|---|
| `COMPARE FA:SYMB FB:SYMB "FC-LOG"` (new file) | summary on the terminal, diff in FC-LOG | the same |
| the same again (FC-LOG there) | `""FC-LOG""` FILE ALREADY EXISTS | the same |
| `... TERMINAL` | the diff on the terminal | the same (was NO SUCH FILE NAME) |
| `... NOSUCHX` | `"NOSUCHX"` NO SUCH FILE NAME | the same |
| `...` then an empty answer to `logfile:` right after a failed log file | `""` CANNOT OPEN LOGFILE | the same |
| `...` then an empty answer, no failure before | the diff on the terminal | the same |

FC-LOG:SYMB: lane 2 252 bytes, lane 1 differs from byte 25 (the file names in the log carry the
directory name; not compared further).

## What changed

ndmonlib 45144ef: `terminal_open` in `src/support/mon_file_table.c` (file number 1); 43B on 1, -1 or
-2 closes it; 50B maps -101 (second open) and -102 (quoted) to a stop by name. YAML 50B_OpenFile.yaml.
Test test_terminal_is_file_1.
