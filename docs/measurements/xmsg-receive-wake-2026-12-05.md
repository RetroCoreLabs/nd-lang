# XMSG receive with and without the wake-up option, and the seed of the magic numbers (2026-12-05)

Lane 2: SINTRAN III VSX/500 L with XMSG M00 on nd100x (`tools/image/lane2-nd100.sh`, the real MAC
FMAC-1408D and BRF-LINKER-C01 of the pack). Each run is a fresh copy of the pack and a fresh boot.
Columns: case, `N` (back at P+1) or `S` (skip return), then A D T X after the call, octal.

## Why

NOTIS-DS-NO-D04 stops in sintranx at its sixth XMSG call (sintranx MON-LOG call 26): MON 200B with
T=040015B (XFRCV, function 15B, with XFWAK, bit 14), A=its port, D=1777B, X=1, right after it sent a
letter to XROUT (call 25). The A that XFRCV gives back holds the random part of the sender's magic
number, whose seed was not known (ndmonlib BUGS M58).

## MONXE (extended): XFRCV with XFWAK with XROUT's answer waiting

`tools/image/nd100-probes/MONXE.MAC`: the letter NOTIS-DS sends (XSLET to `*UEXPM`), then case F is
NOTIS-DS's call 26 exactly, G a receive with no option.

```
A N 000007 000000 000001 000000    XFOPN: port 7
B N 161610 000000 000001 000000    XFGET 2000B
C N 000330 000132 000001 000000    XFWRI the 90 bytes
D N 000001 000132 000001 000007    XFSND XFSEC+XFROU+XFRRO to XROUT
E N 000144 001666 000001 000000    XFP2M port 7: system 144B (100), low word 001666B (random 066B)
F N 021666 161610 000002 000132    XFRCV T=040015B D=1777B X=1: T 2 XMROU, A 021666B, D the id, X 132B
G N 000000 000000 000000 000000    XFRCV no option: T 0, nothing left
H N 000002 000126 000001 177406    XFRHD
I N 000405 000132 000001 000000    XFREA (byte 1 = 2, XRUNN)
J N 000000 000000 000001 000000    XFDCT
```

With a message waiting, XFWAK does not stop the receive: F is answered as a receive with no option is.
This is what the COSMOS Programmer Guide ND-60.164.3 says (appendix A, XMPFRCV, XFWAK: "Unless a
message is already waiting on localPort, a 'wake up' bit will be set on localPort").

## MONXF and MONXG: XFRCV on an empty port, with and without XFWAK

`tools/image/nd100-probes/MONXF.MAC` (header lists the cases); `MONXG.MAC` is the same with case C a
receive with no option, so no wake-up bit is armed before the send of case I.

MONXF, run of 2026-12-05 00:29 (left by an earlier session in its temporary folder):

```
A N 000007 000000 000001 000000    XFOPN P1 = 7
B N 000000 001777 000000 000001    XFRCV no option, empty: T 0, A 0, D X as loaded
C N 000000 001777 000000 000001    XFRCV XFWAK, empty: the same
D N 000010 000000 000001 000000    XFOPN P2 = 10B
E N 000144 001671 000001 000000    XFP2M P1: random 071B
F N 000144 002146 000001 000000    XFP2M P2: random 146B
G N 161610 000000 000001 000000
H N 000312 000004 000001 000000
I N 000001 001671 000001 000010    XFSND to the magic of P1 from P2: T 1
J N 000000 001777 000000 000001    XFRCV XFWAK on P1: T 0
K N 000000 001777 000000 000001    XFRCV XFWAK on P1: T 0
L N 000000 000000 000001 000000    XFDCT (this run had no plain receive yet)
```

MONXF with the plain receive added as L, and MONXG, both 2026-12-05: the same answers except
E `000144 001666`, F `000144 002107` (random parts 066B and 107B), and L (`XFRCV` no option) `T 0`
in both: the message sent from P2 to P1 never showed on P1, with or without the wake-up bit armed
at C. Why is not known (MONXA's send from port 7 to its own magic arrived).

Every call came back at P+1 at once: on an empty port the program does not wait, with or without
XFWAK.

## The random part and its seed (ndmonlib BUGS M58)

- The XMSG kernel's `ZRAND` (L03 131152B, carved in NDInsight
  `SINTRAN/XMSG/DOC/XMSG-MAGIC-NUMBER-LAYOUT-CARVED-2026-07-26.md`) steps
  `seed := seed * 5429 + 13849 (mod 2^16)`, takes the low 7 bits, draws again on 0 and 127, and loads a
  zero seed from SINTRAN cell 004137B.
- 004137B is `ATIM2` in ND's own symbol lists: the L07 SYMBOL-1-LIST (NDInsight
  `tools/sintran-segment-carver/versions/L-VSX-500/re/segments-ref/011-S3ERRL/011-S3ERRL.symbols.txt`:
  `4136B ATIM1 / ATIME`, `4137B ATIM2`) and the XMSG L03 symbol list
  (`SINTRAN/XMSG/DOC/COSMOS-RE/xmsg-kernel-l03-symbols-decoded.txt`).
- ATIME is the double word clock counted on the clock level, one per basic time unit of 20 ms
  (NPL `SINTRAN/NPL-SOURCE/NPL/MP-P2-2.NPL` 070777B, ENT13: `ATIME; D+1; A:=A+C; AD=:ATIME`); both
  time counts start at zero at system start (ND-820023-1, SINTRAN III-VSX System Documentation).
  ATIM2 is its low word.
- The pairs above fit: (53 * 071B + 25) mod 128 = 146B and (53 * 066B + 25) mod 128 = 107B, the low
  seven bits of two consecutive ZRAND steps. The first values change from boot to boot (071B, 066B,
  030B seen) as the moment of the first draw after the start does.
