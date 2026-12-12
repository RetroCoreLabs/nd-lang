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

## Not yet explained

nd-lang probes GTPA and GTPB (ndmonlib `mon_17B_SetTerminalType.c`): 17B by SYSTEM of a terminal nobody used,
then a user who logged in there got 0 from 16B of his own terminal. That case set the type while no session was on
the terminal; this run set it with a session on it. What makes the difference is not measured.
