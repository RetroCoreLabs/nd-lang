# XROUT "still holds a letter", and XSGIN of the local system name (2026-12-09)

Measured 2026-12-09 by an AI session in WSL; no real ND hardware. "Lane 2" is SINTRAN III VSX/500 L on the
nd100x emulator (the private pack copy `lane2-nd100.sh` and `lane2-commands.sh` make), not a real machine.
sintranx f343677 built against ndmonlib main 2895421 plus the uncommitted work of other sessions in that
checkout, headless (`SDL_VIDEO_DRIVER=dummy`), on copies of the owner's test root.

Navigation: [1 The held letter](#1-the-held-letter) | [2 The letter DS-SERVICE-C02 sends](#2-the-letter-ds-service-c02-sends) |
[3 Lane 2](#3-lane-2-probe-monzi) | [4 RetroIO](#4-retroio) | [5 What was changed](#5-what-was-changed) |
[6 Before and after](#6-before-and-after)

## 1. The held letter

`src/tests/test_console_sweep.py programs --jobs 1 --only <the 16 names>` (sintranx) ran the programs one after
the other in one sintranx, in name order. DS-SERVICE-C02 stopped with
`200B XMSGFunction: XROUT: XSGIN SINTRANX, not a remote system's name: not measured`. Every program after it
that wrote a letter to XROUT then stopped with `XROUT: still holds a letter it could not answer`:
DS-SERVICE-D03, DS-SERVICE-D04, OEA-AREAS-A00, OES-MAIN-A00, OEV-VERIF-A00, START-OSEBERG, TO-B06, UE-FUNC-C02,
UE-PMAN-MAIN-C03, WP-N-TO-M-N05, WP-OUT-TO-S-N05, X25P-DEMO-L-C00 (12).

Why, read in ndmonlib: when `serve_one` (`src/support/mon_xrout.c`) stops by name, the letter stays XROUT's
current one (`mon_xmsg.h`: "the letter is left with XROUT"). XROUT is one task for the whole system, so
`mon_xmsg_route_take` refuses every later letter. OES-MAIN-A00 run alone in a fresh sintranx shows its menu.
So the 12 stops are one stop, DS-SERVICE-C02's, carried on. Written up as ndmonlib BUGS M107 (what to do with
the letter of a refused service is the owner's decision; real XROUT answers every letter, so there is nothing
to measure).

## 2. The letter DS-SERVICE-C02 sends

From its monitor-call log (`--mon-log 4`), calls 12-26, all MON 200B:

| Call | T | What | Bytes |
|---|---|---|---|
| 15 | 7 XFWRI | the letter, 4 bytes | `00 45 00 00`: serial 0, service 105B = 69 XSGNI, no parameter |
| 16 | 023014B XFSND | XFSEC + XFROU + XFRRO, A 0, to XROUT | |
| 17-19 | XFRCV, XFRHD, XFREA | ndmonlib's answer, 20 bytes | `00 00 00 10 01 04 03 84 00 01 FE 08 "SINTRANX"`: system 900, port word 1, -2 the local name |
| 25 | 7 XFWRI | the letter, 14 bytes | `00 52 00 0A FF 08 "SINTRANX"`: serial 0, service 122B = 82 XSGIN, -1 the name |
| 26 | 023014B XFSND | to XROUT | stopped here |

So the program asks XROUT for the local system's name, then asks XSGIN about that name. `SINTRANX` is the
`system_name` of `SINTRANX/settings/XMSG.json` in the test root (system number 900).

## 3. Lane 2: probe MONZI

`tools/image/nd100-probes/MONZI.MAC`: XFOPN, XFGET 2000B, then three exchanges with the local XROUT, each XFWRI the
letter, XFSND 023014B (as DS-SERVICE-C02), XFRCV 040015B, XFREA 40B bytes:
1 XSGNI `00 45 00 00`; 2 XSGIN `00 52 00 08 FF 05 "LANEA" 00`; 3 XSGIN `00 52 00 0A FF 08 "SINTRANX"`.

**Run A** (`lane2-nd100.sh`, assembled with the pack's FMAC-1408D, linked with BRF-LINKER-C01, run as SYSTEM, no
XMSG-COMMAND before it). RBUF words after each XFREA (octal; bytes past the length are the buffer's old
contents):

| Exchange | X of XFRCV (length) | Answer |
|---|---|---|
| 1 XSGNI | 10B | `000000 000004 000402 000000` = `00 00 00 04 01 02 00 00` (past the last row: no system name, no named port) |
| 2 XSGIN LANEA | 4 | `000002 000000` = `00 02 00 00` (XRUNN) |
| 3 XSGIN SINTRANX | 4 | `00 02 00 00` |

**Run B** (`lane2-commands.sh` with `tools/image/lane2-commands/XSG1.cmds`, user SYSTEM, the PMONZI:PROG of run A
put on the pack): `SET-AVAILABLE`, `XMSG-COMMAND`, `DEFINE-LOCAL-SYSTEM 100` (`*- WARNING: You can now bypass
system protection mechanisms -*`, `Ok`), `DEFINE-REMOTE-NAME 100,LANEA,100` (`Ok`), `LIST-SYSTEMS` (one entry,
Sysno 100, `*----O`), `EXIT`, then `PMONZI`:

| Exchange | X of XFRCV | Answer |
|---|---|---|
| 1 XSGNI | 22B | `000000 000016 000404 000144 000001 177005 046101 047105 040400` = `00 00 00 0E 01 04 00 64 00 01 FE 05 "LANEA" 00` |
| 2 XSGIN LANEA | 10B | `000000 000004 001002 000144` = `00 00 00 04 02 02 00 64`: status 0, parameter 2 = 100, the local number |
| 3 XSGIN SINTRANX | 4 | `000002 000000` = `00 02 00 00`: status 2 (XRUNN), no parameters |

Every call gave P+1 (N). So XSGIN of the local system's name answers in the form already measured for a remote
name (`xmsg-remote-hdlc-2026-12-06.md`, `01 00 00 04 02 02 03 85` for D901), with the local number; a name XROUT
does not know answers `serial 02 00 00`.

Not measured: XSGIN of the name of a named port (an XSNAM name), and names in small letters. The XROUT code in
the L-VSX-500 carve was not read for this; the answers above are lane 2's.

## 4. RetroIO

RetroIO `src/RetroIO.Protocols.Xmsg/tests/XroutBufferFormTests.cs` holds three XSGIN answers it gives as captured
from a real machine (the capture file it names, `DOC/XMSG-XSGIN-NAME-LOOKUP-CAPTURED-2026-07-27.md`, is not in
the RetroIO checkout): a system name `01 00 00 04 02 02 00 66` (D102 = 102), a port name
`01 00 00 08 01 02 00 04 02 02 00 64` (*TADADM, port 4 of system 100), an unknown name `01 02 00 00`. The first
and the last are the forms lane 2 gave above. The port-name form was not measured on lane 2, so ndmonlib still
stops on it.

## 5. What was changed

ndmonlib 8a71f6b: `serve_gin` answers the local XMSG system name (`MonSystem.xmsg_system_name`) with
`serial 00 00 04 02 02 <number>` and a name that is neither a remote system's, the local one nor a named
port's with `serial 02 00 00`; a named port's name stops by name. Test `test_xmsg` `test_xrout_xsgin` (14 checks
failed before the change; one of them was the held letter of BUGS M107). ctest 44 of 44 (2 skipped as before).
BUGS M107 (the held letter) is open.

## 6. Before and after

Same 16 programs, same order, one sintranx, before (ndmonlib 2895421) and after (8a71f6b):

| Program | Before | After |
|---|---|---|
| DS-SERVICE-C02 | 200B XSGIN SINTRANX not measured | MON 213B: no ND-100 calling form |
| DS-SERVICE-D03, -D04 | XROUT still holds a letter | MON 213B: no ND-100 calling form |
| OEA-AREAS-A00, OEV-VERIF-A00 | XROUT still holds a letter | 244B GetDirEntry, directory index 1 (BUGS M105) |
| OES-MAIN-A00, START-OSEBERG, TO-B06, UE-FUNC-C02, UE-PMAN-MAIN-C03, WP-N-TO-M-N05, WP-OUT-TO-S-N05 | XROUT still holds a letter | runs and waits for input |
| X25P-DEMO-L-C00 | XROUT still holds a letter | ends: `Error from Open. Error Number: 16993 (= 265/33)` |
| UE-RUN-C02 | 321B function 7 after a stop (M42) | 321B functions 3 to 6 and 8 from an ND-100 program |
| DS-BACKUP-NO-D03 | waits: `Error in ueerdinit` | the same |
| NOTIS-DS-NO-D04 | ends: `Error occured before NDP was initialized : 81` | the same |

Row 7's 11 programs run again after the change (same way): COS-SPOO-SER-F03 now waits for input, ID-SERVICE-B03
stops at 220B DirectOpen; OEC-MAIN-A00 stops at XSCRS OECCLIENT, and VISI-SERVER-A04 and -A05, run after it, at
the held letter (M107). Why X25P-DEMO-L-C00's open fails was not looked at.
