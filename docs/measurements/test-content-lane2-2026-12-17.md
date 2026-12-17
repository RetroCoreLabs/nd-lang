# Test-system content: segments and files a real disc has (MON lane 2, 2026-12-17)

This page covers the files and segments that a real SINTRAN disc has and the test root does not. For each one it
says where it comes from, how a real installation puts it there, and what changed when it was put into a COPY of
the owner's root. The owner's root was not touched. The copy was `~/m2-root` in WSL, deleted at the end of the
round. Its `XMSG.json` has no link.

The sintranx build was the owner's current one, `~/repos/sintranx/build/sintranx` (sintranx 3a02f49, ndmonlib
5bcd199), with no window, MCP port 5893 (checked free), and every process stopped by its PID. Lane 2 is SINTRAN III
VSX/500 L on nd100x (`tools/image/lane2-commands.sh`), user SYSTEM.

## 1. Where each item comes from, and how a real installation makes it

| Item | Source | How a real installation puts it there | Rows |
|---|---|---|---|
| Segments NDR0B to NDR3B | `(NOTIS)DUMP-DRAW-B-100:MODE` and DRAW0..3-B04:PROG, already in the test root | `MODE (NOTIS)DUMP-DRAW-B-100:MODE,,,` run as SYSTEM: RT-LOADER clears the names, then DUMP-PROGRAM-REENTRANT NOTIS-DRAW-B and LOAD-REENTRANT-SEGMENT | DRAW0-B04 |
| BGEN0C-2C, PREN0C-3C, BGRASTC | `(NOTIS)BG-100-DUMP-C:MODE`, in the root | the same, as SYSTEM | BG-UI0-EN-C04, BG-PR0-EN-C04 |
| DS1D, DS2D, DSD, the DS RT segments (BA1D and others) | `(NOTIS)DS-LOAD-SW-D04:MODE`, in the root | the same, as SYSTEM; the file also makes RT programs with SET-PAGE-TABLE 2 and NEW-BACKGROUND-SEGMENT | DS-BACKUP-SW-D04, NOTIS-DS-SW-D04 |
| WPPRINN, WPEDITN, WPCMDN and the other WP segments | `(NOTIS)WP-100-DUMP-N:MODE`, in the root | the same, as SYSTEM | WP-PRINT-N09, WP-MAIN-N09 |
| IRSTSWG to IRSPSWG, IRDBSWG among them | `(NOTIS)IR-100-DUMP-G:MODE`, in the root | the same, as SYSTEM | IR-MAIN-SW-G03 |
| NC1SWD, NC2SWD | `(NOTIS)NCALC-DMP-SW-D03:MODE`, in the root | the same, as SYSTEM | NCALC-S1-SW-D03 |
| ORMAIEN, OREDITO, ORUTILI, ORJULIE, ORADUTI, ORADDIS, ORADCOM | the program files are in the root's SYSTEM (OR-EDITOR-C00 and the rest; the same names as on archive floppy 210636C00-XX-2D). No load file exists on any floppy: the installer `210636C00-IN-EN:PROG` (archive floppy 210636C00-EN-1D, also in the root's SYSTEM) WRITES `OR-DUMP-<lang>-<version>:MODE` and runs it | The installer itself was not run: it needs ENTER-DIRECTORY of a floppy, which sintranx does not have. Its load file was written into the copy as `(SYSTEM)OR-DUMP-EN-C00:MODE`, with the lines in the installer's own text, in order (`^WRITE WW ...`), filled in with the language EN, the user SYSTEM and the version C00. Then it was run as SYSTEM | OR-MAIN-EN-C00 |
| UEMUNO, UEMENO, FMPRINT, FMNO and UE segment UESEG | `(SYSTEM)UE-LOAD-NO:MODE` on archive floppy S12 (`images/69a99dc7.../S12-19851220.img.gz`), not in the root; its programs (UE-MEUTIL-NO-B01, UE-MEMAIN-NO-B01 and the rest) are in the root | `MODE UE-LOAD-NO:MODE,,,` as SYSTEM (RT-LOADER in small letters, DUMP-PROGRAM-REENTRANT, LOAD-REENTRANT-SEGMENT) | UE-MEMAIN-NO-B01 |
| `(SYSTEM)SINTRAN:DATA` | the lane-2 pack (`~/repos/nd100x/ND5000.IMG`): a contiguous file of 63 pages from page 1 (SINTRAN III VSX/500 L, the version sintranx answers as). The archive has J and K versions on SINTRAN floppies (ND-BFLY-SIN-J01, N-220046K03, N-250306K05 and others) | It is SINTRAN's own image, written by the SINTRAN installation. It was copied page for page into the copy as `SYSTEM/SINTRAN.DATA`, with a `.xat` naming it contiguous with 63 pages | MULTI-FUNCTION |
| user ND-OPERATIONS | already in the test root (it holds FM-SIN-NO-C00, OEA-AREAS-A00 and the rest). Only lane 2's pack lacks it | - | none in sintranx; on lane 2 SSY-SERVER-A05 needs it (`274b-ssy-lane2-2026-12-17.md`) |

## 2. Running the load files (copy, as SYSTEM)

- DRAW, BG, WP, IR and NCALC ran to the end, and `LIST-REENTRANT` lists their subsystems.
- The OR load file ran to the end. LIST-REENTRANT has AD-PRODUCTION (segment 176B) and ORDER (177B).
- **DS-LOAD-SW-D04 stops at `SET-PAGE-TABLE 2`.** ndmonlib's RT LOADER stops there by name ("SET-PAGE-TABLE
  other than SET-PAGE-TABLE 1 (not measured)"). The batch job is aborted at the next line.
  - NOTIS-DS was made before that line. The segments of DS-BACKUP (BA1D) were not.
- **UE-LOAD-NO stopped twice:**
  - First, at its first RT-LOADER line in small letters: `clear-segment ueseg` gave NO SUCH COMMAND.
  - Lane 2 takes the RT LOADER's commands in small letters. `clear-segment qqzz` and `delete-segment-name qqzz`
    each gave SEGMENT NAME NOT DEFINED, and `exit` went back to @.
  - Built in ndmonlib: the command name is compared in capitals, and the test test_rt_loader failed 3 checks before.
  - With that build, UE-LOAD-NO reaches `set-page-table 2` and stops there, as DS-LOAD-SW-D04 does.
  - `@unfix ueseg` printed "UNFIX: not in sintranx yet".
- **SET-PAGE-TABLE 2 on lane 2:** `SET-PAGE-TABLE 2` and `set-page-table 1` each print nothing and give the `*`
  prompt again. What it does to the segments made after it was not measured. ndmonlib BUGS M158.

## 3. The rows on the copy (owner's build)

| Row (user) | Round 16 | On the copy |
|---|---|---|
| DRAW0-B04 (NOTIS) | NO SUCH SEGMENT NAME | starts: `Terminal type 000 is unknown.`, the type list, `What is your terminal type?` (as lane 2, core round 35) |
| BG-UI0-EN-C04 (NOTIS) | NO SUCH SEGMENT NAME | starts: the terminal-type question; ESCAPE does not stop it |
| BG-PR0-EN-C04 (NOTIS) | NO SUCH SEGMENT NAME | prints `"5;1h"7;1h/0d"1d/1;4a/1;4;4;4b"5;0h` and ends |
| WP-PRINT-N09 (NOTIS) | NO SUCH SEGMENT NAME | `SPRINT not started.` and ends |
| WP-MAIN-N09 (NOTIS) | NO SUCH SEGMENT NAME | `You must log in via USER-ENVIRONMENT`, then `NO SUCH SEGMENT NAME`: which name it asks for now was not read |
| DS-BACKUP-SW-D04 (NOTIS) | NO SUCH SEGMENT NAME | the same: its segments were not made (section 2) |
| NOTIS-DS-SW-D04 (NOTIS) | NO SUCH SEGMENT NAME | `Error occured when trying to communicate with UE server: 16962` and ends |
| IR-MAIN-SW-G03 (NOTIS) | nothing | the terminal-type question, then `This terminal type is unknown`, `Terminal type?` |
| NCALC-S1-SW-D03 (NOTIS) | nothing | the same as IR-MAIN; ESCAPE: USER BREAK AT 171510B |
| OR-MAIN-EN-C00 (SYSTEM) | nothing | the type list, `This terminal type is unknown`, `Terminal type?`; ESCAPE: USER BREAK AT 167257B |
| UE-MEMAIN-NO-B01 (SYSTEM) | nothing | nothing (UE-LOAD-NO stopped, section 2) |
| MULTI-FUNCTION (SYSTEM) | 056B on SINTRAN:DATA, aborted | prints the system lines and `--- Not Sintran III J-version ---`, then ends |

**MULTI-FUNCTION differs from lane 2 in two lines:**
- sintranx printed `Computer : ND-100 with 48 bit floating point arithmetic` and `Instruction set : Commercial
  extended with "micro-segadm" (CX)`.
- Lane 2 printed `Computer : Commercial extended with "micro-segadm" (CX)` and `Instruction set : Sintran-III
  VSX-500` (`321b-262b-263b-312b-lane2-2026-12-17.md` section 1).
- The other lines are the same (CPU number -18357, revision 037475, generated 88.12.16).
- The program reads 262B (the measured 12 words) and block 0 of SINTRAN:DATA twice (117B, 1024 words). Which
  value gives the two lines, and so which side differs, was not found: NOT VALIDATED.

## 4. SET-PAGE-TABLE 2 and the rest of DS-LOAD-SW-D04 (lane 2, then the copy)

Lane 2 as SYSTEM (`tools/image/lane2-commands.sh`), with DS-DSSEG-D04:BPUN and DS-DDSEG-D04:BPUN put under
SYSTEM (the lane-2 pack has no user NOTIS), the file's lines in order with `(SYSTEM)` in the READ-BINARY lines.
Run once with the `SET-PAGE-TABLE 2` line and once without it:

| | with SET-PAGE-TABLE 2 | without |
|---|---|---|
| NEW-BACKGROUND-SEGMENT DSDSSEG,1,DM,RF,NP | NEW SEGMENT NO: 132 | the same |
| READ-BINARY (SYSTEM)DS-DSSEG-D04:BPUN,, (no segment) | nothing printed | the same |
| WRITE-SEGMENT DSDSSEG | `132 DSDSSEG 0 165777 17763 0 1 2 RF DEMAND` | the same with PIT 1 |
| WRITE-SEGMENT DSDDSEG (after SET-PAGE-TABLE 1, fields empty) | `133 DSDDSEG 0 177777 20056 0 1 1 RFW DEMAND` | the same |
| LIST-SEGMENT DSDSSEG | FIRST PAGE 200B, LENGTH 73B, RPM FPM RING1, DEMAND | FIRST PAGE 100B |
| CHANGE-RT-DESCRIPTION DSDS,40,DSDSSEG,DSDDSEG,0,1,2,1 | prompt; LIST-RT-DESCRIPTION INITIAL 132B 133B, NPIT 2B, APIT 1B, RING 1, PRIORITY 40B | the same |

So SET-PAGE-TABLE 2 changes the page table of the segments made after it (PIT column, first page 200B in place
of 100B); the RT description's NPIT comes from CHANGE-RT-DESCRIPTION's own field. DS-DSSEG-D04:BPUN has one block
(address 0, 164615B words), its sum, then 105 bytes of 0.

A second run, four segments made with protection fields `RF,`, `RF,NP`, `,NP` and `,`: RF gave SEG. PROT RF and
LIST-SEGMENT without WPM; no RF gave RFW and WPM; NP made no difference.

Segment names in small letters (third run): `new-segment qqlow,,DM,,,` printed NEW SEGMENT NO: 132; with nothing
loaded END-LOAD warned of an empty segment, and WRITE-SEGMENT qqlow and QQLOW gave SEGMENT NOT USED, LIST-SEGMENT
both names all 0. With `read-binary (SYSTEM)DS-DDSEG-D04:BPUN,qqlow,` the answer was
`SE; VIRTUAL ADDRESS AREA IS FULL SEGMENT:    132` and END-LOAD `RESET-LOADER MUST BE USED!`. Why is not known.
UE-LOAD-NO:MODE uses such a name (`new-segment ueseg`) and `@unfix`, so it still stops (ndmonlib BUGS.md M158).

On a fresh copy of the test root with ndmonlib's change, `MODE (NOTIS)DS-LOAD-SW-D04:MODE,,,` runs to its end
(DSDS 137B/140B, DSBS 141B/142B; LIST-RT-DESCRIPTION DSDS as lane 2 above but the segment numbers). DS-BACKUP then
prints `041102B: Unknown name (of server or system)` and asks for a character: the DS servers are not running, and
RT of a program with a segment two is not built (M158).

## 5. MULTI-FUNCTION on lane 2 with the machine changed

Three lane-2 runs of `MULTI-FUNCTION` as SYSTEM (the test root's MULTI-FUNCTION:PROG put on the pack), each with
a copy of `lane2-commands.sh` / `lane2-lib.sh` whose `[machine]` lines were changed:

| cpu, fpp | Computer | Instruction set |
|---|---|---|
| ND120CX, 32 (lane 2 as it is) | Commercial extended with "micro-segadm" (CX) | Sintran-III VSX-500 |
| ND120CX, 48 | Commercial extended (CE) | Sintran-III VSX-500 |
| ND100CX, 48 | ND-100 with 48 bit floating point arithmetic | Commercial extended with "micro-segadm" (CX) |

Cpu number (-18357) and Operating system (Sintran-III VSX-500 L-version) were the same in all three. The last
row is exactly what sintranx prints; sintranx runs ND-100 programs on an ND-100/CX with the 48-bit unit (nd100x
`src/ndmon/nd100_run_machine.c`). Both the CPU model and the floating point unit change the lines. Plan page
question 26.

## 6. UNFIX, small-letter segment names, READ-PROGFILE and the page table (lane 2)

Two lane-2 runs as SYSTEM, with DS-DDSEG-D04:BPUN, the test root's UE-PSERVER-C03:PROG and a two-line mode file
M2UF:MODE (`@unfix qqnone`, `@cc after the unfix`) put under SYSTEM.

UNFIX at the @ prompt:

| Typed | Printed |
|---|---|
| `unfix ueseg`, `UNFIX UESEG` (no such segment yet) | CR LF `ILLEGAL SEGMENT NAME` CR LF CR LF, then @ |
| `UNFIX 132` (before 132 was made), `UNFIX 777`, `UNFIX 5`, `UNFIX 132,` | nothing, @ |
| `UNFIX S3CP` (one of SINTRAN III's own segments) | nothing, @ |
| `unfix ueseg` after the RT LOADER made UESEG | nothing, @ |
| `UNFIX QQLOW`, `FIX QQLOW` (no such segment) | `ILLEGAL SEGMENT NAME` |
| `MODE M2UF:MODE,,,` | `ILLEGAL SEGMENT NAME` for the unfix line, then the job went on with `@cc after the unfix` |

Segment names in small letters are taken as capitals: `new-segment ueseg,,DM,,,` made 132, and WRITE-SEGMENT showed
`UESEG`; `change-rt-descr uexps 101 ueseg,,0,,2,,,` gave UEXPS INITIAL 132B, NPIT 2B, RING 0, PRIORITY 101B. The
SEGMENT NOT USED and VIRTUAL ADDRESS AREA IS FULL answers of section 4 came from something else: there
`new-segment qqlow` (NEW-SEGMENT, not NEW-BACKGROUND-SEGMENT) was given DS-DDSEG-D04:BPUN, whose block covers the
whole 0 to 177777B. `NEW-SEGMENT QQA1` took UE-PSERVER-C03 (0 to 353777B) without a word. Why the BPUN does not fit a
NEW-SEGMENT segment is NOT VALIDATED (the manual says only a background segment may overlap RTCOMMON, ND-60.051.8
NEW-BACKGROUND-SEGMENT). After the refused READ-BINARY the load operation was broken: each further command, END-LOAD
and NEW-SEGMENT among them, gave `RESET-LOADER MUST BE USED!` until RESET-LOADER.

READ-PROGFILE and the page table, each after `SET-PAGE-TABLE 2`:

| Segment made by | READ-PROGFILE fields | WRITE-SEGMENT PIT |
|---|---|---|
| NEW-SEGMENT QQA1 | `(SYSTEM)UE-PSERVER-C03,QQA1,,` | 1 |
| NEW-BACKGROUND-SEGMENT QQA2 | `...,QQA2,,` | 1 |
| NEW-SEGMENT QQA3 | `...,QQA3,2,` | 1 |
| NEW-BACKGROUND-SEGMENT QQA4 | READ-BINARY DS-DDSEG-D04:BPUN | 2 |

So the page table SET-PAGE-TABLE sets reaches what READ-BINARY loads, and READ-PROGFILE leaves PIT 1.

UE-LOAD-NO:MODE reads `(user-environment)ue-pserver-b`: no `UE-PSERVER-B:PROG` is in the test root or in the
archive catalogue (only UE-PSERVER-C01, C02 and C03). UE-PSERVER-C03 is a two-bank :PROG, which ndmonlib's
READ-PROGFILE does not take yet.

## 7. SINTRAN III's own segment names (lane 2)

`RT-LOADER`, `LIST-SEGMENT-NAMES` with an empty OUTPUT FILE answer, as SYSTEM, printed 87 lines (name, octal number),
from `S3IMAGE 2`, `S3CP 3`, `S3RTL 4` through `S3IMTSE 127` and `DMASEG 131`. Two numbers carry two names: 76
(S3XMSGP, S3XMK) and 77 (S3XMSGD, S3XROU). ndmonlib now holds the list as data (`src/support/mon_segments.c`,
`k_sintran_segments`, in the printed order), and MON 322B and UNFIX find these names.

## 8. Starting an RT program with a second segment (lane 2)

The DS-LOAD-SW-D04 lines for DSDS (section 4), then `RT DSDS` as SYSTEM in the same session: `@` at once, then on the
console:

```
1988-12-16 09:35:07 031400B: NOTIS-DS Document Server
           NOTIS-DS ND-100 Version D04
1988-12-16 09:35:07 031400B: NOTIS-DS Document Server
           000047B: No such user name in main directory
1988-12-16 09:35:07 031400B: NOTIS-DS Document Server
           031522B: The Document Server has terminated
```

LIST-RT-DESCRIPTION DSDS then: PASSIVE, ACTUAL equal to INITIAL (132B 133B, NPIT 2B, APIT 1B, RING 1, 40B),
`LAST STARTED: 4 SECS`, CPU time 2 basic units, registers P 074510 X 013264 T 000100 A 0 D 000027 L 013265 S 000044
B 002763. ABORT DSDS afterwards printed nothing and changed nothing. The lane-2 pack has no NOTIS users, so the
program ended at its "No such user name" (which user it looked for was not read). In sintranx a program with a
second segment cannot be started: the RT host (sintranx `src/subsys/nd100/nd100.c` rt_start) gives the program
segment one's words only, and running segment one on page table 2 with segment two on page table 1 needs the nd100x
run library and sintranx. Not built here (ndmonlib BUGS.md M158).

## 9. READ-PROGFILE of a two-bank :PROG (lane 2)

UE-PSERVER-C03:PROG (Bank 1 0 to 153430B, Bank 2 0 to 76762B) onto NEW-SEGMENT segments, then BINARY-DUMP of each to
a :BPUN taken off the pack:

| | WRITE-SEGMENT | LIST-SEGMENT | BINARY-DUMP from 0 |
|---|---|---|---|
| page table 1 | 0 to 277777B, PIT 1 | FIRST PAGE 100B, LENGTH 140B | 0 to 77777B, all equal to Bank 1 |
| after SET-PAGE-TABLE 2 | 0 to 353777B, PIT 1 | - | 0 to 153777B; its first 32243 words equal Bank 2 |

BINARY-DUMP takes no address above 177777B (asked for 0 to 277777B it gave 100000B words), so the bank above
200000B was read from the upper address only: 200000B + 76762B ends in 277777B, 200000B + 153430B in 353777B. So the
bank SET-PAGE-TABLE names goes from 0 and the other from 200000B. Built in ndmonlib (the second bank kept as
`MonRtSegment.upper`).

UE-PSERVER-B00:PROG (`~/sintranx-test/ARCHIVE/SYSTEM-2026-12-09`) is one bank, 0 to 174551B. With it and the other B
files in USER-ENVIRONMENT, UE-LOAD-NO on a copy of the root now runs through its READ-PROGFILE and END-LOAD and stops
at `write-segment ueseg,,,` (MASS ADDR. not kept; M158).

## 10. RT of DSDS and DSBS in sintranx, and DS-BACKUP (copy of the root)

Built from section 8: the nd100x run library starts an RT program with a second segment (`nd100_run_load_rt` with
`Nd100RtImage.words2`; segment one on its normal page table, without the write permit when its protection is RF,
segment two on the alternative page table in the second 64K words, status bit 0 set); sintranx `rt_start` hands it
segment two's words; ndmonlib's RT command starts a program of DSDS's shape (NPIT 2B, APIT 1B, ring 1) and still
stops by name for other shapes with a segment two.

Two fresh copies of the test root, one session each as SYSTEM (the second for DS-BACKUP): `MODE (NOTIS)DS-LOAD-SW-D04:MODE,,,` ran to its end (DSDS
210B/211B, DSBS 212B/213B), LIST-RT-DESCRIPTION DSDS showed INITIAL 210B 211B, NPIT 2B, APIT 1B, RING 1, 40B. `RT DSDS`
and `RT DSBS` gave `@` at once. Neither printed a line (lane 2: the three DSDS lines of section 8). Both ended at once
with a protect violation:

| program | MON 34B at | MON 33B at, A, parameter | then | address |
|---|---|---|---|---|
| DSDS | 074131B | 074251B, 074101B, 1 | STA ,B -200 at 074264B, B 002763B | 002563B |
| DSBS | 073367B | 073507B, 073337B, 1 | STA ,B -200 at 073522B, B 002765B | 002565B |

The parameter was read from the fault dumps (segment one's words at A and at the address there). Both programs ask
MON 33B for page table 1; nd100x always gives page table 2 (the background rule of the manual, which says RT programs
may use any page table), so the store goes to segment one, which may not be written. ndmonlib BUGS.md M161; the 33B
host call is in nd100x `src/ndmon/nd100x_ndmon.c`, not changed here. `(NOTIS)DS-BACKUP-SW-D04` then printed
`041102B: Unknown name (of server or system)` and `Type one character to continue:`, as before: the DS servers are not
running. The lane-2 pack has no NOTIS users, so even there DSDS ended at its "No such user name" (section 8); a run
of DS-BACKUP against running servers has not been seen on either side.

## 11. MON 33B from an RT program with two segments (lane 2, probe PTA)

PTA is an RT program loaded as DS-LOAD-SW-D04 loads DSDS: `SET-PAGE-TABLE 2`, `NEW-SEGMENT 135,1,,,`, `LOAD PTC,135,`
(code), `SET-PAGE-TABLE 1`, `NEW-SEGMENT 136,1,,,`, `LOAD PTD,136,` (data), `CHANGE-RT-DESCRIPTION PTA,50,135,136,,1,2,1`
(NPIT 2B, APIT 1B, ring 1). Both segments start at 0. Word 3 holds 111B in segment one and 555B in segment two.
Two parameter lists: at 1 (segment one: pointer 2, page table 1; segment two: pointer 4, page table 2) and at 5
(segment one: pointer 6, page table 2; segment two: pointer 7, page table 1). Each step loads word 3 through B
(LDA ,B with B 3) and prints it; "bit 0 set" means between BSET ONE SSPTM and BSET ZRO SSPTM.

| run | step | printed | so |
|---|---|---|---|
| 1 | at the start, bit 0 as RT left it | 111 | status bit 0 is 0 at the start |
| 1 | MON 34B, then load | 111 | |
| 1 | MON 33B with list 1, bit 0 as left | 111 | 33B does not set bit 0 |
| 1 | the same, bit 0 set | 555 | alternative table 1: the list was read where it says 1 |
| 1 | MON 34B, MON 33B with list 5, bit 0 set | 111 | alternative table 2 |
| 2 | at the start, bit 0 set | 555 | the alternative table at the start is APIT (1) |
| 2 | MON 33B with list 5 (no 34B), bit 0 set | 555 | page table 1: the list was read in segment two, through the alternative table |
| 2 | MON 33B with list 1, bit 0 set | 111 | page table 2: again read in segment two |

After each run LIST-RT-DESCRIPTION showed ACTUAL `135B 136B 2B 2B 1`: ACTUAL APIT is the page table of the last
33B (INITIAL stays 1B). So for an RT program MON 33B sets the alternative page table to the one in its parameter,
reads the list through the alternative table as it is at the call, and leaves status bit 0 alone; page tables
other than 1 and 2 were not tried. Built in nd100x 638ca77 (ndmonlib BUGS M161): `ndmon_alt_page_table` for an RT
program, and an RT start with two segments now has status bit 0 at 0 (it was 1 in nd100x 356b8a2).

Rerun on a fresh copy of the test root with a local build (sintranx with that nd100x and ndmonlib 559db52 and
up): DS-LOAD runs to its end; `RT DSDS` and `RT DSBS` no longer end at a protect violation. Both now stop at their
first output line: `OutByte (2B) of device 1 from an RT program with nobody logged in on the console: not measured`
(DSDS at P 155740B, DSBS at 155176B, A 15B). On lane 2 DSDS printed its lines on the console, where SYSTEM was logged
in. DS-BACKUP still prints `041102B: Unknown name (of server or system)`.

## 12. Device 1 of an RT program with nobody logged in on the console (lane 2, probe DEV1L)

DEV1L (one segment, ring 2, loaded as REGSA in RTL6) suspends itself for 30 seconds (MON 104B), then writes `X` and
`Y` on device 1 with 2B and prints one line with the return of each (S: skip, N: normal) and A. Run: `RT DEV1L`,
then at once `LOGOUT` on the console (`--EXIT--`). With nobody logged in, the console printed

```
XY
S 000130 S 000131
```

within the next 60 seconds, before ESCAPE was typed. So device 1 of an RT program is the console with nobody logged
in too, the same as with SYSTEM logged in (DEV1A, rt-loading-lane2-2026-12-05.md section 4): the byte on the
console, skip return, A kept. After logging in again, LIST-RT-DESCRIPTION DEV1L showed PASSIVE, LAST STARTED 38 SECS,
P 000044 (after its MON 0). Built in ndmonlib f13ecc3 (2B no longer stops for that case; YAML 2B in both copies).
sintranx needs no change: an RT program's device-1 bytes already go to the console window (nd100.c rt_put) whether
anyone is logged in there or not.

Rerun on a fresh copy of the test root with a local build (sintranx with nd100x e831cb1, which carries 638ca77, and
ndmonlib f13ecc3): DS-LOAD runs to its end. `RT DSDS` prints its banner (`NOTIS-DS ND-100 Version D04`) and, for
DS-DB-DOCUMENTS, DS-DB-TEXTS and DS-DB-NAMES, `031516B: Filen (PACK-ONE:NOTIS-DS)... st{ngdes inte riktigt`
(the file was not closed properly), then stops by name at its first XMSG call: `200B XMSGFunction: XROUT: XSCRS
*DSSERVER with parameter 2 (25) and no parameter 3: not measured`. DSBS prints `031427B: NOTIS-DS Backup Server.` and
its banner, then stops at `XSCRS *BASERVER` the same way. DS-BACKUP still prints `041102B: Unknown name (of server or
system)`, since neither server has its name registered.
