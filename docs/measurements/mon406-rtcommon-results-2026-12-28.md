# MON 406B AccessRTCommon: what real answered (boots 671 and 681, 2026-12-28)

MON lane high. For question 64. The results of two lane-2 boots on real SINTRAN III VSX/500 L,
from ND-500 probes that make the monitor call directly (DEFINE-ENTRY RW 37000000406B P, so the
Monitor Call Package cannot refuse it). The carve is in `mon406-rtcommon-carve-2026-12-27.md`.

- Probes: `tools/image/nd500-probes/M406R.PLNC` (boot 671, row `MHR-406R`) and `M406S.PLNC`
  (boot 681, row `MHR-406S`).
- Records (WSL): `~/mlow-keep/b671-transcript.txt` and `~/mlow-keep/b681-transcript.txt`.
- Parameters: Func (0 read, 1 write), the RT common address (an ND-100 word address), the number of
  bytes, the buffer (two 32-bit words, 8 bytes, passed by reference). RT common is 164000B-177777B
  (6 pages, page table 1), as the L07 RT LOADER's WRITE-SEGMENT 0,,, said in boot 627.
- Each row prints: row, R (error exit) or N (normal return), ERRCODE, the routine value (W1), the two
  buffer words. All octal.

## Boot 671 (M406R)

| Row | Call | Return | ERRCODE | W1 | Buffer |
|---|---|---|---|---|---|
| 1 | read 8 bytes at 164000B | N | 0 | 0 | 0 0 |
| 2 | write 8 bytes 10111213B 14151617B at 164000B | N | 0 | 0 | 10111213 14151617 |
| 3 | read 8 bytes at 164000B (buffer set to 0 first) | N | 0 | 0 | 10111213 14151617 |
| 4 | read 8 bytes at 177776B (runs past the end) | N | 0 | 174 | 0 0 |
| 5 | read 8 bytes at 100B (outside RT common) | N | 0 | 174 | 0 0 |
| 6 | function 2 | N | 0 | 174 | 0 0 |

## Boot 681 (M406S), the program run twice in one boot

| Row | Call | Return | ERRCODE | W1 | Buffer, run 1 | Buffer, run 2 |
|---|---|---|---|---|---|---|
| 0 | read 8 bytes at 164010B | N | 0 | 0 | 0 0 | 22222222 33333333 |
| 1 | read 4 bytes at 177776B (ends exactly at 177777B) | N | 0 | 0 | 0 0 | 0 0 |
| 2 | read 0 bytes at 164000B (buffer set to 55555555B first) | N | 0 | 0 | 55555555 55555555 | the same |
| 3 | write 8 bytes 01234567B 76543210B at 164004B | N | 0 | 0 | 1234567 76543210 | the same |
| 4 | write 3 bytes (11111111B) at 164004B | N | 0 | 0 | 11111111 11111111 | the same |
| 5 | read 8 bytes at 164004B | N | 0 | 0 | 11111167 76543210 | the same |
| 6 | write 8 bytes at 177776B (past the end) | N | 0 | 174 | 0 0 | the same |
| 7 | write 8 bytes at 100B (outside RT common) | N | 0 | 174 | 0 0 | the same |
| 8 | write 0 bytes at 164004B | N | 0 | 0 | 0 0 | the same |
| 85 | read 8 bytes at 164004B after row 8 | N | 0 | 0 | 11111167 76543210 | the same |
| 9 | write 22222222B 33333333B at 164010B | N | 0 | 0 | 22222222 33333333 | the same |

## What the rows say

Measured (read straight from the rows):

- Every call took the normal return with ERRCODE 0. A refused call is shown only by W1 = 174B.
- A read or write that runs past 177777B, one outside RT common, and function 2 all give W1 = 174B
  and leave the buffer (reads) or RT common (writes; row 85 and the reads after them) unchanged.
- A read that ends exactly at the last word (681 row 1) is accepted.
- A 0-byte read writes nothing to the buffer (681 row 2); a 0-byte write changes nothing (681 rows 8
  and 85).
- RT common keeps what a program wrote after that program has ended: 681's second run read the marker
  the first run wrote (row 0). In 671, row 1 read 0 0 before the probe wrote anything.

Worked by hand (not printed by the probe):

- A 3-byte write changes exactly 3 bytes. 01234567B as 32 bits is 00 05 39 77 (hex bytes);
  11111111B is 00 24 92 49. Writing its first 3 bytes over the first and keeping the old 4th byte
  gives 00 24 92 77, which is 11111167B: what row 5 read. The second word (76543210B) is unchanged.

## For question 64

ndmonlib has no 406B: `src/handlers/mon_406B_AccessRTCommon.c` is the generated stub, which fails
loudly. Building it means a store of RT common that lives across programs, which is new state in
ndmonlib and Ronny's choice. Nothing is built.
