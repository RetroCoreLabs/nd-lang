# MON 400B ErrorReturn in ND-500 Monitor macros (2026-12-12)

Lane 2: SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, a private copy of the lane-2 pack
(`tools/image/lane2-commands.sh`, user SYSTEM). No real ND hardware was used. Claude ran it in WSL.

For ndmonlib BUGS M31: the manual (ND-60.136.04 section 8.4.2) says 400B raises an error flag that the macro
subcommands IF-ERROR-MACRO-STOP and IF-ERROR-FULL-STOP test, and its error message list says CURRENT MACRO ABORTED
when a program ends with 400B.

- Programs: `tools/image/nd500-probes/G400.PLNC` (prints BEFORE, then 400B) and `GTPB.PLNC` (ends normally, prints
  `END`), built by `lane2-probes.sh` and put on SYSTEM as :DOM.
- Commands: `tools/image/lane2-commands/MAC4.cmds` and `MAC5.cmds` (`ND-500`, then temporary macros made with
  DEFINE-MACRO and run with EXECUTE-MACRO). The Monitor's prompt is `ND-5000:`; a macro line is echoed after `N500:`.

## What was printed (MAC5)

| Macro | Lines | Printed |
|---|---|---|
| MA | G400, GTPB | `BEFORE`, then GTPB ran (`END`), back at `ND-5000:` |
| MB | GTPB, GTPB | both ran |
| MC | G400, IF-ERROR-MACRO-STOP, GTPB | `BEFORE`; `IF-ERROR-MACRO-STOP` answered `TOO LONG PARAMETER`; GTPB ran |
| MD | GTPB, IF-ERROR-MACRO-STOP, GTPB | the same `TOO LONG PARAMETER`; GTPB ran |

G400 typed at `ND-5000:` printed `BEFORE` and came back to the prompt with nothing more.

MAC4 (the same with LIST-MACRO as the marker, IF-ERROR-FULL-STOP and a macro calling a macro): IF-ERROR-MACRO-STOP
and IF-ERROR-FULL-STOP both answered `TOO LONG PARAMETER`; LIST-MACRO inside a macro printed `Macro names:` and
then `MACRO(ES) ABORTED`, after G400 and after GTPB alike, so that abort came from LIST-MACRO, not from 400B.

## What it shows

- After 400B the program ends and **the macro goes on** with its next line: no `CURRENT MACRO ABORTED`, nothing
  printed for the 400B, in a macro or at the prompt.
- This ND-5000 Monitor does not take `IF-ERROR-MACRO-STOP` or `IF-ERROR-FULL-STOP` as written in the manual: it
  answers `TOO LONG PARAMETER` whether the program before ended with 400B or normally, and goes on. So no command
  showed the flag, and no error code was seen anywhere.
- Not tried: the subcommands in a permanent macro (a :MACR file), shorter spellings, and whether the ND-5000
  Monitor has another name for them (its HELP list was not read).
