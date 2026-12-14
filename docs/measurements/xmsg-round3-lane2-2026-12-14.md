# XMSG round 3: the test system's 12 XMSG rows of round 13 on lane 2 (2026-12-14)

Round 13 of the test system (`test-system-layout-2026-12-13.md`, sintranx 520a0d7, ndmonlib 19a3bfb) left
12 XMSG rows: six that run on but were never run on lane 2, and six that stop by name. This page holds what
lane 2 (SINTRAN III VSX/500 L on nd100x with its emulated ND-5000) gave for them.

## 1. The six that run on

Run with `tools/image/lane2-commands.sh`, one run as SYSTEM (ECHOMA, ECHOPL, ECHOUD, FINGER, TCCOM, the
files of the test root's SYSTEM folder put on the pack copy) and one as TCP-IP (FTP-SERVER-C07 and the other
TCP-IP files of the TCP-M image copy). No TCP server ran on lane 2, as none runs on sintranx.

| Program (user) | Lane 2 | sintranx 520a0d7 (round 13) | Result |
|---|---|---|---|
| ECHOMA (SYSTEM) | `ECHOMA: STARTING`, `ECHOMA: ESINI (SLINIT) FAILED, -STATUS`, ` -20229`, @ | the same lines | same |
| ECHOPL (SYSTEM) | `ECHOPL: SLinit status 20229`, @ | the same | same |
| ECHOUD (SYSTEM) | `ECHOUD: SLinit status 20229`, @ | the same | same |
| FINGER (SYSTEM) | `no FINGER:CONF - listing every user, hiding nobody`, then `SLinit not ready, retrying in 10 s, status 20229` every 10 s; ESCAPE: USER BREAK AT 72607B | the same text; USER BREAK AT 72606B | same (the same wait loop) |
| FTP-SERVER-C07 (TCP-IP) | prints nothing, holds the terminal; ESCAPE: USER BREAK AT 100065B | the same; 100064B | same (the same wait loop) |
| TCCOM (SYSTEM) | `Lastseq / thisseq = 999 -1`, `Retransmit from sequence number 1000`, then without end `Reading from socket N` / `SLrecv data error = 47403[TCCOM]:` / `(tail) start is odd number` / `Duplicated message -1 -1`; ESCAPE: USER BREAK AT 115546B | prints nothing; ESCAPE: USER BREAK AT 112137B (round 13: 23264B) | **differs** |

**TCCOM, the first difference.** sintranx's monitor-call log of TCCOM (own root, sintranx 520a0d7 build
`build-20261214-p13x`, `--mon-log`): call 1 GetSystemInfo 262B, call 2 MON 200B, then without end the pair
CheckMonCall 312B (A 347B, answer A 047072B, skip) and NucleusFunction 347B (A 006240B D 5 T 1 X 7), answered
A 101025B (NNOTI, the NUCLEUS is not started; ndmonlib's 347B handler, measured on lane 2 where the call was
made with no NUCLEUS). On lane 2 the pack's start-up job starts the NUCLEUS server, so TCCOM gets past 347B
there. The difference is the NUCLEUS (MON 347B), not XMSG. Open as ndmonlib BUGS M148.

## 2. The stops by name: lane-2 probes

All three probes use the table interpreter of MONYB and run with `tools/image/lane2-nd100.sh` as SYSTEM.
Each line: case, N (normal return), A, D, T, X after the call.

### MXRA: XSCRS without parameter 2, or without parameter 3 (COS-XFTRA-E02, VISI-SERVER-A05)

`tools/image/nd100-probes/MXRA.MAC`. Three XSCRS letters (serial S, service 120B), each from its own port,
sent with XFSND 2014B and answered on that port (XFRCV 100015B, XFREA):

| Block | Letter | XFRCV | The answer read |
|---|---|---|---|
| A-G | -1 `*XFTA` only | T 2, X 4 | `051400 000000`: serial S, byte 1 = 0 (XRSOK), no parameters |
| H-N | -1 `*XFTB`, 3: 1 | T 2, X 4 | the same, XRSOK |
| O-U | -1 `*XFTC`, 2: 16 | T 2, X 4 | the same, XRSOK |

So XROUT takes XSCRS without parameter 2, and without parameter 3, and answers XRSOK. How many service
points a name made without parameter 2 has, and what a missing parameter 3 means, is not measured yet: the
next probe sends letters to such a name (as MONYC does) until one comes back XRBUS. Until then the sintranx
stop stays (ndmonlib BUGS M148).

### MXRB: XFGET with T 100002B (IDB-XREF), XFCLS of port 0

`tools/image/nd100-probes/MXRB.MAC`:

```
A N 000000 000000 177743 000000    XFCLS A 0, no port open
B N 000007 000000 000001 000000    XFOPN: port 7
C N 000000 000000 000001 000000    XFCLS A 0, port 7 open
D N 161610 006057 000001 100000    XFGET T 2 A 36B D 6057B X 100000B
E N 161613 006057 000001 100000    XFGET T 100002B, the same A D X (the call of IDB-XREF)
F N 161616 000000 000001 000000    XFGET T 100002B A 36B D 0 X 0
G N 000007 000000 177752 000000    XFCLS 7: XEIPN, case C had closed it
H N 000000 000000 177743 000000    XFCLS A 0, no port open
```

- **XFGET with bit 15 of T** (100002B) with message space free: as XFGET T 2, T 1, A the message, D and X
  as loaded. What bit 15 does when no space is left is not measured. Built in ndmonlib f30d920 (test
  test_calling test_200B_xfget_wtf, 2 checks failed before).
- **XFCLS of port 0** with no port open: T 177743B (-29), A D X as loaded, P+1. ndmonlib has no name for -29.

### MXRC: XFCLS of port 0 with two ports open

`tools/image/nd100-probes/MXRC.MAC`:

```
A N 000007 000000 000001 000000    XFOPN: port 7
B N 000010 000000 000001 000000    XFOPN: port 10B
C N 000000 000000 000001 000000    XFCLS A 0
D N 000007 000000 000001 000000    XFCLS 7: closed now
E N 000010 000000 177752 000000    XFCLS 10B: XEIPN, case C had closed it
F N 000000 000000 177743 000000    XFCLS A 0, none open
```

XFCLS of port 0 closed the port opened last (10B), not the first.

### MXRD: the port opened last, or the highest?

`tools/image/nd100-probes/MXRD.MAC`:

```
A N 000007 000000 000001 000000    XFOPN: port 7
B N 000010 000000 000001 000000    XFOPN: port 10B
C N 000007 000000 000001 000000    XFCLS 7
D N 000007 000000 000001 000000    XFOPN: port 7 again, now opened last
E N 000000 000000 000001 000000    XFCLS A 0
F N 000010 000000 000001 000000    XFCLS 10B: still open, T 1
G N 000007 000000 177752 000000    XFCLS 7: XEIPN, case E had closed it
H N 000000 000000 177743 000000    XFCLS A 0, none open
```

XFCLS of port 0 closes the port opened last (7 here, the lower number), not the highest.

### Not probed in this round

- ID-TSSERVER-B03 (NOTIS): XFGST not built.
- COS-COSP-VSX-E02 (UTILITY): XFPRV from a user other than SYSTEM.

Both stay open with their ndmonlib stops (BUGS M148).
