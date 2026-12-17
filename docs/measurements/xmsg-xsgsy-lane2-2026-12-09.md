# XSGSY, "get routing info for system N", on lane 2 (2026-12-09)

Why: the owner's order of 2026-12-09 for a window that lists the XMSG systems and routes
(sintranx `XMSG-SYSTEMS:SNX`). A program has to read the routes from the local XROUT the way a real
program does. XROUT service 75 (113B), `XSGSY` in `XMSG-PL-VALUES-L.INCL`, "Get routing info for
system N", is the question; its answer for another system than the asker's own was not measured
(ndmonlib `serve_remote_gsy` stopped on it by name).

What was run, by an AI session for the owner; no real ND hardware: SINTRAN III VSX/500 L on nd100x
(lane 2), a private copy of the base pack `ND5000.IMG` (only read), user SYSTEM.

- **Run A**: `tools/image/lane2-nd100.sh` with the probe `tools/image/nd100-probes/MONZK.MAC`,
  assembled by the pack's FMAC-1408D (0 diagnostics), linked by BRF-LINKER-C01, run with no XMSG set-up.
- **Run B**: `tools/image/lane2-commands.sh` with `tools/image/lane2-commands/XSGY1.cmds`, the
  PMONZK:PROG of run A put on the pack as SYSTEM: `SET-AVAILABLE`, the pack's XMSG-COMMAND (210373M of
  88.08.18), `DEFINE-LOCAL-SYSTEM 100` (`Ok`), `DEFINE-REMOTE-NAME,,LANEB,200`, `,,SINTRANX,900`,
  `,,RETROIO,901` (each `Ok`), `DEFINE-SYSTEM-ROUTE,,LANEB,SINTRANX` (`Ok`), `EXIT`, then `PMONZK`.
  No link was started.

## The probe

MONZK: XFOPN, XFGET 2000B, then for N = 0, 100, 150, 200, 201, 900, 901, 902 one exchange each:
XFWRI the letter `00 4B 00 04 01 02 HH LL` (serial 0, service 113B, length 4, parameter 1 = N; the
form a D102 sent D100 in RetroIO's captured `ListRoutingTests`), XFSND 023014B A 0 to XROUT, XFRCV
040015B, XFREA 40B bytes; the 16 words of the buffer printed. Every call gave P+1. XFRCV gave X 24B
(20 bytes) every time.

## Answers

Words are octal; bytes after them in hexadecimal. Every answer: serial 00, status 00, length 0010h,
then four parameters of 2 bytes: 1 the system, 2 the connection type, 3 extra information, 4 hops.

| N | Run A (no set-up) | Run B |
|---|---|---|
| 0 | `000000 000020 000402 000144 001002 000004 001402 000144 002002 000000`: 100, type 4, 100, 0 | the same |
| 100 | the same | the same |
| 150 | `... 000402 000000 001002 000000 001402 000000 002002 000000`: all 0 | `... 000402 000310 001002 000002 001402 001604 002002 000000`: 200, type 2, 900, 0 |
| 200 | all 0 | 200, type 2, 900, 0 |
| 201 | all 0 | all 0 |
| 900 | all 0 | all 0 |
| 901 | all 0 | all 0 |
| 902 | all 0 | all 0 |

So:

- The answer is the first system **at or above N** that XROUT has routing for: a walk asks N, then
  the answer's system + 1, until all four parameters are 0.
- The local system: type 4, extra information = its own number (run A: 100 with no
  DEFINE-LOCAL-SYSTEM, the pack's own number).
- A route defined with DEFINE-SYSTEM-ROUTE: type 2, extra information = the system it goes through
  (SINTRANX, 900), hops 0, also with no link to either.
- A system that has only a name (900, 901 in run B) has **no** row.

The connection types are those of the COSMOS Programmer Guide (ndmonlib `serve_remote_gsy`): 0
unavailable, 1 neighbour, 2 via a relay, 3 via a network server, 4 local. Only 2 and 4 were seen here.

## Not measured

A neighbour (a system a link reaches, type 1), a network server (type 3), hops other than 0, a second
route, a letter of another form. ndmonlib stops on a named system a link reaches by name.

## Built

ndmonlib ad23321: `serve_gsy` answers XSGSY from a program on this system from the local system and the
route table; test `test_xmsg` `test_xrout_xsgsy` (24 checks failed before: "XROUT: service 113B is not
built"). sintranx's `XMSG-SYSTEMS:SNX` reads the routes with this walk.
