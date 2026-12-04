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

## Used by

ndmonlib `mon_segments.h` / `mon_segments.c`, the rows LOAD-REENTRANT-SEGMENT, DUMP-PROGRAM-REENTRANT and
LIST-REENTRANT in `mon_command_line.c`, `mon_322B_GetSegmentNo.c`, the 322B YAML (NDInsight and ndmonlib
copies), ndmonlib BUGS M63 and M64; sintranx `src/docs/plan-reentrant-segments.md`.
