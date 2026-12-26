# TERMINAL-MODE - capital letters, delay after CR, stop on a full page (command)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Source of the real results:** lane 2, nd-lang `docs/measurements/page-stop-lane2-2026-12-09.md`; the code is
ndmonlib `src/support/mon_terminal_state.c` (ndmonlib BUGS M96). The manual test is test 128.

**What it does:** sets three terminal modes. Its questions, when typed with no parameters, are
`CAPITAL LETTERS?`, `DELAY AFTER CR?` and `STOP ON FULL PAGE?`; `TERMINAL-MODE,,,YES` sets the third only. What a log-in
resets is not settled: ndmonlib BUGS M96 cites ND-60.128.5 page 299 for all modes to NO, while the ndmonlib
log-in code clears only the stop on a full page. On real SINTRAN III (boot 201, row DOCTM1) a new log-in sets the stop
on a full page back to NO: before it, `LIST-FILES ,,TERMINAL` stopped with a BEL after 20 lines; after it, the same
listing ran to the end with no BEL. For capital letters that boot says nothing: `who-is-on` typed in small letters
came back as `WHO-IS-ON` both before and after the new log-in, and there was no run with the mode set to NO, so it is
not known whether SINTRAN shows capitals anyway. Delay after CR is not measured.

## Stop on a full page

After 20 line feeds since the last typed key the terminal gets one BEL and the output waits. Any typed key starts
the next 20 lines; a NUL is thrown away and does not reach the program.

| In sintranx (build m19) | Result |
|---|---|
| `LIST-FILES ,,TERMINAL` | stops after 20 lines with BEL; the NUL key, a space or another key gives the next 20 |
| `HELP` (RETURN at `COMMAND:`, `TERMINAL` at `OUTPUT FILE:`) | stops the same way; the first page ends at `RT:       SET` |
| a program (FIL-EXTR-2232B copying a file) | stops the same way; ESCAPE at a stop ends it: `USER BREAK AT 51575B`, `@` |
| `TERMINAL-MODE,,,NO`, then `LIST-FILES ,,TERMINAL` | all 221 lines, no stop |

## Open (ndmonlib BUGS M96)

- ESCAPE at a stop inside a command (LIST-FILES, HELP) does not end the command in sintranx; it gives the next 20
  lines. Real SINTRAN III printed 5 more lines and then `@`.
- A key typed at a stop stays as input, on real SINTRAN III too (boot 193, row DOCPS1, base8): the W typed at
  the first stop and the 12 spaces typed at the later stops came back at the next prompt as
  `@W            HO-IS-ON` (answered `AMBIGUOUS COMMAND`). Real SINTRAN III also stopped after 20 line feeds each
  time, 6 BELs in that listing. sintranx keeps typed keys in the same way; whether it keeps the spaces exactly
  so was not run.
- A NUL cannot be sent as text through the sintranx MCP send tool (it ends the text); the NUL key works. The core
  lane is adding a bytes field.
- Form feed: built as the driver code says; not measured.
