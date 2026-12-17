# DISABLE-ESCAPE-FUNCTION and ENABLE-ESCAPE-FUNCTION, and MON 321B function 5 with changed words (2026-12-10)

Who and where: an nd-lang session. Lane 2 = SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, on
private copies of the nd100x repository's `ND5000.IMG` (the base pack only read). No real ND hardware. Each run
once. Why: IN-CONV-XX-A03 and IN-LINK-XX-B01 stopped in sintranx at MON 317B with the line
`DISABLE-ESCAPE-FUNC,,,` (`not-implemented-stops.md` rows 6 and 8), and 321B function 5 with changed words was
stopped by name (row 8).

Runs:

| Run | Tool | Pack | What |
|---|---|---|---|
| A | `tools/image/lane2-nd100.sh`, RUN_KEYS ESCAPE | base | probes DEFA, DEFB, DEFC, DEFD as SYSTEM on terminal 1 |
| B | `lane2-nd100.sh`, RUN_KEYS ESCAPE | base | probes DEFE, DEFB as SYSTEM |
| C | `tools/image/lane2-commands.sh`, command file `DEF1` | pack of run A | LANE2 on terminal 1, then the telnet terminal |
| D | `lane2-commands.sh`, command file `DEF2`, telnet terminal | pack of run A | LANE2 on terminal 1, SYSTEM on terminal 39 |
| E | `lane2-nd100.sh` | base | probe DEFF as SYSTEM |
| F | `lane2-nd100.sh` | pack after run E | probe DEFG as SYSTEM: a new boot |

Probes in `tools/image/nd100-probes/`: DEFA (317B `DISABLE-ESCAPE-FUNC,,,` then a read of terminal 1), DEFB (only the
read), DEFC (317B `ENABLE-ESCAPE-FUNC,,,` then the read), DEFD (70B `DISABLE-ESCAPE-FUNC,,,` then the read), DEFE
(317B with eight forms one after the other), DEFF and DEFG (321B functions 6 and 5). A read of terminal 1 is "W",
then MON 1 with T 1; the run types ESCAPE: `R000033` means the byte was read (ESCAPE off), `USER BREAK AT` means
ESCAPE broke the program (ESCAPE on). Every call: A the word address of the text, D T X 1 2 3, printed after the
call as the case number, N (back at P+1) or S (the skip), A D T X.

## 1. From an ND-100 program (runs A and B, SYSTEM on terminal 1)

| Probe | Call and text | Return | Printed by SINTRAN | ESCAPE after |
|---|---|---|---|---|
| DEFA | 317B `DISABLE-ESCAPE-FUNC,,,` | N 000022 1 2 3 | nothing | read: `R000033` |
| DEFB (next program) | none | | | read: `R000033` |
| DEFC | 317B `ENABLE-ESCAPE-FUNC,,,` | N 000022 1 2 3 | nothing | `USER BREAK AT 10B` |
| DEFD | 70B `DISABLE-ESCAPE-FUNC,,,` | N 000022 1 2 3 | nothing | read: `R000033` |

ESCAPE stayed off between DEFA and DEFB while FMAC-1408D and BRF-LINKER-C01 ran in between.

DEFE, 317B, each back at P+1 with A the text's address and D T X 1 2 3; the bytes between the case lines, parity
taken off:

    000001: N 000062 ...                          DISABLE-ESCAPE-FUNCTION,1
    000002:ILLEGAL PARAMETER N 000100 ...         DISABLE-ESCAPE-FUNCTION,2
    000003:\r\nILLEGAL PARAMETER\r\n N 000116 ... DISABLE-ESCAPE-FUNCTION,X
    000004:ILLEGAL PARAMETER N 000134 ...         DISABLE-ESCAPE-FUNCTION,0
    000005: N 000152 ...                          DISABLE-ESCAPE-FUNCTION,1,2
    000006: N 000171 ...                          ENABLE-ESCAPE-FUNCTION,,,
    000007:ILLEGAL PARAMETER N 000207 ...         ENABLE-ESCAPE-FUNCTION,2
    000010: N 000225 ...                          ENABLE-ESCAPE-FUNCTION,

DEFB after it: `USER BREAK AT 3B` (ENABLE last). So from a program: no text when carried out, `ILLEGAL PARAMETER`
with no CR LF for a number that is no terminal (0, 2), CR LF on both sides for a text that is no number (X); a
second number is not read.

## 2. At the @ prompt (runs C and D)

Bytes after the echo of the line (the echo ends with CR LF):

| Typed | By | Printed | ESCAPE after |
|---|---|---|---|
| `DISABLE-ESCAPE-FUNC,,,` | LANE2 on 1 | CR LF, `@` | off (PDEFB read it) |
| `ENABLE-ESCAPE-FUNCTION,` | LANE2 on 1 | CR LF, `@` | on |
| `DISABLE-ESCAPE-FUNCTION 0` | LANE2 on 1 | `ILLEGAL PARAMETER` CR LF `@` | |
| `DISABLE-ESCAPE-FUNCTION 2` | LANE2 on 1; SYSTEM on 39 | `ILLEGAL PARAMETER` CR LF `@` | |
| `DISABLE-ESCAPE-FUNCTION 670` | LANE2 on 1 | `ILLEGAL PARAMETER` CR LF `@` (670 is in WHO-IS-ON as SYSTEM, but is no terminal) | |
| `DISABLE-ESCAPE-FUNCTION 1,2` | LANE2 on 1 | CR LF, `@` | |
| `DISABLE-ESCAPE-FUNCTION X` | LANE2 on 1 | CR LF `ILLEGAL PARAMETER` CR LF CR LF `@` | |
| `DISABLE-ESCAPE-FUNCTION 1` | LANE2 on 1 | CR LF, `@` | off |
| `DISABLE-ESCAPE-FUNCTION 39` / `ENABLE-ESCAPE-FUNCTION 39` | LANE2 on 1 (39: SYSTEM logged in) | CR LF `YOU ARE NOT AUTHORIZED TO DO THIS` CR LF CR LF `@` | |
| `DISABLE-ESCAPE-FUNCTION 1` | SYSTEM on 39 | CR LF, `@` | terminal 1: off |
| `ENABLE-ESCAPE-FUNCTION 1` | SYSTEM on 39 | CR LF, `@` | terminal 1: on |

So the rule check comes after the terminal check, the user may change his own terminal, and only SYSTEM another.

## 3. Past the program and past the log-out (runs C and D)

- Off after a program (DEFA, DEFD) or at `@`: still off in the next programs (DEFB, MAC, the linker).
- `DISABLE-ESCAPE-FUNCTION,` by LANE2 on terminal 1, `LOGOUT`, ESCAPE, log-in as LANE2: PDEFB gave `USER BREAK` -
  on again.
- `DISABLE-ESCAPE-FUNCTION 1` by SYSTEM on terminal 39, then LANE2 on terminal 1 `LOGOUT` and log-in again: PDEFB
  gave `USER BREAK` - on again.

Whether the log-out or the next log-in turns it on is not told apart.

## 4. MON 321B function 5 with changed words (runs E and F)

DEFF: function 6 into BUF1 gave the table (023447B, 36B words of 0, the skip, A 6 D 27B T 0); BUF1 word 36B set
to 1234B; function 5 from BUF1: S 000005 000027 000000 X, BUF1 unchanged; function 6 into another buffer: word 36B
1234B. DEFG in a new boot of the pack run E left: function 6 gave 023447B, 0 ... 0, word 36B 1234B. So the change
lasts over a restart, as the worker's MON 164B (save the segment) at 066445B says.

## 5. The S3CP code (L07 carve, `003-S3CP.bin`, base 030000B, bytes swapped for nd100-dis)

Command table rows 100 and 101: DISABLE-ESCAPE-FUNCTION CDESC 075671B, ENABLE-ESCAPE-FUNCTION CEESC 075676B
(`re/command-processor/cmdtable-L07.generated.md`). CDESC stores 1, CEESC 0, as the flag (B-200B); both go to
075701B:

1. 075701B-075703B: AGPAR 035705B reads the terminal number (the same reader as SET-TERMINAL-TYPE). Its other
   return, 075731B (no number), takes the own output datafield (B-146B), or the datafield its word 0 points to
   when word 3 bit 13 is set.
2. 075704B-075714B: LOGPH 010376B finds the number's datafield; 0, or word 3 with bits 5 and 4 both clear, goes
   to 075756B: the text at 033235B through the routine at B-35B (ILLEGAL PARAMETER), then out.
3. 075715B-075727B: a number other than the own terminal (B-147B) with the word B-141B not 2: MON 64B with 25B
   (YOU ARE NOT AUTHORIZED TO DO THIS), then out.
4. 075736B-075747B: the word at datafield -12B (DFLAG) read through 004475B; bit 13 set when the flag is 1, cleared
   when 0; stored through 004515B.
5. 075750B-075753B: word 3 bit 4 set: the routine at 020141B (the TAD driver is told; NPL `CCESC` in
   RP-P2-TAD.NPL: "ROUTINE CALLED FROM ENABLE/DISABLE-ESCAPE COMMANDS ... TO SEND ENABLE/DISABLE ESCAPE").

MON 321B function 8 (066552B): the check at 066600B reads the word B-103B with B = 144200B (from 066657B), so the
word at 144075B, and gives 174B unless it is 2; before that 066571B gives 25B unless word 11B of the area at
144401B is 0 or 1. Stores into B-103B in S3CP: 1 at 061722B, -1 at 066725B and 067010B, 0 at several places; no
store of 2 was found, so where 2 comes from is not read and function 8 stays stopped by name.

## 6. Built

ndmonlib d30fd50, test fix 0c0037b (`src/support/mon_command_line.c` escape_function, `src/support/mon_file_table.c` mon_session_logout,
`src/handlers/mon_321B_UEAdministrator.c`):

- the commands as in sections 1 to 3 at the @ prompt and from an ND-100 program (70B and 317B), another terminal
  (a session's) by SYSTEM, refused for another user at the prompt; ESCAPE on again at the log-out;
- 321B function 5 with any words: the table is kept in `UE-TABLE.JSON` in the SINTRAN root (`{"words": [...]}`,
  37B numbers), function 6 and the check of functions 3 and 4 read it; no file is the carved table.

Still stopped by name: user RT for another terminal; a terminal of the system nobody uses; another terminal from
a program by another user than SYSTEM (not measured: run C had no DEFE as LANE2); "NAME" alone and "NAME 1" from a
program; 321B function 8.

## 7. The programs, each alone, before and after

Each run: a fresh headless sintranx (sintranx 9b8020f built with `make NDMONLIB=<ndmonlib work tree>`, its own
build folder) on a fresh copy of the sintranx test root, logged in as SYSTEM, the program typed at `@`, the monitor-call
log on. "Before" for IN-CONV and IN-LINK is a run on the ndmonlib work tree before this change; "before" for the
other six is `not-implemented-stops.md` row 8 as it stood (they were not run again after ndmonlib 5e144b3).

| Program | Before | After (ndmonlib d30fd50 and 0c0037b in the work tree) |
|---|---|---|
| IN-CONV-XX-A03 | stopped: 317B `DISABLE-ESCAPE-FUNC,,,` (from a program only `NAME,` was built) | ends by itself: `SINTRAN file-error when calling file!`, `(211229:f)in-:init`, `NO SUCH FILE NAME` (the file is not in the test root) |
| IN-LINK-XX-B01 | the same stop | ends by itself: the same text with `(211224:f)in-:init` |
| NEW-SYSTEM | 321B (row 8, not run again) | stops: 70B `DATCL` (not carried out from an ND-100 program) |
| UE-LOGIN-C02 | 321B (row 8) | stops: 70B `LOGOUT` |
| UE-LOGIN-C03 | 321B (row 8) | stops: 70B `LOGOUT` |
| UE-LOGIN-NO-B00 | 321B (row 8) | no stop: waits in 1B InByte for terminal input after its screen (100 s) |
| MULTI-FUNCTION | 321B (row 8) | stops: MON 325B has no ND-100 calling form |
| UE-RUN-C02 | 321B (row 8) | stops: 260B UserControl of another device than 1 from a background program |
| CASTLE (row 6, `ENABLE-ESC-FUNC,,`) | 70B ENABLE-ESCAPE-FUNCTION | gets past it; stops at 70B `ENABLE-TERM-HAND B,,U` (ENABLE-TERMINATION-HANDLING) |
