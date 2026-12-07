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

## ELOCB: 227B SetEscLocalChars (2026-12-08)

Why: COS-CONN-TO-E02 calls MON 227B at its end (sintranx, P 131223B, T 1, A 000033B) and ndmonlib had no
ND-100 form for it. `tools/image/nd100-probes/ELOCB.MAC`, a background program of SYSTEM on terminal 1, lane 2
(the nd-lang session, a fresh private copy of the pack). For A = 000033B, 000433B, 000033B: T 1, MON 227; then
230B (T 1, A 12345B). Each line: the call, A as loaded (227B only), N (back at P+1) or S, A and T after it.

```
000227 000033 N 000033 000001
000230 N 000033 000001
000227 000433 N 000433 000001
000230 N 000433 000001
000227 000033 N 000033 000001
000230 N 000033 000001
```

- 227B: back at P+1, A and T as loaded.
- 230B gives what 227B set: local character 1 in the left byte after A 433B, 0 again after A 33B.
- Not measured: an escape character other than 33B; whether the new local character then works as the LOCAL key.
