# XFSND with XFROU and a magic number that is not 0: TELNET-CLIEN-D01's XFSMC list on lane 2 (2026-12-14)

The question: the TCP-IP clients of the TCP-M image, (TCP-IP)TELNET-CLIEN-D01 and (TCP-IP)FTP-CLIEN-D01, end
on lane 2 with `NO ROUTINEERROR HANDLER, ERRETURN=000056B` when no TCP server runs. On sintranx they stopped at
MON 200B T 44B (XFSMC) with `function XFSND (T 003014B, A 000004B, D 000004B, X 000002B) is not built`. Which
call gives what, on lane 2?

## The client's list

sintranx's monitor-call log of TELNET-CLIEN-D01 (user TCP-IP) shows the call: T 44B, A 423B, X 4. The four
calls of the list at 423B (T, A, D, X each):

| Call | T | A | D | X | What |
|---|---|---|---|---|---|
| 1 | 000002B | 000022B | 000321B | 0 | XFGET, 22B bytes |
| 2 | 000010B | 177777B | 000002B | 0 | XFSCM -1 of port 2 (the client's second port) |
| 3 | 010007B | 000321B | 000022B | 0 | XFWRI of the 22B bytes at 321B |
| 4 | 003014B | 000004B | 000004B | 000002B | XFSND, XFROU + XFSEC, from port 2 |

The 22B bytes at 321B: `067501B 000006B 177404B 025124B 041520B 000000B 123321B 135575B 000010B`. Byte 0 is
the serial (157B), byte 1 is 101B, XSLET; then parameter -1, a name of 4 bytes, `*TCP`. So it is a secure XSLET
letter to the name `*TCP`, sent to XROUT.

## Probe MONZS

`tools/image/nd100-probes/MONZS.MAC`, run with `tools/image/lane2-nd100.sh` (user SYSTEM, no TCP server
running). It opens two ports as the client does (XFOPN A 12B D 177777B X 220B), builds the client's list with
its own second port in call 2's D and call 4's X, runs it with XFSMC X 4, and then receives on that port. The
probe prints the case, N (normal return), A, D, T, X:

```
A N 000007 177777 000001 000220
B N 000010 177777 000001 000220
C N 000001 000004 000001 000010
D N 022176 161610 000002 000022
E N 000336 000022 000001 000000
 067402 000006 177404 025124 041520 000000 123321 135575 000010
F N 000010 000000 000000 000000
G N 000336 000022 000001 000000
 067402 000006 177404 025124 041520 000000 123321 135575 000010
H N 000010 000000 000000 000000
I N 000336 000022 000001 000000
 067402 000006 177404 025124 041520 000000 123321 135575 000010
J N 000000 000000 000001 000000
```

- **C, the list:** T 1, A 1, D 4, X the port (10B). These are the registers XFSND with XFROU gives with A 0
  (probes MONXE, MONXS, MONYG T): A 4 and D 4 make no difference. The COSMOS Programmer Guide ND-60.164.3
  says the same under XFROU: "Ignore the remoteMagicNum parameter and send the message to the local routing
  task (XROUT)".
- **D, XFRCV:** the letter came back at once, T 2 (XMROU), X 22B bytes.
- **E, XFREA:** byte 1 is now 2, XRUNN ("unknown name"), and every other byte is as sent. Nobody holds `*TCP`.
- **F, H:** the port is empty after that, T 0. **G, I:** the same message is still the current one.

An earlier run of the probe used the client's port number 2 as a constant. That run gave XEIPN (T 177752B)
from call 2, XFSCM, because port 2 was not the probe's own port (its ports were 7 and 10B). The client fills
in its own port, so the probe does too.

## The 56B

This probe does not show which call makes the client print ERRETURN=000056B: it ends at the returned letter.
On sintranx, with XFSND built as measured here (ndmonlib cd4def0, BUGS M146), both clients run as user TCP-IP
after TCPP-D02 has ended print `NO ROUTINEERROR HANDLER, ERRETURN=000056B` and come back to @, the same bytes
as on lane 2 (MON lane run MFT2, `tools/image/lane2-commands/MFT2.cmds`).

sintranx's monitor-call log of TELNET-CLIEN-D01 shows what the client does with the returned letter. After the
list it receives it (XFRCV T 040015B: T 2, X 22B), reads 10B bytes (XFREA: byte 1 is 2, XRUNN), releases it
(XFREL), closes its port (XFCLS), opens a new one (XFOPN) and runs a list again, with a longer letter: `*TCP`
and then `*TCPGATE` (XFSND A 10B D 10B). The log holds five such lists (calls #34 to #69) and four XFREA reads,
each with byte 1 2 (XRUNN); then the program prints the 56B text and ends with MON 0. Lane 2 has no ND-100 monitor-call log, so
that these calls are the same there is not measured; only the printed bytes and the end at @ are.
