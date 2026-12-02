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

## 7. Not measured

162B and 504B of another terminal from an ND-100 program; 17B, 336B and 511B of the own number; 511B of another terminal; 66B, 313B, 45B of a
TAD; 263B IOFlag 1 of another terminal from an ND-100 program; 41B of 0 and 2 from an ND-500 program; the output part of a terminal's
reservation; device 1 at terminal 39 in 45B and 263B; 1042B to 1052B in 263B.
