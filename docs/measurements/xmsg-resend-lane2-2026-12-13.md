# XMSG over HDLC: lane 2's resends of an unACKed datagram, secure and not, and the A of a returned letter (2026-12-13)

Question (RetroIO, plan item B3): when the other system never ACKs, (a) how often and how many times does
lane 2 resend a secure letter, what does XMSG do when it gives up, and why is it about 20 s here against
the coordinator's note of about 40 s on the D100; (b) is a non-secure message resent, and on what timer;
(c) a connect letter to the other system's XROUT that comes back: which sender does it carry, and what is
the A 024000B that XFRCV gives?

Setup: lane 2 = SINTRAN III VSX/500 L on nd100x (`~/repos/nd100x` 55c3557, ND5000.ini machine, a private
copy of `ND5000.IMG`), system 100, `[controller.hdlc.1]` mode client. The other end is
`tools/xmsg-peer/xmsg_peer` as system 901 (libxmsg from `external/ndmonlib`), which logs every LAPB frame
both ways with the time in seconds since it started. Runs by `tools/image/lane2-innak.sh WORKDIR SCRIPT full`
(XMSG-COMMAND `DEF-REMOTE,,D901 901`, `DEFINE-FRIEND-SYSTEM D901`, `START-LINK,1360,,,-1,,`), the guest
MON trace on (`ND100X_GUEST_MON_TRACE`). Console times are wall-clock stamps of `lane2-innak.sh`, set
against the peer log by its `START wall` line (about 0.1 s). Run by Claude for the owner; no real ND
hardware. Bytes are hex, register values octal. The D100 was not used.

## 1. The answer in short

- Secure and non-secure alike: the first copy and **3 resends, about 19.9 s apart, the same bytes**; then
  nothing more on the wire.
- Secure (a, c): about 20 s after the last resend the letter is given back to the sending port, XFRCV
  **T 4 (XMTRE), X 177747B = -25 (XERNA)**. The link stays up; 901 goes to State 0.
- Non-secure (b): after the third resend it is dropped in silence: nothing comes back to the port.
- The A of XFRCV is the kernel's "hashed magic number" of the partner, `(system << 11) XOR port word`,
  16 bits, read in the kernel (section 5). For the returned letter the partner is the address the letter
  was sent to, **901's XROUT, 901:0000**: `(901 << 11) & 177777B = 024000B`, XOR 0.
- The 19.9 s is the per-system send timeout LIST-SYSTEMS shows, `200` XTU (0.1 s each) = 20.0 s. Why the
  D100 shows about 40 s: NOT MEASURED here (section 4).

## 2. (a) A secure letter to 901's XROUT, no ACK (run A)

`AFTER_LINK="DEFINE-SYSTEM-ROUTE 901,903,100"`, peer script `tools/xmsg-peer/scripts/rs13A.txt`: the
peer answers lane 2's 19h with a 13h, then never ACKs.

```
 59.344 100->901  09 00 21 13 00 19 03 85 00 64 FF FF 00 01 DA E9      19h FFFF
 59.359 901->100  09 20 21 13 00 13 00 64 03 85 FF FF 00 01 DA EF      13h
 59.462 100->901  09 22 21 13 00 0E 03 85 00 64 00 00 01 00 D9 F5 ...  the XSDSY letter, Flags1 0000
 79.396 100->901  09 24 ... the same bytes                             resend 1  (+19.934 s)
 99.233 100->901  09 26 ... the same bytes                             resend 2  (+19.837 s)
119.165 100->901  09 28 ... the same bytes                             resend 3  (+19.932 s)
139.07  console   Error in communicating with XROUT. / XMSG Kernel error: Remote system is not accessible
209.363 901->100  19h FFFF          ->  209.465  13h FFFF
214.364 901->100  0Eh 0000 (letter) ->  214.466  ACK 0000, then XROUT's answer 0Eh 0000
```

- Give-up 19.9 s after the last resend (79.6 s after the first copy); nothing on the wire at that moment.
- XMSG-COMMAND's receive (MON trace): `[GRET 200B] P+1 A=024000 D=161616 T=000004 X=177747`: XMTRE,
  XERNA. A is decoded in section 5.
- The link stayed up: the peer's 19h 90 s later got a 13h and its letter an ACK and an answer, with no
  new SABM.
- LIST-SYSTEMS after the give-up, and at the end after the 19h/13h and one letter:

```
Address  Sysno  State    Link Subaddr  Send-receive  Send-recv  Access  WAN/LAN
1611701    901      0  152173       0     1       0   200  150  *<=--F    0/1     after the give-up
1611701    901      4  152173       0     1       1   200  150  *----F    0/1     at the end
```

This repeats `xmsg-repeat-resend-2026-12-07.md` section 3 and `xmsg-innak-lane2-2026-12-12.md` section 5
(100.308, 120.199, 140.099). Run C (section 3) is a third run with a probe program as the sender.

## 3. (b) and (c): probe programs as the sender (runs B and C)

Two ND-100 probes, assembled and linked on lane 2 by `tools/image/lane2-nd100.sh` (real MAC and
BRF-LINKER), put on the pack by `PUT_FILES` and started at `@` after `EXIT` from XMSG-COMMAND
(`AT_AFTER`); peer script `rs13B.txt` (13h for every 19h, no ACK). Each probe prints per call the case
letter, `N` (back at P+1), then A D T X.

**Run B, `tools/image/nd100-probes/RSNS.MAC`: XFSND T 14B (no XFSEC) to 901, D 001201B**, then 150 s
of MON 104B:

```
A N 000011 000000 000001 000000    XFOPN: port 11B
B N 000144 002234 000001 000000    XFP2M: own magic 100:002234
E N 000001 001201 000001 000011    XFSND, non-secure: T 1
F N 000011 000000 000000 000000    XFRCV after 150 s: T 0, nothing came back
```
```
 59.432 100->901  09 22 21 13 00 0E 03 85 00 64 00 00 00 10 DA E5 ...  Flags1 0000
 79.364  resend 1 (+19.932)    99.304  resend 2 (+19.940)    119.143  resend 3 (+19.839)
```
Nothing more on the wire up to the program's end (about 209 s) and the peer's end (357 s). A non-secure
message is resent as a secure one is, on the same timer, and then thrown away without a word.

**Run C, `tools/image/nd100-probes/RSLC.MAC`: a connect letter (the XSLET letter of MONXE, 90 bytes)
with XFSND T 023014B (XFSEC, XFROU, XFRRO), A 1605B = 901**, then XFRCV with wait:

```
A N 000011 000000 000001 000000    XFOPN: port 11B
D N 000001 000132 000001 000011    XFSND to 901's XROUT: T 1
E N 000144 002227 000001 000000    XFP2M: own magic 100:002227
F N 024000 161616 000004 177747    XFRCV: T 4 XMTRE, X -25 XERNA, A 024000B
H N 000101 000126 000001 177406    XFRHD
I N 000406 000132 000001 000000    XFREA 132B bytes: the letter unchanged (000101 000126 177406 ...)
```
```
 64.766 100->901  0Eh Flags1 0000 (the letter)
 84.700  resend 1 (+19.934)   104.561  resend 2 (+19.861)   124.736  resend 3 (+20.175)
144.87  the program's receive returned (console)  = 20.1 s after resend 3
```

The same probe with no link to 901 at all (the build run, lane2-nd100.sh): F gave the same
`024000 161616 000004 177747` at once, with nothing sent.

## 4. 20 s here, about 40 s on the D100

- The per-system send timeout is `200` in the Send-recv timeout column of LIST-SYSTEMS (section 2), in
  XTU of 0.1 s (ND-210373L section 5, LIST-SYSTEMS parameter 13: "Timeout value in tenths of a second
  (XTU's) being used when transmitting a datagram"); its generation default is X5TO2 = 200 (NDInsight
  `XMSG-GENERATION-VARIABLES-2026-08-07.md`). 200 x 0.1 s = 20.0 s; measured 19.83 to 20.18 s in 12 gaps.
- That the resend timer IS this value was not proved by changing it: XMSG-COMMAND has no command found
  to set it; X5TO2 is set at XMSG generation. NOT MEASURED.
- The D100's own timeout column was not read (the D100 is not used by this lane). Whether its 40 s is a
  larger X5TO2, or two lanes' resends counted as one sweep: NOT MEASURED. The way to settle it: the
  Send-recv column of LIST-SYSTEMS on the D100 for the system that sees the 40 s.
- Wall-clock against emulated time: nd100x ran at normal speed; NOT MEASURED.

## 5. The A of XFRCV, read in the XMSG kernel

XMSG-KERNEL-L03 (NDInsight `SINTRAN/XMSG/DOC/COSMOS-RE/ENNS0-Startup-RE-2026-07-23/xmsg-L-binaries/`,
loaded with its `tools/bpun_load.py`, base 120000B, disassembled with nd100-dis). MFRCV is 126062B
(symbol table `xmsg-kernel-l03-symbols-decoded.txt`); its normal path goes on at 126131 `JMP -> 126200`:

```
126210  044467  LDA ,B 67          message flags
126211  070107  AND (126320)       mask
126212  171056  SAT 56
126213  140065  SKP IF DA EQL ST   one kind of message: A := [B+143] (126215), not followed here
126217  024540  LDD ,B 140         A:D := the partner's magic number (A system, D port word)
126220  156413  SHA ZIN 13         A := system << 11, 16 bits (the top bits fall out)
126221  145015  REXO SD DA         A := A XOR D
126222  054465  LDX ,B 65
126223  006013  STA ,X 13          into the caller's A
```

Checked against the measured values:

| Partner | system << 11 | port word | XOR | Measured A |
|---|---|---|---|---|
| a local port 7, magic 100:001666 (`xmsg-first-functions-2026-12-04.md`, K) | 020000 | 001666 | 021666 | 021666 |
| 901's XROUT, 901:000000, returned letter (runs A, C, and the no-link run) | 024000 | 000000 | 024000 | 024000 |

So for a returned letter XFRCV's A names the **port the letter was sent to** (901, port word 0 = XROUT),
not the sending program's own port (100:002227 in run C). Which messages take the other branch
(`[B+143]` at 126215), and where `[B+140]` is filled for a returned message: not read.

## Rules (lane 2)

- A datagram that gets no ACK, secure or not: first copy + 3 resends, about 19.9 s apart (the 200 XTU send
  timeout of the system), same bytes. Nothing is sent when it gives up; the link stays up.
- Secure: given back to the sending port about 20 s after the last resend: XFRCV T 4 (XMTRE), X -25 (XERNA),
  A = `(901 << 11) XOR port word` of the address it was sent to; the message unchanged. The system goes to
  State 0 and the next datagram starts with a 19h.
- Non-secure: dropped in silence after the last resend.
- A secure letter to a system with no link comes back at once the same way, with nothing sent.

## Files

- Peer: `tools/xmsg-peer/xmsg_peer.c` (now also `c:PORT` to dial, for its own test), test
  `tools/xmsg-peer/test.sh` (ctest `xmsg_peer`: two peers on one line, ACKs held back and given).
- Lane-2 run: `tools/image/lane2-innak.sh` (new: `PUT_FILES`, `AT_AFTER`).
- Peer scripts `tools/xmsg-peer/scripts/rs13A.txt` (run A), `rs13B.txt` (runs B, C).
- Probes `tools/image/nd100-probes/RSNS.MAC`, `RSLC.MAC`.
- Logs in `~/xr-work/rsA`, `rsB`, `rsC` on the Linux disk of the run, not kept.
