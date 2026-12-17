# BIG-RAND-1876C:BPUN stops with ERROR 24 AT 2010; PRIVILEGED INSTRUCTION (2026-12-09)

Question: in sintranx, `BIG-RAND` (SYSTEM's BIG-RAND-1876C:BPUN) stops with
`ERROR 24 AT 2010; PRIVILEGED INSTRUCTION`. Why, and is it wrong?

Answer: it is right. Real SINTRAN III prints the same line at the same address. The program is a
stand-alone disk test ("BIG DISK RANDOM DATA & ADDRESS TEST") that drives the console terminal and the
disk with IOX itself; a background program may not run IOX, so SINTRAN III ends it at its first one.
Nothing was changed in nd100x, ndmonlib or sintranx.

Lane 2 is SINTRAN III VSX/500 L on nd100x with its emulated ND-5000 (`tools/image/lane2-commands.sh`,
a private copy of the pack, no telnet port). sintranx is master `9b8020f` (working tree with other
sessions' changes), built with `make BUILD_DIR=<scratch>`, run headless (SDL dummy video) on a copy of
the test root, MCP port 5920, logged in as SYSTEM. Done by an AI session; no real ND hardware.

## 1. The file

Preamble (octal text before `!`): bootstrap deposited at 007734B, started there; its last two words
are 125001B (JMP I *+1) and 000000B, so the program starts at 0. Block: address 0, 4001B words,
action 0.

| address | word | what |
|---|---|---|
| 000000B | 124020B | JMP to 20B |
| 002007B | 164303B | IOX 303 - set input control of the console terminal (device 300B, terminal 1; nd100x `device_terminal.h`) |
| 002010B | 164313B | IOX 313 |

The block holds 69 IOX words (devices 300B-317B, 400B-433B and others) and one MON (153000B, MON 0 at
002243B). Its texts: `BIG DISK RANDOM DATA & ADDRESS TEST`, `GIVE UNIT NUMBERS:`,
`DISK SIZE IN MEGABYTES (33 OR 66):`, `DO YOU WANT TO CALIBRATE RT-CLOCK ?`. It talks to the terminal
through IOX, not through monitor calls, so it prints nothing before the stop.

`ERROR 24 AT n` gives the address after the instruction (lane 2, 100-ERRCOR-2339B: IOX at 004555B,
printed 4556; nd100x `nd100_run.c`), so the instruction is IOX 303 at 002007B.

## 2. Lane 2 (LANE2 user, the file copied as LANE2's BIG-RAND-1876C:BPUN)

| typed | result |
|---|---|
| `LOAD-BINARY BIG-RAND-1876C:BPUN` | `  ERROR 24 AT   2010; PRIVILEGED INSTRUCTION`, `@`; error device: `ERROR * 15B:44B * ... * BAK01.2010B`, `SINTRAN III Runtime System`, `Privileged instruction` |
| `PLACE-BINARY BIG-RAND-1876C:BPUN`, `GOTO-USER 0` | the same line and the same error-device report |
| `BIG-RAND` | `"BIG-RAND"`, `NO SUCH FILE NAME` (a bare name never finds a :BPUN, as bare-name-dom-2026-12-09.md) |
| `BIG-RAND-1876C:BPUN` | `WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK`, then nothing; ESCAPE gave `USER BREAK AT  156453B` |

The last row: typed with its type, SINTRAN III loads the :BPUN as a :PROG (the same as `ZZ:BPUN`
giving WRONG FORMAT IN FILE in sintran-commands-2026-12-02.md section 3) and runs whatever that makes;
the BPUN path is LOAD-BINARY / PLACE-BINARY.

## 3. sintranx

| typed | result |
|---|---|
| `BIG-RAND` | `ERROR 24 AT   2010; PRIVILEGED INSTRUCTION`, `-- dump BIG-RAND-1-001:DUMP --`, `@` |
| `BIG-RAND-1876C:BPUN` | the same |
| `LOAD-BINARY ...`, `PLACE-BINARY ...`, `GOTO-USER 0` | `not in sintranx yet` |

How sintranx gets there: ndmonlib finds the bare name as a :BPUN because sintranx turns on
`mon_file_set_program_bpun` (the owner's extension, not SINTRAN III's behaviour); nd100x's run library
(`nd100_run_load`) loads the block, starts at the preamble's address (0), with page tables 1 and 2 as
for a :PROG, ring 0, and `cpu_set_privileged_stop` ends the program at the first privileged
instruction with SINTRAN III's line. That is what LOAD-BINARY does on lane 2, to the address.

Differences left, not changed here:

- `NAME:BPUN` typed: lane 2 loads it as a :PROG (row 4 of section 2); sintranx runs it as LOAD-BINARY.
  sintranx running a :BPUN by name at all is the owner's extension, so this follows that decision.
- LOAD-BINARY, PLACE-BINARY and GOTO-USER are not built in sintranx.
- The empty lines around the ERROR 24 line were not compared byte for byte; the dump line is sintranx's own.

## 4. Other :BPUN files in the test root (sintranx, each typed as NAME:BPUN, SYSTEM)

241 :BPUN files in SYSTEM:

| result | files |
|---|---|
| ERROR 24 PRIVILEGED INSTRUCTION | 86 |
| ERROR 24 ILLEGAL INSTRUCTION | 1 |
| other (80 of them not loaded: Could not load, no start address, not autostart; the rest ran, waited for input or stopped on something else) | 154 |

So it is not every :BPUN. The 86 are by their names stand-alone programs: hardware tests
(100-ERRCOR, CACHE, ECCTEST, FLOPPY-*, PFAIL, RTC-12, TANB-MAG, TLINE ...), disk and floppy copiers
(FLOPP-TO-WINCH-*, WINCH-TO-FLOPP-*), loaders and stand-alone assemblers (MINI-LOAD, MAC-1415C,
MACM-1718K/L, F32-MAC) and XMSG kernel images (XMSG-KERN-*). Only BIG-RAND-1876C (this page),
100-ERRCOR-2339B and MACM-1718K (sintranx-stops-2026-12-02.md section 5) are compared with lane 2;
for the other 83 the same answer on lane 2 is NOT VALIDATED.
