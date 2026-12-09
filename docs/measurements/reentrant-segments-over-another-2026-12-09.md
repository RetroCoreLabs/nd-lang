# MON 323B: a reentrant segment over another one (2026-12-09)

Why: in sintranx, seven ND-100 product programs stopped at their second MON 323B with `323B
SegmentOverlay: a reentrant segment over another one is not measured (BUGS.md M45)`:
OEB-FIRE1-A00, PG-MAIN-NO-K66, WP-MAIN-NO-M07, WP-MAIN-NO-M08, BG-PR0-EN-C04, NOTIS-DS-NO-D03
(DS1D, then DSD) and WP-MAIN-N09. This page records what real SINTRAN does when a program puts a
second reentrant segment over itself, what happens to the copies a write made of the first
segment's pages, and what "back" (SegmentNo 0) gives afterwards.

Where: lane 2 = SINTRAN III VSX/500 L on nd100x, a private copy of the base pack `ND5000.IMG`. Run by
Claude for the owner.

## 1. What the sources say

`RP-P2-SEGADM.NPL` SPLRE (071066B) has no branch of its own for RSEGM not 0 and SegmentNo not 0. It
calls XCSEGS first (the program's segments out of its page tables), keeps the old RSEGM (CORSEGM),
writes the swap copy only when SegmentNo and the old RSEGM are both 0 (WSEGX, 071134B), marks the
page-owner table of the old areas for the old segment (STPOTTABLE, 071231B, when ClearFlag is 0),
clears the bitmap bits of the new areas (MBCLBITS), takes the background pages of the new areas off
the background segment (COVERLAP, 071361B), and stores the new RSEGM (071512B). The page faults that
fill the page tables afterwards, and WREENT (the copy a write gets), are not in the NPL sources, so
the effect was measured.

## 2. The measurement (probes MONSO5, MONSO7)

Pack: `ND5000.IMG` with `LOAD-REENTRANT-SEGMENT (SYSTEM)DS-SEG1-D04 DS1D` and
`DUMP-PROGRAM-REENTRANT NOTIS-DS (SYSTEM)NOTIS-DS-NO-D04 DSD` typed as SYSTEM first
(`tools/image/lane2-commands.sh` with `lane2-commands/SEGD.cmds`, ND_WORK_USER=SYSTEM, the two :PROG
files put on (SYSTEM)). `ndtool --segments -v` afterwards: DS1D 132B (56 pages), DSD 133B (110
pages), both LOGAD 000100B, SGSTA 160000B. Then `tools/image/lane2-nd100.sh` with that pack as
ND_BASE_IMAGE, MONSO5 in one boot, MONSO7 followed by MONSO4 in another.

W = 140000B and V = 140001B (page 60B), U = 150000B (page 64B), Y = 100000B (page 40B). The last
column is the list word B0, the segment the step's 323B was given.

```
MONSO5                                  W := 111, Y := 444 first
1N 000111 000000 030701 000444 000000   323B (0, 0, 100B, 0, 0, 1)
3 S 000132 S 000133                     322B DS1D, 322B DSD
4N 144151 050077 054622 000444 000132   323B (DS1D, 60B, 10B, 100B, 0, 0)
5N 000222 050077 054622 000444 000132   W := 222
6N 135007 114536 142065 000444 000133   323B (DSD, 60B, 10B, 100B, 0, 0)
7N 000555 114536 142065 000444 000133   W := 555
8N 144151 050077 054622 000444 000132   323B (DS1D, 60B, 10B, 100B, 0, 0)
9N 000111 000000 030701 044762 000133   323B (DSD, 40B, 10B, 100B, 0, 0)
AN 000111 000000 030701 000444 000000   323B (0, 40B, 10B, 100B, 0, 0)

MONSO7                                  nothing written or read in the areas first
1N
3 S 000132 S 000133
4N 144151 050077 054622 000000 000132
5N 000222 050077 054622 000000 000132
6N 135007 114536 142065 000000 000133
7N 000555 114536 142065 000000 000133
8N 144151 050077 054622 000000 000132
9N 000000 000000 030701 044762 000133
AN 000000 000000 030701 000000 000000
MONSO4 (next program, same boot)
4N 144151 050077 004361
```

`ndtool --export-segment` on the pack: DS1D words 140000B, 140001B, 150000B, 100000B = 144151B,
050077B, 054622B, 032007B; DSD = 135007B, 114536B, 142065B, 044762B.

Read:
- Every 323B came back at P+1.
- DSD over the pages DS1D was over (case 6): the area reads DSD's own words. The 222 the program
  wrote into its copy of DS1D's page 60B is not seen.
- A write into DSD's page (case 7) is kept, as for DS1D (`reentrant-segments-write-2026-12-09.md`).
- DS1D over the same pages again (case 8): DS1D's own words. Neither copy is seen.
- DSD over other pages (case 9): the new area reads DSD (Y = 044762B). Page 60B, in the old area but
  not in the new one, reads the program's swap copy: 111 in MONSO5 (written before the first 323B,
  which wrote the swap copy), 0 in MONSO7. U (page 64B) reads 030701B, the same word it read before
  any segment (MONSO5 case 1).
- Back to 0 (case A): page 40B reads the swap copy again (444, 0).
- The next program (MONSO4) reads DS1D's own 144151B: the segments' pages were not changed.
- Not measured: the page-table entries themselves (only memory words were read), where the old
  copies went, a new area that only partly covers the old one, and a segment over another one with
  no swap copy written first.

## 3. A probe fault on the way

A first version of MONSO5 had its 323B lists (PA, PB) at the end of the program. MAC gave 0
diagnostics, but the STA B0 before each 323B left B0 at 0 (shown by printing B0 after each step),
so every call there was 323B with SegmentNo 0. Those runs are not used. With the lists next to the
code, B0 printed the number stored.

## Used by

ndmonlib `mon_work_323B_SegmentOverlay` (`src/handlers/mon_323B_SegmentOverlay.c`), its test
`test_command_line` (segment_overlay), BUGS.md M45, and the 323B YAML (NDInsight
`Developer/MON/calls` and ndmonlib `metadata/calls`).
