# The error-device report on terminal 1, and terminal 1 with nobody logged in (lane 2, 2026-12-11)

Questions (sintranx PLAN B6, D15):

1. What exactly does SINTRAN III print on terminal 1 (the console) when a :BPUN program run there faults
   with a privileged instruction? B3 (`bpun-standalone-b3-2026-12-10.md` section 4) saw an error-device
   report but did not keep its bytes.
2. What does terminal 1 show with nobody logged in: after the boot, and on ESCAPE?

Done by an AI session in WSL; no real ND hardware.

## 1. How it was run

- Lane 2: SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, `tools/image/lane2-commands.sh` on a
  private copy of `ND5000.IMG`, no telnet port, one emulator of this session at a time.
- The program: `CACHE-2063D:BPUN` from the B1 test root, put on the copy as `LANE2/CACHE-2063D:BPUN`
  (`ND_WORK_USER=LANE2`). The run logs in as LANE2 on the console, which is terminal 1.
- Two boots. Run A typed `LOAD-BINARY CACHE-2063D:BPUN`, waited 5 s, then a bare RETURN. Run B typed the
  same line, typed nothing for 8 s, then `LOGOUT`, waited 5 s, typed ESCAPE alone, then `LANE2` RETURN
  RETURN. The bytes below are from run B's `session.log` (the console's raw output); run A gave the same
  report.

## 2. The fault on terminal 1 (question 1)

After the echoed command line, byte for byte (`\r\n` = CR LF):

```
\r\n
  ERROR 24 AT  15221; PRIVILEGED INSTRUCTION\r\n
\r\n
\r\n
@\r\n
ERROR   * 15B:44B * 1988-12-16 09:34:43 * BAK01.15221B\r\n
          SINTRAN III Runtime System\r\n
          Privileged instruction\r\n
```

- The report comes after the `@` of the next command. No `@` follows it: in run B the next text on the
  console is the echo of `LOGOUT`, on the row after `Privileged instruction`.
- `15221B` in the report is the address of the ERROR 24 line.
- The date and time are SINTRAN III's clock, `YYYY-MM-DD HH:MM:SS`.
- `15B:44B` and `BAK01` are what lane 2 printed for this program on terminal 1. For a program on another
  terminal nothing is printed anywhere (sintranx BUGS S75, terminal 39). The report of any other fault
  (ILLEGAL INSTRUCTION and the rest) was not measured.

## 3. Terminal 1 with nobody logged in (question 2)

The boot (run B, raw output up to the first ESCAPE). The run waits until the console has been quiet for 3 s
before it types anything:

```
\r\nBATCH NUMBER =      1\r\n
1988.12.16 09:34:03 \x07** XROUT: XMSG version M00 (88.03.25) started **\r\n
\r\n
 09.34.06     16 DECEMBER   1988\r\n
 SINTRAN III - VSX/500 L\r\n
--- RETROCORE EMULATED L ---\r\n
\r\n
 STANDARD CONFIGURATION:    B\r\n
 GENERATION (WORK MODE NO.):      7B\r\n
 REVISION (PATCH FILE NO.):       0B\r\n
 CPU TYPE:      110\r\n
 CPU NUMBER:    100\r\n
 GENERATED:   09.34.00     16 DECEMBER   1988\r\n
SINTRAN III RUNNING -\r\n
\r\n
PAGES FOR SWAPPING:  13205B\r\n
\r\n
 \r\n
INFO    * 1170B:15B * ERS3WD ...
```

then the WARNING (PROMAN) and INFO (MTAD server) reports. After the last report's `\r\n` nothing more comes:
SINTRAN III prints no header and no `ENTER` until ESCAPE is typed.

ESCAPE on terminal 1 with nobody logged in (run B, after a LOGOUT):

```
\r\n
 09.35.00     16 DECEMBER   1988\r\n
 SINTRAN III - VSX/500 L\r\n
--- RETROCORE EMULATED L ---\r\n
\r\n
ENTER 
```

The same header and `ENTER ` came after the first ESCAPE following the boot (run A and run B). The date line
was seen for December only; its layout for other months is not measured.

## 4. What it changed

- sintranx PLAN B6: the report is printed on sintranx's terminal-1 console after the next `@`, for
  `ERROR 24 ... PRIVILEGED INSTRUCTION` only (test run/shell_privileged_bpun_console).
- sintranx PLAN D15: measured here. Building it needs (a) the boot header and configuration lines from
  ndmonlib, which holds the log-in header today (`mon_login.h`), and (b) the owner's answer on whether
  terminal 1 waits for ESCAPE and a log-in, or keeps logging in the desktop's user as it does now.
