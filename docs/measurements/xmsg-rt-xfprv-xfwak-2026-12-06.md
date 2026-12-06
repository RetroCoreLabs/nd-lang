# XMSG from an RT program: XFPRV, and XFPST and XFRRH with XFWAK (2026-12-06)

Lane 2: SINTRAN III VSX/500 L with XMSG M00 on nd100x, a private copy of `ND5000.IMG`, the console
logged in as SYSTEM. Run by Claude for the owner with `tools/image/lane2-commands.sh` (runs RTY1 and
RTY2, `tools/image/lane2-commands/RTY1.cmds`, `RTY2.cmds`). No real ND hardware. The probes
`tools/image/nd100-probes/MONYH.MAC`, `MONYI.MAC` and `MONYJ.MAC` (the table interpreter of MONYG)
were assembled on the pack with FMAC-1408D (000000 DIAGNOSTICS), RT-loaded as RTL6 loaded REGSA
(`rt-start-lane2-2026-12-06.md`: NEW-SEGMENT, DECLARE-PROGRAM, LOAD, CHANGE-RT-DESCRIPTION priority
50, RING blank, INITIAL PAGE TABLE 2) on segments 136, 137 and 140, and started with `RT`. They print
on device 1, which in an RT program writes on the console (`rt-loading-lane2-2026-12-05.md`
section 4). Each row: the case letter, N (P+1), then A D T X after the call (octal); a line that
starts with a space is the read buffer.

Why: TADADM is an RT program and its first call is XFPRV with A = -1; CONNECT-TO's main loop uses
XFPST+XFWAK (sintranx `src/docs/analysis-tadadm-connect-to.md`). MONYG measured these from a
background program only (`xmsg-tadadm-functions-2026-12-06.md`).

## Cases (MONYH)

A XFOPN, B XFP2M P1, C XFPRV A -1, D XFPRV A 0, E XFPST+XFWAK (T 040016B) P1 empty, F XFRRH+XFWAK
(T 040040B) P1 empty, G XFGET 10B, H XFWHD `ABCDEF`, I XFSND 14B to P1, J XFPST+XFWAK P1 one queued,
K XFRRH+XFWAK P1, L XFREA 6 at 0, M XFREL -1, N XFPST+XFWAK P1 empty again, O XFDCT.

MONYI is MONYH with XFWAK on E only (F is XFRRH 40B, N is XFPST 16B). MONYJ is MONYH with XFWAK on F
only (E and N are XFPST 16B).

```
RT MONYH (run RTY1), the first start:
A N 000011 000000 000001 000000
B N 000144 002275 000001 000000
C N 177777 000000 000001 000000
D N 000000 000000 000001 000000
E N 000011 000000 000000 000000
F N 000011 000000 000000 000000
G N 161616 000000 000001 000000
H N 040502 041504 000001 042506
I N 000001 002275 000001 000011
J N 022275 161616 000001 000001
K N 022275 161616 000001 040502
L N 000306 000006 000001 000000
 040502 041504 042506
M N 177777 000000 000001 000000
N N 000011 000000 000000 000000
O N 000000 000000 000001 000000
P N 000011 000000 000001 000000          <- the program again from START: XFOPN (letters go on
Q N 000144 002272 000001 000000             from P, CI is not set again at START)
...                                         (the same 15 rows again and again until the run ended)
```

RT MONYI (run RTY2) printed A to O with the same values (B D 002250B, I/J/K 002250B, G 161616B)
and stopped; 30 s later LIST-RT-DESCRIPTION MONYI gave `PASSIVE`, `LAST STARTED: 36 SECS`.

RT MONYJ (run RTY2) printed A to O with the same values, then started again at XFOPN (P N 000011
...) and went on. LIST-RT-DESCRIPTION MONYJ, typed while it ran, gave:

```
ACTIVE     ........  REPEAT  ....  ....  .....  .....  .....  .....
```

`ABORT MONYJ` stopped it (the output ended in the middle of a row, `@` came back).

## What it shows

- **XFPRV from an RT program** (C, D in all three): A -1 and A 0 gave T 1, A D X as loaded - as
  from a background program of SYSTEM (MONYG C, D, E).
- **XFPST+XFWAK** (E, J, N): an empty port T 0, A as loaded, X 0; one message queued (sent plain,
  14B) T 1, A the sender's hashed magic number, D its id, X 1 - the XFPST answers.
- **XFRRH+XFWAK** (F, K): an empty port T 0, A D X as loaded; one message T 1, A the hashed magic
  number, D the id, X bytes 0 and 1; then current, read from 0 (L) - the XFRRH answers.
- **The wake-up:** with XFWAK on XFRRH of the empty port (MONYJ, MONYH), the message the program
  then sent to that port (I) made SINTRAN start the program again after its MON 0, every time, and
  the RT description showed REPEAT. With XFWAK on XFPST only (MONYI) it did not: XFPST+XFWAK does
  not set the wake-up bit, or setting it does nothing.
- Not measured: the wake-up for a background program (CONNECT-TO), and for an RT program that is
  not running when the message arrives.

Later (2026-12-06, `xmsg-background-wake-2026-12-06.md`): XFPST+XFWAK does set the wake-up bit; the XFRRH with no
option that MONYI makes right after it clears the bit again (MONYM Q).
