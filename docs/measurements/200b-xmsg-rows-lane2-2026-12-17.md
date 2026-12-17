# 200B XMSG: the three rows of functions 2014B, 3014B and 40017B on lane 2 (MON lane 2, 2026-12-17)

Measured only; nothing built (no XMSG development until the owner says so). Run with
`tools/image/lane2-commands.sh` as SYSTEM, the program files from round 16's root on a private copy of the pack,
each typed at @, waited for @ up to 60 s, then ESCAPE. Lane 2's pack was not set up with any server these
programs talk to; whether XMSG was started on that boot was not checked.

| Row | Lane 2 | Round 16 (sintranx) |
|---|---|---|
| VISI-SERVER-A05 (2014B, XSCRS *VISSERVER) | nothing printed in 60 s; ESCAPE gave `USER BREAK AT   75276B` | `[STOP] 200B XMSGFunction: XROUT: XSCRS *VISSERVER without parameter 2 and parameter 3 = 1: not measured` |
| IDB-XREF (3014B, XROUT letter of 30 bytes) | its banner, `Connecting to SCOPS database management system`, `Error when connecting to DBSERV input port`, `" A-DBSERV-IN ", status is  2`, `--- PROGRAM TERMINATES ----`, @ | the banner, then `[STOP] 200B XMSGFunction: XROUT: a letter of 30 bytes whose length field ...` |
| SSY-SERVER-A05 (40017B, XFGST) | `SPRINT server FATAL error. Can not open backup file`, `No such user name in main directory(s)`, `SPRINT server has STOPPED`, @ | `SPRINT server error:  70  (octal)`, then `[STOP] 200B XMSGFunction: XFGST (T 040017, A 000001) gave 0 ...` |

## Reading

- VISI-SERVER-A05: on lane 2 the server starts and waits (a server is expected to). Where it waits is not
  known (75276B is in the program; which call it is at was not traced). NOT VALIDATED.
- IDB-XREF: on lane 2 the connect to the name `A-DBSERV-IN` fails with status 2 and the program ends by itself.
  Status 2 is what the program prints; which XMSG error it got (and from which function) was not traced.
- SSY-SERVER-A05: the two runs part BEFORE 200B. Lane 2 stops on opening its backup file ("No such user name in
  main directory(s)" - the pack has no user the program wants); ours printed `SPRINT server error: 70 (octal)`
  first and went on to XFGST. 70B is a different answer from an earlier call (a file or user call), so the
  first difference is not in 200B. NOT VALIDATED which call; the root has users the lane-2 pack does not.

To build any of these, lane 2 needs a trace of the ND-100 monitor calls of the run (which the lane-2 runner does
not log for ND-100 programs) or probes of the exact calls (`XSCRS` with parameter 3 = 1 and no parameter 2;
an XROUT letter of 30 bytes; XFGST 040017B with nothing waiting).
