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
214B, 44B, 230B, 312B, 332B, 321B and the XMSG calls before the prompt. Open (`not-implemented-stops.md`
outstanding item, `cosmos-coverage.md` item 3).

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
lane 2 does not print; so ndmonlib ea84e00 stops on it by name. The carved kernel routine MFM2P gives T 3 for a
port field of 0 (RetroIO `XmsgKernel.ConvertMagicToPort`); the ND-100 registers for it are the next probe.
