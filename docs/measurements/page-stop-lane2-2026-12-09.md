# Stop on a full page and Ctrl-S on the console (2026-12-09)

Lane 2: SINTRAN III VSX/500 L on nd100x (nd100x commit b880944, no real ND hardware), a private copy of
the lane-2 pack (`ND5000.IMG`, md5 7fa5fbba0c905ca2b828267d0d7e5fd8), user SYSTEM on terminal 1 (the
console). Driven with `tools/image/nd-session.sh` (the console's bytes in `session.log`, BEL kept). The
ND-500 swapper was not started; LIST-FILES does not need it.

Why: in sintranx, LIST-FILES output runs past faster than it can be read. On a real ND terminal at 9600 bps
it could be read along, and SINTRAN III has a terminal setting that stops output after a full page.

## What the manual says

ND-60.128.5 EN SINTRAN III Reference Manual, @TERMINAL-MODE (page 299):

- Format: `@TERMINAL-MODE <capital letters?>,<delay after CR?>,<stop on full page?>,<logout on missing carrier?>`.
  Related monitor call: TERMO (MON 52).
- `<stop on full page?>` YES: "the output stops after 20 lines if there has been no input during that
  period. A "bell" character is then output. Any remaining output continues as soon as a character
  (preferably NULL, SHIFT/CONTROL/P) is typed."
- Rule 2: "When logging in, all parameters are set to NO."

The same manual (page 10, command line editing) marks Ctrl-Q and Ctrl-S as editing keys "not XON/XOFF
terminals"; ND-10.004.01 (MPM 5) says Ctrl-S stops and Ctrl-Q starts print-out "only XON/XOFF terminals".
So XON/XOFF is a property of the terminal's line, not of TERMINAL-MODE.

## Run 1: TERMINAL-MODE,,,YES, then LIST-FILES ,,

Typed: `TERMINAL-MODE,,,YES,` (SINTRAN printed nothing, back at @), then `LIST-FILES ,,`. Then nothing
for 12 s, then one NUL byte, then one more NUL, then ESCAPE.

| Byte offset in session.log | What                                                          |
|----------------------------|---------------------------------------------------------------|
| 944 .. 1818                | the echoed command line and FILE 0 .. FILE 18: 20 line feeds   |
| 1818                       | BEL (007), the last byte; nothing more for 12 s                |
| after the first NUL        | FILE 19 .. FILE 38 (20 line feeds), then BEL at 2752, stops   |
| after the second NUL       | FILE 39 .. FILE 58 (20 line feeds), then BEL at 3692, stops   |
| after ESCAPE               | FILE 59 .. FILE 63 printed, then CR LF and `@`                 |

- The stop comes after 20 line feeds counted from the last input; the RETURN that ended the command line
  is input, and its echoed line feed is the first of the 20.
- At the stop SINTRAN outputs one BEL and nothing else: no prompt, no text.
- One NUL continues for exactly 20 more lines, then BEL again. The NUL is not echoed.
- ESCAPE at the stop: the rest of the output already in the buffer (FILE 59 .. 63) came out, then the
  command ended at @. Whether those 5 lines were all LIST-FILES had written before ESCAPE was not measured.

## Run 2: TERMINAL-MODE,,,NO, then LIST-FILES ,, with Ctrl-S at once

Typed: `TERMINAL-MODE,,,NO,`, then `LIST-FILES ,,` with RETURN and right after it Ctrl-S (023); waited
12 s; then Ctrl-Q (021); then ESCAPE.

- The whole listing (FILE 0 .. FILE 95) came out without a stop and ended at `@`. Ctrl-S did not hold it.
- After that `@` the console shows `%` before Ctrl-Q was typed (offset 8362; the mark after the 12 s was
  8363), so the `%` is SINTRAN's answer to the Ctrl-S that was typed ahead. Ctrl-Q then gave a BEL (8363),
  ESCAPE gave CR LF `@`.
- So on this console (terminal 1 of this pack) Ctrl-S is not XOFF. Ctrl-S was typed about at the same time
  as the listing started; that it was read as type-ahead for the next command, not during the output, is
  what the bytes show, not a measured timing.

## Not measured

- A terminal configured as an XON/XOFF terminal (none on this pack was tried); how SINTRAN sets that up.
- TERMINAL-MODE's four questions asked without answers; the fourth answer (logout on missing carrier).
- Another character than NUL to continue (the manual says any character); whether that character is then
  also read by the program.
- Output from an ND-500 program or an RT program with the page stop on.
