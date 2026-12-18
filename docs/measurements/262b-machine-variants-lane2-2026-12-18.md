# 262B GetSystemInfo on lane 2 with other nd100x machines: CPU model, floating point, paging (2026-12-18)

Why: the plan `docs/nd1xx-machine-setting-2026-12-18.md` (one setting for the ND-1xx machine sintranx offers)
needs the bytes SINTRAN gives on each machine before 262B can follow the setting.

Lane 2 (SINTRAN III VSX/500 L, the nd100x pack ND5000.IMG, the machine of `tools/image/lane2-nd100.sh`) with
only the `[machine]` lines changed, nd100x 334a42f. On each: boot, log in as SYSTEM, LIST-TITLE, then probe
`tools/image/nd100-probes/MONP7.MAC` (case 03: 262B with A 0, X a 12-word buffer; skip return on all of them).

## Result

| `[machine]` | Starts | Word 1 = bytes 2, 3 | Word 2 = bytes 4:5 |
|---|---|---|---|
| `cpu = 100` (lane 2 as it is) | yes | 001002B: 2, 2 | 0 |
| `cpu = ND100CX` | yes | 001002B: 2, 2 | 0 |
| `cpu = 100`, `fpp = 32` | yes | 001402B: **3**, 2 | 0 |
| `cpu = ND110CX` | yes | 002007B: 4, **7** | 003410B |
| `cpu = ND110CX`, `fpp = 32` | yes | 002407B: **5**, 7 | 003410B |
| `cpu = ND120CX` | yes | 003010B: **6**, **8** | 100014B |
| `cpu = ND120CX`, `fpp = 32` | yes | 003410B: **7**, 8 | 100014B |
| `cpu = 100`, `mms = 1` | **no** | - | - |

The other ten words were the same on every machine that started: 144B (system number 100), then words 3 to 11
`156B 2514B 0 0 42B 11B 20B 14B 3704B`. LIST-TITLE printed `CPU TYPE: 110` on all of them: that is the typed
system type (HWINFO(2)), not the probed one.

## What it shows

- **Byte 2 follows nd100x's model and floating point exactly as SINTRAN's own table:** ND-100 2/3, ND-110 4/5,
  ND-120 6/7, the odd value for 32-bit (NDInsight `SINTRAN/OS/03-CPU-DETECTION-AND-INITIALIZATION.md` values,
  `PH-P2-OPPSTART.NPL` SYSEVAL). The Monitor Calls manual (ND-860228.2, page 286) lists 2 to 5 only and puts the
  ND-120 under 4/5; SINTRAN L gives 6/7 for it.
- **Byte 3 is not the paging system.** SYSEVAL counts instructions that do not trap (CE set, ICLEP, WGLOB) and
  adds more after VERSN. An ND-100 in nd100x gives 2 with `mms` 2; ND-110 gives 7 and ND-120 gives 8, outside
  the manual's 0 to 3. How 7 and 8 are made (the VERSN steps at SYSEVAL 061232B-061255B) was not worked through.
- **`cpu = 100` and `cpu = ND100CX` answer the same.** nd100x gives the CE and CX instructions to every model
  (`cpu_instr.c`: the BFILL/MOVB block and GECO/MOVEW have no model test), so the plain ND100 model is a CX to
  SINTRAN.
- **Bytes 4:5** are the microprogram version from VERSN: 003410B on the ND-110, 100014B on the ND-120 (bit 15 set,
  which SYSEVAL reads as ND-120).
- **MMS1:** nd100x ran 259993 instructions in 180 s (690 microseconds each, by its own exit line) and printed
  nothing on the console; there was no SINTRAN output to read. Whether SINTRAN VSX can run on paging system I at
  all, or nd100x's MMS1 path stops, was not found (nd100x's own comment calls mms 1 "Paging System I for NORD
  TSS").

## Not measured

- A program built for the other floating-point size (SPILL-48 on a 32-bit machine and the reverse): item 5 of the
  plan.
- What MULTI-FUNCTION prints on these machines.
