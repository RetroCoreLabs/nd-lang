# The rows of round 55 that do not start (print nothing, stop on a file, END OF FILE at load, SINTRAN error, a part not built), against lane 2 (2026-12-23)

Silent-rows lane (lane 7). Round 55 of the test system (`~/ts55-work`, `res-r55-1.json` and `res-r55-2.json`,
sorted with the runner's own rule, `scripts/runner.py` `kind_of`) against what lane 2 prints for the same
program, started the same way. Lane 2 = SINTRAN III VSX/500 L on nd100x. Run and read by an AI session; no real ND
hardware.

Buckets: "prints nothing" 86 rows, "stops on a file" 26 rows, "END OF FILE at load" 17 rows.

Marks:
- **SAME**: lane 2 prints the same on the user's terminal (for "prints nothing": nothing either).
- **SAME, address**: the same, but a USER BREAK address differs. Lane 2's own runs give different break addresses.
- **DIFFERS**: lane 2 prints something else; the first differing call is named and the row is sent on.
- **set-up**: the difference comes from what the test root holds, not from a MON rule.

"SAME" says the printed text matches. It does not say every call underneath was compared. The ESCAPE answers in
the 34B/33B/27B/323B loop rows differ in places; that is already open as BUGS M129, not counted here.

## Result

| Bucket | Rows | SAME | DIFFERS | set-up only |
|---|---|---|---|---|
| prints nothing | 86 | 86 | 0 | 0 |
| stops on a file | 26 | 20 | 2 (already sent on) | 4 |
| END OF FILE at load | 17 | 17 | 0 | 0 |
| SINTRAN error | 22 | 19 | 3 (already sent on) | 0 |
| a part not built | 3 | - | - | - (all three start in round 56) |

No new first-differing MON call came out of these rows. One small difference was routed: the break address after
ESCAPE in a 104B wait (section "ESCAPE in a 104B wait" below), to MON lane low. It does not move any row to another
bucket.

Round 54 against round 55: the text before HELP is the same in all three buckets, except PICDISP-02, whose first line
lost a dot after the `+` (control bytes taken out; a damaged line on both rounds, not compared on lane 2, NOT
VALIDATED). So the round-54 comparison page holds for round 55.

## Prints nothing (86 rows)

Where lane 2's text comes from:

| Rows | Lane 2 | Source |
|---|---|---|
| PICDISP-04, CC-COM-100, FMAC-1920C, DB-SEGMENT-D:BPUN, DB-GRAFS:BPUN, FILE-EXTRACT, INST-BG-500-C02, INSTALL-TLX-B01, DS-BSSEG-D04:BPUN, DS-DSSEG-D04:BPUN, DS-SUBSTITUTE, WERRA-TEXT-PROC, BG-RAST-C04, MAKEDRL-F02, Z, XBU0001R, UE-RENAME-A01, UEER-RENAME-D00, UE-RUN-NO-B02, UE-MEMAIN-NO-B01, UE-PMAN-NO-B00, UE-FUNC-NO-B01, UE-LOGIN-NO-B00, TELEFIX-A-RECE-C, TELEFIX-A-TRAN-C (25) | nothing on the user's terminal (SAME or SAME, address) | [round54-vs-lane2-2026-12-23.md](round54-vs-lane2-2026-12-23.md) |
| The 34B/33B/27B/323B loop rows: BA-SEG1-D04, BG-PR1/2/3-EN-C04, BG-UI1/2-EN-C04, DRAW1/2/3-B04, DS-SEG1/2-D04, ID-UTIL-B04N, IR-DB/EDIT/SERO/START-SW-G03, NCALC-S2-SW-D03, TF-UTIL-N09, WP-CMD/EDITOR/IO/RES/SPOL-N09, OEB-FIRE2-EN-A00, OEC-EDIT-A00, OES-NEXT-A00, OR-ADUTILITY/COMMAND/DISPLAY/EDITOR/INVEDIT/JULIE/UTILITY-C00, OWS-MAIN/UTIL-B00, PG-BATCH-2/3, PG-EDITOR, PG-JULIE, PG-PAGINATE, PG-UTILITY (-K66), SSY-PSHA/SECO-A05, TLX-RP1-B00, UE-MEUTIL-C03, UE-MEUTIL-NO-B01, UE-PMAN-EXT-C03, FILE-MAN-PRI-B00, FM-SIN-NO-C00, PLANC-100-B-I01 (50) | nothing on the user's terminal. The loop itself was traced on lane 2 only for OEC-EDIT-A00 (27B at 45B, 323B at 303B, then on to 34B/33B) and WP-SPOL-N09 (the same 34B/33B/27B/323B loop, about 10000 rounds in 40 s, laneB `segfil1c`); for the others only the screen was compared | lane-c-round13/14/15 pages, `~/p12-evidence/lane2-silent-compare.tsv`, the plan's M129 row |
| ACCRT-F00:BPUN, COS-FA-SERV-E04, FTP-SERVER-C07, X25-CLEAR-C00, XMSG-KERNEL-L03:BPUN (5) | nothing on the user's terminal | [lane-c-round13-2026-12-14.md](lane-c-round13-2026-12-14.md) |
| TCCOM, TELNET-SERV-B05, XMSG-FIDO-L03, NFS-FSTAD-A00 (4) | nothing on the user's terminal; text on device 2 (the console) | lane-c-round13 |
| VISI-SERVER-A05 (1) | nothing in 60 s; ESCAPE `USER BREAK AT 75276B` | [200b-xmsg-rows-lane2-2026-12-17.md](200b-xmsg-rows-lane2-2026-12-17.md) |
| COS-XFTRA-E02 (UTILITY) (1) | nothing in 60 s, HELP not echoed, ESCAPE `USER BREAK AT 57163B` (sintranx: 57162B) | new lane-2 run, this page: WSL `~/silent-lane/R-COS-XFTRA-E02-c` (typed on the console, logged in as UTILITY, not on terminal 2 as the runner does) |

### Text on device 2

Five rows print on device 2 (SINTRAN's console) on lane 2: TCCOM, TELNET-SERV-B05, XMSG-FIDO-L03, NFS-FSTAD-A00 and
XBU0001R. Read in round 55's MON logs: sintranx also sends their text through 2B OutByte with T=2 (XMSG-FIDO-L03
`...cannot initialize.`, NFS-FSTAD-A00 `...unknown port name`, XBU0001R `...status=21`, TELNET-SERV-B05 and TCCOM
lines of their own). XMSG-FIDO-L03 gets there earlier than lane 2, at 151B (plan question 2). Whether the text
reaches sintranx's console: the round-56 "term1" field is empty for these rows. The core lane found why (reported
to this lane, not read here): device-2 text goes to the Console window (SINTRAN terminal 1), which round 56 did
not open. The runner reads that window from round 57 on.

## Stops on a file (26 rows)

From [round54-vs-lane2-2026-12-23.md](round54-vs-lane2-2026-12-23.md); round 55's text is the same.

- SAME (most also set-up, both sides miss the same file): ACC-S-32-203900A, ACC-S-48-203899B, DATABASE-GENERAT,
  IDB-SIMULATOR, IN-CONV-XX-A03, IN-LINK-XX-B01, IN-NLL-XX-H02, MELD-LINKER, NORA-FRANZ-LINK (the 120B error 132B not
  compared), NORA-LINKER, PICASSO-LINKER, PICDISP-01/02/03/05/06/11/12/22, STAR-TREK (20).
- set-up only: PICDISP-07, -08, -09 (the root holds their TAG-NAMES files under user RT); UE-MEMAIN-C03 (its NDPF
  file is not in the root). Already sent to the core lane.
- DIFFERS: INSTALL-DS-D (`NO SUCH PAGE`, 317B/321B) and UE-RUN-C03 (317B error text, BUGS M192). Already sent to the
  MON lane high (200B and up).

## END OF FILE at load (17 rows)

All 17 SAME: lane 2 also prints `END OF FILE` and goes back to @ (application lane, `~/app-l2/bp53`, written in
the plan by nd-lang 52e609af4): ENCOS-SER-B0..B3-B01, ENCOSE0-DUMP, XDA0002 (UTILITY); TCP-SER-B0..B3-D02 (TCP-IP);
FS, CONFIGURATIO-C08 (RONNY); DMAC-1915G, INSTRUCTION-B, MEMTOF-2326A, RTC (BPUN-FILES); RONNY (SYSTEM).

## SINTRAN error (22 rows)

From [round54-vs-lane2-2026-12-23.md](round54-vs-lane2-2026-12-23.md), and for four rows not on that page:

- SAME there (15): ACCOUN-SERV-PROG, COP-VERIFY-H00, COS-TADADM, DEBUGGER, DEBUGGER-F01, DS-BDSEG-D04, DS-DDSEG-D04,
  FILE-MAN-EN-C00, FLOPP-TO-WIN-E00, FLOPPY-FU-1986F, FLOPPY-MON-H01, INSTALL-FH-C01, MCOPY-HP-1650G, TEST-REAL
  (set-up: neither pack has the segment), WINCH-TO-FLO-E00.
- SAME, from other lane-2 pages (4):
  - COS-COSP-VSX-E02, COS-FSART-E02 and XMSG-XROUT-L03: `ERROR 00 AT ...; ILLEGAL MONITOR CALL`, `142`. Lane 2 ends
    the program at 142B with these registers (probes ERMA, ERMB, ERMC, [142b-lane2-2026-12-17.md](142b-lane2-2026-12-17.md)).
  - TCPP-D02: lane 2 (on the console) prints the banner `COSMOS TCP/IP Gateway for Ethernet II ...`, then
    `ERROR 00 AT 102321; ILLEGAL MONITOR CALL`, `125` ([monb8-2026-12-14.md](monb8-2026-12-14.md)). sintranx shows no
    banner on the user's terminal, but its round-55 MON log has the banner as 71 calls of 2B OutByte, all with
    T=2 (device 2, the console), before 125B ends the program. So the banner goes to the console on both sides.
- DIFFERS, already sent on (3): DMAC-1915E and F32-MAC-1628C (the ERROR 24 address case, core lane), UE-PSERVER-C03
  (set-up of the profile database, core lane).

## A part not built (3 rows)

ID-SETLNG-1-B03, ND-500-MON-J and PLANC-100-C stopped in round 55 by name after 60B N500M 15B (the ESC restart
address, BUGS M190). The restart registers were measured since (ndmonlib e1d36fd). In round 56 all three are
"starts" again (they wait in 1B InByte). Nothing to route.

## ESCAPE in a 104B wait: the break address is one word too low on sintranx

COS-XFTRA-E02 (UTILITY) waits in 104B SuspendProgram. In the round-55 MON log, records #14-#16 read
`MON 104B SuspendProgram return to 057163B` ("return waits, the call is made again after the wait"), so the MON
instruction is at 057162B.

| Run | ESCAPE after | Break address |
|---|---|---|
| sintranx rounds 50-56 | the runner's steps | `USER BREAK AT 57162B` every round |
| lane 2, `~/silent-lane/R-COS-XFTRA-E02-c` | about 80 s | `USER BREAK AT 57163B` |
| lane 2, `~/silent-lane/R-COS-XFTRA-E02-d` | 15 s | `USER BREAK AT 57163B` |
| lane 2, `~/silent-lane/R-COS-XFTRA-E02-e` | 120 s | `USER BREAK AT 57163B` |

Lane 2 gives the same address in every run, so this is not timing. Lane 2 reports the word after the MON (the
call's return address), and sintranx reports the MON itself. FTP-SERVER-C07, also waiting in 104B, shows the same
gap: lane 2 100065B, sintranx 100064B ([lane-c-round13-2026-12-14.md](lane-c-round13-2026-12-14.md)). A wait in
1B InByte gives the same address on both sides (CC-COM-100, 154020B). Why sintranx gives the lower address is NOT
VALIDATED in the code. Sent to MON lane low. No row changes bucket: both rows print nothing on both sides.

The lane-2 runs were typed on the console (terminal 1) logged in as UTILITY, not on terminal 2 as the round runner
does. A first try on terminal 2 got `SYSTEM UNAVAILABLE`, because SET-AVAILABLE is refused for UTILITY.

## ESCAPE in another program after ND-500-MON-J's 60B: sintranx restarts, lane 2 breaks

Round 56, group g5897-02: ND-500-MON-J runs on terminal 39 and stays at its `ND-5000:` prompt. It is the only
program of the group that makes 60B (2 calls in its MON log). PLANC-100-C (terminal 48) and ID-SETLNG-1-B03
(terminal 42) start later, make no 60B, and their ESCAPE gives `- STACK OVERFLOW AT 000016B` and
`- STACK OVERFLOW AT 002355B`. ID-SETLNG-1-B03's log: #57 1B InByte waits, #58 1B InByte returns "P+1, error 0B",
then the program's own stack-overflow text and 0B. In round 55 both stopped by name on "ESCAPE after N500M (60B)
15B set the ESC restart address 000011", again with no 60B of their own.

Read in ndmonlib (ff896c6): `include/ndmon/mon_nd500_state.h` keeps the ESC restart address (`break_addr`,
SGBRKADR) per ND-500 CPU in the one system record, not per program or terminal ("When SINTRAN clears it is not
measured", BUGS M190).

| Run | ESCAPE answer |
|---|---|
| sintranx round 56, PLANC-100-C | `- STACK OVERFLOW AT 000016B`, @ |
| sintranx round 56, ID-SETLNG-1-B03 | `- STACK OVERFLOW AT 002355B`, @ |
| lane 2, `~/silent-lane/R-LEAK`: ND-500-MON-J at `ND-5000:` on the console; PLANC-100-C, HELP, ESCAPE on terminal 2 as SYSTEM | `USER BREAK AT 2176B`, @ |
| lane 2, `~/silent-lane/R-ID-SETLNG`: ID-SETLNG-1-B03 alone, ESCAPE at `:PROG file name (:PROG):` | `USER BREAK AT 2176B`, @ |

Sent to MON lane high, which owns M190. Rows: PLANC-100-C, ID-SETLNG-1-B03. Both count as "starts", so no bucket
changes. MON lane high ran the same commands with the guest MON trace on (WSL `~/laneH-keep/m2-leak`; reported to
this lane, not read here): ND-500-MON-J had made 60B 15B (`emulator.err` line 100709) before the ESCAPE, and
PLANC-100-C on the other terminal still gave `USER BREAK AT 2176B`. ndmonlib 20d84f9 keeps the terminal of 15B,
so an ESCAPE on another terminal is an ordinary break. The two rows change once the pins move.

## Round 56

Round 56 (`~/ts56-work`, all 253 rows, terminal type 0: no DEVICES.JSON) against round 55, with the core lane's
`compare.py` and the text before HELP:

| Row | Round 55 | Round 56 | Lane 2 | Mark |
|---|---|---|---|---|
| ID-SETLNG-1-B03, PLANC-100-C | a part not built | starts; ESCAPE gives `- STACK OVERFLOW AT ...` | `USER BREAK AT 2176B` | DIFFERS: the 60B section above (MON lane high, ndmonlib 20d84f9) |
| ND-500-MON-J | a part not built | starts; ESCAPE gives `ND-5000:` again | not compared | - |
| STAR-TREK (GAMES) | stops on a file (NO SUCH FILE NAME, type 93) | starts: `Terminal types are:` and its list | the same list at the pack's own type (lane B, WSL `~/laneB-keep/qstar2`) | SAME |
| UE-RUN-C03 (USER-ENVIRONMENT) | stops on a file | starts: `Available terminal types are:`, `This terminal type is unknown` after HELP, ESCAPE `USER BREAK AT 156566B` | the same, `USER BREAK AT 156566B` (WSL `~/silent-lane/R-UE1`) | SAME |
| UE-MEMAIN-C03 (USER-ENVIRONMENT) | stops on a file | starts: the same terminal-type question, ESCAPE `USER BREAK AT 134212B` | the same, `USER BREAK AT 134212B` (`~/silent-lane/R-UE1`) | SAME |
| PICDISP-02, UE-PMAN-NO-B00, UE-RUN-NO-B02 | - | the same kind; a stray character or `@` more in the text | - | not a change of what the program prints (control bytes and the prompt) |

STAR-TREK, UE-RUN-C03 and UE-MEMAIN-C03 changed because round 56 ran at terminal type 0, not because sintranx
changed. Round 57 goes back to type 93. Lane 2's two UE runs were typed on the console as USER-ENVIRONMENT, at the
pack's own terminal type (none set).
## The small text differences, byte for byte

| Item | sintranx (round 56) | Lane 2, raw bytes | Cause | Mark |
|---|---|---|---|---|
| PICDISP-02: the bytes after `+` change from round to round (`03 0F 09 09` round 55, `03 11 29 0B` round 56) | call #14 113B GetCurrentTime gives sec 021B, min 051B, hour 013B (the run began 11:41:17); the program then sends words through 2B, high byte first: `000000B 025403B ("+" 03) 000021B 000051B 000013B` | `+`, 003B, 071B, 042B, 011B (09:34:57 on lane 2's clock), WSL `~/silent-lane/R-PIC` | the program prints a binary time stamp | SAME |
| UE-PMAN-NO-B00, UE-RUN-NO-B02: an `@` more, or `"ELP" NO SUCH FILE NAME` | the same bytes in rounds 55 and 56; only when the program ended against the typed HELP moved | UE-PMAN-NO-B00 on terminal 2: name, CR LF, CR LF, CR LF, CR LF, `@`, the same as round 56 (`~/silent-lane/R-PMAN`) | timing of the runner's steps | SAME |
| ID-TSSERVER-B03, ID-USSERVER-B03 ([notis-lane-2026-12-23.md](notis-lane-2026-12-23.md)): lane 2 prints one `@` more at ESCAPE | 107 rows end their HELP step at `COMMAND: `; their ESCAPE step got no bytes, and the terminal is not at @ after it | `COMMAND: `, ESCAPE, CR LF, `@` (WSL `~/notis-lane/l2/n4/session.log`) | read in sintranx 64fc3cf `src/shell/shell.c` `read_answer`: a key that is neither printing nor an editing key is skipped, so ESCAPE never leaves a command's question; the @ prompt itself handles ESCAPE (line 1270) | DIFFERS: sent to the core lane |
| The extra CR LF before @ ([mon36-lane2-2026-12-14.md](mon36-lane2-2026-12-14.md)) | ACCOUN-SERV-PROG: name, CR LF, CR LF, `  ERROR 24 AT  67402; PRIVILEGED INSTRUCTION`, CR LF three times, `@`. COS-COSP-VSX-E02: `    142`, CR LF, CR LF, `@` | ACCOUN-SERV-PROG on terminal 2: the same bytes (`~/silent-lane/R-CRLF`); ILLEGAL MONITOR CALL: `    105`, CR LF, CR LF, `@` (mon36) | fixed in round 36 (ndmonlib 333922f, f66e3f3) | SAME in round 56 |

The ESCAPE item touches the ESCAPE text of every row whose program ends before HELP. No row changes bucket,
because the counting rule stops at the first @. Not measured: ESCAPE at the questions of other commands (the
lane-2 bytes are for HELP only).

## Round 57: the first 1B, UE-MEMAIN-C03 to its end, and two ESCAPE prompts

**The first 1B of a program reads device 0 and gives CR at once, on both sides.** 40 programs in round 57 got a CR
(215B) at their first 1B InByte. On lane 2, with breakpoints on the call and on both returns (P+1 and P+2):

| Program | Call | T | Lane 2 | sintranx |
|---|---|---|---|---|
| UE-MEMAIN-C03 | 134212B | 0 | skip return 134214B, A=215B, at once | the same (call #9) |
| CC-COM-100 | 157663B | 0 | skip return 157665B, A=215B, at once | the same |
| GREP | 044727B | 0 | skip return 044731B, A=215B, at once | the same |

This matches ndmonlib's device-0 handling and probe MONPN ([nd100-compilers-shell-2026-11-30.md](nd100-compilers-shell-2026-11-30.md)
section 9). An earlier reading of "it waits for a key" came from a breakpoint at the error return only, and is
withdrawn. KERMIT was not run (three of three agree).

**UE-MEMAIN-C03 does the same on both sides.** Lane 2 run with breakpoints on sintranx's call sites from call #10 on,
at terminal type 93 (WSL `~/silent-lane/R-DBG2-UE-MEMAIN-C03`):

- #10 to #59 reach the same sites with the same inputs, apart from #14 (263B GetDeviceType), which lane 2 does not
  call. Why is NOT VALIDATED (lane 2 runs on terminal 1, sintranx on 52).
- #36 317B runs `TERMINAL-MODE,,,N,,''` on both sides.
- #59 50B opens `(USER-ENVIRONMENT)UE-ME-EN-C` type NDPF: error 56B on both sides (no such file under that user),
  and #95 64B warns with 56B.
- Lane 2 then prints the same box as sintranx: `UE Menu Editor. Error in: Open NDPF file`, `NO SUCH FILE NAME`,
  `Press any key to contin...`, and reaches 310B In8AndFlag at 167130B (sintranx #108).

**XMSG, parked** (not built; Ronny's rule on XMSG). Two answers differ in UE-MEMAIN-C03's XMSG calls (MON 200B at
145727B); the program goes on the same way after both:

| Call | In | sintranx | Lane 2 |
|---|---|---|---|
| #52 | T=12B, A=161610B | A=1, T=1 | A=11B, T=1 |
| #55 | T=040015B, A=1, D=1777B | T=2, A=020300B, D=161610B, X=112B | first T=0, A=11B, D=1777B, X=1; the program calls again and gets T=2, A=022251B, D=161616B, X=112B |

The message buffer address differs too (161616B against 161610B). What the values mean is NOT VALIDATED.

**The round-lane-2 trap.** Round 57's lane-2 run of UE-MEMAIN-C03 showed nothing, because ESCAPE was typed before
lane 2 had printed: the box came only after a long wait (the empty first XMSG receive above). With 300 s before
ESCAPE it prints. Every "prints nothing" row whose lane-2 reference was a quick ESCAPE has to be run again with a long
wait before ESCAPE.

**Two ESCAPE prompts built in sintranx (7cf85fb):** ESCAPE at the RT LOADER's `*` gives CR LF and `@` (Lane B's lane-2
runs qesc1..3); ESCAPE at the log-in PASSWORD question gives CR LF and `ENTER ` again (it already did in ndmonlib's
log-in; now tested). The BEL bytes lane 2 sends after a later empty RETURN at ENTER are not explained and not tested.

## Round 57 re-run: the quick-ESCAPE rows with a 300 s wait

Every "prints nothing" row in this lane's half had a lane-2 reference that typed ESCAPE about 2 s after the console
went quiet. Each was run again on lane 2 (SINTRAN III VSX/500 L on nd100x, one pack copy at a time): the program
name (or `LOAD-BINARY name`), 300 s, then ESCAPE twice. After rows that ignore ESCAPE spoiled the rows behind them in
the same boot, those rows were run alone. The sintranx side is round 57's own record. Transcripts:
`~/silent-lane/r57re/jobNN/transcript.txt` (WSL, kept until the batch is written up). All typed lines were echoed
back as typed (46 of 46 that were typed at a prompt).

**What each side prints is the same in every row but one** (BG-RAST-C04). ESCAPE differs in more:

| Row (user) | Prints in 300 s | ESCAPE, lane 2 | ESCAPE, sintranx | Verdict |
|---|---|---|---|---|
| the other 14 rows of job00..job16 (named in the group reports to the coordinator) | nothing, both | the same on both sides | the same on both sides | SAME |
| IR-EDIT-SW-G03, OEC-EDIT-A00, PLANC-100-B-I01 | nothing, both | USER BREAK (304B, 37377B, 37246B) | not taken | SAME print; ESCAPE is M129 |
| PG-EDITOR-K66, TF-UTIL-N09, UE-MEUTIL-C03, OR-JULIE-C00 | nothing, both | not taken | not taken | SAME |
| TELEFIX-A-RECE-C, TELEFIX-A-TRAN-C | nothing; one empty line after ESCAPE on lane 2 | not taken | not taken | SAME (the empty line was recorded before) |
| VISI-SERVER-A05 (ND-OPERATIONS) | nothing, both | USER BREAK AT 75276B | not taken: 267B TimeOut called again forever | DIFFERS at 267B, fixed in ndmonlib 180f8f0; printed address is BUGS M194 |
| ACCRT-F00 (BPUN) | USER BREAK AT 110150B at once, both (134B) | | | SAME |
| DB-GRAFS, DB-SEGMENT-D, DS-BSSEG-D04, DS-DSSEG-D04 (BPUN) | nothing, both | USER BREAK | USER BREAK | SAME, break address differs |
| FILE-EXTRACT (CVS) | nothing, both | USER BREAK AT 152273B | USER BREAK AT 143100B | SAME, address differs (no MON calls in its loop) |
| DS-SUBSTITUTE (NOTIS) | nothing, both | USER BREAK AT 24562B | USER BREAK AT 24562B | SAME |
| WP-SPOL-N09 (NOTIS) | nothing, both | USER BREAK AT 37363B | USER BREAK AT 21B | SAME, address differs |
| SSY-PSHA-A05, SSY-SECO-A05, BA-SEG1-D04, BG-UI1-EN-C04, DRAW1/2/3-B04, ID-UTIL-B04N, IR-SERO-SW-G03, WP-CMD-N09, WP-EDITOR-N09, WP-IO-N09, WP-RES-N09 | nothing, both | not taken | USER BREAK (loop of 34B/33B or 27B) | SAME print; ESCAPE is M129 (sent to MON lane high) |
| BG-RAST-C04 (NOTIS) | lane 2 nothing; sintranx ends at once with `@` | `@` | (already ended) | DIFFERS: the terminal number, see below |

**BG-RAST-C04, measured with the debugger on lane 2.** Calls #11 to #19 have the same inputs and outputs on both
sides as far as checked (#17 1B with T=0 gets A=215B and the skip return on both). #19 is 143B ExecutionInfo at
071603B with A=0, T=1, X=54B:

| | D | T | X |
|---|---|---|---|
| lane 2 | 1 | 1 | 11B |
| sintranx | 62B | 62B | 17B |

62B is 50, the terminal sintranx ran the row on (T50); 1 is the console lane 2 runs on. After it the program takes
another path: on sintranx 43B CloseFile and 0B (ends); on lane 2 it computes for more than 65000 instructions and
makes its next call through `EXR SL` at 106033B, and waits there. So this is the console-against-terminal limit of
the comparison, like UE-PMAN-NO-B00 and UE-RUN-NO-B02 at 143B, not a shown sintranx fault. What X holds
(11B against 17B) and which call waits at 106033B are NOT VALIDATED. A fair comparison needs both sides on the same
terminal number.

The 31 rows of job29 to job35 were run by the instruction lane the same way (nd100-instruction-diffs-2026-12-23.md
section 15). As it reports them: four print on lane 2 where round 57's sintranx printed nothing. NFS-FSTAD-A00 and
XMSG-FIDO-L03 are parked with XMSG, and TCCOM is parked with the network. XBU0001R (`Text=Rutinfel, status=21`) has
a cause that is NOT VALIDATED. The other 27 are SAME. These are that lane's results; this lane has not checked them.

## Enter counts: who writes them on lane 2 (2026-12-24)

Lane 2 (SINTRAN III VSX/500 L on nd100x), its own debugger port, private pack copies. Measured with
physical write watches and instruction breakpoints set before the CPU started. Disassembly taken at the
stops. Hit logs: WSL `~/silent-lane/pc4.hits`, `pc5.hits` and `pc6.hits`.

**First, the watch itself.** A physical write watch works when it is set as `P:<octal word>`: a word seen
changing (010741) stopped the CPU at P=010761 with EA=010741. The form `phys:<octal>` does not work.
setDataBreakpoints refuses it, and dataBreakpointInfo and libdap's memoryReference parser read the
number as decimal. That is nd100x BUGS.md D12. It is why the earlier watches here never fired.

**Where the count lives.** All the code below runs on level 1 (PCR 021606B), in segment 006-S3FS (the file
system). It works on one user entry copied to virtual 007575 (`X`=007550B, word `,X 25`). After each change,
MOVEW at P=001337 (resident common code) copies the 32-word entry into the directory block buffer
(phys 1076000 for SYSTEM, 1076240 for RT in these runs).

| What | Code (006-S3FS) | Routine (L07 FILSYS symbols) | What it does |
|---|---|---|---|
| reset | 062114-062116 `LDA ,X 25` / `AND 60` / `STA ,X 25` | JNALL (062061), called from SBTPH | loops over every user entry and clears the count byte |
| +1 | 114542-114551 `LDA ,X 25` / `AAA 1` / `AND 63` / ... / `STA ,X 25` | ENUSE (114361); entries MENSY 114350, MRENU 114353, ENSYS 114356 | adds 1 to the count byte, flag byte kept |
| -1 | 115057-115066 the same with `AAA -1` / `AND 124` / `AND 122` | RLUSE (115020); entry RRLUS 115016 | takes 1 off |

**Boot sequence** (seconds from CPU start, run pc6):

| Time | Change | Who calls it (from the carve's caller lists and the NPL source) |
|---|---|---|
| 13.8-17.7 s | every user 0, in directory order (SYSTEM, FLOPPY-USER, UTILITY, BPUN-FILES, SCRATCH, RT, ...) | JNALL, called from SBTPH. Which start-up step calls SBTPH: NOT VALIDATED |
| 20.1 s | SYSTEM +1 | ENUSE through one of its entries. MENSY is called by OPSCR, OLDOP and CRALF (file opens) |
| 21.1 s | SYSTEM -1 | RLUSE. Its callers include FCLOS (file close). So the pair is one file opened as SYSTEM and closed again: GUESS, NOT VALIDATED |
| 21.7 s | RT +1 | ENSYS, called from ENTRCORE (07-SINB-X.NPL 15.3, `X:="RTUS"; CALL FILSYS(ENSYS)`), the core part of RTENTER. Its flag RTENFL stops a second enter, so RT is never left. That RTENTER comes from the initial commands: NOT VALIDATED |
| 23.3 s / 24.3 s | SYSTEM +1, then -1 | the same open-and-close pair as at 20.1 s: GUESS, NOT VALIDATED |
| 25.2 s | SYSTEM +1, kept | the batch processor. LOAD-MODE:BATC (run by the initial commands, BATCH and APPEND-BATCH 1) begins `@ENTER SYSTEM,,,`. Its output says "USER SYSTEM ENTERED", and the job stays (TERM-STAT shows 670 SYSTEM HOLD). That this is the enter at 25.2 s: NOT VALIDATED (no caller address taken) |
| 52.4 s | SYSTEM +1 (to 2) | the console log-in by lane2-commands |

After the start-up SYSTEM is 1, RT is 1 and every other user is 0. A log-in adds 1 and a log-out takes 1 off,
at the same two places (seen for terminal-2 log-ins, run pc4). Breakpoints at 114551 and 115067 also
stopped under PCR 004404B, from another program at the same address, so the condition `PIL == 1` alone
does not tell the two apart.

Not done: the callers' return addresses at each stop, which would settle the NOT VALIDATED rows; when the
directory block reaches the disc.

## Who calls the enter and leave code during a lane-2 boot (2026-12-24)

How it was measured: three boots of lane 2 (SINTRAN III VSX/500 L on nd100x), each with instruction
breakpoints on interrupt level 1 (`PIL == 1`). At every stop the run read P, L, the registers, the
three words before L, and SYSTEM's working entry. File-system routine stops were kept only under
PCR 021606B (the file-system segment 006-S3FS). Logs are in WSL `~/silent-lane/pc8.hits` and
`~/silent-lane/pc9.hits`.

**The resident gate.** Calls from the command processor reach the file system through a resident
gate. Inside the file system, L is always `016615`, the gate's own return point. The real caller is
the L that the gate receives at `016563` (`RADD CLD SL DX`). Each such call has the same shape in the
caller: `LDX name / JPL I gate / <file-system routine address>`. At every stop the three words read
from memory match the 003-S3CP carve word for word, so these callers are in segment 003-S3CP (the
command processor), PCR 045606B.

| Time (pc9) | Caller in 003-S3CP (return address) | File-system routine called | X | Result |
|---|---|---|---|---|
| 18.8 s | 051725 (the CMMON call, routine address from B-177) | ENDIR 140176 | 140176 | enters the main directory; inside it the per-user loop at 140510-140515 runs and JNALL is called from 140651 (pc8, L=140652): the enter-count reset |
| 21.2 s | 106456 | ENSYS 114356 | 145414 | SYSTEM 0 -> 1 (first pair) |
| 24.8 s | CLOFI (file close), inside the file system | - | 145116 | |
| 25.5 s | 106530 | RLUSE 115020 | 0 | SYSTEM 1 -> 0 |
| 27.4 s | 073327 | ENSYS 114356 | 010015 | RT 0 -> 1 |
| 31.0 s | 061456 | ENSYS 114356 | 145414 | SYSTEM 0 -> 1 (second pair) |
| 34.3-35.3 s | CLOFI twice, MENSY from OLDOP (103226) | - | | count stays 1 |
| 36.6 s | 061576 | RLUSE 115020 | 0 | SYSTEM 1 -> 0 |
| 38.7 s | 061676 | ENFUS 114340 | 145116 | SYSTEM 0 -> 1: this one stays. This is read as the batch log-in (`@ENTER SYSTEM` from the initial commands): NOT VALIDATED beyond its place, just before `061721` B-103 := 1 (batch job), item 5 of the command-processor carve |
| 39.8 s | 061716 | DOPSC 072161 (open scratch file), then MENSY from OPSCR 072212 | 145401 | count stays 1 |
| 78.4 s | 061153 | ENFUS 114340 | 144744 | console log-in, SYSTEM 1 -> 2; then 061242 DOPSC |

Answers to the three questions:
1. **Which step calls SBTPH:** SBTPH (140515) is not a separate routine here. It is the
   continuation of ENDIR (ENDIR jumps into it, carve ROUTINE-INDEX). ENDIR is called once, by the
   command processor at 003-S3CP 051725, at the start of boot, before any user enter. JNALL is called
   from 140651, inside that code.
2. **RTENTER:** corrected the same day. The RT enter **is** the RTENTER command. The caller at
   003-S3CP 073327 is inside a routine at 073313 that matches ENTRCORE (07-SINB-X 15.3) step for
   step. It saves X and L. It tests an RT-entered flag (word 004267) and skip-returns at once if
   that is not 0. It calls a segment changer with T=5, then takes a lock. It sets X=010015 (the
   word holding 'RT') and calls FILSYS(ENSYS) through the resident gate 016561. On success it steps
   up the return address and the flag. Then it unlocks, changes the segment back and returns.
   073313 is called from 073304, inside the routine at 073276. The command table names that
   routine: entry 48 at 052377 is `RTENTER`, routine 073276, label ENTRT
   (command-processor/cmdtable-L07.generated.md). The 07-SINB-X listing places ENTRCORE at 061453,
   but this image has it at 073313 in S3CP. Earlier on this page it read "does not go through
   ENTRCORE"; that was wrong. Whether RTENTER is one of the initial commands: NOT VALIDATED. The
   console does not echo initial commands. "BATCH NUMBER = 1" (from the initial BATCH command) is
   printed before the banner, so the initial commands were already running at 27.4 s. The earlier
   sentence "so it does not come from the initial-commands file" was a timing guess and is
   withdrawn. Reading the initial-command list on lane 2 settles it.
3. **SYSTEM's two +1/-1 pairs:** both are ENSYS ... RLUSE with X=145414, made by the command
   processor. Pair 1 is at 106456/106530. Pair 2 is at 061456/061576, with file closes and an OLDOP
   (open an old file) inside it, just before the batch log-in at 061676. What X=145414 points at, and
   which file is opened inside pair 2: NOT VALIDATED (the text at X read through the level-1 virtual
   map was not readable). The 0612xx-0620xx labels in SYMBOL-2-LIST (BD01R ... BD20W) are a regular
   13-octal-word table from another segment, and they are not used as names here.

### What runs RTENTER at boot (2026-12-24, lane-2 boot pc10)

- **The initial-command list** has no RTENTER. It was read offline from the lane-2 base pack
  (`~/repos/nd100x/ND5000.IMG`), using NDInsight SINTRAN/OS/26-INITIAL-COMMAND-BUFFER-ON-DISK.md.
  The list is the buffer at INIBU (074123), in the command segment's copy inside
  (SYSTEM)SEGFIL0:DATA: segment-table page 1275, segment 3, MADR 1408, byte 0x2C90A6, length cell
  120. It holds:
  - `ENTER-DIRECTORY PACK-ONE DISC-75MB-1 0`
  - `SET-ERROR-DEVICE 1`
  - `1BATCH` (exactly as decoded; read as BATCH with one stray byte: NOT VALIDATED)
  - `APPEND-BATCH 1 (SYSTEM)LOAD-MODE:BATC SYSTEM-OUTPUT-1`
- **(SYSTEM)LOAD-MODE:BATC** has no RTENTER either.
- **The breakpoint at ENTRT (073276)** stopped once, at 13.9 s, with L=106534 and RTREF=147421. It
  went on into ENTRCORE (073313), with L=073305.
- **So the start-up routine in 003-S3CP calls ENTRT itself, at 106533; RTENTER is not run as a
  typed command.** That routine (106422-106540) works in this order:
  1. It enters SYSTEM: CALL FILSYS(ENSYS) at 106456 (the first SYSTEM pair's +1).
  2. It walks a text whose commands end with `'` (the LBYT loop at 106465-106523) and runs each one
     with MON 70 (run a command), at 106452 and 106521. That is the initial-command buffer's format.
     That the text is INIBU is NOT VALIDATED, because the byte pointer was not traced.
  3. It leaves SYSTEM: CALL FILSYS(RLUSE) at 106530 (the first pair's -1).
  4. It calls ENTRT at 106533: RT +1.
  5. It does MON 104 (HOLD) at 106536.
- RTREF=147421 is CSTCK in the L07 symbol lists. Which RT program that names: NOT VALIDATED.

## "Differs (20)" rechecked on the current binary (2026-12-24)

How it was measured:
- **sintranx:** a private copy of `~/m2-sxpin/sintranx`, with a fresh copy of the test root for each
  program and the XMSG link removed. No window (`SDL_VIDEODRIVER=dummy`), `--mon-log`. Each program was
  run on the Console window logged in as SYSTEM (terminal 1, the same kind of terminal as the lane-2
  runs). Steps: type the name, wait 25 s, ESCAPE, wait 20 s, ESCAPE, wait 10 s. Raw bytes were read
  from the MCP and are kept in WSL `~/silent-lane/p2/<NAME>.json`.
- **Lane 2:** the bytes kept in `escape-user-break-lane2-2026-12-20.md` and
  `p2-3-to-p2-7-lane2-2026-12-20.md`, plus two raw session.logs. One is a new GREP run, WSL
  `~/silent-lane/pg1/run`. The other is another lane's kept NFS-PLACE-PC-A00 console run, WSL
  `~/insn-lane/pn/S3/session.log`, which was only read. No new lane-2 run was made beyond GREP, because
  commit charge was 139.8 GB.

| Row | Program | Now | sintranx now | lane 2 |
|---|---|---|---|---|
| P2-1 | GREP, FONTLOAD | changed, still differs | `\r\nUSER BREAK AT    2176B\r\n\r\n@`, then `\r\n@` | `\r\nUSER BREAK AT    2176B\r\n@`, then `\r\n@` |
| P2-1 (echo) | TLX-RP1-B00, OR-INVEDIT-C00, PG-BATCH-2-K66, PG-UTILITY-K66 | now same (no ESC byte) | an ESCAPE not taken writes nothing | nothing |
| P2-2 | OR-INVEDIT-C00, PG-BATCH-2/3-K66, PG-JULIE-K66, PG-UTILITY-K66 | still differs, depends on timing (as before) | breaks at 302B; nothing, nothing; nothing, then 22B; 20B; nothing, nothing | mostly not taken (12-20) |
| (sweep) | CC-COM-100 | same | `USER BREAK AT  154020B` | the same |
| (sweep) | FMAC-1920C, PG-EDITOR-K66 | same kind, depends on timing | 36450B; nothing, nothing | 54300B or 144046B; nothing, then 304B or 37313B |
| P2-3 | NFS-PLACE-PC/PM/FS-A00 | changed, still differs | name, then `\r\n` four times, `NO SUCH USER NAME IN MAIN DIRECTORY\r\nNFSPC RT : Error 39D\r\n\r\n@` | name, then `\r\n` three times, the same lines |
| P2-4 | ACC-S-32-203900A, ACC-S-48-203899B, CPU-TYPE | now same | the message, `@`, then the `ERROR   * 15B:35B * <date> * BAK01.66154B` block (CPU-TYPE `BAK01.215B`) | the same; only the date differs, from the clock |
| P2-5 | IDB-XREF | changed, still differs | `status is  \r\n`: the NUL is gone and nothing is written in its place | `status is  2` |
| P2-6 | TCCOM | now same on terminal 1 | its loop text on the Console (the error device), then `USER BREAK AT  116351B` | the loop text on terminal 1 (the break address is not kept) |
| P2-7 | FILE-PATCHER | changed, still differs | gets past DDBTABLES-C, sets up the screen and shows `FP:` | asks `What is your terminal type?` |

Notes:
- P2-1, rechecked 2026-12-24 on a copy of `~/m5-sxpin/sintranx` (md5 35aa78d5..., ndmonlib 789670f), with the same
  steps on a private root copy: GREP and FONTLOAD both write `\r\nUSER BREAK AT    2176B\r\n@`, then `\r\n@`. That
  is now byte for byte the same as lane 2; the extra CR LF is gone. Kept: WSL `~/silent-lane/p21/GREP.json`
  and `~/silent-lane/p21/FONTLOAD.json`.
- P2-1 (before the recheck): the extra CR LF was written after the program ends. ndmonlib's mon_print_error_line writes CR LF,
  the text, CR LF, and mon_end_program writes nothing (MON lane low, read in ndmonlib). So the extra
  line comes from sintranx's prompt at program end. Where in sintranx: NOT VALIDATED. CC-COM-100's break
  (a single-character 1B) has no extra line.
- P2-3: the `  BAK02: ` line is gone, but one empty line is left where it was. That this comes from the
  27B U18 word (M43) or the name routine is NOT VALIDATED.
- P2-7: the root now has the file. Lane 2 asks for a terminal type; sintranx does not. That this follows
  from the terminal type 93 set in DEVICES.JSON on purpose is NOT VALIDATED.

### P2-5 and P2-7 measured on lane 2 (2026-12-24, after the WSL restart at 16:37)

- **P2-5 IDB-XREF: the same as sintranx on this boot.** Lane 2 (boot pi1: SYSTEM on terminal 1,
  IDB-XREF typed at the first @, guest MON trace on) printed `" A-DBSERV-IN ", status is  \r\n--- PROGRAM
  TERMINATES ----`, raw from session.log. That is no `2` and no NUL, the same bytes sintranx now writes.
  A write watch on the word that holds the byte (virtual 002212 on level 1) had every stop checked for
  IDB-XREF's MON 200B word at 007433. No stop passed that check, so on this boot nothing wrote the byte.
  The `2` kept from 2026-12-20 came from a different lane-2 run. What made the difference (for example,
  how far XMSG and the servers had got in starting when the program ran) is NOT VALIDATED.
- **P2-7 FILE-PATCHER: the same as sintranx at terminal type 93.** On lane 2, `SET-TERMINAL-TYPE,,93`
  (then `GET-TERMINAL-TYPE 1` answered `TERMINAL TYPE:      93`), then FILE-PATCHER. It does not ask
  `What is your terminal type?`. It prints the warning, the same screen set-up bytes (`\x1bQ\x1b[30;7;80l
  \x1b[62;62h\x1bPL10...`) and `FP:`, exactly as sintranx. After ESCAPE it gives BEL and `FP:` again, as
  sintranx does. So the earlier difference was the set-up: lane 2's terminal had no type set, and
  sintranx's DEVICES.JSON gives 93 on purpose.
- Kept: WSL `~/silent-lane/pi1/run` and `~/silent-lane/pf1/run` (session.log, transcript, emulator.err).

## P2-2: ESCAPE during the programs' 323B loop (2026-12-24)

Steps on both sides: the program name, 25 s, ESCAPE, 20 s, ESCAPE, 10 s. sintranx ran from a private copy
of the test root (link removed from XMSG.json), with the Console terminal logged in as SYSTEM, a fresh
root for each run.

sintranx, 3 runs of each program. The address is the USER BREAK after the first ESCAPE:

| Program | Run 1 | Run 2 | Run 3 |
|---|---|---|---|
| OR-INVEDIT-C00 | nothing (26B on the second ESCAPE) | 23B | 37B |
| PG-BATCH-2-K66 | nothing | nothing | nothing |
| PG-BATCH-3-K66 | 314B | 22B | nothing |
| PG-JULIE-K66 | 23B | 21B | nothing |
| PG-UTILITY-K66 | 23B | nothing | 15B |

Lane 2, one boot each of OR-INVEDIT-C00, PG-BATCH-2-K66 and PG-BATCH-3-K66: the program prints nothing,
and neither ESCAPE gives a single byte back, not even `@`. The other 12 lane-2 boots did not run: Windows
commit stayed at 126-131 GB.

The MON log of every sintranx run shows the same thing from call #1 on: the program repeats 34B, 33B, 27B,
323B, between 7,466 and 47,826 times round (per program and run), and calls nothing else.
- 27B returns A=0 and writes 100016B at 50B.
- 323B (SegmentOverlay) reads its list at 3B-11B: 0, 0, 77B, 101B, 5 (the words at 20B-24B). ndmonlib
  answers P+1, writes nothing, leaves the registers as they were. The program then jumps back to 13B.
- Every ESCAPE address above is inside that loop. 71B (the call that turns ESCAPE off, which the PG files
  hold) is never reached in sintranx.

So the spread is not "same by timing". It is not 323B either: the lane-2 MON trace below shows lane 2
runs the same loop. An earlier version of this section guessed that real 323B loads new code over the
program. That guess was wrong.

Lane-2 MON trace, one boot of PG-BATCH-2-K66 with `ND100X_GUEST_MON_TRACE=1` (registers only, no memory):
- From trace line 9902 on, the program repeats 34B at P=13B, 33B at 15B, 27B at 46B and 323B at 304B,
  2,798 times each in about 55 s. It calls nothing else until the machine is stopped.
- 27B returns P+1 with A=0. 323B is called with A=3 D=5 T=47 X=26 L=57 and returns P+1 with
  A=3 D=5 T=47 X=26. Both are the same as in sintranx.
- Whether lane 2's 323B writes memory is NOT VALIDATED: the trace has no memory.

So the difference is what ESCAPE does during this loop:
- On lane 2, neither ESCAPE gives a byte back.
- In sintranx, ESCAPE breaks the loop in 9 of 15 runs.

Does the ESCAPE reach SINTRAN on lane 2? Yes. One more lane-2 boot of PG-BATCH-2-K66 with the debugger, and
instruction breakpoints at the carved ESCAPE routine (NDInsight `L-VSX-500` `kernel-carving/TERMINAL-ESCAPE`):
- 007050 (ESCAPE): 2 hits, one per ESCAPE. PIL 14B, B=146045B (the terminal input datafield), L=055135B,
  so the call comes from the input driver at 026-S3IMPIT 055134.
- 007064 (the 5IESC test): 2 hits. 007067: 2 hits, A=020000B. That is DFLAG bit 13 (5IESC) set, which the
  carve reads as "skip return, the ESCAPE is a byte".
- No hits on the break path: 007137, 007170, 033145 (USESC), 033156 (MESCA), 002170 and 002175 (ESCOP).

The disassembly (DAP `disassemble` at `0007050@14`) confirms the reading. 007064 is `LDA ,B -12`, so DFLAG is word
B-12 = 146033B. 007065 is `BSKP ONE 150 DA`, which skips when A bit 13 (5IESC) is set. 007066 is `JMP 2`, and
007067 (`RADD AD1 CLD SL DP`) is the byte return. 007067 only runs when the skip was taken.
A debugger read of `0146033@14` gave 044315B (bit 13 clear) at the same stop. So that read is not of the word the
running code reads, and write watches given as `D:146033@14` never fired. Why the `@14` mapping differs is NOT VALIDATED.
071075B (where MON lane high reads that SPLRE, the 323B code, sets 5IESC) is hit about 4 times a second during the
loop, once per 323B, at PIL 1, PCR 041606B, X=142045B. That it is the writer of this DFLAG is NOT VALIDATED: the
single-step from it did not run.

The writer, found with one more lane-2 boot:
- DFLAG has to be read through the DATA page table. At the 007064 stop, `dspace:` gives 020000B (5IESC set,
  the same as A at 007067). The instruction-table reads (`ispace:`, `0146033@14`, `V:`) give 044315B.
- The 1K data page 146000B matches physical 1334000B in all 1024 words, so DFLAG is physical 01334033B.
- A physical write watch on that word, over 60 s of the loop (P is the word after the store):

| P | Level | PCR | Other registers | Writes | Times |
|---|---|---|---|---|---|
| 071077B | 1 | 041606B | X=142045B, L=000726B | 020000B (5IESC set) | 201 |
| 004532B (common code) | 1 | 041606B | X=134033B, L=071055B | 000000B (cleared) | 45 |
| 061243B | 14 | | | 5IESC set | 1 (at the ESCAPE) |

So the 323B code turns escape off just after 071075B. A common routine called from about 071054B turns it
back on (L=071055B). In the first 14 s they alternate exactly, one each per loop. Why there are only 45
clears against 201 sets over the 60 s is NOT VALIDATED. How long escape stays off per call in machine time
was not measured: the debugger's stops change the wall clock. Evidence: `~/silent-lane/p22l2/r.PG-BATCH-2-K66.pt2/dap.txt`.

So on lane 2 escape is off for the terminal while the program loops. The program does not turn it off by
a MON call. The only 71B and 72B in the lane-2 MON trace come from the command processor before the program
starts: 72B at P=047716 (trace lines 982 and 5439) and 71B at P=060746 (line 5380), and the last of them is 72B.
What sets 5IESC is NOT VALIDATED. The next step is a write watch on the DFLAG word of datafield 146045B from
the program's start. Which offset from B the test at 007064 reads has not been read yet.

Kept (WSL): `~/silent-lane/p22l2/r.PG-BATCH-2-K66.e/dap.txt` (the hits with registers), `~/silent-lane/p22sx` (15 runs: json with the bytes, sx.out, MON logs in `log.<prog>.<run>`),
`~/silent-lane/p22l2` (the 3 lane-2 runs, session.log and transcript; the traced run is
`r.PG-BATCH-2-K66.t/run/emulator.err`).

### The 323B code that turns escape off and on (carve, read in the code, not run)

Segment 025-S3IRPIT, SPLRE at 071066B (level 1, PCR 041606B):
- 071072-071074: reads the terminal datafield (X), loads DFLAG (`LDA ,X -12`) and keeps the old value at 071042B.
- 071075-071076: `BSET ONE 150 DA`, `STA ,X -12`. This turns escape off.
- The normal end (071512-071515) jumps through 071522 to the restore at 071043. The restore loads the kept value:
  - if escape was already off at entry, it leaves it off (`BSKP ZRO 150 DA`, `JMP` to 071056);
  - otherwise it clears bit 13 through the common routines 004475 (read DFLAG) and 004515 (write DFLAG). The write is at
    004532 with L=071055.
- MON lane high's correction, which I accept: the exits at 071143, 071150 and 071161 (and CCHLIMS 071036) go to
  071040 and then ERROR 15, so the program stops there. An earlier version of this page said they leave escape off,
  which was wrong.

### Escape-off time per call, and where the off/on pairs stop (measured, 2 lane-2 boots)

Two boots of PG-BATCH-2-K66 with a physical write watch on DFLAG (01334033B). At each write the CPU instruction
counter (getCpuTraceRing `totalInstructionsExecuted`) and the kept word at 071042B were read. In the second boot the
trace ring was on.
- Off time per call: 44 calls timed, from the set at 071077 to the clear at 004532. The range is 54,390 to
  157,682 instructions, with a median of 58,020 and a mean of 69,944.
- The kept word is 000000 at the first 45 sets, and a clear follows each of them. Call n90 sets escape off with the
  kept word at 000000, and no clear follows it. From n91 on, every set keeps 020000 and there are no more clears.
  Boot 1 had 295 sets against 45 clears; boot 2 had 349 against 45.
- Neither boot had a write at 061243 (level 14). The 071115 exit was not taken: the trace skips from 071114 to 071116.
- The path of call n90, read in the trace ring: 071105-071136, then `JPL I 45` to 071607, then 071633,
  071717-071762 and 071646. At 071646-071651 it sets bits 170 and 100 in `,X 1`. At 071701-071705 it moves the
  program's saved P back by one, from 000304 to 000303, the MON 323 itself. It then leaves through `JMP I 66` to
  010335 and never reaches the restore at 071043.
- About 7,800 instructions later the program runs MON 323 at 000303 again. That new call keeps "off" (020000), so the
  restore leaves escape off from then on.

So the call that loses the "on" is one that SINTRAN sets up to run again. It is not an ERROR 15 exit and not the 071115
exit. NOT VALIDATED: what 071607 and 071717 test, and what bits 170 and 100 in `,X 1` mean. MON lane high is carving them.

Evidence (WSL): `~/silent-lane/p22l2/r.PG-BATCH-2-K66.m/dap.txt` and `~/silent-lane/p22l2/r.PG-BATCH-2-K66.m2/dap.txt`,
plus the trace ring dumps `ring.1`-`ring.3` in the `.m2` folder. In `ring.1` the n90 set starts at entry 56369.

## Round 58 against round 60, Phase 2 and Phase 3 (2026-12-24)

Files (WSL, read only, the core lane's):
- round 58: `/home/ronny/ts58-work/res-r58-1.json`, `/home/ronny/ts58-work/res-r58-2.json`;
- round 60: `/home/ronny/ts60-work/res-r60-1all.json`, `/home/ronny/ts60-work/res-r60-2.json`;
- the core lane's comparison: `/home/ronny/ts60-work/cmp-r58-r60.txt`.

Each row's `start`, `help`, `esc`, `term1` and `state` fields were compared after blanking out dates and times.
The MON-call sets below come from the end of each row's MON log, as kept in the result file.

### Phase 2 (SYSTEM tools, 16 rows): 1 new, 1 fixed, 3 changed but the same kind, 11 unchanged

- **New: NC-A06:DOM.** It used to start, and now stops as "a part not built". The first differing byte is
  byte 8 of `start`:
  - round 58: `Norsk Data C - Version: A06 - D`, then `NC: `;
  - round 60: `[STOP] MON halt: GetTimeUsed (114B): the host gives no instructions-a-second of this machine's CPU`.
  - The call is ND-500 MON 114B GetTimeUsed, call #2, after MON 11B GetBasicTime. Because of the stop, the
    help prompt is SINTRAN's `COMMAND:`, ESCAPE gives `\r\n@`, and the state is ended.
  - MON log: `/home/ronny/ts60-work/g5897-02/MON-LOG/NC-A06-20261224-222631-T38-2.LOG`. It has gone to MON lane low.
- **Fixed: PLANC-100-C:PROG.** ESCAPE now gives `\r\nUSER BREAK AT    2176B\r\n@`: the extra CR LF is gone
  (first differing byte: 26 of `esc`), the same as GREP/FONTLOAD (P2-1). Lane 2's bytes for PLANC-100-C itself
  are NOT VALIDATED (see the wish list below).
- **Changed, but the same kind:**
  - CONVERT-DOM-A03: only the date and time in its header differ.
  - FMAC-1920C: the break address moved from 111127B to 76415B. That address already depended on timing.
  - PLANC-100-B-I01: round 58 had no ESCAPE break, round 60 breaks at 21B. Its MON log shows the
    34B/33B/27B/323B loop, which is the P2-2 case.

### Phase 3 (UE, the compilers, NOTIS; 44 rows): 0 new, 7 fixed, 14 changed but the same kind, 23 unchanged

- **Fixed (7):** ID-SERVICE-B03, ID-SETLNG-1-B03, IR-SERVICE-SW-G3, IR-SPADOK-SW-G03, IR-UPDATE-SW-G03,
  TF-LIB-COMPRESS and TF-MAIN-N09. ESCAPE went from `\r\nUSER BREAK AT    2176B\r\n\r\n@` to
  `\r\nUSER BREAK AT    2176B\r\n@`. The first differing byte is byte 26 of `esc`, where the extra CR LF was.
  This is the same fix as P2-1. Lane 2's bytes for these programs are NOT VALIDATED.
- **Changed, but the same kind (P2-2, 10 rows):** BG-PR2-EN-C04, BG-UI1-EN-C04, DS-SEG2-D04, ID-UTIL-B04N,
  IR-DB-SW-G03, IR-START-SW-G03, WP-CMD-N09, WP-EDITOR-N09, WP-IO-N09 and WP-RES-N09.
  - In one round ESCAPE breaks the program (21B, 22B, 23B or 54B); in the other it gives nothing, or a
    different address in that loop.
  - In both rounds the MON logs show only 27B, 323B, 33B and 34B, which is the P2-2 loop.
- **Changed, but the same kind (break address, 2 rows):**
  - DS-BSSEG-D04: 21041B became 164007B;
  - DS-DSSEG-D04: 101602B became 20610B.
  - Both break inside LOAD-BINARY (MON 220B, 262B, 33B, 34B), so the address depends on when the ESCAPE arrives.
- **Changed, but the same kind (date/time only):** IR-UPDATE-SW-G03's start header (`18:41: 1` against `22:43:36`).
- **Not explained: IR-MAIN-SW-G03.** The ESCAPE bytes are the same. The state after the second ESCAPE was
  `running` in round 58 and is `waits in 310B In8AndFlag` in round 60. The MON calls are the same set in both
  (3B, 4B, 22B, 310B). Why the state differs is NOT VALIDATED.

### Lane-2 wish list (NOT VALIDATED until measured)

- The ESCAPE bytes on lane 2 for PLANC-100-C, ID-SERVICE-B03, ID-SETLNG-1-B03, IR-SERVICE-SW-G3, IR-SPADOK-SW-G03,
  IR-UPDATE-SW-G03, TF-LIB-COMPRESS and TF-MAIN-N09. sintranx now writes
  `\r\nUSER BREAK AT    2176B\r\n@`, which matches lane 2's GREP bytes. Whether lane 2 writes the same for
  these programs has not been measured.
- The script for this is written and was tested without the machine: `~/silent-lane/wish/run.sh` (WSL), with
  `wish.cmds`, `files` and `md5.txt` beside it. All 8 programs are taken from the test root and put under SYSTEM.
  Putting them onto a copy of the lane-2 pack worked for all 8, and the copy was then deleted. For each program it
  types the name, waits 25 s, types HELP, waits 10 s, then ESCAPE. It is queued after boot 4, the ND-500 lane's run
  and COB-GEN. NOT VALIDATED: whether the NOTIS programs, run as SYSTEM, reach the same input prompt as in sintranx.

### IR-MAIN-SW-G03, round 58 against round 60: no MON-call difference

The two MON logs (WSL `/home/ronny/ts58-work/mon-logs/g5897-00/IR-MAIN-SW-G03-20261223-183836-T38-2.LOG` and
`/home/ronny/ts60-work/mon-logs/g5897-03/IR-MAIN-SW-G03-20261224-201837-T38-2.LOG`) are the same byte for byte
(`diff` finds nothing), 210 calls each. Both end with call #210, `MON 310B In8AndFlag`, which returns "waits", and then
"aborted". So the program did the same thing in both rounds.

The state comes from the runner (`/home/ronny/ts60-work/scripts/runner.py`, `rest()`). It reports "waits in CALL" only
when the MON log's last record is NEWER than the one there when the step began; otherwise it reports "running" after
the time limit. NOT VALIDATED: that in round 58 the #210 wait was already logged when the third step began (the log
has no times). So this is timing in the runner, not a MON difference, and it goes to no MON lane.

### Lane-2 wish list measured (2026-12-25, one boot)

`~/silent-lane/wish/run.sh`, all 8 programs put under SYSTEM. Raw bytes: WSL `~/silent-lane/wish/out/session.log`.
For each, the name, 25 s, HELP, 10 s, then ESCAPE.

| Program | ESCAPE on lane 2 | sintranx (round 60) |
|---|---|---|
| PLANC-100-C | `\r\nUSER BREAK AT    2176B\r\n@` | the same |
| ID-SERVICE-B03 | `\r\nUSER BREAK AT    2176B\r\n@` | the same |
| ID-SETLNG-1-B03 | `\r\nUSER BREAK AT    2176B\r\n@` | the same |
| IR-SERVICE-SW-G3 | `\r\nUSER BREAK AT    2176B\r\n@` | the same |
| IR-SPADOK-SW-G03 | `\r\nUSER BREAK AT    2176B\r\n@` | the same |
| IR-UPDATE-SW-G03 | `\r\nUSER BREAK AT    2176B\r\n@` | the same |
| TF-LIB-COMPRESS | `\r\nUSER BREAK AT    2176B\r\n@` | the same |
| TF-MAIN-N09 | not measured: run as SYSTEM it ends by itself with `Cannot open initialization file:  (NOTIS)NOTIS-NTX-WP` and `FAT...` before HELP | `\r\nUSER BREAK AT    2176B\r\n@` |

So the P2-1 fix gives lane 2's bytes for 7 of the 8. TF-MAIN-N09 needs a run as NOTIS (or with that file) to compare.
The texts before the ESCAPE differ in places because the programs ran as SYSTEM, not NOTIS (for example ID-SERVICE-B03
prints `Error occurred, but no error message available due to User Environment`). Those texts were not compared.

## Lane-2 run as NOTIS, and five more rows (2026-12-25)

Lane 2 (SINTRAN III VSX/500 L on nd100x), the plain lane-2 pack with a NOTIS user added, files put from the test
root, MON trace on. The texts are from the raw session log; the calls are from the `[GMON]`/`[GRET]` lines.

| Row | Lane 2 | sintranx m8 | Result |
|---|---|---|---|
| TF-MAIN-N09 (as NOTIS) | `Failed to read Conversation Language from User Environment`, the version line, `Drawer name:`, `Folder name:`; ESCAPE: `USER BREAK AT    2176B` | `USER BREAK AT    2176B` (as SYSTEM) | ESCAPE the same; texts not compared as NOTIS |
| ID-SERVICE-B03, ID-SETLNG-1-B03, IR-SERVICE-SW-G3, IR-SPADOK-SW-G03, IR-UPDATE-SW-G03, TF-LIB-COMPRESS (as NOTIS) | each prints its own text or question; ESCAPE: `USER BREAK AT    2176B` | compared as SYSTEM only | sintranx as NOTIS not measured |
| UE-MEMAIN-NO-B01 (as SYSTEM) | nothing; 34B, 33B, 27B, 323B (P+1, A=3), 34B at 166425B, 312B for 322B (skip, A=041424B), 33B, 322B for `UEMUNO'` (A=3 D=023447B), 0B with A=177777B | the same calls | SAME |
| WERRA-TEXT-PROC (as SYSTEM) | one 34B at P=120147B (D=026125B T=1 X=0), then `ERROR 24 AT 120312; PRIVILEGED INSTRUCTION` and the runtime box `15B:44B ... BAK01.120312B`, then @ | the same 34B with D=0 T=0, then a loop at 120152B (`JMP *`) until ESCAPE | DIFFERS |
| DB-SEGMENT-D:BPUN (LOAD-BINARY) | 34B at 5B and 33B at 7B, 426086 pairs in 60 s; ESCAPE: `USER BREAK AT   37246B` | the same pair; ESCAPE at 12B | SAME loop |

- The pack's LIST-REENTRANT has only BACKUP-SYSTEM-I and the ND-500 standard domains CAT-CAT5-B and NC-A, so
  ORJULIE, ORDER and NOTIS-WP give `NO SUCH FILE NAME` there.
- In the RT loader, LIST-SEGMENT-NAMES asks `OUTPUT FILE:` first. The next line typed was taken as that answer, so
  WHAT-IS UEMUNO was not measured.
- The "No 322B at all" in section 5.40 of ue-installer-commands-lane2-2026-12-21.md is not what this trace shows:
  lane 2 calls 322B after the second 34B, as sintranx does.
- WERRA-TEXT-PROC: why lane 2 does not stop at 120152B is NOT VALIDATED. The word before it (175225B) is a skip
  after `LDA X+3`, and the registers at the 34B differ.

### The five rows that loop on other calls (m8, whole logs)

COS-FA-SERV-E04, INST-BG-500-C02 and INSTALL-TLX-B01 run the same 102 words of code, at 123622B, 103716B and
077123B. The words were read from each :PROG file, with Bank 1 taken from file byte 512 on (as load_prog.c reads
it), and checked against the three MON calls in each file. From call 1 each one repeats 34B, 312B for 322B (skip)
and 33B. In COS-FA-SERV-E04, after the skip the code loads word 123621B. That word is 0 in the file and this code
never stores it, so it takes the branch to the 33B at 123761B and goes round again. The branch that opens and reads
a file (MON 50, 7, 76, 117, 43, from 123700B) is never reached. The other instructions were decoded by hand and are
NOT VALIDATED.

- COS-FA-SERV-E04 is meant to start as FA-SERVER-TAD (`DUMP-PROGRAM-REENTRANT FA-SERVER-TAD
  (UTILITY)COS-FA-SERV-E:PROG` in UTILITY/COS-HENT-E04.MODE). The root's LIST-REENTRANT has no such name, and
  sintranx answers `NO SUCH FILE NAME` to it.
- No MODE file in the root names INST-BG-500-C02 or INSTALL-TLX-B01.
- Lane 2 runs the same loop for INSTALL-TLX-B01 (ue-installer page, line 1526).

## Q76 option (a): four install MODE files on sintranx m8 (2026-12-25)

Each run used a fresh private copy of the test root, with the floppy mounted as FLOPPY-DISC-1 and
entered with `ENTER-DIRECTORY ,FLOPPY-DISC-1,0`.

| MODE file (floppy) | Runs to the end? | Started by name |
|---|---|---|
| FILE-MAN-INSTALL / FILE-MAN-LOAD-B (211089B01-EN-01D) | yes | FILE-MAN-EN-B starts, then `The error message file: UE-ERMSG-EN-B is not available`: 50B gives 57B (ambiguous), because the root's UE-ERMSG-EN-B00:ERR could not be deleted (`NOT DIRECTORY ACCESS`) |
| DUMP-RP-TLX-B00 (10732B01-EN-01D) | yes; its file lines fail because user TLX-STORAGE is not in the root | TLX-RP starts and asks `Report library :` |
| DUMP-FIRE-EN-A00 (211227A00-EN-01D) | yes | FILE-RESTORE-A starts, then 15B:35B: 50B on (UTILITY)OEB-FIRE2-EN-A00:NDPF gives 56B; the file is only on the floppy |
| UE-LOAD-NO (S12) | no: `read-progfile (user-environment)ue-pserver-b` (a file on none of these floppies), then `end-load` ILLEGAL COMMAND, batch job aborted | UE-ME-NO-B and FILE-MAN-NO-B are never made reentrant |

- Copying the floppy files in as SYSTEM, `COPY-FILE "(UTILITY)..."`, gave `NOT DIRECTORY ACCESS` each time.
  NOT VALIDATED on lane 2: whether SYSTEM may create or delete files in another user's directory.
- Lines not in sintranx: DELETE-USERS-FILES, LIST-DIRECTORIES-ENTERED.
- The RT LOADER's answer to a missing file is printed as "(not measured)". That needs a lane-2 measurement
  (MON lane low).
