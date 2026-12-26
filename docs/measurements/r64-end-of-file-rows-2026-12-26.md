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

Why each of the 4 moved, and in which round, is not measured here. For INSTALL-DS-D only the round is known (lane
7). Whether real SINTRAN gives the same `NO SUCH FILE NAME` in UE-MEMAIN-C03 and STAR-TREK on the same files has
not been checked by the core lane.
