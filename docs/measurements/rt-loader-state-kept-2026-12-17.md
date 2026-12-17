# Keeping the RT loader's segments and RT programs between sintranx starts (MON lane 2, 2026-12-17)

Design note only; nothing is built. The decision is question 27 on the plan page
(`test-system-layout-2026-12-13.md`, "Questions for Ronny"). ndmonlib BUGS.md M158.

## What happens today

- On the copy of the test root, `MODE (NOTIS)DS-LOAD-SW-D04:MODE,,,` ran to its end. In the next sintranx start
  `LIST-RT-DESCRIPTION DSDS` gave ILLEGAL PARAMETER: the RT program DSDS and its segments DSDSSEG and DSDDSEG
  were gone. The same happened in the owner's root after the install of 2026-12-17.
- ndmonlib has two separate stores (read in the code, 2026-12-17):
  - The reentrant segments made by LOAD-REENTRANT-SEGMENT and the DUMP-...-REENTRANT commands are kept on the
    host: `SEGMENTS.JSON` in the SINTRAN root (names, numbers, pages, start addresses) and the words in
    `SEGMENTS/<number>.SEG` (`src/support/mon_segments.c`). These stay between starts.
  - What the RT LOADER builds (NEW-SEGMENT, READ-BINARY, DECLARE-PROGRAM, CHANGE-RT-DESCRIPTION) is a table in
    memory only (`MonRtTable` in `include/ndmon/mon_rt.h`, `src/support/mon_rt.c`): the RT programs with their
    descriptions and the loader's segments with their words. It is lost when sintranx stops.

## Where real SINTRAN keeps them

From the RT LOADER manual (ND-60.051.8, NDInsight `Reference-Manuals/ND-60.051.8 EN SINTRAN III - Real Time
Loader.md`):

- "All segments are kept on contiguous mass storage files ... called segment files ... SEGFILE0:DATA,
  SEGFILE1:DATA, etc." (section on segments).
- "User RT must be defined as a friend of user SYSTEM to be allowed write access to the segment files and the
  RTFIL file." (starting the RT LOADER).
- END-LOAD: "The segment will be moved from the scratch file to the segment file. The segment table, the RTFIL
  table, and the RT description table will be updated."

So on a real machine the segments are on disc (the MASS ADDR. column of WRITE-SEGMENT is the page in the segment
file), and the loader writes its tables to the RTFIL file. That an RT description declared on lane 2 is still
there after SINTRAN is started again was NOT measured (it needs a lane-2 run that restarts the machine).

## Options

1. **(Recommended) A file of its own under the root's `SINTRANX` folder**, for example
   `SINTRANX/rt-loader.json` for the RT programs and segment table, and the segment words in `SEGMENTS/` as the
   reentrant segments already are. ndmonlib writes it when END-LOAD and EXIT change something and reads it at
   start. Small; matches how SEGMENTS.JSON already works; the root stays readable. The MASS ADDR. column stays
   ndmonlib's own number, not a real segment-file page.
2. **Put it into SEGMENTS.JSON.** One file for all segments. Mixes two kinds of entries in a file other code and
   tools already read; a change of its format touches them all.
3. **Real SINTRAN files**: `SEGFILE0:DATA` and an RTFIL file in the root's SYSTEM, laid out as SINTRAN lays them
   out. Most faithful (programs that read those files would see the real thing), but the layout must first be
   carved from the SINTRAN source, and it is much larger work.
4. **Keep it as now.** Every sintranx start must run the load files again (DS-LOAD-SW-D04 and the like) before
   DS-BACKUP and similar programs can find their RT programs.
