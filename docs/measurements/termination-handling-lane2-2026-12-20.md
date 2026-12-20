# Termination handling and device 2 on lane 2 (2026-12-20)

MON lane 2. Lane 2 is SINTRAN III VSX/500 L on nd100x with ND-5000, a private copy of the lane-2 pack, logged in as
SYSTEM on terminal 1. For sintranx BUGS S119 (the UE installer's MODE job gives
`@DEFINE-TERMINATION-HANDLING,B,UE-INSTALL-C ?/CONT` and `@ENABLE-TERMINATION-HANDLING,B,,,`) and P2-3/P2-6
(p2-3-to-p2-7-lane2-2026-12-20.md).

Programs: `tools/image/nd100-probes/MWTI.MAC` (waits in 1B for a key), `MB8B.MAC` (the seven 206B cases),
`DEV2U.MAC`. Command files: `tools/image/lane2-commands/TRM1.cmds` (first try: the OUTPUT FILE: question of
LIST-TERMINATION-HANDLING took the next line, so most of its lines say little) and `TRM2.cmds`.
Bytes below are from session.log.

## 1. DEFINE-TERMINATION-HANDLING and NEXT-TERMINATION-COMMAND (TRM2)

After the echo of each line:

| Line | Printed | Defined after it |
|---|---|---|
| `DEFINE-TERMINATION-HANDLING` | `RT OR BACKGROUND? ` | - |
| answer `DEFINE-TERMINATION-HANDLING B` (not RT or background) | CR LF | nothing |
| `DEFINE-TERMINATION-HANDLING B,` | CR LF | nothing |
| `DEFINE-TERMINATION-HANDLING XYZ,LIST-FILES HELLO` | CR LF | nothing |
| `DEFINE-TERMINATION-HANDLING,B,LIST-FILES HELLO` | CR LF | `LIST-FILES HELLO` |
| `NEXT-TERMINATION-COMMAND LIST-FILES TEST` | CR LF | both lines, in order |
| `DEFINE-TERMINATION-HANDLING,B,UE-INSTALL-C ?/CONT` | CR LF | `UE-INSTALL-C ?/CONT` alone |
| `DEFINE-TERMINATION-HANDLING RT,` | CR LF | RT: nothing |
| `DEFINE-TERMINATION-HANDLING RT,HELLO` | CR LF `ILLEGAL PARAMETER` CR LF CR LF | RT: nothing |

The command string is the rest of the line, spaces and `?` included.

## 2. LIST-TERMINATION-HANDLING at the prompt

`LIST-TERMINATION-HANDLING B` asks `OUTPUT FILE: `. An empty answer prints:

- with nothing defined: CR LF CR LF `NO TERMINATION DEFINED!` CR LF CR LF;
- with commands defined: CR LF CR LF, then each command and CR LF (nothing after the last line).

`LIST-TERMINATION-HANDLING RT` with B commands defined: `NO TERMINATION DEFINED!`, as above.

## 3. ENABLE-TERMINATION-HANDLING

- With nothing defined, `ENABLE-TERMINATION-HANDLING,B,,,` printed CR LF CR LF `NO TERMINATION DEFINED!` CR LF CR LF,
  as `B,,U` and `B,,F` do.
- With commands defined:
  - `,B,,,` and `B,,` printed CR LF `USER-BREAK TERMINATION ENABLED` CR LF CR LF `FATAL-ERROR TERMINATION ENABLED`
    CR LF CR LF;
  - `B,,U` printed only the USER-BREAK line, `B,,F` only the FATAL-ERROR line (each with CR LF before and CR LF CR
    LF after).
- DISABLE-TERMINATION-HANDLING with commands defined was not measured. In TRM2 its line was taken as an answer
  instead.

## 4. MON 206B after DEFINE (PMB8B in TRM2)

A after each case, all back at P+1, D T X as loaded (22B 33B 44B):

| Case | EnDisFlag, Flag | Nothing defined (TRM1, monb8-2026-12-14.md) | Defined |
|---|---|---|---|
| 01 | 1, 1 | 174B | 0 |
| 02 | 1, 2 | 174B | 0 |
| 03 | 1, 0 | 174B | 174B |
| 04 | 0, 0 | 174B | 174B |
| 05 | 0, 1 | 174B | 0 |
| 06 | 0, 2 | 174B | 0 |
| 07 | 1, 3 | 174B | 0 |

The same table came again after `DISABLE-TERMINATION-HANDLING B,` had been taken as an answer, so the definition
was still there.

## 5. What a user break does with handling on

ESCAPE in PMWTI (waiting in 1B), with LIST-FILES HELLO and LIST-FILES TEST defined and user break enabled:

```
@PMWTI CR LF
CR LF
USER BREAK AT       1BOUTPUT FILE: 
```

There is no CR LF after `1B`. The first command ran at once without being printed (its `OUTPUT FILE: ` question),
and after it the second one. The same happened at the next program's ESCAPE. But PMB8B case 07 had turned both
flags on again before that, so whether one run turns the flag off is not known.

The flags stayed set after PMB8B ended: they belong to the terminal, not to the program.

Not measured: a fatal error (the F flag); the commands in a MODE job (the installer's case); a user other than
SYSTEM; DISABLE with commands defined; 70B forms with commands defined.

## 6. Device 2 from an ordinary program (DEV2U)

PDEV2U at the @ prompt, SYSTEM on terminal 1, no SET-ERROR-DEVICE: 2B of E and F to device 2 printed `EF` on the
terminal. Both took the skip return with A kept (`S 000105 S 000106`). This matches lane B's P2-3/P2-6 reading.
ndmonlib already did this for a program on terminal 1 (test test_sessions DEV2U, passing without a code change).
From a terminal other than 1, ndmonlib sends device 2 to terminal 1, the console (measured as M55,
ndmonlib 56c6105). A sintranx terminal window is a terminal other than 1. So where lane B's bytes went depends on
which terminal its program ran on. That terminal was not checked here: NOT VALIDATED.

## 7. When the commands run: the end of a MODE job (TRM3, TRM4, probe MTRX)

The question from the UE installer (sintranx S119): it runs a MODE file holding only the DEFINE and ENABLE lines
through 70B, then ends with MON 0B. `tools/image/lane2-commands/MTRX.MODE` holds the same two lines with DATCL as
the command: `@DEFINE-TERMINATION-HANDLING,B,DATCL` and `@ENABLE-TERMINATION-HANDLING,B,,,`.

TRM4: program PMTRX (probe MTRX) gives 70B `MODE (SYSTEM)MTRX:MODE,"MTRX-O:SYMB"`, prints `E` and ends with MON 0:

```
@PMTRX CR LF
CR LF
000001: 09.34.40     16 DECEMBER   1988 CR LF
@
```

- The program's text after `000001:` went into the job's output file, not to the terminal. MTRX-O:SYMB starts
  with ` N 000016 000001 000002 000003`, CR LF, `E`, CR LF. So 70B came back (P+1); the 16B in A was not read
  further. After that comes the job's echo of both lines and their output.
- After the job's last line, DATCL ran on the terminal: the time came straight after `000001: `.
- Next in TRM4, PMWTI was ended normally with a key (its MON 0). Nothing ran: `X` was echoed, then `@`.
- Then ESCAPE in PMWTI gave `USER BREAK AT       1B 09.35.04 ...`: DATCL ran again.

TRM3, MODE at the @ prompt with the same file:
- `MODE MTRX:MODE,"MTRX-P:SYMB"` and again to MTRX-Q: each time, the time on the terminal straight after the echo
  of the MODE line.
- `MODE MTRX:MODE,TERMINAL`: the job's lines and output, then CR LF (the job's end), then the time.
- `DISABLE-TERMINATION-HANDLING B,` with a command defined asked `USER-BREAK OR FATAL-ERROR? `. The next line,
  taken as the answer, gave `ILLEGAL PARAMETER` CR LF.

So at the end of a MODE job that read its file to the end, with both flags on, the commands run on the terminal.
Not measured: a job's end with one flag on; whether running them turns a flag off; a job that is aborted.
