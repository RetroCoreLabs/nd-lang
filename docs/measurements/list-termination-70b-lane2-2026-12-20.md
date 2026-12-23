# LIST-TERMINATION-HANDLING through 70B, on lane 2 (2026-12-20)

Who and where: MON lane 2, for sintranx BUGS S117 (lane B). After the terminal type, the User Environment installer
UE-INSTALL-C01 gives MON 70B CallCommand `LIST-TERMINATION-HANDLING,B,(SYSTEM)TEMP-FILE-36D:TEMP` (COS-LIB-IN-B02 the
same); ndmonlib stopped there by name. Lane 2 = SINTRAN III VSX/500 L on nd100x with its ND-5000, a private copy of
the lane-2 pack (`ND5000.IMG`), user SYSTEM on terminal 1, no termination defined. The probe
`tools/image/nd100-probes/MSLT.MAC` (FMAC-1408D, BRF-LINKER-C01, `tools/image/lane2-nd100.sh`) gives each text to 70B
with D T X 1 2 3 and prints the case, what SINTRAN printed, N (P+1) or S (skip), and A D T X after the call. The files
were then taken off the pack with `ndtool -x`.

## 1. The run

| Case | Text | Printed | Return |
|---|---|---|---|
| 01 | `LIST-TERMINATION-HANDLING,B,TERMINAL` | CR LF CR LF `NO TERMINATION DEFINED!` CR LF | P+1 |
| 02 | `LIST-TERMINATION-HANDLING,B,"MSLT1:DATA"` | nothing | P+1 |
| 03 | `SET-TEMPORARY-FILE "(SYSTEM)TEMP-FILE-36D:TEMP"` | nothing | P+1 |
| 04 | `LIST-TERMINATION-HANDLING,B,(SYSTEM)TEMP-FILE-36D:TEMP` | nothing | P+1 |
| 05 | `LIST-TERMINATION-HANDLING,B,(SYSTEM)NOSUCH:DATA` | CR LF `NO SUCH FILE NAME` CR LF | P+1 |
| 06 | `LIST-TERMINATION-HANDLING,RT,TERMINAL` | CR LF CR LF `NO TERMINATION DEFINED!` CR LF | P+1 |
| 07 | `LIST-TERMINATION-HANDLING,BACKGROUND,TERMINAL` | the same | P+1 |
| 10 | `LIST-TERMINATION-HANDLING,B,MSLT1:DATA` | nothing | P+1 |
| 11 | `LIST-TERMINATION-HANDLING,B,` | the same as 01 (no question) | P+1 |

D T X came back as given each time.

The files after the run: `(SYSTEM)MSLT1:DATA` (made by case 02, written again by case 10) and
`(SYSTEM)TEMP-FILE-36D:TEMP` (made by case 03, written by case 04) each held 29 bytes:
`8d 0a 8d 0a 4e cf a0 d4 c5 d2 4d c9 4e 41 d4 c9 cf 4e a0 44 c5 c6 c9 4e c5 44 21 8d 0a`, that is CR LF CR LF
`NO TERMINATION DEFINED!` CR LF with even parity: the terminal text, written to the file instead.

## 2. Built

ndmonlib: a 70B door for LIST-TERMINATION-HANDLING from an ND-100 program, as SYSTEM: B, BACKGROUND and RT to the
terminal, B with no output file, B to a file (the 29 bytes, even parity, through the same output-file code as
LIST-FILES), and NO SUCH FILE NAME for a file that is not there. DEFINE-TERMINATION-HANDLING is not built, so no
termination is ever defined. Not measured, so stopped by name: another user than SYSTEM, R or another short form, RT
or BACKGROUND to a file, a terminal number, other than two parameters. The @ prompt form is not built (round 19 asked
both questions and printed the same text).

## 3. Through 317B with spaces (2026-12-23)

Who and where: MON lane low, for SIBAS's installer INST-SIB-100-F02, which gives MON 317B ExecuteCommand
`LIST-TERMINATION-HANDLING BACKGROUND (SYSTEM)TEMP-FILE-36D:TEMP` (spaces, no commas; ndmonlib stopped there by name).
Same lane 2, user SYSTEM on terminal 1, no termination defined. Probe `tools/image/nd100-probes/MSLU.MAC`, the MSLT
probe with MON 317B; the files were then taken off the pack with `ndtool -x`.

| Case | Text | Printed | Return |
|---|---|---|---|
| 01 | `SET-TEMPORARY-FILE "(SYSTEM)TEMP-FILE-36D:TEMP"` | nothing | P+1 |
| 02 | `LIST-TERMINATION-HANDLING BACKGROUND (SYSTEM)TEMP-FILE-36D:TEMP` | nothing | P+1 |
| 03 | `LIST-TERMINATION-HANDLING BACKGROUND TERMINAL` | CR LF CR LF `NO TERMINATION DEFINED!` CR LF | P+1 |
| 04 | `LIST-TERMINATION-HANDLING B "MSLU1:DATA"` | nothing | P+1 |
| 05 | `LIST-TERMINATION-HANDLING BACKGROUND (SYSTEM)NOSUCH:DATA` | CR LF `NO SUCH FILE NAME` CR LF | P+1 |
| 06 | `LIST-TERMINATION-HANDLING,BACKGROUND,MSLU2:DATA` (not there) | CR LF `NO SUCH FILE NAME` CR LF | P+1 |
| 07 | `LIST-TERMINATION-HANDLING BACKGROUND` | `OUTPUT FILE: ` (asked) | P+1 |

D T X came back as given each time. `(SYSTEM)TEMP-FILE-36D:TEMP` and `(SYSTEM)MSLU1:DATA` each held the same 29 bytes
as in section 1. So spaces between the parameters give what commas give, and BACKGROUND to a file is the same as B.

Built in ndmonlib: a space after the name, as a comma; BACKGROUND to a file. Still stopped by name: RT to a file,
BACKGROUND alone (the OUTPUT FILE: question through 317B was not answered in the run).

## 4. The asking forms, through 317B and typed (2026-12-23)

MON lane low, same lane 2, SYSTEM on terminal 1, no termination defined. Through 317B: probes
`tools/image/nd100-probes/MSLV.MAC` (names in quotes) and `MSLW.MAC` (no quotes), the answers typed by the run
(`RUN_KEYS`). Typed at @: `lane2-commands.sh` with the command lines below. The files were taken off the pack with
`ndtool -x`. Both ways gave the same text; through 317B each call came back at P+1 with D T X as loaded.

| Line | Answer | Printed after the answer's CR LF | File |
|---|---|---|---|
| `CREATE-FILE MLU1:DATA,` | `3` | nothing | MLU1:DATA, 3 pages |
| `CREATE-FILE MLU2:DATA,` | empty | nothing | MLU2:DATA, 0 pages |
| `CREATE-FILE MLU3:DATA,` | `X` | CR LF `NOT DECIMAL NUMBER` CR LF | none |
| `CREATE-FILE MLU1:DATA,` (there) | `2` | CR LF `FILE ALREADY EXISTS` CR LF | unchanged |
| `CREATE-FILE "MLT1:DATA",` | `3` or empty | CR LF `ILLEGAL CHARACTER IN PARAMETER` CR LF | none |
| `LIST-TERMINATION-HANDLING BACKGROUND` | a file there | through 317B nothing; at @ one empty line | the 29 bytes |
| `LIST-TERMINATION-HANDLING BACKGROUND` | `"MLT3:DATA"` (new) | the same | the 29 bytes |
| `LIST-TERMINATION-HANDLING BACKGROUND` | a file not there | CR LF `NO SUCH FILE NAME` CR LF, at @ then an empty line | none |
| `LIST-TERMINATION-HANDLING BACKGROUND` | empty | CR LF CR LF `NO TERMINATION DEFINED!` CR LF (at @ then an empty line) | none |

The question is printed first in every case: `NUMBER OF PAGES: ` and `OUTPUT FILE: `, the name in quotes too
(SINTRAN refuses the quotes only after the answer). Runs: WSL `~/laneB-keep/qmslv`, `qmslw`, `qmlt`, `qmlu`.

Built in ndmonlib, through 70B/317B and at the @ prompt. Still stopped by name: RT alone, RT to a file, a file
with a termination defined.
