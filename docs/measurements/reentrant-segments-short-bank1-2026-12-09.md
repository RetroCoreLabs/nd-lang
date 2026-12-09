# Reentrant segments from two-bank :PROG files whose Bank 1 is shorter than 64 pages (2026-12-09)

Why: in sintranx, 30 product install lines (LOAD-REENTRANT-SEGMENT and DUMP-PROGRAM-REENTRANT, typed
as SYSTEM at @) stopped with `not done: a two-bank :PROG whose Bank 1 is not 64 pages or whose Bank 2
does not start on a page (not measured)`. The earlier measurement
(`reentrant-segments-2026-12-04.md` section 4) had one two-bank file only, NOTIS-DS-NO-D04, whose
Bank 1 is 64 pages. Every refused file has a shorter Bank 1, and TF-MAIN-N09's Bank 2 starts in the
middle of a page (073000B).

Where: lane 2 = SINTRAN III VSX/500 L on nd100x, a private copy of the base pack `ND5000.IMG`.
Run by Claude for the owner with `tools/image/lane2-commands.sh` and `lane2-commands/SEGB.cmds`
(ND_WORK_USER=SYSTEM), the three files put on (SYSTEM) as they are in the sintranx test root.
The loader code (LRESE 043171B in the command table) is not carved; the rule below is read from
the segments only.

## 1. The files (header words 2-5)

| File | Bank 1 | Bank 2 |
|---|---|---|
| WP-PRM-M08 | 0-073652B (30635 words, 30 pages) | 014000B-032376B (7423 words) |
| TF-MAIN-N09 | 0-170350B (61673 words, 61 pages) | 073000B-176212B (34443 words) |
| WP-PRINT-N09 | 0-1760B (1009 words, 1 page) | 170000B-170143B (100 words) |

Bank 1 from byte 512, Bank 2 from byte 0x20200 of the file, as for NOTIS-DS-NO-D04.

## 2. What SINTRAN printed

```
LOAD-REENTRANT-SEGMENT (SYSTEM)WP-PRM-M08 WPPRMM          an empty line, @
DUMP-PROGRAM-REENTRANT NOTIS-TF (SYSTEM)TF-MAIN-N09 TFMAINN   an empty line, @
DUMP-PROGRAM-REENTRANT WP-PRINT (SYSTEM)WP-PRINT-N09 WPPRINN  an empty line, @
```

`ndtool --segments -v` on the pack afterwards:

```
 132  WPPRMM    000000    78  0   8179  8307  5OK  ... LOGAD 000100 FLAG 000121 SGSTA 160000 BPAGL 000000
 133  TFMAINN   000000   128  0   8257  8385  5OK  ... LOGAD 000100 FLAG 000121 SGSTA 160000 BPAGL 000000
 134  WPPRINN   000000   125  0   8385  8513  5OK  ... LOGAD 000100 FLAG 000121 SGSTA 160000 BPAGL 000000
```

## 3. The pages (`ndtool --export-segment`, compared word by word with a script)

78 = 100B + 14 (Bank 2 ends on its page 13), 128 = 100B + 64 (page 77B), 125 = 100B + 61 (page 74B).

| Segment | Bank 1 at word 0 | pages after Bank 1 to 77B | Bank 2 at 100B*2000B + first | Bank 2 pages below its first |
|---|---|---|---|---|
| WPPRMM | 30635 of 30635 equal | 34816 words, all 0 | 7423 of 7423 equal | 6144 words, all 0 |
| TFMAINN | 61673 of 61673 equal | 3072 words, all 0 | 34443 of 34443 equal | 29696 words, all 0 |
| WPPRINN | 1009 of 1009 equal | 64512 words, all 0 | 100 of 100 equal | 61440 words, all 0 |

The other words (after a bank's last word to its page end, and TFMAINN's 512 words 272000B-272777B
below Bank 2 in its first page) were checked against the loader-buffer rule of the earlier page
(each bank moved through a 140000B-word buffer, each piece from buffer word 0, whole pages written),
simulated over the three loads in order:

- With Bank 2's piece from buffer word 0: TFMAINN differs in 7859 words, the other two are equal.
- With a bank's first piece from buffer word (first address AND 1777B): all three equal, every word.
  TFMAINN's words 272000B-272777B are buffer words 0-777B, which held its own Bank 1 words
  140000B-140777B (the second piece of Bank 1).

Only WPPRMM's 85 words after Bank 1 (073653B-073777B) come from the buffer before any load since the
boot; they were 0. One case only: what the buffer holds before the first load is still not known.

Not measured: a bank not on a page that needs more than one buffer piece (more than
140000B - offset words); ndmonlib stops on it by name.

## Used by

ndmonlib `mon_segments.h` / `mon_segments.c` (build_pages, bank_through_buffer) and its test
`test_command_line` (short_bank1_segments).
