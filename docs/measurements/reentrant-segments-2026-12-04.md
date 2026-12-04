# Named reentrant segments on lane 2: LOAD-REENTRANT-SEGMENT, DUMP-PROGRAM-REENTRANT, 322B (2026-12-04)

Why: NOTIS-DS-NO-D04 asks MON 322B for the segment `DS1D` and stops with `NO SUCH SEGMENT NAME` in
sintranx (sintranx BUGS S50). The NOTIS-DS installer makes that segment with SINTRAN commands. This
page records what those commands and 322B do on lane 2, so ndmonlib can copy them.

Where: lane 2 = SINTRAN III VSX/500 L on nd100x, the base pack `ND5000.IMG` (only read; every run on a
private copy). Run by Claude for the owner. The NOTIS-DS files are from the ND archive floppies
`210691D04-NO-01D` (NOTIS-DS-NO-D04:PROG) and `210691D04-XX-01D` (DS-SEG1-D04:PROG, DS-SEG2-D04:PROG,
DS-INSTALL-D:XCOM), taken off with `ndtool -x`.

## 1. Where the commands come from

The installer `DS-INSTALL-D:XCOM` (an XCOM macro started by `INSTALL-DS-D:PROG`) writes a mode file
`DS-LOAD-<version>:MODE` with, for an ND-100 install with the database (macro lines 2970-2975, decoded
from the floppy file):

```
@LOAD-REENTRANT-SEGMENT (<DSUSER>)DS-SEG1-<DSVER> DS1D
@LOAD-REENTRANT-SEGMENT (<DSUSER>)DS-SEG2-<DSVER> DS2D
@DUMP-PROGRAM-REENTRANT NOTIS-DS (<DSUSER>)NOTIS-DS-<DSLAN>-<DSVER> DSD
```

Before that it removes old versions with `@DELETE-REENTRANT NOTIS-DS` and, in `@RT-LOADER`,
`CLEAR-SEGMENT DS1D` / `DELETE-SEGMENT-NAME DS1D` (and DS2D, DSD). The manual (ND-60.128.5 SINTRAN III
Reference Manual) gives the forms `@LOAD-REENTRANT-SEGMENT <file name>,<segment name>` and
`@DUMP-PROGRAM-REENTRANT <subsystem>,<program file>[,<segment name>]`, both "Permitted only for user
SYSTEM".

## 2. The commands, as SYSTEM (tools/image/lane2-commands.sh, ND_WORK_USER=SYSTEM)

The three files put on SYSTEM as `DS-SEG1-D04:PROG`, `DS-SEG2-D04:PROG`, `NOTIS-DS-NO-D04:PROG`.

| Typed | What SINTRAN printed |
|---|---|
| `LIST-REENTRANT` | the heading `           START RESTART SEGMENT   NAME`, two lines `        ND-500 STANDARD DOMAIN:    CAT-CAT5-B` and `... NC-A`, then `              0B      1B    130B   BACKUP-SYSTEM-I` |
| `RT-LOADER`, `LIST-FREE-SEGMENTS`, `TERMINAL` (its `OUTPUT FILE:`) | free segments in octal, 8 a line: `32 33 34 132 133 134 135 ...` to `3261` |
| `LOAD-REENTRANT-SEGMENT (SYSTEM)DS-SEG1-D04 DS1D` | nothing (an empty line, then `@`) |
| `LOAD-REENTRANT-SEGMENT (SYSTEM)DS-SEG2-D04 DS2D` | nothing |
| `DUMP-PROGRAM-REENTRANT NOTIS-DS (SYSTEM)NOTIS-DS-NO-D04 DSD` | nothing |
| `LIST-REENTRANT` | as before, and a new last line `              0B      1B    134B   NOTIS-DS` |
| `LIST-FREE-SEGMENTS` again | `32 33 34 135 136 ...`: 132B, 133B and 134B are gone |

`ndtool --segments` on the pack afterwards: `132 DS1D` (56 pages), `133 DS2D` (42), `134 DSD` (110), on
segment file 0. So the names are in the segment table on the disc.

Not known: why 32B, 33B and 34B were listed free and not taken (ndmonlib BUGS M64).

## 3. MON 322B GetSegmentNo with names that exist

Probes `tools/image/nd100-probes/MONSG2.MAC` (the base pack) and `MONSG3.MAC` (on the pack of section 2,
booted again), run with `tools/image/lane2-nd100.sh`. The manual's form: A the address of a list whose
word 0 is the address of the name; D T X loaded as 1111B 2222B 3333B. Printed: case, `N` (P+1) or `S`
(skip), then A D T X after the call.

```
MONSG2                              MONSG3
1 S 000003 001111 002222 003333     1 S 000132 001111 002222 003333
2 S 000006 001111 002222 003333     2 S 000133 001111 002222 003333
3 S 000052 001111 002222 003333     3 S 000134 001111 002222 003333
4 N 177777 001111 002222 003333     4 N 177777 001111 002222 003333
```

| Case | MONSG2 name | MONSG3 name |
|---|---|---|
| 1 | `S3CP` (segment 3) | `DS1D` |
| 2 | `S3FS` (6) | `DS2D` |
| 3 | `S3SAVE` (52B) | `DSD` |
| 4 | `S3CP ` (a blank before the apostrophe) | `ds1d` |

Read: a name a segment has gives the skip return with the number in A; D, T and X stay as loaded. The
name is matched exactly. The NOTIS names were there after a new boot. Names no segment has: P+1 and
A 177777B, as in `moncall-322b-2026-12-04.md`.

## 4. The segments' pages and table words (run again 2026-12-04, same commands)

The three commands of section 2 typed again as SYSTEM on a fresh copy of `ND5000.IMG`
(`tools/image/lane2-commands.sh`, ND_WORK_USER=SYSTEM); then `ndtool --segments -v` and
`ndtool --export-segment DS1D|DS2D|DSD` on the pack. Run by Claude for the owner.

Segment table words (`--segments -v`):

```
 132  DS1D   000000  56  0  8179  8307  5OK  SEGLI 000000 PRESE 000000 LOGAD 000100 FLAG 000121 SGSTA 160000 BPAGL 000000
 133  DS2D   000000  42  0  8235  8363  5OK  ... LOGAD 000100 FLAG 000121 SGSTA 160000
 134  DSD    000000 110  0  8277  8405  5OK  ... LOGAD 000100 FLAG 000121 SGSTA 160000
```

The same LOGAD, FLAG and SGSTA as the reentrant segment 130B (BACKUP-SYSTEM-I) already on the pack.

The words after each bank's last word, up to the end of its page, compared word by word with a script:

| Segment | Bank words | Words after them | What they are |
|---|---|---|---|
| DS1D | 56333 (000000B-156013B) | 1011 | every one = the segment's own word 140000B earlier |
| DS2D (loaded next) | 42678 (000000B-123265B) | 330 | every one = DS1D's word at the same address |
| DSD Bank 1 | 65217 (000000B-177300B) | 319 | every one = the word 140000B earlier |
| DSD Bank 2 (virtual 2000B-133661B, from segment page 101B) | 46002 | 78 | every one = Bank 1's word at (virtual - 2000B) |

Segment page 100B of DSD is all 0. Read: the loader moves a bank through a buffer of 140000B words
(48 pages), each piece from buffer word 0, writes whole pages, and the rest of the last page is what the
buffer still held - from the piece before, or from the load before. Where that buffer is in the RT
LOADER is not carved; the rule is read from these four cases only. What the buffer holds before the
first load after a start is not known.

## 5. MON 323B with DS1D, and back (probe MONSO2)

Probe `tools/image/nd100-probes/MONSO2.MAC`, run with `tools/image/lane2-nd100.sh` and
ND_BASE_IMAGE = the pack of section 4 (DS1D 132B on it; booted again). W = word 140000B (page 60B),
V = word 130000B (page 54B), C = word 000100B (the probe's own code page). Run by Claude for the owner.

```
1N 000111                  W := 111; 323B (0, 0, 100B, 0, 0, 1): P+1; W 111
2 000222 000333            W := 222; V := 333
3S 000132                  322B DS1D: skip, A 132B
4N 144151 000333 000174    323B (132B, 60B, 10B, 100B, 0, 0): P+1; W, V, C
5N 000111 000333 000174    323B (0, 60B, 10B, 100B, 0, 0): P+1; W, V, C
```

Read:
- In the area (page 60B) the program reads DS1D: 144151B is DS1D's word 140000B (from
  `ndtool --export-segment`).
- Outside the areas the program keeps its own words, though DS1D has pages there too: V (page 54B)
  is still 333 and the code page still runs (C 000174B is the probe's word).
- Back to SegmentNo 0, W reads 111: the value from before the first 323B, not the 222 written after
  it. V keeps 333. So the area pages come back from the program's swap copy, written by the first
  323B (SegmentNo 0, RSEGM 0: SPLRE calls WSEGX, `RP-P2-SEGADM.NPL` 071134B); what the program
  wrote into them after that copy is gone. The page fault that brings them back is not carved.

## Used by

ndmonlib `mon_segments.h` / `mon_segments.c`, the rows LOAD-REENTRANT-SEGMENT, DUMP-PROGRAM-REENTRANT and
LIST-REENTRANT in `mon_command_line.c`, `mon_322B_GetSegmentNo.c`, the 322B YAML (NDInsight and ndmonlib
copies), ndmonlib BUGS M63 and M64; sintranx `src/docs/plan-reentrant-segments.md`.
