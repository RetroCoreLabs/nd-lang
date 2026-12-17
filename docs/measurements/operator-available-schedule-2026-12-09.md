# OPERATOR, SET-AVAILABLE, SET-UNAVAILABLE, RTON, RTOFF, SCHEDULE, SET-PERIPHERAL-FILE, ABORT (2026-12-09)

Measured by Claude for the owner on lane 2: SINTRAN III VSX/500 L ("RETROCORE EMULATED L") on nd100x, a private
copy of the nd100x repository's `ND5000.IMG`, typed by SYSTEM on terminal 1 with `tools/image/lane2-commands.sh`
(`ND_WORK_USER=SYSTEM`). No real ND hardware. Commands files: `tools/image/lane2-commands/OPA1.cmds` (run 1) and
`OPA2.cmds` (run 2). The transcript keeps the console text with CR taken out; below, a line end is CR LF as on every
other lane-2 command screen, and "empty line" is the CR LF a command prints before the next `@`.

Why: the eight `:MODE` files of the sintranx test root (COSMOS basic module, version E) use these commands.

## 1. OPERATOR (L07 OPERA 074752B)

| Typed | Printed after the echo of the line |
|---|---|
| `OPERATOR HELLO THERE` | empty line, `***09.34.57 TERMINAL      1:`, `HELLO THERE`, empty line |
| `OPERATOR  two  spaces ` | empty line, `***09.35.44 TERMINAL      1:`, `TWO  SPACES ` (spaces before the text gone, the others kept, letters in capitals), empty line |
| `OPERATOR` | `MESSAGE: `; the answer is printed the same way |

The terminal number is right-aligned in 7 places after `TERMINAL`. No `SET-ERROR-DEVICE` was given in the run, and
the lines came on terminal 1. Not measured: another terminal, another error device, an empty answer.

## 2. SET-AVAILABLE, SET-UNAVAILABLE (L07 SETAV 073654B, SETUN 073616B)

| Typed | Printed |
|---|---|
| `SET-AVAILABLE` (already available) | empty line |
| `SET-AVAILABLE X` | empty line |
| `SET-UNAVAILABLE` | `EXTRA TEXT: `; the answer `TEMPORARILY CLOSED`: empty line |
| `SET-UNAVAILABLE DOWN$AT 11$` | empty line |
| `SET-AVAILABLE` by another user | empty line, `PROTECTED COMMAND`, empty line |

After SET-UNAVAILABLE, LOGOUT and ESCAPE on terminal 1, user QAV1 logged in as usual (`OK`): terminal 1 is never
refused. What another terminal gets is in `log-in-out-2026-12-02.md` (`SYSTEM UNAVAILABLE` CR LF, then the text with
each `$` a line end, no header) and `tad-login-lane2-2026-12-07.md` section 1 (the flag UNAFL, set after a boot).
Only terminal 1 exists in this lane-2 set-up, so the text of a text without `$` at a log-in is not measured.

## 3. RTON, RTOFF (the commands are MON 136B and 137B, L07 command table 052273B and 052277B)

On this pack COSPO is a loaded RT program; LIST-RT-DESCRIPTION COSPO after the boot:

    PASSIVE    ........  ......  ....  ....  .....  .....  RTOFF  .....

| Typed | Printed |
|---|---|
| `RTOFF COSPO` (already RTOFF), twice | empty line |
| `RTON COSPO`, twice | empty line; LIST-RT-DESCRIPTION then shows `.....` in place of `RTOFF` |
| `RTOFF COSPO` | empty line; `RTOFF` back in the state line |
| `RTON XYZZY`, `RTOFF XYZZY` | empty line, `ILLEGAL PARAMETER`, empty line |
| `RTON` | `RT-PROGRAM (NAME OR ADDRESS (OCT)): ` |

FSART and XFTRAD are no RT programs on this pack (LIST-RT-DESCRIPTION: ILLEGAL PARAMETER). Not measured: RTOFF
alone, an octal address, RT of a program that is RTOFF, the call from a program.

## 4. ABORT

| Typed | Printed |
|---|---|
| `ABORT COSPO` (passive, never started) | empty line |
| `ABORT XFTRAD` (no such RT program) | empty line, `ILLEGAL PARAMETER`, empty line |

## 5. SCHEDULE (L07 SCEDU 105014B)

Run 2, as the first commands after the log-in:

| Typed | Printed |
|---|---|
| `SCHEDULE 503`, twice | empty line |
| `SCHEDULE 767B` | empty line, `DEVICE NUMBER OUT OF RANGE` (no empty line after it) |
| `SCHEDULE 503B`, `SCHEDULE 503b`, `SCHEDULE 503` | empty line |

Run 1: `SCHEDULE` alone and `SCHEDULE 77`: empty line; `SCHEDULE 9999`: empty line, `ANOTHER DEVICE ALREADY
RESERVED`. (Run 1's first `SCHEDULE 503` answered ILLEGAL PARAMETER only because it was typed as the answer to
RTON's question.) So the number is octal without `B`, and 503B is accepted although MON 122B gave -1 for 323
decimal (`mon_122B_ReserveResource.c` list). What SCHEDULE holds for the user, and what `9999` (not an octal number)
is read as, is NOT measured.

## 6. SET-PERIPHERAL-FILE (S3FS 120472B)

| Typed | Printed |
|---|---|
| `SET-PERIPHERAL-FILE "PFX1",1731B` | nothing (the `@` follows the echo) |
| the same again | empty line, `FILE ALREADY EXISTS` |
| `SET-PERIPHERAL-FILE PFX2,1731B` | empty line, `NO SUCH FILE NAME` |
| `SET-PERIPHERAL-FILE "PFX3"` | `DEVICE NUMBER (OCT): ` |
| `SET-PERIPHERAL-FILE "PFX4:SYMB",5` | nothing |

FILE-STATISTICS of the new files:

    FILE 92 : (PACK-ONE:SYSTEM)PFX1:;1
               (PERIPHERAL)
               PUBLIC ACCESS : READ
               FRIEND ACCESS : READ, WRITE, APPEND
               OWN ACCESS : READ, WRITE, APPEND, DIRECTORY
               OPENED 0 TIMES
               CREATED 09.36.44  DECEMBER 16, 1988
               DEVICE NUMBER: 001731

`PFX4:SYMB` the same with type SYMB and `DEVICE NUMBER: 000005`. `STOP-SPOOLING COSMOS-SPOOLING` before any
spooling: empty line, `NO SUCH FILE NAME`.

## 7. SINTRAN-SERVICE-PROGRAM

`SINTRAN-SERVICE-PROGRAM` printed an empty line and the prompt `*`. `EXIT` there: empty line, `@`. The run's
`SEGMENT-WRITE-PROTECT 22` went in as the answer to the service program's `HELP` question `COMMAND: ` and gave
`NO SUCH FILE NAME`, so SEGMENT-WRITE-PROTECT itself is NOT measured yet.

## 8. The eight MODE files on sintranx, before and after ndmonlib 5cbb3a6

A headless sintranx built from sintranx master with ndmonlib at 8d876c2 (before) and at 5cbb3a6 (after; the
second build also has the other sessions' commits up to 0b6e8c7), each MODE file typed as `MODE <name>:MODE,,`
by SYSTEM on a copy of the sintranx test root, MCP port 5872. All eight still end with `*** BATCH JOB ABORTED ***`
in both runs; the test root has no user COSMOS-BASIC, so every `(COSMOS-BASIC)` file is missing.

| MODE file | before: first stop | after: first stop |
|---|---|---|
| COS-COSP-VSX-E02 | CC (too many words), STOP-SPOOLING, SET-PERIPHERAL-FILE, HOLD, SCHEDULE not built; CHANGE-RT-DESCRIPTION | STOP-SPOOLING, SET-PERIPHERAL-FILE, SCHEDULE not built; HOLD for a time; CHANGE-RT-DESCRIPTION of COSPO, which is not there |
| COS-DEF-PRIN-E02 | `(COSMOS-BASIC)COS-SPOO-SER`: no such user | the same |
| COS-FA-SERV-E04 | SET-AVAILABLE not built; ABORT/RT FSART ILLEGAL PARAMETER; FS-ADMINISTRATOR not there | SET-AVAILABLE runs; the rest the same |
| COS-FAU-VSX-E03 | SCHEDULE not built; RT LOADER empty line | SCHEDULE not built; READ-BINARY of a missing file |
| COS-FSART-E02 | SCHEDULE; RT LOADER DELETE-PROGRAM not built | SCHEDULE; the loader goes to READ-BINARY of a missing file |
| COS-HENT-E04 | CC; OPERATOR not built; DUMP-PROGRAM-REENTRANT of a missing file; ends at MODE of a missing file | OPERATOR prints its lines; ends at the same MODE |
| COS-START-E04 | CC; OPERATOR, RTON not built; ends at MODE of a missing file | OPERATOR runs; RTON COSPO: ILLEGAL PARAMETER (COSPO is not loaded here, as on lane 2 a name with no RT program); the same end |
| COS-XFTRA-E02 | SCHEDULE; RT LOADER CLEAR-SEGMENT not built | SCHEDULE; the loader goes to READ-PROGFILE of a missing file |

## 9. STATUS, USER-STATISTICS

`STATUS`: eight lines `P=   2176B` ... `B=    560B` (the registers, `%7oB` after `X=`), no empty line before.
`USER-STATISTICS SYSTEM` asked `OUTPUT FILE: ` (not answered in this run).

## 10. SCHEDULE again, SET-PERIPHERAL-FILE files in LIST-FILES and an open (run OPA3)

Run 3, `tools/image/lane2-commands/OPA3.cmds`, the same set-up as runs 1 and 2. L07 has no command LIST-RESERVED or
WHO-HAS-RESERVED (not in `cmdtable-L07.generated.md`); LIST-DEVICE was used. It asks `INPUT/OUTPUT(0 OR 1): ` when
only the device number is given, so both parts were typed.

| Typed | Printed |
|---|---|
| `LIST-DEVICE 503,0` and `,1`, `LIST-DEVICE 5,0` and `,1`, `LIST-DEVICE 1205,1` | `NO SUCH DEVICE` |
| `LIST-DEVICE 1205,0` | `NOT RESERVED`, empty line |
| `SCHEDULE 503`, `SCHEDULE 1205` | empty line |
| `LIST-DEVICE 503,0` and `,1` after it | `NO SUCH DEVICE` |
| `LIST-DEVICE 1205,0` after `SCHEDULE 1205` | `NOT RESERVED` |
| `SCHEDULE 5`, `SCHEDULE 5,503` | empty line, `DEVICE NUMBER OUT OF RANGE` |
| `SCHEDULE 503,5` | empty line, `DEVICES MUST BE SCHEDULED IN ASCENDING ORDER` |

So after SCHEDULE of a free device nothing is shown reserved. The numbers SCHEDULE took (77, 503, 1205) are the ones
whose input part MON 122B reserved on this pack (63, 323, 645 decimal), and the ones it refused (5, 767) are ones 122B
gave -1 for. L07 SCEDU (105014B) checks the order before it turns the number into a device (LOGPH 010376B), and
reserves with MON 122B (105141B).

SET-PERIPHERAL-FILE `"PFX1",1731B` and `"PFX5",5`: nothing printed. Then:

    LIST-FILES PFX          OUTPUT FILE: , then
                            FILE 92 : (PACK-ONE:SYSTEM)PFX1:;1
                            FILE 96 : (PACK-ONE:SYSTEM)PFX5:;1

The type is empty (`PFX1:`). FILE-STATISTICS PFX5 as for PFX1 in section 6, with `DEVICE NUMBER: 000005`, `OPENED 0
TIMES` before and after its open below (which failed).

| Typed | Printed |
|---|---|
| `OPEN-FILE PFX5,W` (5: no such device here) | `NO SUCH LOGICAL UNIT`; nothing opened |
| `OPEN-FILE PFX1,R` (1731B) | `FILE NUMBER IS 001731`; LIST-OPEN-FILES then shows `FILE NUMBER 000101 : (PACK-ONE:SYSTEM)PFX1:;1` |

The open of a peripheral file gives the device number as the file number, while LIST-OPEN-FILES lists it under the
next free file number (101B). What reads and writes on 1731B then do is not measured.

## 11. The eight MODE files with user COSMOS-BASIC, before and after ndmonlib cf484b0 (SCHEDULE)

Headless sintranx (sintranx master, built with `SX_NDMONLIB_DIR` set to the ndmonlib checkout, so other sessions'
uncommitted ndmonlib changes are in both builds), MCP port 5882, on a copy of the sintranx test root completed by the
root-completion script with user COSMOS-BASIC added: user [010] and all 21 of its files from the archive pack
`Frode2/Studio-54/adventure/nd100x/SMD0.IMG` (COSMOS basic module version E). The two builds differ only by
`run_schedule`. All eight MODE files still end with `*** BATCH JOB ABORTED ***` in both runs.

| MODE file | first stop, both runs unless said |
|---|---|
| COS-COSP-VSX-E02 | STOP-SPOOLING, SET-PERIPHERAL-FILE not built; HOLD 0,0 and 12,2; CHANGE-RT-DESCRIPTION of COSPO (not loaded); before only: SCHEDULE not built |
| COS-DEF-PRIN-E02 | the program `(COSMOS-BASIC)COS-SPOO-SER-E02` now runs and stops at MON 274B (no ND-100 calling form) |
| COS-FA-SERV-E04 | RT FSART: ILLEGAL PARAMETER; HOLD; FS-ADMINISTRATOR: NO SUCH FILE NAME |
| COS-FAU-VSX-E03 | before: SCHEDULE not built. After: SCHEDULE 503B passes; READ-BINARY onto segment 22B, a SINTRAN segment ndmonlib has no words for |
| COS-FSART-E02 | before: SCHEDULE not built. After: SCHEDULE 503 passes; the loader goes on (DELETE-PROGRAM, CLEAR-SEGMENT FSASG: SEGMENT NAME NOT DEFINED) |
| COS-HENT-E04 | DUMP-PROGRAM-REENTRANT of a :PROG not found; then a MODE file missing |
| COS-START-E04 | RTON COSPO: ILLEGAL PARAMETER; START-SPOOLING not built; the inner COS-DEF-PRIN as above |
| COS-XFTRA-E02 | before: SCHEDULE not built. After: SCHEDULE passes, the loader loads `(COSMOS-BASIC)COS-XFTRA-E02` onto a new segment 220 and declares XFTRAD; stops at LOOK-AT (`@LOOK S XFTRAD`), not built |
