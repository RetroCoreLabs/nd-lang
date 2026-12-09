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

## Used by

ndmonlib `mon_command.c` (reentrant_lookup, mon_command_program), `mon_segments.c` (the buffer at a start), tests
`test_command_files` (reentrant_subsystems) and `test_command_line` (the first load after a start). Section 5:
ndmonlib `mon_command.c` (MON_COMMAND_START_REENTRANT for every user, mon_command_reentrant_found),
`mon_323B_SegmentOverlay.c` (mon_nd100_reentrant_enter), test `test_command_files` (reentrant_enter), BUGS M99.
