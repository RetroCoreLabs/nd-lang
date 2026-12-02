# 50B OpenFile on a file already open, and 43B CloseFile -1 (2026-12-01)

Who and where: the nd-lang session. Lane 2 = SINTRAN III VSX/500 L on nd100x with its ND-5000 (private pack copy,
`tools/image/lane2-probes.sh`, user LANE2). Lane 1 = the same real PLANC-500 G and LINKER-B01 under
nd500x (`tools/oracle/planc500-oracle.sh`, a private root). No real ND hardware.

## Why

LINKAGE-LOAD-H02 in nd500x opens its own DESCRIPTION-FILE:DESC with access 2, opens
(SYSTEM)DESCRIPTION-FILE:DESC with access 2, closes file 101B, then opens its own DESC with 2 again.
ndmonlib gave 116B and NLL printed `Fatal error on the "DESCRIPTION-FILE"`.

## Probe G5DA (`tools/image/nd500-probes/G5DA.PLNC`)

Pairs of opens of one file; CloseFile -1 before each pair. The work user had a DESCRIPTION-FILE:DESC
(the COBOL-85-K01 floppy's, strings rewritten to `(PACK-ONE:LANE2)`). Columns: case, R (error return)
or N, ERRCODE, file number (all octal).

| case | open | lane 2 | lane 1 before | lane 1 now (ndmonlib 70e0f63) |
|---|---|---|---|---|
| 1 | `"G5-A"` access 0 | N 0 101 | N 0 101 | N 0 101 |
| 11, 12 | 2, then 2 | N 0 101, R 105 | N 0 100, R 116 | N 0 100, R 105 |
| 21, 22 | 1, then 1 | N 0 101, N 0 102 | N 0 100, N 0 101 | N 0 100, N 0 101 |
| 31, 32 | 1, then 2 | N 0 101, R 105 | N 0 100, N 0 101 | N 0 100, R 105 |
| 41, 42 | 2, then 1 | N 0 101, R 116 | N 0 100, R 116 | N 0 100, R 116 |
| 51, 52 | 0, then 0 | N 0 101, R 105 | N 0 100, R 116 | N 0 100, R 105 |
| 61, 62 | DESCRIPTION-FILE:DESC 2, then 2 | N 0 101, R 105 | N 0 100, R 116 | N 0 100, R 105 |
| 71, 70, 72 | DESC 2; (SYSTEM)DESCRIPTION-FILE:DESC 2; close that; DESC 2 | N 0 101; R 113; R 105 | see below | N 0 100; R 105; R 105 |

- File numbers: after CloseFile -1 SINTRAN III gave 101B, as for the first open: 100B, the scratch
  file, stays open. The manual says -1 closes "all files not permanently open" and -2 the scratch file
  too. ndmonlib closed the scratch file on -1; fixed in ndmonlib 70e0f63 (the "lane 1 now" column
  was run with 3d4636d). With nd500x 04084cd (ndmonlib 70e0f63) lane 1 gives every line of lane 2,
  file numbers included, except case 70.
- Case 70: 113B is "Not read and write access" (LANE2 may not open SYSTEM's DESC for write). Lane 1
  gave 105B because the oracle script's private root links DOMAIN-USER's DESC and SYSTEM's to one host
  file (inference from the 105B; not checked). ndmonlib does not model file access rights.

## What changed

- ndmonlib 3d4636d: the table above (`open_again_answer` in `src/support/mon_file_table.c`); every
  pair not measured stops by name. That an ND-100 program gets the same is inference.
- ndmonlib 70e0f63: 43B -1 leaves the scratch file open.
- With both, LINKAGE-LOAD-H02 in nd500x gets its DESC as 101B, as under SINTRAN III; the file it
  closes by number, 101B, is then its own DESC, and the next open succeeds. Before, the DESC was 100B
  (the scratch file had been closed by -1), so NLL closed (SYSTEM)'s DESC instead and opened its own
  a second time. NLL now loads a PLANC-500 program with MON-CALL-LIB-A00 and PLANC-LIB.
  On 105B NLL calls 104B HOLD 2 seconds and tries again (see `moncall-104b-2026-12-01.md`).
