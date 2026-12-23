# 122B ReserveResource as SERVER-ADM gives it, lane 2 (2026-12-22)

MON lane low. Why: under sintranx (SYSTEM, terminal 36 = 44B), SERVER-ADM's call #5 is ND-100 122B with A 327B.
ndmonlib stopped it by name: "this device, part or wait flag was not measured".

## What the call reads

122B from an ND-100 program takes A as the address of a list of three addresses: device, part, wait flag.
SERVER-ADM's list at 327B holds the own terminal number (T after its 143B), 0 and 0, so SINTRAN reads the
device from the word at that address and the part and wait flag from word 0.

- Under sintranx (log): the list 44B, 0, 0; word 44B 135004B, word 0 113004B.
- On lane 2 (SERVER-ADM under the debugger, SYSTEM at the console, breakpoint on 423B with A 327B): the list 1,
  0, 0 (the console's terminal is 1); word 1 0, word 0 113004B. After the call: P+1, A 177777B, the other
  registers as before. SERVER-ADM then printed its banner (DMA-SERVER command program, version 27) and
  `Server system   :`.

The SERVER-ADM:PROG run on lane 2 came from the owner's test root (SYSTEM); the copy the application lane ran
was gone, so the two files were not compared.

## Probes

`tools/image/lane2-nd100.sh`, SYSTEM on terminal 1, a fresh copy of the base pack each time.

MRSV (`tools/image/nd100-probes/MRSV.MAC`), the list holding the addresses of DEV, IOFL, WF; input part:

| Case | Call | Return |
|---|---|---|
| A, C | 122B of 1 (the own terminal), wait flag 1, then 0 | P+1, A 0 |
| E, G | 122B of 44B, wait flag 1, then 0 | P+1, A 0 |
| B, D, F, H | 123B after each | P+1, A 0 |

MRSW (`tools/image/nd100-probes/MRSW.MAC`), part and wait flag 113004B, as SERVER-ADM gives them:

| Case | Device | Return |
|---|---|---|
| A | 0 (SERVER-ADM on lane 2) | P+1, A 177777B |
| B | 135004B (SERVER-ADM under sintranx) | P+1, A 177777B |
| C | 44B | P+1, A 0 |
| D | 1 | P+1, A 0 |

Run by an AI session; no real ND hardware.

## Built

ndmonlib `mon_work_122B_ReserveResource`: part and wait flag 113004B on device 0 or 135004B give A 177777B.
44B and 1 with that part gave A 0, but which part SINTRAN reserved was not seen, so they still stop by name.
MRSV's cases were already answered the same way (tests added).

## MRSX: SERVER-ADM's second call (2026-12-23)

With the first call answered, SERVER-ADM under sintranx stopped at a second 122B (P 000430B). Before it the program
stores 1 in the list's part address (word 330B), so SINTRAN reads the part from word 1 and the wait flag from word 0.
Under sintranx: device 135004B (word 44B), part 0 (word 1), wait flag 113004B (word 0). On lane 2 at the console the
device would be word 1, 0. The sintranx log only; the second call was not watched on lane 2 under the debugger.

MRSX (`tools/image/nd100-probes/MRSX.MAC`), input part, wait flag 113004B, each 122B followed by 123B of the same
device and part (`tools/image/lane2-nd100.sh`, SYSTEM on terminal 1, a fresh copy of the base pack):

| Case | Call | Return |
|---|---|---|
| A, B | 122B, then 123B, of 135004B | P+1, A 177777B both |
| C, D | 122B, then 123B, of 0 | P+1, A 177777B both |
| E, F | 122B, then 123B, of 44B | P+1, A 0 both |
| G, H | 122B, then 123B, of 1 | P+1, A 0 both |

So the input part is the one these calls reserve: 123B of the input part gave it back with A 0. Run by an AI session;
no real ND hardware.

Built: ndmonlib `mon_work_122B_ReserveResource`, input part with wait flag 113004B: devices 0 and 135004B give A
177777B, devices 1 and 44B reserve the input part and give A 0; a busy device with that wait flag still stops by name.
