# A word at @ that names a reentrant subsystem (2026-12-09)

Why: in sintranx, typing the name of a reentrant subsystem at @ did not start it: FILE-RESTORE-A and BATCH-PG gave
NO SUCH FILE NAME, NOTIS-DS gave AMBIGUOUS FILE NAME. The S3CP carve (NDInsight
`tools/sintran-segment-carver/versions/L-VSX-500/re/command-processor/ITEM6-PROGRAM-START-RECOVER.md`) shows that
RECOVER 070134B looks a word up in the reentrant subsystem table (044002B) before it opens a file.

Where: lane 2 = SINTRAN III VSX/500 L on nd100x, a private copy of the base pack `ND5000.IMG`. Run by Claude for the
owner with `tools/image/lane2-commands.sh` and `lane2-commands/RSS.cmds`, ND_WORK_USER=SYSTEM. Put on (SYSTEM) from the
sintranx test root: the :PROG files of `PRODS.cmds`, NOTIS-DS-NO-D03 (so the file name NOTIS-DS alone is ambiguous,
as in the root), and a copy of OEB-FIRE1-A00 as `(SYSTEM)BATCH-PG:PROG`.

## 1. The table after the install lines (LIST-REENTRANT)

```
           START RESTART SEGMENT   NAME
        ND-500 STANDARD DOMAIN:    CAT-CAT5-B
        ND-500 STANDARD DOMAIN:    NC-A
              0B      1B    130B   BACKUP-SYSTEM-I
              0B      1B    132B   NOTIS-WP-NO-M
              0B      1B    133B   FILE-RESTORE-A
              0B      1B    135B   BATCH-PG
              0B      1B    146B   NOTIS-DS
```

BACKUP-SYSTEM-I was on the base pack already.

## 2. What was typed and what SINTRAN did

| Typed | Screen | Read |
|---|---|---|
| `NOTIS` | empty line, `AMBIGUOUS SUBSYSTEM`, empty line, `@` | shortens NOTIS-DS and NOTIS-WP-NO-M: 343B, no file opened |
| `XYZZY-QQ` | `"XYZZY-QQ"`, `NO SUCH FILE NAME`, empty line | no subsystem: the file path |
| `NOTIS-DS` | two empty lines, `Error occured when trying to communicate with UE server: 16962` | the subsystem runs (the same text as NOTIS-DS-NO-D04 started as a file, `reentrant-segments-write-2026-12-09.md` section 5); the file name NOTIS-DS, ambiguous, is not looked at |
| `NOTIS-D` | the same as NOTIS-DS | a shortening of one subsystem name starts it |
| `BATCH-PG` | `PG:NTXWP-PARAM:NTXP - PG:`, ` - STACK OVERFLOW AT 065362B` | the subsystem (PG-BATCH-1-K66's text), not the file BATCH-PG:PROG (a copy of OEB-FIRE1-A00, which asks for the terminal type) |
| `(SYSTEM)BATCH-PG` | `Terminal type 000 is unknown.` ... `What is your terminal type?` | a name starting with `(` is a file name only: the file runs |
| `FILE-RESTORE-A` | `Terminal type 000 is unknown.` ... | the subsystem (OEB-FIRE1-A00's text) |
| `FILE-R` | the same | a shortening, part by part |
| `NOTIS-WP-NO-M` | `NOTIS-WP-NO-M:ERR mangler - NOTIS-WP avslutter`, `NO SUCH FILE NAME`, `Ingen }pen kladdefil - NOTIS-WP avslutter`, `NO SUCH FILE NAME`, `NO ROUTINEERROR HANDLER, ERRETURN=011035B` | the subsystem (WP-MAIN-NO-M08's text) |
| `N-W` | the same | a shortening of two parts |

ESCAPE after each program gave `@` (after a terminal-type question: `USER BREAK AT  167177B`). All as SYSTEM; the
class check (045503B against the user's class) was not measured for another user.

## 3. The order, against the carve

All of section 2 fits RECOVER as carved: the reentrant table first with ABLOO (the command name rule: parts at `-`,
first exact wins, two shortenings ambiguous), 343B for an ambiguous name without a file open, the file path for no
match or a name starting with `(`. The start itself (070213B and the resident routines 021140B and 014164B) is not
carved; what it does on the screen is what the subsystem's program prints.

## 4. WPNOM made first after the boot: the loader's buffer

`DUMP-PROGRAM-REENTRANT NOTIS-WP-NO-M (SYSTEM)WP-MAIN-NO-M08 WPNOM` was the first line after the boot (empty line, @).
WP-MAIN-NO-M08: Bank 1 0-033752B, Bank 2 040000B-140535B. `ndtool --segments -v`: 132 WPNOM, 113 pages, LOGAD
000100, SGSTA 160000. `ndtool --export-segment WPNOM`, compared word by word:

- Bank 1 at word 0 and Bank 2 at 100B pages + 040000B: equal to the file, every word;
- the 21 words after Bank 1 (033753B-033777B) and the 162 after Bank 2 to its page end: all 0. No load had set those
  buffer words since the boot;
- after Bank 1 to page 77B, and Bank 2's pages below 040000B: 0.

With WPPRMM (`reentrant-segments-short-bank1-2026-12-09.md`) this is the second first-load-after-boot case where the
buffer words no load had set were 0.

Why the sintranx test root had no WPNOM: the root's install list types this line first after sintranx starts, and
ndmonlib stopped on it ("the loader's buffer word 33753B before any load since the start ... not known"). ndmonlib now
starts the buffer as 0, from these two cases.

## 5. The start: registers, start and restart words, another user (RSR.cmds)

Run by Claude for the owner on lane 2: `tools/image/lane2-nd100.sh` built probe `nd100-probes/REGSA.MAC` (it prints
X T A D L B as it was started, in octal, then sets X 11 T 22 D 33 A 44 B 55 and ends with MON 0) into PREGSA:PROG,
header start 0B, restart 0B, Bank 1 0-130B, one bank. Then `lane2-commands.sh` with `lane2-commands/RSR.cmds`,
ND_WORK_USER=SYSTEM, PREGSA:PROG put on (SYSTEM). The carve of the same path: NDInsight
`tools/sintran-segment-carver/versions/L-VSX-500/re/command-processor/REENTRANT-START/README.md`.

| Typed | Printed |
|---|---|
| `DUMP-PROGRAM-REENTRANT REGSUB (SYSTEM)PREGSA REGSG` | empty line, `@` |
| `LIST-REENTRANT` | `0B      0B    132B   REGSUB` (BACKUP-SYSTEM-I above it with 0B 1B) |
| `REGSUB` (the first program after the dump) | `001130 000001 000001 000000 001133 000560` |
| `PREGSA` | `000011 000022 000044 000033 000064 000055` |
| `REGSUB` | `000011 000022 000044 000033 000064 000055` |
| `REGSUB ABC,DEF` | the same |
| `PREGSA ABC,DEF` | the same |
| LOGOUT, log in as RONNY, `REGSUB` | `000042 000001 000000 026125 027034 144200` |
| `REGS` (as RONNY) | `000011 000022 000044 000033 000064 000055` |
| `(SYSTEM)PREGSA` (as RONNY) | the same |

Read:

- DUMP-PROGRAM-REENTRANT takes START and RESTART from the :PROG header: REGSUB's header restart 0B is listed 0B. The
  products (WP-MAIN-NO-M08, OEB-FIRE1-A00, PG-BATCH-1-K66, NOTIS-DS-NO-D04) all have header 0B 1B, listed 0B 1B.
- A subsystem and a :PROG file start with the same registers: what the program before left (REGSA's own end values
  after the first run). Neither start sets a register of its own. The first run after the dump and the first after
  RONNY's log in got values nobody here set. The text after the name changes nothing at the start.
- As RONNY the subsystem starts (whole name and shortening): the class word of a subsystem DUMP-PROGRAM-REENTRANT
  made lets a user who is not SYSTEM start it.
- Also seen in `lane2-nd100.sh`'s own run of PREGSA (the first program after BRF-LINKER-C01): `027514 000001 000000
  003777 027515 002602`, again the registers left by the program before. nd100x's :PROG loader starts with all
  registers 0.

## 6. MON 323B from a program started as a subsystem (SSS, SST, SSU, RSSR)

Why: in sintranx NOTIS-DS, FILE-RESTORE-A and BATCH-PG started from their segments and each stopped at its first
MON 323B SegmentOverlay. sintranx's MON log (a copy of the test root, as SYSTEM):
MON 27B first, then 323B from P 000303B with SegmentNo = the subsystem's own segment (NOTIS-DS 171B,
FILE-RESTORE-A 176B, BATCH-PG 200B). NOTIS-DS's list, read in its log: area 1 (0, 100B), area 2 (101B, 55B), clear
flag 1, page 100B left out; the areas of the other two were not read.

The carve has no 323B worker for L (no `re/mon-analysis/323B-*`). SPLRE in the J source (NDInsight
`SINTRAN/NPL-SOURCE/NPL/RP-P2-SEGADM.NPL`, 071066B) saves RSEGM as CORSEGM, takes the background pages of the new
areas off the background segment and ends with `D0=:RTREF.RSEGM` (the whole word); REENT (MON 167,
`NPL-SOURCE-2/NPL-CLEAN/12-EX-MRES-SINA.NPL` 36.8) sets only RSEGM's low byte. What that means for the pages
was measured, not read.

Where: lane 2, run by Claude for the owner. `lane2-commands.sh` with `SEGD.cmds` (DS1D, DSD) made the pack;
`lane2-nd100.sh` built the probes on it with the real MAC and BRF-LINKER (0 diagnostics); then `lane2-commands.sh`
with `SST.cmds` (probe MONST) and `SSU.cmds` (MONSU), ND_WORK_USER=SYSTEM. Each probe is one page (Bank 1 0-305B
or less); DUMP-PROGRAM-REENTRANT listed MONSTSUB and MONSUSUB with `0B 0B 134B`. Columns: case, N (P+1) or S
(skip) of the last 323B, Q (a word of page 0, written by the program), C (the word at START, code), W (140000B,
page 60B), Y (100000B, page 40B), B0 (the call's first word, the segment number once set).

MONST, 323B (STG, 0, 100B, 101B, 55B, 1), the products' call:

| Case | Subsystem MONSTSUB | File PMONST |
|---|---|---|
| 1: Q := 111 | `1- 000111 170511 000000 000000 000000` | `1- 000111 170511 167224 054161 000000` |
| 322B STG | ` S 000134` | ` S 000134` |
| 3: 323B | `3N 000000 170511 167224 054161 000000` | `3N 000000 170511 167224 054161 000000` |
| 4: Q := 333 | `4N 000333 170511 167224 054161 000000` | `4N 000333 170511 167224 054161 000000` |
| 5: 323B again | `5N 000333 170511 167224 054161 000000` | `5N 000333 170511 167224 054161 000000` |

MONSU, 323B (SUG, 1, 1, 0, 0, 1): page 0, the code page, outside the areas:

| Case | Subsystem MONSUSUB | File PMONSU |
|---|---|---|
| 1 | `1- 000111 170511 000000 000000 000000` | the same |
| 322B SUG | ` S 000134` | the same |
| 3: 323B | `3N 000111 170511 000000 000000 000134` | the same |
| 4 | `4N 000333 170511 000000 000000 000134` | the same |
| 5: 323B again | `5N 000333 170511 000000 000000 000134` | the same |

Read:

- The products' call returns P+1. Page 0, in area 1, reads the segment's words afterwards: Q and B0, written by
  the program before the call (its own copy of the page, WREENT), read 0 again. The code word is unchanged.
- The same segment again over the same areas keeps the copy written after the first call (Q 333), as a subsystem
  and as a file.
- A segment page outside the areas (page 0 in MONSU) keeps the program's own copy: Q 111 and B0 134B were still
  there and the program ran on in that page. A segment page outside the areas that the program had NOT written was
  not measured.
- Area pages past the segment's one page (40B, 60B): as a file they read 167224B, 054161B before and after the call;
  as a subsystem 0 before and 167224B, 054161B after. No one in the run wrote those words.
- An earlier probe, MONSS (SSS.cmds), called 323B through a subroutine whose return address it had stored in page
  0 before the call: after the call it went back to START, over and over, until ESCAPE (`USER BREAK AT   41664B`).
  This is what dropping the copy of page 0 does to such a program.

RSS as RONNY: every DUMP-PROGRAM-REENTRANT and LOAD-REENTRANT-SEGMENT line gave `PROTECTED COMMAND`, so no
subsystem was made. RSSR (the same lines as SYSTEM, then LOGOUT, RONNY) gave for RONNY what SYSTEM got in section 2:

| Typed as RONNY | Screen |
|---|---|
| `NOTIS-DS` | `Error occured when trying to communicate with UE server: 16962` |
| `FILE-RESTORE-A` | `Terminal type 000 is unknown.`, the list of terminal types, `What is your terminal type?`; ESCAPE: `USER BREAK AT  167177B` |
| `BATCH-PG` | `PG:NTXWP-PARAM:NTXP - PG:`, ` - STACK OVERFLOW AT 065362B` |

### In sintranx after ndmonlib 56a842c

sintranx 07c7c05 built with `make NDMONLIB=~/repos/ndmonlib BUILD_DIR=...` on a copy of the test root, MCP port
5893, the three typed as SYSTEM and, after LOGOUT and log-in, as RONNY (the same for both):

| Typed | Screen |
|---|---|
| `NOTIS-DS` | first 323B done; stops later at `323B SegmentOverlay: back from a reentrant segment with no swap copy written before it (not measured; BUGS.md M45)`, P=000303 |
| `FILE-RESTORE-A` | `323B SegmentOverlay 176 from a reentrant subsystem: page 51 of the segment, outside the areas and not written by the program, is not measured (BUGS.md M99)` |
| `BATCH-PG` | `323B SegmentOverlay 200 from a reentrant subsystem: page 11 of the segment, outside the areas and not written by the program, is not measured (BUGS.md M99)` |

None reaches the lane-2 screen yet. Before the change all three stopped with
`323B SegmentOverlay <n> from a program started as reentrant subsystem segment <n>: not measured (BUGS.md M99)`.

## 7. Five-page probes: a page outside the areas, back to 0, another segment, other areas (MONSV, MONSW, MONSX)

Why: after ndmonlib 56a842c sintranx stopped NOTIS-DS at its later 323B (back from a reentrant segment with no swap copy
written, BUGS M45) and FILE-RESTORE-A and BATCH-PG at the first 323B (a segment page outside the areas not written by
the program, BUGS M99). The full parameter lists, read in sintranx's MON log (`--mon-log`, sintranx 71ac9ad with
ndmonlib main 91c9ccc, a copy of the test root, as SYSTEM; all from P 000303B):

| Program | 323B (segment, area 1 first, pages, area 2 first, pages, clear flag) | Segment pages |
|---|---|---|
| NOTIS-DS, first | (171B DSD, 0, 100B, 101B, 55B, 1) | 110 (156B) |
| NOTIS-DS, after 322B DS1D | (167B DS1D, 0, 70B, 100B, 0, 0) | 56 (70B) |
| FILE-RESTORE-A | (176B FIRMAI, 0, 51B, 126B, 46B, 1) | 124 (174B): pages 51B-125B outside the areas |
| BATCH-PG | (200B PGBATC1, 0, 11B, 111B, 26B, 1) | 95 (137B): pages 11B-110B outside the areas |

Where: lane 2, run by Claude for the owner, on a private pack copy (no telnet port). `lane2-commands.sh` with
`SEGD.cmds` made DS1D (132B) and DSD (133B) as SYSTEM; `lane2-nd100.sh` built `nd100-probes/MONSV.MAC`, `MONSW.MAC`,
`MONSX.MAC` on that pack with the real MAC and BRF-LINKER (0 diagnostics each); `lane2-commands.sh` with `SSV.cmds`
(ND_WORK_USER=SYSTEM) made them subsystems with DUMP-PROGRAM-REENTRANT (MONSVSUB 134B, MONSWSUB 135B, MONSXSUB 136B,
LIST-REENTRANT `0B 0B`) and ran each as subsystem and as the file. Each probe has five pages: its code in page 0, which
no area covers (no return address is kept in a page a call replaces), and the words 51001B-51004B at the start of
pages 1-4. Before any 323B it writes Q (page 0) := 111 and page 3 := 333 (its own copy, WREENT). Columns: case, N (P+1)
of the last 323B, Q, the words at 2000B, 4000B, 6000B, 10000B (pages 1-4), the call's segment word.

MONSV, its own segment SVG:

| Case | Subsystem MONSVSUB | File PMONSV |
|---|---|---|
| 0: before | `0- 000111 051001 051002 000333 051004 000000`, 322B ` S 000134` | the same |
| 2: 323B (SVG, 1, 1, 4, 1, 1) | `2N 000111 051001 044602 000333 051004 000134` | `2N 000111 051001 051002 000333 051004 000134` |
| 3: page 2 := 222 | `3N 000111 051001 000222 000333 051004 000134` | the same |
| 4: 323B (SVG, 2, 1, 4, 1, 1) | `4N 000111 011546 051002 000333 051004 000134` | the same |
| 5: 323B (SVG, 1, 1, 4, 1, 1) | `5N 000111 051001 044602 000333 051004 000134` | the same |

MONSW, its own segment SWG, then back to 0:

| Case | Subsystem MONSWSUB | File PMONSW |
|---|---|---|
| 2: 323B (SWG, 1, 1, 4, 1, 1) | `2N 000111 051001 044602 000333 051004 000135` | `2N 000111 051001 051002 000333 051004 000135` |
| 3: page 1 := 111 | `3N 000111 000111 044602 000333 051004 000135` | `3N 000111 000111 051002 000333 051004 000135` |
| 4: 323B (0, 1, 1, 4, 1, 1) | `4N 000111 000111 044602 000333 050055 000135` | `4N 000111 000111 051002 000333 050055 000135` |
| 5: page 4 := 555 | `5N 000111 000111 044602 000333 000555 000135` | `5N 000111 000111 051002 000333 000555 000135` |
| 6: 323B (SWG, 1, 1, 4, 1, 1) | `6N 000111 051001 044602 000333 051004 000135` | `6N 000111 051001 051002 000333 051004 000135` |

MONSX, its own segment SXG, then DS1D (322B ` S 000136 S 000132`), then back to 0:

| Case | Subsystem MONSXSUB | File PMONSX |
|---|---|---|
| 2: 323B (SXG, 1, 1, 4, 1, 1) | `2N 000111 051001 044602 000333 051004 000136` | `2N 000111 051001 051002 000333 051004 000136` |
| 3: page 1 := 111 | `3N 000111 000111 044602 000333 051004 000136` | `3N 000111 000111 051002 000333 051004 000136` |
| 4: 323B (DS1D, 2, 2, 100B, 0, 0) | `4N 000111 000111 142600 124002 050055 000136` | the same |
| 5: 323B (0, 2, 2, 100B, 0, 0) | `5N 000111 000111 044602 172761 050055 000136` | the same |

Read:

- (a) A segment page outside the first call's areas that the subsystem has not written (page 2, MONSV case 2) does not
  keep the segment's word: it read 044602B, a word no one in the run wrote. The page stayed usable: 222 written there
  read back (case 3). As a file the same page kept the file's word 051002B (it was never in an area).
- (b) Back to 0 with no swap copy written (MONSW case 4, MONSX case 5): area pages the program had its own copy of kept
  it (page 1: 111); the others read words no one wrote (page 4: 050055B; pages 2 and 3: 044602B, 172761B). Subsystem and
  file the same. The segment again after it (MONSW case 6) gave the segment's words over pages 1 and 4; the copies
  written there (111, 555) were gone.
- (c) Another segment after its own (MONSX case 4, as NOTIS-DS does): the new area pages read DS1D's words (the 333 of
  page 3 gone); the old area page outside the new areas read a word no one wrote (page 4: 050055B), the page with the
  program's own copy kept it (page 1: 111).
- (d) The same segment over other areas (MONSV cases 4, 5): the page leaving the areas read a word no one wrote (page 1:
  011546B; page 2 in case 5: 044602B), the page coming in read the segment's word (page 2: 051002B, the 222 gone), the
  page in both areas the segment's (page 4).
- The words no one wrote were the same for a page in every program and both ways of running (page 1 011546B, page 2
  044602B, page 3 172761B, page 4 050055B). Where they come from was not measured; a page's swap copy that was never
  written is a guess, not checked.

Built in ndmonlib 377dab6 (BUGS M45, M99): such a page's entry is "not in memory" (WPM, RPM and FPM 0, ND-110
Functional Description chapter 3 page 89), so the program stops on a page fault only if it touches the page; a segment
page outside a subsystem's first areas that it has not written, an area page past the segment's pages, back to 0 and a
segment over another one with no swap copy written, and the same segment over other areas (done as a segment over
another one). Still stopped by name: a subsystem's first 323B with another segment than its own; the same segment over
other areas with a page in both that the program has its own copy of (not measured). Tests: `test_command_line`
subsystem_swap_unwritten and three changed checks (12 failed before, 0 after).

### In sintranx after ndmonlib 377dab6

sintranx 71ac9ad built with `make NDMONLIB=~/repos/ndmonlib BUILD_DIR=...`, a fresh copy of the test root each time,
MCP port 5893, typed as SYSTEM:

| Typed | Before (ndmonlib 91c9ccc) | After (ndmonlib 377dab6) | Lane 2 (section 2, 6) |
|---|---|---|---|
| `NOTIS-DS` | stop: 323B back from a reentrant segment with no swap copy written (M45), P=000303 | `Error occured when trying to communicate with UE server: 16962` | the same line |
| `FILE-RESTORE-A` | stop: 323B 176 page 51 outside the areas not written (M99) | `QPL10\PL20\PL30\PL40\`, then ` - STACK OVERFLOW AT 071354B` | `Terminal type 000 is unknown.`, the list of terminal types |
| `BATCH-PG` | stop: 323B 200 page 11 outside the areas not written (M99) | ` - STACK OVERFLOW AT 002511B` | `PG:NTXWP-PARAM:NTXP - PG:`, ` - STACK OVERFLOW AT 065362B` |
| `WP-PRINT-N09` | not run since row 13's older stop went | stop: `200B XMSGFunction: XROUT: XSCRS client without parameter 2 and parameter 3 = 1: not measured`, P=122060 | not run |
| `BG-UI0-EN-C04` | not run | the menu line `BG: Create Work-area Archive Services` drawn again and again (64 KB in 4 s), no key typed | not run |
| `NOTIS-ID-B06N` | not run | the NOTIS-ID information page, then `UE-ERMSG-SW-C:ERR filen saknas f\|r angivet spr}k!!!` and @ | not run |
| `DRAW0-B04` | not run | `QPL10\PL20\PL30\PL40\`, `NO SUCH FILE NAME` | not run |

FILE-RESTORE-A and BATCH-PG now go past every 323B and part from lane 2 later; why was not looked into here. The four
file programs were not run on lane 2 in this round, so their lines are not compared.

## 8. Back to its own segment after another one (MONSY), and the six programs on lane 2

Why: after ndmonlib 377dab6, FILE-RESTORE-A and BATCH-PG ended in sintranx with `STACK OVERFLOW AT 071354B` and
`002511B`, and four file programs had not been run on lane 2 (section 7, last table).

Where: lane 2, run by Claude for the owner, private pack copies, no telnet port, as SYSTEM. sintranx 9b8020f built
with `make NDMONLIB=~/repos/ndmonlib BUILD_DIR=...` (headless, MCP port 5910, a fresh copy of the test root each run,
`--mon-log`).

### The six on lane 2 with sintranx's terminal type

sintranx gives a window session terminal type 103 (sintranx `run.h` SX_WINDOW_TERMINAL_TYPE; MON 16B answered 147B in
the MON log); the lane-2 console is type 0, which is why FILE-RESTORE-A asked for the terminal type there (section 2).
`SIX1.cmds` makes the FILE-RESTORE-A and BATCH-PG segments as in `RSS.cmds`, gives `SET-TERMINAL-TYPE 1 103` (GET
answered 103) and runs the six; `SIX2.cmds`, on the pack SIX1 left, makes the segments of the four file programs with
the names of the test root's SEGMENTS.JSON (LOAD-REENTRANT-SEGMENT) and runs them again.

| Typed | Lane 2, type 103 | sintranx, ndmonlib 377dab6 + ea84e00 | sintranx after ndmonlib 880e50d |
|---|---|---|---|
| `FILE-RESTORE-A` | `QPL10\PL20\PL30\PL40\`, `NO SUCH FILE NAME`; error device: `ERROR * 15B:35B ... BAK01.163460B`, File-system error, No such file name | ` - STACK OVERFLOW AT 071354B` | `NO SUCH FILE NAME` |
| `BATCH-PG` | `PG:NTXWP-PARAM:NTXP - PG:`, ` - STACK OVERFLOW AT 065362B` | ` - STACK OVERFLOW AT 002511B` | the lane-2 two lines |
| `BG-UI0-EN-C04` | `QPL10\PL20\PL30\PL40\"17hNO ROUTINEERROR HANDLER, ERRETURN=000057B` | the menu line drawn again and again | the same |
| `WP-PRINT-N09` | `NO ROUTINEERROR HANDLER, ERRETURN=000057B` | stop: 200B XROUT XSCRS without parameter 2, P=122060 | the same |
| `NOTIS-ID-B06N` | `QPL10\PL20\PL30\PL40\NO SUCH SEGMENT NAME` | `UE-ERMSG-SW-C:ERR filen saknas ...`, the information page | the same |
| `DRAW0-B04` | `NO SUCH SEGMENT NAME` | nothing printed | the same |

The four file programs part from lane 2 before the point sintranx reaches: the lane-2 pack does not hold their whole
install (a segment name they ask for, and what ERRETURN 57B is, were not found here). They are not compared further.

### The first call whose answer differs: 323B back to the program's own segment

sintranx's MON log of FILE-RESTORE-A: 323B (176B FIRMAI, 0, 51B, 126B, 46B, 1), 322B FIRSUB, 323B (177B FIRSUB, 0, 75B,
101B, 25B, 0), the terminal calls (16B, 50B, 144B, 17B, 162B, 22B), then 323B (176B FIRMAI, 0, 51B, 126B, 46B, 0) and
right after it the bytes of the STACK OVERFLOW text. No page fault stopped it, so it read a mapped page with other
words than on lane 2. Its stack frame is in page 164B (B 150370B; reentrant-segments-over-another-2026-12-09.md section
5): a FIRMAI area page the program wrote (its own copy), not in FIRSUB's areas. BATCH-PG has the same order: 323B
PGBATC1 (0, 11B, 111B, 26B, 1), PGBATC3 (0, 61B, 106B, 3B, 0), PGBATC1 again with clear flag 0, then the overflow.
ndmonlib put the segment's own page over such a copy when the segment came back after another one; that was not
measured. Probe `nd100-probes/MONSY.MAC` measures it: MONSX with its own segment SYG, PGBATC2 over pages 2-3, then SYG
again over pages 1 and 4 with clear flag 0 (FILE-RESTORE-A's order). Built on the SIX1 pack with `lane2-nd100.sh`
(MAC 0 diagnostics), made a subsystem and run with `SSY.cmds` (MONSYSUB, segment 143B):

| Case | Subsystem MONSYSUB | File PMONSY |
|---|---|---|
| 0: before | `0- 000111 051001 051002 000333 051004 000000` | the same |
| 2: 323B (SYG, 1, 1, 4, 1, 1) | `2N 000111 051001 044602 000333 051004 000143` | `2N 000111 051001 051002 000333 051004 000143` |
| 3: page 1 := 111 | `3N 000111 000111 044602 000333 051004 000143` | `3N 000111 000111 051002 000333 051004 000143` |
| 4: 323B (PGBATC2, 2, 2, 100B, 0, 0) | `4N 000111 000111 135314 050410 050055 000143` | the same |
| 5: 323B (SYG, 1, 1, 4, 1, 0) | `5N 000111 000111 044602 172761 051004 000143` | the same |

Read:

- Case 5: page 1, the program's own copy of an SYG page written under SYG and not covered by PGBATC2, still reads 111
  when SYG comes back. Page 4, an SYG area page not written, reads SYG's word. Pages 2 and 3, PGBATC2's pages that are
  not in SYG's areas, read the words no one wrote (section 7).
- With MONSO5 and MONSO7 (a copy of DS1D's page is not kept under DSD) and MONSW case 6 (after a SegmentNo 0 the copy is
  gone when the segment comes back): a copy is kept when the segment it was made from comes over it again, and not
  after a SegmentNo 0.

Built in ndmonlib 880e50d: MonProgram.own_copy_of keeps the segment each copy was made from (WREENT); overlay() keeps
a copy of the same segment; a SegmentNo 0 clears the record. Test `test_command_line` subsystem_swap_unwritten (MONSY
cases): case 5 failed before, passes now; ctest 45 of 45; ndmonlib CI green (72eca02).

### Where the words no one wrote come from: not the two disc runs found

The four words (011546B, 044602B, 172761B, 050055B, pages 1-4) start two runs of consecutive pages in the base pack's
SYSTEM/SEGFIL0:DATA (disc pages 3081-3084 and 7470-7473, segment-file pages 2953-2956 and 7342-7345, in no segment of
the pack's segment table). The first word of disc pages 3082 and 7471 was changed to 012345B and 054321B on the pack
before the SSY boot; MONSYSUB case 2 still read 044602B in page 2. So those two disc runs are not where the words
come from. Where they do come from is still not measured (another copy, or memory filled at the boot, are guesses).

## 9. The four programs with their install (SIX3-SIX6), and MON 50B with a user that is not there (MONUN)

Why: section 8 left BG-UI0-EN-C04, WP-PRINT-N09, NOTIS-ID-B06N and DRAW0-B04 uncompared, because the lane-2 pack
did not hold their install.

Where: lane 2, run by Claude, private pack copies (no telnet port), as SYSTEM. sintranx 9b8020f, headless, MCP port
5915, a fresh copy of the test root for each program, `--mon-log`.

### The install

`SIX3.cmds` to `SIX6.cmds` type the install lines of the sintranx test root's own install log (apply-2026-12-09b.log,
lines 92-112 and 118-119): DUMP-PROGRAM-REENTRANT WP-PRINT, NOTIS-WP, NOTIS-TF, NOTIS-BG, BG-PROD-EN-C, BG-RAST-C,
NOTIS-DRAW-B and NOTIS-ID, and the LOAD-REENTRANT-SEGMENT lines between them, then `SET-TERMINAL-TYPE 1 103` and one
program (SIX3 BG-UI0-EN-C04, SIX4 WP-PRINT-N09, SIX5 NOTIS-ID-B06N, SIX6 DRAW0-B04). Every install line answered
nothing; LIST-REENTRANT then showed the eight subsystems. One program a boot: BG-UI0-EN-C04 disables ESCAPE (71B in
the MON log) and does not stop, so programs typed after it in the same run go to it.

### The screens

| Typed | Lane 2, installed, type 103 | sintranx before (ndmonlib checkout at 91c9ccc + uncommitted work) | sintranx after ndmonlib e8c23c8 |
|---|---|---|---|
| `BG-UI0-EN-C04` | `No such user name in main directory`, `Cannot find the BG-PRINTERS file on your user or on user SYSTEM`, then the menu line drawn again and again | the menu line drawn again and again, no message | `No such user name in main directory` in the output, then the menu line again and again; the BG-PRINTERS line not seen |
| `WP-PRINT-N09` | `SPRINT not started.`, back at @ | stop: 200B XROUT XSCRS without parameter 2 and parameter 3 = 1 | the same stop |
| `NOTIS-ID-B06N` | the information page (`*** Information om NOTIS-ID, revision B03/B04 ***`) | `UE-ERMSG-SW-C:ERR filen saknas ...`, then the information page | the same as before |
| `DRAW0-B04` | `NO SUCH USER NAME IN MAIN DIRECTORY` | nothing printed | `NO SUCH USER NAME IN MAIN DIRECTORY` |

The endless redraw of BG-UI0-EN-C04 is what lane 2 does too, with this console: before it, both read 66B
InBufferSpace and wait (104B) twenty times after an OutString (MON log calls 26-86 in sintranx) and get no answer. It is
not waiting for input that sintranx fails to give.

### MON 50B with a user that is not there (MONUN)

BG-UI0-EN-C04 opens `(NOTIS)BG-148-EN-C` type `NDPF` (sintranx MON log call 91: T 3, D 4); neither the lane-2 pack
nor the test root has a user NOTIS. Probe `nd100-probes/MONUN.MAC`, run with `lane2-nd100.sh` (MAC 0 diagnostics),
prints the case, N (P+1) or S (skip), then A D T X after the call:

| Case | Name, type, access code | Lane 2 |
|---|---|---|
| 1 | `(NOTIS)BG-148-EN-C` `NDPF`, 3 | `N 000047 000047 000003 000126` |
| 2 | `(NOSUCH)X` `DATA`, 3 | `N 000047 000047 000003 000141` |
| 3 | `(SYSTEM)NOSUCHFILE` `DATA`, 3 | `N 000056 000056 000003 000147` |
| 4 | `(NOSUCH)X` `DATA`, 0 | `N 000047 000047 000000 000141` |
| 5 | `(NOSUCH)X` `DATA`, 1 | `N 000047 000047 000001 000141` |
| 6 | `(NOSUCH)X` `DATA`, 2 | `N 000047 000047 000002 000141` |

A user that is not there gives 047B NO SUCH USER NAME IN MAIN DIRECTORY with access codes 0 to 3; a user that is there
and a file that is not gives 056B. ndmonlib gave 056B for all. Built in ndmonlib e8c23c8 (test file_table
unknown_user_is_047: 5 checks failed before, 0 after; ctest 46 of 46 on the committed tree; CI Tests green). A name
in quotes and a scratch name with such a user were not measured and keep the old path.

### ERRETURN=000057B

`NO ROUTINEERROR HANDLER, ERRETURN=000057B` (section 8, programs run before their install) is the PLANC run-time
library's text for an ERRETURN no handler takes. 57B read as a SINTRAN file-system error number is AMBIGUOUS FILE
NAME (ndmonlib mon_error_text.c, measured with MONPB). That the ERRETURN value is the SINTRAN error number is taken
from one other case only (real-compiler-faults.md 6.2: CLOSE of a file not open gave code 90 = 132B, NO FILE OPEN
WITH THIS NUMBER); it was not read in the library's code. With the install the message does not come.

### Still open

- WP-PRINT-N09: the letter of the XSCRS it stops on (MON log call 54, 16 bytes) is `S P 0 014B`, parameter -1
  `client`, parameter 2 of 2 bytes = 0, no parameter 3. Lane 2 prints `SPRINT not started.`; whether the XSCRS
  answer or an earlier call leads there was not measured. Not built.
- BG-UI0-EN-C04: `Cannot find the BG-PRINTERS file ...` is printed on lane 2, not in sintranx; not looked into.
- NOTIS-ID-B06N: sintranx prints `UE-ERMSG-SW-C:ERR filen saknas ...` first, lane 2 does not (neither has that file);
  not looked into.

## Used by

ndmonlib `mon_command.c` (reentrant_lookup, mon_command_program), `mon_segments.c` (the buffer at a start), tests
`test_command_files` (reentrant_subsystems) and `test_command_line` (the first load after a start). Section 5:
ndmonlib `mon_command.c` (MON_COMMAND_START_REENTRANT for every user, mon_command_reentrant_found),
`mon_323B_SegmentOverlay.c` (mon_nd100_reentrant_enter), test `test_command_files` (reentrant_enter), BUGS M99.
Section 6: ndmonlib `mon_323B_SegmentOverlay.c` (subsystem_first, overlay keep_own), test `test_command_line`
(subsystem_overlay), BUGS M99; probes `nd100-probes/MONSS.MAC`, `MONST.MAC`, `MONSU.MAC`, command files `SSS.cmds`,
`SST.cmds`, `SSU.cmds`, `RSSR.cmds`.
Section 7: ndmonlib `mon_323B_SegmentOverlay.c` (swap_never_written, undo, the same segment over other areas), test
`test_command_line` (subsystem_swap_unwritten), BUGS M45 and M99; probes `nd100-probes/MONSV.MAC`, `MONSW.MAC`,
`MONSX.MAC`, command file `SSV.cmds`.
Section 8: ndmonlib `mon_323B_SegmentOverlay.c` (overlay, own_copy_of; mon_nd100_protect_violation), test `test_command_line` (subsystem_swap_unwritten, the MONSY cases); probe `nd100-probes/MONSY.MAC`, command files `SIX1.cmds`, `SIX2.cmds`, `SSY.cmds`.
Section 9: ndmonlib `mon_file_table.c` (file_open, MON_OPEN_NO_SUCH_USER), `mon_50B_OpenFile.c`, test `test_file_table` (unknown_user_is_047); probe `nd100-probes/MONUN.MAC`, command files `SIX3.cmds` to `SIX6.cmds`.
