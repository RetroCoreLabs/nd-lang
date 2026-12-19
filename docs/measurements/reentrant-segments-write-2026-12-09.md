# A write into a reentrant segment's page after MON 323B (2026-12-09)

Why: in sintranx, ten ND-100 product programs stopped with `[STOP] protect violation at P=000314B` right
after their reentrant segments were put over them with MON 323B, each at the first address of its
segment's Bank 2 (OEB-FIRE1-A00 and TLX-RP0-B00 002000B, PG-MAIN-NO-K66 024000B, PG-BATCH-1-K66 014000B,
WP-MAIN-EN/NO-M05 012000B, WP-MAIN-NO-M07/M08 004000B, DS-BACKUP-NO-D04 116000B, UE-MEMAIN-NO-B01
166000B). ndmonlib enters a segment's pages without write permit, as SINTRAN's REPT does
(protect word AND 073777B). This page records what real SINTRAN does on such a write.

Where: lane 2 = SINTRAN III VSX/500 L on nd100x, a private copy of the base pack `ND5000.IMG`. Run by
Claude for the owner.

## 1. What the sources say

`MP-P2-2.NPL` IIC02 (072140B), the level 14 protect violation routine: after `*TRA PGS`, a permit
violation (PGS bit 14) in a user page table (UPITN or UPITA), with SEGMC not 0, whose PIT entry has no
WPM, in a segment whose SGSTA has WPM, with the page inside LOGAD..LOGAD+SEGLENGTH, goes to `WREENT` on
monitor level (`GO FAR ACTMON`). Every other case gives 9ERR #31 and ABOR. The P register is set back
to the instruction unless it was a fetch fault. `WREENT` itself (WREEN 034621B in the L07 symbols) is
not in the NPL sources, so what it does was measured.

## 2. The measurement (probes MONSO3, MONSO4)

Pack: `ND5000.IMG` with `LOAD-REENTRANT-SEGMENT (SYSTEM)DS-SEG1-D04 DS1D` typed as SYSTEM first
(`tools/image/lane2-commands.sh`, DS-SEG1-D04:PROG from the floppy `210691D04-XX-01D`). Then
`tools/image/lane2-nd100.sh` with `tools/image/nd100-probes/MONSO3.MAC` and `MONSO4.MAC`, in one boot.
W = 140000B (page 60B), V = 140001B (the next word of that page), C = 000100B.

```
MONSO3
1N                          323B (0, 0, 100B, 0, 0, 1)
3S 000132                   322B DS1D
4N 144151 050077 170523     323B (DS1D, 60B, 10B, 100B, 0, 0): W, V, C
6N 000222 050077 170523     W := 222: W, V, C
MONSO4
1N
3S 000132
4N 144151 050077 004361     DS1D over pages 60B-67B again: W, V, C
```

`ndtool --export-segment DS1D` on the pack: word 140000B = 144151B, word 140001B = 050077B.

Read:
- The write did not stop the program, and W reads back 222.
- V, a word of the same page that was not written, still reads DS1D's 050077B: the whole page was
  copied, not cleared.
- The next program that puts DS1D over the same pages reads DS1D's own 144151B at W: the segment's
  pages were not changed. So the program that wrote got its own copy of the page.
- Not measured: which protect word the copy gets (only that it reads and writes), and what a second
  write into another page of the area does beyond the same.

## 3. A monitor call's write into the page (probes MONSO10, MONSO4; 2026-12-19)

Why: in sintranx, `UE-FUNC-C START` (a reentrant subsystem set up by UE-LOAD:MODE) stopped at MON 144B with
"the call wrote to address 075675B, which is not in the program's memory": the call read 2120B bytes of
`DDBTABLES-E:VTM` into pages of the subsystem's reentrant segment. On lane 2 the same call returns
(xmsg-200b-plan-2026-12-18.md section 21). Section 2 measured a store by the program; this one measures a write
by a monitor call.

Run: the base pack `ND5000.IMG` (nd100x repository copy) with `DS-SEG1-D04:PROG` put on SYSTEM and
`LOAD-REENTRANT-SEGMENT (SYSTEM)DS-SEG1-D04 DS1D` typed (`tools/image/lane2-commands.sh`), then
`tools/image/lane2-nd100.sh` with `MONSO10.MAC` and `MONSO4.MAC` in one boot, nd100x 42bd70c. MONSO10 is MONSO3
with case 6 replaced by MON 113B GetCurrentTime, whose 7-word array is at W = 140000B; V = 140010B, a word of
page 60B the call does not write.

```
MONSO10
1N
3S 000132
4N 144151 004616 153323     DS1D over pages 60B-67B: W, V, C
6N 000060 004616 153323     after MON 113B into W..W+6: W, V, C
MONSO4
1N
3S 000132
4N 144151 050077 004361     DS1D over pages 60B-67B again: W (140000B), 140001B, C
```

Read:
- The call returned (P+1, the program went on) and W reads back the call's word (000060B; a clock field).
- V, a word of the same page the call did not write, still reads DS1D's word.
- The next program that put DS1D over the pages reads DS1D's own 144151B at W: the segment was not changed.
- So a monitor call's write into a reentrant page gives the program its own copy of the page, as the program's
  own store does (section 2). How SINTRAN gets there inside the call (a protect violation of the monitor's
  write through the alternative page table, or a check before the transfer) is not measured.

## Used by

ndmonlib `mon_nd100_protect_violation` (`src/handlers/mon_323B_SegmentOverlay.c`, 08689e8) and the
323B YAML; nd100x run library `run_fault_taken` and `ndmon_page_own_copy` (ec48b3a); section 3: nd100x `ndmon_write_word`
(a monitor call's write gets the same own copy; test `test_run_end`, subsystem MONWSUB).
