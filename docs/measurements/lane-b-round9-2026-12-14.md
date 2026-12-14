# Lane B round 9: LOGOUT in the sintranx shell, LIST-DIRECTORIES-ENTERED, DELETE-USERS-FILES (2026-12-14)

Lane 2: SINTRAN III VSX/500 L on nd100x, probes through `tools/image/lane2-nd100.sh`, as SYSTEM, the first program
after the log-in, each run its own OUT-DIR under `~/lb9-work`, LANE2_TELNET_PORT=auto.

## 1. LOGOUT through 70B in the sintranx shell

Round 8 section 3 left this open: after a program's 70B LOGOUT the sintranx shell printed CR LF and @ and stayed at
the prompt; lane 2 printed nothing after --EXIT--. The shell change (src/shell/shell.c: no CR LF and @ when the
session is no longer logged in, and the shell ends with 2 as after LOGOUT at the prompt) and its test
`nd100_70b_logout` were held uncommitted in sintranx until the ndmonlib pin move of the XMSG lane.

## 2. LIST-DIRECTORIES-ENTERED with an entered directory (ndmonlib BUGS M140)

The line lane 2 writes (round 8, probe MPBU) is `DIR INDEX 0 : DISC-75MB-1 UNIT 0 : PACK-ONE`. The middle part is
the disc the directory is on: the device name and unit given at ENTER-DIRECTORY (System Supervisor manual,
LIST-DIRECTORIES-ENTERED: `DIR INDEX 0 : DISC-70MB-1 UNIT 0 : PACK-ONE`, `DIR INDEX 40: FLOPPY-DISC-1 UNIT 0:
MY-FLOPPY`). ndmonlib's directory list (`src/support/mon_host_files.c`, builtin_dir_entry: one directory PACK-ONE,
index 0, main, default) has name, index, main, default and read-only only, and sintranx sets no directory host of
its own. The SINTRAN root holds no device name or unit anywhere (searched ndmonlib and sintranx sources and the
root's SINTRANX folder). MON lane 1 (nd-lang tools/image/lane2-commands/M32B.cmds, SYSTEM at the prompt) gave the
same line for `LIST-DIRECTORIES-ENTERED PACK-ONE,TERMINAL`, nothing after CR LF CR LF for `210337,TERMINAL`, and NO SUCH
FILE NAME for a missing output file; no source of the device name either. Nothing built; the question which device and unit sintranx prints is on the sintranx plan
(src/docs/PLAN.md, item I2).

## 3. DELETE-USERS-FILES through 70B (probe MPBV)

`tools/image/nd100-probes/MPBV.MAC`, D T X loaded 1 2 3, A the text. The command's name in SINTRAN's list is
DELETE-USERS-FILES; INSTALL-UNIQ types DELETE-USER-FILES (a short form). Run `~/lb9-work/pr-MPBV2` with `Y` typed
four times after 3 quiet seconds (RUN_INPUT); the console as `session.log`:

```
000001: N 000035 000001 000002 000003
000002: N 000052 000001 000002 000003
000003:FILE 99 : (PACK-ONE:SYSTEM)QQV1:TEMP;1FILE 100 : (PACK-ONE:SYSTEM)QQV12:TEMP;1? Y
 N 000070 000001 000002 000003
000004:FILE 99 : (PACK-ONE:SYSTEM)QQV1:TEMP;1 N 000070 000001 000002 000003
000005: N 000106 000001 000002 000003
```

| Case | Line | What happened |
|---|---|---|
| 01 | `CREATE-FILE QQV1:TEMP,0` | nothing printed, P+1 |
| 02 | `CREATE-FILE QQV12:TEMP,0` | nothing printed, P+1 |
| 03 | `DELETE-USER-FILES QQV1,N` | `FILE 99 : (PACK-ONE:SYSTEM)QQV1:TEMP;1` with no `? ` (the line's `N` taken as its answer: kept), then `FILE 100 : (PACK-ONE:SYSTEM)QQV12:TEMP;1? ` and a wait for the terminal; the typed Y deleted QQV12:TEMP; P+1 |
| 04 | the same again | `FILE 99 : (PACK-ONE:SYSTEM)QQV1:TEMP;1`, kept, P+1 |
| 05 | `DELETE-USER-FILES QQVX,N` (no file starts QQVX) | nothing printed, P+1 |

A D T X as loaded after each. `ndtool -t` of the run's pack afterwards: QQV1:TEMP there, QQV12:TEMP gone. The first
run (`~/lb9-work/pr-MPBV`, nothing typed) stopped at case 03's question: the script typed ESCAPE after 60 s,
`USER BREAK AT 2176B`, and both files were still there. This agrees with ndmonlib BUGS M140's earlier measurement
(SYSTEM: no MANUAL CHECK? question, the ,N answers the first file). Manual (ND-60.128.5 DELETE-USERS-FILES rule 2):
for SYSTEM the check is compulsory.

Built in ndmonlib eef8bc0: 70B DELETE-USERS-FILES as SYSTEM with no file matching prints nothing, P+1 (test
test_command_files MPBV). Files matching (the question on the terminal) and users other than SYSTEM stop by name.
INSTALL-UNIQ runs it as a user other than SYSTEM (BUGS M140), so it still stops there.

## 4. APPEND-SPOOLING-FILE to LINE-PRINTER through 70B (probe MPBW, ndmonlib BUGS M145)

`tools/image/nd100-probes/MPBW.MAC`, D T X loaded 1 2 3, A the text. Run `~/lb9-work/pr-MPBW2`, typed `HELLO'` and
then `N` after 3 quiet seconds each (RUN_INPUT); the console as `session.log`:

```
000001: N 000024 000001 000002 000003
000002:TEXT (TERMINATED WITH '): HELLO'
PRINTING MESSAGE INDEPENDANT OF SPOOLING CONDITIONS? N
 N 000041 000001 000002 000003
000003:OUTPUT FILE:
USER BREAK AT    2176B
```

| Case | Line | What happened |
|---|---|---|
| 01 | `CREATE-FILE QQW1:DATA,0` | nothing printed, P+1 |
| 02 | `APPEND-SPOOLING-FILE LINE-PRINTER QQW1:DATA,1,` | asked `TEXT (TERMINATED WITH '): ` on the terminal, then `PRINTING MESSAGE INDEPENDANT OF SPOOLING CONDITIONS? ` (the manual's fifth parameter, printing message?); after N, nothing more, P+1, A D T X as loaded |
| 03 | `LIST-SPOOLING-QUEUE LINE-PRINTER` | asked `OUTPUT FILE: ` and waited; ESCAPE after 60 s gave USER BREAK |

In the first run (`~/lb9-work/pr-MPBW`, only `HELLO'` typed) the call waited at the second question. So the
queue entry is made only after two questions on the terminal (a text ending in an apostrophe can never be in the 70B
line, which the apostrophe itself ends). What the queue then holds was not seen: case 03 needs an output file (next
probe: `LIST-SPOOLING-QUEUE LINE-PRINTER,TERMINAL`). Nothing built; the questions on the terminal from a 70B call and
the spooling queue are not in ndmonlib, and APPEND-SPOOLING-FILE to LINE-PRINTER still stops by name.

## 5. DELETE-USERS-FILES through 70B as a user other than SYSTEM (probes MPBY, MPBZ)

INSTALL-UNIQ gives the command as a user other than SYSTEM. `lane2-nd100.sh` logs in as SYSTEM, so each run first ran
the probe as SYSTEM (its questions answered N), then typed LOGOUT, ESCAPE, `RONNY` with an empty password, and
`(SYSTEM)PMPBY` (RUN_INPUT, RUN_KEYS). RONNY is a user of the base pack with only TEST:SYMB. The files left were read
with `ndtool -t` of each run's pack.

| Probe | Lines (as RONNY, each printed nothing, P+1, A D T X as loaded) | RONNY's files afterwards |
|---|---|---|
| MPBY (`~/lb9-work/pr-MPBY`) | CREATE-FILE QQY1:TEMP,0, QQY12:TEMP,0, QQZ1:TEMP,0, QQZ2:TEMP,0; DELETE-USER-FILES QQY1,N; DELETE-USER-FILES QQZ,N | TEST:SYMB only |
| MPBZ (`~/lb9-work/pr-MPBZ`) | the same creates; DELETE-USER-FILES QQNONE,N; DELETE-USER-FILES QQZ,N | TEST:SYMB, QQY1:TEMP, QQY12:TEMP |

So with N, as RONNY, one call deletes every own file whose name the given name abbreviates, the exact name and the
longer one alike (QQY1 took QQY12 too), and prints nothing; MPBZ shows the creates worked and a name that fits
nothing deletes nothing. SYSTEM's QQY and QQZ files of the first part stayed. ndmonlib BUGS M140 holds an earlier
measurement at the prompt as LANE2 where DUFA,N kept DUFAB:DATA; it was not repeated here, so that difference is
open. A first try (`~/lb9-work/pr-MPBX`) typed LOGOUT as the answer to SYSTEM's question and never logged in as
RONNY; MPBX2 logged in but deleted in two calls, which could not tell one rule from the other.

Built in ndmonlib 7be7442 (test test_command_files MPBY/MPBZ, 5 checks failed before).

## 6. INSTALL-UNIQ's own line, `DELETE-USER-FILES !22D,N` (probe MPCA)

The test system (round 15) shows INSTALL-UNIQ, run as SYSTEM, stopping at the 70B line `DELETE-USER-FILES !22D,N`.
`tools/image/nd100-probes/MPCA.MAC` gives that line as SYSTEM (run `~/lb9-work/pr-MPCA`, `session.log`):

```
000001:
ILLEGAL CHARACTER IN PARAMETER
 N 000012 000001 000002 000003
```

CR LF, ILLEGAL CHARACTER IN PARAMETER, CR LF, back at P+1 with A D T X as loaded. Only `!` was measured. The ndmonlib
change (as SYSTEM, a name with `!`: that error) is tested (test_command_files MPCA, failed before), but is held
until other lanes' uncommitted work in ndmonlib is pushed, so the generated catalogue holds only committed work.
