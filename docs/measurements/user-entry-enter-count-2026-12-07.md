# The user entry from 44B GetUserEntry, and its enter count (2026-12-07)

Who and where: the nd-lang session. Lane 2 = SINTRAN III VSX/500 L on nd100x (ca834cd) with the
`lane2-nd100.sh` machine, on a private copy of the nd100x repository's `ND5000.IMG`; no real ND hardware.
Probe `tools/image/nd100-probes/MONUS.MAC` (assembled with the real FMAC-1408D, linked with BRF-LINKER-C01 by
`tools/image/lane2-nd100.sh`). User LANE2 added with `ndtool --useradd LANE2 6000` before the boot.
Console = terminal 1. MONUS key `1` asks 44B for SYSTEM, `0` for LANE2; it prints S (skip return), A, and
the 32 words of the buffer. Each case once.

For ndmonlib M55/M81 and sintranx Phase 1 (COS-CONN-TO-E02 calls 44B for the user logged in, before any XMSG call).

## 1. What 44B gave (octal)

| Case | Logged in on the console | Entry | Answer |
|---|---|---|---|
| A | SYSTEM | SYSTEM | `S 000372 100402 051531 051524 042515 023400 000000 000000 000000 000000 000000 140714 151105 115440 114215 000000 060256 000000 041315 000000 000000 002367 000000 000000 000000 107405 000000 000000 000000 000000 000000 000000 000000` |
| A | SYSTEM | LANE2 | `S 000372 100400 046101 047105 031047 000000 000000 000000 000000 000000 000000 000000 000000 115440 114233 000000 013560 000000 000000 000011 000000 002377 000011 000011 000000 000000 000000 000000 000000 000000 000000 000000 000000` |
| B | LANE2 | LANE2 | `S 000372 100401 046101 047105 031047 ...` the rest as case A, but words 12-13 `115440 114227` |
| E | SYSTEM again | SYSTEM | as case A, but byte 1 `100402` and words 12-13 `115440 114241` |
| E | SYSTEM again | LANE2 | as case B, but `100400` |

The order of the cases: A, LOGOUT, B (LANE2 logs in), LOGOUT, E (SYSTEM logs in).

## 2. The user file on the pack (ndtool, read after the emulator stopped)

Byte 1 of each entry, read from the pack's user data page:

| When | SYSTEM | RT | LANE2 | the other seven |
|---|---|---|---|---|
| the base pack `ND5000.IMG`, untouched | 1 | 1 | (no LANE2) | 0 |
| after a run with three LANE2 log-ins and log-outs one after the other, and SYSTEM logged out | 1 | 1 | 0 | 0 |

## 3. What it means

- Byte 1 is the number of log-ins of the user that have not logged out: LANE2 0, 1 while logged in, 0 after
  LOGOUT; three log-ins one after the other leave 0. SYSTEM is 2 while on the console and 1 on the pack with
  nobody logged in as SYSTEM: the pack carries a 1 for SYSTEM and RT from before (which log-in left it is not
  known). It is kept in the entry on the pack, not counted from the sessions.
- The log-in writes the time into bytes 24-27 (last entered): LANE2's word 13 was `114227` (09.34.23) in case B,
  the time of that log-in; the LOGOUT came at 09.34.28. Packed ND date word, seconds in bits 0-5, minutes in 6-11.
- Bytes 42-45: `000011` twice for LANE2 after it had logged in once; `ndtool --useradd` had left 0 there.
  The other entries SINTRAN made hold their user index there.
- Bytes 38-39 and 46-47: 0 in all ten entries.
- Words 24 on: the friends. SYSTEM's `107405`: in use, R W A C, user 5 (RT).
- The manual calls the per-terminal limit SET-MAX-ENTER-COUNT (ND-60.128.5) an "enter count" too: that one counts
  wrong log-in attempts on a terminal and is not this byte.

NOT MEASURED: two terminals logged in as the same user at once (the count is then 2 by the rule above,
not seen); 241B NewUser; a count at 255; a log-out at 0; a terminal that is switched off while logged in.
