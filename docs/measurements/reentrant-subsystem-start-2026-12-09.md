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

## Used by

ndmonlib `mon_command.c` (reentrant_lookup, mon_command_program), `mon_segments.c` (the buffer at a start), tests
`test_command_files` (reentrant_subsystems) and `test_command_line` (the first load after a start). Section 5:
ndmonlib `mon_command.c` (MON_COMMAND_START_REENTRANT for every user, mon_command_reentrant_found),
`mon_323B_SegmentOverlay.c` (mon_nd100_reentrant_enter), test `test_command_files` (reentrant_enter), BUGS M99.
Section 6: ndmonlib `mon_323B_SegmentOverlay.c` (subsystem_first, overlay keep_own), test `test_command_line`
(subsystem_overlay), BUGS M99; probes `nd100-probes/MONSS.MAC`, `MONST.MAC`, `MONSU.MAC`, command files `SSS.cmds`,
`SST.cmds`, `SSU.cmds`, `RSSR.cmds`.
