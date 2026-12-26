# Round 64: the 17 "END OF FILE at load" rows

Round 64 ran on sintranx m17 (md5 068ac787e30b45641205aa4c8f1a6fa7). In all 17 rows, `LOAD-BINARY <file>`
printed a blank line, `END OF FILE`, a blank line and `@`. Round 44 counted these rows as "starts", because
that runner had no separate group for them.

Real SINTRAN has been measured for 2 of the 17 rows only. That was lane 2 boot 132, as SYSTEM, on the lane-2
pack (`~/mlow-keep/b132-transcript.txt` in WSL). `LOAD-BINARY ENCOSE0-DUMP` and `LOAD-BINARY ENCOS-SER-B0-B01`
each gave a blank line, `END OF FILE`, a blank line and `@`, the same as sintranx.

For the other 15 rows the verdict below comes from the shape of the file in the round's test root. Only a
lane-2 load of the file itself settles it. "Shape" here means the leading zero bytes before the first byte
that is not zero, and the size. Files with the same shape as the two measured ones are marked as probably the
same. That is a reading of the bytes, not a measurement.

| Row (file:type) | User | Size (bytes) | Zero bytes at the start | Verdict |
|---|---|---|---|---|
| ENCOS-SER-B0-B01:BPUN | UTILITY | 131205 | 63 | **same as real** (boot 132) |
| ENCOSE0-DUMP:BPUN | UTILITY | 41093 | 63 | **same as real** (boot 132) |
| ENCOS-SER-B1-B01:BPUN | UTILITY | 131205 | 63 | same shape as boot 132: probably the same, not measured |
| ENCOS-SER-B2-B01:BPUN | UTILITY | 131205 | 63 | same shape: probably the same, not measured |
| ENCOS-SER-B3-B01:BPUN | UTILITY | 131205 | 63 | same shape: probably the same, not measured |
| XDA0002:BPUN | UTILITY | 82053 | 63 | same shape: probably the same, not measured |
| TCP-SER-B0-D02:BPUN | TCP-IP | 131205 | 63 | same shape: probably the same, not measured |
| TCP-SER-B1-D02:BPUN | TCP-IP | 131205 | 63 | same shape: probably the same, not measured |
| TCP-SER-B2-D02:BPUN | TCP-IP | 131205 | 63 | same shape: probably the same, not measured |
| TCP-SER-B3-D02:BPUN | TCP-IP | 131205 | 63 | same shape: probably the same, not measured |
| DMAC-1915G:BPUN | BPUN-FILES | 57476 | 63 | same shape: probably the same, not measured |
| FS:BPUN | RONNY | 124 | all 124 | **something else**: the whole file is zero bytes; not measured |
| CONFIGURATIO-C08:BPUN | RONNY | 1536 | 127 | **something else**: 127 zero bytes, not 63; not measured |
| RONNY:BPUN | SYSTEM | 88064 | 127 | **something else**: 127 zero bytes, not 63; not measured |
| INSTRUCTION-B:BPUN | BPUN-FILES | 46566 | 2 | **something else**: data starts at byte 2; not measured |
| MEMTOF-2326A:BPUN | BPUN-FILES | 2612 | 2 | **something else**: data starts at byte 2; not measured |
| RTC:BPUN | BPUN-FILES | 2342 | 2 | **something else**: data starts at byte 2; not measured |

Two more things are not checked:

- whether the lane-2 pack's copies of the two measured files are byte for byte the same as the test root's;
- why sintranx's loader prints END OF FILE for each shape (which word it reads, and where it stops).

## To settle the rest

One lane-2 boot that types `LOAD-BINARY` for one file of each unmeasured shape, as the row's user (or as
SYSTEM with the user named), from the same files the test root holds:

- `ENCOS-SER-B1-B01` (63 zero bytes, a second file of the measured shape);
- `FS` (all zero bytes);
- `CONFIGURATIO-C08` (127 zero bytes);
- `RTC` (data at byte 2).

If all four give END OF FILE on real SINTRAN, the 17 rows are the same as real. They then account for 17 of
the 19 fewer "starts" (121 in round 44, 102 in round 64). The other 2 rows have not been compared yet.
