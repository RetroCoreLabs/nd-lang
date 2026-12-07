# 332B TerminalLineInfo from an ND-100 program (2026-12-07)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), a private copy of the lane-2 pack,
`tools/image/lane2-nd100.sh` with the real FMAC-1408D and BRF-LINKER-C01, user SYSTEM on terminal 1.

Why: COS-CONN-TO-E02 calls MON 332B with A 1 and T 1 (P 130646B in a headless sintranx run), after 312B
CheckMonCall of 332B, and ndmonlib had no ND-100 form for it.

## The probe

`tools/image/nd100-probes/TLINA.MAC`, a background program. T is 1 each time; A, the function code, is 1, 2,
0, 2, 3 in that order (manual: 0 disable and 1 enable continue after errors, 2 get line information). Each
line is the function, N (back at P+1) or S (back at P+2), A after the call and T after the call, in octal.

## Result

```
PTLINA

000001 S 000000 000001
000002 S 000000 000001
000000 S 000000 000001
000002 S 000000 000001
000003 N 000201 000001
```

- Functions 0, 1 and 2: the skip return with A 0. The line information (function 2) is 0 both with continue
  after errors on and with it off.
- Function 3: back at P+1 with A 201B.
- T is left as it was.

## Not measured

What continue after errors changes, function codes above 3 or negative, a device or terminal other than 1, an
RT program, the ND-500 form.
