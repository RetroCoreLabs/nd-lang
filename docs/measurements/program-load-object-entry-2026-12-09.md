# A program load and its file's object entry (2026-12-09)

Question (ndmonlib BUGS M48): what does starting a program do to its file's object entry - the open count, the
last-read date, anything else? Read with MON 215B GetObjectEntry before and after each load.

Run by an AI session on lane 2 (SINTRAN III VSX/500 L on nd100x, a private copy of the base pack ND5000.IMG, no
telnet port; no real ND hardware), logged in as SYSTEM.

## 1. Probes

- `tools/image/nd100-probes/MONWI.MAC`: the row form of MONWH.MAC; 215B with T 0 (directory 0, user SYSTEM) for
  objects 134B to 165B, the 40B-word buffer filled with 177777B before each call, each row printed as letter, N/S
  (skip or not), A D T X after the call and the 32 words of the buffer.
- `tools/image/nd100-probes/MONWK.MAC`: the same for objects 10B to 41B.

Both assembled with FMAC-1408D and linked with BRF-LINKER-C01 by `tools/image/lane2-nd100.sh` (0 diagnostics).
The :PROG files were then put on a fresh pack copy by `tools/image/lane2-commands.sh` (`LANE2_FILES`,
`ND_WORK_USER=SYSTEM`), MONWI's :PROG twice: as PMONWI:PROG (object 134B) and PMONWJ:PROG (object 140B).

The words of the entry (octal, as 215B gives them; numbered from 0): 0 header, 1-8 name, 9-10 type, 13 access,
19 the open count, 20-21 created, 22-23 last opened for read, 24-25 last opened for write, 30-31 the file
pointer (as in `nd100-calling-forms-batch4-2026-12-09.md` section 7). The dates are packed ND dates (ndmonlib `mon_nd_date_unpack`).

## 2. :PROG - command file PLE1 (`tools/image/lane2-commands/PLE1.cmds`)

PMONWI, PMONWJ, PMONWI, PLACE-PROGRAM PMONWJ, PMONWI, RECOVER-PROGRAM PMONWJ, PMONWI, PMONWJ:PROG, PMONWI.
Words 19 and 22-23 of the two entries (everything else in the 32 words stayed the same in every dump):

| dump after | PMONWI (134B) count, read | PMONWJ (140B) count, read |
|---|---|---|
| PMONWI (its own first run) | 1, 115440 114261 | 0, 000000 000000 |
| PMONWJ | 1, 115440 114261 | 1, 115440 114264 |
| PMONWI | 2, 115440 114270 | 1, 115440 114264 |
| PLACE-PROGRAM PMONWJ, then PMONWI | 3, 115440 114301 | 2, 115440 114273 |
| RECOVER-PROGRAM PMONWJ (answered `"RECOVER-PROGRAM"` / NO SUCH FILE NAME: no such command, taken as a program name), then PMONWI | 4, 115440 114306 | 2, 115440 114273 |
| PMONWJ:PROG | 4, 115440 114306 | 3, 115440 114311 |
| PMONWI | 5, 115440 114314 | 3, 115440 114311 |

115440 114264 is 1988-12-16 09.34.52, the emulated machine's clock at the load (log-in 09.34.44). The created
date (135423 037331) and the last-written date stayed; the header stayed 100000B (closed). The count was already 1
up in the program's own run: it is counted at the load, before the program runs.

## 3. RECOVER - command file PLE2

PMONWI, `RECOVER PMONWJ`, PMONWI: PMONWJ from 0 to 1 time, read date set (115440 114264); RECOVER ran the program
(it printed its rows). The same as a start by name.

## 4. :BPUN - command file PLE3, probe MONWK

SYSTEM object 14B is DMAC-1915G:BPUN (count 3, read 140716 104451 before). `DMAC-1915G` with no type: `"DMAC-1915G"`
/ NO SUCH FILE NAME (no type is :PROG only), the entry unchanged. `DMAC-1915G:BPUN`: `WARNING; NO SUCH PAGE IN DATA
BANK, PROGRAM STARTS AS 1-BANK`, back at @; then count 4, read 115440 114325 (1988-12-16 09.35.21); nothing else
changed.

## 5. Result

A program load - started by its name, as NAME:PROG, by RECOVER or by PLACE-PROGRAM, and a :BPUN as NAME:BPUN - adds 1
to the open count and sets the last-read date to the clock's time, as an open for read does. Nothing else in the
entry changes. Not measured: a load that fails (bad format), :DOM and segment loads, the reentrant segment install
(not reached here).

Built in ndmonlib fb4ec06: `mon_command_program` counts a :PROG or :BPUN it hands to the caller to load
(`mon_file_program_loaded`), so `mon_file_info`, 41B, 215B and the file server's walk entry give a program file's
count and read date (BUGS M48). :DOM, :PSEG, :DSEG, :LINK and :DESC stay not known.

## 6. The three programs, before and after

sintranx 07c7c05 built against ndmonlib (`make NDMONLIB=~/repos/ndmonlib BUILD_DIR=...`, /mnt left out of PATH), a
copy of the test root, logged in as SYSTEM, MCP `run` with 20 s each.

- Before (ndmonlib 5359209, `nd100-calling-forms-batch4-2026-12-09.md` section 7): UE-RENAME-A00, UE-RENAME-A01
  and UEER-RENAME-D00 stopped at 215B of SYSTEM object 0, 100-ERRCOR-2339B:BPUN, because a program file's open
  count was not kept.
- After (ndmonlib fb4ec06): all three go past objects 0 to 21B and stop at 215B of SYSTEM object 22B,
  (SYSTEM)AUTOMAKE-500-C00:DOM: "the walk entry's open count: loads of a program file are not counted" - a :DOM,
  whose loads by nd500x are not counted (BUGS M48).
