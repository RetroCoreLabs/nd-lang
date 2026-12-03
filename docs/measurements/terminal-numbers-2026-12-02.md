# Terminal numbers on lane 2 (2026-12-02)

Who and where: the nd-lang session. Lane 2 = SINTRAN III VSX/500 L on nd100x (built 2026-12-02 17:03), a private copy of `ND5000.IMG`, user
LANE2 added; no real ND hardware. Console = terminal 1, a telnet line = terminal 39 (47B). Probe
`tools/image/nd100-probes/MONTN.MAC` (assembled by FMAC-1408D, linked by BRF-LINKER-C01). Two boots; the first had the first part
of the probe only, and what both printed is the same.

## 1. Which terminals the system has

`TERMINAL-STATUS n` (decimal) asked `INTERVAL(SEC.):` for a terminal and said `ILLEGAL PARAMETER` for another number. Tried: 0 to 63, 510 to
579, 768, 769, 777, 778, 800, 831, 832, 863, 864, 880, 1024, 1025, 1087, 1472, 1536. Terminals: 1, 7, 15, 36 to 39, 42 to 63, 544 to 554,
768, 769, 777, 880. So 11B, 42B and 43B (terminals 2 to 4) are not there. The rest of the TADs: 122B reserved 768 to 777 (MC28,
MC32). 880 (1560B) is a Telefix background terminal in appendix B of ND-860228.2. The order of terminals is that appendix's.

## 2. At a terminal that is not the console

| | Console | Terminal 39, the first other terminal |
|---|---|---|
| 143B: A, D, T, X | 0, 1, 1, 0 | 0, 47B, 47B, 11B |
| 30B | 023337B (BAK01) | 023365B (BAK02) |
| WHO-IS-ON | `===>      1  SYSTEM`, `         39  LANE2` | `          1  SYSTEM`, `===>     39  LANE2` |

330B of 39 and of an idle terminal: `sessions-2026-12-02.md` section 4.

Calls with a device number (N = return at P+1 with the code in A, S = skip; octal):

| Device | 16B | 66B | 2B |
|---|---|---|---|
| 0 | S 0 | N 240 | S, nothing printed |
| 1 | S 0 | S 0 | S, printed at the own terminal |
| 2 | N 33 | N 240 | S; printed at the console, when the program runs there |
| 11 | N 33 | N 240 | N 123 |
| 44, 46, 60, 61, 70, and 47 from the console | S 0 | S 0 | N 5 |
| 47 from terminal 39 | S 0 | S 0 | S, printed at the own terminal |
| 777 | N 33 | N 240 | N 123 |

| Device | 1B | 22B | 310B |
|---|---|---|---|
| 46, 61 | N 5 | N 5 | N 5 |
| 11, 777 | N 124 | N 240 | N 240 |

`GET-TERMINAL-TYPE` of 36, 48, 39, 768 and 1: `TERMINAL TYPE:       0`; of 5: `ILLEGAL PARAMETER`.

## 3. 41B and 263B from an ND-100 program (probe `nd100-probes/MONTM.MAC`, console and terminal 39)

The same at both. 41B: N 132 for 0, 11, 777; N 133 for 2, 44, 46, 47, 61, 1040, 1400; the buffer was not looked at. 263B with IOFlag 0: N 33
for 0, 2, 11, 777; S, A 0, T 1, D 5 for 44, 46, 47, 61; T 1 D 1005 for 1040; T 2 D 5 for 1400.

## 4. An ND-500 program at the console and at terminal 39 (probe `nd500-probes/GTNA.PLNC`)

Compiled by PLANC-500 G00 and linked by ND Linker B01 on lane 2, user LANE2 at both terminals. R = error return with ERRCODE (octal),
N = normal return. 143B gave 1 (console) and 47B (terminal 39), ExecMode 0, third value 11B.

| Call | 11, 777 | another terminal (44 46 61 1040 1041; 47 from the console) | the own number, 47 at terminal 39 | 1 at the console |
|---|---|---|---|---|
| 16B | R 1003 | N 0 | N 0 | N 0 |
| 66B | R 240 | N 0 | N 0 | N 0 |
| 313B | R 240 | N 0 0 | N 0 0 | N 0 0 |
| 41B | R 132 | R 133 | R 133 | R 133 |
| 45B | R 2 | N 114044, 3, the number | N 114044, 3, 47 | N 114054, 3, 1 |
| 263B IOFlag 0 | R 33 | N 1, 5 (1005 for 1040, 1041) | N 1, 5 | N 1, 5 |
| 263B IOFlag 1 | R 33 | N 1, 5 (1005 for 1040, 1041) | N 1, 5 | N 1, 45 |
| 2B | R 123 | R 5 | printed | printed |
| 22B, 24B | R 240 | R 5 | printed | printed |
| 162B, 504B | R 123 | R 1003 | printed | printed |
| 1B | R 124 | R 5 | not asked | not asked |
| 21B, 310B | R 240 | R 5 | not asked | not asked |
| 503B | R 127 (count as it was) | R 5 (count 0) | not asked | not asked |
| 36B, 307B (input part, flag 0), 13B, 52B mode 0 | not asked | not asked | N | N |

A first form of the probe asked 1400B (a TAD): 16B gave 0, then 66B did not come back in two minutes.

ABC typed at terminal 39, at its `@`: at the console 66B of 47B gave 3 (ND-100 program MONTN and GTNA), 313B 3 and 0.

## 5. Reservations (probe `nd500-probes/GTNR.PLNC`, input part, WaitFlag 1; a program at each terminal at the same time)

| | at terminal 39 | at the console |
|---|---|---|
| 140B of 1, 47B, 44B | 23337B, 23365B, 0 | 23337B, 23365B, 0 |
| 122B of 1 | -1 | 0 |
| 122B of 47B | 0 | -1 |
| 123B of 1 and of 47B | normal return | normal return |
| 140B of 1, 47B after | 23337B, 23365B | 23337B, 23365B |

So 1 is the console's number in these calls, not the own terminal, and a terminal with a user stays reserved by his background program.

## 6. TERMINAL-STATUS

`TERMINAL-STATUS 880`, interval 3: the heading `LOG.NO  USER  MODE  CPU-MIN OUT OF  LAST COMMAND` every three seconds and no line under it. For 1 and
39 the same heading with the line of the user (`1 LANE2 COMMAND`, `39 LANE2 COMMAND ... ABC`). So 880 is a terminal nobody uses.

## 7. Reservations, types and the remaining calls (probes GTNS, GTNU, GTNV, GTNX, MONTW)

Private copies of `ND5000.IMG`; terminals 5 to 11 enabled in the machine, user LANE2 at the console and at terminal 39 (telnet), user SYSTEM
at the console where it says so. `nd500-probes/GTNS.PLNC`, `GTNU.PLNC`, `GTNV.PLNC`, `GTNX.PLNC` (PLANC-500 G00, ND Linker B01);
`nd100-probes/MONTW.MAC`. Octal.

**140B, ND-500 program** (GTNS; GTNU: every number 0 to 1535, both parts). The status is in W1 (PLANC's third parameter), normal return, 16 bits:

| Device | Status |
|---|---|
| nobody has it: 3, 7, 17, 44, 61, 1040, 1400 | 0 |
| 1 (parts 0 to 3 and -1) and 2, a user at the console | 23337 (BAK01) |
| 47, a user at terminal 39 | 23365 (BAK02) |
| 0, 5, 11, 100, 777, 177777 | 177777 |
| 61 after the program's own 122B, that part only, until the 123B | the own program |
| -1, 200001 | R 174 |

122B of the output part of 1 from terminal 39: -1; of 47: 0; 123B of either: normal return, 140B as before. GTNU equals the list 122B gave
(MC28, MC32) but for parts a program of the system has: 190 input, 670 both parts and 671 input (14567, 30505, RT programs), 646 both (23337 while
the probe ran at the console).

**41B, ND-500 program**: R 132 for 0, 5 (and 11, 777); R 133 for 2, 3, 7, 17, 1042, 1400, 1; the buffer is not written.

**17B**: ND-500 (GTNS, GTNX): 0, 1 and the own number set the own type; a device or a type of more than 16 bits (-1, 200000): R 174; type 177777 is kept,
16B gives 177777. Every other device by LANE2: R 1003. By SYSTEM: 44 is set, 16B gives it back; 11 and 777 R 1003. ND-100 (MONTW): by LANE2 25B for 2, 11,
44, 46, 61, 100, 777, 1040 and for a used terminal; by SYSTEM the skip for every terminal, used or not, 33B for 2, 11, 777, 2 for 100. `GET-TERMINAL-TYPE
36` then gave 7; `SET-TERMINAL-TYPE 36,53` and `39,53` by SYSTEM: an empty line, and GET gives 53.

**263B**: 1042 to 1052: 1, 1005 on the machine with terminals 5 to 11; 1051 and 1052 R 33 on one with 5 to 9 (1052 there 41B R 132, 140B 177777, 45B R 2,
16B R 1003): the numbers above 1040B are there when the machine has the terminals. A TAD (1400) both IOFlags: 2, 5. Device 1 IOFlag 1: 45 at the console, 5
at terminal 39. ND-100 IOFlag 1 and 2: another terminal 1, 5 (1005); 2: 1, 45 at both terminals; 11, 777, 0: 33B; an open file 7, 0.

**45B** of a TAD: 114060, 3, the number; of 1042, 1045, 1052: 114044, 3.

**162B ND-100**: another terminal: 140005 in A, nothing printed; 11, 777, 0, 100: 140002; the own number: printed, 0; 2: printed at the console, 140005 at terminal 39.

**13B ND-100**: the own number (terminal 39): skip, A 40; another terminal: 5; 2, 11, 777, 0, 100: 2. **52B ND-100**: A 0 for every terminal, 174 for 0, 2, 11, 777, 2 for 100.
**36B, 307B ND-100**: A 0 for 1 and 2 at the console and for the own number at terminal 39, else 177777.

**ND-500 (GTNX)**, console / terminal 39: 36B and 307B of 1 and of 2: N / R 1003; of 44 R 1003. 13B of 1 N, of 2 R 2, of 44 R 5. 52B of 1 and of 44 N, of 2 R 1003. 162B, 504B
and 2B of 2: N at both; the bytes came out at the console.

**511B** (GTNV; MONITOR_CALL refuses it with -2 and never makes it, so the probe is linked with DEFINE-ENTRY): 11, 777, 44, 47, 1040, 100: W1 1013, nothing printed,
the count and the input area as they were; the own number and 1: ABCD printed, three bytes read, W1 0. A direct call does not see the K flag.

## 8. Output to another terminal, and the terminal mode (probes GTOT, GTCL, MONOT)

Private copy of `ND5000.IMG`, terminals 5 to 11 enabled; user LANE2 at the console and at 47 (telnet), a second telnet line on 60 connected but not
logged in. GTOT and MONOT run at the console by LANE2 (47 idle at @, then in LINKER-B01 at its question), at 47 by LANE2, and at the console by SYSTEM: the
same answers for both users. Octal.

| Device | Not reserved | 122B of the output part | After it |
|---|---|---|---|
| 2, at the console | 2B, 162B, 504B, 22B, 24B printed there | 0 | the same; 123B N |
| 2, at 47 | ND-500 2B, 162B, 504B N, printed at the console; 22B, 24B R 5. ND-100 2B skip, printed at the console; 162B 140005, 22B 5 | -1 (ND-100 177777); 123B ND-500 N, ND-100 177777 | the same |
| 47 (a user, idle or in a program) | 2B, 22B, 24B R 5; 162B, 504B R 1003; 511B W1 1013. ND-100 2B 5, 162B 140005, 22B 5. Nothing seen there | -1 (ND-100 177777) | the same |
| 60 (connected, nobody; also after his LOGOUT), 44 (nobody) | as 47 | 0 | 2B, 162B, 504B, 22B, 24B N; ND-100 2B skip, 162B A 0, 22B skip, A as it was. At 60 came out `*XYXYXYZWVUTSXYZWVUTS` (ND-100 `*XYBB`), no parity bit on the line |
| 1040 (nobody, nothing connected) | as 47 | 0 | 2B and 162B N; 504B had not returned after 5 minutes |

511B of 60 reserved: ABCD came out there and the program then waited for input from it; of 2 at the console: ABCD there, then the program ended with ERROR CODE
OUTSIDE RANGE. 140B gave 23337 for 2 and 23365 for 47, 0 for 60.

**52B mode 1 (capital letters)** of another terminal, N / A 0: set by a program at the console, abc typed at 47 at @ echoed ABC; after his LOGOUT and a new log-in
still ABC; set for 60 while nobody was logged in, abc typed after the log-in echoed ABC, and after another LOGOUT and log-in again. 52B of 2: R 1003, ND-100 174.

**What a program reads** (GTCL at 47, 1B): mode 1, typed aZ1@`{|}~_bc: 101 132 261 300 140 333 134 335 176 137 102 303, echo AZ1@`[\]~_BC. Mode 0: 341 132 261 300
140 173 374 175 176 137 342 143. So 141 to 175 become 101 to 135, with the parity of the capital (the source of K, MP-P2-TERM-DRIV 054701, only clears bit 5).

Typed at @ in capital mode DEL echoed ^ after a ~ (the line's own editing).

## 9. A terminal nobody is logged in at, typed capitals, 511B and 142B (probes GTOU, GTOV, GTOW, GTOX, GTOY, MONOU, MONOV)

Lane 2 (SINTRAN III VSX/500 L on nd100x with its ND-5000), 2026-12-03, one run. Claude ran it; console logged in as LANE2,
terminal 39 (47B) telnet logged in as LANE2, later SYSTEM; terminal 48 (60B) a second telnet line.

GTOU at the console, of 60B (140B output and input part, 122B output part, 2B `*`, 123B, 122B and 123B of the input part):

| 60B | 140B | 122B | 2B | 122B input part |
| --- | --- | --- | --- | --- |
| connected, never ESCaped | 0 | 0 | normal | 0 |
| at ENTER (after ESC) | 23413B | -1 | ERRCODE 5 | -1 |
| at PASSWORD | 23413B | -1 | ERRCODE 5 | -1 |
| logged in as LANE2 | 23413B | -1 | ERRCODE 5 | -1 |
| after LOGOUT | 0 | 0 | normal | 0 |

GTOW (32B of `TEXT32`, 142B with 55 and 3), ND-500: at the console and at 47B, by LANE2 and by SYSTEM: 32B printed `TEXT32` at the
own terminal, normal return; 142B ERRCODE 1013B, nothing printed. MONOU (ND-100, 32B of `HI`, then 142B with A and T as two ASCII
characters), the same four places: `HI` at the own terminal, then the program ended with `ERROR 00 AT 15; ILLEGAL MONITOR CALL 142`
and the console logged `Illegal monitor call, Monitor call number...142B` (BAK01/BAK02). The run assembled a copy of MONOU with one extra
line `YES,   YES` (one MAC diagnostic, ALREADY DEFINED); that line is not in the file here.

GTOX at 47B (ND-500): `GO1:`, 104B 6 seconds while `ab` was typed, 52B mode 1, two 1B: 341B 342B (as typed, with the parity bit).
`GO2:`, 104B while `ab` was typed, 52B mode 0, two 1B: 101B 102B. The capital letters are made when the byte is typed.

GTOV at the console, of 60B (connected, nobody logged in), linked with `DEFINE-ENTRY DVIO 37000000511B P`: 122B of the input part and of
the output part 0; 511B (4 bytes `ABCD`, at most 3 in, break strategy 1, echo 1): `ABCD` came out at 60B and the program waited.
`XY` CR typed at 60B was echoed `XY`; 511B came back normally, the count 3, the input word D8 59 8D 2E (the three bytes as typed, the
fourth as it was). 123B of the input part: normal. A second 511B then wrote nothing at 60B and had not returned when the run ended
(`ZW` CR typed there was not echoed).

GTOY at 47B, of 1040B (nothing connected): 122B 0; 2B twelve times, each a normal return; 123B normal.

MONOV (ND-100, a second boot the same day) at 47B by LANE2, A the address of the list of the parameters' addresses, as in the manual's
MAC example: 52B of 1 mode 1: back at P+1, A 0; `a` typed after it: 1B gave 101B, echoed `A`. 52B mode 0: A 0; `a` typed: 1B gave
341B, echoed `a`. 122B output part, wait flag 1, of 60B (connected, nobody logged in): A 0; of 1 (the console, LANE2 logged in): A
177777B. 123B of 60B output part: A 0.

## 11. CPU time, TIME-USED, 330B, 17B by SYSTEM, LINE-PRINTER (probes GTPA, GTPB, GTPC, MONPF, MONPD, MONUS)

Lane 2, 2026-12-03, three boots, run by Claude. Console and terminal 39 (47B) logged in as LANE2 or SYSTEM as said; 48 (60B) a
second telnet line.

TIME-USED (each line as printed, after an empty line):

| When | Lines |
| --- | --- |
| right after the log-in | ` ND-100 CPU TIME USED IS    0 SECS`, ` TIME LOGGED ON IS   11 SECS` |
| at 47B after GTPC (ND-500: 114B in a loop until it gave 7246B) | ` ND-100 CPU TIME USED IS    0 SECS`, ` ND-500 CPU TIME USED IS    1 MINS   15 SECS`, ` TIME LOGGED ON IS    2 MINS   19 SECS` |
| at 47B after MONPF (ND-100 busy loop) | ` ND-100 CPU TIME USED IS    1 MINS    0 SECS`, ` TIME LOGGED ON IS    4 MINS   57 SECS` |
| console after compiling and linking | ` ND-100 CPU TIME USED IS    2 SECS`, ` ND-500 CPU TIME USED IS    4 SECS`, ` TIME LOGGED ON IS    5 MINS   31 SECS` |

114B: GTPC's loop ended at 7246B (3750, 75 s), the turns 1122570B; TIME-USED then showed 1 MINS 15 SECS of ND-500 CPU, so 114B of an
ND-500 program is its ND-500 time. MONPD (ND-100) right after it at the same terminal gave 12B and 54B: the ND-100 time only.
An hour was not reached: `UPDATE 50 10 16 12 1988` and `UPDATE 50,10,16,12,1988` by SYSTEM gave `"UPDATE"` NO SUCH FILE NAME.
An hour logged on (console, SYSTEM, idle 3680 s): ` TIME LOGGED ON IS   61 MINS   54 SECS` - past an hour it stays minutes. Terminal 39 in the same run gave no answer after the hour: SINTRAN III had logged it out for being idle. A second
run (2026-12-03, every byte of terminal 39 kept with the host time it came) showed it. LANE2 logged in at 39 at 03:46:23 and typed
nothing more. At 04:11:36, 25 minutes later, came an empty line and `IF NO ACTIVITY ON THE TERMINAL, YOU WILL BE LOGGED OUT IN 5 MINUTES`,
then the same with 4, 3, 2 MINUTES and `1 MINUTE`, one a minute, each written over the last (a CR before it, no new line). At
04:16:36, 30 minutes after the last input, came ` *** ABORTED BY SYSTEM ***`, the time and date line and `--EXIT--`. The telnet
connection stayed open. WHO-IS-ON at the console then listed only SYSTEM (terminals 1 and 670). TIME-USED typed at 39 afterwards
printed nothing, not even the echo, as nobody was logged in there; ESC brought the normal ENTER banner. The console, idle for the
same hour, was not logged out (` TIME LOGGED ON IS   61 MINS   57 SECS`). It is SINTRAN III's doing, not the probe's: the probe sent
nothing during the wait.

330B (MONUS at the console by SYSTEM running PMONUS, case P own terminal, Q terminal 39 after the MONPF loop and TIME-USED): S, A 0;
the name with an apostrophe in words 0 to 7 (after it left-over bytes), words 8 to 11: own `1 1 0 5`, 39 `1 1 1 5`; then a text with an
apostrophe: own `PMONUS'`, 39 `TIME-USED'`. Word 10 is the CPU minutes, word 11 the minutes logged on (inference from the two terminals).

17B and 16B (GTPA, linked by LANE2, run by SYSTEM at the console, of 60B with nobody using it): 17B type 7 normal return, 16B gave 7.
GTPB (16B of 1) by LANE2 logged in at 60B after it: 0, and again after a log-out and a new log-in: 0.

Output files (LIST-FILES GTPA,...): TERMINAL and "TERMINAL" the terminal; FLOPPY-DISC-1 and TERMINAL-60 NO SUCH FILE NAME;
"FLOPPY-DISC-1" printed nothing; by SYSTEM LINE-PRINTER NO SUCH LOGICAL UNIT and "LINE-PRINTER" FILE ALREADY EXISTS, each after an empty line.
GTPA linked by SYSTEM (not LANE2) gave WARNING: INSUFFICIENTLY LOADED SEGMENT and a PROTECT VIOLATION when run.

## 10. Not measured

66B of a TAD (a program that asked 1400B did not come back), 313B of a TAD; 336B of the own number; 17B by RT; whether a log-in keeps the type SYSTEM gave a terminal nobody used; what No Wait changes at
another terminal or on 2; mode bits 1 to 3 at another terminal; output to an 8-bit terminal; 511B of 2 away from the console; 52B of another device and 122B with wait flag 0 from an ND-100 program; what 504B to 1040B ends with; 122B and 140B above 1535; 263B of 2 from an ND-500 program.
