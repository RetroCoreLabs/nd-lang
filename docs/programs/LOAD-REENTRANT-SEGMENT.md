# LOAD-REENTRANT-SEGMENT - load a :PROG into a named segment (command)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Source of the real results:** lane 2, nd-lang `docs/measurements/reentrant-segments-2026-12-04.md`, and boots
189, 190 and 209. The manual tests are 131 and 139.

**What it does:** loads a program file into a free segment and gives the segment a name, so a program can find it
with MON 322B. The manual (ND-60.128.5) gives `@LOAD-REENTRANT-SEGMENT <file name>,<segment name>`, permitted only
for user SYSTEM. The NOTIS-DS installer uses it.

## Questions and answers on real SINTRAN III

| Typed | Real SINTRAN III printed |
|---|---|
| `LOAD-REENTRANT-SEGMENT (SYSTEM)DS-SEG1-D04 DS1D` | an empty line, `@`; afterwards `ndtool --segments` lists `132 DS1D` (56 pages) |
| `LOAD-REENTRANT-SEGMENT (SYSTEM)DS-SEG2-D04 DS2D` | an empty line, `@`; segment 133B DS2D (42 pages) |
| RT-LOADER `LIST-FREE-SEGMENTS` afterwards | 132B, 133B and 134B gone from the list |

## More cases on real SINTRAN III (boots 189 and 190, base8)

Boot 189 as SYSTEM, in this order in one boot; boot 190 as the user LANE2. Read from the boot transcripts.

| Typed | Real SINTRAN III printed |
|---|---|
| `LOAD-REENTRANT-SEGMENT (SYSTEM)LRA:BPUN LRSA` (a :BPUN) | `ERROR IN HEADER BLOCK OF PROG-FILE`, then `ERROR DETECTED BY RT-LOADER IN BUILDING SEGMENT` |
| `LOAD-REENTRANT-SEGMENT (SYSTEM)LRA LRSB` (LRA exists only as :BPUN) | `NO SUCH FILE NAME` |
| `LOAD-REENTRANT-SEGMENT (SYSTEM)LRP LRSC` (a :PROG) | an empty line, `@` |
| the same line again | `SEGMENT NAME ALREADY DEFINED`, then `ERROR DETECTED BY RT-LOADER IN BUILDING SEGMENT` |
| `LOAD-REENTRANT-SEGMENT (SYSTEM)NOSUCHQQ LRSD` | `NO SUCH FILE NAME` |
| `LOAD-REENTRANT-SEGMENT (SYSTEM)LRP` (no segment name) | `SEGMENT NAME: ` (the answer typed in the boot was wrong, so only the question is measured) |
| `LOAD-REENTRANT-SEGMENT (SYSTEM)LRP ABCDEFGHIJKLMNOPQ` (17 characters) | `ILLEGAL SEGMENT NAME` |
| `LOAD-REENTRANT-SEGMENT (SYSTEM)LRP LRSF X` (three parameters) | an empty line, `@`; what the third parameter does is not known |
| `LIST-REENTRANT` afterwards | the segments loaded are not listed (LIST-REENTRANT lists subsystems) |
| as LANE2: a :PROG or a :BPUN | `PROTECTED COMMAND` |

## The two dialogue forms on real SINTRAN III (boot 209, base8)

As SYSTEM. `(SYSTEM)LRP:PROG` is a copy of the test root's `CLEAR-DEVICE:PROG` (md5 8b60f52082ce1fa123329e9650a429bb,
12288 bytes, 6 pages). Read from the boot transcript in full.

```
@LOAD-REENTRANT-SEGMENT (SYSTEM)LRP
SEGMENT NAME: LRSI

@LOAD-REENTRANT-SEGMENT
FILE NAME:(SYSTEM)LRP
SEGMENT NAME: LRSJ

@LIST-SEGMENT LRSI

FIRST PAGE:       110B LENGTH:          7B
SEGMENT FILE:       0B MASS. ADR:   17763B
WPM RPM FPM
DEMAND REE-SUB OK

@LIST-SEGMENT LRSJ

FIRST PAGE:       110B LENGTH:          7B
SEGMENT FILE:       0B MASS. ADR:   17772B
WPM RPM FPM
DEMAND REE-SUB OK

@
```

- `FILE NAME:` has no space after the colon; `SEGMENT NAME: ` has one.
- LIST-REENTRANT afterwards shows the same three lines as before (CAT-CAT5-B, NC-A, BACKUP-SYSTEM-I): the two
  segments are not listed there. [LIST-SEGMENT](LIST-SEGMENT.md) shows them.
- The disc file SEGFIL0:DATA grew from 16750592 to 16779264 bytes in the run (the boot's file lists).

## In sintranx (build m23)

The same typing as boot 209:

| Typed | sintranx printed |
|---|---|
| `LOAD-REENTRANT-SEGMENT (SYSTEM)LRP` | `LOAD-REENTRANT-SEGMENT: not done: LOAD-REENTRANT-SEGMENT without its file or segment name (not measured)`, `@` |
| `LOAD-REENTRANT-SEGMENT` | the same stop line, `@` |

Both forms stop by name: sintranx has no SINTRAN segment table and no segment file to take page and disc addresses
from. Because the command ends at `@` and asks nothing, the answers typed next (`LRSI`, `(SYSTEM)LRP`, `LRSJ`) are
taken as new commands; `(SYSTEM)LRP` then starts the program itself (CLEAR-DEVICE asks `DEVICE NUMBER : `). What
sintranx should do is plan question Q127.

## In sintranx (build m19)

| Typed | sintranx printed |
|---|---|
| `LOAD-REENTRANT-SEGMENT (NOTIS)DS-SEG1-D04 DS1D` | `LOAD-REENTRANT-SEGMENT: not done: LOAD-REENTRANT-SEGMENT to segment name DS1D, which a segment has (not measured)`: the test root already has a segment DS1D |

## Open

- sintranx stops by name where real SINTRAN III answers `SEGMENT NAME ALREADY DEFINED` (the table above); the
  other cases of boots 189 and 190 were not run on sintranx yet.
- Why 32B, 33B and 34B were listed free and not taken: ndmonlib BUGS M64.
