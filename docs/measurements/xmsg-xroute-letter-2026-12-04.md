# MON 200B XMSG: NOTIS-DS's letter to XROUT, measured on lane 2 (2026-12-04)

NOTIS-DS-NO-D04 stopped in sintranx at its fifth XMSG call (MON-LOG call 25): XFSND with option
bits 023000B (T=023014B, A=0, D=132B, X=1). This file says what that call is and what lane 2
(nd100x running SINTRAN III VSX/500 L with XMSG 210373M started) answers. Probe
`tools/image/nd100-probes/MONXE.MAC`, run by `tools/image/lane2-nd100.sh`; XMSG-COMMAND typed by
`tools/image/lane2-commands.sh`. The first part of this work is in
`xmsg-first-functions-2026-12-04.md`.

## What the call is

- The option bits 023000B are bit 13, bit 10 and bit 9: XFRRO (bit 13 when XFROU is set: the XROUT
  of the system in A), XFROU (the message is addressed to XROUT) and XFSEC (secure). Bit numbers from
  ND's `XMSG-VALUES-L.SYMB`; meanings from the COSMOS Programmer Guide ND-60.164.3 appendix A
  (NDInsight `SINTRAN/XMSG/DOC/XMSG-API.md` section 2).
- X=1 is not a port of lane 2. It is NOTIS-DS's own port: in sintranx the first port XFOPN gives is 1
  (ndmonlib 6df31b1), and NOTIS-DS's XFOPN (call 23) got 1. On lane 2 the same program would get 7 or
  higher (probe MONXC).
- The message is a letter (ND standard message format, guide appendix B). The 90 bytes NOTIS-DS wrote
  at call 24 (MON-LOG, buffer 61770B), decoded:

| Bytes | Value | Meaning |
|---|---|---|
| 0 | 0 | serial number |
| 1 | 101B | service XSLET, send a letter to a named port (`XMSG-SYMBOL-LIST`: XSLET=000101) |
| 2-3 | 126B | 86 bytes follow |
| 4-11 | param -1, 6 bytes | the port name `*UEXPM` |
| 12-15 | param 8, 2 bytes | 001430B |
| 16-25 | param -9, 8 bytes | 007400B 000144B 000000B 023337B |
| 26-83 | param -10, 56 bytes | 30 spaces, 000003B, `USERNAME`, `AUTHORIZ`, `LANGUAGE` |
| 84-89 | params -11, -12, -13 | each 0 bytes long |

So call 25 asks the local XROUT to pass a letter to the server named `*UEXPM`. The COSMOS Network
Monitor Operators Guide (ND-30.067.1, figure 2) shows `#UEXPM` beside `#DSSERV` on a remote system;
the User Environment library (UE-PLIB, SSYLIB) has a routine `UEXPM`. Which program serves `*UEXPM`
is not measured: lane 2 has none (below).

## Who holds names on lane 2

XMSG-COMMAND, `LIST-NAMES,,`:

```
System   Port  Free SPs   Name
   100     3             *XM-FIDO.
   100     4             *BOPCOM-CONTROL.
   100     5             *BOPCOM-DATA.
```

Ports 1, 2 and 6 hold no name. `LIST-TASKS`, `LIST-PORTS` and `LIST-UTILIZATION` answer
`** Command not recognised **` in this XMSG version.

## MONXE: the letter sent from a probe

The probe opens a port, takes a 2000B buffer, writes NOTIS-DS's 90 bytes word for word, and sends
them with T=023014B. Every call returned at P+1. Two runs, two boots of the same pack:

| Case | Call | Run 1: A D T X | Run 2: A D T X |
|---|---|---|---|
| XFOPN | T 12B | 7, 0, 1, 0 | 7, 0, 1, 0 |
| XFGET | T 2, A 2000B | 161610, 0, 1, 0 | the same |
| XFWRI | T 7, the letter, D 132B, X 0 | (A the buffer), 132, 1, 0 | the same |
| XFSND | T 023014B, A 0, D 132B, X 7 | 1, 132, 1, **0** | 1, 132, 1, **7** |
| XFP2M | T 27B, A 7 (run 2 only) | | 0, 0, 177752 (XEIPN), 0 |
| XFRCV no wait | T 15B, A 7 (run 2 only) | | 021630, 161610, 2, 132 |
| XFRCV wait | T 100015B, A 7 | 021671, 161610, 2, 132 | waited: nothing more came (ESCAPE after 40 s) |
| XFRHD | T 4, A 161610B (run 1) | 000002, 000126, 1, 177406 | |
| XFREA | T 6, 132B bytes (run 1) | the letter, byte 1 now 2 | |
| XFDCT | (run 1) | 0, 0, 1, 0 | |

What follows from it:

- XFSND to XROUT: T 1, A 1, D as loaded. X was 0 in run 1 and 7 (as loaded) in run 2: not fixed.
- XROUT answered at once: a no-wait XFRCV on the next call found the answer.
- The answer is the same buffer (message id 161610B), back on the sending port, type 2 (XMROU, routed
  message), 90 bytes. Byte 1 is now 2 = XRUNN, "Unknown name (of server or system)" (`XMSG-VALUES-L.SYMB`);
  every other byte is as sent. So lane 2 has no `*UEXPM`, and XROUT says so to the sender.
- The A of XFRCV is the sending port as a hashed magic number: 021671B and 021630B are
  020000B | 7 << 7 | 071B and 030B. Probe MONXA K gave 021666B the same way (its port 7, random part
  066B). The random part differs from boot to boot, so it comes from a seed set at each start
  (ndmonlib BUGS M58). What the 020000B stands for is not known (seen only with system number 100).
- Not explained: XFP2M of the sending port gave XEIPN (177752B) right after the XFSND to XROUT in run 2.

## In sintranx after this

ndmonlib c7a50f7 sends the letter to XROUT, a task of its own, which answers XSLET to a name nobody
holds as above. NOTIS-DS-NO-D04 then runs call 25 and stops at call 26: XFRCV with the option bit
040000B (XFWAK, wake-up), A=1 (its port), D=1777B, X=1. Not measured yet; its answer is the next step,
and the A it returns needs the random part (M58).
