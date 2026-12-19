# 143B ExecutionInfo and 16B GetTerminalType by program kind, on lane 2 (2026-12-19)

Who and where: MON lane 2. Lane 2 = SINTRAN III VSX/500 L on nd100x with its ND-5000, a private copy of the lane-2
pack (`ND5000.IMG`), user SYSTEM at the console (terminal 1). The probe `tools/image/nd100-probes/MEXA.MAC` (assembled by
FMAC-1408D, linked by BRF-LINKER-C01 with `tools/image/lane2-nd100.sh`) loads D T X with 111111B 122222B 133333B, makes
143B, prints A D T X, then 16B of devices 0, 1, 47B and the D that 143B gave: the device, N (P+1) or S (skip), A.

## 1. The four kinds

| Kind | How it was started | 143B: A D T X | 16B: 0, 1, 47B, 143B's D |
|---|---|---|---|
| terminal | `PMEXA` at the console | 0 1 1 0 | S 0, S 0, S 0, S 0 (1) |
| RT program | RT-LOADER `NEW-SEGMENT 132,2,,,`, `DECLARE-PROGRAM MEXA`, `LOAD MEXA,132,`, `END-LOAD`, `CHANGE-RT-DESCRIPTION` MEXA 50 132 - - ring 2 - -, then `RT MEXA` | 3 111111 122222 133333 | N 33, S 0, S 0, N 33 (111111B) |
| MODE job | `MODE MJOB:MODE,,` (one line `@PMEXA`), output the terminal | 2 1 101 0 | S 0, S 0, S 0, S 0 (1) |
| batch job | `APPEND-BATCH 1 BJOB:SYMB BOUT:SYMB` (`@ENTER SYSTEM,,,`, `@PMEXA`), BOUT made first | 1 102 101 0 | N 240, N 240, S 0, N 2 (102B) |

All 143B returns at P+1. The RT program printed on the console (its device 1). LIST-RT-DESCRIPTION before RT: INITIAL
132B 0B, NPIT 1B, APIT 1B, ring 2, priority 50B, start address 0B.

So: an RT program gets A 3 and D T X as they were loaded; a MODE job gets A 2, T the mode file's number and D the output
(the terminal); a batch job A 1, T the batch input file and D the batch output file. X is the owner's index in the three
non-RT kinds (SYSTEM: 0).

## 2. The 020040B terminal type of the User Environment pack

On a copy of `~/sintran-play/user-env/ND5000.IMG` (User Environment C02 started at boot), logged in at the console through
UE's fallback (ESCAPE at `Terminal type?`, then the SYSTEM password and the project password, both blank), MEXA at the
terminal printed 143B `0 1 1 0` and 16B `S 020040` for devices 0, 1 and 1, `S 0` for 47B; `GET-TERMINAL-TYPE 1` printed
`TERMINAL TYPE:    8224` (020040B). The guest MON trace shows the UE log-in program making `17B` SetTerminalType with A
020040B (T 0, the own terminal) before. So 020040B is a type a program set, not the type of a terminal nobody set (that is
0, as on the lane-2 pack: `terminal-numbers-2026-12-02.md`). sintranx's 0 is right until UE's log-in runs there.

## 3. Built

ndmonlib 8d425b5 (YAML NDInsight 9634c56c): 143B for an RT program and for a MODE job with the terminal as output; 16B
device 0 in an RT program (33B) and devices 0 and 1 in a batch job (240B). 143B in a batch job and in a MODE job with a
file as output stop by name (ndmonlib BUGS M169). Not measured: an RT program started by another user, the ND-500 forms.
