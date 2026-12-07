# 277B DisableLocal and 276B EnableLocal from an ND-100 program (2026-12-07)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), a private copy of the lane-2 pack,
`tools/image/lane2-nd100.sh` with the real FMAC-1408D and BRF-LINKER-C01, user SYSTEM on terminal 1.

Why: COS-CONN-TO-E02 calls MON 277B (P 131052B in a headless sintranx run), and ndmonlib had no ND-100 form
for it or for 276B.

## The probe

`tools/image/nd100-probes/LOCFA.MAC`, a background program. Before 277B A is 12345B; 276B gets in A the
address of a local handler (never reached). Each line is the call, N (back at P+1) or S (back at P+2), and A
in octal. The order is 277B, 276B, 276B, 277B, 277B.

## Result (the console log of the run)

```
@PLOCFA

000277 S 000000
000276 S 000000
000276 S 000000
000277 S 000000
000277 S 000000
```

Every call: the skip return with A 0, with and without a 276B before, twice in a row too.

## What the NPL source says (not measured here)

`SINTRAN/NPL-SOURCE/NPL/RP-P2-MONCALLS.NPL` (NDInsight), ELOFU/DLOFU: 276B stores A in LUSADD and sets FLAGB
5LCHAR; 277B clears 5LCHAR and 5WLOC. With no terminal both give 33B; with a device that is not a terminal,
240B. A LOCAL key reaching the handler was not measured: terminal 1 on this pack has local character 0
(230B, `escape-local-chars-2026-12-07.md`).
