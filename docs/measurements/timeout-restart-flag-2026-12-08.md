# MON 267B TimeOut and an XMSG message to the program's port (2026-12-08)

Lane 2: SINTRAN III VSX/500 L with XMSG on nd100x (`tools/image/lane2-nd100.sh`, the real MAC FMAC-1408D and
BRF-LINKER-C01 of the pack), a background program of SYSTEM on terminal 1. Each probe a fresh copy of the pack
and a fresh boot. Run by Claude for the owner; no real ND hardware.

## Why

ndmonlib BUGS M89 (from `connect-to-sintranx-lane2-run2-2026-12-08.md` section 3): COS-CONN-TO-E02 waits in
MON 267B with the list (454B, 1), 6.0 s, between no-wait receives (XFRCV with XFWAK, function 40016B). On lane 2
it answers each message within 0.1 s; under ndmonlib the TimeOut runs its whole time, so its answers come on a
6-second tick. The question: which event ends a 267B wait, and with which registers.

## The probes

`tools/image/nd100-probes/MONZE.MAC` and `MONZF.MAC` (headers list every case). The message is XROUT's answer
to a letter the program sends (the letter of MONXE, XSLET to `*UEXPM`, sent with XFSND 023014B, A 0; XROUT
answers on the sending port, `xmsg-receive-wake-2026-12-05.md`). Each wait: MON 11B before and after, D T X
loaded 6 5 7; the row shows the wait digit, N (P+1) or S (skip), A D T X after the 267B, and the basic time
units between the two 11B (octal, 1/50 s). XMSG rows as MONXE: letter, N or S, A D T X.

### MONZE: the port not armed

```
A N 000007 000000 000001 000000          XFOPN: port 7
B N 161610 000000 000001 000000          XFGET 2000B
C N 000361 000132 000001 000000          XFWRI the 90 bytes
D N 000001 000132 000001 000007          XFSND 023014B to XROUT: T 1
1 N 000000 000006 000005 000007 005670   267B (5670B,1): the whole time, A 0
2 N 000000 000006 000005 000007 000764   267B (764B,1), the answer queued: the whole time, A 0
E N 021644 161610 000002 000132          XFRCV no option: XROUT's answer was there (T 2, XMROU)
3 N 000000 000006 000005 000007 000372   267B (372B,1), nothing queued: the whole time
F N 000000 000000 000001 000000          XFDCT
```

(Between rows 2 and E SINTRAN printed a PROMAN "Nucleus not started" error block on the console (PROMAN.113127B,
"Error in Nucleus initialisation"); the probe makes no call that prints it. Where it comes from was not looked at.)

### MONZF: the port armed with XFWAK before the send

```
A N 000007 000000 000001 000000          XFOPN: port 7
B N 161610 000000 000001 000000          XFGET 2000B
C N 000405 000132 000001 000000          XFWRI
D N 000007 001777 000000 000001          XFRCV 040015B (XFWAK) of the empty port: T 0, A D X as loaded
E N 000001 000132 000001 000007          XFSND 023014B to XROUT: T 1
1 N 177777 000006 000005 000007 000000   267B (5670B,1): back at once, A 177777B, D T X as loaded
2 N 000000 000006 000005 000007 000765   267B (764B,1), the answer still queued: the whole time, A 0
F N 021663 161610 000002 000132          XFRCV no option: the answer (T 2)
G N 000007 001777 000000 000001          XFRCV 040015B of the empty port again (armed)
3 N 000000 000006 000005 000007 000372   267B (372B,1), no message comes: the whole time, A 0
H N 000000 000000 000001 000000          XFDCT
```

## What it shows

- A message at the program's port does not end 267B by itself (MONZE 1 and 2).
- A message to a port the program armed with XFWAK sets the program's restart flag, as it does for 104B
  (`xmsg-background-wake-2026-12-06.md`). A 267B made with the flag set comes back at once at P+1 with
  A 177777B, which is RestartReason -1 ("scheduled for repeated execution", ND-860228.2 page 541), and D T X as
  loaded. The flag is then gone: the next 267B runs its whole time (MONZF 2).
- An armed port with no message does not end 267B (MONZF 3).

## Not measured

- A message reaching the armed port while the 267B already waits. In MONZF the answer may have come before
  the 267B started or in its first basic time unit; the two cannot be told apart here. This is CONNECT-TO's
  case (it arms and then waits, the messages come later), and lane 2 ends that wait early too
  (`connect-to-sintranx-lane2-run2-2026-12-08.md` section 3), but its registers are not known. Settled by: an
  RT program (RT-loaded as `tools/image/lane2-commands/RTY4.cmds`) that sends to the background program's
  armed port some seconds into its 267B.
- An RT program's 267B with its restart flag set.

Built in ndmonlib (BUGS M89): the flag set at the start of a 267B gives RestartReason -1 at once.
