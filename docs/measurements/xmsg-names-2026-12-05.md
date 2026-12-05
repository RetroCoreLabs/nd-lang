# XMSG on lane 2: XROUT names, XSNAM (service 102B), and letters to a held name (2026-12-05)

Lane 2: SINTRAN III VSX/500 L with XMSG M00 on nd100x (`tools/image/lane2-nd100.sh`, the real MAC
FMAC-1408D and BRF-LINKER C01 of the pack), a private copy of `ND5000.IMG`. Run by Claude for the
owner. No real ND hardware. Probes `tools/image/nd100-probes/MONXT.MAC`, `MONXU.MAC`, `MONXV.MAC`
(one table-driven interpreter: each row is T A D X of one MON 200B, a cell for the A it gives, and
how many words of the read buffer to print). MAC gave no diagnostic. Each row: the case letter,
N (P+1), then A D T X after the call (octal); a line that starts with a space is the read buffer.

Why: the real PLANC-100 XECHO with the real XMP-100-1-B02 (sintranx, MON-LOG
`RXECHO-20261205-182507-T38-3.LOG`) stops in ndmonlib at its fourth call, XFSND T 002014B, with
"XROUT: service 102B is not built". Its XMPOPNM writes the letter `S` `B` 10B 177405B `XECHO`
(serial 123B, service 102B = XSNAM "Give name to this port", length 8, parameter -1 of 5 bytes) and
sends it with XFROU alone, without XFSCM. XPING sends `{` `A` 10B 177405B `XECHO` + `PING 1`
(XSLET to XECHO, 18 bytes) the same way after XFSCM. Service and status numbers: ND's
`XMSG-VALUES-L.SYMB` (NDInsight `SINTRAN/XMSG/`): XSNAM 66, XRSOK 0, XRUNN 2, XRDDF 3.

## MONXT (two runs on two boots; the second run gave the same rows, only the random parts differ)

```
A N 000007 000000 000001 000000    XFOPN: P1 7
B N 161610 000000 000001 000000    XFGET 14B: M1
C N 000253 000014 000001 000000    XFWRI the XSNAM letter, 12 bytes
D N 000001 000000 000001 000007    XFSND T 002014B X P1
E N 021633 161610 000002 000004    XFRCV P1: T 2 XMROU, A P1 hashed, D the same element, X 4
F N 051400 000000 000001 177405    XFRHD -1
G N 000272 000004 000001 000000    XFREA 14B: 4 bytes
 051400 000000 000000 000000 000000 000000            S, status 0 (XRSOK), length 0
H N 021633 000000 177772 000000    XFREL (the probe passed A, not the element: XEIBP)
I N 000010 000000 000001 000000    XFOPN: P2 10B
J N 161613 000000 000001 000000
K N 000253 000014 000001 000000
L N 000001 000000 000001 000010    the same XSNAM from P2
M N 022060 161613 000002 000004    XFRCV P2: T 2, A P2 hashed, the same element, 4 bytes
N N 000272 000004 000001 000000
 051403 000000 000000 000000 000000 000000            S, status 3 (XRDDF), length 0
O N 022060 000000 177772 000000
P N 161616 000000 000001 000000    XFGET 22B
Q N 000261 000022 000001 000000    XFWRI XPING's letter, 18 bytes
R N 161616 000010 000001 000000    XFSCM M1 P2
S N 000001 000000 000001 000010    XFSND T 002014B X P2
T N 022060 161616 000002 000022    XFRCV P1 (the holder): T 2, A = P2 hashed (the SENDER), element as sent, 18 bytes
U N 075501 000010 000001 177405
V N 000272 000022 000001 000000
 075501 000010 177405 054105 041510 047400 050111 047107 020061    as sent
W N 000010 000000 000000 000000    XFRCV P2: empty, nothing back to the sender
X N 000007 000000 000001 000000    XFCLS P1 (the letter of T still held by the program)
Y N 161621 000000 000001 000000
Z N 000261 000022 000001 000000
[ N 161621 000010 000001 000000
\ N 000001 000000 000001 000010    XFSND T 023014B (secure) X P2
] N 022060 161616 000002 000022    XFRCV P2: T 2, but D 161616B, not 161621B
^ N 000272 000022 000001 000000
 075402 000010 177405 054105 041510 047400 050111 047107 020061    status 2 XRUNN
_ N 022060 000000 177772 000000
` N 161624 000000 000001 000000    XSNAM from P2 again ...
a N 000253 000014 000001 000000
b N 000001 000000 000001 000010
c N 022060 161621 000002 000022    ... answered by 18 bytes in 161621B
d N 000272 000014 000001 000000
 075402 000010 177405 054105 041510 047400
```

The program ends without XFCLS of P2, holding XECHO (if the XSNAM at `` ` ``-`b` took).

## MONXU and MONXV, started straight after MONXT ended

MONXU (no-wait receives): XFOPN gave 10B (MONXT's P2, closed at its end); the secure XSLET to
XECHO and then an XSNAM XECHO were both answered by nothing at the next XFRCV (T 0, empty).

MONXV (the same, but each XFRCV waits, T 100015B):

```
A N 000010 000000 000001 000000    XFOPN: 10B
B N 161621 000000 000001 000000
C N 000261 000022 000001 000000
D N 161621 000010 000001 000000
E N 000001 000000 000001 000010    XFSND T 023014B
F N 022134 161621 000002 000022    came back, the element sent
G N 000272 000022 000001 000000
 075402 000010 177405 054105 041510 047400 050111 047107 020061    XRUNN
H N 161616 000000 000001 000000
I N 000253 000014 000001 000000
J N 000001 000000 000001 000010    XSNAM XECHO
K N 022134 161616 000002 000004    the element sent, 4 bytes
L N 000272 000004 000001 000000
 051400 000000 177405 054105 041510 047400                         XRSOK
```

## Results

- XSNAM, sent as XMPOPNM sends it (XFROU alone, not secure, no XFSCM), is answered: back on the
  sending port, type XMROU (T 2), the same element, 4 bytes long: the serial, the status, a length
  of 0. A of XFRCV is the sending port's hashed magic number. Status 0 (XRSOK) gives the name;
  status 3 (XRDDF) when another port already has it.
- XSLET to a held name goes to the holder's port as it was sent: type XMROU, the same element, all
  bytes unchanged, A the SENDER's hashed magic number (so the holder can answer the sender).
  Nothing comes back to the sender.
- The name goes with its port: after XFCLS (MONXT `\`-`^`) and after the program ended without
  closing it (MONXV F, then the name was given again at J-L).
- Right after a program end the answers were not there at a no-wait XFRCV (MONXU) but came to a
  waiting one (MONXV). The real XROUT is a program of its own; how long it takes is not measured.
- Not explained (ndmonlib BUGS.md M70): after P1 was closed while the program still held the
  letter delivered to it, the next answers came in other elements (`]` in 161616B, `c` 18 bytes in
  161621B with the returned XSLET's bytes, where the XSNAM answer of 4 bytes was due). After a
  program END with such a letter (MONXV) the answers came in order.
- Not measured: a second name for a port that has one, the same name again from its holder, a full
  name table, names that differ only in case, and XSLET to a name whose holder's port is gone.

Used in ndmonlib `src/support/mon_xrout.c`, YAML `200B_XMSGFunction.yaml`, BUGS.md M70.
