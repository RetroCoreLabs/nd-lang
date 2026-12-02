# Tutorial T0411 and T1806, and 35B OutNumber, under SINTRAN III (2026-11-30)

Who ran it: the nd-lang session, on the emulators only (no real ND hardware). Lane 2: SINTRAN III VSX/500 L on
nd100x with its emulated ND-5000, a private copy of `ND5000.IMG` per run, with
`tools/image/lane2-probes.sh` (real PLANC-500 G and ND Linker B01). Each probe was run once.

## Why

The `.out` files of `tests/tutorial/ch04/T0411` and `ch18/T1806` were made in October on nd500x
without SINTRAN (lane 1, an older ndmonlib). After ndmonlib took the SINTRAN III answers of 2B
and 43B (`moncall-t1-2b-2026-11-30.md`, `moncall-t2-2026-11-30.md`), `tutorial_host` printed
something else than those files. The two programs were run under SINTRAN III to see which side
was right.

## T0411 and T1806

The real compiler's object was the same on both lanes (`lane2-probes.sh`: NRF=same).

| Program | nd500x, October (the old `.out`) | SINTRAN III |
|---|---|---|
| T0411 `OUTPUT(0,'A','to device 0$')` | `to device 0` printed | nothing printed |
| T1806 `CloseFile` of file 5, never opened | handler ran, `ERRCODE` 87 | no error, the program goes on |
| T1806 `OutNumber(1, 42)` | `42` | ` 42D` |

The `.out` files now hold what SINTRAN III printed (`output.txt` of the run, copied unchanged).
The first two rows agree with today's ndmonlib; the third did not and was fixed in ndmonlib
1011dec (its BUGS.md M19).

## 35B OutNumber from a PLANC-500 program

Probes ON35, ON35B, ON35C, ON35D: `OutNumber(format, number)` between `[` and `]`.

| Format | Number | Printed |
|---|---|---|
| 1, 10, 0, 3, 7 | 42 | ` 42D` |
| 10 | 0, 1, 9, 32767, 32768, 65536, 100000 | ` 0D`, ` 1D`, ` 9D`, ` 32767D`, ` 32768D`, ` 65536D`, ` 100000D` |
| 10 | 2147483646, 2147483647, -2147483648, -2147483647, -2147483646 | ` 2147483646D`, ` 2147483647D`, ` 2147483648D`, ` 2147483649D`, ` 2147483650D` |
| 10 | 2147484296, 2684354559, 3000000000, 3000000001, 3100000000, 3147000000, 3147483647 (as unsigned words) | each printed as it is, ` ...D` |
| 10 | 3147483648, 3147483649, 3148000000, 3200000000, 3221225470, 3221225471, 3221225472, 3758096383, 4000000000, 4026531839, 4026531840, 4293918720, 4294901760, 4294934528, 4294867296, 4294967254, 4294967295 (as unsigned words) | ` 0D` |
| 8 | 42, -42, 65536 | ` 00000000052B`, ` 37777777726B`, ` 00000200000B` |
| 16 | 42, -1, 65536 | `0000002AH`, `FFFFFFFFH`, `00010000H` |
| 2 | 42 | `00 000 000 000 000 000 000 000 000 101 010 ` |
| 2 | -1, 0 | the same groups of 1s, of 0s |

So the number is the whole 32-bit word without sign; decimal prints ` 0D` from 3147483648
(2^31 + 10^9) up, measured on both sides of that edge. Why that edge was not looked into.
The ND-100 form was not measured.
