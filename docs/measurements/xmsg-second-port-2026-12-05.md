# XMSG on lane 2: a message from a program's second port, and XFRCV on an empty port (2026-12-05)

Lane 2: SINTRAN III VSX/500 L with XMSG M00 on nd100x (`tools/image/lane2-nd100.sh`, the real MAC
FMAC-1408D and BRF-LINKER C01 of the pack), a private copy of `ND5000.IMG` per run. Run by Claude for the
owner. Probes in `tools/image/nd100-probes/`. Every call came back at P+1. Each row: the case letter,
N (P+1), then A D T X after the call (octal).

Why: ndmonlib BUGS M65 (A after XFRCV on an empty port: 0 in MONXF, 7 in MONXJ case O) and the case L
of MONXF and MONXG (a message from the program's second port P2 to its first port P1 was never seen
on P1).

## 1. A probe fault in MONXE, MONXF and MONXG

The first run of MONXK kept the cell P1 at the end of the program, after the print routines, as
MONXE, MONXF and MONXG do. Its XFP2M of P1 came back `C N 000000 000000 177752 000000`: A 0 and XEIPN,
the answer to XFP2M with A 0 (`xmsg-first-functions-2026-12-04.md`, MONXA F). MAC gave no diagnostic.
With P1 moved beside the other cells the same case gave `C N 000144 001663 000001 000000`.

MONXM is MONXE with nothing changed but P1 moved beside VX:

| Case | MONXE (P1 at the end) | MONXM (P1 beside VX) |
|---|---|---|
| E XFP2M of the port | 000144 001666 000001 000000 | 000144 001665 000001 000000 |
| F XFRCV XFWAK, XROUT's answer queued | 021666 161610 000002 000132 | 021665 161610 000002 000132 |
| G XFRCV no option, port empty | **000000** 000000 000000 000000 | **000007** 000000 000000 000000 |

So some loads of the far P1 gave 0: those receives were made on port 0 with A 0, and "A 0" was A as
loaded. MONXF and MONXG have the same layout; their receive routine loads P1 the same way. That their
receives too ran on port 0 is the reading that fits every number; their programs were not kept, so it
is not shown for them directly.

## 2. MONXK: a send from P2 to P1 (P1 beside the other cells)

```
A N 000007 000000 000001 000000    XFOPN P1 = 7
B N 000010 000000 000001 000000    XFOPN P2 = 10B
C N 000144 001663 000001 000000    XFP2M P1: system 144B, low word 001663B (random 063B)
D N 161610 000000 000001 000000    XFGET 20B
E N 000275 000004 000001 000000    XFWRI 4 bytes
F N 000001 001663 000001 000010    XFSND AD = magic of P1, X = P2: T 1, A 1, D and X as loaded
G N 000010 001777 000000 000001    XFRCV P2: empty, T 0, A D X as loaded
H N 022050 161610 000001 000004    XFRCV P1: T 1, A 020000B | 10B << 7 | 050B, D the id, X 4
I N 000000 001777 000000 000001    XFRCV A 0: T 0
J N 000000 000000 000001 000000    XFDCT
```

## 3. MONXL: the same with XFWAK, and empty receives

```
A N 000007 000000 000001 000000    XFOPN P1 = 7
B N 000010 000000 000001 000000    XFOPN P2 = 10B
C N 000007 001777 000000 000001    XFRCV P1, empty, fresh port: T 0, A D X as loaded
D N 000144 001651 000001 000000    XFP2M P1
E N 161610 000000 000001 000000    XFGET 20B
F N 000305 000004 000001 000000    XFWRI 4 bytes
G N 000001 001651 000001 000010    XFSND AD = magic of P1, X = P2
H N 022026 161610 000001 000004    XFRCV XFWAK (T 040015B) P1: received
I N 000007 001777 000000 000001    XFRCV P1, empty after the receive: A as loaded
J N 000010 001777 000000 000001    XFRCV P2, empty, a port that has sent: A as loaded
K N 000000 000000 000001 000000    XFDCT
```

## 4. MONXN: XFWAK on an empty port

```
A N 000007 000000 000001 000000    XFOPN P1 = 7
B N 000010 000000 000001 000000    XFOPN P2 = 10B
C N 000007 001777 000000 000001    XFRCV XFWAK P1, empty
D N 000007 001777 000000 000001    the same again
E N 000007 001777 000000 000001    XFRCV P1, no option
F N 000010 001777 000000 000001    XFRCV XFWAK P2, empty
G N 000000 000000 000001 000000    XFDCT
```

## 5. What follows

- XFRCV on an empty port gives T 0 and leaves A, D and X as loaded, with no option and with XFWAK, back
  at once. This settles ndmonlib BUGS M65 (the A 0 of MONXF was the probe's port 0).
- A message from a program's second port to its first arrives on the first and is received with or
  without XFWAK; the A of the receive is the sender port's hashed magic number, as for a message from
  XROUT. MONXG's case L had received on port 0.
- XFSND with no option to a local magic number: T 1, A 1, D and X as loaded (MONXK F, MONXL G; MONXA J
  had X 7, the port, as loaded).
- What the wake-up bit of a port does cannot be seen in the registers of these calls; it stays the
  guide's (COSMOS Programmer Guide appendix A, XMPFRCV).

## 6. MONXO: XFDCT with A, D and X not 0, and what it leaves

```
A N 000007 000000 000001 000000    XFOPN P1 = 7
B N 161610 000000 000001 000000    XFGET 20B
C N 001111 002222 000001 003333    XFDCT, A 1111B D 2222B X 3333B: T 1, A D X as loaded
D N 000007 000000 177752 000000    XFCLS P1: XEIPN, the port is closed
E N 161610 000000 177763 000000    XFREL of the message: T 177763B (XEBFC, -13), A as loaded
F N 000007 000000 000001 000000    XFOPN: port 7 again
G N 177777 000000 177765 000000    XFRHD of -1: XENDM, no current message
H N 001111 002222 000001 003333    XFDCT again: as C
```

XFDCT closes the program's ports and frees its messages. XEBFC is "message is in a queue"
(XMSG-VALUES-L.SYMB); a freed element sits on the free chain. Only this way of freeing was measured.
