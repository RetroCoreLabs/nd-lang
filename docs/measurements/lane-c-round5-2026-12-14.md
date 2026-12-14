# Lane C, round 5 (2026-12-14): start state of a program, MON 33B, COS-FAU, BACKGAMMON, 2-bank diffs

Lane 2 is SINTRAN III VSX/500 L on nd100x with its emulated ND-5000 (`tools/image/lane2-commands.sh`, a
private pack copy per run, user LANE2). This round nd100x ran with its DAP debugger (`--debugger-no-pause`,
a private port) so the CPU state could be read at a stop. Breakpoints were set on level 1 at the program's
first word, with the word itself in the condition (`PIL == 1 && [addr] == word`) wherever another level-1
program could reach the same address. Runs `st1`..`st5` under `~/lc5-work` (WSL). Done by an AI session;
no real ND hardware.

## 1. The start state

| program | kind | PCR | page tables | status bit 0 (PTM) |
|---|---|---|---|---|
| TAILT | 1-bank :PROG | 004204B | normal 1, alternative 1 | 0 |
| PED-ENG-J | 1-bank :PROG | 004204B | normal 1, alternative 1 | 0 |
| PTMT | 2-bank :PROG | 004404B | normal 1, alternative 2 | 1 |
| COS-FAU-VSX-E03 | :BPUN, LOAD-BINARY | 004204B | normal 1, alternative 1 | 0 |
| XMSG-XROUT-L03 | :BPUN, LOAD-BINARY | 004204B | normal 1, alternative 1 | 0 |

Ring 0 in all of them. At the start, page table 1 had pages the program had not used yet with no
physical page behind them (TAILT page 1, COS-FAU page 12B). These are pages not yet brought in, not pages
outside the program: round 4's RD1 read every page 1-77B of a 1-bank program.

The first program after a log-in started with A 0, D 124B, T 1, X 24B, B 201B, L 1027B, for TAILT and
COS-FAU alike.

## 2. MON 33B does not set status bit 0

Probes P33A and P33B (1-bank, `MON 33`, `JMP *1`, `MON 0`; header word 6 0 and 177777B), stopped at the
word after the MON 33B: PCR 004404B (alternative page table 2), status bit 0 still 0. PED-ENG-J does the
same: its first words are `JMP *4`, MON 34B, MON 33B (A 210B). At its next MON 34B (153527B), PCR was
004404B and PTM 0. Through page table 2, word 0 read 0, while through page table 1 it read the program's
`JMP *4`. Monitor Calls ND-860228.2 says that MON 33B "sets bit 0 in the status register to 1". On
lane 2 it does not.

This settles nd100x BUGS.md L1. After MON 33B a program's X-relative references still go through page
table 1, which is why round 4's probes DMP33, PZ33, FL3 and RD3 saw Bank 1. Page table 2 is still an area
of its own, which is what PED-ENG-J needs. Built in nd100x 5ff5e99:
- MON 33B sets only the alternative page table.
- A 1-bank or :BPUN start has alternative page table = page table 1.
- A 1-bank start no longer clears the 2-bank area (lane 2 kept it: FL2, RD3, RD2).

Two tests in test_run_end fail on the old code. PED-ENG-J in the nd100x shell gives the same output as
before the change (its banner and `PED:`). Not measured: whether a 1-bank program's page table 2 maps the
same pages as a 2-bank program's Bank 2.

## 3. COS-FAU-VSX-E03 and XMSG-XROUT-L03

- COS-FAU on lane 2, the first program after a log-in: `- STACK OVERFLOW AT 027111B` (run `st4`; lane B got
  the same). After TAILT and PTMT (run `st1`), and stopped once by the debugger, it gave 034042B.
- COS-FAU on sintranx built on nd100x 5ff5e99 (own build and root copy): `027765B`, as before the change.
- Its first words (026000B): `JMP *3`, then `COPY SL DT` and `STT ,B 10`. The program writes its start L
  into a frame at its start B. So the address it reports follows its start registers. On lane 2 those
  are the ones listed in section 1; sintranx gives 0 after a log-in (ndmonlib BUGS M99, open). The page
  tables are not the difference.
- XMSG-XROUT-L03, the first thing after a log-in on lane 2: `ERROR 00 AT 21661; ILLEGAL MONITOR CALL`, `142`,
  as in round 4.

## 4. BACKGAMMON

- Lane 2 (`st4`, `st5`): `BASIC RUN ERROR AT ADDRESS 124662: ZERO OR NEGATIVE MARGIN`. The guest MON trace
  (every MON instruction on level 1) shows no MON from BACKGAMMON at all: the start (4B and 3B at 014123B,
  014124B), then the error text printed through 2B at 027011B, then MON 0 at 150006B. So lane 2 does not
  answer an 11B GetBasicTime for it; it does not call it.
- The nd100x shell, old and new build: BACKGAMMON gives 11B, then draws its board and asks `Trykk RETURN?`.
- At the stop before the first 2B, the ring of the last instructions was in code at 026750B-050346B with B
  near 144566B, the command processor's frame. The ring was 65536 entries; where BACKGAMMON's own code
  stopped was not found in the part that was read. Next: a breakpoint on level 14 for an internal interrupt
  from level 1 while BACKGAMMON runs, or the last PC at or above 124631B in the ring.

## 5. The 2-bank programs that changed with nd100x e317fbc (round 4, `~/lc4-work/cmp2`)

All 42 read, with times, instruction counts and the dump file number (001/002) left out:
- 31 differ only in the dump file number.
- Get further: ADA-INST-DD-A00, INSTALL-ADA-A00 (now reach 70B SET-TEMPORARY-FILE), BACKUP-SYS-I05,
  P-BACKUP-25I (banner and `Ba-sy:`), PLANC-100-C (banner and `*`), XIN0001U-A00 (lists the terminal
  types and asks for one), INSTALL-DS-D (copies files, then DIRECTORY NOT ENTERED for (210691D:F-U)),
  UE-INSTALL-C (starts the installation, then stopped by the run's time limit).
- TLX-SERVICE-B01: `ERROR IN INIT-FILE` now, where the old run created the file. The old run wrote it into
  the shared root, so the new run read that file. This comes from the test root, not from the change.

None got worse.
