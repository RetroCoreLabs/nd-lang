# XMSG wake-up of a background program, and of an RT program after its restart (2026-12-06)

Lane 2: SINTRAN III VSX/500 L with XMSG M00 on nd100x, a private copy of `ND5000.IMG`, user SYSTEM.
Run by Claude for the owner. No real ND hardware. The probes are the table interpreter of MONYJ
(`xmsg-rt-xfprv-xfwak-2026-12-06.md`) with one more case kind, WTCS: MON 11B, MON 104B
SuspendProgram (5, 2) = 5 seconds, MON 11B; its row shows A D T X after the 104B with D replaced by
the basic time units (1/50 s) between the two 11B. The manual (ND-860228.2, 104B): "The execution
continues immediately if the program has the restart flag set." Each row: the case letter, N
(P+1), then A D T X after the call (octal). MAC (FMAC-1408D) gave no diagnostic for any of them.

Why: CONNECT-TO, a terminal's background program, has XFPST+XFWAK in its main loop (sintranx
`src/docs/analysis-tadadm-connect-to.md`). MONYJ measured the wake-up for an RT program only.

| Probe | How it ran | Cases (in the probe's header) |
|---|---|---|
| `tools/image/nd100-probes/MONYL.MAC` | background, `tools/image/lane2-nd100.sh` | XFRRH+XFWAK, XFRCV+XFWAK, XFPST+XFWAK each followed by a message to the port and WTCS |
| `MONYM.MAC` | background, `lane2-nd100.sh` | a second message with the bit not set again; XFRRH with no option after XFPST+XFWAK |
| `MONYO.MAC` | background, `lane2-nd100.sh` (with MONYP, one boot) | armed, a message sent, MON 0 with no XFDCT |
| `MONYP.MAC` | background, `lane2-nd100.sh` | a call with no option after each arming; two messages before one WTCS |
| `MONYN.MAC` | RT program, `tools/image/lane2-commands.sh` run RTY4 (`lane2-commands/RTY4.cmds`) | first start: arm, send to the port, MON 0; later starts: the send only |

The common cases: XFOPN gives P1, XFP2M P1 its magic number Q1; "send" is XFGET 10B, XFWHD
`ABCDEF`, XFSND 14B to Q1 from P1; "take" is XFRRH P1 with no option, then XFREL -1.

## MONYL

```
A N 000007 000000 000001 000000    XFOPN
B N 000144 001666 000001 000000    XFP2M
C N 000246 000372 000001 000342    WTCS, nothing armed: 372B = 250 units = 5 s
D N 000007 000000 000000 000000    XFRRH+XFWAK, empty: T 0
E..G                               send (G: T 1)
H N 000246 000000 000001 000342    WTCS: 0 units
I, J                               take
K..M                               send again, the bit not set again
N N 000246 000374 000001 000342    WTCS: 252 units
O, P                               take
Q N 000007 001777 000000 000001    XFRCV+XFWAK (D 1777B X 1), empty: T 0, A D X as loaded
R..T                               send
U N 000246 000000 000001 000342    WTCS: 0
V, W                               take
X N 000007 000000 000000 000000    XFPST+XFWAK, empty: T 0
Y..[                               send
\ N 000246 000000 000001 000342    WTCS: 0
], ^                               take
_ N 000000 000000 000001 000000    XFDCT
```

## MONYM

```
C N 000007 000000 000000 000000    XFRRH+XFWAK, empty
D..F                               send
G N 000246 000000 000001 000342    WTCS: 0
H..J                               send again (J: A 2), the first message not read
K N 000246 000372 000001 000342    WTCS: 250
L..O                               take, take
P N 000007 000000 000000 000000    XFPST+XFWAK, empty
Q N 000007 000000 000000 000000    XFRRH with no option, empty
R..T                               send
U N 000246 000372 000001 000342    WTCS: 250
V, W                               take
X..\                               XFPST+XFWAK, send, WTCS: 0 (as MONYL)
], ^, _                            take, XFDCT
` N 000007 000000 177752 000000    XFRRH+XFWAK after the XFDCT: T 177752B (XEIPN) - the
a..c                               last block ran after XFDCT and says nothing about MON 0
```

## MONYO (armed, sent, MON 0)

```
A N 000007 000000 000001 000000
B N 000144 001647 000001 000000
C N 000007 000000 000000 000000    XFRRH+XFWAK, empty
D N 161610 000000 000001 000000
E N 040502 041504 000001 042506
F N 000001 001647 000001 000007    XFSND: T 1, then MON 0
@                                  back at the command processor; no line after F
```

## MONYP

```
C N 000007 000000 000000 000000    XFRRH+XFWAK, empty
D N 000007 001777 000000 000001    XFRCV with no option, empty
E..G                               send
H N 000246 000000 000001 000342    WTCS: 0
I, J                               take
K N 000007 001777 000000 000001    XFRCV+XFWAK, empty
L N 000007 000000 000000 000000    XFRRH with no option, empty
M..O                               send
P N 000246 000372 000001 000342    WTCS: 250
Q, R                               take
S N 000007 000000 000000 000000    XFPST+XFWAK, empty
T N 000007 000000 000000 000000    XFPST with no option, empty
U..W                               send
X N 000246 000372 000001 000342    WTCS: 250
Y, Z                               take
[ N 000007 000000 000000 000000    XFRRH+XFWAK, empty
\..a                               send twice (a: A 2)
b N 000246 000000 000001 000342    WTCS: 0
c N 000246 000372 000001 000342    WTCS: 250
d..g                               take, take
h N 000000 000000 000001 000000    XFDCT
```

## MONYN (RT program, run RTY4)

```
A N 000011 000000 000001 000000    first start: XFOPN P1 = 11B
B N 000144 002275 000001 000000    XFP2M
C N 000011 000000 000000 000000    XFRRH+XFWAK, empty
D N 161616 000000 000001 000000
E N 040502 041504 000001 042506
F N 000001 002275 000001 000011    XFSND to its own port: T 1; then MON 0
G N 161616 000000 000001 000000    second start (SINTRAN started it again): XFGET
H N 040502 041504 000001 042506    XFWHD
I N 000144 002275 177752 000011    XFSND from P1: T 177752B (XEIPN), A D X as loaded; then MON 0
```

No third start came. LIST-RT-DESCRIPTION MONYN, about 30 and 50 seconds later: `PASSIVE`.

## What it shows

- **The wake-up of a background program:** XFRRH, XFRCV and XFPST with XFWAK on an empty port each
  arm the port (T 0, as without XFWAK). A message that then reaches the port makes the next 104B
  come back at once (MONYL H, U, \; MONYM G; MONYP H, b: 0 units where an unarmed 104B took 250):
  SINTRAN sets the program's restart flag. The call that armed the port came back at once before;
  the program is not stopped or moved, its next 104B just does not wait.
- **One wake-up per arming:** a second message with the port not armed again gave a full wait
  (MONYL N, MONYM K, the first message still unread in MONYM); two messages before one 104B gave one
  quick 104B, the next waited (MONYP b, c).
- **A call with no option on the empty port:** XFRCV left an XFRRH+XFWAK arming (MONYP D, H);
  XFRRH cleared an XFRCV+XFWAK arming (MONYP L, P) and an XFPST+XFWAK arming (MONYM Q, U); XFPST
  cleared an XFPST+XFWAK arming (MONYP T, X). The other pairs were not run.
- **XFPST+XFWAK does arm the port.** MONYI (an RT program, not started again) had an XFRRH with no
  option on the empty port right after its XFPST+XFWAK, which clears it (MONYM Q): so MONYI does not
  show that XFPST+XFWAK sets nothing, as `xmsg-rt-xfprv-xfwak-2026-12-06.md` concluded.
- **MON 0 of a background program:** armed and sent, then MON 0 - it was not started again (MONYO).
- **An RT program after its restart:** started again by its own message, its second start's XFSND
  from the port its first start opened gave XEIPN (MONYN I): the port was no longer the program's
  when it ran again. The arming did not survive the run, and no third start came.
- Not measured: a message arriving while the program waits in 104B (one program cannot send
  then); what the restart flag does to other calls (XFRCV with XFWTF, 135B, terminal input); what a
  later program's 104B does when a program ended with the flag set; the no-option pairs not listed.
