# RT LOADER dialogue on lane 2, raw console bytes (2026-12-06, run 4)

Lane 2: SINTRAN III VSX/500 L on nd100x with its ND-5000, a private copy of `ND5000.IMG`, logged in as
SYSTEM on the console (terminal 1). Run by Claude for the owner with `tools/image/lane2-commands.sh`
(ND_WORK_USER=SYSTEM), the lines in `tools/image/lane2-commands/RTL1.cmds`. No files were put on the
pack and nothing was loaded. No real ND hardware. This adds to
[rt-loading-lane2-2026-12-05.md](rt-loading-lane2-2026-12-05.md) (runs 1 to 3): the same commands with
the bytes kept, read from the emulator's console log (`session.log`), so the framing of each answer
(empty lines, CR LF, where the `*` prompt stands) is known. Used by ndmonlib `mon_rt_loader.c` and its
test `test/unit/test_rt_loader.c`.

## The bytes

Each line below is what the console printed, `\r\n` written out; the echo of a typed line is the line
after `*` (or after a question) up to its `\r\n`. Nothing is left out between `RT-LOADER` and
`WRITE-PROGRAMS`'s list.

```
RT-LOADER\r\n
\r\n
\r\n
REAL TIME LOADER,  SINTRAN III VSX - L\r\n
\r\n
*NEW-SEGMENT 2529,2,,,\r\n
NEW SEGMENT NO:   132\r\n
*NEW-SEGMENT 150,2,,,\r\n
*NEW-SEGMENT,2,,,\r\n
\r\n
THIS COMMAND IS NOT ALLOWED NOW\r\n
*DECLARE-PROGRAM RTXA\r\n
RT-DESCRIPTION ADDRESS: \r\n
*DECLARE-PROGRAM RTXB,\r\n
*CHANGE-RT-DESCRIPTION RTXA,50,150,,,2,,\r\n
\r\n
PARAMETER NO.  3 IS ILLEGAL\r\n
*RELEASE-SEGMENT 777\r\n
\r\n
SEGMENT NOT USED\r\n
*END-LOAD\r\n
\r\n
WARNING;  ALLOCATING AN EMPTY SEGMENT!\r\n
\r\n
WARNING;  ALLOCATING AN EMPTY SEGMENT!\r\n
*CHANGE-RT-DESCRIPTION\r\n
RT-PROGRAM: RTXA\r\n
PRIORITY: 50\r\n
SEGMENT ONE: 150\r\n
SEGMENT TWO: \r\n
START ADDRESS: \r\n
RING: 2\r\n
INITIAL PAGE TABLE: \r\n
ALTERNATIVE PAGE TABLE: \r\n
\r\n
PARAMETER NO.  3 IS ILLEGAL\r\n
*WRITE-PROGRAMS\r\n
OUTPUT FILE: TERMINAL\r\n
\r\n
 DUMMY    12071     0     0\r\n
 STSIN    12117    27     5\r\n
   ... (one line for each of SINTRAN III's own RT programs: RTERR, 1SWAP, ..., XROUT 14411 77 76,
        BAK01 23337 3 1072 ... BAK34, BCH01 ... BCH05, ..., DMASL 15075 131 0)
 RTXB     15151 ??????\r\n
 RTXA     15123 ??????\r\n
\r\n
*LIST-RT-DESCRIPTION\r\n
NO SUCH COMMAND\r\n
*XYZ-NOCOMMAND\r\n
NO SUCH COMMAND\r\n
*EXIT-LOADER\r\n
\r\n
@LIST-RT-DESCRIPTION RTXA\r\n
\r\n
ILLEGAL PARAMETER\r\n
\r\n
@LIST-RT-DESCRIPTION RTXB\r\n
\r\n
ILLEGAL PARAMETER\r\n
\r\n
@ABORT RTXA\r\n
\r\n
ILLEGAL PARAMETER\r\n
\r\n
@LIST-RT-DESCRIPTION NOSUCHRT\r\n
\r\n
ILLEGAL PARAMETER\r\n
\r\n
@
```

## What it shows

- The loader's start text is CR LF CR LF, the title, CR LF CR LF, then `*`. The prompt `*` has no line
  end; the next echo follows it.
- `NEW-SEGMENT 2529,2,,,` gave `NEW SEGMENT NO:   132` (the number six wide); `NEW-SEGMENT 150,2,,,`
  printed nothing. Runs 1 and 3 add: 2530 printed nothing, 132 printed nothing and 132B was used, 134
  printed nothing and LIST-RT-DESCRIPTION showed 134B. So a number of octal digits was taken as typed
  and the one with a 9 in it got a new number; that the 9 is the reason is read from this one case.
- A third NEW-SEGMENT in the same load operation (`NEW-SEGMENT,2,,,`) answered an empty line and
  `THIS COMMAND IS NOT ALLOWED NOW`. Whether 2 was read as the segment or the ring is not shown.
- `DECLARE-PROGRAM RTXA` asked `RT-DESCRIPTION ADDRESS: `; the empty answer printed nothing.
  `DECLARE-PROGRAM RTXB,` asked nothing.
- `CHANGE-RT-DESCRIPTION` with segment one 150 (made by NEW-SEGMENT, nothing loaded on it) answered
  `PARAMETER NO.  3 IS ILLEGAL` (two spaces after `NO.`), both on the line inside the load operation
  and after END-LOAD through the eight questions. Run 1's `NO SUCH RT-PROGRAM NAME` and run 2's
  `THIS COMMAND IS NOT ALLOWED NOW` for CHANGE-RT-DESCRIPTION were not produced here, so their
  framing is still not kept.
- `RELEASE-SEGMENT 777`: empty line, `SEGMENT NOT USED`.
- `END-LOAD` with two segments and nothing loaded: the warning twice, each after an empty line.
- `WRITE-PROGRAMS` to TERMINAL: an empty line, one line a program ` NAME     ADDR  SEG1  SEG2` (name
  in eight, numbers octal, five wide, a space before each), `??????` in place of the two segments for
  a program with none, an empty line at the end. RTXB came before RTXA, though RTXA was declared
  first; the addresses 15123 (RTXA) and 15151 (RTXB) are the same as DEV1A and DEV1B got in run 3.
- Inside the loader, a word that is no loader command: `NO SUCH COMMAND` with no empty line before.
- `EXIT-LOADER`: an empty line, then `@`.
- After EXIT-LOADER, LIST-RT-DESCRIPTION and ABORT of RTXA and RTXB (declared, no segment given)
  answered `ILLEGAL PARAMETER` framed by empty lines, as for a name never declared. Whether they were
  dropped at the exit or are kept and refused for having no segment is not shown.
