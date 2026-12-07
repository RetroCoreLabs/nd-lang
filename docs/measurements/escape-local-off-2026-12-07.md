# 303B OffEscLocalFunction and 302B OnEscLocalFunction from an ND-100 program (2026-12-07)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), a private copy of the lane-2 pack,
`tools/image/lane2-nd100.sh` with the real FMAC-1408D and BRF-LINKER-C01, user SYSTEM on terminal 1.

Why: COS-CONN-TO-E02 calls MON 303B at its start (P 131041B in a headless sintranx run), and ndmonlib had
no ND-100 form for it.

## The probe

`tools/image/nd100-probes/ELOFA.MAC`, a background program. Before each call A is loaded with 12345B, so a
call that leaves A shows 012345. Each line is the call, N (back at P+1, the error return) or S (back at P+2,
the skip return), and A in octal. The order is 303B, 303B, 302B, 302B.

## Result

```
PELOFA

000303 S 000000
000303 S 000000
000302 S 000000
000302 S 000000

@
```

- 303B: the skip return with A 0, also the second time in a row.
- 302B: the skip return with A 0, after the 303B and again when already on.

## What the NPL source says (not measured here)

`SINTRAN/NPL-SOURCE/NPL/RP-P2-MONCALLS.NPL` (NDInsight), ELON/ELOFF: 303B sets FLAGB 5ESCLOFF of the
terminal datafield; with no terminal it gives 33B, and 240B for a device that is not a terminal. 302B clears
the bit and carries out an ESCAPE (5WESC) or LOCAL (5WLOC) that was typed while it was set. None of these
cases, and no ESCAPE typed between 303B and 302B, was measured.
