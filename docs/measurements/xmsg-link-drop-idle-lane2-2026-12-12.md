# XMSG HDLC link: the TCP line cut and given back while the link is idle (lane 2, 2026-12-12)

For sintranx PLAN G2 (what SINTRAN does when its line drops). Measured by Claude for the owner on lane 2; no
real ND hardware.

## Setup

- Two lane-2 machines, as `connect-to-remote-lane2-2026-12-08.md`: SINTRAN III VSX/500 L on nd100x (binary
  built 2026-12-11), each on its own copy of `ND5000.IMG`. **A = system 100** (HDLC client), **B = system 200**
  (`ndtool --set-cpu 200`, HDLC server). Between them a TCP relay that logged every read with the host time.
  Script: `tools/image/lane2-drop.sh` (run: `lane2-drop.sh WORKDIR 180 180`).
- Both: SET-AVAILABLE, XMSG-COMMAND, DEFINE-LOCAL-SYSTEM, DEFINE-REMOTE-NAME (own and other), START-LINK,1360,,,-1,,.
  Both consoles printed `** XROUT: Link started, LUN 1360B **`.
- **How the cut looks to SINTRAN.** nd100x's HDLC modem (`src/devices/hdlc/modem.c`, read 2026-12-12) changes
  no modem signal when its TCP connection ends: the server listens again, the client connects again after 1 s.
  So SINTRAN sees only that no more bytes arrive, and later that bytes arrive again. A lost carrier on a
  real line is NOT what this measures.
- Script fault: each `LIST-SYSTEMS` asked `XROUT system?` and got the script's `EXIT` as its answer
  (`** System name EXIT is not known **`), so the consoles stayed at `X-C:` the whole run. A message that
  SINTRAN prints by itself still shows there (the `Link started` line did).

## What crossed the line (relay log, host seconds from the first frame)

| Time | Direction | Frame (address, control) | What it is |
|---|---|---|---|
| 0.0, 1.0, 2.0, 3.0 | B>A | `01 3F` | B's SABM, once a second |
| 3.0 | A>B | `01 3F` | A's SABM |
| 3.1 | A>B, B>A | `01 73` | UA, both ways |
| 3.2 | B>A, A>B | `09 01` | not decoded here (address 09) |
| 3.2 to 141.0 | - | none | the link was idle: **no frame in 138 s** |
| 141.0 | - | - | the relay closed both TCP sockets; A's reconnects refused every second (257 refusals) |
| 399.5 | - | - | A connected again, the relay connected to B |
| 399.5 to 657.0 | - | none | **no frame in 257 s** after the line came back; the run ended |

## Console

No line printed by SINTRAN itself on either machine during the 258-second cut or the 257 seconds after it
(the transcripts were read every 30 s).

## What this says, and what it does not

- Measured: an idle XMSG HDLC link on lane 2 sends nothing (no poll, no RR) for at least 138 s, so a cut of an
  idle line is not noticed by SINTRAN at all, and a line that comes back gets no new SABM from either side.
- NOT measured: a message sent while the line is cut (whether XMSG then retries, prints, or marks the
  system unreachable), and a message after the line came back (whether the old link state still works).
  That is the next run for G2.
