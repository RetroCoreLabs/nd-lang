# CONNECT-TO between a lane-2 SINTRAN and sintranx over HDLC-over-TCP: every frame (2026-12-08)

For sintranx PLAN Phase 2 and ndmonlib BUGS M79. One real SINTRAN (lane 2) linked to one sintranx; the
real CONNECT-TO (`COS-CONN-TO-E02`) run from each side into the other. Compared with the lane2<->lane2
capture in `connect-to-remote-lane2-2026-12-08.md` (called "the lane-2 capture" below). Measured by
Claude for the owner; no real ND hardware.

## Setup

- **Real side = system 100, LANEA**: SINTRAN III VSX/500 L on nd100x (checkout 0e4ab46), the machine of
  `tools/image/lane2-lib.sh` plus `[controller.hdlc.1]` mode client to 127.0.0.1:5922, on a private copy
  of `ND5000.IMG` (md5 `7fa5fbba...`, CPU number left at 100) with `(SYSTEM)COS-CONN-TO-E02:PROG` (md5
  `e97354d9...`) put on with `ndtool --put`. Guest MON trace on (`ND100X_GUEST_MON_TRACE=1`). Console
  through `tools/image/nd-session.sh`, user SYSTEM on terminal 1.
- **sintranx = system 200, LANEB**: sintranx 8c7bbc7 (ndmonlib pin 360dd04), built into a private build
  folder, a fresh root like `tests/test_link_app.py` makes, `SINTRANX/settings/XMSG.json`:
  `{"system_number":200,"system_name":"LANEB","link":{"mode":"listen","address":"127.0.0.1","port":5921,
  "logical_unit":752,"remote_number":100,"remote_name":"LANEA"}}`. Driven through its MCP server.
- Between them a throw-away TCP relay 5922 -> 5921 that wrote every TCP read with time and direction in
  hex. Frames below are split at `7E`, `7D` escapes undone, FCS last. The relay and scripts were not kept.
- On the real side: `SET-AVAILABLE`; XMSG-COMMAND: `DEFINE-LOCAL-SYSTEM 100` (warning, `Ok`),
  `DEFINE-REMOTE-NAME 100,LANEA,100` (`Ok`), `START-LINK,1360,,,-1,,` (`Ok`, `** XROUT: Link started, LUN
  1360B **`), `DEFINE-REMOTE-NAME 100,LANEB,200` (`Ok`), `DEFINE-FRIEND-SYSTEM` / `LANEB` (`Ok`), `EXIT`,
  `START-TADADM`. On sintranx: `START-TADADM`. No frame crossed for the DEFINE-REMOTE-NAME and
  DEFINE-FRIEND-SYSTEM commands (relay log empty between link start and the first letter).

## 1. Link start

```
103.151 real>sx 01 3f 00 64   fcs 2e09      SABM, info 0064 (100)
103.156 sx>real 01 73 00 c8   fcs 9dc5      UA, info 00c8 (200)
103.156 sx>real 09 01 00 c8   fcs 2515
103.257 real>sx 01 73 00 64   fcs fbaa      UA from the real side too
103.257 real>sx 09 01 00 64   fcs 437a
133.273 sx>real 09 11 00 c8   fcs b090
```

Difference from the lane-2 capture: there both sides sent SABM; here sintranx sent no SABM of its own
(it answered the real SABM with UA) and the real side still sent UA. The link came up. Link-level frames
(`09 xx <node>`, `01 xx`) are libxmsg's and are not decoded further here: NOT DECODED.

## 2. Real CONNECT-TO (LANEA) into sintranx (LANEB): PASSED

Console of the real side:

```
@COS-CONN-TO-E02
COSMOS CONNECT-TO PROGRAM VERSION - E02 , September 25, 1987
C-T: CONNECT-TO LANEB
=== CONNECTION ESTABLISHED ===
    TAD LOGICAL UNIT NO: 768
    LOCAL CHARACTER IS : 0 (ascii value)
    (Allowed idle time: 1 minute)
<ESCAPE>
 09.32.22      8 DECEMBER   1996
 SINTRAN III - VSX/500 L

ENTER SYSTEM
PASSWORD:
OK
(Allowed idle time: 30 minutes)
R@WHO-IS-ON

          1  SYSTEM
===>    768  SYSTEM
R@LOGOUT
 09.32.33      8 DECEMBER   1996
--EXIT--
(Allowed idle time: 1 minute)


-- CONNECTION TIMEOUT --
To ensure that the TADs are available to active users,
a TAD not logged in cannot be held for more than 1 minute.


-- DISCONNECTED FROM: LANEB --
Returning to: LANEA , as user: SYSTEM
@
```

Every frame, from the first after the XMSG-COMMAND set-up to the last (full list in section 5). What the
real side sent is, field for field, what A sent in the lane-2 capture (only ports and sequence numbers
differ): 86/E4 letter, 86/84 TAD open, 86/84 first TAD message `0c 01 08 0d 02 00 00 ...`, 96/94 and 96/84
TAD data, 82/94 7DCON. What sintranx sent differs from what lane-2 B sent in these points:

| What | lane-2 B | sintranx |
|---|---|---|
| Before the letter | (not in that capture) | the real side sent a subtype `19` frame (`21 13 00 19 00 c8 00 64 ff ff 00 01`), sintranx answered subtype `13` (`21 13 00 13 00 64 00 c8 ff ff 00 01`) |
| TADADM's answer to the letter (12 bytes) and to the TAD open (28 bytes) | frame flags **86**, role **40** | frame flags **82**, role **00** |
| TAD data to the real CONNECT-TO | **92**/00 and **96**/00 | always **82**/00 |
| `FD 00` from TADADM's port, 82/54, XMCSM 0006 | sent (2 s after log-in, 50 s after LOGOUT) | **never sent** |
| Banner | adds `--- RETROCORE EMULATED L ---` | no such line (sintranx's own text) |
| Delay of sintranx's answers | 0.1 s | 0.0-0.02 s |

Bodies of TADADM's answers (`00 41 00 08 01 02 00 00 02 02 00 0a`, the 28-byte answer naming the TAD
`00 c8 01 6a`) and every TAD data body (7DUMM `18`, `20`, `16`, banner, `13 02 00 xx`, PASSWORD,
OK, `R@`, the four LOGOUT letters, `0e 01 01`) are byte for byte the lane-2 B bodies except for the
text that differs (date, banner line, WHO-IS-ON list).

**Measured: the real SINTRAN accepted role 00h / frame flags 82h on every message from sintranx**
(TADADM answers and TAD data): the real CONNECT-TO logged in, ran WHO-IS-ON, logged out and returned to
`@`. Which call or state sets 86h/40h and 92h/96h on lane 2 is still NOT MEASURED (M79).

On the real side, the guest MON trace shows the real CONNECT-TO calling **MON 14B (ClearOutBuffer) with
T 1** (P=135066) before it printed `-- CONNECTION TIMEOUT --`: return **skip**, A 1, D 27B, T 1, X 4153B,
the registers as loaded (trace lines `[GMON 14B] P=135066 A=000001 D=000027 T=000001 X=004153` /
`[GRET 14B] skip A=000001 D=000027 T=000001 X=004153`). The calls just before it: MON 11B, 312B, 321B
three times, 36B, 52B; after it MON 2B (the text).

## 3. sintranx CONNECT-TO (LANEB) into the real SINTRAN (LANEA): STOPPED

Console of sintranx:

```
@COS-CONN-TO-E02 LANEA

COSMOS CONNECT-TO PROGRAM VERSION - E02 , September 25, 1987
=== CONNECTION ESTABLISHED ===
    TAD LOGICAL UNIT NO: 768
    LOCAL CHARACTER IS : 0 (ascii value)
    (Allowed idle time: 1 minute)

 09.38.53     16 DECEMBER   1988
 SINTRAN III - VSX/500 L
--- RETROCORE EMULATED L ---

ENTER

[STOP] MON 14B: no ND-100 calling form (no calling.nd100 block in its YAML)
[STOP] at P=135065: A=000001 D=000001 T=000001 X=004064 B=004241 L=021230

-- dump COS-CONN-T-001:DUMP --

@
```

(The ESCAPE came 12 s after CONNECTION ESTABLISHED because of a fault in the driving script, not in
either system.) The letter, TADADM's answers and the TAD open crossed and were accepted: the real TADADM
answered with 86/40 (12 bytes) and 86/40 (28 bytes, TAD `00 64 05 37`), and the TAD sent 92/00 and
96/00 data, as lane-2 B did. Then, 5 s after the banner, **the real TADADM sent `FD 00` (82/54, XMCSM
0006)** to sintranx's CONNECT-TO; sintranx acknowledged it, and the CONNECT-TO then called **MON 14B with
T 1**, which ndmonlib stops by name (no ND-100 calling form; the ND-500 handler is still a generated stub).

So FD is followed by ClearOutBuffer in CONNECT-TO, on this run; that FD is what the real CONNECT-TO in
section 2 answered with its own MON 14B is NOT MEASURED (there it came from CONNECT-TO's own idle timer:
sintranx sent no FD).

57 s later the real TADADM sent a second `FD 00` to the dead CONNECT-TO port (`100:04B9 -> 200:010B`);
sintranx acknowledged the frame and its link stopped by name: `XMSG link stopped: a message from
100:04B9 for port word 010B, which is not open here: what SINTRAN sends back is not measured`.

Differences sintranx's CONNECT-TO showed on the wire (same program, different MON answers):

| What | real CONNECT-TO (section 2 and the lane-2 capture) | CONNECT-TO on sintranx |
|---|---|---|
| Letter, TAD open | 86/E4, 86/84 | 86/E4, **82**/84 |
| First TAD message body | `0c 01 08 0d 02 00 00 0f 01 1b 1f 03 4c 01 04` | `0c 01 00 0d 02 00 67 0f 01 1b 1f 03 4c 01 04` |
| TAD data replies | 96/94 within 0.1 s | **82**/94, about 1 s to 6 s after the message they answer |

Which MON answers make CONNECT-TO write `01 00` / `00 67` instead of `01 08` / `00 00`: NOT MEASURED.
Why its replies come 1-6 s late on sintranx: NOT MEASURED.

## 4. Open after this run

1. **MON 14B (ClearOutBuffer) ND-100 form** - measured above for T 1 (skip, registers as loaded); other
   device numbers NOT MEASURED. Until it exists, CONNECT-TO from sintranx stops at the first FD.
2. What FD means and when TADADM sends it (here 5 s after the banner and again 57 s later; in the lane-2
   capture 2 s after log-in and 50 s after LOGOUT).
3. What a SINTRAN sends back for a message to a port that is not open (sintranx stops the link by name).
4. Role 40h / frame flags 86h, 92h, 96h on lane 2 (M79): the real side accepts 00h / 82h; what sets them
   is not measured.
5. The two bytes of CONNECT-TO's first TAD message, and the reply delay on sintranx.
6. sintranx sends no SABM of its own at link start.

## 5. Every frame

### Direction 1 (real CONNECT-TO into sintranx)

```
160.015 real>sx 09 00 | 21 13 00 19 00 c8 00 64 ff ff 00 01 dd a6   fcs 2f8d
160.030 sx>real 09 21 00 c8   fcs 1e16
160.030 sx>real 09 20 | 21 13 00 13 00 64 00 c8 ff ff 00 01 dd ac   fcs e15f
160.130 real>sx 89 22 | 21 13 00 0e 00 c8 00 64 00 00 04 00 d9 b2 | 21 00 86 e4 00 c8 00 00 00 64 05 66 04 00 | 00 41 00 11 ff 07 2a 54 41 44 41 44 4d 00 fe 05 4c 41 4e 45 42   fcs 7f60
160.131 sx>real 09 41 00 c8   fcs 5313
160.131 sx>real 09 42 | 21 13 00 03 00 64 00 c8 00 00 00 01 dd bc   fcs 6a70
160.131 sx>real 09 44 | 21 13 00 0e 00 64 00 c8 00 00 04 00 d9 b2 | 21 00 82 00 00 64 05 66 00 c8 00 ad 04 00 | 00 41 00 08 01 02 00 00 02 02 00 0a   fcs 4161
160.231 real>sx 09 64 | 21 13 00 03 00 c8 00 64 00 00 00 01 dd bc   fcs 9ba2
160.231 real>sx 89 66 | 21 13 00 0e 00 c8 00 64 00 01 04 00 d9 b1 | 21 00 86 84 00 c8 00 ad 00 64 05 66 04 00 | 00 00 00 09 06 00 1b 00 1c 01 00 ff 00   fcs c241
160.232 sx>real 09 61 00 c8   fcs 6810
160.232 sx>real 09 81 00 c8   fcs c919
160.232 sx>real 09 86 | 21 13 00 03 00 64 00 c8 00 01 00 01 dd bb   fcs ef83
160.232 sx>real 09 88 | 21 13 00 0e 00 64 00 c8 00 01 04 00 d9 b1 | 21 00 82 00 00 64 05 66 00 c8 00 ad 04 00 | 00 00 00 18 00 07 05 00 00 c8 01 6a 1f 03 4c 00 00 00 0b 02 03 00 15 02 01 08 ff 00   fcs d0a4
160.232 sx>real 09 8a | 21 13 00 0e 00 64 00 c8 00 02 01 08 dc a8 | 21 00 82 00 00 64 05 66 00 c8 01 6a 01 08 | 00 00 00 02 18 00   fcs 7df0
160.332 real>sx 09 c8 | 21 13 00 03 00 c8 00 64 00 01 00 01 dd bb   fcs 07d6
160.332 real>sx 09 ca | 21 13 00 03 00 c8 00 64 00 02 00 02 dd b9   fcs e997
160.332 real>sx 89 cc | 21 13 00 0e 00 c8 00 64 00 02 01 08 dc a8 | 21 00 86 84 00 c8 01 6a 00 64 05 66 01 08 | 00 00 00 0f 0c 01 08 0d 02 00 00 0f 01 1b 1f 03 4c 01 04   fcs d232
160.333 sx>real 09 a1 00 c8   fcs f21a
160.333 sx>real 09 c1 00 c8   fcs bf1f
160.333 sx>real 09 e1 00 c8   fcs 841c
160.333 sx>real 09 ec | 21 13 00 03 00 64 00 c8 00 02 00 01 dd ba   fcs e798
160.433 real>sx 09 e1 00 64   fcs e273
168.846 real>sx 09 ee | 21 13 00 0e 00 c8 00 64 00 03 00 08 dd a7 | 21 00 82 94 00 c8 01 6a 00 64 05 66 00 08 | 00 00 00 02 08 00   fcs 714f
168.850 sx>real 09 01 00 c8   fcs 2515
168.850 sx>real 09 0e | 21 13 00 03 00 64 00 c8 00 03 00 01 dd b9   fcs 72d8
168.850 sx>real 09 00 | 21 13 00 0e 00 64 00 c8 00 03 01 08 dc a7 | 21 00 82 00 00 64 05 66 00 c8 01 6a 01 08 | 00 00 00 02 20 00   fcs 4d64
168.850 sx>real 09 02 | 21 13 00 0e 00 64 00 c8 00 04 01 08 dc a6 | 21 00 82 00 00 64 05 66 00 c8 01 6a 01 08 | 00 00 00 02 16 00   fcs 40b6
168.950 real>sx 09 40 | 21 13 00 03 00 c8 00 64 00 03 00 01 dd b9   fcs 9a8d
168.950 real>sx 09 42 | 21 13 00 03 00 c8 00 64 00 04 00 02 dd b7   fcs 082b
168.950 real>sx 09 44 | 21 13 00 0e 00 c8 00 64 00 04 01 08 dc a6 | 21 00 96 94 00 c8 01 6a 00 64 05 66 01 08 | 00 00 00 02 17 00   fcs ce7d
168.951 sx>real 09 21 00 c8   fcs 1e16
168.951 sx>real 09 41 00 c8   fcs 5313
168.951 sx>real 09 61 00 c8   fcs 6810
168.951 sx>real 09 64 | 21 13 00 03 00 64 00 c8 00 04 00 01 dd b8   fcs 6aee
168.951 sx>real 09 66 | 21 13 00 0e 00 64 00 c8 00 05 01 08 dc a5 | 21 00 82 00 00 64 05 66 00 c8 01 6a 01 08 | 00 00 00 02 16 00   fcs 2926
169.051 real>sx 09 86 | 21 13 00 03 00 c8 00 64 00 05 00 01 dd b7   fcs 5643
169.051 real>sx 09 88 | 21 13 00 0e 00 c8 00 64 00 05 01 08 dc a5 | 21 00 96 94 00 c8 01 6a 00 64 05 66 01 08 | 00 00 00 02 17 00   fcs b887
169.052 sx>real 09 81 00 c8   fcs c919
169.052 sx>real 09 a1 00 c8   fcs f21a
169.052 sx>real 09 a8 | 21 13 00 03 00 64 00 c8 00 05 00 01 dd b7   fcs d5c0
169.052 sx>real 09 aa | 21 13 00 0e 00 64 00 c8 00 06 01 08 dc a4 | 21 00 82 00 00 64 05 66 00 c8 01 6a 01 08 | 00 00 00 5a 00 04 03 01 00 00 00 03 01 01 01 3e 0d 0a 20 30 39 2e 33 32 2e 32 32 20 20 20 20 20 20 38 20 44 45 43 45 4d 42 45 52 20 20 20 31 39 39 36 0d 0a 20 53 49 4e 54 52 41 4e 20 49 49 49 20 2d 20 56 53 58 2f 35 30 30 20 4c 0d 0a 13 02 00 02 01 08 0d 0a 45 4e 54 45 52 20 02 00   fcs 84d9
169.152 real>sx 09 ca | 21 13 00 03 00 c8 00 64 00 06 00 01 dd b6   fcs 6aad
169.153 sx>real 09 c1 00 c8   fcs bf1f
171.557 real>sx 89 cc | 21 13 00 0e 00 c8 00 64 00 06 01 08 dc a4 | 21 00 96 84 00 c8 01 6a 00 64 05 66 01 08 | 00 00 00 09 01 07 53 59 53 d4 c5 4d 8d   fcs f0e7
171.576 sx>real 09 e1 00 c8   fcs 841c
171.576 sx>real 09 ec | 21 13 00 03 00 64 00 c8 00 06 00 01 dd b6   fcs 9b7f
171.576 sx>real 89 ee | 21 13 00 0e 00 64 00 c8 00 07 01 08 dc a3 | 21 00 82 00 00 64 05 66 00 c8 01 6a 01 08 | 00 00 00 0b 01 02 0d 0a 13 02 00 03 0e 01 00   fcs 277b
171.676 real>sx 09 0e | 21 13 00 03 00 c8 00 64 00 07 00 01 dd b5   fcs cb18
171.676 real>sx 09 00 | 21 13 00 0e 00 c8 00 64 00 07 01 08 dc a3 | 21 00 96 94 00 c8 01 6a 00 64 05 66 01 08 | 00 00 00 02 21 00   fcs 7a1b
171.677 sx>real 09 01 00 c8   fcs 2515
171.677 sx>real 09 21 00 c8   fcs 1e16
171.677 sx>real 09 20 | 21 13 00 03 00 64 00 c8 00 07 00 01 dd b5   fcs 489b
171.677 sx>real 09 22 | 21 13 00 0e 00 64 00 c8 00 08 01 08 dc a2 | 21 00 82 00 00 64 05 66 00 c8 01 6a 01 08 | 00 00 00 12 01 0a 50 41 53 53 57 4f 52 44 3a 20 00 03 01 ff 02 00   fcs a3f8
171.777 real>sx 09 42 | 21 13 00 03 00 c8 00 64 00 08 00 01 dd b4   fcs c781
171.778 sx>real 09 41 00 c8   fcs 5313
174.182 real>sx 89 44 | 21 13 00 0e 00 c8 00 64 00 08 01 08 dc a2 | 21 00 96 84 00 c8 01 6a 00 64 05 66 01 08 | 00 00 00 03 01 01 8d   fcs d630
174.199 sx>real 09 61 00 c8   fcs 6810
174.199 sx>real 09 64 | 21 13 00 03 00 64 00 c8 00 08 00 01 dd b4   fcs 3653
174.299 real>sx 09 61 00 64   fcs 0e7f
174.617 sx>real 89 66 | 21 13 00 0e 00 64 00 c8 00 09 01 08 dc a1 | 21 00 82 00 00 64 05 66 00 c8 01 6a 01 08 | 00 00 00 13 01 02 0d 0a 00 03 01 01 01 02 4f 4b 13 02 00 06 0e 01 01   fcs 0e54
174.718 real>sx 09 86 | 21 13 00 03 00 c8 00 64 00 09 00 01 dd b3   fcs 4272
174.718 real>sx 09 88 | 21 13 00 0e 00 c8 00 64 00 09 01 08 dc a1 | 21 00 96 94 00 c8 01 6a 00 64 05 66 01 08 | 00 00 00 02 21 00   fcs 4e8a
174.724 sx>real 09 81 00 c8   fcs c919
174.724 sx>real 09 a1 00 c8   fcs f21a
174.724 sx>real 09 a8 | 21 13 00 03 00 64 00 c8 00 09 00 01 dd b3   fcs c1f1
174.724 sx>real 09 aa | 21 13 00 0e 00 64 00 c8 00 0a 01 08 dc a0 | 21 00 82 00 00 64 05 66 00 c8 01 6a 01 08 | 00 00 00 0e 01 02 0d 0a 13 02 00 0a 01 02 52 40 02 00   fcs a4c6
174.825 real>sx 09 ca | 21 13 00 03 00 c8 00 64 00 0a 00 01 dd b2   fcs 7e9c
174.825 sx>real 09 c1 00 c8   fcs bf1f
176.929 real>sx 09 cc | 21 13 00 0e 00 c8 00 64 00 0a 01 08 dc a0 | 21 00 96 84 00 c8 01 6a 00 64 05 66 01 08 | 00 00 00 0c 01 0a d7 48 cf 2d c9 53 2d cf 4e 8d   fcs a0dc
176.944 sx>real 09 e1 00 c8   fcs 841c
176.944 sx>real 09 ec | 21 13 00 03 00 64 00 c8 00 0a 00 01 dd b2   fcs 8f4e
176.944 sx>real 09 ee | 21 13 00 0e 00 64 00 c8 00 0b 01 08 dc 9f | 21 00 82 00 00 64 05 66 00 c8 01 6a 01 08 | 00 00 00 3a 01 2e 0d 0a 0d 0a 20 20 20 20 20 20 20 20 20 20 31 20 20 53 59 53 54 45 4d 0d 0a 3d 3d 3d 3e 20 20 20 20 37 36 38 20 20 53 59 53 54 45 4d 0d 0a 13 02 00 0a 01 02 52 40 02 00   fcs f0d7
177.045 real>sx 09 0e | 21 13 00 03 00 c8 00 64 00 0b 00 01 dd b1   fcs df29
177.045 sx>real 09 01 00 c8   fcs 2515
179.649 real>sx 89 00 | 21 13 00 0e 00 c8 00 64 00 0b 01 08 dc 9f | 21 00 96 84 00 c8 01 6a 00 64 05 66 01 08 | 00 00 00 09 01 07 cc cf 47 cf 55 d4 8d   fcs 8552
179.669 sx>real 09 21 00 c8   fcs 1e16
179.669 sx>real 09 20 | 21 13 00 03 00 64 00 c8 00 0b 00 01 dd b1   fcs 5caa
179.670 sx>real 89 22 | 21 13 00 0e 00 64 00 c8 00 0c 01 08 dc 9e | 21 00 82 00 00 64 05 66 00 c8 01 6a 01 08 | 00 00 00 27 01 22 0d 0a 20 30 39 2e 33 32 2e 33 33 20 20 20 20 20 20 38 20 44 45 43 45 4d 42 45 52 20 20 20 31 39 39 36 0e 01 00   fcs 7f30
179.770 real>sx 09 42 | 21 13 00 03 00 c8 00 64 00 0c 00 01 dd b0   fcs f3ea
179.770 real>sx 09 44 | 21 13 00 0e 00 c8 00 64 00 0c 01 08 dc 9e | 21 00 96 94 00 c8 01 6a 00 64 05 66 01 08 | 00 00 00 02 21 00   fcs 00bc
179.770 sx>real 09 41 00 c8   fcs 5313
179.770 sx>real 09 61 00 c8   fcs 6810
179.770 sx>real 09 64 | 21 13 00 03 00 64 00 c8 00 0c 00 01 dd b0   fcs 0238
179.770 sx>real 89 66 | 21 13 00 0e 00 64 00 c8 00 0d 01 08 dc 9d | 21 00 82 00 00 64 05 66 00 c8 01 6a 01 08 | 00 00 00 0d 00 04 03 00 00 00 00 03 01 00 0e 01 00   fcs a311
179.870 real>sx 09 86 | 21 13 00 03 00 c8 00 64 00 0d 00 01 dd af   fcs bf85
179.870 real>sx 09 88 | 21 13 00 0e 00 c8 00 64 00 0d 01 08 dc 9d | 21 00 96 94 00 c8 01 6a 00 64 05 66 01 08 | 00 00 00 02 21 00   fcs 7646
179.871 sx>real 09 81 00 c8   fcs c919
179.871 sx>real 09 a1 00 c8   fcs f21a
179.871 sx>real 09 a8 | 21 13 00 03 00 64 00 c8 00 0d 00 01 dd af   fcs 3c06
179.871 sx>real 09 aa | 21 13 00 0e 00 64 00 c8 00 0e 01 08 dc 9c | 21 00 82 00 00 64 05 66 00 c8 01 6a 01 08 | 00 00 00 12 01 0c 0d 0a 2d 2d 45 58 49 54 2d 2d 0d 0a 13 02 00 0b   fcs 0594
179.871 sx>real 89 ac | 21 13 00 0e 00 64 00 c8 00 0f 01 08 dc 9b | 21 00 82 00 00 64 05 66 00 c8 01 6a 01 08 | 00 00 00 03 0e 01 01   fcs fb12
179.971 real>sx 09 ea | 21 13 00 03 00 c8 00 64 00 0e 00 01 dd ae   fcs 5a26
179.971 real>sx 09 ec | 21 13 00 03 00 c8 00 64 00 0f 00 02 dd ac   fcs 8559
179.971 real>sx 09 ee | 21 13 00 0e 00 c8 00 64 00 0e 01 08 dc 9c | 21 00 96 94 00 c8 01 6a 00 64 05 66 01 08 | 00 00 00 02 18 00   fcs f9cb
179.971 real>sx 09 e0 | 21 13 00 0e 00 c8 00 64 00 0f 01 08 dc 9b | 21 00 96 94 00 c8 01 6a 00 64 05 66 01 08 | 00 00 00 02 21 00   fcs 626d
179.972 sx>real 09 c1 00 c8   fcs bf1f
179.972 sx>real 09 e1 00 c8   fcs 841c
179.972 sx>real 09 01 00 c8   fcs 2515
179.972 sx>real 09 0e | 21 13 00 03 00 64 00 c8 00 0e 00 01 dd ae   fcs 38c0
179.972 sx>real 09 21 00 c8   fcs 1e16
179.972 sx>real 09 20 | 21 13 00 03 00 64 00 c8 00 0f 00 01 dd ad   fcs a15d
180.072 real>sx 09 21 00 64   fcs 7879
210.078 sx>real 09 31 00 c8   fcs 8b93
239.924 real>sx 09 22 | 21 13 00 0e 00 c8 00 64 00 10 00 08 dd 9a | 21 00 82 94 00 c8 01 6a 00 64 05 66 00 08 | 00 00 00 02 09 00   fcs 9550
239.943 sx>real 09 41 00 c8   fcs 5313
239.943 sx>real 09 42 | 21 13 00 03 00 64 00 c8 00 10 00 01 dd ac   fcs abd4
240.044 real>sx 09 41 00 64   fcs 357c
```

### Direction 2 (CONNECT-TO on sintranx into the real SINTRAN)

```
275.634 sx>real 89 44 | 21 13 00 0e 00 64 00 c8 00 10 04 00 d9 a2 | 21 00 86 e4 00 64 00 00 00 c8 01 0b 04 00 | 00 41 00 11 ff 07 2a 54 41 44 41 44 4d 00 fe 05 4c 41 4e 45 41   fcs 1b10
275.734 real>sx 09 64 | 21 13 00 03 00 c8 00 64 00 10 00 01 dd ac   fcs 5a06
275.734 real>sx 09 66 | 21 13 00 0e 00 c8 00 64 00 11 04 00 d9 a1 | 21 00 86 40 00 c8 01 0b 00 64 04 b9 04 00 | 00 41 00 08 01 02 00 00 02 02 00 0a   fcs eddc
275.752 sx>real 09 61 00 c8   fcs 6810
275.752 sx>real 09 81 00 c8   fcs c919
275.752 sx>real 09 86 | 21 13 00 03 00 64 00 c8 00 11 00 01 dd ab   fcs 2e27
275.853 real>sx 09 81 00 64   fcs af76
276.634 sx>real 89 88 | 21 13 00 0e 00 64 00 c8 00 11 04 00 d9 a1 | 21 00 82 84 00 64 04 b9 00 c8 01 0b 04 00 | 00 00 00 09 06 00 1b 00 1c 01 00 ff 00   fcs 9c91
276.734 real>sx 09 a8 | 21 13 00 03 00 c8 00 64 00 11 00 01 dd ab   fcs ada4
276.734 real>sx 09 aa | 21 13 00 0e 00 c8 00 64 00 12 04 00 d9 a0 | 21 00 86 40 00 c8 01 0b 00 64 04 b9 04 00 | 00 00 00 18 00 07 05 00 00 64 05 37 1f 03 4c 00 00 00 0b 02 03 00 15 02 01 08 ff 00   fcs df67
276.734 real>sx 09 ac | 21 13 00 0e 00 c8 00 64 00 13 01 08 dc 97 | 21 00 92 00 00 c8 01 0b 00 64 05 37 01 08 | 00 00 00 02 18 00   fcs ee6f
276.742 sx>real 09 a1 00 c8   fcs f21a
276.742 sx>real 09 c1 00 c8   fcs bf1f
276.742 sx>real 09 ca | 21 13 00 03 00 64 00 c8 00 12 00 01 dd aa   fcs 12c9
276.742 sx>real 09 e1 00 c8   fcs 841c
276.742 sx>real 09 ec | 21 13 00 03 00 64 00 c8 00 13 00 01 dd a9   fcs f905
276.842 real>sx 09 e1 00 64   fcs e273
277.635 sx>real 89 ee | 21 13 00 0e 00 64 00 c8 00 12 01 08 dc 98 | 21 00 82 84 00 64 05 37 00 c8 01 0b 01 08 | 00 00 00 0f 0c 01 00 0d 02 00 67 0f 01 1b 1f 03 4c 01 04   fcs a75c
277.735 real>sx 09 0e | 21 13 00 03 00 c8 00 64 00 12 00 01 dd aa   fcs a962
277.752 sx>real 09 01 00 c8   fcs 2515
289.642 sx>real 09 00 | 21 13 00 0e 00 64 00 c8 00 13 00 08 dd 97 | 21 00 82 94 00 64 05 37 00 c8 01 0b 00 08 | 00 00 00 02 08 00   fcs e361
289.742 real>sx 09 20 | 21 13 00 03 00 c8 00 64 00 13 00 01 dd a9   fcs 30ff
289.742 real>sx 09 22 | 21 13 00 0e 00 c8 00 64 00 14 00 08 dd 96 | 21 00 86 00 00 c8 01 0b 00 64 05 37 00 08 | 00 00 00 02 20 00   fcs bfa8
289.742 real>sx 09 24 | 21 13 00 0e 00 c8 00 64 00 15 01 08 dc 95 | 21 00 96 00 00 c8 01 0b 00 64 05 37 01 08 | 00 00 00 02 16 00   fcs bdbc
289.745 sx>real 09 21 00 c8   fcs 1e16
289.745 sx>real 09 41 00 c8   fcs 5313
289.745 sx>real 09 42 | 21 13 00 03 00 64 00 c8 00 14 00 01 dd a8   fcs 9fbf
289.745 sx>real 09 61 00 c8   fcs 6810
289.745 sx>real 09 64 | 21 13 00 03 00 64 00 c8 00 15 00 01 dd a7   fcs 18b9
289.846 real>sx 09 61 00 64   fcs 0e7f
295.643 sx>real 09 66 | 21 13 00 0e 00 64 00 c8 00 14 01 08 dc 96 | 21 00 82 94 00 64 05 37 00 c8 01 0b 01 08 | 00 00 00 02 17 00   fcs c5f9
295.743 real>sx 09 86 | 21 13 00 03 00 c8 00 64 00 14 00 01 dd a8   fcs 2414
295.761 sx>real 09 81 00 c8   fcs c919
295.861 real>sx 09 88 | 21 13 00 0e 00 c8 00 64 00 16 01 08 dc 94 | 21 00 92 00 00 c8 01 0b 00 64 05 37 01 08 | 00 00 00 02 16 00   fcs 0822
295.862 sx>real 09 a1 00 c8   fcs f21a
295.862 sx>real 09 a8 | 21 13 00 03 00 64 00 c8 00 16 00 01 dd a6   fcs 5168
295.962 real>sx 09 a1 00 64   fcs 9475
301.644 sx>real 09 aa | 21 13 00 0e 00 64 00 c8 00 15 01 08 dc 95 | 21 00 82 94 00 64 05 37 00 c8 01 0b 01 08 | 00 00 00 02 17 00   fcs b303
301.744 real>sx 09 ca | 21 13 00 03 00 c8 00 64 00 15 00 01 dd a7   fcs ee05
301.744 real>sx 09 cc | 21 13 00 0e 00 c8 00 64 00 17 01 08 dc 93 | 21 00 96 00 00 c8 01 0b 00 64 05 37 01 08 | 00 00 00 78 00 04 03 01 00 00 00 03 01 01 01 5c 0d 0a 20 30 39 2e 33 38 2e 35 33 20 20 20 20 20 31 36 20 44 45 43 45 4d 42 45 52 20 20 20 31 39 38 38 0d 0a 20 53 49 4e 54 52 41 4e 20 49 49 49 20 2d 20 56 53 58 2f 35 30 30 20 4c 0d 0a 2d 2d 2d 20 52 45 54 52 4f 43 4f 52 45 20 45 4d 55 4c 41 54 45 44 20 4c 20 2d 2d 2d 0d 0a 13 02 00 02 01 08 0d 0a 45 4e 54 45 52 20 02 00   fcs 0e71
301.757 sx>real 09 c1 00 c8   fcs bf1f
301.757 sx>real 09 e1 00 c8   fcs 841c
301.757 sx>real 09 ec | 21 13 00 03 00 64 00 c8 00 17 00 01 dd a5   fcs 85e2
301.857 real>sx 09 e1 00 64   fcs e273
306.665 real>sx 09 ee | 21 13 00 0e 00 c8 00 64 00 18 00 06 dd 94 | 21 00 82 54 00 c8 01 0b 00 64 04 b9 00 06 | 00 00 00 02 fd 00   fcs d2db
306.666 sx>real 09 01 00 c8   fcs 2515
306.666 sx>real 09 0e | 21 13 00 03 00 64 00 c8 00 18 00 01 dd a4   fcs bae0
306.766 real>sx 09 01 00 64   fcs 437a
336.771 sx>real 09 11 00 c8   fcs b090
363.717 real>sx 09 00 | 21 13 00 0e 00 c8 00 64 00 19 00 06 dd 93 | 21 00 82 54 00 c8 01 0b 00 64 04 b9 00 06 | 00 00 00 02 fd 00   fcs 5749
363.732 sx>real 09 21 00 c8   fcs 1e16
363.732 sx>real 09 20 | 21 13 00 03 00 64 00 c8 00 19 00 01 dd a3   fcs 073b
363.833 real>sx 09 21 00 64   fcs 7879
```

After the last frame the relay saw the sintranx side close (376.7 s).
