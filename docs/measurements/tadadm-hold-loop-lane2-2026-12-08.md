# TADADM's HOLD loop with no partner: host times of every MON 104B (2026-12-08)

For ndmonlib BUGS M79 (the FD poll to a TAD on another system). The carve gives one FD walk per 20 HOLDs
of 3 s, 60 s nominal; `tadadm-fd-poll-lane2-2026-12-08.md` measured FD to FD 57.19 s with a partner on
another system. This run measures the HOLD loop itself on one lane-2 machine with no partner. Measured by
Claude for the owner on lane 2; no real ND hardware.

## Setup

- One lane-2 machine: SINTRAN III VSX/500 L on nd100x (checkout 0e4ab46, binary of 2026-12-06), the
  machine of `tools/image/lane2-lib.sh` (`lane2_machine_ini`), on a copy of `ND5000.IMG` (md5
  `7fa5fbba...`, CPU number 100 as shipped). Console: `tools/image/nd-session.sh`.
- Guest MON trace on (`ND100X_GUEST_MON_TRACE=1`). nd100x was started through a wrapper that `exec`s it
  with stderr piped through a line stamper, so every `[GMON ...]` and `[GRET ...]` line carries the host
  time (seconds, three decimals) at which nd100x wrote it.
- Commands, user SYSTEM: the swapper start of `lane2_boot_login`, `SET-AVAILABLE`, `XMSG-COMMAND`
  `DEFINE-LOCAL-SYSTEM 100` (`Ok`), `EXIT`, `START-TADADM`, then 300 s with no key, then `DATCL`
  (`09.39.49 16 DECEMBER 1988`). No link, no XMSG route, no CONNECT-TO: TADADM had no partner.

## 1. The 104B calls at P=114762B (TADADM's HOLD, as the carve and the earlier file)

Every one is `[GMON 104B] P=114762 A=111151 D=006707 T=177777 ... L=114760` (A = the parameter list
address 111151B of the carve), except every 20th, which has `T=000137 X=000140`.

```
first call   0.079 s after START-TADADM was typed
calls        102, over 302.992 s
call to call min 2.992 s, max 3.001 s (101 gaps)
T=000137 calls at 57.071 s and 117.070 s after START-TADADM: 59.999 s apart
```

The first lines, seconds after START-TADADM was typed:

```
  0.079  104B  T=177777 X=000001
  3.071  104B
  6.070  104B
  ...    (one every 3.000 s)
 57.071  104B  T=000137 X=000140
 60.071  104B  T=177777 X=000140
  ...
117.070  104B  T=000137 X=000140
```

The return line is printed only when the level-1 program that gave the last traced MON runs again; other
programs' MON calls come between, so only some HOLDs have one (`[GRET 104B] P+1 A=000134 ... T=000264`,
2.46-2.48 s after their call in the first three that have one). The call-to-call times are the measure here.

## 2. What it shows

- With no partner, TADADM's HOLD loop runs at 3.000 s per call (2.992 to 3.001 s), and the every-20th
  call is 59.999 s from the next: **20 x 3 s = 60.0 s, as the carve says.** The HOLD does not end early
  on its own, and nd100x's clock gives SINTRAN 3 s for a 3 s HOLD.
- So the 57.19 s FD step measured with a partner on another system is **not** the HOLD's rounding and
  not the clock: something in the run with a partner makes the 20 HOLDs take 2.81 s less. Which HOLD
  ends early, and why (a message reaching the XFWAK-armed port during the HOLD is the open candidate,
  M79), is **NOT MEASURED**: it needs the same host-timed trace on B of the two-machine run of
  `connect-to-remote-lane2-2026-12-08.md`.
- What the `T=000137 X=000140` registers on every 20th call mean was not looked up.

## Still open

- The host-timed 104B calls and returns of TADADM on B, between two FDs, with a partner connected.
