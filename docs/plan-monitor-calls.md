# Plan: monitor calls on the PC, the ND-500 and the ND-100

Outstanding work only. Next: step M1, count what ndmonlib really does today.

## Where things stand (checked 2026-11-30)

- **The PC already uses ndmonlib.** A PLANC program compiled to C runs its monitor calls through
  `runtime/planc_mon_ndmon.c`, which is the library routine `#MON_P` written on top of ndmonlib
  (`docs/host/design.md`, section "Monitor calls"; `docs/host/ndmonlib-review.md`).
- **nd500x uses ndmonlib** for the `--monitor` console mode.
- **nd100x does not use ndmonlib.** Its MON instruction has a small debugging shim of its own, and it has
  no console mode like `nd500x --monitor`.
- **ndmonlib has one handler file per call, 234 of them** (`src/handlers/mon_<octal>B_<Name>.c` in the
  ndmonlib repository). Each call has a status in the library's registry (`mon_get_status`,
  `mon_is_implemented`, `mon_is_validated`), and the counts per status have not been read yet.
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

- [ ] **M1 Count.** List every call in the ndmonlib registry by status (`mon_count_by_status`,
      `mon_list_by_status`), against `docs/host/monitor-calls-used.md` (the calls real ND programs use).
      Result: a table in `docs/measurements/` of done, partly done and missing, used and not used.
- [ ] **M2 Measure on real SINTRAN III.** For each call that real programs use, a probe run under nd100x
      with SINTRAN III (SYSTEM, then SET-AVAIL on the console; MON-CALL-LIB-A00 on the pack), with the
      answers recorded. A handler counts as validated only against these answers.
- [ ] **M3 Extend ndmonlib.** Implement or correct the calls from M1 and M2 in order of use, each with a
      test from the measured answers. Aim: every call used by the real programs, then most of the rest.
      A call that is not measured stays refused by name, never guessed.
- [ ] **M4 Write down the ND-100 calling form for each call:** which register or word holds each
      parameter, the result, and the skip return. Sources: the SINTRAN III monitor call manual and the
      MON dispatch in the carved SINTRAN image, both in NDInsight.
- [ ] **M5 ND-100 binding in ndmonlib:** fill a `MonContext` from ND-100 registers and memory, and write
      the results and the skip return back. Unit tests with a small fake ND-100 memory.
- [ ] **M6 nd100x uses ndmonlib:** its MON instruction goes through the M5 binding in place of the
      debugging shim. Then add a console mode like `nd500x --monitor`, which runs an ND-100 program with no
      SINTRAN. The owner has allowed the work in nd100x: commit there, push only when he says.
- [ ] **M7 Tests across all three:** the same probe run on the PC, under `nd500x --monitor` and under the
      new nd100x mode gives the same answers as SINTRAN III (M2). These go into the gates.

## Order

M1 to M3 first; the work in ndmonlib has started for 22B, 24B and 162B. M4 to M7 (the nd100x side) follow
right after M3. The owner moved them forward on 2026-11-30, so they no longer wait for PLANC to be validated.
The SINTRAN III runs use a private copy of ND5000.IMG.
