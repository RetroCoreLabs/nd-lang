# How the ndfs libraries count disc pages, checked against SINTRAN (2026-12-21)

Lane B, asked by Ronny through the coordinator. The question: do the four NDFS libraries count disc pages
the way SINTRAN III does? The four are norskdata-ndfs C, Python and TypeScript, and RetroIO C#.

The authority is MON lane 2's carve of DIRECTORY-STATISTICS and the routines that write the master block's
unreserved count: NDInsight
`tools/sintran-segment-carver/versions/L-VSX-500/re/file-system-s3fs/routines/141531-DIRST/README.md`
(NDInsight c0b3edcd). Its rules, as MON lane 2 confirmed them for this check ("read" = read in the L07 code,
"measured" = run on lane 2):

| Operation | What SINTRAN does to the unreserved count (master block word 23B) | |
|---|---|---|
| CREATE-DIRECTORY | set to the size, minus 1 for page 0, minus 1 for each bit-file page | read |
| CREATE-USER | no change | read, measured |
| GIVE-USER-SPACE n | minus n; below 0: error 54B, nothing changed | read, measured |
| TAKE-USER-SPACE n | plus n; new reserved below the pages used: error 55B; n < 0: 174B | read, measured (success case) |
| DELETE-USER | plus the user's reserved pages (ALPOF) | read, measured |
| user-file write (WUSER) | minus (new index pages + 1 new data page); plus 1 when it frees a page | read; when the freeing runs: not read |
| object-file write (WOBJE) | minus the new index pages only. The new object-file data page is charged to the user (CUSED) | read |
| file data pages | no writer of word 23B found other than the routines above. DEPO and a few calls whose field could not be resolved are not read | NOT VALIDATED |

DIRECTORY-STATISTICS prints the stored unreserved count. It counts UNUSED as the 0 bits of the bit file for
pages 0 .. size-1 only, and LARGEST as the longest run of 0 bits, carried across bit-file blocks. OUT OF is the size.

Check numbers (the lane-2 pack, nd100x `ND5000.IMG`; the image has 38400 pages, the directory has 36945):
unreserved 4986, unused 19382 (base pack; 19381 after the DST2 run), size 36945, largest run 11756. DST4:
GIVE 10 → 4976, TAKE 5 → 4981, DELETE-USER → 4986.

## The table before the fixes

Today all four libraries RECOMPUTE the unreserved count after every write that touches the bit file or a quota:
capacity − bit-file pages − 4 − the sum of the users' reserved pages. SINTRAN instead KEEPS a counter and moves
it by the amounts in the table above.

| Operation | C (norskdata-ndfs `ndfs-c`) | Python (`ndfs-py`) | TypeScript (`ndfs-ts`) | C# (RetroIO `RetroIO.Storage.Ndfs`) |
|---|---|---|---|---|
| a fresh directory's unreserved | matches: the recompute equals CRDIR + WUSER + WOBJE for a fresh directory (4986 on the lane-2 pack) | matches | matches | matches |
| CREATE-USER | matches with 0 reserved. `add_user(name, n)` with n > 0 is CREATE-USER + GIVE, but without the 54B check (src/filesystem.c:3100) | same (filesystem.py:451) | same (ndfs-filesystem.ts:442) | same (NdfsFileSystem.cs:942) |
| GIVE-USER-SPACE | **differed**: no 54B; the count was clamped at 0 (filesystem.c:3171) | **differed** (filesystem.py:496) | **differed** (ndfs-filesystem.ts:486) | **differed** (NdfsFileSystem.cs:1109) |
| TAKE-USER-SPACE | **differed**: no 55B, a quota below the pages used was taken | **differed** | **differed** | **differed** |
| DELETE-USER | matches: the recompute gives the reserved pages back (filesystem.c:3149) | matches (filesystem.py:480) | matches (ndfs-filesystem.ts:469) | matches (NdfsFileSystem.cs:1063) |
| file create, extend, delete | matches: data pages do not move the count | matches | matches | matches |
| object file grows an index or sub-index page (WOBJE) | **differs**: the recompute ignores it (the sub-index change is at filesystem.c:1351) | **differs** | **differs** | **differs** |
| user file grows a page (WUSER) | **differs**: the recompute ignores it | **differs** | **differs** | **differs** |
| a pack whose stored count is not the formula's | **differs**: the first write overwrites it with the formula (persist_master_block, filesystem.c:2030) | **differs** (_persist_master_block, filesystem.py:2407) | **differs** (persistMasterBlock, ndfs-filesystem.ts:2328) | **differs** (PersistMasterBlock, NdfsFileSystem.cs:117) |
| UNUSED (free pages) | **differed**: counted the whole image, the same formula as Python (not run on the pack) | **differed** (20836, measured) | **differed** | **differed** (BitFile.GetFreePages, the whole image) |
| LARGEST free run | **missing** | **missing** | **missing** | **missing** |
| checks and repairs | - | - | - | **differs**: NdfsAnalyzer.ValidateUnreservedPages (NdfsAnalyzer.cs:592-611) warns when unreserved is not the free count, and NdfsRepairTool.FixUnreservedPages (NdfsRepairTool.cs:391-414) writes the free count into it. The carve says these are different numbers (4986 against 19382) |

## Fixed, test-first

Each new test was run and seen to fail before the fix.

**norskdata-ndfs 7574a09**, C, Python and TypeScript in one commit, as the repository keeps them in step:

- **Free pages:** counted over pages 0 .. capacity−1 only.
  - C: `ndfs_bf_count_free_in_capacity` (src/bit_file.c:154), used by `ndfs_get_free_pages` (src/filesystem.c:3964).
  - Python: `BitFile.count_free_in_capacity` (bit_file.py:191), used by `get_free_pages` (filesystem.py:743).
  - TypeScript: `countFreeInCapacity` (bit-file.ts:155), used by `getFreePages` (ndfs-filesystem.ts:950).
- **Largest free run (new):**
  - C: `ndfs_bf_largest_free_run` (bit_file.c:170) and `ndfs_get_largest_free_run` (filesystem.c:3974).
  - Python: `largest_free_run` (bit_file.py:201) and `get_largest_free_run` (filesystem.py:748).
  - TypeScript: `largestFreeRun` (bit-file.ts:170) and `getLargestFreeRun` (ndfs-filesystem.ts:957).
- **The quota refusals:** a raise larger than the unreserved pool is refused (54B; C `NDFS_ERR_NO_SPACE`,
  Python and TypeScript `False`). A cut below the pages used is refused too (55B; C `NDFS_ERR_QUOTA`). Nothing
  changes in either case.
- **Tests:**
  - C: `test_free_count_and_largest_run_stop_at_capacity` (tests/test_bit_file.c) and
    `test_give_and_take_user_space_refusals` (tests/test_write_comprehensive.c).
  - Python: `TestDirectoryStatisticsCounts` (tests/test_bit_file.py) and `test_give_and_take_refused_as_sintran`
    (tests/test_user_management.py).
  - TypeScript: the same two cases in tests/bit-file.test.ts and tests/user-management.test.ts.
- **Existing tests changed:** six tests gave a fixed 999, 2000, 5000 or 9999 pages, more than the small test
  image's pool. They now give the old quota plus the whole pool, so they still test what they tested.
- **Runs after the fix:** C `ndfs_tests` ALL TESTS PASSED. Python 616 passed, 7 skipped. TypeScript 558 passed
  in 39 files.
- **CI:** this repository runs no workflow on a push to main, only release builds on a tag, so nothing was run there.

On the lane-2 pack, ndfs-py by hand (the pack is not in the repository): unreserved 4986, free pages in the
capacity 19382, largest run 11756. These are SINTRAN's numbers.

**RetroIO cbd4c284**, C# (CI build and Docs passed):

- **Free pages:** `BitFile.GetUnusedPages` (pages 0 .. capacity−1). Five of the six `GetFreePages` callers were
  switched to it. The bitmap report keeps the whole-image count, so that its Total = Used + Free stays true.
- **Largest free run (new):** `BitFile.GetLargestFreeRun`.
- **`UpdateUserQuota`:** the 54B and 55B refusals (NdfsFileSystem.cs:1124-1133).
- **Tests:** 8 new tests in `tests/RetroIO.Tests/NdfsDirectoryStatisticsTests.cs`, failing 0/8 before the fix and
  passing 8/8 after. The full RetroIO.Tests project passed 2915, with 0 failed.
- **An explicit test** reads the lane-2 pack from the variable `RETROIO_ND5000_IMG`. It gave 4986 / 19382 / 11756 /
  36945, but it was not run before the fix.
- **One existing test** (`UpdateUserQuota_IsWrittenToTheDisk`) gave a raise on an image whose pool is 0. It now
  lowers the quota instead.

## Not fixed: needs a decision or more of the carve

- **Recompute against counter.** Making the libraries keep SINTRAN's counter would replace the recompute in all
  four. The recompute was chosen on purpose (norskdata-ndfs docs/NDFS-ALLOCATION-RULES.md section 7a, measured with
  SINTRAN M). It gives SINTRAN's number for a fresh directory and the lane-2 pack, but not after the object file or
  user file grows an index page, and it overwrites a stored count that differs. This is a change of approach, so it
  is a question for Ronny.
- **WUSER's give-back of one page:** the code is read, but the condition that leads there is not. It cannot be
  coded.
- **DELETE-USER of a user with files:** whether SINTRAN refuses is not read. All four libraries refuse.
- **TAKE with n < 0 (174B):** the library APIs take a new absolute quota, so there is no negative n.
- **`add_user` with a quota:** this is CREATE-USER + GIVE, and it has no 54B check yet. It is left for the same
  decision as the counter.
- **RetroIO's analyser and repair tool:** they compare the unreserved count with the free count, and the repair
  overwrites it with the free count. By the carve these are different numbers, so on a real pack the analyser warns
  falsely and the repair writes a wrong value. Removing or changing them is for Ronny to decide.
- **RetroIO's quota auto-expansion on file write** (NdfsFileSystem.cs, around lines 448 and 3280) checks free disc
  pages, not the unreserved count that GIVE-USER-SPACE checks. Not changed.
