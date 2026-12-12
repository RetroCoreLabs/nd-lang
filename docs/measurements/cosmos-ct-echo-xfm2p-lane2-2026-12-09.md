# C-T: echo of RETURN, and 200B XFM2P on the ND-100 door, on lane 2 (2026-12-09)

What was run: SINTRAN III VSX/500 L on nd100x (lane 2), a private copy of the base pack (`ND5000.IMG`, only
read), logged in as SYSTEM on terminal 1, by an AI session in WSL; no real ND hardware. ND-100 probes made with
`tools/image/lane2-nd100.sh` (the real FMAC-1408D and BRF-LINKER C01 of the pack; every probe 0 diagnostics).
CONNECT-TO again with `tools/image/lane2-cosmos-user.sh ct` (the same results as
`cosmos-user-commands-lane2-2026-12-09.md` section 1). The probe sources were scratch files and are not kept;
what each one did is written below.

sintranx: master d2191b3 built with ndmonlib's working tree (`make NDMONLIB=... BUILD_DIR=...`), a copy of the
test root with XMSG system 100 LANE2, `--mon-log`.

## 1. The CR LF after a command typed at `C-T:`

Raw console bytes, `HELP,,,` and RETURN typed at `C-T: `:

- lane 2: `C-T: HELP,,,\r\nThe ASCII character ...`
- sintranx: `C-T: HELP,,,The ASCII character ...`

The same for `LIST-LOCAL-CHARACTER` (lane 2 `\r\n\r\n`, sintranx `\r\n`) and `LIST-SYSTEMS` (lane 2
`LIST-SYSTEMS\r\nSYSTEM-NAME: `, sintranx `LIST-SYSTEMSSYSTEM-NAME: `).

What the program does in sintranx (MON log): 4B SetBreak T 1 A 1 and 3B SetEcho T 1 A 1 (both tables 0),
300B, 307B (no wait off), 277B, writes `CR LF C-T: ` with 2B, then reads with 1B one byte at a time: `H` 110B,
`E` 305B, ... RETURN 215B. The next call is 2B of `T`: no monitor call between the RETURN and the answer.

Lane 2 probes, `AB` and RETURN typed for each read:

| Probe | Before the read loop (1B on device 1 until RETURN) | Echo seen | Bytes 1B gave |
|---|---|---|---|
| MONEC/MONED case 1, 5 | 4B 1, 3B 1 | `AB` | 101 102 215 |
| MONEC/MONED case 2 | 4B 1, 3B 0 | `AB\r` (CR, no LF) | 101 102 215 |
| MONEC/MONED case 3 | 4B 0, 3B 1 | `AB` | 101 102 215 |
| MONEC/MONED case 4 | 4B 1, 3B 2 | `AB\r` | 101 102 215 |
| MONEF | 303B, 302B, then 4B 1, 3B 1 | `AB` | - |
| MONEG | 4B 1, 3B 1, then 300B (a handler) | `AB` | - |
| MONEH | 4B 1, 3B 1, then 277B | `AB` | - |
| MONEI | 303B, 302B, 4B 1, 3B 1, 300B, 277B | `AB` | - |

So with the program's own settings SINTRAN echoes no CR and no LF for RETURN, and 1B gives RETURN as 215B, as
in sintranx. **The extra CR LF on lane 2 is not the terminal driver's echo and not a 1B difference.** Where it
comes from is not found: the program writes it on lane 2 and not in sintranx with no monitor call in between, so
an answer given earlier must send the program another way. Not yet compared: the answers of 16B, 263B, 262B,
214B, 44B, 230B, 312B, 332B, 321B and the XMSG calls before the prompt. Open (`src/docs/not-implemented-stops.md` in the sintranx repository
outstanding item, `src/docs/cosmos-coverage.md` in the sintranx repository item 3).

## 2. 200B XFM2P on the ND-100 door

Probe MONMP: XFOPN, XFP2M of the port, print the magic, XFM2P of it, XFCLS, XFM2P again (X 0 loaded). MONMQ
the same with X 012345B loaded for XFM2P. N = back at P+1; then A D T X.

```
MONMP   000144 001771
        N 000007 000144 000001 000331
        N 000144 001771 177755 000000
MONMQ   000144 001703
        N 000007 000144 000001 000331
        N 000144 001703 177755 012345
```

- A closed port: P+1, T 177755B (XEIMA), A D X as loaded. Built in ndmonlib 151d36b.
- A local open port: T 1, A the port, D 144B, **X 000331B** both times, where ndmonlib gives 177776B (the value
  the ND-500 door 513B gave in G513K). What 331B is was not found: ndmonlib BUGS M110, open.

The real COS-CONN-TO-E02 at `C-T: LIST-SYSTEMS` asks XFM2P of 000144B 000001B: port field 0, a system. That was
not measured here. With only the closed-port case built, sintranx took it as a closed port and printed
`SYSTEM MALFUNCTION:  (See supervisor / LISYST : 7)` / `Invalid magic number or destination port closed`, which
lane 2 does not print; so ndmonlib ea84e00 stopped on it by name. Section 3 measures it.

## 3. XFM2P of a port-0 magic number, and what X 331B is

Probe MONMR (`tools/image/nd100-probes/MONMR.MAC`, run with `tools/image/lane2-nd100.sh`, a private pack copy, user
SYSTEM, background program on terminal 1): XFOPN, XFP2M, then XFM2P of four magic numbers with port field 0, of the
open port, and XFCLS. Each line: case, N = back at P+1, then A D T X.

```
A N 000007 000000 000001 000000      XFOPN: port 7
B N 000144 001701 000001 000000      XFP2M
C N 000000 000144 000003 177777      XFM2P A 144B D 1 X 12345B (what COS-CONN-TO-E02 asks at LIST-SYSTEMS)
D N 000000 000144 000003 177777      XFM2P A 144B D 0
E N 000000 000145 000003 177777      XFM2P A 145B D 1 (another system)
F N 000000 000000 000003 177777      XFM2P A 0 D 1 (system 0)
G N 000007 000144 000001 000331      XFM2P of the open port, X 0
H N 000007 000000 000001 000000      XFCLS
```

Port field 0: T 3, A 0, D the system (the high word as given), X 177777B, whatever X held.

X 331B, read in the carved kernel routine MFM2P (XMSG-KERNEL-L03 126774B-127046B, disassembled from
NDInsight `SINTRAN/XMSG/DOC/COSMOS-RE/ENNS0-Startup-RE-2026-07-23/xmsg-L-binaries/XMSG-KERNEL-L03.BPUN` with
`nd100-dis`): port field 0 stores -1 in the X slot of the caller's registers, A 0, D the system, status 3
(126777B-127006B); a remote system X -1, T 1 (127035B); a local port whose block word 2 is 0 gives X -2
(127015B); otherwise X = (word 2 - the word at 004020B) / 26B (127017B-127025B: SUB I, then RDIV by 26B, the size
of an RT description). (BAK01 023337B - DUMMY 012071B) / 26B = 4774 / 22 = 217 = 331B exactly (both addresses from
the L07 SYMBOL-2-LIST): X is the RT index of the port owner's RT description, DUMMY being index 0. The word at
004020B itself was not read (it is in SINTRAN's memory, not in the kernel image); 012071B is what makes the
measured 331B come out. T is 2 when bit 6 of the port block's word 1 is set (127027B), a privileged owner; not
measured. Built in ndmonlib d1b7fb8 (BUGS M110, fixed).

## 4. A secure XSLET to `*TADADM` on a system that is not defined

Probe MONMS (`tools/image/nd100-probes/MONMS.MAC`): the letter COS-CONN-TO-E02 sends at `C-T: CONNECT-TO NOSUCH`,
`00 41 00 12 FF 07 "*TADADM" 00 FE 06 "NOSUCH"` (22 bytes), with XFSND T 003014B (XFROU + XFSEC), then XFRCV with
XFWTF on the sending port and XFREA:

```
D N 000001 000000 000001 000007      XFSND 3014B: T 1
E N 021651 161610 000002 000026      XFRCV+XFWTF: T 2 (XMROU), D the message, X 26B (22 bytes)
F N 000266 000026 000001 000000      XFREA 26B
  000041 000022 177407 025124 040504 040504 046400 177006 047117 051525 041510
```

The letter came back whole to the sending port with byte 1 = 041B = 33 = XRUKS ("Unknown remote system name or
number"), every other byte as sent: the same as the non-secure letter measured with CHATSV
(`xmsg-chat-chain-lane2-2026-12-06.md`). (Case G, XFREL of A from E, gave 177772B: A of XFRCV is not the message;
a mistake in the probe, not a measurement.) Built in ndmonlib d1b7fb8.

## 5. Where the CR LF after a `C-T:` command comes from

CONNECT-TO run again on lane 2 with `ND100X_GUEST_MON_TRACE=1` (`lane2-cosmos-user.sh ct`), the trace of every
level-1 MON call read in order around `HELP,,,`. COS-CONN-TO-E02 writes `CR LF C-T: ` with 2B (P=134726B), then
calls 1B at P=134717B. The next calls are not the program's: 4B (P=026106B) and 3B (P=026107B), then 1B at
P=027153B (B=144200B, D=026125B, X=000241B) read `H` `E` `L` `P` `,` `,` `,` RETURN (215B), and 2B at
P=027011B wrote 215B and 012B, the CR LF. Then the program's own 1B at P=134717B gave `E` `L` `P` `,` `,` `,`
215B. The same reader (P=027153B, B=144200B) is the one that reads every line typed at `@` in this trace (at
the log-in and at each command), so it is SINTRAN's own line reader, running while the program waits in its
1B. The CR LF is written by that reader, not by the program and not by the terminal echo.

Answered in section 6: no earlier call sets it up; the program's 1B is on device 0, and SINTRAN III reads the line with MONED.

## 6. Found: 1B on device 0 runs SINTRAN III's MONED

The run of section 5 again with nd100x's trace that now also logs each call's return (`[GRET ...]` lines),
`lane2-cosmos-user.sh ct`, a private copy of the pack, by an AI session in WSL; and once more with the C-T:
commands typed in lower case (`help,,,`, `list-systems`). No real ND hardware.

What the trace shows, in order, for `HELP,,,` at `C-T: `:

- The program's read is **1B with T 0: device 0**, not the terminal (P=134717B is the return address; the
  MON is at 134716B). Its first 1B at the start of the program (also T 0) gave 215B at once: the CR of the
  `@COS-CONN-TO-E02` command line.
- Then, on the same RT description, 4B A 1 T 1 (return address 026106B), 3B A 1 (026107B), 1B T 1 for each
  byte typed (027153B, the bytes 110B 305B 314B 120B 254B 254B 254B 215B), and 2B of 215B and 012B (027011B).
- Then the program's 1B T 0 calls return 305B 314B 120B 254B 254B 254B 215B. The program's first 1B has no
  return line: it is the call that waited while the line was read, and the `H` it gave is not in the trace.
  So the program does get the line from its first byte; "from its second byte" in section 5 was the missing
  return line.

The addresses are in 013-S3SCP (base 026000B; trace P is the return address): 026105B MON 4, 026106B MON 3,
027152B MON 1, 027010B MON 2. They are MONED (026056B: `SAT 1`, then EDIT 026060B with T 1), the line
editor of the `@` prompt, and its character reader ETCI 027127B; written up from the carve in NDInsight
`tools/sintran-segment-carver/versions/L-VSX-500/re/command-processor/S3CP-PARSER/EDIT.md` (sections 1-3) and
`TCI-ETCI.md`. EDIT 026072B: with T 1 and A 0 it goes to 026103B: insert mode off, MON 4 A 1, MON 3, the
old line kept, then the loop: ETCI reads a byte with MON 1 on device 1, masks it to 7 bits, makes `a`-`}`
upper case (027170B) unless two bits of the terminal record are set, and at RETURN prints CR LF through
CRLF 026750B. **So no earlier call of the program sets this up: SINTRAN III reads a line with MONED whenever an
ND-100 program reads device 0 after its command line.** The CR LF after a C-T: command is MONED's.

In lower case: the screen shows `C-T: help,,,` then CR LF; ETCI's 1B got 350B 145B 154B 360B 254B 254B 254B
215B and the program's 1B gave 305B 314B 120B ... (the `E` after `H` in upper case, with even parity), so the
line goes to the program in upper case and the echo keeps what was typed.

Built in ndmonlib c6f205f (BUGS M112, test test_nd100_device0_line_reader, 2 checks failed before, 0 after):
`mon_1B_InByte.c` moned_read_line. MONED's control keys (EDIT.md section 3), ESCAPE while it reads and a line
reaching index 150B stop by name (`not-implemented-stops.md` row 24).

sintranx (master, built with `make NDMONLIB=~/repos/ndmonlib BUILD_DIR=...`, ndmonlib's working tree with
c6f205f; a copy of the test root; MCP port 5913, no window), the bytes of each block from `C-T: <command>` to
the next `C-T:`, against lane 2:

| Typed at C-T: | Bytes | Equal |
|---|---|---|
| `HELP,,,` | 426 | yes |
| `help,,,` | 426 | yes (against the lower-case lane-2 run) |
| `LIST-LOCAL-CHARACTER` | 64 | yes |
| `CONNECT-TO NOSUCH` | 86 | yes |
| `XYZZY` | 31 | yes |
| `LIST-SYSTEMS` | - | the same up to the table; the table's row is the test root's own system (900 SINTRANX, TADADM not started) against lane 2's 100 LANE2 |
| `EXIT` | - | no: lane 2 `C-T: EXIT\r\n\r\n@`, sintranx `C-T: EXIT\r\n\r@` (`cosmos-coverage.md` item 1) |
