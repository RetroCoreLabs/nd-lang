# CONNECT-TO between two linked lane-2 SINTRANs: every frame (2026-12-08)

For sintranx BUGS S62: ndmonlib's XROUT (`src/support/mon_xrout.c`, `forward_remote`) stops with
"XROUT: a secure XSLET to *TADADM on system 901: not measured". This file is that case, measured: a
program on system A sends a secure XSLET to `*TADADM` on a linked system B. The program is the real
CONNECT-TO (`COS-CONN-TO-E02`). Measured by Claude for the owner on lane 2; no real ND hardware.

## Setup

- Two lane-2 machines: SINTRAN III VSX/500 L, XMSG kernel and XMSG-COMMAND 210373M (Release M), on
  nd100x (checkout 0e4ab46, binary built 2026-12-06), the machine of `tools/image/lane2-lib.sh`
  (`lane2_machine_ini`, CPU ND120CX), each on its own copy of `ND5000.IMG` (md5 `7fa5fbba...`, the
  original only read) with `(SYSTEM)COS-CONN-TO-E02:PROG` put on (the file from the earlier TAD runs,
  md5 `e97354d9...`). Console: `tools/image/nd-session.sh`, user SYSTEM on terminal 1. Guest MON trace on
  (`ND100X_GUEST_MON_TRACE=1`) on both machines. SINTRAN's clock: 16 DECEMBER 1988.
- **A = system 100** (name LANEA), `[controller.hdlc.1]` mode client to 127.0.0.1:5894.
  **B = system 200** (name LANEB), `[controller.hdlc.1]` mode server on port 5893.
  Between them a throw-away TCP relay (5894 -> 5893) that wrote every TCP read with its time and
  direction, in hex. Frames below are those bytes, split at the `7E` flags, `7D` escapes undone, FCS
  shown last. The relay and the scripts were not kept.

## 1. Where the system number lives, and how B got 200

**The XMSG local system number is SINTRAN's CPU number (SYSNO). Measured:**

- Fresh boot of the unchanged pack, before any XMSG command: `DEFINE-LOCAL-SYSTEM 200` (and `102`)
  answered `XMSG Routing/Naming error: Local system number already defined`; `DEFINE-LOCAL-SYSTEM 100`
  answered `Ok`. `LIST-SYSTEMS` (blank XROUT system, blank system) listed one entry, Sysno 100, access
  `*----O`. The boot banner says `CPU NUMBER: 100`.
- After the pack copy's CPU number was changed to 200 (below), the first `LIST-SYSTEMS` after boot,
  before any DEFINE command, listed Sysno 200 `*----O`, and `DEFINE-LOCAL-SYSTEM 200` answered `Ok`.

So "the pack defines none" (earlier files) is wrong: the pack's CPU number is already the local system
number at boot. Where XROUT reads it from (SYSNO in memory, or elsewhere) is NOT MEASURED; that it
follows the CPU number is measured.

On the pack the CPU number is held in the resident data page (`SYSNO`=004051B, `FCPUN`=004414B), in
two disk copies: segment 44 `S3IDPIT` (SEGFIL0 page 1019) and segment 53 `S3SDPIT` (SEGFIL0 page 64),
plus `33CPN` in `SYMBOL-2-LIST:SYMB`; read with `ndtool --cpu-identity` (norskdata-ndfs).

**Confirmed by carving the segments (2026-12-08).** `ndtool --export-segment S3IDPIT` and `S3SDPIT` on a
copy of the lane-2 pack (md5 `7fa5fbba...`), and on a second copy after `ndtool --set-cpu 200`. Both
segments load at 004000B (NDInsight `tools/sintran-segment-carver`, `044-S3IDPIT.meta.json` and
`053-S3SDPIT.meta.json`), so word 004051B is segment word 51B (byte 0x52) and word 004414B is segment word
414B (byte 0x218):

| Segment | SEGFIL0 page | Disk page | `SYSNO` 004051B, pack as shipped | `FCPUN` 004414B, as shipped | both after `--set-cpu 200` |
|---|---|---|---|---|---|
| 44 `S3IDPIT` (image of DPIT) | 1019 | 1147 | 000144B (100) | 000144B (100) | 000310B (200) |
| 53 `S3SDPIT` (save of DPIT) | 64 | 192 | 000144B (100) | 000144B (100) | 000310B (200) |

Byte offsets in the pack file (page x 2048 + offset): `S3IDPIT` 2349138 (`SYSNO`) and 2349592 (`FCPUN`);
`S3SDPIT` 393298 and 393752. `33CPN` reads 0 on the pack as shipped and 200 after `--set-cpu 200`. The
symbol values `SYSNO`=004051B and `FCPUN`=004414B are those `ndtool --cpu-identity` reads from
`SYMBOL-1-LIST:SYMB` / `SYMBOL-2-LIST:SYMB` of this pack.

The carved set kept in NDInsight (`versions/L-VSX-500/segments/044-S3IDPIT.bin`, `053-S3SDPIT.bin`) is from
another pack: word 004051B holds 000146B (102) and word 004414B holds 051366B there. So in that pack
004414B is not a CPU number copy; whether its symbol list puts `FCPUN` at 004414B too was not checked.

**What was patched on B's copy, and why:** `ndtool -f <B copy> --set-cpu 200` - CPU number 100 -> 200 in
both copies, `33CPN` 0 -> 200, and the directory stamp (page 0: "entered, system number 100") cleared.
CPU type stayed 110. Why the stamp matters, measured first: booting the unchanged pack with the PROM
number instead (`ND100X_CPU_NUMBER=200`) gave `CPU NUMBER: 200` but `DIRECTORY ENTERED BY ANOTHER
SYSTEM` / `NO MAIN DIRECTORY` at boot, and `ENTER-DIRECTORY PACK-ONE,DISC-75MB-1,0` answered the same:
the pack was left entered by system 100. A's copy was not changed.

## 2. The XMSG-COMMAND setup on each machine

`SET-AVAILABLE`, then in XMSG-COMMAND, with the answers seen:

| Machine | Command | Answer |
|---|---|---|
| both | `DEFINE-LOCAL-SYSTEM <own>` | `*- WARNING: You can now bypass system protection mechanisms -*`, `Ok` |
| B | `DEFINE-REMOTE-NAME 200,LANEB,200` | `Ok` |
| A | `DEFINE-REMOTE-NAME 100,LANEA,100` | `Ok` |
| both | `START-LINK,1360,,,-1,,` | `Ok`, then `** XROUT: Link started, LUN 1360B **` |
| B | `DEFINE-REMOTE-NAME 100,LANEA,100` (link up) | `XMSG Routing/Naming error: Caller was not privileged` |
| B | `DEFINE-REMOTE-NAME 200,LANEA,100` | `Ok` |
| B | `DEFINE-FRIEND-SYSTEM`, `System? LANEA` | `Ok` |
| A | `DEFINE-REMOTE-NAME 100,LANEB,200`, `DEFINE-FRIEND-SYSTEM` `LANEB` | `Ok`, `Ok` |
| both | `EXIT`, then `START-TADADM` | `@` |

- The first field of DEFINE-REMOTE-NAME is the XROUT system that keeps the name, not the system named:
  `100,LANEA,100` on B asked XROUT 100 (on A, not a friend yet) and was refused. Before the link was up
  a remote XROUT answered `XMSG Kernel error: Remote system is not accessible`.
- The privilege from DEFINE-LOCAL-SYSTEM lasts for one XMSG-COMMAND run: after `EXIT` and a new
  XMSG-COMMAND, `DEFINE-REMOTE-NAME` answered `Caller was not privileged` until `DEFINE-LOCAL-SYSTEM`
  was typed again.
- Link start on the wire (B started first): B sent SABM `01 3F 00 C8` once a second, A sent
  `01 3F 00 64`, then UA `01 73 00 C8` (B), UA `01 73 00 64` (A), RR `09 01 00 C8` (B), RR
  `09 01 00 64` (A). The info field is the sender's own system number.
- The frames of the DEFINE-REMOTE-NAME / DEFINE-FRIEND-SYSTEM commands crossed before the capture
  below starts; they were not decoded here: NOT DECODED. In particular whether a reachability
  exchange (subtype 19h/13h) happened is in those frames, not below.

## 3. The console of A

```
@COS-CONN-TO-E02
C-T: CONNECT-TO LANEB

=== CONNECTION ESTABLISHED ===
    TAD LOGICAL UNIT NO: 768
    LOCAL CHARACTER IS : 0 (ascii value)
    (Allowed idle time: 1 minute)
<ESCAPE>
 09.38.31     16 DECEMBER   1988
 SINTRAN III - VSX/500 L
--- RETROCORE EMULATED L ---

ENTER SYSTEM
PASSWORD:
OK
(Allowed idle time: 30 minutes)
R@WHO-IS-ON

          1  SYSTEM
===>    768  SYSTEM
        670  SYSTEM
R@LOGOUT
 09.38.44     16 DECEMBER   1988
--EXIT--
(Allowed idle time: 1 minute)


-- CONNECTION TIMEOUT --
To ensure that the TADs are available to active users,
a TAD not logged in cannot be held for more than 1 minute.


-- DISCONNECTED FROM: LANEB --
Returning to: LANEA , as user: SYSTEM
@
```

(The line ends were read through nd-session's text cleaner, not as raw bytes.)

## 4. Every frame, connect to disconnect

Format per line: relay time (s), direction, address + control | SINTRAN header (`21 13`, subtype,
destination node, source node, Flags1, length word, checksum) | sub-header (`21 00`, frame flags, role,
destination system, destination port word, source system, source port word, XMCSM) | body, then FCS.
Node 100 = `00 64`, node 200 = `00 C8`. Short frames (`09 xx <node>`) and the 89/07 address bytes are
link level and are not decoded here: NOT VALIDATED. Every frame from the first letter to the last is
here, in order; nothing was left out.

Ports: `0571` = CONNECT-TO's port on A; `04D5` = TADADM's port on B (it is where B's XROUT forwarded the
letter, and the sender of the answer); `0568` = the TAD on B (TADADM's answer names `00 C8 05 68`).

```
854.155 A>B 89 22 | 21 13 00 0e 00 c8 00 64 00 04 04 00 d9 ae | 21 00 86 e4 00 c8 00 00 00 64 05 71 04 00 | 00 41 00 11 ff 07 2a 54 41 44 41 44 4d 00 fe 05 4c 41 4e 45 42   fcs 2633
854.255 B>A 09 42 | 21 13 00 03 00 64 00 c8 00 04 00 01 dd b8   fcs 5e1b
854.255 B>A 09 44 | 21 13 00 0e 00 64 00 c8 00 04 04 00 d9 ae | 21 00 86 40 00 64 05 71 00 c8 04 d5 04 00 | 00 41 00 08 01 02 00 00 02 02 00 0a   fcs 2c3e
854.356 A>B 09 64 | 21 13 00 03 00 c8 00 64 00 04 00 01 dd b8   fcs afc9
854.356 A>B 89 66 | 21 13 00 0e 00 c8 00 64 00 05 04 00 d9 ad | 21 00 86 84 00 c8 04 d5 00 64 05 71 04 00 | 00 00 00 09 06 00 1b 00 1c 01 00 ff 00   fcs 07b9
854.456 B>A 09 86 | 21 13 00 03 00 64 00 c8 00 05 00 01 dd b7   fcs 9364
854.456 B>A 09 88 | 21 13 00 0e 00 64 00 c8 00 05 04 00 d9 ad | 21 00 86 40 00 64 05 71 00 c8 04 d5 04 00 | 00 00 00 18 00 07 05 00 00 c8 05 68 1f 03 4c 00 00 00 0b 02 03 00 15 02 01 08 ff 00   fcs 37cc
854.456 B>A 09 8a | 21 13 00 0e 00 64 00 c8 00 06 01 08 dc a4 | 21 00 92 00 00 64 05 71 00 c8 05 68 01 08 | 00 00 00 02 18 00   fcs 2a10
854.557 A>B 07 c8 | 21 13 00 03 00 c8 00 64 00 05 00 01 dd b7   fcs ec5d
854.557 A>B 09 ca | 21 13 00 03 00 c8 00 64 00 06 00 02 dd b5   fcs 9570
854.557 A>B 89 cc | 21 13 00 0e 00 c8 00 64 00 06 01 08 dc a4 | 21 00 86 84 00 c8 05 68 00 64 05 71 01 08 | 00 00 00 0f 0c 01 08 0d 02 00 00 0f 01 1b 1f 03 4c 01 04   fcs 2508
854.657 B>A 09 ec | 21 13 00 03 00 64 00 c8 00 06 00 01 dd b6   fcs 9b7f
854.757 A>B 09 e1 00 64   fcs e273
859.164 A>B 09 ee | 21 13 00 0e 00 c8 00 64 00 07 00 08 dd a3 | 21 00 82 94 00 c8 05 68 00 64 05 71 00 08 | 00 00 00 02 08 00   fcs b86d
859.265 B>A 09 0e | 21 13 00 03 00 64 00 c8 00 07 00 01 dd b5   fcs 0e3f
859.265 B>A 09 00 | 21 13 00 0e 00 64 00 c8 00 07 00 08 dd a3 | 21 00 86 00 00 64 05 71 00 c8 05 68 00 08 | 00 00 00 02 20 00   fcs ed49
859.265 B>A 09 02 | 21 13 00 0e 00 64 00 c8 00 08 01 08 dc a2 | 21 00 96 00 00 64 05 71 00 c8 05 68 01 08 | 00 00 00 02 16 00   fcs 113d
859.365 A>B 09 40 | 21 13 00 03 00 c8 00 64 00 07 00 01 dd b5   fcs e66a
859.365 A>B 09 42 | 21 13 00 03 00 c8 00 64 00 08 00 02 dd b3   fcs 1c1a
859.365 A>B 09 44 | 21 13 00 0e 00 c8 00 64 00 08 01 08 dc a2 | 21 00 96 94 00 c8 05 68 00 64 05 71 01 08 | 00 00 00 02 17 00   fcs df7c
859.465 B>A 09 64 | 21 13 00 03 00 64 00 c8 00 08 00 01 dd b4   fcs 3653
859.566 A>B 09 61 00 64   fcs 0e7f
859.666 B>A 09 66 | 21 13 00 0e 00 64 00 c8 00 09 01 08 dc a1 | 21 00 92 00 00 64 05 71 00 c8 05 68 01 08 | 00 00 00 02 16 00   fcs d756
859.766 A>B 09 86 | 21 13 00 03 00 c8 00 64 00 09 00 01 dd b3   fcs 4272
859.766 A>B 09 88 | 21 13 00 0e 00 c8 00 64 00 09 01 08 dc a1 | 21 00 96 94 00 c8 05 68 00 64 05 71 01 08 | 00 00 00 02 17 00   fcs a986
859.867 B>A 09 a8 | 21 13 00 03 00 64 00 c8 00 09 00 01 dd b3   fcs c1f1
859.867 B>A 09 aa | 21 13 00 0e 00 64 00 c8 00 0a 01 08 dc a0 | 21 00 96 00 00 64 05 71 00 c8 05 68 01 08 | 00 00 00 78 00 04 03 01 00 00 00 03 01 01 01 5c 0d 0a 20 30 39 2e 33 38 2e 33 31 20 20 20 20 20 31 36 20 44 45 43 45 4d 42 45 52 20 20 20 31 39 38 38 0d 0a 20 53 49 4e 54 52 41 4e 20 49 49 49 20 2d 20 56 53 58 2f 35 30 30 20 4c 0d 0a 2d 2d 2d 20 52 45 54 52 4f 43 4f 52 45 20 45 4d 55 4c 41 54 45 44 20 4c 20 2d 2d 2d 0d 0a 13 02 00 02 01 08 0d 0a 45 4e 54 45 52 20 02 00   fcs b106
859.967 A>B 09 ca | 21 13 00 03 00 c8 00 64 00 0a 00 01 dd b2   fcs 7e9c
860.067 B>A 09 c1 00 c8   fcs bf1f
864.074 A>B 89 cc | 21 13 00 0e 00 c8 00 64 00 0a 01 08 dc a0 | 21 00 96 84 00 c8 05 68 00 64 05 71 01 08 | 00 00 00 09 01 07 53 59 53 d4 c5 4d 8d   fcs c7c9
864.174 B>A 09 ec | 21 13 00 03 00 64 00 c8 00 0a 00 01 dd b2   fcs 8f4e
864.174 B>A 89 ee | 21 13 00 0e 00 64 00 c8 00 0b 01 08 dc 9f | 21 00 96 00 00 64 05 71 00 c8 05 68 01 08 | 00 00 00 0b 01 02 0d 0a 13 02 00 03 0e 01 00   fcs 1c6d
864.274 A>B 09 0e | 21 13 00 03 00 c8 00 64 00 0b 00 01 dd b1   fcs df29
864.274 A>B 09 00 | 21 13 00 0e 00 c8 00 64 00 0b 01 08 dc 9f | 21 00 96 94 00 c8 05 68 00 64 05 71 01 08 | 00 00 00 02 21 00   fcs 0f1a
864.375 B>A 09 20 | 21 13 00 03 00 64 00 c8 00 0b 00 01 dd b1   fcs 5caa
864.375 B>A 09 22 | 21 13 00 0e 00 64 00 c8 00 0c 01 08 dc 9e | 21 00 92 00 00 64 05 71 00 c8 05 68 01 08 | 00 00 00 12 01 0a 50 41 53 53 57 4f 52 44 3a 20 00 03 01 ff 02 00   fcs b89b
864.475 A>B 09 42 | 21 13 00 03 00 c8 00 64 00 0c 00 01 dd b0   fcs f3ea
864.475 A>B 89 44 | 21 13 00 0e 00 c8 00 64 00 0c 01 08 dc 9e | 21 00 96 84 00 c8 05 68 00 64 05 71 01 08 | 00 00 00 03 01 01 8d   fcs 1b4e
864.575 B>A 09 64 | 21 13 00 03 00 64 00 c8 00 0c 00 01 dd b0   fcs 0238
864.575 B>A 89 66 | 21 13 00 0e 00 64 00 c8 00 0d 01 08 dc 9d | 21 00 96 00 00 64 05 71 00 c8 05 68 01 08 | 00 00 00 13 01 02 0d 0a 00 03 01 01 01 02 4f 4b 13 02 00 06 0e 01 01   fcs dbce
864.676 A>B 09 86 | 21 13 00 03 00 c8 00 64 00 0d 00 01 dd af   fcs bf85
864.676 A>B 09 88 | 21 13 00 0e 00 c8 00 64 00 0d 01 08 dc 9d | 21 00 96 94 00 c8 05 68 00 64 05 71 01 08 | 00 00 00 02 21 00   fcs e3a8
864.776 B>A 09 a8 | 21 13 00 03 00 64 00 c8 00 0d 00 01 dd af   fcs 3c06
864.776 B>A 09 aa | 21 13 00 0e 00 64 00 c8 00 0e 01 08 dc 9c | 21 00 96 00 00 64 05 71 00 c8 05 68 01 08 | 00 00 00 0e 01 02 0d 0a 13 02 00 0a 01 02 52 40 02 00   fcs 4052
864.876 A>B 09 ca | 21 13 00 03 00 c8 00 64 00 0e 00 01 dd ae   fcs 836b
864.976 B>A 09 c1 00 c8   fcs bf1f
866.379 B>A 09 cc | 21 13 00 0e 00 64 00 c8 00 0f 00 06 dd 9d | 21 00 82 54 00 64 05 71 00 c8 04 d5 00 06 | 00 00 00 02 fd 00   fcs 1228
866.479 A>B 09 ec | 21 13 00 03 00 c8 00 64 00 0f 00 01 dd ad   fcs 68a7
866.580 B>A 09 e1 00 c8   fcs 841c
867.982 A>B 09 ee | 21 13 00 0e 00 c8 00 64 00 0e 01 08 dc 9c | 21 00 96 84 00 c8 05 68 00 64 05 71 01 08 | 00 00 00 0c 01 0a d7 48 cf 2d c9 53 2d cf 4e 8d   fcs c2d0
868.083 B>A 09 0e | 21 13 00 03 00 64 00 c8 00 0e 00 01 dd ae   fcs 38c0
868.083 B>A 09 00 | 21 13 00 0e 00 64 00 c8 00 10 01 08 dc 9a | 21 00 96 00 00 64 05 71 00 c8 05 68 01 08 | 00 00 00 50 01 43 0d 0a 0d 0a 20 20 20 20 20 20 20 20 20 20 31 20 20 53 59 53 54 45 4d 0d 0a 3d 3d 3d 3e 20 20 20 20 37 36 38 20 20 53 59 53 54 45 4d 0d 0a 20 20 20 20 20 20 20 20 36 37 30 20 20 53 59 53 54 45 4d 0d 0a 00 13 02 00 0a 01 02 52 40 02 00   fcs 6448
868.183 A>B 09 20 | 21 13 00 03 00 c8 00 64 00 10 00 01 dd ac   fcs 51b5
868.283 B>A 09 21 00 c8   fcs 1e16
872.089 A>B 89 22 | 21 13 00 0e 00 c8 00 64 00 0f 01 08 dc 9b | 21 00 96 84 00 c8 05 68 00 64 05 71 01 08 | 00 00 00 09 01 07 cc cf 47 cf 55 d4 8d   fcs 0c66
872.190 B>A 09 42 | 21 13 00 03 00 64 00 c8 00 0f 00 01 dd ad   fcs 9e1b
872.190 B>A 89 44 | 21 13 00 0e 00 64 00 c8 00 11 01 08 dc 99 | 21 00 96 00 00 64 05 71 00 c8 05 68 01 08 | 00 00 00 27 01 22 0d 0a 20 30 39 2e 33 38 2e 34 34 20 20 20 20 20 31 36 20 44 45 43 45 4d 42 45 52 20 20 20 31 39 38 38 0e 01 00   fcs 3d50
872.290 A>B 09 64 | 21 13 00 03 00 c8 00 64 00 11 00 01 dd ab   fcs a179
872.290 A>B 09 66 | 21 13 00 0e 00 c8 00 64 00 10 01 08 dc 9a | 21 00 96 94 00 c8 05 68 00 64 05 71 01 08 | 00 00 00 02 21 00   fcs e24f
872.390 B>A 09 86 | 21 13 00 03 00 64 00 c8 00 10 00 01 dd ac   fcs d558
872.390 B>A 89 88 | 21 13 00 0e 00 64 00 c8 00 12 01 08 dc 98 | 21 00 96 00 00 64 05 71 00 c8 05 68 01 08 | 00 00 00 0d 00 04 03 00 00 00 00 03 01 00 0e 01 00   fcs 7909
872.491 A>B 09 a8 | 21 13 00 03 00 c8 00 64 00 12 00 01 dd aa   fcs e8a8
872.491 A>B 09 aa | 21 13 00 0e 00 c8 00 64 00 11 01 08 dc 99 | 21 00 96 94 00 c8 05 68 00 64 05 71 01 08 | 00 00 00 02 21 00   fcs 94b5
872.591 B>A 09 ca | 21 13 00 03 00 64 00 c8 00 11 00 01 dd ab   fcs 57c5
872.691 B>A 09 cc | 21 13 00 0e 00 64 00 c8 00 13 01 08 dc 97 | 21 00 96 00 00 64 05 71 00 c8 05 68 01 08 | 00 00 00 12 01 0c 0d 0a 2d 2d 45 58 49 54 2d 2d 0d 0a 13 02 00 0b   fcs c2a8
872.691 B>A 89 ce | 21 13 00 0e 00 64 00 c8 00 14 01 08 dc 96 | 21 00 96 00 00 64 05 71 00 c8 05 68 01 08 | 00 00 00 03 0e 01 01   fcs a26c
872.691 A>B 09 c1 00 64   fcs d970
872.791 A>B 07 0c | 21 13 00 03 00 c8 00 64 00 13 00 01 dd a9   fcs b5a7
872.791 A>B 09 0e | 21 13 00 03 00 c8 00 64 00 14 00 02 dd a7   fcs b06d
872.791 A>B 09 00 | 21 13 00 0e 00 c8 00 64 00 12 01 08 dc 98 | 21 00 96 94 00 c8 05 68 00 64 05 71 01 08 | 00 00 00 02 18 00   fcs a29f
872.791 A>B 09 02 | 21 13 00 0e 00 c8 00 64 00 13 01 08 dc 97 | 21 00 96 94 00 c8 05 68 00 64 05 71 01 08 | 00 00 00 02 21 00   fcs 64d7
872.892 B>A 09 40 | 21 13 00 03 00 64 00 c8 00 12 00 01 dd aa   fcs 4137
872.892 B>A 09 42 | 21 13 00 03 00 64 00 c8 00 13 00 01 dd a9   fcs ca9e
872.992 A>B 09 41 00 64   fcs 357c
923.571 B>A 09 44 | 21 13 00 0e 00 64 00 c8 00 15 00 06 dd 97 | 21 00 82 54 00 64 05 71 00 c8 04 d5 00 06 | 00 00 00 02 fd 00   fcs 0b5c
923.671 A>B 09 64 | 21 13 00 03 00 c8 00 64 00 15 00 01 dd a7   fcs dd9e
923.772 B>A 09 61 00 c8   fcs 6810
935.589 A>B 09 66 | 21 13 00 0e 00 c8 00 64 00 14 00 08 dd 96 | 21 00 82 94 00 c8 05 68 00 64 05 71 00 08 | 00 00 00 02 09 00   fcs baa3
935.690 B>A 09 86 | 21 13 00 03 00 64 00 c8 00 14 00 01 dd a8   fcs e133
935.790 A>B 09 81 00 64   fcs af76
```

## 5. What each frame is (frames + both MON traces)

| # | Time | Frame | What happened (MON trace of the program named) |
|---|---|---|---|
| 1 | 854.155 | A>B 86/E4, 200:0000 <- 100:0571, XMCSM **0400**, length word **0400**, body 21 bytes `00 41 00 11 FF 07 "*TADADM" 00 FE 05 "LANEB"` | A, CONNECT-TO: XFWRI of the 21 bytes, then **XFSND T 003014B** (XFROU + XFSEC), A 0, D 0, X its port. A's XROUT read the 21 bytes (XFREA) and sent them on with **XFSND T 005014B** (XFFWD + XFSEC), A 310B (200), D 0, X 1. So the frame is XROUT's forward: source is the program's port. Letter: serial 00, service 41h (XSLET), length 17: `-1` name `*TADADM` (7 bytes + fill), `-2` name `LANEB`. |
| 2 | 854.255 | B>A ACK of Flags1 0004 | |
| 3 | 854.255 | B>A 86/**40**, 100:0571 <- 200:04D5, XMCSM 0400, body `00 41 00 08 01 02 00 00 02 02 00 0A` | B: B's XROUT read the letter (XFREA 21 bytes) and forwarded it with **XFSND T 105014B** (XFWTF + XFFWD + XFSEC), A 144B (100), D 2325B (04D5), X 1. TADADM's XFRCV gave **T 2 (XMROU), X 25B (21 bytes)**, XFMST gave A 144B D 2561B (100:0571, the program). TADADM did **not** read the letter. It wrote these 12 bytes (XFWRI, T **010007B**) and sent them with a plain **XFSND T 000014B**, A 144B, D 2561B. **This is TADADM's answer buffer for a remote request**: serial 00, `41`, length 8, parameter 1 (2 bytes) = 0000, parameter 2 (2 bytes) = 000Ah. A: CONNECT-TO's XFRCV gave **T 1**, X 14B (12); XFMST A 310B D 2325B (200:04D5); it read **2 bytes**, `00 41`. |
| 4 | 854.356 | A>B ACK 0004 | |
| 5 | 854.356 | A>B 86/84, 200:04D5 <- 100:0571, XMCSM 0400, body `00 00 00 09 06 00 1B 00 1C 01 00 FF 00` | A: CONNECT-TO XFWRI 13 bytes, **XFSND T 001014B** (XFSEC), A 310B D 2325B: to TADADM's port. B: TADADM XFRCV T 1 X 13, XFREA the 13 bytes. |
| 6 | 854.456 | B>A ACK 0005 | |
| 7 | 854.456 | B>A 86/40, 100:0571 <- 200:04D5, XMCSM 0400, body `00 00 00 18 00 07 05 00 00 C8 05 68 1F 03 4C 00 00 00 0B 02 03 00 15 02 01 08 FF 00` | B: TADADM did MON 200B T 27B (A 12, its own call; returned A 310B D 2550B, which is 200:0568), XFWRI 28 bytes, XFSND **T 000014B** A 144B D 2561B. A: CONNECT-TO read the 28 bytes (T 1). The bytes `00 C8 05 68` name the TAD 200:0568. |
| 8 | 854.456 | B>A 92/00, 100:0571 <- 200:**0568**, XMCSM 0108, length word 0108, body `00 00 00 02 18 00` | The TAD on B: 7DUMM. B's sender is not in the level-1 trace (SINTRAN's TAD driver; see tad-login file). |
| 9-11 | 854.557 | A>B ACK 0005, ACK 0006, then 86/84 200:0568 <- 100:0571, XMCSM 0108, body `00 00 00 0F 0C 01 08 0D 02 00 00 0F 01 1B 1F 03 4C 01 04` | A: CONNECT-TO XFWRI 19 bytes, XFSND T 001014B A 310B D **2550B** (0568): from now on CONNECT-TO talks to the TAD, not to TADADM. Then it wrote `00 00 00 02 26 00` to its own side (XFWRI after XFGET; where it went is not in this capture: NOT MEASURED). |
| 12-13 | | B>A ACK 0006; A>B short frame | |
| 14 | 859.164 | A>B 82/94, XMCSM 0008, `00 00 00 02 08 00` | the ESCAPE key, 1 type-08 message (CONNECT-TO's send; T not read for this frame: NOT MEASURED) |
| 15-17 | 859.265 | B>A ACK; 86/00 from 0568 `20 00`; 96/00 from 0568 `16 00` | TAD answers |
| 18-20 | 859.365 | A>B ACK, ACK; 96/94 `17 00` | |
| 21-25 | 859.465-859.766 | ACK; short; B>A 92/00 `16 00`; A>B ACK; A>B 96/94 `17 00` | |
| 26-27 | 859.867 | B>A ACK; B>A 96/00, length 0078h: `00 04 03 01 00 00 00 03 01 01 01 5C` + 92 bytes CR LF date line CR LF banner CR LF `--- RETROCORE EMULATED L ---` CR LF, `13 02 00 02`, `01 08` CR LF `ENTER `, `02 00` | the log-in banner |
| 28-31 | | ACK, short, A>B 96/84 `01 07 "SYS" D4 C5 4D 8D` | `SYSTEM` CR typed, **even parity in bit 7** (`D4 C5 8D`), sent by CONNECT-TO |
| 32-36 | 864.174 | ACK; B>A `01 02 0D 0A 13 02 00 03 0E 01 00`; A>B ACK; A>B 96/94 `21 00`; B>A ACK | |
| 37 | 864.375 | B>A 92/00 `01 0A "PASSWORD: " 00 03 01 FF 02 00` | |
| 38-39 | | ACK; A>B 96/84 `01 01 8D` (CR, parity) | the empty password |
| 40-45 | 864.575 | B>A `01 02 0D 0A 00 03 01 01 01 02 "OK" 13 02 00 06 0E 01 01`; ACK; A>B `21 00`; ACK; B>A `01 02 0D 0A 13 02 00 0A 01 02 "R@" 02 00`; ACK | |
| 46 | 864.976 | B>A short | |
| 47 | 866.379 | B>A **82/54**, 100:0571 <- 200:**04D5**, XMCSM 0006, body `00 00 00 02 FD 00` | from TADADM's port. A: CONNECT-TO XFRCV **T 3**, X 6, read the 6 bytes. No XFWRI of these bytes is in B's level-1 trace, so who sent it is NOT MEASURED. Meaning of message FD: NOT MEASURED. |
| 48-49 | | A>B ACK 000F; B>A short | |
| 50-56 | 867.982-868.283 | A>B `01 0A` `WHO-IS-ON` CR (parity); B>A `01 43` + the WHO-IS-ON text, `13 02 00 0A 01 02 "R@" 02 00`; ACKs | |
| 57-58 | 872.089 | A>B `01 07 CC CF 47 CF 55 D4 8D` (`LOGOUT` CR, parity); B>A ACK | |
| 59 | 872.190 | B>A `00 00 00 27 01 22` CR LF ` 09.38.44     16 DECEMBER   1988` `0E 01 00` | the same 34-byte LOGOUT letter as `tad-logout-lane2-2026-12-08.md` section 2, letter 1 |
| 60-66 | 872.290-872.691 | A>B `21 00`; B>A `00 04 03 00 00 00 00 03 01 00 0E 01 00`; A>B `21 00`; B>A `01 0C` CR LF `--EXIT--` CR LF `13 02 00 0B`; B>A `0E 01 01` | letters 2, 3, 4 of the tad-logout file, byte for byte |
| 67-72 | 872.691-872.892 | short; A>B ACK, ACK; A>B 96/94 `18 00`; A>B 96/94 `21 00`; B>A ACK, ACK | CONNECT-TO answers 7CESC 01 with 7DUMM, then 7CERS |
| 73 | 872.992 | A>B short | |
| 74 | 923.571 | B>A 82/54 from 04D5, `00 00 00 02 FD 00` | the second FD, 50.6 s after `--EXIT--`. A: CONNECT-TO read it (T 3, X 6). |
| 75-76 | | A>B ACK 0015; B>A short | |
| 77 | 935.589 | A>B **82/94**, 200:0568 <- 100:0571, XMCSM 0008, `00 00 00 02 09 00` | 7DCON. A: CONNECT-TO XFWRI 6 bytes, **XFSND T 021014B** (XFHIP + XFSEC), A 310B D 2550B. Printed `-- CONNECTION TIMEOUT --` ... `Returning to: LANEA`. |
| 78-79 | | B>A ACK 0014; A>B short | nothing more on the line |

The TAD data letters (frames 8 onward, 92/96 flags, XMCSM 0108 or 0008) are the same messages and the
same LOGOUT bytes as the libxmsg captures in `tad-logout-lane2-2026-12-08.md`; the type numbers used
there (01 7BDAT, 0E 7CESC, 21 7CERS, 13 7SYCN, 18 7DUMM, 09 7DCON) are not re-derived here. The bytes of
the TAD-open message (frame 5), TADADM's 28-byte answer (frame 7) and CONNECT-TO's first TAD message
(frame 11) are given exactly; their field meanings are NOT DECODED.

## 6. A letter to `*TADADM` when nobody on B holds the name

On B: `STOP-TADADM` (then `TADADM` said `TADADM has not been started.`). On A, `COS-CONN-TO-E02`,
`CONNECT-TO LANEB`. Console:

```
C-T: CONNECT-TO LANEB


UNSUCCESSFUL CONNECT:
Remote terminal access not running on LANEB
C-T:
```

Every frame (time, direction):

```
1094.041 A>B 89 88 | 21 13 00 0e 00 c8 00 64 00 15 04 00 d9 9d | 21 00 86 e4 00 c8 00 00 00 64 05 7e 04 00 | 00 41 00 11 ff 07 2a 54 41 44 41 44 4d 00 fe 05 4c 41 4e 45 42   fcs c103
1094.141 B>A 09 a8 | 21 13 00 03 00 64 00 c8 00 15 00 01 dd a7   fcs 1464
1094.141 B>A 89 aa | 21 13 00 0e 00 64 00 c8 00 16 04 00 d9 9c | 21 00 86 60 00 64 05 7e 00 64 05 7e 04 00 | 00 02 00 11 ff 07 2a 54 41 44 41 44 4d 00 fe 05 4c 41 4e 45 42   fcs a70f
1094.242 A>B 09 ca | 21 13 00 03 00 c8 00 64 00 16 00 01 dd a6   fcs ab09
1094.342 B>A 09 c1 00 c8   fcs bf1f
```

- A: before the letter, CONNECT-TO sent a **local** letter `00 45 00 00` (XFSND T 003014B, A 0, D 0).
  A's XROUT answered `00 00 00 0E 01 04 00 64 00 01 FE 05 "LANEA" 00` (XFSND T 004014B, A -1, D -1) -
  the local system, 100, and its name. Nothing crossed for it. (In section 5 the same exchange is not
  quoted; whether it happened there was not checked: NOT MEASURED.)
- The letter crossed exactly as in section 5 (86/E4, XMCSM 0400, CONNECT-TO's port now 057E).
- **B's XROUT** read the 21 bytes, **replaced byte 1 (41h) by 02**, and sent them back with **XFSND
  T 004014B** (XFFWD), **A -1, D -1**, X 1. On the wire: frame flags 86, **role 60**, XMCSM 0400,
  **destination and source both the sender** (100:057E).
- A: CONNECT-TO's XFRCV gave **T 2 (XMROU)**, X 25B (21); XFMST A 144B D 2576B (itself, 100:057E); it
  read 2 bytes `00 02` and printed `Remote terminal access not running on LANEB`.
- So: success = an answer from TADADM, T 1, byte 1 = 41h; name not held = the letter itself back from
  the remote XROUT, T 2, byte 1 = 02. That CONNECT-TO decides on byte 1 is read from its 2-byte XFREA
  and the console, not from its code: the code was not read.

## 7. The role byte and XMCSM, from these frames

| Sent by | Call | Frame flags / role | XMCSM |
|---|---|---|---|
| A's XROUT forwarding a program's XFROU + XFSEC letter | XFSND T 005014B, A 200, D 0 | 86 / E4 | 0400 |
| B's XROUT handing back a letter for an unheld name | XFSND T 004014B, A -1, D -1 | 86 / 60 | 0400 |
| B's TADADM answering the letter and the TAD open | XFSND T 000014B, A 100, D 0571 | 86 / 40 | 0400 |
| A's CONNECT-TO to TADADM / the TAD | XFSND T 001014B | 86 / 84 (to TADADM), 96 / 84 (TAD data) | 0400 / 0108 |
| A's CONNECT-TO, 7DCON | XFSND T 021014B | 82 / 94 | 0008 |
| from TADADM's port on B, `FD 00` | not in the level-1 trace | 82 / 54 | 0006 |

- Role **80h+04h is XFSEC**, again (E4, 84, 94). **40h** appears on XROUT's forwards and returns
  **and on TADADM's plain XFSND T 000014B**: so 40h is not set by a T bit of that XFSND. The visible
  common point of all three 40h senders here: each was answering or passing on a message it had
  received (TADADM had done XFRCV on the letter, XROUT had read it). That this is the cause is NOT
  MEASURED. **20h** appears only with XFFWD (E4, 60), as in the earlier files.
- **XMCSM 0400** here on the letter (21-byte body) and on every message between CONNECT-TO and
  TADADM, while the earlier probe's forwarded letter (`xmsg-remote-hdlc-2026-12-06.md` section 3)
  carried the body length 0014. In both cases A's XROUT forwarded with T 005014B. What sets 0400 (the
  sending program, the buffer it reserved,
  or something else) is NOT MEASURED. The header length word equals XMCSM in every frame.
- On TADADM's answer (role 40) A's program got **T 1**; on the returned letter (role 60) **T 2**; on
  FD (role 54) **T 3**. Earlier: E4 gave T 2, 10h gave T 3.

## 8. Answers for S62

1. A secure XSLET from a program (XFSND T 003014B, A 0, D 0) to `-1 *TADADM -2 <remote name>` is
   read by the **local** XROUT and forwarded to the remote XROUT (port 0) with XFSND T 005014B:
   frame 86/E4, source = the program's port, body unchanged (with `-2 LANEB` still in it).
2. The remote XROUT forwards it to the holder of the name with T 105014B (XFWTF + XFFWD + XFSEC); the
   holder gets T 2 (XMROU) and the program's system and port from XFMST.
3. Remote TADADM answers the program directly (not through any XROUT) with a plain XFSND: 12 bytes
   `00 41 00 08 01 02 00 00 02 02 00 0A`, frame 86/40, XMCSM 0400. The program gets T 1. Then the
   program sends the 13-byte TAD open to TADADM's port (XFSEC), TADADM answers with 28 bytes naming the
   TAD port (`00 C8 05 68`), and from there the program talks to the TAD.
4. If nobody holds the name on the remote system, the remote XROUT sends the letter back with byte 1 =
   02, XFFWD, A -1, D -1: frame 86/60, both addresses the sender. The program gets T 2 and its own
   address from XFMST.
5. The local system number of an XMSG is SINTRAN's CPU number; the pack holds it in `S3IDPIT` and
   `S3SDPIT` (`SYSNO`/`FCPUN`) and `33CPN`.

## Still open

- What sets role 40h and XMCSM 0400 (section 7).
- The meaning of TADADM's answer parameters (`0000`, `000A`), of the 13-byte TAD open, of the 28-byte
  answer and of CONNECT-TO's first TAD message.
- Who on B sends `FD 00` from TADADM's port, and what FD means (once 2 s after log-in, once 50 s after
  LOGOUT).
- The frames of the DEFINE-REMOTE-NAME / DEFINE-FRIEND-SYSTEM commands across the link (captured,
  not decoded), and whether a reachability exchange came before the first letter.
- What CONNECT-TO does when LANEB is known but the link is down: NOT MEASURED.
- Where XROUT reads the local number from at boot (only that it equals the CPU number is measured).
