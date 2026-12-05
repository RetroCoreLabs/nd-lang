# XMSG XFRHD with a message pointer of -1 (2026-12-05)

Lane 2: SINTRAN III VSX/500 L with XMSG M00 on nd100x (`tools/image/lane2-nd100.sh`, the real MAC
FMAC-1408D and BRF-LINKER-C01 of the pack), a fresh copy of the pack and a fresh boot.
Columns: case, `N` (back at P+1) or `S` (skip return), then A D T X after the call, octal.

## Why

NOTIS-DS-NO-D04 stops in sintranx at its seventh XMSG call (sintranx MON-LOG call 27): MON 200B with
T=4 (XFRHD), A=177777B, D=020275B (the A its XFRCV gave), X=161610B (the D its XFRCV gave), right
after it received XROUT's answer to its letter. ndmonlib took A as a message id and stopped.

The Communication Guide ND-60.134.2 says (4.3.2.7) "If MESAD is not -1, the specified message becomes
the current task message", and (appendix B) "If a message pointer of -1 is used, the default port
message will be used if possible (port specified and a port default message available), otherwise
the task default will apply". What the registers hold, and the answer with no current message, were
not written anywhere read.

## MONXH

`tools/image/nd100-probes/MONXH.MAC` (built from MONXE: the same letter, send and receive; its header
lists the cases). XFRHD of -1 is given with D=1 X=2 in every case except J, which loads the registers
as NOTIS-DS-NO-D04 does.

```
A N 000007 000000 000001 000000    XFOPN: port 7
B N 177777 000001 177765 000002    XFRHD -1, no message yet: T 177765B (XENDM), A D X as loaded
C N 161610 000000 000001 000000    XFGET 2000B
D N 000000 000000 000001 000000    XFRHD -1: the empty XFGET message, bytes 0-5 are 0
E N 000317 000132 000001 000000    XFWRI the 90 bytes
F N 000101 000126 000001 177406    XFRHD -1: the letter's bytes 0-5
G N 000001 000132 000001 000000    XFSND XFSEC+XFROU+XFRRO to XROUT
H N 177777 000001 177765 000002    XFRHD -1 after the send: XENDM, A D X as loaded
I N 021666 161610 000002 000132    XFRCV with XFWAK: XROUT's answer
J N 000002 000126 000001 177406    XFRHD -1, D 021666B X 161610B (NOTIS-DS call 27): the answer's bytes 0-5, byte 1 = 2 (XRUNN)
K N 000002 000126 000001 177406    XFRHD -1 again: the same
L N 161610 000000 000001 000000    XFREL 161610B
M N 177777 000001 177765 000002    XFRHD -1 after the release: XENDM, A D X as loaded
N N 000000 000000 000001 000000    XFDCT
```

## What this shows

- -1 is the current message: the last one the program got (C), wrote (E) or received (I).
- A message that has been sent (G) or released (L) is no longer current; XFRHD of -1 then gives
  T 177765B (XENDM, "no default message"), A D X as loaded.
- D and X do not matter to XFRHD (J with NOTIS-DS's D and X gives what K gives with D 1 X 2).
- Every case comes back at P+1, errors too, as every other XMSG function measured.

Not measured: a port default message that is not also the task's current message (appendix B names
both; in every case here they were the same).

## MONXI: XFRCV with XFWTF (the receive that waits)

`tools/image/nd100-probes/MONXI.MAC` (header lists the cases): the letter to XROUT as MONXH, then
XFRCV with XFWTF alone (T=100015B, D=1777B X=1) with the answer queued (E), XFREL of it (F), and
XFRCV with XFWTF on the now empty port (G). Run with `RUN_TIMEOUT=40`. The case letter is printed
before the call.

```
A N 000007 000000 000001 000000    XFOPN: port 7
B N 161610 000000 000001 000000    XFGET 2000B
C N 000265 000132 000001 000000    XFWRI the 90 bytes
D N 000001 000132 000001 000000    XFSND to XROUT
E N 021666 161610 000002 000132    XFRCV XFWTF, answer queued: T 2, A 021666B, D 161610B, X 132B, at once
F N 161610 000000 000001 000000    XFREL
G                                  XFRCV XFWTF, nothing queued: no answer in 40 s; ESCAPE typed
```

- With a message queued, XFWTF answers as a receive with no option does (compare MONXE F).
- On an empty port the program waits in the call: "the task is suspended until the next message
  arrives" (Communication Guide ND-60.134.2 4.3.2.10).
- Not measured: what the call gives when another program's message ends the wait (one program per
  probe here; the guide says the message is received), and what ESCAPE does to the waiting program
  (no `@` was seen before the run was stopped).

Built in ndmonlib (`src/handlers/mon_200B_XMSGFunction.c`: `mon_xmsg_current`, and the XFWTF wait
`mon_xmsg_wait` on the program's thread); the YAML `200B_XMSGFunction.yaml` carries both in both
copies.
