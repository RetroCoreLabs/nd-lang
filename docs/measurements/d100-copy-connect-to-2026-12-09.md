# CONNECT-TO between sintranx and a private copy of D100 (2026-12-09)

Who ran it: an agent for the sintranx session. Which machine: a private copy of the D100 machine (RetroCore,
SINTRAN III VSX/500 K, system 100), started from its own folder with its own ports, never the real D100.
sintranx: `~/repos/sintranx` at `c6a54d4`, built in a scratch folder (Debug; the app built, the unit-test
program failed to link in that build and was not used).

## Set-up

- D100 copy: the seven files named in the D100 queue file, the `RetroCore.ini` ports moved to the sintranx
  block (terminal 20310, console 20311, HDLC 1 20364, HDLC 2 20362, debugger 20300), the Ethernet line
  `device add ETH 0 --net=tcp:127.0.0.1:5010` commented out. All five listeners bind 0.0.0.0.
- WSL cannot reach a Windows `127.0.0.1` listener (connection refused); it reaches the copy through the
  Windows host address of the WSL network (`ip route` default gateway).
- A frame logger (a TCP relay in WSL) sits between sintranx and the copy's HDLC 2 port and writes every read,
  each direction, as hex.
- sintranx: system 19999 named D19999, `SINTRANX/settings/XMSG.json` key `link`: mode `connect`, the relay's
  port, logical unit 752, remote 100 named D100. The copy already knows 19999 as D19999 (LIST-SYSTEMS).
  `START-TADADM` typed on sintranx first.

## Boot of the copy

The disc was copied while the real D100 ran. Console log of the copy: normal start, `SINTRAN III RUNNING`,
`XROUT: XMSG version L03 (87.11.26) started`, `XROUT: Link started, LUN 1362B`, `START COSMOS BASIC MODULE`. No
file-system complaint. Two lines not explained: `ENNS0-POSU Error during startup. Device already reserved.
PIOC-MONITOR in use?` (the Ethernet card line was commented out; whether that is the cause is not checked) and
`CHATSV: too many bad receives 16918`. Log-in `SYSTEM` with an empty password works. `@FS-ADMINISTRATOR
SERVER-STATUS` printed nothing and returned to `@`.

## D100 copy -> sintranx: works

On the copy: `CONNECT-TO D19999`. LIST-SYSTEMS just before showed `19999 D19999 ON NET YES 0 10`. Screen
below with blank lines, bell characters and the two lines explaining the timeout left out.

```
@CONNECT-TO D19999
COSMOS CONNECT-TO PROGRAM VERSION - E02 , September 25, 1987
=== CONNECTION ESTABLISHED ===
    TAD LOGICAL UNIT NO: 768
    LOCAL CHARACTER IS : 0 (ascii value)
    (Allowed idle time: 1 minute)
 09.07.27      9 DECEMBER   1996
 SINTRAN III - VSX/500 L
ENTER SYSTEM
PASSWORD:
OK
(Allowed idle time: 30 minutes)
R@WHO-IS-ON
          1  SYSTEM
===>    768  SYSTEM
R@LOGOUT
 09.07.37      9 DECEMBER   1996
--EXIT--
(Allowed idle time: 1 minute)
-- CONNECTION TIMEOUT --
-- DISCONNECTED FROM: D19999 --
Returning to: D100 , as user: SYSTEM
```

Log-in, WHO-IS-ON, LOGOUT and the return to `@` all worked. Seen and not explained: the prompt on the copy's
screen is `R@`, not `@`. The bytes sintranx sent for that prompt (frame at 192.878, run 2, below) are
`0d 0a 13 02 00 0a 01 02 52 40 02 00` - the text is `52 40` ("R@").

Run 2 frames (relay clock in seconds; `SABM`-type repeats left out; first two bytes after the flag are the HDLC
address and control):

```
  156.787 SX>D100    7e 01 3f 4e 1f 0c 18 7e
  156.855 D100>SX    7e 01 73 00 64 fb aa 7e
  170.700 D100>SX    7e 09 00 21 13 00 0e 4e 1f 00 64 00 05 04 00 8c 56 21 00 86 e4 4e 1f 00 00 00 64 04 40 04 00 00 41 00 16 ff 07 2a 54 41 44 41 44 4d 00 fe 06 44 31 39 39 39 39 04 02 00 01 e0 8b 7e
  174.552 D100>SX    7e 09 66 21 13 00 0e 4e 1f 00 64 00 00 04 00 8c 5b 21 00 86 e4 4e 1f 00 00 00 64 04 59 04 00 00 41 00 12 ff 07 2a 54 41 44 41 44 4d 00 fe 06 44 31 39 39 39 39 bb f1 7e
  190.932 D100>SX    7e 89 00 21 13 00 0e 4e 1f 00 64 00 06 01 08 8f 4d 21 00 96 84 4e 1f 01 6c 00 64 04 59 01 08 00 00 00 09 01 07 53 59 53 d4 c5 4d 8d 7b 60 7e
  192.878 SX>D100    7e 09 ee 21 13 00 0e 00 64 4e 1f 00 0b 01 08 8f 48 21 00 82 00 00 64 04 59 4e 1f 01 6c 01 08 00 00 00 0e 01 02 0d 0a 13 02 00 0a 01 02 52 40 02 00 88 d3 7e
  193.324 SX>D100    7e 09 22 21 13 00 0e 00 64 4e 1f 00 0c 01 08 8f 47 21 00 82 00 00 64 04 59 4e 1f 01 6c 01 08 00 00 00 3a 01 2e 0d 0a 0d 0a 20 20 20 20 20 20 20 20 20 20 31 20 20 53 59 53 54 45 4d 0d 0a 3d 3d 3d 3e 20 20 20 20 37 36 38 20 20 53 59 53 54 45 4d 0d 0a 13 02 00 0a 01 02 52 40 02 00 56 ca 7e
  215.509 SX>D100    7e 09 66 21 13 00 0e 00 64 4e 1f 00 11 00 06 90 44 21 00 82 94 00 64 04 59 4e 1f 00 e7 00 06 00 00 00 02 fd 00 c3 1b 7e
  264.285 D100>SX    7e 09 88 21 13 00 0e 4e 1f 00 64 00 10 00 08 90 43 21 00 82 94 4e 1f 01 6c 00 64 04 59 00 08 00 00 00 02 09 00 01 b3 7e
  264.286 SX>D100    7e 09 a1 4e 1f b6 64 7e 7e 09 a8 21 13 00 03 00 64 4e 1f 00 10 00 01 90 55 f5 06 7e
```

The link stayed up after this direction (frames kept flowing, sintranx printed no link stop).

## sintranx -> D100 copy: fails, two faults

On sintranx: `COS-CONN-TO-E02 D100` (the real COSMOS CONNECT-TO program, run by sintranx on its ND-100 path).
Done twice (run 1 on a fresh link, run 3 on the link left up by run 2); the same both times.

### Fault 1: the program stops at MON 336B function 12B

```
@COS-CONN-TO-E02 D100
COSMOS CONNECT-TO PROGRAM VERSION - E02 , September 25, 1987
[STOP] TerminalFunction (336B) from an ND-100 program: function 12B (array lengd
[STOP] at P=130623: A=004374 D=000001 T=004402 X=000001 B=004561 L=130552
-- dump COS-CONN-T-001:DUMP --
```

The stop comes after the TADADM exchange with the copy has completed (run 3 frames below: sintranx sends the
`*TADADM` letter for D100 at 283.990, the copy answers at 284.051 and 284.160). The `[STOP]` line is cut at 80
columns on the screen.

### Fault 2: sintranx stops the link on a message for a closed port

About one and two minutes after the program stopped, the copy sends a 6-byte message from port word 0353 to
port word 0175 (run 3; 0140 in run 1). The first one (329.792) sintranx acknowledges and answers. The second
(390.082) it does not: it writes `XMSG link stopped: a message from 100:0353 for port word 0175, which is not
open here: what SINTRAN sends back is not measured` and goes silent. The copy then sends the I-frame 5 times
about 1.0 s apart and after that `7e 01 3f 00 64 2e 09 7e` every 1.0 s, unanswered.

Run 3 frames, complete except the repeated `7e 01 3f 00 64 ...`:

```
  283.990 SX>D100    7e 09 aa 21 13 00 0e 00 64 4e 1f 00 12 04 00 8c 49 21 00 86 e4 00 64 00 00 4e 1f 01 75 04 00 00 41 00 10 ff 07 2a 54 41 44 41 44 4d 00 fe 04 44 31 30 30 31 73 7e
  284.051 D100>SX    7e 09 ca 21 13 00 03 4e 1f 00 64 00 12 00 01 90 53 c5 96 7e 7e 09 cc 21 13 00 0e 4e 1f 00 64 00 11 04 00 8c 4a 21 00 86 40 4e 1f 01 75 00 64 03 53 04 00 00 41 00 08 01 02 00 01 02 02 00 09 32 68 7e
  284.072 SX>D100    7e 09 c1 4e 1f fb 61 7e 7e 09 e1 4e 1f c0 62 7e 7e 09 ec 21 13 00 03 00 64 4e 1f 00 11 00 01 90 54 33 af 7e
  284.093 SX>D100    7e 89 ee 21 13 00 0e 00 64 4e 1f 00 13 04 00 8c 48 21 00 82 84 00 64 03 53 4e 1f 01 75 04 00 00 00 00 09 06 00 1b 00 1c 01 00 ff 00 7d 5e b5 7e
  284.129 D100>SX    7e 09 e1 00 64 e2 73 7e 7e 09 0e 21 13 00 03 4e 1f 00 64 00 13 00 01 90 52 76 00 7e
  284.133 SX>D100    7e 09 01 4e 1f 61 6b 7e
  284.160 D100>SX    7e 09 00 21 13 00 0e 4e 1f 00 64 00 12 04 00 8c 49 21 00 86 40 4e 1f 01 75 00 64 03 53 04 00 00 00 00 18 00 07 05 00 00 64 04 06 1f 03 4b 00 04 00 0b 02 03 08 15 02 01 08 ff 00 15 ec 7e 7e 09 02 21 13 00 0e 4e 1f 00 64 00 13 01 08 8f 40 21 00 92 00 4e 1f 01 75 00 64 04 06 01 08 00 00 00 02 18 00 21 8a 7e
  284.174 SX>D100    7e 09 21 4e 1f 5a 68 7e 7e 09 20 21 13 00 03 00 64 4e 1f 00 12 00 01 90 53 4c 1b 7e 7e 09 41 4e 1f 17 6d 7e 7e 09 42 21 13 00 03 00 64 4e 1f 00 13 00 01 90 52 be 47 7e
  284.238 D100>SX    7e 09 41 00 64 35 7c 7e
  314.255 SX>D100    7e 09 51 4e 1f 82 e8 7e
  329.792 D100>SX    7e 09 44 21 13 00 0e 4e 1f 00 64 00 14 00 06 90 41 21 00 82 54 4e 1f 01 75 00 64 03 53 00 06 00 00 00 02 fd 00 10 82 7e
  329.795 SX>D100    7e 09 61 4e 1f 2c 6e 7e 7e 09 64 21 13 00 03 00 64 4e 1f 00 14 00 01 90 51 cd b0 7e
  329.915 D100>SX    7e 09 61 00 64 0e 7f 7e
  390.082 D100>SX    7e 09 66 21 13 00 0e 4e 1f 00 64 00 15 00 06 90 40 21 00 82 54 4e 1f 01 75 00 64 03 53 00 06 00 00 00 02 fd 00 44 04 7e
  391.065 D100>SX    (same frame)
  392.036 D100>SX    (same frame)
  393.052 D100>SX    (same frame)
  394.028 D100>SX    (same frame)
  396.068 D100>SX    7e 01 3f 00 64 2e 09 7e      then every 1.0 s
```

Run 1 (fresh link) shows the same pattern: program stop, a message from 0353 to port word 0140 at 40.588
answered, the same message at 99.381 not answered, 5 resends, then `7e 01 3f 00 64` every 1.0 s.

## Not done here

Neither fault was fixed (another agent works in ndmonlib and sintranx). What SINTRAN does on a message for a
port that is not open is not measured; sintranx says so in its own message.

## Results

Work done afterwards by an agent for the sintranx session, in ndmonlib (`c937530`, `15c0c68`, `a56bc08`,
`cf1259a`, `2d5bd01`) and NDInsight (`791c7d95`). The rerun against the D100 copy was NOT made (see the end).

### Fault 1: MON 336B function 12B

What COS-CONN-TO-E02 passes, read from its :PROG file (Bank 1 words 130542B-130623B, the file's bytes in
ND order): it asks MON 312 whether 336 is there, then fills function 12B, length 2, array word 1 = 0, array
word 2 = the routine's argument, sets D = 1, and calls MON 336 with A = the list's address.

Measured on lane 2 (SINTRAN III VSX/500 L on nd100x, base pack ND5000.IMG, real FMAC-1408D and
BRF-LINKER-C01; run by the same agent with `tools/image/lane2-nd100.sh`, probe `tools/image/nd100-probes/MONIF.MAC`,
in the MONIB frame: case, N = P+1, A D T X after the call, the four array words after the call), on the
console, a line with 7-bit characters:

```
A N 000356 000001 000000 000000  000000 000000 000005 000044   12B len 2 [0, 0]
B N 000356 000001 000000 000000  000000 000001 000005 000044   12B len 2 [0, 1]
C N 000356 000001 000000 000000  000001 000000 000005 000044   12B len 2 [1, 0]
D N 000356 000001 000000 000000  000001 000001 000005 000044   12B len 2 [1, 1]
E N 000356 000001 000000 000000  000000 000000 000005 000044   12B len 2 [0, 0] again
F N 000354 000001 000000 000000  000000 000000 000005 000044   12B len 1
G N 000354 000001 000000 000000  000000 000000 000005 000044   12B len 0
H N 000356 000001 000000 000000  000000 000002 000005 000044   12B len 2 [0, 2]
I N 000356 000001 000000 000000  000007 000000 000005 000044   12B len 2 [7, 0]
```

Every length-2 case: P+1 with 356B NOT 8 BITS CHARACTER LENGTH, array and D T X kept; length 0 or 1: 354B.
ndmonlib `c937530` answers so (`mon_work_336B_Terminal`; a line with 8-bit characters stops by name);
`test_calling` 4 checks failed before. YAML 336B updated in both copies.

### Fault 2: a message for a port that is not open

The 6-byte message is D100's TADADM poll of a TAD: body `00 00 00 02 fd 00` (the FD poll), role 54h (type
XMTHI on receipt), from port word 0353 on system 100, to the dead CONNECT-TO's TAD port on sintranx, about
every 60 s. Run 2 shows sintranx sending the same body to D100 (215.509).

What a real SINTRAN does with data for a closed port: no lane-2 measurement exists. Captures between real
systems (NDInsight `SINTRAN/XMSG/DOC/captures/TRIO-SEQUENCE-2026-08-11/FINDINGS.md`, decoded lists `seq.txt`
and `allpairs.txt`; read in the decoded lists, the pcap bytes not decoded again) show a subtype-07 error frame,
Flags1 the refused frame's own, Flags2 FFEDh (XEIMA), and no acknowledgement. libxmsg's node does the same
(`reject_closed_ports`), and so did RetroServer (`retroserver-sintranx-2026-12-08.md` row 13).

NOT FIXED. ndmonlib runs the libxmsg node with `reject_closed_ports` off, because only the kernel knows
which ports are open; the node has acknowledged the frame before the kernel sees it, and libxmsg has no call
for the host to send an error frame. Sending the real answer needs a libxmsg change (a host "is this port
open" callback, or a call that sends the error frame). Asked of the libxmsg owner in ndmonlib BUGS.md M79
item 6. Until then sintranx still stops the link, now with a text that names what SINTRAN sends.

### The "R@" prompt

Correct. On lane 2, real SINTRAN B sent `0d 0a 13 02 00 0a 01 02 52 40 02 00` for the prompt of a CONNECT-TO
session (`connect-to-remote-lane2-2026-12-08.md`, 864.776), and real D100 sent `"R@" 02 00` to libxmsg's
TAD (`tad-del-keys-2026-12-07.md`). sintranx's bytes are the same.

### Not done

- The rerun of `COS-CONN-TO-E02 D100` against the D100 copy: building sintranx with the new ndmonlib needs
  either the pin moved in `~/repos/sintranx` (another agent works there) or a copy of the repository in a
  scratch folder (against the owner's rule never to build in a copy). Neither was done.
- 336B function 12B on a line with 8-bit characters (stops by name).
