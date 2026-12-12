# XMSG-COMMAND: system names, routes and LIST-SYSTEMS, on lane 2 and in sintranx (2026-12-09)

Why: the owner's order of 2026-12-09, "list-systems and connect-to need to have xmsg-command first to set
up the remote host names and routing info". On real SINTRAN III the XMSG system names and routes are set
by the program XMSG-COMMAND (product 210373M), normally from a start-up mode file (COSMOS Operator Guide
ND-30.025.02 section 2.5, example 1, `XMSG-START:MODE`).

What was run, by an AI session for the owner; no real ND hardware:

- lane 2: SINTRAN III VSX/500 L on nd100x, system number 100, a private copy of the base pack
  (`ND5000.IMG`, only read), logged in as SYSTEM, `SET-AVAILABLE`, the pack's own XMSG-COMMAND
  (`XMSG command program (210373M) of 88.08.18`, kernel Release M). Three runs of
  `tools/image/lane2-commands.sh` with `ND100X_GUEST_MON_TRACE=1` (runs 2 and 3 with the test root's
  `COS-CONN-TO-E02:PROG` put on the pack), and one ND-100 probe, MONLA, with `tools/image/lane2-nd100.sh`
  (0 diagnostics). The probe source was a scratch file and is not kept; what it did is in section 3.
- sintranx: master 9b8020f built with the ndmonlib working tree, headless on a copy of the test root,
  XMSG system number 900 (the named setting), name SINTRANX.

## 1. XMSG-COMMAND in sintranx before the changes

The real XMSG-COMMAND (the test root's `SYSTEM/XMSG-COMMAND.PROG`) starts, prints its banner and the
`X-C:` prompt. `DEFINE-LOCAL-SYSTEM 900` printed the privilege warning, then stopped:
`200B XMSGFunction: XROUT: service 123B is not built`. 123B = 83 = XSDLO, "define local system
(privileged)" (RetroIO `XroutService.XSDLO`; RetroIO has only the request builder, no kernel side).

## 2. DEFINE-LOCAL-SYSTEM with the system's own number (lane 2, run 1)

`DEFINE-LOCAL-SYSTEM 100` on system 100: the program printed
`*- WARNING: You can now bypass system protection mechanisms -*` and `Ok`. In the guest MON trace it
wrote the letter `01 53 00 08 01 02 00 64 02 02 00 00` (serial 1, XSDLO, length 8, parameter 1 the
number 100, parameter 2 zero) and sent it with XFSND T 023014B, A 0; XROUT answered `01 00 00 00`.

`HELP` asks `Commands?`; release M has no `SET-PRIVILEGED` (`** Command not recognised **`), though
the manual's example uses it.

## 3. XFSND 023014B to XROUT with A = this system's number (probe MONLA)

XMSG-COMMAND sends to XROUT with A = the number typed in the first field (`DEFINE-REMOTE-NAME 100,...`
gave A 144B). The guest MON trace shows no return line for that call, so the probe measured it: XFOPN,
then twice XFGET 4, XFWRI of the 4-byte XSGNI letter `01 45 00 00`, XFSND T 023014B with A 0 (first) and
A 144B (second), XFRCV, XFRHD, XFREA, XFREL. Printed (case, N = back at P+1, then A D T X, octal):

```
D N 000001 000000 000001 000007      XFSND A 0
K N 000001 000000 000001 000007      XFSND A 144B
```

Both: T 1, A 1, D as loaded, X as loaded, and the answer read back the same in both cases
(`000410 000000 ...`). So A = this system's number is the same as A 0.

Seen on the way, not followed up: this XSGNI with serial 1 and no parameter was answered `01 08 00 00`
(status 8), where COS-CONN-TO-E02's `00 45 00 00` (serial 0) gets a row (section 5). ndmonlib answers
both with a row.

## 4. Another local number, and a route with no link (lane 2, run 2)

| Typed at `X-C:` | Letter | XROUT's answer | Printed |
|---|---|---|---|
| `DEFINE-LOCAL-SYSTEM 900` | `01 53 00 08 01 02 03 84 02 02 00 00` | `01 1A 00 00` (26, XRSYD) | `Error in communicating with XROUT.` / `XMSG Routing/Naming error: Local system number already defined` |
| `DEFINE-LOCAL-SYSTEM 100` | `01 53 00 08 01 02 00 64 02 02 00 00` | `01 00 00 00` | `Ok` |
| `DEFINE-REMOTE-NAME,,LANEB,200` (and SINTRANX 900, RETROIO 901) | `01 49 ... FF 05 LANEB 00 02 02 00 C8` | `01 00 00 00` | `Ok` |
| `DEFINE-SYSTEM-ROUTE,,LANEB,SINTRANX` | `01 4A 00 08 01 02 00 C8 02 02 03 84` | `01 00 00 00` | `Ok` |
| `LIST-SYSTEMS` | - | - | `XMSG kernel table area initialised.`, then asks `XROUT system?` |

No link was started in any run, so the route above is to a system that no link reaches.

## 5. C-T: LIST-SYSTEMS and CONNECT-TO (lane 2, run 3)

Defined first: `DEFINE-LOCAL-SYSTEM 100`; names LANEB 200, SINTRANX 900, RETROIO 901; route LANEB via
SINTRANX. The local system had no name. Then `COS-CONN-TO-E02`:

```
C-T: LIST-SYSTEMS
SYSTEM-NAME:

!  S Y S T E M                              !  SYSTEM   ! T-ACC !   T A D S   !
!Number ! Name    (synonyms)                !S t a t u s!Running!In use! Free !
!-------!-----------------------------------!-----------!-------!------!------!
! 200   ! LANEB ............................!           !.......!......!......!
! 900   ! SINTRANX .........................!  UNAVAIL. !.......!......!......!
! 901   ! RETROIO ..........................!  UNAVAIL. !.......!......!......!
C-T: CONNECT-TO SINTRANX


UNSUCCESSFUL CONNECT:
Remote system SINTRANX not available
C-T: CONNECT-TO LANEB


UNSUCCESSFUL CONNECT:
Remote system LANEB not available
```

Every XROUT letter of it, in order (program -> XROUT, then XROUT's answer):

1. XSGNI with no parameter `00 45 00 00` -> `00 00 00 0E 01 04 00 C8 00 01 FE 05 LANEB 00`: the first
   system-name row (port word 1), not the first row (XROUT held `*XM-FIDO` as 100/0205).
2. XSGNI from 0/0, 100/0206, 100/02A3, 100/0324 -> the local named ports *XM-FIDO, *BOPCOM-CONTROL,
   *BOPCOM-DATA, then 200/1 LANEB. From 200/2 -> 900/1 SINTRANX; from 900/2 -> 901/1 RETROIO; from
   901/2 -> `00 00 00 04 01 02 00 00` (the end).
3. For each system row, a secure XSLET to -1 `*TADADM`, -2 the name, parameter 4 = 1
   (`00 41 00 16 FF 07 *TADADM 00 FE 05 LANEB 00 04 02 00 01`): came back whole with byte 1 = 2Eh
   (46, XRNCO "no connection to this system") for LANEB, which has a route, and 0Ch (12, XRNRO "no
   access to remote system") for SINTRANX and RETROIO. 2Eh gave an empty status column, 0Ch `UNAVAIL.`
4. CONNECT-TO SINTRANX and CONNECT-TO LANEB: the same XSLET without parameter 4; both came back whole
   with 0Ch.

## 6. How real SINTRAN III runs its start-up

- The lane-2 pack's initial commands (LIST-INITIAL-COMMANDS, `batch-and-initial-commands-lane2-2026-12-09.md`)
  end with `BATCH` and `APPEND-BATCH 1 (SYSTEM)LOAD-MODE:BATC SYSTEM-OUTPUT-1`: the start-up file is a
  **batch job**, run by batch process 1 as SYSTEM (it starts with `@ENTER SYSTEM,,,`). The pack's job
  does not run XMSG-COMMAND, so the pack defines no XMSG system names.
- The COSMOS Operator Guide: `XMSG-START:MODE` (example 1) is "started from the SINTRAN HENT-MODE:MODE
  file" (section 2.4), and that file is the batch job above.
- sintranx (BUGS S41): initial commands run only commands; a program or a MODE file as an initial command
  is not built, and `APPEND-BATCH` and batch jobs are not built (BATCH starts process 1 with nothing to
  run). `MODE <file>,TERMINAL` typed at the @ prompt is built and runs programs with the file's lines as
  their input.

## 7. The same in sintranx after the changes (ndmonlib, this date)

`MODE XMSG-START,TERMINAL` typed as SYSTEM, the file holding:

```
@CC XMSG start-up for this sintranx: system 900, the lane-2 and RetroIO systems
@XMSG-COMMAND
DEFINE-LOCAL-SYSTEM,900
DEFINE-REMOTE-NAME,,LANE2,100
DEFINE-REMOTE-NAME,,LANEB,200
DEFINE-REMOTE-NAME,,RETROIO,901
DEFINE-SYSTEM-ROUTE,,LANEB,LANE2
EXIT
```

Every line answered `Ok`. See `src/docs/cosmos-coverage.md` in the sintranx repository for LIST-SYSTEMS and CONNECT-TO afterwards.

Not measured, so still stopped by name: XMSG-COMMAND's own `LIST-SYSTEMS` (it calls XMSG function XFSIN,
ndmonlib BUGS M59), a route via a system with no name, a second route for a system, what a route does for
a message, and XFSND 022014B (no XFSEC) to this system by number.

## 8. Refusals, REMOVE-SYSTEM and a user who is not SYSTEM (lane 2, runs 4 and 5, 2026-12-10)

What was run, by an AI session for the owner; no real ND hardware: lane 2 as above (SINTRAN III VSX/500 L on
nd100x, system 100, a private copy of `ND5000.IMG`), `tools/image/lane2-commands.sh` with
`ND100X_GUEST_MON_TRACE=1`, the pack's own XMSG-COMMAND (210373M of 88.08.18). The command files were scratch
files and are not kept; every line typed is in the tables below. Run 4 as SYSTEM; run 5 first as the user LANE2,
then as SYSTEM.

`HELP` with an empty answer lists the commands; the only remove commands for systems are `Remove-System` and
`Remove-Friend-System` (also `Remove-Alternative-Link`, `Remove-Network-...`, and the restart and dump files). `REM`
alone: `** Ambiguous command **`.

Run 4, after `DEFINE-LOCAL-SYSTEM 100` (letters from the guest MON trace, XFWRI of the program and of XROUT):

| Typed at `X-C:` | Letters to XROUT | XROUT's answer | Printed |
|---|---|---|---|
| `DEFINE-REMOTE-NAME,,LANEB,200` | `01 49 00 0C FF 05 LANEB 00 02 02 00 C8` | `01 00 00 00` | `Ok` |
| `DEFINE-REMOTE-NAME,,SINTRANX,900` | `01 49 00 0E FF 08 SINTRANX 02 02 03 84` | `01 00 00 00` | `Ok` |
| `DEFINE-REMOTE-NAME,,LANEB,300` (the name again) | `01 49 00 0C FF 05 LANEB 00 02 02 01 2C` | `01 03 00 00` (XRDDF) | `Error in communicating with XROUT.` / `XMSG Routing/Naming error: Another port already has this name` |
| `DEFINE-REMOTE-NAME,,OTHER,200` (a number that has a name) | `01 49 ... OTHER 00 02 02 00 C8` | `01 00 00 00` | `Ok` |
| `DEFINE-REMOTE-NAME,,SELF,100` (this system's number) | `01 49 00 0A FF 04 SELF 02 02 00 64` | `01 00 00 00` | `Ok` |
| `DEFINE-SYSTEM-ROUTE,,LANEB,SINTRANX` | XSGIN `01 52 00 08 FF 05 LANEB 00` -> `01 00 00 04 02 02 00 C8`; XSGIN SINTRANX -> 900; XSDSY `01 4A 00 08 01 02 00 C8 02 02 03 84` | `01 00 00 00` | `Ok` |
| the same again | the same three letters | `01 00 00 00` | `Ok` |
| `DEFINE-SYSTEM-ROUTE,,SINTRANX,NOSUCH` | XSGIN SINTRANX -> 900; XSGIN `01 52 00 08 FF 06 NOSUCH` -> `01 02 00 00` (XRUNN); no XSDSY | - | `** System name NOSUCH is not known **` |
| `DEFINE-SYSTEM-ROUTE,,SINTRANX,LANEB` (while LANEB goes via SINTRANX) | XSGIN both; XSDSY `01 4A 00 08 01 02 03 84 02 02 00 C8` | `01 00 00 00` | `Ok` |

So XROUT refuses a name given before, and nothing else here: a second name for a number and a name for this
system's own number are accepted. A route via an unknown name is refused by XMSG-COMMAND itself, after XSGIN.

Run 5, as the user LANE2 (not SYSTEM): `DEFINE-LOCAL-SYSTEM 100`, `DEFINE-REMOTE-NAME,,LANEC,300`,
`DEFINE-SYSTEM-ROUTE,,LANEC,LANEC` and `REMOVE-SYSTEM,,LANEC` each printed `** Command not recognised **`. The
guest MON trace has no MON 200B call from XMSG-COMMAND in that part, so the program decides on its own, before
any XMSG call; which monitor call tells it the user was not found in the trace.

Run 5 as SYSTEM, names LANEB 200, SINTRANX 900, RETROIO 901, routes LANEB and RETROIO via SINTRANX:

| Typed | Letters | Answer | Printed |
|---|---|---|---|
| `REMOVE-SYSTEM`, then `XROUT system?` RETURN, `System?` LANEB | XSGIN LANEB -> 200; XSDSY with parameter 1 only `01 4A 00 04 01 02 00 C8` | `01 00 00 00` | `Ok` |
| `REMOVE-SYSTEM,,SINTRANX` (no route) | XSGIN -> 900; `01 4A 00 04 01 02 03 84` | `01 0B 00 00` (XRISY 11) | `Error in communicating with XROUT.` / `XMSG Routing/Naming error: Illegal system number parameter` |
| `REMOVE-SYSTEM,,NOSUCH` | XSGIN -> XRUNN | - | `** System name NOSUCH is not known **` |
| `REMOVE-SYSTEM,,LANEB` again | `01 4A 00 04 01 02 00 C8` | `01 0B 00 00` | as for SINTRANX |
| `DEFINE-REMOTE-NAME,,LANEB,200` | XSDRN | `01 03 00 00` | `Another port already has this name` |

`LIST-ROUTING-INFO` (both questions answered with RETURN) listed 100, 200 and 901 before the remove, and 100 and
901 after it. So REMOVE-SYSTEM removes the system's route and keeps its name; XMSG-COMMAND has no command that
removes a system name.

## 9. LIST-SYSTEMS after a second name and a name for this system (lane 2, run 6, 2026-12-10)

As SYSTEM, with the test root's `COS-CONN-TO-E02:PROG` put on the pack: `DEFINE-LOCAL-SYSTEM 100`, names LANEB
200, OTHER 200, SELF 100, SINTRANX 900 (all `Ok`), then `COS-CONN-TO-E02`:

```
C-T: LIST-SYSTEMS
SYSTEM-NAME:
!  S Y S T E M                              !  SYSTEM   ! T-ACC !   T A D S   !
!Number ! Name    (synonyms)                !S t a t u s!Running!In use! Free !
!-------!-----------------------------------!-----------!-------!------!------!
! 100   ! SELF .............................! < LOCAL > !  NO   !......!......!
! 200   ! LANEB (OTHER).....................!  UNAVAIL. !.......!......!......!
! 900   ! SINTRANX .........................!  UNAVAIL. !.......!......!......!
C-T: CONNECT-TO OTHER
UNSUCCESSFUL CONNECT:
Remote system OTHER not available
C-T: CONNECT-TO SELF
UNSUCCESSFUL CONNECT:
Remote terminal access not running on SELF
```

The XSGNI walk: no parameter -> `00 00 00 0C 01 04 00 64 00 01 FE 04 SELF` (the name for the own number is the
local row 100/1, as a local system name is); from 0/0 the same; from 100/2 the named ports *XM-FIDO,
*BOPCOM-CONTROL, *BOPCOM-DATA; from 100/035A -> 200/1 LANEB; from 200/2 -> `00 00 00 0E 01 04 00 C8 00 02 FE 05
OTHER 00`: the second name for 200 is the next port word; from 200/3 -> 900/1 SINTRANX. The local system had no
name before SELF was given, so a name for the own number while a local name exists is not measured.
