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

## 4. A MODE job with a file as output, and MODE inside a batch job (2026-12-19, second run)

Same probe and pack, as SYSTEM. `MODE MJOB:MODE,MOUT:SYMB,` at the console (MOUT made first with CREATE-FILE), then a
batch job `@ENTER SYSTEM,,,`, `@PMEXA`, `@MODE MJOB:MODE,MOU2:SYMB,`, `@PMEXA` with output BOUT. What the files held:

| Where | 143B: A D T X | 16B: 0, 1, 47B, 143B's D |
|---|---|---|
| MODE at the console, output MOUT | 2 102 101 0 | S 0, S 0, S 0, N 2 |
| batch job, first PMEXA | 1 102 101 0 | N 240, N 240, S 0, N 2 |
| MODE inside the batch job, output MOU2 | 1 104 103 0 | N 240, N 240, S 0, N 2 |
| batch job, PMEXA after that MODE ended | 1 102 101 0 | N 240, N 240, S 0, N 2 |

So 143B gives T = the file the job's commands come from (RIFIL) and D = the file its output goes to (ROFIL), the
terminal's number when that is the terminal; A is 1 for as long as a batch job runs, also inside a MODE it starts
(B-103 stays 1), and 2 in a MODE job at a terminal. The numbers are the job's open files in the order they were
opened: the batch input 101B, the batch output 102B, the inner MODE's input 103B and output 104B. 100B was given to none of them;
that it is the terminal scratch file is NOT VALIDATED. 16B of devices 0 and 1 is 240B everywhere in a batch job.

## 5. Design: how ndmonlib keeps the batch input (before building)

Today `mon_batch.c` opens the batch-input file, reads it whole into memory and closes it; the job reads the bytes
(`mon_mode_begin_batch`, RIFIL = a private mark, no number). Then it opens the output file, which takes the lowest
free number. That gives no number for T, and gives the output the number the input had.

Change:
1. `take_entry` keeps the batch-input file open after reading it whole and keeps its number (`in_file`); the bytes
   are still read from memory as now. The output file is opened after it, so it takes the next number, as on lane 2.
2. `mon_mode_begin_batch` takes the input file's number too; the job state keeps it, and `mon_mode_job_files`
   gives it as RIFIL instead of the private mark. Nothing else reads it.
3. The input file is closed where the output file is closed (the batch end), and on every error path after
   `take_entry` that closes the output today.
4. 143B: A 1 while a batch job runs (also in an inner MODE), 2 in a MODE job at a terminal; T RIFIL, D ROFIL, each
   the terminal's number when it is the terminal; X the index as before.

What it changes: the batch-input file is open (one more entry in the session's file table) while the job runs,
as on SINTRAN III. Not measured: whether a program in the batch job can read or close file 101B itself, so a 43B
or a read of the batch input's number by a program stays as any open file answers.

## 6. Built (ndmonlib 80b8b90, YAML NDInsight 090a3d32)

As section 5. In ndmonlib's batch session the input and output are 100B and 101B, one lower than lane 2's 101B
and 102B, as nothing holds 100B there (ndmonlib BUGS M169, open).

## 7. What holds 100B in a batch job (2026-12-19, third run)

`@LIST-OPEN-FILES TERMINAL` as a line of the batch job (SYSTEM, play pack), written to the batch output file:

    FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH35:DATA;1
    FILE NUMBER 000101 : (PACK-ONE:SYSTEM)BJOB:SYMB;1
    FILE NUMBER 000102 : (PACK-ONE:SYSTEM)BOUT:SYMB;1

A MODE inside the job added `000103 MJOB:MODE` and it was gone again after that MODE ended. Batch process 2
(started with `BATCH`, run first) gave `SCRATCH36` on 100B and the same 101B and 102B; process 1 then gave
SCRATCH35 again. At the terminal the same command gave only 100B SCRATCH01. So a batch process has its own scratch
file, opened as 100B before the batch input and the output. Why the numbers start at 35 is not known.

Built in ndmonlib (BUGS M169, now fixed): the batch process opens
(SCRATCH)SCRATCH(34 + process number) as 100B before the batch-input file, so the numbers are as on lane 2.
