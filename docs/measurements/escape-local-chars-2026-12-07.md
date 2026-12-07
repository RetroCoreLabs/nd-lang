# 230B GetEscLocalChars from an ND-100 program (2026-12-07)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), a private copy of the lane-2 pack,
`tools/image/lane2-nd100.sh` with the real FMAC-1408D and BRF-LINKER-C01, user SYSTEM on terminal 1.

Why: COS-CONN-TO-E02 calls MON 230B (P 131207B in a headless sintranx run, T 1), after it has read its
command line, and ndmonlib had no ND-100 form for it.

## The probe

`tools/image/nd100-probes/ELOCA.MAC`, a background program. For T = 1, 0 and 200B it loads A with 12345B
and does MON 230. Each line is T, N (back at P+1) or S (back at P+2), A after the call and T after the call,
in octal.

## Result

```
PELOCA

000001 N 000033 000001
000000 N 000033 000000
000200 N 000033 000200
```

- Back at P+1 every time. The manual's MAC example (`MON 230; STA CHAR`) has no error return either.
- A is 000033B: left byte 0 (the local character), right byte 33B (ESCAPE). The manual: "Left byte: discon
  char. Right byte: escape char."
- The same answer for T 1, 0 and 200B: a background program gets its own terminal, as the manual says.
- T is left as it was.

## Not measured

Another terminal (a TAD), an RT program, a changed escape or local character, the ND-500 form. The worker is
MGDAE 047072B in 003-S3CP (L07 carve, `MON-CALL-INDEX.md`); it was not read.
