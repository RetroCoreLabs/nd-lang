# CONNECT-TO between a lane-2 SINTRAN and sintranx, second run: both directions pass (2026-12-08)

Follows `connect-to-sintranx-lane2-2026-12-08.md` (called "the first run" below), with ndmonlib a97113e
(MON 14B ClearOutBuffer for an ND-100 caller with T 1, ndmonlib BUGS M88). Measured by Claude for the owner;
no real ND hardware.

## Setup

As the first run, with these differences:

- sintranx 8c7bbc7 with its ndmonlib pin moved to a97113e, built into a private build folder; a fresh root
  with the same `XMSG.json` (system 200, LANEB, link mode listen, logical unit 752, remote 100 LANEA).
- Real side: nd100x 0e4ab46 (`~/repos/nd100x/build/bin/nd100x`, built 2026-12-06), a private copy of
  `ND5000.IMG` (md5 `7fa5fbba...`) with `COS-CONN-TO-E02:PROG` (md5 `e97354d9...`) put on with `ndtool --put`,
  `[controller.hdlc.1]` mode client to a logging relay, guest MON trace on. The same XMSG-COMMAND set-up.
- Two runs: run A did CONNECT-TO from sintranx into the real side (the real pack copy had no CONNECT-TO,
  which that direction does not need); run B did the real CONNECT-TO into sintranx. Both boots fresh.

## 1. sintranx CONNECT-TO into the real SINTRAN: PASSED

Console of sintranx (run A):

```
    TAD LOGICAL UNIT NO: 768
    LOCAL CHARACTER IS : 0 (ascii value)
    (Allowed idle time: 1 minute)

 09.34.43     16 DECEMBER   1988
 SINTRAN III - VSX/500 L
--- RETROCORE EMULATED L ---

ENTER SYSTEM
PASSWORD:
OK
(Allowed idle time: 30 minutes)
R@WHO-IS-ON

          1  SYSTEM
===>    768  SYSTEM
        670  SYSTEM
R@LOGOUT
 09.35.22     16 DECEMBER   1988
--EXIT--
(Allowed idle time: 1 minute)

-- DISCONNECTED FROM: LANEA --
Returning to: LANEB , as user: SYSTEM
@
```

(`670 SYSTEM` is a line of the real side's WHO-IS-ON; what terminal 670 is there was not looked at.)

The real TADADM sent `FD 00` (82/54, XMCSM 0006, from its port 0487h) at 82.516 s, after the log-in. sintranx's
CONNECT-TO handled it with no MON 14B: XFRCV (function 40016B) gave T 3 with 6 bytes (call #804), XFRCV 15B
(#806), XFREA of 6 bytes (#807), 200B T 3 (#808), then the next poll. In the first run the FD came at the
ENTER prompt and CONNECT-TO called MON 14B with T 1 after it; that path was not reached here, so 14B on
sintranx is tested by the ndmonlib unit test only.

## 2. The real CONNECT-TO into sintranx: PASSED

As in the first run: log-in, WHO-IS-ON, LOGOUT, `-- CONNECTION TIMEOUT --` after its own idle minute,
`-- DISCONNECTED FROM: LANEB --`, `Returning to: LANEA , as user: SYSTEM`, `@`.

## 3. The 1-6 s reply delay of CONNECT-TO on sintranx: its 6-second TimeOut is not ended by a message

Every message sintranx's CONNECT-TO sent in run A that was not caused by a key falls on a 6.00 s tick:
32.341, 38.349, 44.351, 50.352; after the key at 57.877: 63.879; after 71.400: 77.403, 83.405, 89.412, 95.415,
101.416, 107.418, 113.419. sintranx's MON log of CONNECT-TO shows its wait loop: 200B XFRCV no-wait (function
40016B, T 0: nothing), 313B, then **MON 267B TimeOut with the list (454B, 1)**: 300 basic time units of 20 ms,
6.0 s (calls #797/#798 and every other pass), then the next XFRCV finds the message.

On lane 2 the real CONNECT-TO makes the same call from the same place (`[GMON 267B] P=130677 A=004144`), and
for it **no `[GRET 267B]` line follows**: the next traced call of CONNECT-TO is its next 200B. Its replies on the
wire come within 0.1 s of the message they answer (first run, direction 1). So on SINTRAN III the TimeOut
of a program ends early when a message comes to its XMSG port. By what (a restart of the program by the
XMSG kernel or something else), and with which registers it goes on: NOT MEASURED. ndmonlib's 267B waits
the whole time; that is the delay. Written to ndmonlib BUGS M89.

## 4. The two differing bytes of CONNECT-TO's first TAD message: two MON answers about the terminal

`0C 01 08 0D 02 00 00 ...` (real) against `0C 01 00 0D 02 00 67 ...` (sintranx): 7TMOD and 7TTYP
(`tad-driver-wire-2026-12-07.md` section 1). The two CONNECT-TOs call the same MON calls at the same
addresses, with these answers different:

| Call | Lane 2 (run B guest trace) | sintranx (run A MON log) | Element |
|---|---|---|---|
| 16B GetTerminalType, P=135075B, A 4, T 0 | skip, **A 0** | skip, **A 147B** (103 = 67h) | 7TTYP |
| 306B GetTerminalMode, P=131174B, T 1 | skip, **A 10B** | skip, **A 0** | 7TMOD |

So the bytes follow the terminal each CONNECT-TO runs on: lane 2's console has terminal type 0 and the mode
10B (bit 3, as probe GTMOA measured, `get-terminal-mode-2026-12-07.md`); sintranx's console is set to type
147B and its mode is 0. Neither call is answered wrongly for its terminal. Which mode a terminal has after
log-in on SINTRAN III (10B on lane 2: from the pack's set-up or SINTRAN's default) was not measured. The
real SINTRAN accepted 00 / 0067h (section 1).

## 5. Why sintranx sends no `FD 00`

ndmonlib's TADADM sends FCh/FDh from `to_partner` (`src/tadadm/mon_tadadm_service.c`), which returns without
sending when the partner is on another system: that was built from `tad-driver-wire-2026-12-07.md` sections
1-5 (no FC or FD at the places measured there; 7POLL, FDh, seen at other times, "when is not measured").
The FDs to a partner on another system seen since then:

| Capture | TAD open (TADADM's 28-byte answer) | FD | FD | Between |
|---|---|---|---|---|
| `connect-to-remote-lane2-2026-12-08.md` | 854.456 | 866.379 | 923.571 | 57.19 s |
| first run, direction 2 | 276.734 | 306.665 | 363.717 | 57.05 s |
| this run A | 31.440 | 82.516 | none: CONNECT-TO sent 7DCON at 113.419; no FD up to the link's end at 274 s | |

So while a TAD stays connected FD comes about every 57 s, at a time not tied to the session (11.9 s, 29.9 s
and 51.1 s after the TAD opened); after 7DCON none came in 160 s. What timer sends it, and on what period exactly: NOT MEASURED; left unbuilt (ndmonlib BUGS M79). In
run B and the first run, the real CONNECT-TO got no FD from sintranx and still logged in, logged out and came
back to `@`; on lane 2 it printed `-- CONNECTION TIMEOUT --` after its idle minute whether FD came or not.

## 6. TADADM's FD buffer (ndmonlib BUGS M79/M80)

The question: lane 2 sends FD with XMCSM 0006h (a 6-byte buffer), but with a 6-byte buffer the real
CONNECT-TO's next XFWRI failed with -21 (sintranx connect_to_app). Seen here and on lane 2: after FD,
CONNECT-TO only reads it (run A #804-#808: XFRCV T 3, XFREA 6 bytes, 200B T 3; lane 2's A in
`connect-to-remote-lane2-2026-12-08.md` frame 47: XFRCV T 3, X 6, read the 6 bytes). No XFWRI into an FD
message was seen. The message CONNECT-TO writes into is FCh, which it answers with its 67-byte 28h record
(`tad-login-lane2-2026-12-07.md`, table of message types). So the -21 fits FC, not FD: 6 bytes for FD and
6 bytes for FC are two different questions, and only FD's XMCSM is measured (FC was never sent to another
system). Not changed in code: the FD to a local partner is the only one ndmonlib sends, and its buffer
shows nowhere since CONNECT-TO only reads it.

## 7. Link start

Run A: the real side sent SABM `01 3F 00 64`, sintranx answered UA `01 73 00 C8` and RR, the real side sent
UA `01 73 00 64` and RR, as in the first run. sintranx sent no SABM of its own (libxmsg's; reported, not
changed). Run A's subtype exchange before the letter went the other way to the first run: sintranx sent
subtype 19h (`21 13 00 19 00 64 00 C8 FF FF 00 01`) and the real side answered 13h.
