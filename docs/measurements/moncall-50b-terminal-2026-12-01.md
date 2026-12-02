# 50B OpenFile on the name TERMINAL; FILE-COMPARE on both lanes (2026-12-01)

Who and where: the nd-lang session. Lane 2 = SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, a private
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

## Section 2: TERMINAL opened more than once (probe G5T2)

Who and where: the nd-lang session, later the same night. Lane 2 as above. The question: what the 130B of G5TM
case 2 is. Probe `tools/image/nd500-probes/G5T2.PLNC`; columns as in G5TM (case, N or R, error
number, file number, octal). Line D is 263B GetDeviceType on the number of case 2 (input part):
N or R, error number, DevType, DevAttr.

| case | what | lane 2 |
|---|---|---|
| 1 | TERMINAL:SYMB access 2 | N 0 1 |
| 2 | the same again, 1 still open | N 0 130 |
| 3 | a third time | N 0 131 |
| D | 263B on 130B, input | N 0, type 1, DevAttr 5 |
| 5 | 43B on 130B, then TERMINAL access 2 | N 0 130 |
| 6 | a new file `"G5T2-A"` access 2, with 1 and 130B open | N 0 101 |
| 7, 8 | 43B -1, then TERMINAL access 0 twice | N 0 1, N 0 130 |
| 9, 10 | 43B -1, then TERMINAL access 1 twice | N 0 1, N 0 130 |

- 130B is no error number. It is a file number: the second open of TERMINAL gets 130B, the third
  131B, with the normal return, for access 0, 1 and 2. 263B on 130B answers as for the own terminal
  (type 1, DevAttr 5B, `moncall-263b-2026-12-01.md`), and 2B on it wrote to the terminal (G5TM).
  A closed 130B is given out again. An ordinary file opened meanwhile got 101B, the next ordinary
  number, so the two kinds of number do not take from one another in this probe.
- Why these numbers start at 130B is not known. The 50B carve (NDInsight mon-analysis
  `50B-OpenFile`) says its GOTAB slot is a fall-through to uncarved code, and its README has nothing
  on opening a terminal (searched, not read through).
- Not measured: a fourth open; 1B, 503B, 504B and the other calls on 130B; 263B output part on it;
  what an ND-100 program gets.
- ndmonlib aea6dfa: the second open still stops by name, now saying that SINTRAN gave it a file
  number of its own whose use by the other calls was not measured. Building it would touch about
  20 calls that take a file number, each with an answer not measured; no program run so far opens
  TERMINAL twice.
