# S3FS against ndfs-c: what the C library lacks or does differently (started 2026-12-19)

Why: Ronny wants the SINTRAN III file-system segment (S3FS) carved in full and understood at
pseudo-code level, to see what the ndfs C library is missing. This page is the comparison. It
grows one area at a time, as the carve does.

Where the carve is: NDInsight, `tools/sintran-segment-carver/versions/L-VSX-500/re/file-system-s3fs/`
(README with the map and the calling convention, `ROUTINE-INDEX.md` with all 894 labels, one
folder per routine). SINTRAN version: L07 (`segments/006-S3FS.bin`, load address 26000B).
ndfs-c: repository `norskdata-ndfs`, folder `ndfs-c`, read at commit `011fa07`.

Rules for a row: the S3FS side is read in the bytes, with the address. Anything not read is
written NOT VALIDATED. Error numbers are octal.

## Status

| Area | Carved | Compared |
|---|---|---|
| Give / take object blocks | `GIOBL`/`TAOBL` 144767B-145213B, `RUSER` 053246B | yes, below |
| Everything else | index and `.ASM` only | not yet |

## Object blocks (@GIVE-OBJECT-BLOCKS, @TAKE-OBJECT-BLOCKS)

S3FS routine: `GIOBL` 144771B (give) and `TAOBL` 144767B (take), one body; user entry read with
`RUSER` 053246B. ndfs-c: `src/filesystem.c` `ndfs_give_object_blocks`, `ndfs_take_object_blocks`;
`src/user_entry.c` `ndfs_ue_from_bytes`, `ndfs_ue_to_bytes`.

| # | Behaviour | S3FS (address) | ndfs-c (file, function) | Verdict |
|---|---|---|---|---|
| 1 | Where the numbers live | User entry word 27B = bytes 46-47: bits 4-15 = max blocks - 1, bits 0-3 = allocated - 1 (GIOBL 145043B-145062B; entry at RUSER buffer+25B, 053337B) | byte 47 only: high nibble max - 1, low nibble allocated - 1 (`user_entry.c` `ndfs_ue_from_bytes`) | Same for every real disc seen. S3FS shifts the whole word, so a non-zero byte 46 would count in the maximum; ndfs-c ignores byte 46. Differs only if byte 46 is ever non-zero. |
| 2 | Size of the count | Must fit in one word and be at most 17B (15), else error 174B (145026B-145032B). 0 passes this test and would change nothing (whether `CLPAR` itself refuses 0 is NOT VALIDATED). | `count < 1` refused with `NDFS_ERR_INVALID_ARG`; no own upper bound (`ndfs_give_object_blocks`, `ndfs_take_object_blocks`) | ndfs-c refuses 0; SINTRAN may accept it (see the S3FS cell). Over 15 cannot fit in either. |
| 3 | Give: ceiling | max - 1 + count over 17B gives error 210B (145050B-145055B) | new max over 16 gives `NDFS_ERR_OUT_OF_RANGE` | Same limit (16 blocks). |
| 4 | Take: floor | max - 1 - count below 0 gives error 174B (145064B-145067B) | new max below 1 refused | Same limit. |
| 5 | Take below the allocated number | ALLOWED. For each block above the new maximum, from the top: build `block*2^13 + user*2^3`, call `FINDX`; if `FINDX` gives 8 double words, all must be 0, else error 52B. Then allocated - 1. The new allocated number is written with the new maximum (145075B-145154B). | REFUSED: `new_max < allocated_object_blocks` gives `NDFS_ERR_OUT_OF_RANGE` (`ndfs_take_object_blocks`) | **ndfs-c lacks this.** SINTRAN gives back empty blocks above the new maximum and lowers the allocated count. What the 8 double words are (object-file index entries is the guess) is NOT VALIDATED. |
| 6 | Who may do it | `GNFLA` flag bit 3 set: error 3212B. Bit 13 clear: `TUSSY` must succeed (145011B-145022B). The manual (ND-60.128.5 page 152) says only SYSTEM may give blocks on a hard disk. What the bits mean and which right `TUSSY` tests: NOT VALIDATED. | none | ndfs-c has no rights check. Is that wanted in a library? A question for the ndfs-c lanes, not a defect by itself. |
| 7 | Writing the byte back | Stores the computed word as it is (145154B), no clamp | `ndfs_ue_to_bytes` clamps max to 1..16 and allocated to 1..max | ndfs-c silently changes values it did not compute: an entry with allocated over max would be rewritten. SINTRAN cannot produce one (row 5), so this matters only for damaged discs. |
| 8 | Users per directory | User file read 32 entries per page, at most 8 pages (256 users); a user index over 377B stops the system with ERRFATAL (RUSER 053310B-053314B) | not checked yet | Open. |

Not measured on the running machine yet: TAKE-OBJECT-BLOCKS below the allocated number (row 5),
the error texts of 52B, 174B, 210B and 3212B, and a count of 0 (row 2). The 2026-12-18 run
(`user-file-limit-2026-12-18.md`) measured GIVE and the 257th file only.
