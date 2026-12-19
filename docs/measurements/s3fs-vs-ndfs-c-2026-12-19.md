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
| Give / take object blocks | `GIOBL`/`TAOBL` 144767B-145213B, `RUSER` 053246B, `FINDX` 052066B (with the code under `PRKEY`), the directory table `GDDRT` 050121B | yes, below |
| Bit file: one page used / free | `ALPAG`/`XRLPA`/`RLPAG` 050627B-051024B, `TPAGF` 051025B | yes, below |
| Bit file: taking a free page | `RSPAG` 051120B with `TESTB`/`TESTP` | yes, below |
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
| 5 | Take below the allocated number | ALLOWED. For each block above the new maximum, from the top: ask `FINDX` whether any of the block's 8 object-file pages exists (row 9 gives the pages); if one does, error 52B (USER HAS FILES). Else allocated - 1. The new allocated number is written with the new maximum (145075B-145154B). No page is given back. | REFUSED: `new_max < allocated_object_blocks` gives `NDFS_ERR_OUT_OF_RANGE` (`ndfs_take_object_blocks`) | **ndfs-c lacks this.** SINTRAN takes back blocks above the new maximum that have no object-file pages, and lowers the allocated count. Lane 2 OBG6 agrees (TAKE worked after the only file of block 1 was deleted, byte 47 back to 00). |
| 6 | Who may do it | `GNFLA` flag bit 3 set: error 3212B. Bit 13 clear: `TUSSY` must succeed (145011B-145022B). The manual (ND-60.128.5 page 152) says only SYSTEM may give blocks on a hard disk. What the bits mean and which right `TUSSY` tests: NOT VALIDATED. | none | ndfs-c has no rights check. Is that wanted in a library? A question for the ndfs-c lanes, not a defect by itself. |
| 7 | Writing the byte back | Stores the computed word as it is (145154B), no clamp | `ndfs_ue_to_bytes` clamps max to 1..16 and allocated to 1..max | ndfs-c silently changes values it did not compute: an entry with allocated over max would be rewritten. SINTRAN cannot produce one (row 5), so this matters only for damaged discs. |
| 9 | Where object block b of user u lives | Pages `b*2048 + u*8` .. `+7` of the object file. Read in TAOBL 145101B-145110B (`SAD ZIN 13`, `SHT ZIN 3`: shift counts octal, 11 and 3) and FINDX (K = page number in the file, 052066B-052500B). Block 0 = page u*8. Block 1 of user 0 = page 2048 = sub-index entry 4: lane 2 OBG6 saw that entry appear. | `find_free_user_slot` / `physical_slot_in_group`: block 0 at page u*8 (same); a further block goes to the first HIGHER group of 512 pages whose slot (u mod 64) is free and is not another user's home, at page group*512 + (u mod 64)*8 | **Differs.** For user 0, block 1, ndfs-c uses group 1 (page 512) when there is no user 64; SINTRAN uses page 2048. The SINTRAN formula can never hit another user's home (homes are pages 0-2047), so the "SINTRAN relocates the block if the home owner needs it" note in ndfs-c has nothing behind it in this code. Not yet read: the creating side (`CROBJ`/`CRNEW`), which TAKE's formula must match for a TAKE to work. |
| 8 | Users per directory | User file read 32 entries per page, at most 8 pages (256 users); a user index over 377B stops the system with ERRFATAL (RUSER 053310B-053314B) | not checked yet | Open. |

### Checked against lane 2 (`object-blocks-on-disc-2026-12-19.md`, runs OBG1-OBG6)

| Lane-2 result | What the code reading says | Agrees? |
|---|---|---|
| GIVE and TAKE change only byte 47 of the user entry | GIOBL stores the whole word 27B (bytes 46-47), but the new value of byte 46 is `(max-1+n) >> 4` inside the word, which is 0 whenever the 16-block limit holds (row 3). So byte 46 is written, with the value 0 it already had. | Yes. Row 1's "byte 46 counts" matters only for a disc where byte 46 is already non-zero. |
| TAKE of more than was given beyond the first: ILLEGAL PARAMETER, nothing written | max-1-n below 0 gives error 174B before WUSER (145064B-145067B) | Yes. So 174B prints ILLEGAL PARAMETER (the text is from the console, the link is this one path). |
| OBG6: TAKE SYSTEM,1 with F162 in block 1: USER HAS FILES | block above the new maximum not empty gives error 52B (145135B) | Yes. So 52B prints USER HAS FILES. |
| OBG6: after DELETE-FILE F162, TAKE works and byte 47 is 00 again | TAKE lowers the allocated nibble while it is above the new maximum and the block is empty (145075B-145154B) | Yes, if the allocated nibble was 1 after CREATE-FILE F162 (lane 2 has not yet read byte 47 at that moment). This is row 5: ndfs-c refuses that TAKE. |
| TAKE did not give back pages and did not turn the object file back from sub-indexed | GIOBL frees nothing: it only reads through FINDX and writes the user entry | Yes. |
| The object-file pages of a new block are made by the first file in it, not by GIVE | GIOBL does not touch the object file | Yes (the making itself is not carved yet: CROBJ/CRNEW are next). |

Open from this check: after F162 was deleted, FINDX either answered 
othing there or gave 8 zero double
words, while the object-file pages of block 1 stayed allocated. Which, and what the 8 double words are, is NOT
VALIDATED; FINDX is read next.

Not measured yet: a count of 0 (row 2), the texts of 210B and 3212B.

## Bit file: marking one page (ALPAG, XRLPA, RLPAG, TPAGF)

S3FS: one body at 050637B with three doors, and TPAGF 051025B. ndfs-c: `src/bit_file.c` `ndfs_bf_mark_used`, `ndfs_bf_mark_free`, `ndfs_bf_is_used`.

| # | Behaviour | S3FS (address) | ndfs-c (file, function) | Verdict |
|---|---|---|---|---|
| 10 | Which bit is page p | word p/16, bit p AND 17B, bit 0 = least significant (built `BSTA`/`BSKP` instruction run with `EXR`, 050744B-050761B, 051060B-051073B) | word N/16, bit N%16 from the least significant bit (`bf_byte_index`, `bf_bit_mask`) | Same. |
| 11 | Page out of range | page must be below the disc size from `GSIZE` and have the top two bits of the high word clear, else error 100B (050653B-050673B) | `block_id >= total_pages` refused with `NDFS_ERR_OUT_OF_RANGE` | Same idea. ndfs-c's limit is its own bitmap size, SINTRAN's is `GSIZE` (not read yet). |
| 12 | Marking a page that is already in that state | not checked: the bit is simply written | not checked either | Same. Neither catches a double free. |
| 13 | Clearing a freed page | `RLPAG` writes 1024 zero words over the page before freeing it when bit 3 of the resident cell `EXSEC` (004266B) is set; `XRLPA` never does (050674B-050715B) | never | ndfs-c lacks the option. What sets `EXSEC` bit 3 is NOT VALIDATED. |
| 14 | Free-page count | not changed when a bit is changed | `ndfs_bf_count_free` counts the bitmap | No difference found yet: SINTRAN keeps no counter in this code. Whether it keeps one elsewhere is open. |

## Taking a free page (RSPAG, TESTB, TESTP)

S3FS: `RSPAG` 051120B-051450B. ndfs-c: `src/bit_file.c` `ndfs_bf_find_free`, `ndfs_bf_find_free_near`, `ndfs_bf_find_free_hint`.

| # | Behaviour | S3FS (address) | ndfs-c (file, function) | Verdict |
|---|---|---|---|---|
| 15 | Unit of the search | groups of 16 bit-file words = 256 pages (051145B-051170B) | single words of 16 pages (`ndfs_bf_find_free_near`) | **Differs.** The same start gives a different page whenever the start word's group has free pages in other words. |
| 16 | Where the search starts | the group the LAST page was taken from (bit-file buffer word 3, kept between calls); if none, directory-table field 21B-22B >> 8 (051135B-051146B) | `bit_address - 1` (the bit file's own pointer, `filesystem.c` line 727), or the top of the disc | **Differs**: ndfs-c has no memory of the last group. Whether field 21B is the bit-file pointer is NOT VALIDATED. |
| 17 | Order of the search | inside every group: words from the last down, bits from 15 down, in BOTH directions; groups start, start+1, start-1, start+2, ...; the last partial group last (051257B-051335B, 051355B-051450B) | from the start word: bits down; then word+step with bits UP, word-step with bits down (`ndfs_bf_find_free_near`) | **Differs** in the upward direction (ndfs-c takes the lowest free bit, SINTRAN the highest free page of the group). |
| 18 | When the bit reaches the disc | the bit is set in the 16-word buffer only; written when the buffer moves to another group (`WBFBL`) (051416B-051420B) | in-memory bitmap, written when ndfs-c flushes | Same idea. When else SINTRAN writes the buffer back is NOT VALIDATED. |
| 19 | Lowest page handed out | no floor in RSPAG or TESTP; TESTP stops at the start of the group buffer | `NDFS_FIRST_ALLOC_BLOCK` floor; the comment in `bit_file.c` speaks of a block-7 floor in TESTP | The floor is not in this code. Pages 0-6 must be kept by their bits being set on the disc (NOT VALIDATED). |
| 20 | No free page | error 37B (051336B) | `NDFS_ERR_NO_SPACE` | Same. |
