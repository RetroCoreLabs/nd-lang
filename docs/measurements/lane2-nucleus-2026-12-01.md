# "Nucleus not started" on lane 2: the cause (2026-12-01)

Who and where: the nd-lang session, lane 2 (SINTRAN III VSX/500 L on nd100x with its ND-5000). No real ND
hardware.

## What was seen

Some lane-2 runs printed, in the middle of their output:

```
ERROR   * 1010B:25B * 1988-12-16 09:35:34 * PROMAN.113127B
          Nucleus
          Nucleus not started
FATAL   * 1050B:16B * 1988-12-16 09:35:34 * PROMAN.113127B
          Processor Manager - PROMAN
          Error in Nucleus initialisation
INFO    * 1050B:46B * 1988-12-16 09:35:34 * PROMAN.113127B
          Processor Manager - PROMAN
          Server stopped
```

(`moncalls-m10-2026-11-30.md` section 2, `moncall-t2-2026-11-30.md` batches 1, 4 and 5,
`moncall-422b-in-use-2026-12-01.md`.)

## Cause

The machine the lane-2 scripts write (`tools/image/lane2-lib.sh`) had `cpu = 100`. The NUCLEUS
server NKSERV asks GetSystemInfo (262B) for the CPU type and stops unless it is 5 (ND-110/CX or
ND-120/CX with 32-bit floating point); PROMAN then reports "Nucleus not started". This was found and
measured on 2026-11-04 (NDInsight `SINTRAN/ND5000/DOMINO-NUCLEUS-PROMAN-2026-11-04.md` section 6),
and nd100x's `config/ND5000.ini` has had `cpu = ND120CX` and `fpp = 32` since; the lane-2 script
still had the old line. It is not an emulator fault and not a timing fault: it happens on every boot,
about 90 s after SINTRAN III starts. Whether a run showed it depended only on what the run was
printing at that moment.

## Measured

Two boots side by side, the same pack and scripts, only the `[machine]` lines different:

| machine | 90 s after the start |
|---|---|
| `cpu = 100` | the three messages above at 09:35:34 (boot 09:34:03) |
| `cpu = ND120CX`, `fpp = 32` | none; PROMAN prints only `No domino controllers found in system` (1050B:35B, true: nd100x has no DOMINO card) at 09:34:10 |

`lane2-lib.sh` now writes `cpu = ND120CX` and `fpp = 32`. The G5DA and G104 lane-2 runs after it
showed no Nucleus message.

Not changed: `lane2-nd100.sh` and `make-nd-planc-img.sh` also write `cpu = 100` for the same pack.
They run ND-100 programs, and 32-bit floating point instead of 48-bit could change what those programs
compute; that is left for the owner (question in the report of 2026-12-01).
