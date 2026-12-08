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

## A message reaching the armed port while the 267B already waits (MONZG, MONZH)

`tools/image/lane2-commands.sh` with `lane2-commands/RTZ1.cmds` (LANE2_FILES MONZG:MAC and MONZH:MAC with
`)9BEG ... )LINE` and parity, ND_WORK_USER SYSTEM). MONZH is RT-loaded and started with RT; MONZG, a
background program of SYSTEM linked with BRF-LINKER-C01, starts right after it. MONZG opens a port, writes
its magic number to the file MZG-M:SYMB (XFP2M does not give the number of another program's port: T 177751B;
the number differs from boot to boot: D 2320B, 2265B, 2275B in three boots), arms the port and waits. MONZH
sleeps 20 s (104B), reads the number from the file and sends to it; 20 s later it sends again. Each wait row
ends with the 11B units it took and the 11B time it started; MONZH's `t` rows are the 11B time just before
each XFSND. Both programs print on the console, so their lines are mixed; the run, in order of time:

```
A N 000011 000000 000001 000000          MONZG XFOPN: port 11B
B N 000144 002275 000001 000000          XFP2M: 100:2275B, written to MZG-M:SYMB
C N 000011 001777 000000 000001          XFRCV 040015B (XFWAK) of the empty port: armed
a N 000012 000000 000001 000000          MONZH (after its 20 s) XFOPN
m 000144 002275                          the number read from the file
b c                                      XFGET 10B, XFWHD
t 012423                                 11B time before the first XFSND
1 N 000001 000006 000005 000007 001573 010630   267B (5670B,1) from 010630: back at P+1 after 1573B
                                         units, at 012423 = the send, A 1, D T X as loaded
D N 022472 161616 000001 000006          XFRCV no option: the message (T 1, 6 bytes)
d N 000001 002275 000001 000012          XFSND 14B: T 1
t 014374                                 11B time before the second XFSND (port not armed now)
2 N 000000 000006 000005 000007 005670 012424   267B (5670B,1) from 012424: the whole time, A 0,
                                         although the second message came at 014374
E N 022472 161621 000001 000006          XFRCV no option: the second message
F N 000000 000000 000001 000000          XFDCT
```

(The `t 01` of the first send and wait row 1 were printed into each other on the console:
`t 01 N 000001 ... 010630`, then `22423` on its own line; the time is 012423, the same as 010630 + 1573B.)

- A message reaching a port the program armed with XFWAK while the program already waits in 267B ends the
  wait at once: back at P+1, **A 1** (RestartReason 1, "break restarted", ND-860228.2 page 541), not the -1
  of a flag set before the call (MONZF 1), and D T X as loaded.
- The flag is gone afterwards: the next 267B (with the port not armed) ran its whole time.
- A message to a port not armed does not end a 267B that waits (wait 2), as MONZE 1 found for a message
  before the call.

## Still not measured

- An RT program's 267B with its restart flag set, or with a message reaching its armed port during the wait.
  Tried 2026-12-08 with the roles of RTZ1 swapped (MONZI = MONZG with the file named `"(SYSTEM)MZG-M"`,
  RT-loaded as RTZ1 loaded MONZH and started with RT; MONZH linked with BRF-LINKER-C01 and run in the
  background): three runs, and in all three the RT program's MON 50 / MON 2 write of its port number did not
  reach the file. With no file, MONZH read `002405 002405`; with a 4-byte placeholder put on with ndtool it
  read the placeholder's bytes; after `SET-FILE-ACCESS MZG-M:SYMB RWACD,RWACD,RWACD` it still read the
  placeholder (`000000 000000`). So its messages went to a wrong address and MONZI's 267B ran its whole time
  (rows 1 and 2: A 0 after 5670B units; rows D and E: XFRCV T 0, no message). This does not measure the RT
  case. Why the RT program's file write does not land (MON 50 and MON 2 return values are not printed by the
  probe) was not found. Settled by: a probe that prints the A of each MON 50 / 2 / 43 of the RT program, or a
  way for the sender to learn the RT program's port number without a file.
