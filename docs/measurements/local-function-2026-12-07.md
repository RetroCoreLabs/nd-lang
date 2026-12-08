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

## LOCFC to LOCFG: the LOCAL character in the other waits and while computing (2026-12-08)

Why: the last open item of sintranx's Phase 1 - COS-CONN-TO-E02 runs with a 276B handler on, and ndmonlib stopped
by name for the LOCAL character anywhere but a 267B wait. Five probes, each LOCFB with another wait (written by
the same generator, so the start, the handler and the subroutines are LOCFB's), each run on its own fresh private
copy of the pack with `RUN_KEYS='\000'` (LOCFD: `'\000|\r'`). The lines are the console log of each run
(`session.log` of the session; the transcript keeps only the part after the last key).

| Probe | The wait | Registers loaded before it |
|---|---|---|
| `LOCFC.MAC` | 1B InByte, T 1, in a loop (a byte read prints R and its value, the error return F and A) | none |
| `LOCFD.MAC` | 310B In8AndFlag, T 1 (back: T A D T X; error return: F A) | D 6, X 7 |
| `LOCFE.MAC` | 200B XFRCV with XFWTF on an empty port (EUSLC's wait) | as EUSLC |
| `LOCFF.MAC` | none: a jump to itself (the program computes) | A 3, D 6, T 5, X 7 |
| `LOCFG.MAC` | 313B InBufferState, T 1, in a loop until A is not 0 (then B A X, and one 1B read) | none |

```
@PLOCFC

000276 S 000000 000031
W
E 000004 003777 004214 000031 177777
000277 S 000000
```

```
@PLOCFD

000276 S 000000 000031
W
E 000004 000006 004214 000031 177777
000277 S 000000

@
```

```
@PLOCFF

000276 S 000000 000031
W
E 000004 000006 004214 000031 177777
000277 S 000000
```

```
@PLOCFG

000276 S 000000 000031
W
E 000004 003777 004214 000031 177777
000277 S 000000
```

```
@PLOCFE

000276 S 000000 000031

O 000007
W
```

- 1B (LOCFC), 310B (LOCFD), the 313B loop (LOCFG) and computing (LOCFF): the program went on at the handler with
  A 4, T 4214B, X 31B (the handler's address), L 177777B and its own D: 6 where it had loaded D 6, 3777B where it
  had loaded nothing (LOCFC and LOCFG). The same registers as LOCFB (267B) and as ESCAPE into a 300B handler.
  No R, T, F or B line: the call did not come back, and 313B never counted the character (it never reached the
  input buffer). In LOCFD the RETURN typed 3 s after the NUL went to the `@` after the program had ended.
- XFRCV (LOCFE): nothing in 60 s - no E line, no `@`; the ESCAPE the script then typed did nothing either (the run
  was ended by the script). The same as ESCAPE in EUSLC. SINTRAN's own messages about the ND-500 nucleus, which
  every boot of this pack prints at about that time, came in between.
- A first LOCFG had a wrong loop test and went on to its 1B read at once (`B 000000 000000`); the LOCAL character
  then reached the handler from the 1B wait. The rerun above is the corrected probe.

Not measured: 503B (an ND-500 call: its lane-2 probes are PLANC-500 programs, and the ND-500 form of 276B is not
built); a terminal other than 1 (the lane-2 scripts type on the console only); what the character typed in an
XFRCV wait does once a message comes.
