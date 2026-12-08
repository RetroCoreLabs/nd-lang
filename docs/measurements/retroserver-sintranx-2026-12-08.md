# RetroServer and sintranx linked over HDLC-over-TCP: CONNECT-TO both ways, every frame (2026-12-08)

For sintranx PLAN Phase 2 ("sintranx <-> RetroServer"). RetroServer's XMSG node linked to one sintranx;
the real CONNECT-TO (`COS-CONN-TO-E02`) run on sintranx into RetroServer, and RetroServer's console
command `connect 200` run into sintranx. Every difference is compared with the lane-2 captures
`connect-to-remote-lane2-2026-12-08.md` ("lane 2 A/B" below), `connect-to-sintranx-lane2-2026-12-08.md`
("the sintranx lane-2 run") and `tadadm-fd-poll-lane2-2026-12-08.md`. Measured by Claude for the owner;
no real ND hardware.

**Result: neither direction completed.**

- sintranx CONNECT-TO into RetroServer: link, letter, TAD open, log-in, menu commands all worked; the
  leave (RetroServer's menu command `4`) ended with sintranx stopping its whole link by name and the
  CONNECT-TO stopped at its next XFSND (section 3).
- RetroServer `connect 200` into sintranx: RetroServer sent the TAD open to a port number of its own
  (`0156`) instead of the port sintranx's TADADM answered from (`00CC`); sintranx stopped its link by name.
  No banner, no log-in (section 4).
- On both runs the link carried an endless RR exchange of about 50 frames a second each way whenever it
  was idle for 30 s (section 2).

## 1. Setup

- **RetroServer = system 100**: RetroServer 5194a9f (`dotnet build` in its `src`,
  Debug, up to date), own empty data folder (`RETROFS_DATA_PATH` under `%TEMP%`), management on
  `http://localhost:5190`, every other protocol off. Node switches: `SystemNumber=100`,
  `PeerSystemNumber=200`, `EthernetEnabled=false`, `HdlcTcpEnabled=true`, `HdlcTcpMode=tcp_client`,
  `HdlcHost=127.0.0.1`, `HdlcPort=5932`, `FrameLogEnabled=true`, `ConsolePort=5191` (the login console;
  user `admin`, the first-start password). RetroServer's frame log gives every XMSG frame (header +
  sub-header + body) with host time; link-level frames are not in it.
- **sintranx = system 200, LANEB**: sintranx 2bda18c (ndmonlib pin as in that commit) built into a private
  build folder in WSL; the checkout had one uncommitted change in `src/CMakeLists.txt` (another session's
  new `chat_app` test entry; not in the program). Fresh root as `tests/test_link_app.py` makes it,
  `SINTRANX/settings/XMSG.json`: `{"system_number":200,"system_name":"LANEB","link":{"mode":"listen",
  "address":"127.0.0.1","port":5931,"logical_unit":752,"remote_number":100,"remote_name":"RETROS"}}`.
  `COS-CONN-TO-E02.PROG` = the file `link_app` uses. Driven through its MCP server (own port), user SYSTEM
  on terminal 1.
- **Windows to WSL**: WSL here is in NAT mode (no `networkingMode` in `.wslconfig`); a listener on WSL's
  127.0.0.1 was reached from Windows 127.0.0.1 (checked with a TCP connect to the relay port and the MCP
  port). So sintranx listens in WSL and RetroServer connects out from Windows.
- Between them a throw-away TCP relay in WSL (127.0.0.1:5932 -> 5931) that wrote every TCP read with its
  time and direction in hex. The relay and scripts were not kept.

Note: the reachability check above opened one TCP line through the relay and closed it at once. sintranx
then stopped its link for good (`XMSG link stopped: the other system closed the TCP line; a lost line is
not measured`) and did not listen again; sintranx was restarted before the runs below. RetroServer's
side, when the line went, reconnected on its own.

## 2. Link start and the idle link

Relay, run 1 (times from the relay's start):

```
1.479 rs>sx 01 3f 00 64   SABM, info 0064 (100)
1.488 sx>rs 01 3f 00 c8   SABM, info 00c8 (200)
1.488 sx>rs 01 73 00 c8, 09 01 00 c8
1.493 rs>sx 01 73 00 64
1.536 rs>sx 09 01 00 64
1.553 rs>sx 09 00 | 21 13 00 19 00 c8 00 64 ff ff 00 01 dd a6      subtype 19h
1.569 sx>rs 09 21 00 c8, 09 20 | 21 13 00 13 00 64 00 c8 ff ff 00 01 dd ac      subtype 13h
1.571 rs>sx 09 21 00 64
(nothing for 30 s)
31.583 rs>sx 09 31 00 64
31.589 sx>rs 09 31 00 c8
31.589 rs>sx 09 31 00 64
31.609 sx>rs 09 31 00 c8
... the same pair every 20 ms, about 98-100 frames a second in all, until 48.2 (the first letter)
```

Run 2 the same: `09 31 00 64` from RetroServer at 30.812, sintranx answered 3 ms later, RetroServer 1 ms
after that, and so on until the letter at 50.494; after each burst of traffic it started again 30 s later
(run 1: 5931 relay lines in 107 s, nearly all of them these frames).

| What | lane 2 | here | Who is wrong per lane 2 |
|---|---|---|---|
| Link start | both sides SABM, both UA (lane 2 A/B) | both SABM, both UA | none |
| Subtype 19h / 13h | sent by the side whose `COS-CONN-TO-E02` starts, when it starts (`tadadm-fd-poll` section 4); answered with 13h | RetroServer sent 19h at link start (47 s before any CONNECT-TO), sintranx answered 13h; sintranx's own CONNECT-TO sent **no** 19h | RetroServer (when it sends it); sintranx (sends none; also in the sintranx lane-2 run, direction 2) |
| A `09 31` / `09 11` short frame after 30 s idle | the real side did **not** answer sintranx's `09 31 00 c8` (210.078) or `09 11 00 c8` (336.771) in the sintranx lane-2 run | each side answers the other's `09 31` with its own `09 31`, without end | both: sintranx answers RetroServer's (lane 2 answers none), RetroServer answers sintranx's |

The short frames (`09 xx <node>`) are link level and are not decoded further here: NOT DECODED. That the
`09 31` answering is what lane 2 does not do is read from the two lane-2 lines named above, nothing more.

## 3. sintranx CONNECT-TO into RetroServer (system 100, name RETROS)

Console of sintranx (blank lines left out):

```
@COS-CONN-TO-E02 RETROS
COSMOS CONNECT-TO PROGRAM VERSION - E02 , September 25, 1987
=== CONNECTION ESTABLISHED ===
    TAD LOGICAL UNIT NO: 770
    LOCAL CHARACTER IS : 0 (ascii value)
    (Allowed idle time: 1 minute)
<ESCAPE>
 15.41.15      8 DECEMBER   2026
 Emulated TAD server version v0.1.0
--- HOST ID:100 TAD:1 ---
ENTER admin
PASSWORD:
Invalid user/password
ENTER SYSTEM
PASSWORD:
OK
(Allowed idle time: 30 minutes)
# HELP
----- COMMANDS -----
  1-4     time/date/echo/disc
  stat    session info
  who     list users
  tell N  msg a user
  wall    broadcast txt
  list    servers|service|route
  help    this list
# who
  TAD   User
===> tty1  SYSTEM
# 4
--- DISCONNECTING ---
[STOP] 200B XMSGFunction: XMSG: the link to system 100 has no room for a messag
[STOP] at P=120455: A=177777 D=177777 T=021014 X=000001 B=004323 L=005155
-- dump COS-CONN-T-001:DUMP --
@
```

- RetroServer's TAD log-in takes **SYSTEM** with password **SYSTEM**, not RetroServer's own users:
  `admin` / `retroadmin` (a RetroServer user) was refused. Read in RetroIO
  `RetroIO.Protocols.Xmsg.Node/src/Tad/TadTerminalResponder.cs` (`ExpectedUser` / `ExpectedPassword`).
- The `[STOP]` line on the screen ends `...no room for a messag` followed by a `t` from the line before it;
  the text is as the screen showed it.
- sintranx's stderr, at the leave: `sintranx: XMSG link stopped: a message from 100:0211 for port word
  00B1, which is not open here: what SINTRAN sends back is not measured`. 100:0211 is RetroServer's TAD,
  00B1 the CONNECT-TO port on sintranx (both from the frames below). Then the CONNECT-TO's XFSND with
  T 021014B (the 7DCON send, lane 2 A/B section 5 frame 77) found the link stopped and stopped by name.
  Why sintranx finds 00B1 not open while CONNECT-TO is still running and sends from it: NOT MEASURED.

### 3.1 Differences from lane 2 (lane-2 B is the real TADADM/TAD side, lane-2 A the real CONNECT-TO)

| # | What | lane 2 | RetroServer / sintranx here | Who is wrong per lane 2 |
|---|---|---|---|---|
| 1 | The letter (sintranx's XROUT forward) | 86/E4, XMCSM 0400, `-2 <name>` | 86/E4, XMCSM 0400, `-2 RETROS` | none |
| 2 | TADADM's answer to the letter | 86/40, `00 41 00 08 01 02 00 00 02 02 00 0A` | 86/40, `00 41 00 08 01 02 **00 01** 02 02 **00 09**` | RetroServer (parameter 1 = 0001, parameter 2 = 0009; lane 2 B and the real side of the sintranx lane-2 run both 0000 / 000A). Meaning of the parameters NOT DECODED. |
| 3 | The 13-byte TAD open | 86/84 | **82**/84, body equal | sintranx (known, sintranx lane-2 run section 3) |
| 4 | TADADM's 28-byte answer | `... 0b 02 03 00 15 02 01 08 ff 00`, 86/40 | `... 0b 02 03 **02** 15 02 01 08 ff 00`, 86/40; TAD `00 64 02 11` | RetroServer (the 22nd body byte, counted from 1, is 02; lane 2 00). Field meaning NOT DECODED. |
| 5 | CONNECT-TO's first TAD message | `0c 01 08 0d 02 00 00 ...` | `0c 01 **00** 0d 02 00 **67** ...` | sintranx (known, same bytes as the sintranx lane-2 run) |
| 6 | CONNECT-TO's TAD data and replies | 96/84, 96/94 | **82**/84, **82**/94 | sintranx (known) |
| 7 | TAD answers to ESCAPE: `18`, `20`, `16`, `16`, banner | 92, 86, 96, 92, 96 frame flags | 92, 86, 96, 92, 96 | none |
| 8 | Banner text | date line, `SINTRAN III - VSX/500 L`, `--- RETROCORE EMULATED L ---` | date line, `Emulated TAD server version v0.1.0`, `--- HOST ID:100 TAD:1 ---` | RetroServer's own text (form of the message equal: `00 04 03 01 ... 01 01 01 <len>`, `13 02 00 02`, `01 08` CR LF `ENTER `, `02 00`) |
| 9 | After the user name: `01 02 0D 0A 13 02 00 03 0E 01 00`, then `PASSWORD: ` | PASSWORD sent **after** CONNECT-TO's `21 00` (7CERS), frame flags **92** | both sent in the same millisecond, before the `21 00`; PASSWORD with **96** | RetroServer (order and flags) |
| 10 | After the password: `OK` letter, then the prompt letter | prompt sent after CONNECT-TO's `21 00`; prompt `R@` | both sent at once before the `21 00`; prompt `# ` | RetroServer (order); the prompt text is its own |
| 11 | FD (82/54 from TADADM's port, XMCSM 0006) | every 57.19 s while connected, not tied to traffic, one more after LOGOUT (`tadadm-fd-poll`) | none in the 41 s from TAD open to the leave; one FD at the leave (row 13) | NOT COMPARED for the 57-s tick (the run was shorter than one step) |
| 12 | Leaving | SINTRAN has no menu "leave": the user types LOGOUT; the TAD sends 4 letters, each after CONNECT-TO's `21 00`; CONNECT-TO sends 7DCON (82/94) itself, 61.5 s later (1-minute rule) | `4`: RetroServer sends `--- DISCONNECTING ---` (in place of letter 1's date line), letters 2, 3, 4 byte for byte as lane 2, **all four in the same millisecond**, then FD (82/54 from 0156) and **7DCON from the TAD** (82/00, `09 00`), also in that millisecond | RetroServer: lane 2 has no 7DCON sent by the TAD side, and the letters are not paced by `21 00`. What a real CONNECT-TO does with a 7DCON from the TAD: NOT MEASURED. |
| 13 | A message to a port that is closed | NOT MEASURED on lane 2 (open item 3 of the sintranx lane-2 run) | sintranx's `21 00` to 100:0211 after RetroServer closed it: RetroServer answered with a 14-byte subtype-07 frame `21 13 00 07 00 c8 00 64 00 10 ff ed dd bb` (Flags1 0010 = the sequence of the refused frame; `ff ed` NOT DECODED). sintranx stops its link on such a message (section 3 above). | cannot be said: lane 2 not measured |
| 14 | Reply delay | lane-2 B about 0.1 s | RetroServer 0.02-0.06 s | none (timing only) |

## 4. RetroServer `connect 200` into sintranx

sintranx: `START-TADADM` (answer `@`). RetroServer console (telnet 127.0.0.1:5191), what came back:

```
RetroServer XMSG console, system 100
Name: admin
Password: retroadmin
Type help for the commands.
> systems
System  Through  Up   Path
200     -        yes  HDLC tcp 127.0.0.1:5932
> connect 200
Connecting to 200. Ctrl+] returns to the menu.
(RETURN, SYSTEM, RETURN, WHO-IS-ON, LOGOUT typed over 25 s: nothing came back)
<Ctrl+]>
Back in the menu.
> quit
Goodbye.
```

Every XMSG frame (RetroServer's frame log; times from the first frame; ACKs given as such):

```
  0.000 rs>sx 21 13 00 19 00 c8 00 64 ff ff 00 01 dd a6                              subtype 19h at link start
  0.084 sx>rs 21 13 00 13 00 64 00 c8 ff ff 00 01 dd ac                              subtype 13h
 49.750 rs>sx 21 13 00 0e 00 c8 00 64 00 00 04 00 d9 b2 | 21 00 86 e4 00 c8 00 00 00 64 02 12 04 00 | 00 41 00 10 ff 07 2a 54 41 44 41 44 4d 00 fe 04 44 32 30 30
 49.790 sx>rs ACK 0000
 49.790 sx>rs 21 13 00 0e 00 64 00 c8 00 00 04 00 d9 b2 | 21 00 82 00 00 64 02 12 00 c8 00 cc 04 00 | 00 41 00 08 01 02 00 00 02 02 00 0a
 49.811 rs>sx ACK 0000
 49.811 rs>sx 21 13 00 0e 00 c8 00 64 00 01 04 00 d9 b1 | 21 00 86 84 00 c8 01 56 00 64 02 12 04 00 | 00 00 00 09 06 00 1b 00 1c 01 00 ff 00
 49.872 sx>rs ACK 0001
 76.175 rs>sx 21 13 00 0e 00 c8 00 64 00 02 00 08 dd a8 | 21 00 82 94 00 c8 02 11 00 64 02 12 00 08 | 00 00 00 02 09 00   (not acknowledged)
```

sintranx's stderr: `XMSG link stopped: a message from 100:0212 for port word 0156, which is not open here:
what SINTRAN sends back is not measured`. RetroServer then logged `LAPB link failure: N2 (10) exhausted
... NOT re-establishing (a SABM kills the peer's XMSG gateway)` and its link stayed down.

| # | What | lane 2 | here | Who is wrong per lane 2 |
|---|---|---|---|---|
| 1 | The letter: frame | 86/E4 to port 0000, XMCSM 0400 (lane 2 A) | 86/E4, XMCSM 0400, from RetroServer's port 0212 | none |
| 2 | The letter: `-2` name | the name the remote system has in its own set-up (`LANEB`) | **`D200`**: RetroServer makes a name from the system number; sintranx's name is LANEB. sintranx's TADADM answered anyway (sintranx does not check the `-2` name, seen here) | RetroServer (a name the other system does not have); whether a real SINTRAN XROUT accepts a letter with a `-2` name that is not its own: NOT MEASURED |
| 3 | TADADM's answer | 86/40 from TADADM's port | **82/00** from sintranx's TADADM 200:00CC, body equal to lane 2 | sintranx (known M79 role/flags item) |
| 4 | **Where the TAD open goes** | to the port the answer came from (lane 2 A/B frame 5: answer from 04D5, TAD open to 04D5) | to **200:0156**, while the answer came from **200:00CC**. 0156 is RetroServer's **own** TADADM port (run 1, row 2 and FD: `00 64 01 56`) | **RetroServer** |
| 5 | Ctrl+] | (no lane-2 counterpart; the real CONNECT-TO sends 7DCON 82/94 to the TAD port it was given) | 7DCON 82/94 to **200:0211**, a port nobody on sintranx named; 0211 is RetroServer's own TAD port from run 1 | **RetroServer** (same fault as row 4: its own port numbers used as the far side's) |
| 6 | A message to a port that is not open | NOT MEASURED on lane 2 | sintranx stops the whole link by name | cannot be said; sintranx's stop is its deliberate "not measured" stop |

## 5. Open after this run

1. RetroServer (RetroIO): the TAD open and the 7DCON of `connect N` go to RetroServer's own TADADM / TAD
   port numbers instead of the ports the far side named (section 4 rows 4-5). Until fixed, `connect N`
   cannot reach any system.
2. RetroServer: the `-2` name in its letter is `D<number>`, not the far system's name (section 4 row 2).
3. RetroServer: TADADM's answer parameters 0001/0009 and the 22nd byte of the 28-byte answer differ from lane 2;
   letters are sent without waiting for CONNECT-TO's `21 00`; PASSWORD uses 96 not 92; the leave sends a
   7DCON from the TAD side, which lane 2 never showed (section 3.1 rows 2, 4, 9, 10, 12).
4. Both: the endless `09 31` exchange on an idle link (section 2). Lane 2 answers neither side's.
5. sintranx: one lost TCP line ends its link listener for good; a message to a port it thinks closed ends
   the whole link (the lane-2 answer is not measured: open item 3 of the sintranx lane-2 run); sends no
   subtype 19h before a CONNECT-TO letter; the known M79 role/flags and CONNECT-TO byte items.
6. Not reached because of 1: log-in, WHO-IS-ON and LOGOUT from RetroServer into sintranx.

## 6. Every XMSG frame of run 1 (sintranx CONNECT-TO into RetroServer)

RetroServer's frame log, the XMSG acknowledgements (`21 13 00 03 ...`, one per data frame, none missing)
left out. Format: header | sub-header | body. Times from the first frame (14:40:22.699 UTC). Ports: 00B1 =
CONNECT-TO on sintranx, 0156 = RetroServer's TADADM, 0211 = RetroServer's TAD.

```
  0.000 rs>sx 21 13 00 19 00 c8 00 64 ff ff 00 01 dd a6
  0.017 sx>rs 21 13 00 13 00 64 00 c8 ff ff 00 01 dd ac
 48.229 sx>rs 21 13 00 0e 00 64 00 c8 00 00 04 00 d9 b2 | 21 00 86 e4 00 64 00 00 00 c8 00 b1 04 00 | 00 41 00 12 ff 07 2a 54 41 44 41 44 4d 00 fe 06 52 45 54 52 4f 53
 48.271 rs>sx 21 13 00 0e 00 c8 00 64 00 00 04 00 d9 b2 | 21 00 86 40 00 c8 00 b1 00 64 01 56 04 00 | 00 41 00 08 01 02 00 01 02 02 00 09
 48.330 sx>rs 21 13 00 0e 00 64 00 c8 00 01 04 00 d9 b1 | 21 00 82 84 00 64 01 56 00 c8 00 b1 04 00 | 00 00 00 09 06 00 1b 00 1c 01 00 ff 00
 48.367 rs>sx 21 13 00 0e 00 c8 00 64 00 01 04 00 d9 b1 | 21 00 86 40 00 c8 00 b1 00 64 01 56 04 00 | 00 00 00 18 00 07 05 00 00 64 02 11 1f 03 4c 00 00 00 0b 02 03 02 15 02 01 08 ff 00
 48.367 rs>sx 21 13 00 0e 00 c8 00 64 00 02 01 08 dc a8 | 21 00 92 00 00 c8 00 b1 00 64 02 11 01 08 | 00 00 00 02 18 00
 48.413 sx>rs 21 13 00 0e 00 64 00 c8 00 02 01 08 dc a8 | 21 00 82 84 00 64 02 11 00 c8 00 b1 01 08 | 00 00 00 0f 0c 01 00 0d 02 00 67 0f 01 1b 1f 03 4c 01 04
 52.826 sx>rs 21 13 00 0e 00 64 00 c8 00 03 00 08 dd a7 | 21 00 82 94 00 64 02 11 00 c8 00 b1 00 08 | 00 00 00 02 08 00
 52.847 rs>sx 21 13 00 0e 00 c8 00 64 00 03 00 08 dd a7 | 21 00 86 00 00 c8 00 b1 00 64 02 11 00 08 | 00 00 00 02 20 00
 52.847 rs>sx 21 13 00 0e 00 c8 00 64 00 04 01 08 dc a6 | 21 00 96 00 00 c8 00 b1 00 64 02 11 01 08 | 00 00 00 02 16 00
 52.909 sx>rs 21 13 00 0e 00 64 00 c8 00 04 01 08 dc a6 | 21 00 82 94 00 64 02 11 00 c8 00 b1 01 08 | 00 00 00 02 17 00
 52.928 rs>sx 21 13 00 0e 00 c8 00 64 00 05 01 08 dc a5 | 21 00 92 00 00 c8 00 b1 00 64 02 11 01 08 | 00 00 00 02 16 00
 52.990 sx>rs 21 13 00 0e 00 64 00 c8 00 05 01 08 dc a5 | 21 00 82 94 00 64 02 11 00 c8 00 b1 01 08 | 00 00 00 02 17 00
 53.031 rs>sx 21 13 00 0e 00 c8 00 64 00 06 01 08 dc a4 | 21 00 96 00 00 c8 00 b1 00 64 02 11 01 08 | 00 00 00 80 00 04 03 01 00 00 00 03 01 01 01 64 0d 0a 20 31 35 2e 34 31 2e 31 35 20 20 20 20 20 20 38 20 44 45 43 45 4d 42 45 52 20 20 20 32 30 32 36 0d 0a 20 45 6d 75 6c 61 74 65 64 20 54 41 44 20 73 65 72 76 65 72 20 76 65 72 73 69 6f 6e 20 76 30 2e 31 2e 30 0d 0a 2d 2d 2d 20 48 4f 53 54 20 49 44 3a 31 30 30 20 54 41 44 3a 31 20 2d 2d 2d 0d 0a 13 02 00 02 01 08 0d 0a 45 4e 54 45 52 20 02 00
 58.391 sx>rs 21 13 00 0e 00 64 00 c8 00 06 01 08 dc a4 | 21 00 82 84 00 64 02 11 00 c8 00 b1 01 08 | 00 00 00 08 01 06 e1 e4 ed 69 ee 8d
 58.433 rs>sx 21 13 00 0e 00 c8 00 64 00 07 01 08 dc a3 | 21 00 96 00 00 c8 00 b1 00 64 02 11 01 08 | 00 00 00 0b 01 02 0d 0a 13 02 00 03 0e 01 00
 58.433 rs>sx 21 13 00 0e 00 c8 00 64 00 08 01 08 dc a2 | 21 00 96 00 00 c8 00 b1 00 64 02 11 01 08 | 00 00 00 12 01 0a 50 41 53 53 57 4f 52 44 3a 20 00 03 01 ff 02 00
 58.473 sx>rs 21 13 00 0e 00 64 00 c8 00 07 01 08 dc a3 | 21 00 82 94 00 64 02 11 00 c8 00 b1 01 08 | 00 00 00 02 21 00
 60.760 sx>rs 21 13 00 0e 00 64 00 c8 00 08 01 08 dc a2 | 21 00 82 84 00 64 02 11 00 c8 00 b1 01 08 | 00 00 00 0d 01 0b 72 65 74 72 6f e1 e4 ed 69 ee 8d
 60.802 rs>sx 21 13 00 0e 00 c8 00 64 00 09 01 08 dc a1 | 21 00 96 00 00 c8 00 b1 00 64 02 11 01 08 | 00 00 00 2e 01 17 0d 0a 49 6e 76 61 6c 69 64 20 75 73 65 72 2f 70 61 73 73 77 6f 72 64 00 00 03 01 01 13 02 00 02 01 08 0d 0a 45 4e 54 45 52 20 02 00
 74.321 sx>rs 21 13 00 0e 00 64 00 c8 00 09 01 08 dc a1 | 21 00 82 84 00 64 02 11 00 c8 00 b1 01 08 | 00 00 00 09 01 07 53 59 53 d4 c5 4d 8d
 74.327 rs>sx 21 13 00 0e 00 c8 00 64 00 0a 01 08 dc a0 | 21 00 96 00 00 c8 00 b1 00 64 02 11 01 08 | 00 00 00 0b 01 02 0d 0a 13 02 00 03 0e 01 00
 74.327 rs>sx 21 13 00 0e 00 c8 00 64 00 0b 01 08 dc 9f | 21 00 96 00 00 c8 00 b1 00 64 02 11 01 08 | 00 00 00 12 01 0a 50 41 53 53 57 4f 52 44 3a 20 00 03 01 ff 02 00
 74.384 sx>rs 21 13 00 0e 00 64 00 c8 00 0a 01 08 dc a0 | 21 00 82 94 00 64 02 11 00 c8 00 b1 01 08 | 00 00 00 02 21 00
 76.631 sx>rs 21 13 00 0e 00 64 00 c8 00 0b 01 08 dc 9f | 21 00 82 84 00 64 02 11 00 c8 00 b1 01 08 | 00 00 00 09 01 07 53 59 53 d4 c5 4d 8d
 76.658 rs>sx 21 13 00 0e 00 c8 00 64 00 0c 01 08 dc 9e | 21 00 96 00 00 c8 00 b1 00 64 02 11 01 08 | 00 00 00 13 01 02 0d 0a 00 03 01 01 01 02 4f 4b 13 02 00 06 0e 01 01
 76.658 rs>sx 21 13 00 0e 00 c8 00 64 00 0d 01 08 dc 9d | 21 00 96 00 00 c8 00 b1 00 64 02 11 01 08 | 00 00 00 0e 01 02 0d 0a 13 02 00 0a 01 02 23 20 02 00
 76.715 sx>rs 21 13 00 0e 00 64 00 c8 00 0c 01 08 dc 9e | 21 00 82 94 00 64 02 11 00 c8 00 b1 01 08 | 00 00 00 02 21 00
 81.994 sx>rs 21 13 00 0e 00 64 00 c8 00 0d 01 08 dc 9d | 21 00 82 84 00 64 02 11 00 c8 00 b1 01 08 | 00 00 00 07 01 05 48 c5 cc 50 8d
 82.028 rs>sx 21 13 00 0e 00 c8 00 64 00 0e 01 08 dc 9c | 21 00 96 00 00 c8 00 b1 00 64 02 11 01 08 | 00 00 00 d6 01 ca 0d 0a 2d 2d 2d 2d 2d 20 43 4f 4d 4d 41 4e 44 53 20 2d 2d 2d 2d 2d 0d 0a 20 20 31 2d 34 20 20 20 20 20 74 69 6d 65 2f 64 61 74 65 2f 65 63 68 6f 2f 64 69 73 63 0d 0a 20 20 73 74 61 74 20 20 20 20 73 65 73 73 69 6f 6e 20 69 6e 66 6f 0d 0a 20 20 77 68 6f 20 20 20 20 20 6c 69 73 74 20 75 73 65 72 73 0d 0a 20 20 74 65 6c 6c 20 4e 20 20 6d 73 67 20 61 20 75 73 65 72 0d 0a 20 20 77 61 6c 6c 20 20 20 20 62 72 6f 61 64 63 61 73 74 20 74 78 74 0d 0a 20 20 6c 69 73 74 20 20 20 20 73 65 72 76 65 72 73 7c 73 65 72 76 69 63 65 7c 72 6f 75 74 65 0d 0a 20 20 68 65 6c 70 20 20 20 20 74 68 69 73 20 6c 69 73 74 0d 0a 13 02 00 0a 01 02 23 20 02 00
 87.387 sx>rs 21 13 00 0e 00 64 00 c8 00 0e 01 08 dc 9c | 21 00 82 84 00 64 02 11 00 c8 00 b1 01 08 | 00 00 00 06 01 04 77 e8 6f 8d
 87.419 rs>sx 21 13 00 0e 00 c8 00 64 00 0f 01 08 dc 9b | 21 00 96 00 00 c8 00 b1 00 64 02 11 01 08 | 00 00 00 30 01 23 0d 0a 20 20 54 41 44 20 20 20 55 73 65 72 0d 0a 3d 3d 3d 3e 20 74 74 79 31 20 20 53 59 53 54 45 4d 0d 0a 00 13 02 00 0a 01 02 23 20 02 00
 89.873 sx>rs 21 13 00 0e 00 64 00 c8 00 0f 01 08 dc 9b | 21 00 82 84 00 64 02 11 00 c8 00 b1 01 08 | 00 00 00 04 01 02 b4 8d
 89.918 rs>sx 21 13 00 0e 00 c8 00 64 00 10 01 08 dc 9a | 21 00 96 00 00 c8 00 b1 00 64 02 11 01 08 | 00 00 00 1f 01 19 0d 0a 2d 2d 2d 20 44 49 53 43 4f 4e 4e 45 43 54 49 4e 47 20 2d 2d 2d 0d 0a 00 0e 01 00
 89.918 rs>sx 21 13 00 0e 00 c8 00 64 00 11 01 08 dc 99 | 21 00 96 00 00 c8 00 b1 00 64 02 11 01 08 | 00 00 00 0d 00 04 03 00 00 00 00 03 01 00 0e 01 00
 89.918 rs>sx 21 13 00 0e 00 c8 00 64 00 12 01 08 dc 98 | 21 00 96 00 00 c8 00 b1 00 64 02 11 01 08 | 00 00 00 12 01 0c 0d 0a 2d 2d 45 58 49 54 2d 2d 0d 0a 13 02 00 0b
 89.918 rs>sx 21 13 00 0e 00 c8 00 64 00 13 01 08 dc 97 | 21 00 96 00 00 c8 00 b1 00 64 02 11 01 08 | 00 00 00 03 0e 01 01
 89.918 rs>sx 21 13 00 0e 00 c8 00 64 00 14 00 06 dd 98 | 21 00 82 54 00 c8 00 b1 00 64 01 56 00 06 | 00 00 00 02 fd 00
 89.918 rs>sx 21 13 00 0e 00 c8 00 64 00 15 00 08 dd 95 | 21 00 82 00 00 c8 00 b1 00 64 02 11 00 08 | 00 00 00 02 09 00
 89.958 sx>rs 21 13 00 0e 00 64 00 c8 00 10 01 08 dc 9a | 21 00 82 94 00 64 02 11 00 c8 00 b1 01 08 | 00 00 00 02 21 00
 89.974 rs>sx 21 13 00 07 00 c8 00 64 00 10 ff ed dd bb
```
