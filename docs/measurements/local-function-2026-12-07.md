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

## LOCFB: the LOCAL character into the 276B handler (2026-12-08)

Why: COS-CONN-TO-E02 leaves a remote session when the local character is typed (lane 2,
`tad-login-lane2-2026-12-07.md`: `<NUL, the local character>` then `-- DISCONNECTED FROM: LANE2 --`); its main
loop waits in 267B TimeOut with a 276B handler on. `tools/image/nd100-probes/LOCFB.MAC` is EUSLB (the ESCAPE
into a 300B handler from a 267B wait) with 276B in place of 300B and 277B in place of 301B. Run with
`RUN_KEYS='\000'` (one NUL byte, terminal 1's local character) on a fresh private copy of the pack. The console:

```
@PLOCFB

000276 S 000000 000031
W
E 000004 000006 004214 000031 177777
000277 S 000000
```

- 276B: skip return, A 0; the handler at 31B.
- The NUL typed during the 267B wait (D 6, T 5, X 7 loaded): the program went on at the handler with A 4,
  D 6 (its own), T 4214B, X 31B (the handler's address), L 177777B - the same registers as ESCAPE into a 300B
  handler (EUSLB). The 267B did not come back.
- Not measured: the LOCAL character read by 1B with the handler on, or typed in any other wait.
