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

## 2. ESCAPE in a 267B wait and in an XMSG wait (probes EUSLB, EUSLC)

Same setup (lane 2, a fresh private copy of the pack for each run, `RUN_KEYS='\033'`). Both probes are EUSLA
with another wait; the wait code sits after the subroutines because JPL reaches 128 words only.

- `tools/image/nd100-probes/EUSLB.MAC`: 300B, prints W, then loads D 6, T 5, X 7 and waits in 267B TimeOut
  with A the address of the list (5670B, 1): 3000 basic units, 60 s. A `T` line would show the 267B coming back.
- `tools/image/nd100-probes/EUSLC.MAC`: 300B, XFOPN (T 12B), prints O and the port, W, then waits in 200B
  XFRCV with XFWTF (T 100015B, D 1777B, X 1) on that empty port.

The console log of the runs:

```
@PEUSLB

000300 S 000000 000031
W
E 000004 000006 004214 000031 177777
000301 S 000000

@
```

```
@PEUSLC

000300 S 000000 000031

O 000010
W
```

- 267B: ESCAPE sent the program to the handler with A 4, D 6 (the D it had loaded, so the program's own
  D), T 4214B, X the handler's address (31B), L 177777B. A, T, X and L are the values of the 1B case. No
  `T` line: the 267B did not come back.
- XFRCV with XFWTF: the ESCAPE typed after 3 quiet seconds and a second one typed 60 s later did nothing.
  The handler was not entered, the XFRCV did not come back, no `@` came; the run was ended by the script.
  (SINTRAN's own console messages about the ND-500 nucleus, which every boot of this pack prints at that
  time, came in between.)

Not measured: the registers while the program computes, what the ESCAPE typed in an XFRCV wait does once a
message arrives, D in the 1B case (the program's D at that MON 1 was not recorded), 310B and 503B.

## 3. ESCAPE in a 310B wait and while computing (probes EUSLD, EUSLE, 2026-12-08)

Same setup, a fresh private copy of the pack for each run, `RUN_KEYS='\033'`. The probes are the LOCAL probes
LOCFD and LOCFF (`local-function-2026-12-07.md`) with 300B in place of 276B and 301B in place of 277B:
`tools/image/nd100-probes/EUSLD.MAC` waits in 310B In8AndFlag (T 1, D 6, X 7 loaded),
`tools/image/nd100-probes/EUSLE.MAC` loads A 3, D 6, T 5, X 7 and jumps to itself. The console logs:

```
@PEUSLD

000300 S 000000 000031
W
E 000004 000006 004214 000031 177777
000301 S 000000
```

```
@PEUSLE

000300 S 000000 000031
W
E 000004 000006 004214 000031 177777
000301 S 000000
```

- Both: on at the handler with A 4, D 6 (the program's own), T 4214B, X 31B, L 177777B - the registers of the 1B
  and 267B cases. The 310B did not come back.
- D in the 1B case (EUSLA's 3777B): the program's own. LOCFC and LOCFG, which never load D, show the same 3777B
  at the LOCAL handler, and every probe that loaded D 6 got D 6.

Not measured: 503B (an ND-500 call), an ESCAPE in 310B after bytes were read in the same call, a second ESCAPE
in the handler, ESCAPE while computing with no handler on.
