# The terminal type over a log-out and a new log-in (2026-12-12)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), a private copy of the lane-2 pack, user SYSTEM on
the telnet terminal 39 (`lane2-commands.sh`, `LANE2_TELNET_PORT=auto`, `tools/image/lane2-commands/TTL.cmds`).

Why: ndmonlib PLAN C9 (one datafield record per logical device, the terminal type CTTYP in it). It has to be known
whether a log-in sets the type, or whether the type stays with the terminal.

## Result (terminal 39, after the boot)

```
@GET-TERMINAL-TYPE 39
TERMINAL TYPE:       0
@SET-TERMINAL-TYPE,,93
@GET-TERMINAL-TYPE 39
TERMINAL TYPE:      93
@LOGOUT
...
ENTER SYSTEM
PASSWORD:
OK
@GET-TERMINAL-TYPE 39
TERMINAL TYPE:      93
```

- After the boot and the first log-in the type of terminal 39 is 0 on this pack.
- A type set while logged in stays over LOGOUT and a new log-in: the log-in does not set it.
- `GET-TERMINAL-TYPE` with no number asks `TERMINAL NUMBER:`.

## A type set while nobody is on the terminal (TTF1, TTF2)

Commands files `tools/image/lane2-commands/TTF1.cmds` and `TTF2.cmds`, same setup; probe `PGTPD`
(`tools/image/nd100-probes/GTPD.MAC`, built by a `lane2-nd100.sh` run and put on SYSTEM with `LANE2_FILES`): MON 16B
from an ND-100 program for T = 1 and 47B, printing T, N or S, A and T after the call, in octal.

SYSTEM on terminal 1 typed `SET-TERMINAL-TYPE 39,93` while terminal 39 had no telnet connection and nobody on it.
Then, on terminal 39:

| Step | CTTYP of 47B in memory (CHANGE-DATAFIELD) | `GET-TERMINAL-TYPE 39` | PGTPD on 39 |
|---|---|---|---|
| right after the SET | 135 | 93 | |
| telnet connected | 135 | 93 | |
| ESCAPE, `ENTER` shown | 135 | 93 | |
| SYSTEM logged in on 39 | 135 | 93 (on 1 and on 39) | `000001 S 000135 000001`, `000047 S 000135 000047` |
| logged out, SET again, the new user QTT1 logged in on 39 | | 93 (on 1 and on 39) | the same two lines |

- A type set by SYSTEM on a terminal nobody is on **stays** over the connect, ESCAPE and the log-in, for SYSTEM and
  for an ordinary user, read by the command and by 16B from an ND-100 program (of 1 and of 47B).
- SET-TERMINAL-TYPE writes CTTYP of the terminal's input datafield in memory only (image and save-area stay 0);
  see `change-datafield-terminal-lane2-2026-12-12.md`.

## Not yet explained

nd-lang probes GTPA and GTPB (`terminal-numbers-2026-12-02.md` section 11): 17B by SYSTEM of terminal 48 (60B)
nobody used, then LANE2 logged in at 48 got 0 from 16B of 1. TTF2 does not show that. What that run had and TTF2
did not: the call made from an ND-500 PLANC program (MONITOR_CALL through MON-CALL-LIB) rather than ND-100 MON 16,
the 17B call rather than the SET-TERMINAL-TYPE command, terminal 48 rather than 39, and the user LANE2. Which of these
gives the 0 is not measured.
