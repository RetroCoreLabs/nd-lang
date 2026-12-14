# XMSG on lane 2: a letter sent with XFROU alone (2026-12-05)

Corrected 2026-12-14: the letter does come back XRUNN. The XFRCV here does not wait and ran before
XROUT had answered. See `xmsg-round5-lane2-2026-12-14.md` section 5 (probe MXRO).

Lane 2: SINTRAN III VSX/500 L with XMSG M00 on nd100x (`tools/image/lane2-nd100.sh`, the real MAC
FMAC-1408D and BRF-LINKER C01 of the pack), a private copy of `ND5000.IMG`. Run by Claude for the
owner. Probe `tools/image/nd100-probes/MONXS.MAC`; MAC gave no diagnostic and no undefined symbol.
Each row: the case letter, N (P+1), then A D T X after the call (octal).

Why: the real `CHAT:PROG` (NDInsight `SINTRAN/XMSG/dist/NDCHAT-INSTALL-2026-09-02.img`), run in
sintranx after XFSCM was built, stops at its next call: XFSND with T 002014B (XFROU alone, no XFSEC,
no XFRRO), A 0, D 0, X 1, its letter to XROUT. Lane 2 had measured only the form NOTIS-DS-NO-D04 uses,
T 023014B (`xmsg-xroute-letter-2026-12-04.md`: the letter to an unknown name comes back as XRUNN).

The letter is CHAT:PROG's own 36 bytes, as its sintranx MON-LOG shows them: serial 173B, service 101B
(XSLET), length 8, parameter -1 `*CHAT`, then parameter 1 `SYSTEM` and parameter 0 (14 bytes)
`LOBBY|B02-1340`. Nobody holds `*CHAT` on lane 2.

```
A N 000007 000000 000001 000000    XFOPN: P1 7
B N 161610 000000 000001 000000    XFGET 310B: M1
C N 000330 000044 000001 000000    XFWRI the 44B bytes at 0
D N 161610 000007 000001 000000    XFSCM A M1 D P1 X 0 (as CHAT:PROG)
E N 000001 000000 000001 000007    XFSND T 002014B A 0 D 0 X P1: T 1, A 1, D X as loaded
F N 000007 000000 000000 000000    XFRCV A P1: T 0, empty
G N 177777 000000 177765 000000    XFRHD -1: XENDM, no current message
H N 000352 000044 177765 000000    XFREA 44B bytes: XENDM
I N 000007 000000 000000 000000    XFRCV A P1 again: T 0, empty
J N 177777 000000 177765 000000    XFMST -1: XENDM
```

## Results

- XFSND with XFROU alone, A 0: T 1, A 1, D and X as loaded, the same register answer as the secure
  form T 023014B.
- The letter to a name nobody holds does not come back: two receives on the sending port find it
  empty (F, I), where the secure form's letter came back as XRUNN by the next call. That fits the
  Communication Guide ND-60.134.2 4.3.2.8: XFSEC is the option that returns an undelivered message.
- After the send the task has no current message (G, H, J).
- Not measured: what happens to the message inside XMSG (freed or kept; the buffer count was not
  read), and the answer when a program holds the name.
