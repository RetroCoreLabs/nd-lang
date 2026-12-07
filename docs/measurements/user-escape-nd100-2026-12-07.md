# 300B SetEscapeHandling, ESCAPE into the handler, 301B StopEscapeHandling, from an ND-100 program (2026-12-07)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), a private copy of the lane-2 pack,
`tools/image/lane2-nd100.sh` with the real FMAC-1408D and BRF-LINKER-C01, user SYSTEM on terminal 1.
`RUN_KEYS='\033'` (new in lane2-nd100.sh) typed ESCAPE once the program had been quiet for 3 seconds.

Why: COS-CONN-TO-E02 calls MON 300B with A 5177B (P 131107B in a headless sintranx run), and ndmonlib had no
ND-100 form for it. CONNECT-TO's ESCAPE handling goes through that handler.

## The probe

`tools/image/nd100-probes/EUSLA.MAC`, a background program:

1. A = the address of its handler ESCH (44B), MON 300: prints 300, N (back at P+1) or S (back at P+2), A, and
   the handler's address.
2. Prints W and waits in 1B on terminal 1 (a byte read would be printed as R and its value).
3. At ESCH the registers A, D, T, X, L are kept as the handler gets them and printed after E; then MON 301
   prints 301, N or S, A; then MON 0.

## Result (the console log of the run, every line)

```
@PEUSLA

000300 S 000000 000044
W
E 000004 003777 004214 000044 177777
000301 S 000000

@
```

- 300B: the skip return with A 0.
- ESCAPE while the program waited in 1B: no R line (the 1B did not come back), ESCAPE was not echoed, and the
  program went on at the handler with A 4, D 3777B, T 4214B, X 44B (the handler's address) and L 177777B.
  The program's own registers at the MON 1 were T 1 and A the 127B it had printed, so these are not the
  program's registers. One run only: whether A, D and T are the same in other states (the program computing,
  waiting in another call) is not measured.
- 301B in the handler: the skip return with A 0.

## Not measured

The registers at the handler in other states, 301B outside a handler, a second ESCAPE, the ND-500 form.
