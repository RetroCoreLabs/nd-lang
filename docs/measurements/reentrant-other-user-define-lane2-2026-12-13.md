# Reentrant subsystems from another user's file, DEFINE-REENTRANT-PROGRAM, DUMP-REENTRANT, DELETE-SEGMENT-NAME (2026-12-13)

Why: sintranx BUGS S99. The COSMOS and NOTIS load mode files name files of other users
(`DUMP-PROGRAM-REENTRANT CONNECT-TO (UTILITY)COS-CONN-TO-E:PROG CCT` in COS-HENT-E04:MODE, `(NOTIS)...` in the
NOTIS files), use DEFINE-REENTRANT-PROGRAM and DUMP-REENTRANT, and the RT LOADER's CLEAR-SEGMENT and
DELETE-SEGMENT-NAME. ndmonlib refused the other user's file and had none of the rest.

Where: lane 2 = SINTRAN III VSX/500 L on nd100x, a private copy of the base pack `ND5000.IMG`, run by Claude with
`tools/image/lane2-commands.sh`, ND_WORK_USER=SYSTEM, command files `lane2-commands/S99A.cmds`, `S99B.cmds`,
`S99C.cmds`. Put on the pack first with ndtool: `(UTILITY)COS-CONN-TO-E02:PROG` (from the sintranx test root's
COSMOS-BASIC, access as ndtool puts it: public R, friend RWA, own RWAD), the same file as `(UTILITY)CTPRIV:PROG` with
access N,N,RWACD (no public or friend access), and `(SYSTEM)BACKUP-SYSTEM-B:BPUN`.

## 1. A file of another user (S99A)

| Typed by SYSTEM | Screen |
|---|---|
| `DUMP-PROGRAM-REENTRANT CONNECT-TO (UTILITY)COS-CONN-TO-E:PROG CCT` | empty line, `@`; LIST-REENTRANT: `5314B 5314B 132B CONNECT-TO` (the :PROG header's words 0 and 1 are 005314B) |
| `DUMP-PROGRAM-REENTRANT CTPRIV (UTILITY)CTPRIV:PROG CTP` | empty line, `NOT READ ACCESS`, empty line, `@`; no segment CTP made (DEFINE-REENTRANT-PROGRAM ... CTP then gave ILLEGAL SEGMENT NAME, RT LOADER CLEAR-SEGMENT CTP gave SEGMENT NAME NOT DEFINED) |
| `CONNECT-TO` | `COSMOS CONNECT-TO PROGRAM VERSION - E02 , September 25, 1987`, `C-T:` |

So SYSTEM is held to the file's access word like any user: R decides.

## 2. DEFINE-REENTRANT-PROGRAM (S99A, S99B)

| Typed | Screen |
|---|---|
| `DEFINE-REENTRANT-PROGRAM LIST-SYSTEMS 2 3 CCT` | empty line, `@`; listed `2B 3B 132B LIST-SYSTEMS` |
| the same again | `NAME ALREADY USED ON REENTRANT SUBSYSTEM` (no empty line before), `@` |
| `DEFINE-REENTRANT-PROGRAM DRPX 2 3 NOSUCHS` | empty line, `ILLEGAL SEGMENT NAME`, empty line, `@` |
| `DEFINE-REENTRANT-PROGRAM DRPZ` | `START ADDRESS (OCT): ` (the next line was taken as its answer: ILLEGAL PARAMETER) |
| `DEFINE-REENTRANT-PROGRAM LIST-SYSTEMS,2,3,CCT` | as with blanks |
| `LIST-SYSTEMS` (at @) | `LIST-SYSTEMS SYSTEM-NAME: ` - CONNECT-TO entered at start 2 |
| `DUMP-PROGRAM-REENTRANT CONNECT-TO ... CCU` with CONNECT-TO listed | `NAME ALREADY USED ON REENTRANT SUBSYSTEM`, no segment |

## 3. DELETE-REENTRANT of a listed name (S99B, S99C)

`DELETE-REENTRANT LIST-SYSTEMS` (S99B) and `DELETE-REENTRANT CONNECT-TO` (S99C), each with both names on CCT:
empty line, `@`. Both names were gone from LIST-REENTRANT, and the segment name too: CLEAR-SEGMENT CCT in the RT
LOADER then answered SEGMENT NAME NOT DEFINED. The next `DUMP-PROGRAM-REENTRANT CONNECT-TO ... CCT` got 132B again.

## 4. DUMP-REENTRANT with start and restart (S99A)

`DUMP-REENTRANT BSB 0 0 (SYSTEM)BACKUP-SYSTEM-B` and `DUMP-REENTRANT BSC 3 4 (SYSTEM)BACKUP-SYSTEM-B`: empty line,
`@` each; listed `0B 0B 133B BSB` and `3B 4B 134B BSC`: the start and restart are the typed ones. The segment pages
it makes from the :BPUN were not read, so ndmonlib does not build it yet (sintranx S99).

## 5. RT LOADER steps of the load mode files (S99A to S99C)

| Typed at `*` | Screen |
|---|---|
| `RT-LOADER Clearing CCT segment` (at @) | the same start text as RT-LOADER alone |
| `SCHEDULE 503B` (at @) | empty line, `@` |
| `DELETE-SEGMENT-NAME NOSUCHS`, also with two blanks | empty line, `SEGMENT NAME NOT DEFINED`, `*` |
| `CLEAR-SEGMENT CCT`, CONNECT-TO and LIST-SYSTEMS on it | empty line, `CLEARING "REENTRANT-SUBSYSTEM" SEGMENT? ` |
| answered `NO` | `*`; the names stay |
| answered `YES` | `*`; a second `YES` at `*` prints only `*` |
| `DELETE-SEGMENT-NAME CCT` after that | `*`; LIST-REENTRANT still lists both names on 132B; CONNECT-TO then gave `ERROR 16 AT 14177; SEGMENT NOT LOADED`, `SEGMENT NO.: 132` |
| `DUMP-PROGRAM-REENTRANT CONNECT-TO ... CCT` then | NAME ALREADY USED ON REENTRANT SUBSYSTEM |
| `LOAD-REENTRANT-SEGMENT (UTILITY)COS-CONN-TO-E02 CCT` with CCT there | empty line, `SEGMENT NAME ALREADY DEFINED`, empty line, `ERROR DETECTED BY RT-LOADER IN BUILDING SEGMENT`, `@` |

The NOTIS files' order (DELETE-REENTRANT first, then CLEAR-SEGMENT, YES, DELETE-SEGMENT-NAME) therefore meets
SEGMENT NAME NOT DEFINED twice when the subsystem was there, and on a fresh system too.

## 6. Built in ndmonlib d2cc41a

Sections 1, 2, 3 and 5 (not LOAD-REENTRANT-SEGMENT onto a name that is there, not RT-LOADER with text, not the
ERROR 16 start). Not built, stop by name: DUMP-REENTRANT, DEFINE-REENTRANT-PROGRAM's questions, CLEAR-SEGMENT of a
reentrant segment no subsystem name is on.
