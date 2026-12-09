# sintranx's COSMOS file server and CONNECT-TO against a private copy of D100 (2026-12-09)

Who ran it: an agent for the sintranx session. Which machine: the private copy of the D100 machine (RetroCore,
SINTRAN III VSX/500 K, system 100) from `d100-copy-connect-to-2026-12-09.md`, same folder and ports (terminal
20310, console 20311, HDLC 2 20362), started and stopped by its own process number, driven only over its
terminal TCP port. Not the real D100. No real ND hardware.

sintranx: `~/repos/sintranx` master `6f7439c` (ndmonlib `2d5bd01`, the file server as service FASERV), Debug
build in a scratch folder (not the repository's `build/`), started with no window (`SDL_VIDEO_DRIVER=dummy`),
`--user SYSTEM --mcp-port 20380 --mon-log`, driven over its MCP server.

## Set-up

- sintranx root (scratch): `USERS.JSON` with SYSTEM (user 0) and TESTER (user 1); `SYSTEM/SXFILE.TXT`
  (45 bytes, two lines), `TESTER/TFILE.TXT`; `SYSTEM/COS-CONN-TO-E02.PROG` (335,872 bytes, the copy already used
  in WSL's temp folder by earlier runs).
- `SINTRANX/settings/XMSG.json`: system 19999 named D19999, link mode `connect` to the relay, logical unit 752,
  remote 100 named D100.
- `SINTRANX/services/FASERV.json`: `{"name":"FASERV","program":"SINTRANX:FASERV","start":"boot",
  "parameters":{"token":"90BB","conversation":"42"}}`. At start sintranx logged
  `COSMOS file server: *FA-SERVER port 0001`.
- A TCP relay in WSL between sintranx and the copy's HDLC 2 port (through the WSL default gateway address) wrote
  every read, each direction, as hex with a relay clock in seconds. The frames below are rebuilt from those reads:
  split at `7E`, `7D x` turned back into `x XOR 20`, and every frame's FCS checked (all good after that step, none
  good without it, so this link escapes `7E`/`7D` inside a frame).
- On sintranx, `START-TADADM` before step 1.

## Run 0: sintranx connected while the copy was booting - the copy's start-up stopped

sintranx and the relay were started before the copy finished booting. The link came up at relay time 26.6 s
(the copy's console: `XROUT: Link started, LUN 1362B`). Within one second the copy sent a letter to port 0 of
sintranx:

```
   27.767 D100>SX  21 13 00 0e 4e 1f 00 64 00 00 01 00 8f 5b 21 00 86 c4 4e 1f 00 00 00 64 02 3b 01 00 01 4b 00 04 01 02 4e 1f
```

Sub-header flags 86, role C4, from 100 port 023B to 19999 port 0000, body `01 4B 00 04 01 02 4E 1F`: service
4Bh = 75 = 113B, which `XMSG-PL-VALUES-L.INCL` names `XSGSY` ("Get routing info for system N"), with one
parameter 01, length 2, value 4E1Fh = 19999. sintranx sent the XMSG acknowledgement (`21 13 00 03 ...`) and then
logged

```
sintranx: XMSG link stopped: XROUT: service 113B in a letter from 100:023B: not measured
```

and sent nothing more (no RR either) until it was stopped at 250 s. The copy's console then showed nothing after
`Link started` for 8 minutes: no `CHATSV` line, no `START COSMOS BASIC MODULE`, and its terminal answered ESC with
`SYSTEM UNAVAILABLE`. After a restart of the copy with nobody on HDLC 2, it printed `CHATSV ...` 3 s and
`START COSMOS BASIC MODULE` 3 s after `Link started` (the same order as the boot logged before this run). That
the unanswered XSGSY is what held the start-up is NOT VALIDATED (only these two boots were seen). What a real
SINTRAN answers to XSGSY is not measured here.

sintranx was then started again after the copy's boot had finished. That time no XSGSY letter came, and the
link stayed up for the rest of the run (19 minutes); every later step used that link.

## Step 1: `COS-CONN-TO-E02 D100` on sintranx - works

Screen on sintranx (blank lines left out):

```
@START-TADADM
@COS-CONN-TO-E02 D100
COSMOS CONNECT-TO PROGRAM VERSION - E02 , September 25, 1987
=== CONNECTION ESTABLISHED ===
    TAD LOGICAL UNIT NO: 775
    LOCAL CHARACTER IS : 0 (ascii value)
    (Allowed idle time: 1 minute)
 10.34.40      9 DECEMBER   1998
 SINTRAN III - VSX/500 K
--- RETROCORE EMULATED K ---
ENTER SYSTEM
PASSWORD:
OK
(Allowed idle time: 30 minutes)
R@WHO-IS-ON
         36  SYSTEM
        774  SYSTEM
===>    775  SYSTEM
        670  SYSTEM
R@LOGOUT
 10.34.57      9 DECEMBER   1998
--EXIT--
(Allowed idle time: 1 minute)
-- DISCONNECTED FROM: D100 --
Returning to: D19999 , as user: SYSTEM
@
```

Keys: ESCAPE after "ESTABLISHED", `SYSTEM` CR, CR, `WHO-IS-ON` CR, `LOGOUT` CR, then NUL (the local character).
The MON 336B function 12B stop of the last run did not come back. The `R@` prompt is the copy's (body
`... 52 40 02 00`, as in the last run).

The message to a closed port (M79 item 6) did NOT happen in this run. After the program ended (10:35:11) the
copy sent no `00 00 00 02 FD 00` poll and nothing else to sintranx's old TAD port 0197 in the 17 minutes the link
stayed up (relay log read to the end: outside the steps below the copy sent no frame except the XMSG
acknowledgements that close each step).
The last run saw the poll about 60 and 120 s after the program stopped; why not this time is not known.

## Step 2: the copy as the client of sintranx's file server

Commands typed on the copy, logged in as SYSTEM with a blank password. Forms from libxmsg
`extras/docs/cosmos/file-server-design.md` 5.4.

| # | Command on the copy | Result on the copy | sintranx |
|---|---|---|---|
| 2a | `COPY-FILE D19999."(SYSTEM)RCLIVE:TXT",(SYSTEM)FROMND:TXT` | back to `@`, no message | `SYSTEM/RCLIVE.TXT`, 92 bytes, and `RCLIVE.TXT.xat` (rights 1271, owner SYSTEM) |
| 2b | `COPY-FILE "SXBACK:TXT",D19999.(SYSTEM)SXFILE:TXT` | after 5 min: `"(SYSTEM)SXFILE:TXT"` / `NO ANSWER FROM REMOTE SYSTEM; FILE-ACCESS CONNECTION ABORTED` | server stopped: `an open with access 'L', no quotes, field 3 0: not in the captures (BUGS.md M90)` |
| 2b' | `CREATE-FILE SXBACK:TXT,0`, then `COPY-FILE (SYSTEM)SXBACK:TXT,D19999.(SYSTEM)SXFILE:TXT` | the same abort after 5 min | the same stop, access `'L'` |
| 2c | `LIST-FILES D19999(SYSTEM).`, CR to `OUTPUT FILE:` | (copy stopped before the 5 min were up) | server stopped: `the directory walk (LIST-FILES, FILE-STATISTICS): a closed file's header word and last word in the walk entry are not known (BUGS.md M90)` |
| 2d | `COPY-FILE (SYSTEM)SXBACK:TXT,D19999.(SYSTEM)NOSUCH:TXT` (second terminal) | (copy stopped before the 5 min were up) | server stopped: access `'C'` |
| 2d' | `COPY-FILE (SYSTEM)SXBACK:TXT,D19999.(SYSTEM)NOSUCH2:TXT` | (copy stopped before the 5 min were up) | server stopped: access `'H'` |

Between the stops the service was stopped and started again over MCP (`service_stop`, `service_start`).
Before that, `service_list` said `FASERV running boot *FA-SERVER port 0001` although the server had stopped
(sintranx BUGS S64, seen as described there).

### 2a, the write: byte-equal

`RCLIVE.TXT` in the sintranx root and `FROMND:TXT` taken off the copy's disc after the copy was stopped
(`ndtool -x`) are byte-equal (92 bytes, SHA-256 `84239240...b0c4f3f9`). Every byte has bit 7 clear in both, so
the parity question did not arise for this file. The copy's `FILE-STATISTICS` said `1 PAGE , 92 BYTES IN FILE`.

The exchange (relay times; "C" the copy as client, "S" sintranx's server; every body as sent, envelope
`type conversation counter 00 token`):

| Time | From | Body | Meaning |
|---|---|---|---|
| 964.623 | C | `1b 41 00 14 ff 0a "*FA-SERVER" fe 06 "D19999" 07 e2 00 00 00 02 64 00 a2 00 ff 92` | connect letter to port 0, client's conversation 0002, pad byte 92 |
| 964.628 | S | `07 d2 00 02 00 42 64 00` | CONFIRM, conversation 0042 |
| 964.760 | C | `07 f0 00 42 80 00 00 01 92 00 02 92 00 01 f2 00 01 a2 07 d0 f2 00 02 8c 06 92 00 01 92 00 01 f2 00 03 bd "BAK03  SYSTEM" f2 00 04 8c 38 b0 10 "SYSTEM'" (00 x 9) e1 80 b0 10 (00 x 16) b0 10 (00 x 16) f2 00 ff` | RESERVE, step 1, asker BAK03, user SYSTEM, password word 0 |
| 964.770 | S | `07 a2 00 02 01 00 92 2a` / `07 f0 00 02 80 00 90 bb 92 00 02 92 00 01 f2 00 ff 00` | short ack 1; reply to RESERVE |
| 964.899 | C | `07 a2 00 42 01 00 84 85` / `07 f0 00 42 81 00 d7 61 92 00 05 92 00 02 f2 00 02 b0 16 '"(SYSTEM)RCLIVE:TXT"'E' f2 00 03 92 00 01 f2 00 ff` | short ack; OPEN step 2, `"(SYSTEM)RCLIVE:TXT"'E` (quotes round user and name: create), access E, field 3 = 1 |
| 964.913 | S | `07 a2 00 02 02 00 92 2a` / `07 f0 00 02 81 00 90 bb 92 00 05 92 00 02 f2 00 02 a2 00 40 f2 00 ff 00` | short ack 2; OPEN reply, field 2 = 0040 |
| 965.070 | C | `07 a2 00 42 02 00 84 85` / `07 f0 00 42 82 00 d7 61 92 00 07 92 00 03 f2 00 01 a2 08 00 f2 00 ff 0a` | SET-BLOCK-SIZE 0800 (2048), step 3 |
| 965.076 | S | `07 a2 00 02 03 00 92 2a` / `07 f0 00 02 82 00 90 bb 92 00 07 92 00 03 f2 00 ff 00` | short ack 3; reply |
| 965.192 | C | `07 a2 00 42 03 00 84 85` / `07 f0 00 42 83 00 d7 61 92 00 09 92 00 04 f2 00 01 a4 00 00 00 00 f2 00 ff b0` | WRITE block 0, step 4 |
| 965.197 | S | `07 a2 00 02 04 00 92 2a` | short ack 4 |
| 965.252 / 965.345 | C | `07 f0 00 42 04 00 d7 61` + the 92 file bytes + zeros (1024 bytes in all) | first data message of block 0 (counter 04, bit 7 clear); carried in an XMSG frame of type 0A and its continuation of type 0C |
| 965.360 | S | `07 a2 00 02 05 00 92 2a` | short ack 5 |
| 965.453 / 965.484 | C | `07 f0 00 42 85 00 00 01` + 1024 zeros | second data message (token 0001), frames 0A and 0C |
| 965.502 | S | `07 a2 00 02 06 00 92 2a` / `07 f0 00 02 83 00 90 bb 92 00 09 92 00 04 f2 00 ff 00` | short ack 6; WRITE reply |
| 965.591 | C | `07 a2 00 42 04 00 84 85` / `07 f0 00 42 86 00 d7 61 92 00 0c 92 00 05 f2 00 01 92 00 3b f2 00 02 8c 80 05 a4 00 00 00 5b f2 00 ff` | SPECIAL 3B (set end of file) step 5, last byte 5Bh = length 92 - 1 |
| 965.603 | S | `07 a2 00 02 07 00 92 2a` / `07 f0 00 02 84 00 90 bb 92 00 0c 92 00 05 f2 00 ff 00` | short ack 7; reply |
| 965.728 | C | `07 a2 00 42 05 00 84 85` / `07 f0 00 42 87 00 d7 61 92 00 06 92 00 06 f2 00 ff 0a` | CLOSE step 6 |
| 965.745 | S | `07 a2 00 02 08 00 92 2a` / `07 f0 00 02 85 00 90 bb 92 00 06 92 00 06 f2 00 ff 00` | short ack 8; reply |
| 965.943 | C | `07 a2 00 42 06 00 84 85` / `07 f0 00 42 88 00 d7 61 92 00 03 92 00 07 f2 00 ff 06` | RELEASE step 7 |
| 965.947 | S | `07 a2 00 02 09 00 92 2a` / `07 f0 00 02 86 00 90 bb 92 00 03 92 00 07 f2 00 ff 00` | short ack 9; reply |
| 966.050 | C | `07 a2 00 42 07 00 84 85` / `07 82 00 42 00 02 80 00 00 00` | short ack; SESSION FINISHED |
| 966.068 | S | `07 c0 00 02 00 42 00 00` | CLOSE |

### 2b to 2d, the stops

Every attempt went the same way until the open: connect letter, CONFIRM, RESERVE and its reply, both short acks,
then the client's OPEN. The server sent its short ack for the OPEN and then stopped (whole server, *FA-SERVER no
longer named). The copy sent nothing more for that conversation: no resend, no session finished, nothing at the
abort. Its COPY-FILE gave up after about 5 minutes (2b: open at 10:40:48, message seen at 10:45:52; 2b': open
10:46:09, message 10:51:12; the screen was read by polling, a few seconds' accuracy).

The OPEN requests of a read, as sent by the copy:

| Step | Time | OPEN body |
|---|---|---|
| 2b | 991.314 | `07 f0 00 43 81 00 d7 7e 92 00 05 92 00 02 f2 00 02 b0 14 "(SYSTEM)SXFILE:TXT'L" f2 00 ff` |
| 2b' | 1311.699 | `07 f0 00 42 81 00 d7 9b 92 00 05 92 00 02 f2 00 02 b0 14 "(SYSTEM)SXFILE:TXT'L" f2 00 ff` |
| 2d | 1350.306 | `07 f0 00 42 81 00 d7 61 92 00 05 92 00 02 f2 00 02 b0 14 "(SYSTEM)NOSUCH:TXT'C" f2 00 ff` |
| 2d' | 1655.760 | `07 f0 00 42 81 00 d7 7e 92 00 05 92 00 02 f2 00 02 b0 15 "(SYSTEM)NOSUCH2:TXT'H" f2 00 ff 00` |

Seen in these four and not in the captures the server was built from:

- The access character after the apostrophe was L, L, C, H on four read opens of the same command form. The
  design doc's run against another D100 copy saw V for a read. Whether the character means anything for a read,
  or is left over in the client's buffer, is not known (libxmsg BUGS C1 lists it as not understood).
- The token of the client's second request was D77E, D79B, D761, D77E (and D7B8 on the LIST-FILES request);
  `fa_envelope.h` says a client puts D761 on every request after the first. In 2a the write's requests all
  carried D761.
- No field 3 on a read open (the write open had `f2 00 03 92 00 01`).

Because the open stopped the server, the missing-file refusal (SINTRAN error 46) was never reached: 2d and 2d'
stopped at the access character before the file was looked up.

The LIST-FILES request (2c, 1625.500):

```
07 f0 00 42 81 00 d7 b8 92 00 0c 92 00 02 f2 00 01 92 00 78 f2 00 02 8c 80 46 b0 3e
"(SYSTEM)'STEM).(SYSTEM)'M" (00 x 13) 41 cf b6 3f b6 08 b7 06 86 cf 00 00 ba b6 00 00 00 0f ba b6 00 00 00 0f
a2 00 00 a2 ff ff f2 00 ff 39
```

SPECIAL 0078 (next object entry), step 2, cursor FFFF (first). The server short-acked it and stopped with the
M90 walk text above. The name block carries `(SYSTEM)'STEM).(SYSTEM)'M`; that the part after the first
apostrophe is left-over buffer content is NOT VALIDATED.

## Faults found

1. **XSGSY (XROUT service 113B) in a letter stops the link** (run 0). Frame above. When the link comes up while
   the copy is starting, the copy asks sintranx's XROUT for routing to 19999; sintranx stops the link. The copy's
   start-up did not go on while that letter stood unanswered (causation not validated). Not reproduced when
   sintranx connected after the boot.
2. **A read open with an access character other than the captured ones stops the whole file server** (2b, 2b',
   2d, 2d'), access L, C, H; ndmonlib BUGS M90. No read from sintranx worked in this run. The client waits
   5 minutes for the open's reply and then aborts.
3. **The directory walk stops the whole file server** (2c), as expected from M90.
4. **The Services tool keeps saying running after the server stopped** (sintranx BUGS S64), seen as described.
5. A server restart starts the conversation numbers again at the configured 0042: two different conversations
   in this run both had 0042. Whether a real server ever reuses a number is not measured.

Not seen: the MON 336B function 12B stop (gone), and the link stop on a message for a closed port (no such
message came).

## Every XMSG data frame, in order

Relay time, direction, the frame after the HDLC address and control and before the FCS (link-level frames,
RR and the XMSG acknowledgement frames `21 13 00 03` are counted, not listed). Runs of 8 or more zero bytes are
written `(00 x N)`. In the TAD frames of step 1 the sub-header's last length word is the buffer size, not the
body length.

```
---- run 0 (sintranx connected during the copy's boot)
   27.690 D100>SX  21 13 00 19 4e 1f 00 64 ff ff 00 01 90 4f
   27.706 SX>D100  21 13 00 13 00 64 4e 1f ff ff 00 01 90 55
   27.767 D100>SX  21 13 00 0e 4e 1f 00 64 00 00 01 00 8f 5b 21 00 86 c4 4e 1f 00 00 00 64 02 3b 01 00 01 4b 00 04 01 02 4e 1f
    (1 XMSG acknowledgement frame not listed)
---- sintranx start 10:33:41
---- step1 COS-CONN-TO-E02 D100 10:34:31
  614.071 SX>D100  21 13 00 19 00 64 4e 1f ff ff 00 01 90 4f
  614.143 D100>SX  21 13 00 13 4e 1f 00 64 ff ff 00 01 90 55
  614.152 SX>D100  21 13 00 0e 00 64 4e 1f 00 00 04 00 8c 5b 21 00 86 e4 00 64 00 00 4e 1f 01 97 04 00 00 41 00 10 ff 07 2a 54 41 44 41 44 4d 00 fe 04 44 31 30 30
  614.220 D100>SX  21 13 00 0e 4e 1f 00 64 00 00 04 00 8c 5b 21 00 86 40 4e 1f 01 97 00 64 03 53 04 00 00 41 00 08 01 02 00 01 02 02 00 09
  614.234 SX>D100  21 13 00 0e 00 64 4e 1f 00 01 04 00 8c 5a 21 00 82 84 00 64 03 53 4e 1f 01 97 04 00 00 00 00 09 06 00 1b 00 1c 01 00 ff 00
  614.356 D100>SX  21 13 00 0e 4e 1f 00 64 00 01 04 00 8c 5a 21 00 86 40 4e 1f 01 97 00 64 03 53 04 00 00 00 00 18 00 07 05 00 00 64 04 4a 1f 03 4b 00 04 00 0b 02 03 07 15 02 01 08 ff 00
  614.356 D100>SX  21 13 00 0e 4e 1f 00 64 00 02 01 08 8f 51 21 00 92 00 4e 1f 01 97 00 64 04 4a 01 08 00 00 00 02 18 00
  614.378 SX>D100  21 13 00 0e 00 64 4e 1f 00 02 01 08 8f 51 21 00 82 84 00 64 04 4a 4e 1f 01 97 01 08 00 00 00 13 0c 01 00 0d 02 00 67 0f 01 1b 1f 03 4c 01 04 2c 02 00 00
  622.516 SX>D100  21 13 00 0e 00 64 4e 1f 00 03 00 08 90 50 21 00 82 94 00 64 04 4a 4e 1f 01 97 00 08 00 00 00 02 08 00
  622.576 D100>SX  21 13 00 0e 4e 1f 00 64 00 03 00 08 90 50 21 00 86 00 4e 1f 01 97 00 64 04 4a 00 08 00 00 00 02 20 00
  622.576 D100>SX  21 13 00 0e 4e 1f 00 64 00 04 01 08 8f 4f 21 00 96 00 4e 1f 01 97 00 64 04 4a 01 08 00 00 00 02 16 00
  622.599 SX>D100  21 13 00 0e 00 64 4e 1f 00 04 01 08 8f 4f 21 00 82 94 00 64 04 4a 4e 1f 01 97 01 08 00 00 00 02 17 00
  623.401 D100>SX  21 13 00 0e 4e 1f 00 64 00 05 01 08 8f 4e 21 00 92 00 4e 1f 01 97 00 64 04 4a 01 08 00 00 00 02 16 00
  623.410 SX>D100  21 13 00 0e 00 64 4e 1f 00 05 01 08 8f 4e 21 00 82 94 00 64 04 4a 4e 1f 01 97 01 08 00 00 00 02 17 00
  623.463 D100>SX  21 13 00 0e 4e 1f 00 64 00 06 01 08 8f 4d 21 00 96 00 4e 1f 01 97 00 64 04 4a 01 08 00 00 00 7a 00 04 03 01 00 00 00 03 01 01 01 5d 0d 0a 20 31 30 2e 33 34 2e 34 30 20 20 20 20 20 20 39 20 44 45 43 45 4d 42 45 52 20 20 20 31 39 39 38 0d 0a 20 53 49 4e 54 52 41 4e 20 49 49 49 20 2d 20 56 53 58 2f 35 30 30 20 4b 20 0d 0a 2d 2d 2d 20 52 45 54 52 4f 43 4f 52 45 20 45 4d 55 4c 41 54 45 44 20 4b 20 2d 2d 2d 0d 0a 00 13 02 00 02 01 08 0d 0a 45 4e 54 45 52 20 02 00
  626.795 SX>D100  21 13 00 0e 00 64 4e 1f 00 06 01 08 8f 4d 21 00 82 84 00 64 04 4a 4e 1f 01 97 01 08 00 00 00 09 01 07 53 59 53 d4 c5 4d 8d
  626.823 D100>SX  21 13 00 0e 4e 1f 00 64 00 07 01 08 8f 4c 21 00 96 00 4e 1f 01 97 00 64 04 4a 01 08 00 00 00 0b 01 02 0d 0a 13 02 00 03 0e 01 00
  626.857 SX>D100  21 13 00 0e 00 64 4e 1f 00 07 01 08 8f 4c 21 00 82 94 00 64 04 4a 4e 1f 01 97 01 08 00 00 00 02 21 00
  626.915 D100>SX  21 13 00 0e 4e 1f 00 64 00 08 01 08 8f 4b 21 00 92 00 4e 1f 01 97 00 64 04 4a 01 08 00 00 00 12 01 0a 50 41 53 53 57 4f 52 44 3a 20 00 03 01 ff 02 00
  630.258 SX>D100  21 13 00 0e 00 64 4e 1f 00 08 01 08 8f 4b 21 00 82 84 00 64 04 4a 4e 1f 01 97 01 08 00 00 00 03 01 01 8d
  630.406 D100>SX  21 13 00 0e 4e 1f 00 64 00 09 01 08 8f 4a 21 00 96 00 4e 1f 01 97 00 64 04 4a 01 08 00 00 00 13 01 02 0d 0a 00 03 01 01 01 02 4f 4b 13 02 00 06 0e 01 01
  630.424 SX>D100  21 13 00 0e 00 64 4e 1f 00 09 01 08 8f 4a 21 00 82 94 00 64 04 4a 4e 1f 01 97 01 08 00 00 00 02 21 00
  630.545 D100>SX  21 13 00 0e 4e 1f 00 64 00 0a 01 08 8f 49 21 00 96 00 4e 1f 01 97 00 64 04 4a 01 08 00 00 00 0e 01 02 0d 0a 13 02 00 0a 01 02 52 40 02 00
  637.013 SX>D100  21 13 00 0e 00 64 4e 1f 00 0a 01 08 8f 49 21 00 82 84 00 64 04 4a 4e 1f 01 97 01 08 00 00 00 0c 01 0a d7 48 cf 2d c9 53 2d cf 4e 8d
  637.121 D100>SX  21 13 00 0e 4e 1f 00 64 00 0b 01 08 8f 48 21 00 96 00 4e 1f 01 97 00 64 04 4a 01 08 00 00 00 64 01 58 0d 0a 0d 0a 20 20 20 20 20 20 20 20 20 33 36 20 20 53 59 53 54 45 4d 0d 0a 20 20 20 20 20 20 20 20 37 37 34 20 20 53 59 53 54 45 4d 0d 0a 3d 3d 3d 3e 20 20 20 20 37 37 35 20 20 53 59 53 54 45 4d 0d 0a 20 20 20 20 20 20 20 20 36 37 30 20 20 53 59 53 54 45 4d 0d 0a 13 02 00 0a 01 02 52 40 02 00
  640.576 SX>D100  21 13 00 0e 00 64 4e 1f 00 0b 01 08 8f 48 21 00 82 84 00 64 04 4a 4e 1f 01 97 01 08 00 00 00 09 01 07 cc cf 47 cf 55 d4 8d
  640.639 D100>SX  21 13 00 0e 4e 1f 00 64 00 0c 01 08 8f 47 21 00 96 00 4e 1f 01 97 00 64 04 4a 01 08 00 00 00 27 01 22 0d 0a 20 31 30 2e 33 34 2e 35 37 20 20 20 20 20 20 39 20 44 45 43 45 4d 42 45 52 20 20 20 31 39 39 38 0e 01 00
  640.661 SX>D100  21 13 00 0e 00 64 4e 1f 00 0c 01 08 8f 47 21 00 82 94 00 64 04 4a 4e 1f 01 97 01 08 00 00 00 02 21 00
  641.085 D100>SX  21 13 00 0e 4e 1f 00 64 00 0d 01 08 8f 46 21 00 96 00 4e 1f 01 97 00 64 04 4a 01 08 00 00 00 0d 00 04 03 00 00 00 00 03 01 00 0e 01 00
  641.107 SX>D100  21 13 00 0e 00 64 4e 1f 00 0d 01 08 8f 46 21 00 82 94 00 64 04 4a 4e 1f 01 97 01 08 00 00 00 02 21 00
  641.269 D100>SX  21 13 00 0e 4e 1f 00 64 00 0e 01 08 8f 45 21 00 96 00 4e 1f 01 97 00 64 04 4a 01 08 00 00 00 12 01 0c 0d 0a 2d 2d 45 58 49 54 2d 2d 0d 0a 13 02 00 0b
  641.269 D100>SX  21 13 00 0e 4e 1f 00 64 00 0f 01 08 8f 44 21 00 96 00 4e 1f 01 97 00 64 04 4a 01 08 00 00 00 03 0e 01 01
  641.292 SX>D100  21 13 00 0e 00 64 4e 1f 00 0e 01 08 8f 45 21 00 82 94 00 64 04 4a 4e 1f 01 97 01 08 00 00 00 02 18 00
  641.292 SX>D100  21 13 00 0e 00 64 4e 1f 00 0f 01 08 8f 44 21 00 82 94 00 64 04 4a 4e 1f 01 97 01 08 00 00 00 02 21 00
  649.319 SX>D100  21 13 00 0e 00 64 4e 1f 00 10 00 08 90 43 21 00 82 94 00 64 04 4a 4e 1f 01 97 00 08 00 00 00 02 09 00
    (33 XMSG acknowledgement frames not listed)
---- step2a write 10:40:04
  964.623 D100>SX  21 13 00 0e 4e 1f 00 64 00 10 00 24 90 27 21 00 86 e4 4e 1f 00 00 00 64 04 6b 00 24 1b 41 00 14 ff 0a 2a 46 41 2d 53 45 52 56 45 52 fe 06 44 31 39 39 39 39 07 e2 00 00 00 02 64 00 a2 00 ff 92
  964.628 SX>D100  21 13 00 0e 00 64 4e 1f 00 11 00 08 90 42 21 00 82 84 00 64 04 6b 4e 1f 01 dc 00 08 07 d2 00 02 00 42 64 00
  964.760 D100>SX  21 13 00 0e 4e 1f 00 64 00 11 00 70 8f da 21 00 82 84 4e 1f 01 dc 00 64 04 6b 00 70 07 f0 00 42 80 00 00 01 92 00 02 92 00 01 f2 00 01 a2 07 d0 f2 00 02 8c 06 92 00 01 92 00 01 f2 00 03 bd 42 41 4b 30 33 20 20 53 59 53 54 45 4d f2 00 04 8c 38 b0 10 53 59 53 54 45 4d 27 (00 x 9) e1 80 b0 10 (00 x 16) b0 10 (00 x 16) f2 00 ff
  964.770 SX>D100  21 13 00 0e 00 64 4e 1f 00 12 00 08 90 41 21 00 82 84 00 64 04 6b 4e 1f 01 dc 00 08 07 a2 00 02 01 00 92 2a
  964.770 SX>D100  21 13 00 0e 00 64 4e 1f 00 13 00 12 90 36 21 00 82 84 00 64 04 6b 4e 1f 01 dc 00 12 07 f0 00 02 80 00 90 bb 92 00 02 92 00 01 f2 00 ff 00
  964.899 D100>SX  21 13 00 0e 4e 1f 00 64 00 12 00 08 90 41 21 00 82 84 4e 1f 01 dc 00 64 04 6b 00 08 07 a2 00 42 01 00 84 85
  964.899 D100>SX  21 13 00 0e 4e 1f 00 64 00 13 00 32 90 16 21 00 82 84 4e 1f 01 dc 00 64 04 6b 00 32 07 f0 00 42 81 00 d7 61 92 00 05 92 00 02 f2 00 02 b0 16 22 28 53 59 53 54 45 4d 29 52 43 4c 49 56 45 3a 54 58 54 22 27 45 f2 00 03 92 00 01 f2 00 ff
  964.912 SX>D100  21 13 00 0e 00 64 4e 1f 00 14 00 08 90 3f 21 00 82 84 00 64 04 6b 4e 1f 01 dc 00 08 07 a2 00 02 02 00 92 2a
  964.913 SX>D100  21 13 00 0e 00 64 4e 1f 00 15 00 18 90 2e 21 00 82 84 00 64 04 6b 4e 1f 01 dc 00 18 07 f0 00 02 81 00 90 bb 92 00 05 92 00 02 f2 00 02 a2 00 40 f2 00 ff 00
  964.992 D100>SX  21 13 00 0e 4e 1f 00 64 00 14 00 08 90 3f 21 00 82 84 4e 1f 01 dc 00 64 04 6b 00 08 07 a2 00 42 02 00 84 85
  965.070 D100>SX  21 13 00 0e 4e 1f 00 64 00 15 00 18 90 2e 21 00 82 84 4e 1f 01 dc 00 64 04 6b 00 18 07 f0 00 42 82 00 d7 61 92 00 07 92 00 03 f2 00 01 a2 08 00 f2 00 ff 0a
  965.076 SX>D100  21 13 00 0e 00 64 4e 1f 00 16 00 08 90 3d 21 00 82 84 00 64 04 6b 4e 1f 01 dc 00 08 07 a2 00 02 03 00 92 2a
  965.076 SX>D100  21 13 00 0e 00 64 4e 1f 00 17 00 12 90 32 21 00 82 84 00 64 04 6b 4e 1f 01 dc 00 12 07 f0 00 02 82 00 90 bb 92 00 07 92 00 03 f2 00 ff 00
  965.161 D100>SX  21 13 00 0e 4e 1f 00 64 00 16 00 08 90 3d 21 00 82 84 4e 1f 01 dc 00 64 04 6b 00 08 07 a2 00 42 03 00 84 85
  965.192 D100>SX  21 13 00 0e 4e 1f 00 64 00 17 00 1a 90 2a 21 00 82 84 4e 1f 01 dc 00 64 04 6b 00 1a 07 f0 00 42 83 00 d7 61 92 00 09 92 00 04 f2 00 01 a4 00 00 00 00 f2 00 ff b0
  965.197 SX>D100  21 13 00 0e 00 64 4e 1f 00 18 00 08 90 3b 21 00 82 84 00 64 04 6b 4e 1f 01 dc 00 08 07 a2 00 02 04 00 92 2a
  965.252 D100>SX  21 13 00 0a 4e 1f 00 64 00 18 04 08 8c 3f 21 00 82 84 4e 1f 01 dc 00 64 04 6b 04 08 07 f0 00 42 04 00 d7 61 48 45 4c 4c 4f 20 46 52 4f 4d 20 4e 4f 44 45 20 31 30 32 0d 0a 54 48 49 53 20 46 49 4c 45 20 4c 49 56 45 53 20 4f 4e 20 57 49 4e 44 4f 57 53 20 41 4e 44 20 49 53 20 53 45 52 56 45 44 20 42 59 20 4f 55 52 20 46 41 20 53 45 52 56 45 52 0d 0a 4c 49 4e 45 20 54 48 52 45 45 0d 0a (00 x 494)
  965.345 D100>SX  21 13 00 0c 4e 1f 00 64 00 18 02 52 8d f3 (00 x 438)
  965.360 SX>D100  21 13 00 0e 00 64 4e 1f 00 19 00 08 90 3a 21 00 82 84 00 64 04 6b 4e 1f 01 dc 00 08 07 a2 00 02 05 00 92 2a
  965.453 D100>SX  21 13 00 0a 4e 1f 00 64 00 19 04 08 8c 3e 21 00 82 84 4e 1f 01 dc 00 64 04 6b 04 08 07 f0 00 42 85 00 00 01 (00 x 586)
  965.484 D100>SX  21 13 00 0c 4e 1f 00 64 00 19 02 52 8d f2 (00 x 438)
  965.501 SX>D100  21 13 00 0e 00 64 4e 1f 00 1a 00 08 90 39 21 00 82 84 00 64 04 6b 4e 1f 01 dc 00 08 07 a2 00 02 06 00 92 2a
  965.502 SX>D100  21 13 00 0e 00 64 4e 1f 00 1b 00 12 90 2e 21 00 82 84 00 64 04 6b 4e 1f 01 dc 00 12 07 f0 00 02 83 00 90 bb 92 00 09 92 00 04 f2 00 ff 00
  965.591 D100>SX  21 13 00 0e 4e 1f 00 64 00 1a 00 08 90 39 21 00 82 84 4e 1f 01 dc 00 64 04 6b 00 08 07 a2 00 42 04 00 84 85
  965.591 D100>SX  21 13 00 0e 4e 1f 00 64 00 1b 00 22 90 1e 21 00 82 84 4e 1f 01 dc 00 64 04 6b 00 22 07 f0 00 42 86 00 d7 61 92 00 0c 92 00 05 f2 00 01 92 00 3b f2 00 02 8c 80 05 a4 00 00 00 5b f2 00 ff
  965.603 SX>D100  21 13 00 0e 00 64 4e 1f 00 1c 00 08 90 37 21 00 82 84 00 64 04 6b 4e 1f 01 dc 00 08 07 a2 00 02 07 00 92 2a
  965.603 SX>D100  21 13 00 0e 00 64 4e 1f 00 1d 00 12 90 2c 21 00 82 84 00 64 04 6b 4e 1f 01 dc 00 12 07 f0 00 02 84 00 90 bb 92 00 0c 92 00 05 f2 00 ff 00
  965.728 D100>SX  21 13 00 0e 4e 1f 00 64 00 1c 00 08 90 37 21 00 82 84 4e 1f 01 dc 00 64 04 6b 00 08 07 a2 00 42 05 00 84 85
  965.728 D100>SX  21 13 00 0e 4e 1f 00 64 00 1d 00 12 90 2c 21 00 82 84 4e 1f 01 dc 00 64 04 6b 00 12 07 f0 00 42 87 00 d7 61 92 00 06 92 00 06 f2 00 ff 0a
  965.745 SX>D100  21 13 00 0e 00 64 4e 1f 00 1e 00 08 90 35 21 00 82 84 00 64 04 6b 4e 1f 01 dc 00 08 07 a2 00 02 08 00 92 2a
  965.745 SX>D100  21 13 00 0e 00 64 4e 1f 00 1f 00 12 90 2a 21 00 82 84 00 64 04 6b 4e 1f 01 dc 00 12 07 f0 00 02 85 00 90 bb 92 00 06 92 00 06 f2 00 ff 00
  965.866 D100>SX  21 13 00 0e 4e 1f 00 64 00 1e 00 08 90 35 21 00 82 84 4e 1f 01 dc 00 64 04 6b 00 08 07 a2 00 42 06 00 84 85
  965.943 D100>SX  21 13 00 0e 4e 1f 00 64 00 1f 00 12 90 2a 21 00 82 84 4e 1f 01 dc 00 64 04 6b 00 12 07 f0 00 42 88 00 d7 61 92 00 03 92 00 07 f2 00 ff 06
  965.947 SX>D100  21 13 00 0e 00 64 4e 1f 00 20 00 08 90 33 21 00 82 84 00 64 04 6b 4e 1f 01 dc 00 08 07 a2 00 02 09 00 92 2a
  965.947 SX>D100  21 13 00 0e 00 64 4e 1f 00 21 00 12 90 28 21 00 82 84 00 64 04 6b 4e 1f 01 dc 00 12 07 f0 00 02 86 00 90 bb 92 00 03 92 00 07 f2 00 ff 00
  966.050 D100>SX  21 13 00 0e 4e 1f 00 64 00 20 00 08 90 33 21 00 82 84 4e 1f 01 dc 00 64 04 6b 00 08 07 a2 00 42 07 00 84 85
  966.050 D100>SX  21 13 00 0e 4e 1f 00 64 00 21 00 0a 90 30 21 00 82 84 4e 1f 01 dc 00 64 04 6b 00 0a 07 82 00 42 00 02 80 00 00 00
  966.068 SX>D100  21 13 00 0e 00 64 4e 1f 00 22 00 08 90 31 21 00 82 84 00 64 04 6b 4e 1f 01 dc 00 08 07 c0 00 02 00 42 00 00
    (38 XMSG acknowledgement frames not listed)
---- step2b read SXFILE 10:40:48
  991.113 D100>SX  21 13 00 0e 4e 1f 00 64 00 22 00 24 90 15 21 00 86 e4 4e 1f 00 00 00 64 04 6b 00 24 1b 41 00 14 ff 0a 2a 46 41 2d 53 45 52 56 45 52 fe 06 44 31 39 39 39 39 07 e2 00 00 00 04 64 00 a2 00 ff 00
  991.131 SX>D100  21 13 00 0e 00 64 4e 1f 00 23 00 08 90 30 21 00 82 84 00 64 04 6b 4e 1f 01 a5 00 08 07 d2 00 04 00 43 64 00
  991.205 D100>SX  21 13 00 0e 4e 1f 00 64 00 23 00 70 8f c8 21 00 82 84 4e 1f 01 a5 00 64 04 6b 00 70 07 f0 00 43 80 00 00 01 92 00 02 92 00 01 f2 00 01 a2 07 d0 f2 00 02 8c 06 92 00 01 92 00 01 f2 00 03 bd 42 41 4b 30 33 20 20 53 59 53 54 45 4d f2 00 04 8c 38 b0 10 53 59 53 54 45 4d 27 (00 x 9) e1 80 b0 10 (00 x 16) b0 10 (00 x 16) f2 00 ff
  991.212 SX>D100  21 13 00 0e 00 64 4e 1f 00 24 00 08 90 2f 21 00 82 84 00 64 04 6b 4e 1f 01 a5 00 08 07 a2 00 04 01 00 92 2a
  991.212 SX>D100  21 13 00 0e 00 64 4e 1f 00 25 00 12 90 24 21 00 82 84 00 64 04 6b 4e 1f 01 a5 00 12 07 f0 00 04 80 00 90 bb 92 00 02 92 00 01 f2 00 ff 00
  991.314 D100>SX  21 13 00 0e 4e 1f 00 64 00 24 00 08 90 2f 21 00 82 84 4e 1f 01 a5 00 64 04 6b 00 08 07 a2 00 43 01 00 84 85
  991.314 D100>SX  21 13 00 0e 4e 1f 00 64 00 25 00 2a 90 0c 21 00 82 84 4e 1f 01 a5 00 64 04 6b 00 2a 07 f0 00 43 81 00 d7 7e 92 00 05 92 00 02 f2 00 02 b0 14 28 53 59 53 54 45 4d 29 53 58 46 49 4c 45 3a 54 58 54 27 4c f2 00 ff
  991.334 SX>D100  21 13 00 0e 00 64 4e 1f 00 26 00 08 90 2d 21 00 82 84 00 64 04 6b 4e 1f 01 a5 00 08 07 a2 00 04 02 00 92 2a
    (8 XMSG acknowledgement frames not listed)
---- FASERV restart 10:45:57
---- step2b' read SXFILE into an existing file 10:46:08
 1311.531 D100>SX  21 13 00 0e 4e 1f 00 64 00 26 00 24 90 11 21 00 86 e4 4e 1f 00 00 00 64 04 6b 00 24 1b 41 00 14 ff 0a 2a 46 41 2d 53 45 52 56 45 52 fe 06 44 31 39 39 39 39 07 e2 00 00 00 06 64 00 a2 00 ff 00
 1311.533 SX>D100  21 13 00 0e 00 64 4e 1f 00 27 00 08 90 2c 21 00 82 84 00 64 04 6b 4e 1f 01 c3 00 08 07 d2 00 06 00 42 64 00
 1311.591 D100>SX  21 13 00 0e 4e 1f 00 64 00 27 00 70 8f c4 21 00 82 84 4e 1f 01 c3 00 64 04 6b 00 70 07 f0 00 42 80 00 00 01 92 00 02 92 00 01 f2 00 01 a2 07 d0 f2 00 02 8c 06 92 00 01 92 00 01 f2 00 03 bd 42 41 4b 30 33 20 20 53 59 53 54 45 4d f2 00 04 8c 38 b0 10 53 59 53 54 45 4d 27 (00 x 9) e1 80 b0 10 (00 x 16) b0 10 (00 x 16) f2 00 ff
 1311.594 SX>D100  21 13 00 0e 00 64 4e 1f 00 28 00 08 90 2b 21 00 82 84 00 64 04 6b 4e 1f 01 c3 00 08 07 a2 00 06 01 00 92 2a
 1311.594 SX>D100  21 13 00 0e 00 64 4e 1f 00 29 00 12 90 20 21 00 82 84 00 64 04 6b 4e 1f 01 c3 00 12 07 f0 00 06 80 00 90 bb 92 00 02 92 00 01 f2 00 ff 00
 1311.699 D100>SX  21 13 00 0e 4e 1f 00 64 00 28 00 08 90 2b 21 00 82 84 4e 1f 01 c3 00 64 04 6b 00 08 07 a2 00 42 01 00 84 85
 1311.699 D100>SX  21 13 00 0e 4e 1f 00 64 00 29 00 2a 90 08 21 00 82 84 4e 1f 01 c3 00 64 04 6b 00 2a 07 f0 00 42 81 00 d7 9b 92 00 05 92 00 02 f2 00 02 b0 14 28 53 59 53 54 45 4d 29 53 58 46 49 4c 45 3a 54 58 54 27 4c f2 00 ff
 1311.716 SX>D100  21 13 00 0e 00 64 4e 1f 00 2a 00 08 90 29 21 00 82 84 00 64 04 6b 4e 1f 01 c3 00 08 07 a2 00 06 02 00 92 2a
    (8 XMSG acknowledgement frames not listed)
---- FASERV restart 10:46:46
---- step2d missing file (second terminal) 10:46:47
 1350.107 D100>SX  21 13 00 0e 4e 1f 00 64 00 2a 00 24 90 0d 21 00 86 e4 4e 1f 00 00 00 64 06 40 00 24 1b 41 00 14 ff 0a 2a 46 41 2d 53 45 52 56 45 52 fe 06 44 31 39 39 39 39 07 e2 00 00 00 02 64 00 a2 00 ff 00
 1350.111 SX>D100  21 13 00 0e 00 64 4e 1f 00 2b 00 08 90 28 21 00 82 84 00 64 06 40 4e 1f 01 f1 00 08 07 d2 00 02 00 42 64 00
 1350.215 D100>SX  21 13 00 0e 4e 1f 00 64 00 2b 00 70 8f c0 21 00 82 84 4e 1f 01 f1 00 64 06 40 00 70 07 f0 00 42 80 00 00 01 92 00 02 92 00 01 f2 00 01 a2 07 d0 f2 00 02 8c 06 92 00 01 92 00 01 f2 00 03 bd 42 41 4b 30 35 20 20 53 59 53 54 45 4d f2 00 04 8c 38 b0 10 53 59 53 54 45 4d 27 (00 x 9) e1 80 b0 10 (00 x 16) b0 10 (00 x 16) f2 00 ff
 1350.232 SX>D100  21 13 00 0e 00 64 4e 1f 00 2c 00 08 90 27 21 00 82 84 00 64 06 40 4e 1f 01 f1 00 08 07 a2 00 02 01 00 92 2a
 1350.232 SX>D100  21 13 00 0e 00 64 4e 1f 00 2d 00 12 90 1c 21 00 82 84 00 64 06 40 4e 1f 01 f1 00 12 07 f0 00 02 80 00 90 bb 92 00 02 92 00 01 f2 00 ff 00
 1350.306 D100>SX  21 13 00 0e 4e 1f 00 64 00 2c 00 08 90 27 21 00 82 84 4e 1f 01 f1 00 64 06 40 00 08 07 a2 00 42 01 00 84 85
 1350.306 D100>SX  21 13 00 0e 4e 1f 00 64 00 2d 00 2a 90 04 21 00 82 84 4e 1f 01 f1 00 64 06 40 00 2a 07 f0 00 42 81 00 d7 61 92 00 05 92 00 02 f2 00 02 b0 14 28 53 59 53 54 45 4d 29 4e 4f 53 55 43 48 3a 54 58 54 27 43 f2 00 ff
 1350.313 SX>D100  21 13 00 0e 00 64 4e 1f 00 2e 00 08 90 25 21 00 82 84 00 64 06 40 4e 1f 01 f1 00 08 07 a2 00 02 02 00 92 2a
    (8 XMSG acknowledgement frames not listed)
---- FASERV restart 10:50:17
---- step2c LIST-FILES 10:51:18
 1625.179 D100>SX  21 13 00 0e 4e 1f 00 64 00 2e 00 24 90 09 21 00 86 e4 4e 1f 00 00 00 64 04 6b 00 24 1b 41 00 14 ff 0a 2a 46 41 2d 53 45 52 56 45 52 fe 06 44 31 39 39 39 39 07 e2 00 00 00 08 64 00 a2 00 ff 00
 1625.184 SX>D100  21 13 00 0e 00 64 4e 1f 00 2f 00 08 90 24 21 00 82 84 00 64 04 6b 4e 1f 01 af 00 08 07 d2 00 08 00 42 64 00
 1625.313 D100>SX  21 13 00 0e 4e 1f 00 64 00 2f 00 70 8f bc 21 00 82 84 4e 1f 01 af 00 64 04 6b 00 70 07 f0 00 42 80 00 00 01 92 00 02 92 00 01 f2 00 01 a2 07 d0 f2 00 02 8c 06 92 00 01 92 00 01 f2 00 03 bd 42 41 4b 30 33 20 20 53 59 53 54 45 4d f2 00 04 8c 38 b0 10 53 59 53 54 45 4d 27 (00 x 9) e1 80 b0 10 (00 x 16) b0 10 (00 x 16) f2 00 ff
 1625.326 SX>D100  21 13 00 0e 00 64 4e 1f 00 30 00 08 90 23 21 00 82 84 00 64 04 6b 4e 1f 01 af 00 08 07 a2 00 08 01 00 92 2a
 1625.326 SX>D100  21 13 00 0e 00 64 4e 1f 00 31 00 12 90 18 21 00 82 84 00 64 04 6b 4e 1f 01 af 00 12 07 f0 00 08 80 00 90 bb 92 00 02 92 00 01 f2 00 ff 00
 1625.500 D100>SX  21 13 00 0e 4e 1f 00 64 00 30 00 08 90 23 21 00 82 84 4e 1f 01 af 00 64 04 6b 00 08 07 a2 00 42 01 00 84 85
 1625.500 D100>SX  21 13 00 0e 4e 1f 00 64 00 31 00 64 8f c6 21 00 82 84 4e 1f 01 af 00 64 04 6b 00 64 07 f0 00 42 81 00 d7 b8 92 00 0c 92 00 02 f2 00 01 92 00 78 f2 00 02 8c 80 46 b0 3e 28 53 59 53 54 45 4d 29 27 53 54 45 4d 29 2e 28 53 59 53 54 45 4d 29 27 4d (00 x 13) 41 cf b6 3f b6 08 b7 06 86 cf 00 00 ba b6 00 00 00 0f ba b6 00 00 00 0f a2 00 00 a2 ff ff f2 00 ff 39
 1625.511 SX>D100  21 13 00 0e 00 64 4e 1f 00 32 00 08 90 21 21 00 82 84 00 64 04 6b 4e 1f 01 af 00 08 07 a2 00 08 02 00 92 2a
    (8 XMSG acknowledgement frames not listed)
---- FASERV restart 10:51:47
---- step2d' missing file again 10:51:50
 1655.295 D100>SX  21 13 00 0e 4e 1f 00 64 00 32 00 24 90 05 21 00 86 e4 4e 1f 00 00 00 64 06 40 00 24 1b 41 00 14 ff 0a 2a 46 41 2d 53 45 52 56 45 52 fe 06 44 31 39 39 39 39 07 e2 00 00 00 04 64 00 a2 00 ff 00
 1655.307 SX>D100  21 13 00 0e 00 64 4e 1f 00 33 00 08 90 20 21 00 82 84 00 64 06 40 4e 1f 01 fd 00 08 07 d2 00 04 00 42 64 00
 1655.436 D100>SX  21 13 00 0e 4e 1f 00 64 00 33 00 70 8f b8 21 00 82 84 4e 1f 01 fd 00 64 06 40 00 70 07 f0 00 42 80 00 00 01 92 00 02 92 00 01 f2 00 01 a2 07 d0 f2 00 02 8c 06 92 00 01 92 00 01 f2 00 03 bd 42 41 4b 30 35 20 20 53 59 53 54 45 4d f2 00 04 8c 38 b0 10 53 59 53 54 45 4d 27 (00 x 9) e1 80 b0 10 (00 x 16) b0 10 (00 x 16) f2 00 ff
 1655.450 SX>D100  21 13 00 0e 00 64 4e 1f 00 34 00 08 90 1f 21 00 82 84 00 64 06 40 4e 1f 01 fd 00 08 07 a2 00 04 01 00 92 2a
 1655.450 SX>D100  21 13 00 0e 00 64 4e 1f 00 35 00 12 90 14 21 00 82 84 00 64 06 40 4e 1f 01 fd 00 12 07 f0 00 04 80 00 90 bb 92 00 02 92 00 01 f2 00 ff 00
 1655.760 D100>SX  21 13 00 0e 4e 1f 00 64 00 34 00 08 90 1f 21 00 82 84 4e 1f 01 fd 00 64 06 40 00 08 07 a2 00 42 01 00 84 85
 1655.760 D100>SX  21 13 00 0e 4e 1f 00 64 00 35 00 2c 8f fa 21 00 82 84 4e 1f 01 fd 00 64 06 40 00 2c 07 f0 00 42 81 00 d7 7e 92 00 05 92 00 02 f2 00 02 b0 15 28 53 59 53 54 45 4d 29 4e 4f 53 55 43 48 32 3a 54 58 54 27 48 f2 00 ff 00
 1655.776 SX>D100  21 13 00 0e 00 64 4e 1f 00 36 00 08 90 1d 21 00 82 84 00 64 06 40 4e 1f 01 fd 00 08 07 a2 00 04 02 00 92 2a
    (8 XMSG acknowledgement frames not listed)
---- stop 10:52:17
```

## Not done

- No read from sintranx to the copy completed, so a copy back and its byte comparison were not made.
- The missing-file refusal was not reached (fault 2 stops the server first).
- Nothing was fixed here; the faults are for ndmonlib (M90: the access characters, the walk; XSGSY) and
  sintranx (S64).

## Rerun after the open rule change (same day, 11:55 to 12:05)

Who ran it: an agent for the sintranx session, on the same private D100 copy (same folder and ports, started and
stopped by its process number, driven only over its terminal TCP port from WSL through the gateway address).
sintranx: `~/repos/sintranx` `7fb1c30` (ndmonlib `ee63222`: read or write is taken from field 3 and the create
quotes, not from the character after the apostrophe; RetroIO's file server reads that character the same way,
see ndmonlib BUGS M90). Debug build in a scratch folder, no window, MCP on 20380, the same frame-logging relay,
FASERV with token 90BB and conversation 42. The copy was fully booted (`START COSMOS BASIC MODULE`) before
sintranx connected; no XSGSY letter came. Scratch root: `SYSTEM/SXFILE.TXT` 45 bytes (two text lines and an
empty one), `USERS.JSON` with the `ndfs.*` fields GetUserEntry needs (values chosen for the test, not measured).

| # | Command on the copy | Result on the copy | sintranx |
|---|---|---|---|
| R1 | `COPY-FILE "SXRD1:TXT",D19999.(SYSTEM)SXFILE:TXT` | `NO ANSWER FROM REMOTE SYSTEM; FILE-ACCESS CONNECTION ABORTED`; SXRD1:TXT made, 0 pages, 0 bytes | open served; server stopped at the first data message (below) |
| R2 | `COPY-FILE "SXRD2:TXT",D19999.(SYSTEM)NOSUCH:TXT` | `"(SYSTEM)NOSUCH:TXT"` / `NO SUCH FILE NAME`, back to `@` | refused with 46 |
| R3 | `COPY-FILE D19999."(SYSTEM)RCLIVE2:TXT",(SYSTEM)FROMND:TXT` | back to `@`, no message | `RCLIVE2.TXT` 92 bytes, SHA-256 `84239240...b0c4f3f9`, the same as FROMND:TXT in 2a: byte-equal |
| R4 | `LIST-FILES D19999(SYSTEM).`, CR to `OUTPUT FILE:` | no answer before the copy was stopped | the walk ended its conversation by name (M90); the server went on |

The read open (R1) carried `'L'` again, and the token `D77E` (escaped as `7D 5E` on the line):

```
D100>SX 07 f0 00 43 81 00 d7 7e 92 00 05 92 00 02 f2 00 02 b0 14 "(SYSTEM)SXFILE:TXT'L" f2 00 ff
SX>D100 07 a2 00 04 02 00 92 2a                                                         short ack 2
SX>D100 07 f0 00 04 81 00 90 bb 92 00 05 92 00 02 f2 00 02 a2 00 40 f2 00 03 a4 00 00 00 2d f2 00 ff 00
                                                                   OPEN reply: file 0040, 45 bytes
```

Then SET-BLOCK-SIZE 0800 (step 3) and SPECIAL 21 (file information, step 4) were answered, the read request
(step 5) was short-acked, and sintranx logged

```
COSMOS file server stopped: *FA-SERVER: sending a 1032-byte message from port 2 gave -1001: XMSG: the link to
system 100 has no room for a message now (window full): waiting for it is not built
```

The copy's next message for that session port was refused by sintranx with an XEIMA error frame and no
acknowledgement (relay 41.448, `21 13 00 07 00 64 4e 1f 00 14 ff ed`), and the link stayed up: R2, R3 and R4 ran
over it after `service_stop` / `service_start` of FASERV over MCP.

R2's open and reply:

```
D100>SX 07 f0 00 44 81 00 d7 9b 92 00 05 92 00 02 f2 00 02 b0 14 "(SYSTEM)NOSUCH:TXT'C" f2 00 ff
SX>D100 07 f0 00 06 81 00 90 bb 92 00 05 92 00 02 f2 00 01 a2 00 2e f2 00 ff        error 46
```

CONNECT-TO, sintranx to the copy (`START-TADADM`, `COS-CONN-TO-E02 D100`, after a restart of sintranx):
`=== CONNECTION ESTABLISHED ===`, then

```
[STOP] 200B XMSGFunction: XMSG: the link to system 100 has no room for a messag(e)
```

The same "window full" stop as R1. The run of 10:34 (ndmonlib `2d5bd01`) did not stop here; where between
`2d5bd01` and `ee63222` it started is NOT VALIDATED. Because of it, CONNECT-TO the other way and the 2-minute idle
check of the TADADM poll were not run. A first try of CONNECT-TO stopped earlier, at GetUserEntry (44B), because
the scratch `USERS.JSON` lacked the `ndfs.*` fields (set-up fault, fixed); the try after that stopped at 321B
function 7 "after a program that ended neither by ..." (the session left by the first stop; gone after the
restart).

New fault: **the XMSG link's send window being full stops the sender** (file server data message, MON 200B from
COS-CONN-TO-E02): "waiting for it is not built". No read from sintranx has completed yet, so the copy-back
comparison is still not made.
