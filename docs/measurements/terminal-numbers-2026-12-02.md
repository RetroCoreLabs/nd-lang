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

Not measured: the same from an ND-500 program; 162B, 24B, 503B, 504B on another terminal; 66B of a terminal with typed bytes.
