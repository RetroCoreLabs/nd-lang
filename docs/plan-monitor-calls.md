# Plan: monitor calls on the PC, the ND-500 and the ND-100

Outstanding work only. Next: step M2/M3 for the calls real programs use (66B, 71B/72B, 267B,
36B/307B first).

## Where things stand (checked 2026-11-30)

- **The PC already uses ndmonlib.** A PLANC program compiled to C runs its monitor calls through
  `runtime/planc_mon_ndmon.c`, which is the library routine `#MON_P` written on top of ndmonlib
  (`docs/host/design.md`, section "Monitor calls"; `docs/host/ndmonlib-review.md`).
- **nd500x uses ndmonlib** for the `--monitor` console mode.
- **nd100x does not use ndmonlib.** Its MON instruction has a small debugging shim of its own, and it has
  no console mode like `nd500x --monitor`.
- **ndmonlib has one handler file per call, 234 of them** (`src/handlers/mon_<octal>B_<Name>.c` in the
  ndmonlib repository). Counted 2026-11-30 (`docs/measurements/ndmonlib-status-2026-11-30.md`): the
  registry says 45 validated, 17 in progress, 172 not implemented, and all 172 are stubs. Read by hand,
  2 of the "validated" ones were stubs too (13B, since fixed; 320B), and 144B and 327B answer success for
  function numbers they do not have. Of the 22 calls real programs use, 11 are registered validated,
  3 in progress and 8 not implemented; none is fully measured on SINTRAN III yet.
- **The handlers already reach their parameters through one layer:** `mon_read_param_word`,
  `mon_write_param_word`, `mon_read_sintran_string` and the rest of `include/ndmon/mon.h`, all on a
  `MonContext`. That layer is where an ND-100 binding attaches. The handlers themselves need not know
  which CPU called them.
- **Measured differences from real SINTRAN III** (under nd100x, lane 2): calls 22B, 24B and 162B
  (`docs/measurements/power-and-moncalls-2026-11-29.md`, section 4). They are being fixed in ndmonlib now.

## Why the ND-100 needs a binding of its own

The two CPUs call the monitor differently, so the same handler needs a different front end for each:

- **ND-500:** the call number and a parameter list in memory, read through the ND-500 call form.
- **ND-100:** the call number is in the MON instruction, and the parameters are in the registers
  (A, T, D, X), or behind an address in a register. Results go back in registers, and some calls return
  by skipping one instruction. Memory is 16-bit words reached through the page tables.
- **PC:** a byte array that stands in for the program's memory.

Each binding fills a `MonContext` and supplies the memory and register access. ndmonlib stays one set of
handlers. This matches the owner's decision of 2026-10-12: one implementation of each call, for the
emulators and for native programs.

## Steps

- [ ] **M2 Measure on real SINTRAN III.** For each call that real programs use, a probe run under nd100x
      with SINTRAN III (SYSTEM, then SET-AVAIL on the console; MON-CALL-LIB-A00 on the pack), with the
      answers recorded. A handler counts as validated only against these answers.
- [ ] **M3 Extend ndmonlib.** Implement or correct the calls from M1 and M2 in order of use, each with a
      test from the measured answers. Aim: every call used by the real programs, then most of the rest.
      A call that is not measured stays refused by name, never guessed.
- [ ] **M4 Write down the ND-100 calling form for each call:** which register or word holds each
      parameter, the result, and the skip return. Sources: the SINTRAN III monitor call manual and the
      MON dispatch in the carved SINTRAN image, both in NDInsight.
- [ ] **M5 ND-100 binding in ndmonlib:** generated fetch and return per call and CPU from the YAML
      `calling:` block, a shared work part, arrays by call number (owner: option A, fast). Built and
      measured for 2B, 22B, 162B (ndmonlib dd66d52; U1 settled: success skips, error to P+1 with the
      code in A; `docs/measurements/moncalls-nd100-first-2026-11-30.md`); the error answers of both
      CPUs measured and fixed (`docs/measurements/moncalls-m10b-errors-2026-11-30.md`, ndmonlib M10).
      The `calling:` blocks of the 22 calls are written, not yet generated (ndmonlib M12 lists the
      differences with the handlers). Open: what 140002B from 162B on the ND-100 means; an ND-100 probe
      per new block; moving the other handlers one call at a time.
      Design and steps: `docs/design-nd100-monitor-frontend.md` sections 4.2 and 5.
- [ ] **M6 nd100x uses ndmonlib, in shell mode only:** normal nd100x execution (SINTRAN booted from disk)
      NEVER runs emulated monitor calls; the MON instruction goes to SINTRAN as on the real machine. Only
      `nd100x --shell` (alias `--monitor`, can be combined with `--telnet`), which runs an ND-100 program
      with no SINTRAN, sends MON through the M5 binding to ndmonlib (owner 2026-11-30). Copy how nd500x does
      it (`src/frontend/nd500x/nd500x.c`: `monitor_mode`, the ini keys `monitor` and `telnet-port`, the
      SINTRAN-style `@` prompt) and add a start script for the ND-100 like the owner's ND-500 one
      (run_500.sh: cd into the users root, `--monitor --config <root>/nd500x.ini [--telnet=<port>]`).
      nd100x already parses `--monitor`/`--shell`/`--telnet` (`src/frontend/nd100x/config.c`). The owner
      has allowed the work in nd100x: commit there, push only when he says.
- [ ] **M7 Tests across all three:** the same probe run on the PC, under `nd500x --monitor` and under the
      new nd100x mode gives the same answers as SINTRAN III (M2). These go into the gates.
      Test plan: `docs/plan-moncall-tests.md`.

- [ ] **M8 (stretch, owner 2026-11-30) Monitor-call trace in the RetroCore ND-100 emulator, from the YAML.**
      RetroCore (Azure DevOps repository, C#) has a partial debug layer that logs a MON call and its
      parameters while real SINTRAN runs: `Emulated.HW/ND/CPU/ND100/Instructions.SystemControlInstructions.cs`
      calls `SintranLayer.TraceMonitorCall` (filtered to MON 200B/201B unless `ND100_MON_TRACE_ALL=1`), with
      one file per call in `Emulated.HW/ND/CPU/ND100/Sintran/` (about 14 today: 1B, 2B, 11B, 13B, 16B, 50B,
      67B, 117B, 131B, 143B, 200B, 201B, 262B). It only describes; it never answers in SINTRAN's place.
      Goal: every call and every function code decoded with named parameters and results, generated from
      the YAML `calling:` blocks (nd100 part) rather than written by hand, so a full trace of a program's
      monitor calls can be switched on. Needs the `calling:` blocks filled first (M4); RetroCore changes
      follow its own rules (RetroCore test suite before and after) and need the owner's go-ahead to start.

## Order

M2 and M3 first; measured and fixed so far: 22B, 24B, 122B, 162B, 313B, 327B function 3, 21B, 13B,
66B, 36B and 307B (`docs/measurements/moncalls-lane2-2026-11-30.md`, `moncalls-lane2-break-2026-11-30.md`);
2B with a byte element measured and found right (`moncalls-2b-byte-and-13b-script-2026-11-30.md`).
313B and 66B count the console in use since ndmonlib 430df6d; 11B and 262B measured and fixed,
214B and 67B refused (`docs/measurements/moncalls-m7-122b-214b-2026-11-30.md`).
Since ndmonlib e6c1877 (`docs/measurements/moncalls-m8-2026-11-30.md`): 122B answers from the
measured device lists, 143B gives the user index of USER-INDEXES.TXT in the root, 100B gives
1013B, 144B and 327B stop by name for the functions not measured, 320B is not implemented.
Since ndmonlib 1cb5aec (`docs/measurements/moncalls-m9-2026-11-30.md`): 144B function 0 reads
as SINTRAN III does (byte count, DeviceParam2 an output, the errors measured), 320B gives 153B
for the form the ND tools use.
Open in ndmonlib: 122B above 1789/1794, where SINTRAN III stops (its BUGS.md M2); 144B 174B in
MC31 not explained; 327B functions 2 and 4 (M8); 70B needs a command processor; 214B: the linker command that makes it
is not found. M4 to M7 (the nd100x side) follow
right after M3. The owner moved them forward on 2026-11-30, so they no longer wait for PLANC to be validated.
The SINTRAN III runs use a private copy of ND5000.IMG.
