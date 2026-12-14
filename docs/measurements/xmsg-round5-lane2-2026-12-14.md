# XMSG round 5: XSCRS without parameter 2, XFGST, XFPRV as other users, START-SERVERS (lane 2, 2026-12-14)

Round 4 (`xmsg-round4-lane2-2026-12-14.md`) left these rows of ndmonlib BUGS M148 open. Lane 2 is SINTRAN III
VSX/500 L on nd100x with its emulated ND-5000. Each probe uses MONYB's table interpreter; each line: case, N
(normal return), then A, D, T, X after the call. Probes run with `tools/image/lane2-nd100.sh` (user SYSTEM);
for other users the same :PROG was put on the user with `tools/image/lane2-commands.sh` (`ND_WORK_USER`,
`LANE2_FILES`) and started there.

## 1. XSCRS with parameter 3 = 1 and no parameter 2: every letter comes back XRBUS

`tools/image/nd100-probes/MXRI.MAC`: MXRH (round 4) with the name `*XFTK`, and for each of nine letters an
XFRCV that waits (100015B) on the sender's port, then an XFREA of 16B bytes of what came back.

```
F N 000316 000004 000001 000000    XFREA of the XSCRS answer
 051400 000000 ...                 serial S, status 0 (XRSOK)
L N 000001 000000 000001 000010    XFSND 2014B (XFROU, not secure) X P2, first letter
M N 022074 161610 000002 000016    XFRCV 100015B P2: T 2 (XMROU), 16B = 14 bytes
N N 000316 000016 000001 000000    XFREA
 075436 000010 177405 025130 043124 045400 044111
```

The same three lines for all nine letters. The first word 075436B: byte 0 the serial `{`, byte 1 036B = 30,
XRBUS "service points busy" (`XMSG-PL-VALUES-L.INCL` line 276); the rest of the letter as sent. So a name made
by XSCRS **without parameter 2** takes **no letter**, with parameter 3 = 1 as without parameter 3 (MXRG `*XFTG`,
round 4): a connection port with no seat. Why MXRG's `*XFTH` row got nothing back at its
no-wait XFRCV is not measured; a read before XROUT had answered would explain it (not validated).

Built in ndmonlib ce785af (test test_xmsg test_xrout_xscrs: 80 checks failed before the change). Parameter 2
without parameter 3 (MXRG `*XFTI`: the letter came back with byte 1 as sent) is still open and stops by name.

## 2. XFGST (17B): which port has a message

Communication Guide ND-60.134.2 4.3.1.4: A the port to start after, A back the port with a message.

### MXRJ: three ports opened 7, 10B, 11B

`tools/image/nd100-probes/MXRJ.MAC`:

```
E N 000000 000000 000000 000000    XFGST A 0, none waiting: T 0
F N 000007 000000 000000 000000    XFGST A 7 (P1), none waiting
J N 000010 000001 000001 000001    one letter on 10B: XFGST A 0 -> 10B, D 1, T 1, X 1
K..M                               A 7, 10B, 11B -> 10B each
R N 000010 000001 000001 000001    letters on 10B and 11B: A 0 -> 10B
S N 000011 000001 000001 000001    A 7 -> 11B
T N 000011 000001 000001 000001    A 10B -> 11B
U N 000010 000001 000001 000001    A 11B -> 10B
X N 000011 000001 000001 000001    after 10B's letter was read: A 0 -> 11B
[ N 000000 000000 000000 000000    none left: T 0
```

S (A 7 gave 11B, not 10B) shows the order is not "the next higher number". It fits both "opened last first"
and "highest number first", which agree here.

### MXRL: an order where the two differ

`tools/image/nd100-probes/MXRL.MAC`: ports 7, 10B, 11B, 12B opened, 10B closed and opened again (F: 10B), so
opened last first is 10B 12B 11B 7, highest first 12B 11B 10B 7. One letter on 11B, two on 7.

```
R N 000011 000001 000001 000001    A 10B -> 11B (highest first would give 7)
S N 000011 000001 000001 000001    A 0 -> 11B
T N 000011 000001 000001 000001    A 12B -> 11B
U N 000007 000001 000001 000002    A 11B, D 55B X 123B loaded -> 7, D 1, X 2
V N 000011 000001 000001 000001    A 7 -> 11B
W N 000013 000000 177752 000000    A 13B, no such port: T 177752B (XEIPN)
X N 022013 161613 000001 000002    XFPST 7: T 1, X 2
```

XFGST looks at the program's ports **in the order opened last first** (the chain SINTRAN keeps from XTPRT
through XPCHN), from the one after the port in A, round to that port itself; A 0 means the default port, the
one opened last (S, as XFCLS of port 0 in round 4). X is the queue length on the port found (U: 2).

### MXRM: the empty answer, D, XFWTF and XFWAK

`tools/image/nd100-probes/MXRM.MAC`:

```
D N 000000 000055 000000 000000    none waiting, A 0 D 55B X 123B: T 0, X 0, A D as loaded
E N 000007 000055 000000 000000    the same with A 7
H N 000001 002163 000001 000007    XFSND 020014B (XFHIP alone) to P2: T 1, A 1, D X as loaded
I N 000010 000003 000001 000001    XFGST A 0: A 10B, D 3 (XMTHI), T 1, X 1
J N 000010 000003 000001 000001    XFGST 100017B (XFWTF), one waiting: the same
K N 000010 000003 000001 000001    XFGST 040017B (XFWAK), one waiting: the same
N N 000000 000055 000000 000000    XFGST 040017B, none waiting: T 0, X 0, A D as loaded
```

D is the **type** of the first message on the port found (1 a normal letter, 3 one sent XFHIP); T is 1.

Built in ndmonlib 3fdcef8 (test test_calling test_200B_xfgst: 12 checks failed before the change), with
XFSND 020014B to a port of this system (H). Not built, stopping by name: XFWTF or XFWAK with none waiting
(N gives the registers, but what the wake-up bit then does was not measured), A 0 with no port open, a
returned message first. Which form ID-TSSERVER-B03 itself calls is not known: no stop text with its registers
was kept.

## 3. XFPRV from users other than SYSTEM

`tools/image/nd100-probes/MXRK.MAC`: XFPRV with A -1, 0 and 010214B, each followed by XFSIN (A 0, D 47B, X 0),
which gives XEPRV without the privilege (probe MONZW). As SYSTEM (lane2-nd100.sh):

```
C N 177777 000000 000001 000000    XFPRV A -1: T 1
D N 120200 000047 000001 000000    XFSIN: T 1, A 120200B (privileged)
G N 010214 000000 000001 000000    XFPRV A 010214B: T 1
```

As UTILITY, LANE2 (added to the pack by the run) and RONNY, the same lines each time:

```
A N 000011 000000 000001 000000    XFOPN
B N 000000 000047 177751 000000    XFSIN: XEPRV
C N 177777 000000 177750 000000    XFPRV A -1: T 177750B
D N 000000 000047 177751 000000    XFSIN: still XEPRV
E N 000000 000000 000001 000000    XFPRV A 0: T 1
G N 010214 000000 177750 000000    XFPRV A 010214B: T 177750B
H N 000000 000047 177751 000000    XFSIN: still XEPRV
```

177750B is -24, XEPVR "Privilege request refused" (`XMSG-PL-VALUES-L.INCL` line 144). Built in ndmonlib 3fdcef8
(test test_calling test_200B_xfprv_other_user: 3 checks failed before the change). COS-COSP-VSX-E02 is an RT
program on real SINTRAN (its :MODE RT-loads it, `bpun-start-s98-2026-12-13.md`); the test system's stop came
from sintranx running the :BPUN as a UTILITY background program, the case measured here.

## 4. START-SERVERS and the NUCLEUS

Lane 2, user SYSTEM, after the pack's boot job (`LOAD-MODE:BATC`: START-XMSG, START-SERVERS, then the ND-500
monitor). `LIST-SERVERS` (output TERMINAL):

```
    INDEX   START-CODE    PROGRAM    VERSION
      0B       2B         NKSERV     C02 September 26, 1988
      1B       0B         NKNAME     C02 September 22, 1988
      2B       2B         PROMAN     C02 September 26, 1988
      3B       0B         EVMESG     ?
      4B       2B         BOPCOM     VERSION C02 SEPTEMBER 22, 1988
      5B       2B         MTSERV     MTAD-SERVER. B03 September 28, 1988
```

`LIST-RT-PROGRAMS` (same run): NKSERV RTWAIT on segment 105B, NKNAME RTWAIT 107B, PROMAN RTWAIT 121B,
BOPCOM RTWAIT 125B, MTSERV RTWAIT 127B, EVMESG PASSIVE. Start code 2 means "started by START-SERVERS" (NDInsight
`SINTRAN/ND5000/DOMINO-NUCLEUS-PROMAN-2026-11-04.md` section 2.1, from the release notes). `HELP START-SERVERS`
answered NO SUCH FILE NAME.

Correction to round 4 section 3: MON 347B goes to the NUCLEUS server **NKSERV** (with the name server NKNAME),
not to PROMAN. PROMAN boots I/O controller cards (same NDInsight page, section 1, from the manuals; the 347B
worker SERVE in `NUCLEUS-PRIMITIVES-CARVE.md` section 6).

What sintranx would need: the server behind 347B and a START-SERVERS that starts it. The real servers are
SINTRAN segment code, which sintranx cannot run without the SINTRAN kernel under it. That choice is question 19
of `test-system-layout-2026-12-13.md`. Not measured yet: which requests TCCOM sends.

Which register holds the 347B function, read in the carved SERVE (NDInsight
`tools/sintran-segment-carver/versions/L-VSX-500/re/domino-nucleus-io/a-snucl-enkic.txt` lines 61-86):

```
047076  044411  LDA ,B 11        the function
047077  130403  JAN 3            negative -> 047113 (NILLF)
047100  171013  SAT 13
047101  141056  SKP IF DT GRE SA above 13B -> 047113 (NILLF)
047113  044014  LDA 14           101033B NILLF
047114  004412  STA ,B 12        into the saved A
047116  044012  LDA 12           101025B NNOTI (no server)
047117  004412  STA ,B 12        into the saved A
```

`,B 12` is the saved A: lane 2 gave A 101025B for 347B with no server (probe R21B). The function is read from
`,B 11`, the saved register just before A, so ndmonlib's 347B comment and YAML ("the saved A is the
function") are wrong. In the order SINTRAN prints saved registers (P X T A D L S B, LIST-RT-DESCRIPTION above)
`,B 11` is T. That fits TCCOM's call (T 1, A 006240B, which looks like an address, D 5, X 7) and NKSERV's own
347B wrapper at 072263B, which loads T 1 and X 7 (`NKSE-SERVER-INTERIOR-CARVE.md` section 7). That `,B 11` is
T was then measured with `tools/image/nd100-probes/MXRN.MAC` (the table interpreter with MON 347 in
place of MON 200), user SYSTEM:

```
run with lane2-nd100.sh (the probe runs straight after log-in):
A N 101025 000000 000014 000000    T 14B A 0: NNOTI, no server running yet
B..D                               the same: NNOTI
run with lane2-commands.sh (after the boot job had ended, then 120 s):
A N 101033 000000 000014 000000    T 14B A 0: NILLF
B N 101033 000000 177777 000000    T 177777B A 0: NILLF
C N 101033 000000 000014 000000    T 14B A 14B: NILLF
D N 101033 000000 000020 000000    T 20B A 1: NILLF (A 1 is a valid function, so A is not the one read)
```

So the function is the saved **T**, and lane2-nd100.sh's probes run before the boot job has started the
NUCLEUS (any 347B probe must go through lane2-commands.sh).

## 5. A non-secure XSLET to a name nobody holds comes back XRUNN

Why: NFS-FSTAD-A00 sends a letter to `*TADADM` with XFSND 002014B (XFROU alone, not secure), then waits
for the answer. On sintranx it waited for ever, because ndmonlib threw away a non-secure letter to a name
nobody holds. That rule came from probe MONXS (2026-12-05). MONXS read with an XFRCV that does not wait,
straight after the send, so it read before XROUT had answered.

In a guest MON trace of NFS-FSTAD-A00 on lane 2 (lane C round 13), XROUT reads the letter itself. It writes
it back with byte 1 = 2 and sends it with XFSND 004014B.

Probe `tools/image/nd100-probes/MXRO.MAC`, run as SYSTEM on lane 2 (`lane2-nd100.sh`). Run folder:
`~/x5-work/mxo` in WSL. Each case lists A D T X after the call. After each XFREA come the words read.

| Case | Call | A D T X after |
|---|---|---|
| A | XFOPN | 7 0 1 0 |
| C, D | XFWRI 14 bytes (XSLET to `*CHAT`), XFSND 002014B | T 1, A 1 |
| E | XFRCV 100015B (waits) | T 2 (XMROU), X 16B |
| F | XFREA 16B | 075402 000010 177405 ...: byte 1 changed from 101B to 2 (XRUNN); the rest is as sent |
| I, J | XFWRI 13 bytes (NFS-FSTAD-A00's letter: 00 41 00 09 FF 07 `*TADADM`), XFSND 002014B | T 1, A 1 |
| K | XFRCV 100015B | T 2, X 15B |
| L | XFREA 15B | 000002 000011 177407 ...: byte 1 = 2 (XRUNN) |

Result: the letter comes back whole, as the secure one does. Byte 1 is XRUNN, the message type is XMROU,
and it has the same length as sent.

ndmonlib fab5c9e builds it: XROUT answers XRUNN whether the letter is secure or not. If the sender's port
is closed, it stops by name, because that case is not measured. Seven checks in test_xmsg and test_calling
failed before the change.

## 6. XSCRS with parameter 2 = 0 and no parameter 3 (WP-PRINT)

WP-PRINT stopped on sintranx at an XSCRS form that had not been measured. The sintranx MON-LOG shows the
16-byte letter it writes and sends with XFSND 002014B: `051520 000014 177406 "client" 001002 000000`. That is
XSCRS to the name `client` (no `*`), with parameter 2 = 0 and no parameter 3. On lane 2, WP-PRINT prints
`SPRINT not started.` and gets back to @ (core round 36).

Probe `tools/image/nd100-probes/MXRP.MAC` sends that letter and waits for the answer. Run folder:
`~/x5-work/mxp` in WSL.

| Case | Call | A D T X after |
|---|---|---|
| E | XFRCV 100015B (waits) | T 2 (XMROU), X 4 |
| F | XFREA 4 | 051400 000000: XSCRS, byte 1 = 0 (XRSOK), length 0 |

Probe `MXRQ.MAC` sends the same XSCRS from port P1, then an XSLET to `client` from a second port P2.
Run folder: `~/x5-work/mxq`.

| Case | Call | A D T X after |
|---|---|---|
| E, F | as MXRP | XRSOK |
| L | XFRCV 100015B on P2 | T 2 (XMROU), X 16B |
| M | XFREA 16B | 075436 000010 177406 ...: byte 1 = 36B = 30 (XRBUS); the rest is as sent |
| O | XFRCV P1, no wait | T 0: nothing reached the holder |

Result: this is the same as XSCRS without parameter 2 (section 1). The answer is XRSOK, and the name is a
connection port with no seat. ndmonlib acfe999 builds it. XSCRS with any other parameter 2 and no
parameter 3 still stops by name, and since ndmonlib 7ac2c28 that stop text names the form and its values.
