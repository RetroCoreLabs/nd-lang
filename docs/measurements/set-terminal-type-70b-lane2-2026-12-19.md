# SET-TERMINAL-TYPE and GET-TERMINAL-TYPE through 70B, on lane 2 (2026-12-19)

Who and where: MON lane 2, for sintranx BUGS S116 (lane B). The User Environment installer UE-INSTALL-C01 asks for a
terminal type when MON 16B GetTerminalType gives 0, and with the answer 53 gives MON 70B CallCommand
`SET-TERMINAL-TYPE,,53`; ndmonlib stopped there by name. Lane 2 = SINTRAN III VSX/500 L on nd100x with its ND-5000, a
private copy of the lane-2 pack (`ND5000.IMG`), user SYSTEM on terminal 1. The probe
`tools/image/nd100-probes/MSTT.MAC` (assembled by FMAC-1408D, linked by BRF-LINKER-C01 with
`tools/image/lane2-nd100.sh`) gives each text to 70B with D T X 1 2 3 and prints the case, what SINTRAN printed, N
(P+1) or S (skip), and A D T X after the call.

## 1. The run

```
000001:
TERMINAL TYPE:       0 N 000043 000001 000002 000003
000002: N 000056 000001 000002 000003
000003:
TERMINAL TYPE:      53 N 000072 000001 000002 000003
000004: N 000105 000001 000002 000003
000005:
TERMINAL TYPE:       0 N 000121 000001 000002 000003
000006: N 000134 000001 000002 000003
```

| Case | Text | Printed | Return |
|---|---|---|---|
| 01 | `GET-TERMINAL-TYPE,` | CR LF, `TERMINAL TYPE:       0` (no CR LF after it) | P+1 |
| 02 | `SET-TERMINAL-TYPE,,53` | nothing | P+1 |
| 03 | `GET-TERMINAL-TYPE,` | CR LF, `TERMINAL TYPE:      53` | P+1 |
| 04 | `SET-TERMINAL-TYPE ,,7` | nothing | P+1 |
| 05 | `GET-TERMINAL-TYPE,` | CR LF, `TERMINAL TYPE:       0` | P+1 |
| 06 | `SET-TERMINAL-TYPE,,0` | nothing | P+1 |

D T X came back as they were given. A came back as the text's address (the probe's text labels, so not changed by
the call; inference from the values, not checked against the listing).

So from a program SET-TERMINAL-TYPE sets the own terminal as at the @ prompt, with the same reading of the line
(`,,53` is 53, ` ,,7` is 0: `set-terminal-type-forms-2026-12-09.md`), and prints nothing where the prompt prints an
empty line. GET-TERMINAL-TYPE prints its line with CR LF before it and none after.

## 2. The 0 that makes the installer ask

On the lane-2 pack, terminal 1's type before anything set it is 0 (case 01 here, and 16B in
`execution-info-kinds-lane2-2026-12-19.md` section 1). On the User Environment pack it was 020040B, set by UE's log-in
program with MON 17B (same page, section 2). So the installer asking "Terminal type:" when nothing set the type is
what SINTRAN does too; sintranx's 0 is right there.

## 3. Built

ndmonlib: SET-TERMINAL-TYPE and GET-TERMINAL-TYPE have a 70B door for an ND-100 program, own terminal only, for the
measured forms. Not measured, so stopped by name: a terminal number, another form of the line, a type that is not a
decimal number, the ND-500 door.
