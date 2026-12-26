# Round 64: the 17 "END OF FILE at load" rows

Round 64 ran on sintranx m17 (md5 068ac787e30b45641205aa4c8f1a6fa7). In all 17 rows, `LOAD-BINARY <file>`
printed a blank line, `END OF FILE`, a blank line and `@`. Round 44 counted these rows as "starts", because
that runner had no separate group for them.

Real SINTRAN has been measured for 2 of the 17 rows only. That was lane 2 boot 132, as SYSTEM, on the lane-2
pack (`~/mlow-keep/b132-transcript.txt` in WSL). `LOAD-BINARY ENCOSE0-DUMP` and `LOAD-BINARY ENCOS-SER-B0-B01`
each gave a blank line, `END OF FILE`, a blank line and `@`, the same as sintranx.

For the other 15 rows the verdict below comes from the shape of the file in the round's test root. Only a
lane-2 load of the file itself settles it. "Shape" here means the leading zero bytes before the first byte
that is not zero, and the size. Files with the same shape as the two measured ones are marked as probably the
same. That is a reading of the bytes, not a measurement.

| Row (file:type) | User | Size (bytes) | Zero bytes at the start | Verdict |
|---|---|---|---|---|
| ENCOS-SER-B0-B01:BPUN | UTILITY | 131205 | 63 | **same as real** (boot 132) |
| ENCOSE0-DUMP:BPUN | UTILITY | 41093 | 63 | **same as real** (boot 132) |
| ENCOS-SER-B1-B01:BPUN | UTILITY | 131205 | 63 | same shape as boot 132: probably the same, not measured |
| ENCOS-SER-B2-B01:BPUN | UTILITY | 131205 | 63 | same shape: probably the same, not measured |
| ENCOS-SER-B3-B01:BPUN | UTILITY | 131205 | 63 | same shape: probably the same, not measured |
| XDA0002:BPUN | UTILITY | 82053 | 63 | same shape: probably the same, not measured |
| TCP-SER-B0-D02:BPUN | TCP-IP | 131205 | 63 | same shape: probably the same, not measured |
| TCP-SER-B1-D02:BPUN | TCP-IP | 131205 | 63 | same shape: probably the same, not measured |
| TCP-SER-B2-D02:BPUN | TCP-IP | 131205 | 63 | same shape: probably the same, not measured |
| TCP-SER-B3-D02:BPUN | TCP-IP | 131205 | 63 | same shape: probably the same, not measured |
| DMAC-1915G:BPUN | BPUN-FILES | 57476 | 63 | same shape: probably the same, not measured |
| FS:BPUN | RONNY | 124 | all 124 | **something else**: the whole file is zero bytes; not measured |
| CONFIGURATIO-C08:BPUN | RONNY | 1536 | 127 | **something else**: 127 zero bytes, not 63; not measured |
| RONNY:BPUN | SYSTEM | 88064 | 127 | **something else**: 127 zero bytes, not 63; not measured |
| INSTRUCTION-B:BPUN | BPUN-FILES | 46566 | 2 | **something else**: data starts at byte 2; not measured |
| MEMTOF-2326A:BPUN | BPUN-FILES | 2612 | 2 | **something else**: data starts at byte 2; not measured |
| RTC:BPUN | BPUN-FILES | 2342 | 2 | **something else**: data starts at byte 2; not measured |

Two more things are not checked:

- whether the lane-2 pack's copies of the two measured files are byte for byte the same as the test root's;
- why sintranx's loader prints END OF FILE for each shape (which word it reads, and where it stops).

## To settle the rest

One lane-2 boot that types `LOAD-BINARY` for one file of each unmeasured shape, as the row's user (or as
SYSTEM with the user named), from the same files the test root holds:

- `ENCOS-SER-B1-B01` (63 zero bytes, a second file of the measured shape);
- `FS` (all zero bytes);
- `CONFIGURATIO-C08` (127 zero bytes);
- `RTC` (data at byte 2).

If all four give END OF FILE on real SINTRAN, the 17 rows are the same as real. MON lane low has queued this row
as boot 164 (`tools/image/lane2-commands/MLB164.cmds`).

**Measured (boot 164, real SINTRAN III VSX/500 L, as SYSTEM, MON lane low; transcript read by the core lane):**
LOAD-BINARY of each of the four printed `END OF FILE`, then `@`, and nothing else. After each one, ESCAPE and
WHO-IS-ON showed only `1 SYSTEM` and `670 SYSTEM`, so no program was left running. Transcript in WSL:
`~/mlow-keep/b164-transcript.txt`. So all four shapes (63 leading zero bytes, all zero bytes, 127 zero bytes,
data from byte 2) give END OF FILE on real SINTRAN too, as they do in sintranx, and the 17 END OF FILE rows are
the same as real.

## The rest of the move from 121 to 102 "starts"

Round 44's stored results (`~/ts44-work`) are no longer on disk, so round 44 could not be compared with round 64
row by row. Instead:

- Lane 7's comparison of round 44 with round 60 (test-system-layout-2026-12-13.md, "Round 60 against round 44")
  lists every row that moved.
- A row-by-row comparison of round 60 (`~/ts60-work/res-r60-1.json`, `-2.json`, `-1b.json`) with round 64 shows
  no row entering or leaving "starts". Round 64 has 102 "starts", the same as round 60.

So the move is the round-44-to-60 one: 21 rows left "starts" and 2 came in, 121 - 21 + 2 = 102. Besides the 17 rows
above, these 4 left:

| Row | User | Round 44 | Round 64 | What it does now |
|---|---|---|---|---|
| INSTALL-DS-D:PROG | SYSTEM | starts | stops on a file | It copies DS-XCOM:PROG from `(210691D:F-U)`, gets `DIRECTORY NOT ENTERED` and two `NO SUCH FILE NAME`, then `@`. The floppy directory 210691D is not entered in the test root. Lane 7 traced the move to between rounds 45 and 48. |
| UE-MEMAIN-C03:PROG | USER-ENVIRONMENT | starts | stops on a file | `UE Menu Editor. Error in: Open NDPF file`, `Status code: 46D`, `NO SUCH FILE NAME`, then `Press any key to continue`. |
| STAR-TREK:PROG | GAMES | starts | stops on a file | `NO SUCH FILE NAME` first, then its list of terminal types; the game itself goes on. |
| NC-A06:DOM | SYSTEM | starts | a part not built | `[STOP] MON halt: GetTimeUsed (114B): the host gives no instructions-a-second of this machine's CPU`. |

And these 2 came in:

| Row | User | Round 44 | Round 64 | What it does now |
|---|---|---|---|---|
| PED-ENG-J:BPUN | BPUN-FILES | stops on a file | starts | the PED editor's full screen (`Line: 1-21 Column: 1-80 Region: MAIN`) |
| BM-FILERE-B02:DOM | BACKUP-MANAGER | SINTRAN error | starts | `You have to be logged in as user SYSTEM on the local computer to run this program.`, then `EXIT Backup Manager FileRestore` and `@` |

INSTALL-DS-D is settled already, in the "Round 60 against round 44" part of test-system-layout-2026-12-13.md
(MON lane high): the round never enters floppy 210691D, and lane 2 without the floppy gives the same lines.

### UE-MEMAIN-C03, STAR-TREK and NC-A06: where and why

On disk the stored rounds go back to round 58 only: `~/ts58-work`, `~/ts60-work`, `~/ts62-work` (rounds 61 to 64).
Round 58 already had UE-MEMAIN-C03 and STAR-TREK as "stops on a file", and lane 7 puts both moves at round 57,
from stored results that are now deleted. NC-A06 moved between round 58 ("starts", its `NC:` prompt) and round
60. Round 64's MON logs showed the calls below. They were read from `~/ts62-work/mon-logs/g5897-07/` and
`g5897-02/`, but every round writes the same folder names, so since rounds 65 and 66 those folders hold round
66's logs, not round 64's. Round 64's own logs are no longer kept.

**STAR-TREK (GAMES): same as real, by its own code path.** Call #4, 16B GetTerminalType, returns 135B (type 93).
Call #5, 50B OpenFile `DDB093:VTM`, returns error 56B. Call #6, 64B WarningMessage with 56B, prints `NO SUCH FILE
NAME`. Call #7, 50B OpenFile `DDB999:VTM`, succeeds, and the program goes on to its terminal-type list. The test
root's GAMES holds `DDB999-G02:VTM` and no `DDB093` file of any kind. So the move came with the terminal type
becoming 93 (round 57) and is the program's own fall-back. That a real SINTRAN on a pack with no DDB093 file answers 50B
the same way is a reading, NOT VALIDATED. This exact row has not been run on lane 2. That is lane 7's Question 44 (terminal type 93).

**UE-MEMAIN-C03 (USER-ENVIRONMENT): same as real for this root.** Call #59, 50B OpenFile
`(USER-ENVIRONMENT)UE-ME-EN-C'`, type `NDPF`, returns error 56B. The program prints `UE Menu Editor. Error in: Open
NDPF file`, `Status code: 46D` (56B is 46 in decimal) and `NO SUCH FILE NAME`. The test root's USER-ENVIRONMENT
holds no `UE-ME-EN` file (searched by name in `~/ts62-work/root-src`). The core lane's floppy check of 2026-12-24
found only `UE-ME-EN-C02:NDPF` (floppy 210518C02-EN-01D), and no C03 version on any floppy Ronny has. So 56B is the
right answer for this root. Why round 56 and before printed terminal types first cannot be read now (lane 7: round
56's log was cut). The file belongs to the UE install (Question 68).

**NC-A06 (SYSTEM): not a regression; an honest stop where a made-up 0 used to be.** Round 64's log has two calls:
#1, 11B GetBasicTime, ok; #2, 114B GetTimeUsed, which stops by name: `the host gives no instructions-a-second of
this machine's CPU`. The cause is nd500x 30bd09b (2026-12-23 19:35, "ND-500 CPU time counts for the program's own
session (114B gave sintranx's ND-500 programs 0)"). Before it, 114B answered 0 and the program went on to its `NC:`
prompt (round 58). Since then 114B needs the ND-500's rate (`mon_cpu_rate_set`). nd500x takes the rate from
`cpu-instructions-per-second` in its config and has no default. sintranx sets none, which is sintranx BUGS S28,
"CPU time of ND-500 programs: no rate (owner question)". So the row waits on S28's question to Ronny: where the
ND-500 instructions-a-second figure comes from.
