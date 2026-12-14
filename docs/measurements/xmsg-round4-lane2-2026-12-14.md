# XMSG round 4: the XMSG stops still open after round 3, on lane 2 (2026-12-14)

Round 3 (`xmsg-round3-lane2-2026-12-14.md`) left the stops of ndmonlib BUGS M148. This page holds what lane 2
(SINTRAN III VSX/500 L on nd100x with its emulated ND-5000) gave for them in round 4. Each probe uses the
table interpreter of MONYB and runs with `tools/image/lane2-nd100.sh` as SYSTEM. Each line: case, N (normal
return), A, D, T, X after the call.

## 1. XFCLS of port 0: a stack of opened ports, or only the newest?

Round 3 showed that XFCLS of port 0 closes the port opened last, not the highest (MXRC, MXRD). Not shown:
what it closes when the port opened last has already been closed.

`tools/image/nd100-probes/MXRE.MAC`:

```
A N 000007 000000 000001 000000    XFOPN: port 7
B N 000010 000000 000001 000000    XFOPN: port 10B
C N 000011 000000 000001 000000    XFOPN: port 11B
D N 000010 000000 000001 000000    XFCLS 10B
E N 000000 000000 000001 000000    XFCLS A 0
F N 000000 000000 000001 000000    XFCLS A 0
G N 000007 000000 177752 000000    XFCLS 7: XEIPN, F had closed it
H N 000000 000000 177743 000000    XFCLS A 0, none open: -29
I N 000007 000000 000001 000000    XFOPN: port 7
J N 000011 000000 000001 000000    XFOPN: port 11B
K N 000011 000000 000001 000000    XFCLS 11B
L N 000000 000000 000001 000000    XFCLS A 0
M N 000007 000000 177752 000000    XFCLS 7: XEIPN, L had closed it
N N 000000 000000 177743 000000    XFCLS A 0, none open: -29
```

- XFCLS of port 0 closes the program's port **opened last that is still open**: after 10B was closed by
  number, E closed 11B and F closed 7 (G); after 11B was closed by number, L closed 7 (M).
- With none open: T 177743B, -29. SINTRAN's name for it is XENDP, "No port open (so 'default port' param
  invalid)" (`XMSG-PL-VALUES-L.INCL` line 149, NDInsight `SINTRAN/XMSG/nd-files`).
- I and J got 7 and then 11B: the free ports are a stack, the port closed last is given first (F closed 7,
  E 11B, D 10B), as ndmonlib already keeps them (probe MONXC).

Built in ndmonlib 3539f0c (BUGS M148; test test_calling test_200B_xfcls_port0, 9 checks failed before the
change).

## 2. XSCRS without parameter 2 or 3: how many letters the name takes

Round 3 (MXRA) showed that XROUT answers XRSOK to XSCRS without parameter 2, and without parameter 3. These
probes send XSLET letters to such a name from a second port and look for the letter coming back.

### MXRF: no parameter 2 or 3, nine letters

`tools/image/nd100-probes/MXRF.MAC`: P1 makes `*XFTF` with parameter -1 only (A-G, XRSOK as in MXRA), then
from P2 nine times XFGET, XFWRI the XSLET, XFSCM P2, XFSND 2014B, XFRCV 15B on P2 with no wait, XFREL -1.
Nothing reads P1. Every one of the nine no-wait XFRCVs got a message back at once:

```
L N 000001 000000 000001 000010    XFSND 2014B X P2 (first letter)
M N 022123 161610 000002 000016    XFRCV P2: T 2 (XMROU), 16B = 14 bytes, the whole letter
...                                the same pair for all nine letters (R S, X Y, ^ _, d e, j k, p q, v w, | })
```

### MXRG: what comes back, for each form

`tools/image/nd100-probes/MXRG.MAC`: three names, one letter to each, the returned message read (XFREA):

| Name, XSCRS form | The letter (XFRCV 15B on the sender's port) | First word read back |
|---|---|---|
| `*XFTG`, -1 only (A-F, H-N) | T 2, 14 bytes (L) | 075436B: byte 1 = 036B = 30, XRBUS "service points busy" (M) |
| `*XFTH`, -1 and 3: 1, no parameter 2 (O-T, U-[) | nothing: T 0 (Y); XFREA XENDM (Z) | - (the letter was delivered) |
| `*XFTI`, -1 and 2: 16, no parameter 3 (\\-a, b-h) | T 2, 14 bytes (f) | 075501B, the letter as sent (g) |

- A name made with **no parameter 2 and no parameter 3** takes **no letter**: each comes back XRBUS.
- A name made with **parameter 3 = 1 and no parameter 2** (the form of COS-XFTRA-E02 and VISI-SERVER-A05,
  round 3): MXRG's one letter did not come back at its no-wait XFRCV, but MXRH below disagrees, so this row
  of MXRG proves nothing. Whether the no-wait XFRCV ran before XROUT had handled the letter is not known.
- A name made with **parameter 2 = 16 and no parameter 3**: the letter came back with its first word as
  sent. What that return means is not known; not built.

### MXRH: parameter 3 = 1, no parameter 2, nine letters

`tools/image/nd100-probes/MXRH.MAC` (MXRF with the XSCRS letter of `*XFTJ`, -1 and 3: 1; C XFWRI 20B):
XSCRS answered XRSOK (F: `051400`); every one of the nine letters came back at the no-wait XFRCV, as in MXRF:

```
L N 000001 000000 000001 000010    XFSND 2014B X P2 (first letter)
M N 022074 161610 000002 000016    XFRCV P2: T 2, 14 bytes
...                                the same for all nine (R S, X Y, ^ _, d e, j k, p q, v w, | })
```

The returned letters were not read, so their status byte (XRBUS or another) is not measured for this form.

**Still open (ndmonlib BUGS M148, not built):** XSCRS without parameter 2. Next probe: MXRH with an XFREA of
each returned letter, and an XFRCV that waits (100015B) before the no-wait one, so that a late answer from
XROUT is not read as "nothing came back".

## 3. TCCOM and the NUCLEUS (MON 347B)

What starts the NUCLEUS on lane 2: the pack's `(SYSTEM)LOAD-MODE:BATC`, run at every boot by the initial
commands, gives `@START-XMSG`, then `@START-SERVERS`, then `@(SYSTEM)ND-500-MON-J`; its comment: "The order is
the one in ND-895061-1A: XMSG first, then the servers (NUCLEUS), then the ND-5000" (read from a copy of the
pack with ndtool). `START-SERVERS` is a SINTRAN III command (ndmonlib `metadata/sintran_commands.txt`, user
SYSTEM). The TCP/IP Basic Module/III install description (ND-895061-1A, product 211327B, section 5.2,
NDInsight `Installation/Installation-Description/ND-895061-1A-EN.md`) checks that the RT program PROMAN runs
before TCP/IP is installed and starts it with `@START-SERVERS`: PROMAN comes with SINTRAN, not with the TCP-M
floppies.

So for sintranx the NUCLEUS is a **build item**, not an install item: the START-SERVERS command and the
server behind MON 347B. That PROMAN is the server MON 347B talks to is NOT VALIDATED: it rests on the pack's
comment ("the servers (NUCLEUS)") and the install description, not on a trace. Not measured: which MON 347B functions TCCOM needs answered, and what
PROMAN answers them with.
