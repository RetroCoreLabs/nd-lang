# Lane B round 5: phase-1 rows as their users, 64B 33712B, 70B DATCL and CONNECT-FILE (2026-12-14)

sintranx: `~/repos/sintranx` master 685b7bf as checked out, pins ndmonlib 8021df5 and nd100x 5ff5e99, built Debug
into `~/lb5-work/build`. Headless on a copy of round 11's root (`~/lb5-work/root`, no `link` in it), MCP port 5895
(checked free), `--mon-log`. Each row: a new terminal, LOGOUT, ESCAPE, the user and an empty password, the program
name, then HELP, then ESCAPE; every step waited until the terminal had been quiet for 2.5 s (at most 15 s, 30 s for
the start). Lane 2: SINTRAN III VSX/500 L on nd100x (`tools/image/lane2-commands.sh`), one run per user, each with
its own OUT-DIR under `~/lb5-work` and LANE2_TELNET_PORT=auto; the work user was the row's user; only the program
file was put on the pack (and, where named, the file it opens); :BPUN files with LOAD-BINARY.

## The phase-1 rows

| Program | User | Lane 2 | sintranx | Result |
|---|---|---|---|---|
| ACCRT-F00:BPUN | BPUN-FILES | USER BREAK AT 110150B, @ | the same (122B now built, ndmonlib 8021df5) | same as lane 2 |
| COS-FSART-E02:BPUN | UTILITY | ERROR 00 AT 20474; ILLEGAL MONITOR CALL, 142 | the same | same as lane 2 |
| COS-TADADM:BPUN | SYSTEM | ERROR 24 AT 110211; PRIVILEGED INSTRUCTION | the same | same as lane 2 |
| FILE-MAN-EN-C00:PROG | SYSTEM | ERROR 24 AT 1404; PRIVILEGED INSTRUCTION | the same | same as lane 2 |
| XMSG-KERNEL-L03:BPUN | UTILITY | first program of the log-in: nothing in 90 s, ESCAPE: USER BREAK AT 105462B | nothing, no monitor call; ESCAPE: USER BREAK AT 75424B | same as lane 2 (see below) |
| BACKUP-H06:PROG | UTILITY | banner, Ba-sy:, HELP: Command name:, ESCAPE: `_`, Ba-sy: again | the same until ESCAPE, which stopped at 64B with code 33712B | fixed, ndmonlib f60800b (below) |
| COP-VERIFY-H00, FLOPP-TO-WIN-E00, FLOPPY-MON-H01, WINCH-TO-FLO-E00 (:BPUN) | FLOPPY-USER | ERROR 24 PRIVILEGED INSTRUCTION at 11512, 60037, 3, 54214 | the same | same as lane 2 |
| FLOPPY-FU-1986F:BPUN | EMULATOR | ERROR 24 AT 5073 | the same | same as lane 2 |
| MCOPY-HP-1650G:BPUN | BPUN | ERROR 24 AT 5725 | the same | same as lane 2 |

The last three rows are round 4's six :BPUN rows, run again as their round-11 users (round 4 ran them as SYSTEM):
the same addresses as SYSTEM gave.

**BACKUP-H06.** Its first monitor call opens `UE-ERMSG-EN-B:ERR` (SYSTEM's UE-ERMSG-EN-B00:ERR in the test root).
Without that file on the pack lane 2 printed NO SUCH FILE NAME and waited, which is what the row said before; with
it, lane 2 printed the banner `BACKUP-SYSTEM / H06  87.01.17` and `Ba-sy:` as sintranx does. ESCAPE at Ba-sy: made
sintranx stop at 64B WarningMessage with 33712B, a code not measured. Probe `tools/image/nd100-probes/MPBH.MAC`
(lane 2, SYSTEM, one boot): every code 33701B to 33777B printed an empty text, as 33700B. Built in ndmonlib
f60800b (metadata/sintran_error_texts_high.txt); the pin is not moved here.

**XMSG-KERNEL-L03.** The first lane-2 run started it after BACKUP-H06 and COS-FSART-E02 in the same log-in and got
` - STACK OVERFLOW AT 055524B`. Run as the first program after the log-in (OUT-DIR `~/lb5-work/l2-xk`, guest MON
trace on), lane 2 printed nothing for 90 s and ESCAPE gave USER BREAK AT 105462B; the trace shows no monitor call
from the program before the ESCAPE. sintranx, also the first program: no monitor call, ESCAPE gave USER BREAK AT
75424B. So the first-program case is the same. Why the address after ESCAPE differs, and why a run after other
programs reaches the stack overflow, was not measured.

## A bare :BPUN name at @

Lane 2 as BPUN-FILES: `ACCRT-F00` gave `"ACCRT-F00"`, NO SUCH FILE NAME (file ACCRT-F00:BPUN of the user on the
pack). sintranx ran it. That is the owner's extension (2026-12-09, "find and execute :DOM files also. in addition
to prog and bpun"), written in ndmonlib `mon_file_find_program` as not SINTRAN III's behaviour, so it is left as it
is.

## 70B commands from an ND-100 program

The eight programs round 11 stopped at 70B, run again as SYSTEM (PO-STOP-D02 as TCP-IP):

| Program | Now |
|---|---|
| INSTALL-DS-D | gets past SET-LOCAL-MODE; stops on its floppy files (DIRECTORY NOT ENTERED) |
| INSTALL-GAMES-NO | gets past RELEASE-DIRECTORY; DIRECTORY NOT ENTERED (no floppy) |
| INSTALL-UNIQ | its MODE lines fail on `def_user` before DELETE-USER-FILES |
| UE-INST-C07 | gets past LIST-DIRECTORIES-ENTERED, prints its screen |
| PO-STOP-D02 | as TCP-IP: "PO-STOP only allowed from user SYSTEM", as lane 2 |
| NEW-SYSTEM | stopped at DATCL: built (below) |
| UE-RUN-C03 | stopped at CONNECT-FILE ... 90D RX: built (below) |
| FONTLOAD | stops at APPEND-SPOOLING-FILE (not built) |
| UE-LOGIN-NO-B00 | stops at 70B with an empty name (not measured) |

Probes MPBJ and MPBK (lane 2, SYSTEM; D T X loaded 1 2 3):

- DATCL: the date line ` 09.34.24     16 DECEMBER   1988` with no CR LF before or after it, P+1.
- CONNECT-FILE QQJ2:DATA  90D RX: nothing printed, P+1; the same again: an empty line and FILE NUMBER ALREADY USED;
  CONNECT-FILE QQJZZ:DATA 91D RX (no such file): NO SUCH FILE NAME.
- MPBK: after CONNECT-FILE QQK2:DATA  90D RX, CONNECT-FILE QQK3:DATA 132 RX gave FILE NUMBER ALREADY USED and
  133 opened: 90D is the decimal 90, file number 132B.

Built in ndmonlib (DATCL and CONNECT-FILE through 70B from an ND-100 program; a decimal number other than 90D and a
parameter left out stop by name).
