# XSGNI with no parameter on a system whose number is above a remote name's (lane 2, 2026-12-12)

For sintranx BUGS S82 (CONNECT-TO from one sintranx to another printed `(REMOTE AND LOCAL SYSTEMS ARE THE
SAME)` and `Returning to:` the other system's name). Measured by Claude for the owner on lane 2; no real ND
hardware.

## Setup

- Two lane-2 machines as in `connect-to-remote-lane2-2026-12-08.md`: SINTRAN III VSX/500 L on nd100x (binary
  built 2026-12-11), each on its own copy of `ND5000.IMG` with `(SYSTEM)COS-CONN-TO-E02:PROG` put on (md5
  `e97354d9...`). **A = system 100 (LANEA)**, **B = system 200 (LANEB)**, DEFINE-REMOTE-NAME of both names on
  both, DEFINE-FRIEND-SYSTEM, START-LINK, START-TADADM on both. Guest MON trace on B.
- Script: `tools/image/lane2-two-tadadm.sh WORKDIR PROG 30` with `FROM=B`: this time **B** runs
  `COS-CONN-TO-E02` and `CONNECT-TO LANEA`, so the program runs on the system whose own number (200) is
  ABOVE the other name's (100). Every earlier CONNECT-TO measurement ran on the system with the lowest number,
  where "the local row" and "the lowest system-name row" are the same row.

## What B's XROUT answered (B's MON trace)

| Line | What |
|---|---|
| 12109 | CONNECT-TO: XFWRI of 4 bytes `00 45 00 00` - XSGNI with no parameter |
| 12114 | XROUT: XFREA of the letter |
| 12116 | XROUT: XFWRI of the answer, 18 bytes: `00 00 00 0E 01 04 00 C8 00 01 FE 05 4C 41 4E 45 42 00` |

The answer is magic number 200/1 and the name `LANEB`: **the local system row**, although `LANEA` 100/1 is
in the table and has the lower number.

## Console of B

```
C-T: CONNECT-TO LANEA
=== CONNECTION ESTABLISHED ===
...
R@LOGOUT
--EXIT--
-- DISCONNECTED FROM: LANEA --
Returning to: LANEB , as user: SYSTEM
```

No `(REMOTE AND LOCAL SYSTEMS ARE THE SAME)` line.

## What this says

XSGNI with no parameter answers the local system row when the local system has a name, whatever the numbers
of the other names. (With no local name it answered the first system-name row: `xmsg-command-lane2-2026-12-09.md`
section 5.) ndmonlib took the lowest system-name row in both cases, which gave the other system's name on a
system with the higher number: that was S82.
