# 306B GetTerminalMode from an ND-100 program (2026-12-07)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), a private copy of the lane-2 pack,
`tools/image/lane2-nd100.sh` with the real FMAC-1408D and BRF-LINKER-C01, user SYSTEM on terminal 1.

Why: COS-CONN-TO-E02 calls MON 306B with T 1 (P 131173B in a headless sintranx run), and ndmonlib had no
ND-100 form for it.

## The probe

`tools/image/nd100-probes/GTMOA.MAC`, a background program, with terminal 1's modes as the log-in left them.
For T = 1, 0, 200B and 777B it loads A with 12345B and does MON 306. Each line is T, N (back at P+1) or S (back
at P+2), A after the call and T after the call, in octal.

## Result (the console log of the run)

```
@PGTMOA

000001 S 000010 000001
000000 N 000033 000000
000200 N 000240 000200
000777 N 000033 000777
```

- T 1: the skip return with A 10B, the mode bits of terminal 1 (bit 3; the manual: "modes 8-15").
- T 0 and 777B: back at P+1 with 33B. T 200B (the line printer): back at P+1 with 240B.
- T is left as it was.

## Not measured

Another terminal (a TAD), an RT program, other modes set before the call, the ND-500 form.
