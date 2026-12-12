# ESCAPE typed while a program loops on MON 323B (lane 2, 2026-12-12)

For sintranx BUGS S79. SINTRAN III's 323B (SPLRE) sets bit 5IESC of the caller's terminal datafield word
DFLAG on entry and clears it at the end (ndmonlib `mon_323B_SegmentOverlay.c`, from the NPL source
RP-P2-SEGADM.NPL 071072B / 071043B). The question: what SINTRAN does with an ESCAPE typed during such a
loop - (a) an ordinary byte 33B, or (b) kept and taken as a break when the bit is cleared.

## Set-up

Lane 2 = SINTRAN III VSX/500 L on nd100x, the pack copied per run, user SYSTEM. Probes assembled with the
real FMAC-1408D and linked with BRF-LINKER-C01 by `tools/image/lane2-nd100.sh` ("Brl message: No main
entry" is printed for each; the programs run).

- `tools/image/nd100-probes/ESC.MAC` (PESC): prints `S`, then `LDA KPAR; MON 323; JMP *+1; JMP LOOP` for
  ever. A = a list of six words, each the address of a zero word (MON 323 at 5B, the word after it 6B).
- `tools/image/nd100-probes/ESS.MAC` (PESS): prints `S`, gives MON 323B 3 x 500 times (same list), prints
  `E`, gives MON 1B once on its terminal and prints the byte in octal (6 digits), CR LF, MON 0B.
- `tools/image/lane2-commands/ESCD.cmds`: PESC started, ESCAPE typed 1 s after; if no break, PESC typed
  again (it goes to the buffer), ESCAPE after 2 s, and so on for 3, 5, 8, 12, 20, 30 s.

ESCAPEs and keys are typed with `RUN_KEYS` (each after 3 quiet seconds of console) or the ESC lines of
`lane2-commands.sh`. `ND100X_GUEST_MON_TRACE=1` where it says "traced" (one line per call and answer in
emulator.err).

## Results

| Run | ESCAPEs typed during the 323B loop | Breaks | What was printed |
|-----|------------------------------------|--------|------------------|
| PESC, RUN_KEYS 20 x ESCAPE | the first, about 3 s after `S` | 1 | `S`, `USER BREAK AT       6B`, `@`; the other 19 ESCAPEs at `@` |
| ESCD (PESC) | 8: 1, 2, 3, 5, 8, 12, 20, 30 s apart | 0 | `S` only; no `@` after any of them in 8 s |
| PESS, RUN_KEYS ESCAPE, X | ESCAPE about 3 s after `S`, then X | 1 | `S`, `USER BREAK AT       7B`, `@`, then `X` at `@` |
| PESS traced, RUN_KEYS ESCAPE, X | ESCAPE about 3 s after `S`, then X | 0 | `SE000033`: the loop ended (1510 calls of 323B, 1487 answers in the trace) and MON 1B gave 33B |

So: an ESCAPE typed during such a loop either breaks the program (2 of 11 here; the break is at the word
after MON 323, 6B in PESC, or at 7B, the MON 323 itself, in PESS) or is kept in the input buffer as an
ordinary byte 33B, which the next MON 1B returns after 323B has cleared 5IESC (the traced PESS run). It is
NOT kept as a break for later: in the traced PESS run the loop ran on to its end after the ESCAPE and the
MON 1B returned the byte, with no break. This is (a) of S79.

What decides between break and byte, read from the results only: whether 5IESC is set at the moment the
ESCAPE is typed. GUESS, NOT VALIDATED: the 2 breaks are ESCAPEs that came while the program was between two
323B calls (bit clear); the SINTRAN terminal driver's input routine was not read (no carve of it), so the
moment it looks at 5IESC is known only from these runs: the byte was not turned into a break at the later
MON 1B, so the choice is made before the read.

Speed in the emulator: 20677 calls of 323B in about 120 s in one traced run (PESR, an earlier probe with a
longer loop; the trace slows the run). The 1B classification therefore matters for real programs: most of
the loop's time is inside 323B.

## What this means for ndmonlib and sintranx

- ndmonlib `mon_1B_InByte.c` decides ESCAPE-or-byte when the byte is READ (got == MON_TIN_ESCAPE, from the
  escape state at the read). Lane 2 decides it when the byte is TYPED: an ESCAPE typed with 5IESC set is read
  later as 33B even though escape is enabled again by then. To copy that, the console input layer must mark
  each typed ESCAPE as break or byte when it arrives, from the terminal's 5IESC at that moment.
- In sintranx a host 323B takes no measurable time, so the bit is set only for an instant and nearly every
  ESCAPE arrives with it clear: a break, as on lane 2 when the ESCAPE falls between two calls.

## Files

Work folders (not kept): the runs' transcripts and emulator.err. Probe sources and the commands file are in
`tools/image/` as named above.
