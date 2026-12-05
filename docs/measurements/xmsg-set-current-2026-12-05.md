# XMSG on lane 2: XFSCM, set current message (2026-12-05)

Lane 2: SINTRAN III VSX/500 L with XMSG M00 on nd100x (`tools/image/lane2-nd100.sh`, the real MAC
FMAC-1408D and BRF-LINKER C01 of the pack), a private copy of `ND5000.IMG` per run. Run by Claude for the
owner. Probes `tools/image/nd100-probes/MONXP.MAC`, `MONXQ.MAC`, `MONXR.MAC`. Every call came back at
P+1. Each row: the case letter, N (P+1), then A D T X after the call (octal). MAC gave no diagnostic
for any of the three.

Why: the real `CHAT:PROG` (NDInsight `SINTRAN/XMSG/dist/NDCHAT-INSTALL-2026-09-02.img`) run in sintranx
makes MON 200B XFOPN, XFGET, XFWRI, XFWRI and then XFSCM with T 000010B, A 161610B, D 000001B, X 0,
where ndmonlib stopped it by name (sintranx `src/docs/plan-xmsg.md` 5a, C4).

## 1. What the sources say

- Communication Guide ND-60.134.2 4.3.2.13: `T::XFSCM; PORTNO::D; A::MESAD; *MON 2XMSG` - "Sets the
  specified message as task current. If the port number is >=0, the message is also set as current
  for the specified port."
- XMSG kernel L03 (NDInsight `SINTRAN/XMSG/DOC/COSMOS-RE/ENNS0-Startup-RE-2026-07-23/xmsg-L-binaries/
  XMSG-KERNEL-L03.BPUN`, symbols `xmsg-kernel-l03-symbols-decoded.txt`), MFSCM 124530B, read with
  NDInsight `scripts/nd100_disasm.py`: `JPL I` YCHBA (130162B, check the message; error exits SAA 372,
  363, 371 = -6 XEIBP, -13 XEBFC, -7 XEBNY), then `LDX 53,B; LDA 12,X` and, when that word is
  negative, `SAA 1` and back through XRETL; otherwise `JPL I` YCHPT (131011B, check the port; -29
  XENDP, -22 XEIPN) and `JPL I` YSCMS (131174B), then `SAA 1`. YCHBA ends by storing the message into
  word 6 of the task block (the task's current message) when the owner matches.

## 2. MONXP: the CHAT:PROG shape and the errors

```
A N 000007 000000 000001 000000    XFOPN: port 7 (P1)
B N 161610 000000 000001 000000    XFGET 20B: M1
C N 161613 000000 000001 000000    XFGET 40B: M2
D N 161610 000007 000001 000000    XFSCM A M1 D P1 X 0 (the CHAT:PROG shape): T 1, A D X as loaded
E N 000000 000000 000001 000000    XFMST -1
F N 000000 000000 000001 000000    XFRHD -1
G N 161613 177777 000001 003333    XFSCM A M2 D -1 X 3333B: T 1, X as loaded
H N 000000 000000 000001 000000    XFMST -1
I N 000000 177777 177772 000000    XFSCM A 0 D -1: XEIBP
J N 161610 000077 177752 000000    XFSCM A M1 D 77B (not held): XEIPN
K N 161610 000000 000001 000000    XFSCM A M1 D 0 (the default port): T 1
L N 161611 177777 177772 000000    XFSCM A M1+1 D -1: XEIBP
M N 161613 000000 000001 000000    XFREL M2
N N 161613 177777 177763 000000    XFSCM A M2 (released) D -1: XEBFC
O N 177777 000000 177765 000000    XFMST -1: XENDM
P N 161610 000007 000001 001111    XFSCM A M1 D P1 X 1111B: T 1, A D X as loaded
```

Both buffers had length 0, so E, F and H could not tell which message was current.

## 3. MONXQ and MONXR: which message is current

MONXQ (same layout) left it open too: after XFSCM of M1 (D -1), XFREL of M2 gave no current message.

```
D N 161610 177777 000001 000000    XFSCM A M1 D -1
E N 161613 000000 000001 000000    XFREL M2
F N 177777 000000 177765 000000    XFMST -1: XENDM
```

MONXR gives M1 four bytes first, so XFMST of -1 (X the length) tells M1 from M2. In the first run
the cell KLET was missing from the probe (MAC listed it as undefined, `KLET:U`, with 0 diagnostics),
so case C wrote 4 bytes from another address (A came back 7); the run below is the second, with
KLET in place (C: A 243B, the address of LET). Every other line was the same in both runs, and only
the length is used.

```
A N 000007 000000 000001 000000    XFOPN: P1
B N 161610 000000 000001 000000    XFGET 20B: M1
C N 000243 000004 000001 000000    XFWRI 4 bytes at 0 (into M1)
D N 000000 000000 000001 000004    XFMST -1: X 4 (M1)
E N 161613 000000 000001 000000    XFGET 40B: M2
F N 000000 000000 000001 000000    XFMST -1: X 0 (M2 current)
G N 161610 177777 000001 000000    XFSCM A M1 D -1
H N 000000 000000 000001 000004    XFMST -1: X 4 - M1 is current
I N 161610 000007 000001 000000    XFSCM A M1 D P1
J N 000000 000000 000001 000004    XFMST -1: X 4
K N 161613 000000 000001 000000    XFREL M2 (not the current message)
L N 177777 000000 177765 000000    XFMST -1: XENDM - no current message
M N 000000 000000 000001 000004    XFMST A M1: T 1, A 0, D 0, X 4
```

## 4. Results

- XFSCM gives T 1 and leaves A, D and X as loaded; the message becomes the task's current message
  (MONXR H, J). D -1 and D 0 and D a port the program holds all give T 1.
- A 0 and an id + 1: XEIBP (177772B); a released message: XEBFC (177763B); a port the program does
  not hold: XEIPN (177752B); A D X as loaded each time.
- XFREL of a message that was not current still leaves the task with no current message (MONXQ E F,
  MONXR K L). This fits the carve: YCHBA, which MFREL runs too, makes the message current before it
  is freed.
- XFMST of -1: T 1, A 0, D 0, X the current message's length; with none XENDM, A as loaded.
- Not measured: XFSCM of another program's message (XEBNY by the carve), D 0 with no port open (XENDP
  by the carve), and what reads a port's current message.
