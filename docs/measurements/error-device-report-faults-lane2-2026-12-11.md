# The error-device report of other faults on terminal 1 (lane 2, 2026-12-11)

Question (sintranx PLAN B9): what SINTRAN III prints on terminal 1 (the console, the error device) for a
program that faults with something other than a privileged instruction. The privileged instruction is in
`error-device-report-terminal1-lane2-2026-12-11.md`.

Done by an AI session in WSL; no real ND hardware.

## 1. How it was run

- Lane 2: SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, `tools/image/lane2-nd100.sh` on a private
  copy of `ND5000.IMG`, no telnet port, one boot, logged in as SYSTEM on the console (terminal 1).
- Probes, assembled with the real FMAC-1408D and linked with BRF-LINKER-C01 by the script:
  - `tools/image/nd100-probes/ERDA.MAC`: prints `A`, then the word 140177B (an illegal instruction,
    as in `fault-loops-2026-12-02.md`).
  - `tools/image/nd100-probes/ERDB.MAC`: prints `B`, then MON 205B with A, D, T and X 0 (as MONHB in
    `moncall-331b-205b-nd100-2026-12-10.md`).
- The bytes below are from the run's `session.log` (the console's raw output). `\r\n` = CR LF.

## 2. Illegal instruction (ERDA)

```
@PERDA\r\n
A\r\n
  ERROR 24 AT      5; ILLEGAL INSTRUCTION\r\n
\r\n
\r\n
@\r\n
ERROR   * 15B:42B * 1988-12-16 09:34:22 * BAK01.5B\r\n
          SINTRAN III Runtime System\r\n
          Illegal instruction\r\n
\r\n
@FMAC-1408D\r\n
```

The same layout as the privileged instruction, with `15B:42B` and `Illegal instruction`. `5B` is the address
in the ERROR 24 line.

## 3. Outside segment bounds (ERDB)

```
@PERDB\r\n
B\r\n
  ERROR 14 AT     12; OUTSIDE SEGMENT BOUNDS\r\n
PAGE NO.:     100\r\n
\r\n
@\r\n
ERROR   * 15B:16B * 1988-12-16 09:35:05 * BAK01.12B\r\n
          SINTRAN III Runtime System\r\n
          Outside segment bounds\r\n
          Page number...........100B\r\n
\r\n
```

On the terminal: one empty line after `PAGE NO.:` (not two as after ERROR 24). The report has a fourth line,
the page number in octal with a `B`.

## 4. Not settled here

- The `\r\n` and `@` after each report: the script types the next command after 3 quiet seconds; whether
  SINTRAN III printed the `\r\n` and the `@` itself or in answer to the typing is not told apart by this
  run. The privileged-instruction run saw no `@` after the report.
- Protect violation and page fault of an ND-100 program: no probe made them (as in `fault-loops-2026-12-02.md`).
  A page fault of an RT program printed `15B:15B`, `Page fault for non-demand`, `Page number...` (`rt-loading-lane2-2026-12-05.md`).
- ND-500 faults: not measured.

## 5. What it changed

- sintranx PLAN B9: the shell prints the illegal-instruction report on terminal 1 (`sx_session_error_report`,
  test run/shell_illegal_bpun_console). Outside segment bounds is not printed: sintranx stops MON 205B by
  name, and nd100x's run library prints no ERROR 14 line.
