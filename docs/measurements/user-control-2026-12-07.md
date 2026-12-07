# 260B UserControl from an ND-100 program (2026-12-07)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), a private copy of the lane-2 pack,
`tools/image/lane2-nd100.sh` with the real FMAC-1408D and BRF-LINKER-C01, user SYSTEM on terminal 1.

Why: COS-CONN-TO-E02 calls MON 260B right after it has printed "CONNECTION ESTABLISHED" (P 131256B in a
headless sintranx run, T 1, A 156B). The manual names the call only ("Set user control of a device"), and
ndmonlib had no handler for it.

## How CONNECT-TO calls it

Disassembly of NDInsight `SINTRAN/XMSG/COS-CONN-TO-E02.PROG` (bank 1 from 0):

```
131254  050606  LDT ,B -172     % the first parameter: the device
131255  044607  LDA ,B -171     % the second parameter
131256  153260  MON 260
131257  124001  JMP 1           % P+1 and P+2 go on the same way
131260  135002  JPL I 2
```

## The probe

`tools/image/nd100-probes/USCNA.MAC`, a background program. T is 1 each time; A is 156B, 0, 156B. Each line is
the A given, N (back at P+1) or S (back at P+2), A after the call and T after the call, in octal.

## Result (the console log of the run)

```
@PUSCNA

000156 N 000240 000001
000000 N 000240 000001
000156 N 000240 000001
```

Back at P+1 with A 240B (ILLEGAL DEVICE TYPE) each time; T as it was. On lane 2 CONNECT-TO therefore gets 240B
here too, and goes on.

## Not measured

What the call does on a device where it does not fail, any other T, an RT program, the ND-500 form.
