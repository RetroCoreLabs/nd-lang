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
| Bit file: taking a free page | `RSPAG` 051120B with `TESTB`/`TESTP`; buffers `FBFBU`/`RBFBL`/`WBFBL` | yes, below |
| Creating an object entry | `CROBJ` 063726B, `COBJE` 061502B, `ROBJE` 055566B | yes, below |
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
| 6 | Who may do it | `GNFLA` flag bit 3 set: error 3212B. Bit 13 clear: `TUSSY` must succeed (145011B-145022B). The manual (ND-60.128.5 page 152) says only SYSTEM may give blocks on a hard disk. What the bits mean: NOT VALIDATED. `TUSSY` was read 2026-12-20 (last section): it allows the user T that 055540B returns, nobody logged in, or a user whose own directory has word-0 bit 11 set; others get error 25B. | none | ndfs-c has no rights check. Is that wanted in a library? A question for the ndfs-c lanes, not a defect by itself. |
| 7 | Writing the byte back | Stores the computed word as it is (145154B), no clamp | `ndfs_ue_to_bytes` clamps max to 1..16 and allocated to 1..max | ndfs-c silently changes values it did not compute: an entry with allocated over max would be rewritten. SINTRAN cannot produce one (row 5), so this matters only for damaged discs. |
| 9 | Where object block b of user u lives | Pages `b*2048 + u*8` .. `+7` of the object file. Read in TAOBL 145101B-145110B (`SAD ZIN 13`, `SHT ZIN 3`: shift counts octal, 11 and 3) and FINDX (K = page number in the file, 052066B-052500B). Block 0 = page u*8. Block 1 of user 0 = page 2048 = sub-index entry 4: lane 2 OBG6 saw that entry appear. | `find_free_user_slot` / `physical_slot_in_group`: block 0 at page u*8 (same); a further block goes to the first HIGHER group of 512 pages whose slot (u mod 64) is free and is not another user's home, at page group*512 + (u mod 64)*8 | **Differs.** For user 0, block 1, ndfs-c uses group 1 (page 512) when there is no user 64; SINTRAN uses page 2048. The SINTRAN formula can never hit another user's home (homes are pages 0-2047), so the "SINTRAN relocates the block if the home owner needs it" note in ndfs-c has nothing behind it in this code. The creating side agrees (round 3): `ROBJE` 055607B-055611B turns (block, user*256+entry) into page `block*2048 + user*8 + entry/32` and `COBJE` hands it block numbers 0, 1, 2, ... So the formula is the same for reading, creating and TAKE. **Two sources disagree, K against L.** L (this carve, and lane 2 OBG6/OBG7: block 1 of user 0 at object-file page 2048, sub-index slot 4, with users 64, 128 and 192 absent) gives `b*2048 + u*8`. norskdata-ndfs `docs/NDFS-OBJECT-BLOCKS-SPEC.md` section 6.1 (a live SINTRAN III K pack with 201 users, 2026-08-02) records user 8's block 1 in group 2 (page 1088), then moved to group 3 (page 1600) when user 136 created files, then to group 4 (page 2112) when user 200 did. Its last place, group 4, is where the L formula puts it (2048 + 8*8 = 2112); its first two places cannot come from that formula, and the L carve has no code that moves a block. So either K's S3FS places blocks differently, or the K record misread where the block was before the last step. ndfs-c follows the K record. **Measured on K (lane 2 OBGK1, object-blocks-on-disc-2026-12-19.md section 5c):** SINTRAN III VSX/500 K put block 1 of user 0 at page 2048 too, with groups 1-3 empty, and the shipped K pack has user 8's block 1 at page 2112. K and L agree on `b*2048 + u*8`; the spec's group 2/3 record is contradicted (its 201-user sequence was not run again). |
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
| 13 | Clearing a freed page | `RLPAG` writes 1024 zero words over the page before freeing it when bit 3 of the resident cell `EXSEC` (004266B) is set; `XRLPA` never does (050674B-050715B) | never | ndfs-c lacks the option. On the lane-2 system EXSEC reads 000007B (bit 3 clear, live read below), so freed pages are not zeroed there. What sets `EXSEC` bit 3 is NOT VALIDATED. |
| 14 | Unreserved-pages count (master block words 16B-17B = directory field 23B-24B; round 4: it is a quota pool, not a free count, see rows 28-30) | not changed by `ALPAG`/`RLPAG` themselves; their callers keep it: `WUSER` lowers directory field 23B-24B by every page it takes and raises it by every page it gives back, then calls `WDIRE` (053512B-053526B, 053632B-053640B) | ``master_block.c`` reads and writes ``ext_pages_available`` (with the master-block checksum) | Correction of the round-2 row: SINTRAN DOES keep a count, in the directory table. Whether field 23B is what `WDIRE` writes to the master block's pages-available word is NOT VALIDATED until `WDIRE` is read; then ndfs-c's updating of ``ext_pages_available`` on every page taken or given back must be compared. |

## Taking a free page (RSPAG, TESTB, TESTP)

S3FS: `RSPAG` 051120B-051450B. ndfs-c: `src/bit_file.c` `ndfs_bf_find_free`, `ndfs_bf_find_free_near`, `ndfs_bf_find_free_hint`.

| # | Behaviour | S3FS (address) | ndfs-c (file, function) | Verdict |
|---|---|---|---|---|
| 15 | Unit of the search | groups of 16 bit-file words = 256 pages (051145B-051170B) | single words of 16 pages (`ndfs_bf_find_free_near`) | **Differs.** The same start gives a different page whenever the start word's group has free pages in other words. |
| 16 | Where the search starts | the group the LAST page was taken from (bit-file buffer word 3, kept between calls); if none, directory-table field 21B-22B >> 8 (051135B-051146B) | `bit_address - 1` (the bit file's own pointer, `filesystem.c` line 727), or the top of the disc | **Differs**: ndfs-c has no memory of the last group. Field 21B IS the bit file's first page (round 3: `RBFBL` 050414B-050430B reads the bitmap from field 21B + group/64), so SINTRAN's cold start is the 256-page group that holds the bit file's first page; ndfs-c starts one page below the bit file. Close, but not the same page. |
| 17 | Order of the search | inside every group: words from the last down, bits from 15 down, in BOTH directions; groups start, start+1, start-1, start+2, ...; the last partial group last (051257B-051335B, 051355B-051450B) | from the start word: bits down; then word+step with bits UP, word-step with bits down (`ndfs_bf_find_free_near`) | **Differs** in the upward direction (ndfs-c takes the lowest free bit, SINTRAN the highest free page of the group). |
| 18 | When the bit reaches the disc | the bit is set in the 16-word buffer only; written when the buffer moves to another group (`WBFBL`) (051416B-051420B) | in-memory bitmap, written when ndfs-c flushes | Same idea. When else SINTRAN writes the buffer back is NOT VALIDATED. |
| 19 | Lowest page handed out | no floor in RSPAG or TESTP; TESTP stops at the start of the group buffer | `NDFS_FIRST_ALLOC_BLOCK` floor; the comment in `bit_file.c` speaks of a block-7 floor in TESTP | The floor is not in this code. Pages 0-6 must be kept by their bits being set on the disc (NOT VALIDATED). |
| 20 | No free page | error 37B (051336B) | `NDFS_ERR_NO_SPACE` | Same. |

## Creating an object entry (CROBJ, COBJE, ROBJE)

S3FS: `CROBJ` 063726B (name checks, then `COBJE`), `COBJE` 061502B (picks and fills the entry), `ROBJE` 055566B (reads entry (block, index)). ndfs-c: `src/filesystem.c` `find_free_user_slot`, `allocate_user_object_slot`, `physical_slot_in_group`; `src/object_entry.c`.

| # | Behaviour | S3FS (address) | ndfs-c (file, function) | Verdict |
|---|---|---|---|---|
| 21 | Which entry a new file gets | block 0, 1, ... up to max-1; in each block entries 0..255; the first whose word 0 bit 15 is clear. An entry whose object-file page does not exist reads as free (`ROBJE` 055716B). (061546B-061611B) | home group first, slots ascending, then other groups (`find_free_user_slot`) | Same order inside block 0. For later blocks see row 9 (different page). |
| 22 | The allocated nibble | set to the block number when a file is made in a block above it: word 27B := (word AND 360B) + block (061662B-061676B) | number of distinct groups in use (`allocate_user_object_slot`) | Same while blocks fill in order. **SINTRAN also clears byte 46 here** (mask 360B); ndfs-c keeps byte 46. |
| 23 | Fields set in a new entry | word 0 bit 15; name; type; words 13B and 14B (next and previous version) := the entry's own index; word 16B := block << 12; word 15B := the user's default access (user-entry bytes 40-41); words 24B-25B := the date now (`GDATE`); word 21B := the index; words 34B-35B := -1,-1; everything else 0 (061612B-061655B) | `ndfs_oe_to_bytes` writes next/previous version at bytes 22, 24 (= words 13B, 14B) | To compare field by field with ndfs-c's create path next round. Word 21B and words 34B-35B = -1 are the ones to check first. |
| 24 | Too many files | error 77B after every block up to the maximum is full (061714B) | `NDFS_ERR_OBJ_BLOCKS_FULL` / `_MAX` | Same limit. |
| 25 | The bit file on the disc | treated as contiguous: its first page (directory field 21B) + group/64 (`RBFBL`, `WBFBL`) | contiguous: `bit_file_ptr.block_id + i` (`filesystem.c` lines 759, 2049) | Same. |
| 26 | User-file pages | `WUSER` takes a new user-file page (zeroed) for the first user in an empty page, and gives the page back (bit file and index) when the last of its 32 users is gone (053444B-053527B, 053622B-053654B) | not checked yet | Open: compare with ndfs-c's user create and delete. |

## Lane 2: does DELETE-FILE give back the object-file page? (run OBG9, round 3)

`tools/image/lane2-commands/OBG9.cmds` as committed in 3c0f95da8 (the test-system lane later replaced that file with its own OBG9 in 273bb5bb5; the run here is the 3c0f95da8 version): as OBG7 (SYSTEM's block 0 full, GIVE-OBJECT-BLOCKS SYSTEM,1, CREATE-FILE F162 = the first file of block 1), then DELETE-FILE F162, then stop. Private copy of the base pack. The image after it was compared page by page with the OBG7 image of the test-system lane (`object-blocks-on-disc-2026-12-19.md`, where OBG7 took pages 43244B, 43245B, 43246B).

| Page | OBG7 -> OBG9 | Meaning |
|---|---|---|
| 43244B (the index page of block 1) | double word 0: 000000 043246 -> 000000 000000 | the object-file page is taken out of the index |
| bit-file page 44045B, word 152B | 177760 -> 177660 (bit 6 cleared) | page 43246B is free again: word (43246B >> 4) = 2152B = page 44045B - 44044B (one page in) + 152B, bit 43246B AND 17B = 6 |
| 43246B (the freed page) | only its word 25B changed (a date) | its old contents, F162's entry included, stay on the disc |
| 43245B (sub-index), 43244B as a page | still in use | the object file stays sub-indexed |

So **DELETE-FILE itself gives back the object-file page when its last entry goes**, before any TAKE. That is the rule read in `WUSER` for user-file pages (053622B-053654B: no entry in use in the page -> `RLPAG`, index slot cleared), and `WOBJE` calls the same routines. It also explains OBG6: TAKE found no pages for block 1 (`FINDX` answered 
one), so it allowed the TAKE. The bit file starts at page 44044B on this pack: master block words 14B-15B = 000000 044044 (read on the OBG7 image, round 4). The code that does it is WOBJE (055750B) step 5, read in round 4.

For ndfs-c: deleting the last file of an object-file page must take the page out of the object file's index and give it back to the bit file, and leave the index and sub-index pages in place.

## Round 4: writing an object entry back (WOBJE 055750B, CUSED 055206B)

| # | S3FS (L07) | ndfs-c (011fa07) | Same? |
|---|---|---|---|
| 27 | The first entry in an empty object-file page takes a page (`RSPAG`), writes it as 1024 zeros, puts it in the object file's index (`WINDX`) and charges it to the owning user: `CUSED` +1 on user entry words 20B-21B (bytes 32-35), refused with error 75B if that goes over words 16B-17B (bytes 28-31). WOBJE 056033B-056100B, CUSED 055216B-055240B | `src/filesystem.c` near line 1360: takes a free page, zeroes it, links it, `pages_used++` for the owner. No check against `pages_reserved` there | Same, except the quota check: SINTRAN refuses (75B) when the page would go over the user's reserved pages. NOT VALIDATED whether ndfs-c checks it elsewhere. |
| 28 | Unreserved pages (master block words 16B-17B = directory field 23B) is lowered by the index pages `WINDX` took, not by the object page itself, and only when `WINDX` took some (056101B). Lane 2: OBG8 -> OBG7 went 4986 -> 4984 (index page + sub-index page; the object page not counted) | `persist_master_block` (`src/filesystem.c` near line 1995) recomputes it as capacity - bit-file pages - 4 - sum of reserved pages. That does not change when index or sub-index pages are added | **Differs.** After ndfs-c adds a page to the object file's index structure, the unreserved count will not match SINTRAN's |
| 29 | When the last entry in an object-file page is cleared: `RLPAG` gives the page back, `CUSED` -1 for the owner, the index slot is cleared (`WINDX`). Unreserved pages is not touched; the index and sub-index pages stay. WOBJE 056215B-056250B; lane 2 OBG9 and OBG6 (4984 unchanged) | ``ndfs_delete_file`` (``src/filesystem.c`` line 2874): frees the data and index pages, refunds data + index pages, rewrites the object page with the entry zeroed; it never gives back an object-file page that has become empty | **Differs**: the empty object-file page stays taken in ndfs-c |
| 30 | User-file pages (WUSER): the take lowers unreserved pages by the page + index pages (`AAT 1` 053516B), the give-back raises it by one. They are not charged to any user | same recomputation as row 28 | Differs, as row 28 |

## Round 4: growing a file's index (WINDX 052501B)

| # | S3FS (L07) | ndfs-c (011fa07) | Same? |
|---|---|---|---|
| 31 | A new index page linked into a sub-index page gets an **indexed** pointer (bit 14 set: `040000 xxxxxx`). WINDX 052725B-052727B (`BSET ONE 160`). Disc: OBG7 sub-index page 43245B, slot 4 = `040000 043244` | `src/filesystem.c` line 1346 (object file): `newp.type = NDFS_PTR_CONTIGUOUS` (type 0), so `000000 xxxxxx` | **Differs.** The same at line 1664 for a data file's sub-index; whether SINTRAN grows data files with WINDX too is NOT VALIDATED |
| 32 | Indexed -> sub-indexed when a page of 512 or more is written: old index pointer kept as it is in slot 0 (`040000 044374` on disc) | line 1306-1313: slot 0 = old index block, type indexed | Same |
| 33 | A file with no pages gets an index page if the first page written is below 512, a sub-index page if not. WINDX 052545B-052562B | ``allocate_and_write_data`` (line 1567): no pages = contiguous 0, up to 512 pages = indexed, more = sub-indexed, by the number of pages written | Same in effect for a file written from page 0 on |
| 34 | Index and sub-index pages are never given back when their pointers are cleared (WINDX writes zeros, frees nothing) | ``free_file_blocks`` (line 931) frees index pages only when the whole file goes; no give-back of part of a file was found | Same for whole-file delete |
## Round 4: reading a file's index (RINDX 051453B)

| # | S3FS (L07) | ndfs-c (011fa07) | Same? |
|---|---|---|---|
| 35 | Contiguous file: page n = start + n, with no check against the file's length (051517B-051544B) | ``ndfs_read_file`` (``src/filesystem.c`` near line 903) reads a contiguous file page by page up to ``pages_in_file`` and ``bytes_in_file`` | Not the same layer: ndfs-c reads whole files and stops at the length; SINTRAN maps single pages |
| 36 | Indexed file: pages 512 and up read as pointer 0, not an error (051571B-051606B). Sub-indexed: a missing index page reads as eight 0 pointers (051723B-051744B) | ``read_indexed_data`` (line 799): a 0 pointer is read as a page of zeros | Same for holes |
| 37 | First page 2^24 or more: error 22B (051474B-051500B) | whole files only, at most 512*512 pages (``NDFS_MAX_OBJECT_FILE_PAGES``, line 29) | Not comparable (no page-number call in ndfs-c) |
## Round 4: giving back a file's pages (DLPAG 060151B)

| # | S3FS (L07) | ndfs-c (011fa07) | Same? |
|---|---|---|---|
| 38 | Gives back the pages of an indexed or sub-indexed file from page K on, 8 at a time, writing zeros into the index for each. With K = 0 the index pages and the top (index or sub-index) page go too. A contiguous file: DLPAG gives back nothing (060176B-060204B), so the contiguous case is handled somewhere else, NOT VALIDATED where | ``free_file_blocks``: a contiguous file frees ``pages_in_file`` pages from its first page; indexed and sub-indexed free every pointer, the index pages and the top page | Same for indexed and sub-indexed with K = 0. For contiguous, where SINTRAN frees the pages is not read yet |
| 39 | DLPAG changes neither the unreserved-pages count nor the user's pages-in-use; the caller does | as row 28 | Open |

## Round 4: new versions of a file (CNEWV 063313B / CHIGV 063315B, CRNEW 064410B outline)

| # | S3FS (L07) | ndfs-c (011fa07) | Same? |
|---|---|---|---|
| 40 | A new version takes the lowest free entry of the **same user in the same object block** as the existing version (searches e = 0..255 there only); all used = error 345B. CHIGV 063327B-063357B | ndfs-c only makes entries whose next/prev point to themselves (`src/filesystem.c` lines 1815-1816, 2774-2775); it has no way to add a version | **Missing** in ndfs-c |
| 41 | The version list is linear, each end pointing to itself (entry words 13B next, 14B previous). CHIGV puts the new one after the old, CNEWV before (round 4 had these swapped; corrected in round 6, see S3SP1 below); the neighbour on the other side is re-pointed. CHIGV 063416B-063513B | fields read and written (`object_entry.c` offsets 22 and 24), never linked | **Missing** |
| 42 | The new version copies the name, entry words 11B-12B, the access word and the block number (word 16B AND 170000B) from the old one; dates new; words 34B-35B = -1. CHIGV 063534B-063621B | - | Missing (as row 40) |
| 43 | If `WOBJE` refuses the new entry with 75B (the user is over the page limit), the links are put back. CHIGV 063636B-063706B | - | Missing (as row 40) |

## Round 5: the disc address of a page of an open file (GPADR 074521B, outline)

| # | S3FS (L07) | ndfs-c (011fa07) | Same? |
|---|---|---|---|
| 44 | Writing a page that does not exist takes a new page; the index pages `WINDX` takes for it are **charged to the file's owner** (`CUSED` with their count, GPADR 075514B-075526B) | `src/filesystem.c` lines 1826-1827 and 1967-1968 add `struct_pages` (index pages) to `pages_used`, while the comment just above them says index pages are never charged | Same in the code. The ndfs-c comment says the opposite of what its own code and SINTRAN do |
| 45 | Over the user's page limit (75B) while writing: the new page is given back and the write is refused with 75B (075601B-075632B) | no check against ``pages_reserved`` when writing (row 27) | **Differs**: ndfs-c never refuses with "over the limit" |
| 46 | Reading a page that does not exist: GPREA gives error 22B; GPCOP gives 22B plus the distance to the next page that exists (copying skips holes) | no call that maps one page of an open file | Not comparable (ndfs-c has no open files) |
| 47 | DFPAG gives back one page of an open file: pointer cleared, page count (open-file block words 23B-24B) and the user's pages-in-use lowered by one (075151B-075202B) | no call that gives back one page of a file | Not comparable |
## Round 5: taking a data page (GPAGE 076205B) and finding a file by name (GOBJI 056326B)

| # | S3FS (L07) | ndfs-c (011fa07) | Same? |
|---|---|---|---|
| 48 | A new data page is charged to the owner (`CUSED` +1, over the limit = 75B) **before** `RSPAG` takes it; the file's page count (open-file block words 23B-24B) + 1; unreserved pages not touched. GPAGE 076662B-076721B | data pages added to `pages_used` (lines 1826-1827) | Same in effect. ndfs-c does not check the limit (row 27) |
| 49 | If `RSPAG` fails after the charge, GPAGE returns the error without taking the +1 back (076675B), and neither does its only caller GPADR (error exit 075557B-075562B: unlock and return). So on a full disc the owner stays charged one page more than the file holds (read, not measured) | - | Not comparable (ndfs-c has no GPAGE step) |
| 50 | Writing needs the open-file block's word 7 bit 2 (by its use: opened for writing), else error 120B | - | Open (ndfs-c has no open files of this kind) |
| 51 | A file is found by its name **or by any start of it that fits only one file** of that user; an exact name wins at once; none = 56B, several = 57B. Searched in the allocated object blocks only, in order. GOBJI 056326B-056613B | `find_object` (`src/filesystem.c` line 396): whole name only, with or without the type, case not counted | **Differs**: no abbreviations in ndfs-c |

## Round 5: closing a file (FCL2 070132B, first parts)

| # | S3FS (L07) | ndfs-c (011fa07) | Same? |
|---|---|---|---|
| 52 | Close lowers object entry word 22B (bytes 36-37) by one, not below 0; at 0 it clears bits 14 and 12 of entry word 0. FCL2 070317B-070327B | ``ndfs_update_object`` writes the open count as given; entry word 0 is kept as read (``src/object_entry.c`` lines 138-149) and never changed by ndfs-c | **Differs** if a host lowers the open count to 0 through ndfs-c: SINTRAN would also clear word 0 bits 14 and 12 |
| 53 | Entry layout cross-check: the words S3FS uses sit where ndfs-c reads them: word 13B/14B next/prev = bytes 22/24, 15B access = 26, 16B (block << 12) = 28, 21B own index = 34, 22B open count = 36, 24B-25B created = 40, 34B-35B (-1 when new) = 56 (bytes - 1; -1 = empty) | `src/object_entry.c` lines 87-116 | Same |

## Round 5: opening and the end of a close (FCON 067002B, SOFT 066123B, FCL2 071235B-071365B)

| # | S3FS (L07) | ndfs-c (011fa07) | Same? |
|---|---|---|---|
| 54 | Open copies from the object entry: file pointer (bytes 60-63), bytes - 1 (56-59), the file-type flags (28-29), and pages in file (52-55) only when flag bit 4, 5 or 6 is set. If the flags AND 7777B are not 0, open sets flag bit 3 in the entry. SOFT 066132B-066241B | ndfs-c has no open; it never sets flag bit 3 | Not comparable; noted for anyone writing entries for SINTRAN to open |
| 55 | Close writes back: file pointer (bytes 60-63), bytes - 1 (56-59), pages in file (52-55, as rule above), open count - 1; at 0 entry word 0 keeps only bits 15, 13, 12. The directory's word 0 bits 0-9 (open files, by its use) go down by one. FCL2 071235B-071360B | ``object_entry.c`` reads and writes the same bytes (lines 103-119); how ``write_file_impl`` fills them is NOT VALIDATED | Open; the open-count and word-0 rules: see row 52 |
| 56 | "Block word 6 bit 2" in GPAGE, GPADR and FCL2 (the wait for room, the spool path at close) is flag bit 2 of the object entry (bytes 28-29), which ndfs-c calls ``NDFS_FT_SPOOLING`` | ``include/ndfs/object_entry.h`` line 37 | Same bit |

## Round 6: deleting a file (DLOBJ 064146B)

| # | S3FS (L07) | ndfs-c (011fa07) | Same? |
|---|---|---|---|
| 57 | A file whose open count (entry bytes 36-37) is not 0 is not deleted: error 105B. DLOBJ 064175B-064201B | `ndfs_delete_file` (line 2874) has no open-count check | **Differs** |
| 58 | Delete unlinks the file from its version list: the previous and next versions are re-pointed (064214B-064262B) | `ndfs_delete_file` does not touch other entries | **Differs** (see rows 40-41: ndfs-c has no versions) |
| 59 | Contiguous file: pages in file are taken off the owner, then each page from pointer + pages - 1 down to the pointer is given back (064326B-064376B). Indexed / sub-indexed: DLPAG with K = 0, then the owner is refunded the number given back, index pages included | `free_file_blocks` frees the same pages; the refund is data + index pages (`count_charged_pages_in_object`) | Same. Answers row 38's open point: DLOBJ frees contiguous files |
| 60 | The entry is zeroed with 32 zero words, then written with `WOBJE` (which may give back the object-file page, row 29) | the entry is zeroed by rewriting the page | Same for the entry; row 29 for the page |

## Round 6: spooling files on lane 2 (run S3SP1)

`tools/image/lane2-commands/S3SP1.cmds`, private copy, as user SYSTEM: `SET-PERIPHERAL-FILE "S3-PRINT",5B`, then `CREATE-NEW-VERSION S3-PRINT:;3` with `NUMBER OF PAGES: 0`, the way the System Supervisor manual (ND-30.003.7, "Example of creating spooling files") makes spooling files. Object entries read off the pack afterwards:

| Index | next (13B) | previous (14B) | flags (16B, bytes 28-29) | word 17B (bytes 30-31) |
|---|---|---|---|---|
| 134B, the peripheral file | 140B | 134B | 000002 (bit 1) | 000005 |
| 140B, new | 141B | 134B | 000004 (bit 2) | 000005 |
| 141B, new | 141B | 140B | 000004 (bit 2) | 000005 |

| # | S3FS (L07) | ndfs-c (011fa07) | Same? |
|---|---|---|---|
| 61 | A spooling file is a new version of a peripheral file: flag bit 2 set (bit 1 not), the device number in bytes 30-31 copied. CHIGV 063610B-063621B, measured above | names bit 1 `NDFS_FT_PERIPHERAL`, bit 2 `NDFS_FT_SPOOLING`, bytes 30-31 `device_number` (`object_entry.h` lines 36-37, `object_entry.c` line 92) | Same names and places; ndfs-c cannot make versions (row 40) |
| 62 | `;n` on CREATE-NEW-VERSION gives n versions in all; new ones go after the newest, each at the lowest free entry of the user (140B, 141B here) | - | Missing (row 40) |
| 63 | Unreserved pages stayed 4986: spooling versions with 0 pages took no index page | - | - |
| 64 | DELETE-FILE deletes every version from the first to the last that the name gives, one by one; an error stops the loop with the earlier ones already gone. DLFIL 120143B-120171B | `ndfs_delete_file` (`filesystem.c`) deletes the one object `find_object` returns | Different; the version range is measured in run S3GV1 below: with `;v` only version v, without a version all of them |
| 65 | Each version needs access bit 4 (directory / delete) for the caller, else error 70B. DLFIL 120152B-120157B | `ndfs_delete_file` checks no access | Missing |
| 66 | Open takes a mode 0-10B, else error 104B. FFILE 065170B-065177B | `ndfs_file_open` (`filesystem.c`) takes no mode | Missing |
| 67 | Open walks all versions and picks one by the caller's access; none fits: error 106B or 110B-114B, by the wanted access. FFILE 065212B-065564B | opens the one object `find_object` returns, checks no access | Missing (no versions, row 40) |
| 68 | Open refuses a file already open for a conflicting mode: 105B/155B (open by others), 116B/156B (marked versions, modes 1 and 3). FFILE 065665B-065722B | `ndfs_file_open` does not look at or raise the open count | Missing |
| 69 | Modes 6-10B need a contiguous or allocated file (flag bit 4 or 5), else error 102B. FFILE 065747B-065765B | - | Missing |
| 70 | Opening raises entry word 22B (open count, byte 36) and word 23B (byte 38) by one. SOFT 066531B-066534B | names them `current_open_count` / `total_open_count` (`object_entry.c` lines 104-105) but `ndfs_file_open` changes neither | Different |
| 71 | A peripheral file (flag bit 1, not bit 0) opened with access code 0 is emptied (bytes-1 = -1); code 5 starts at the old end. SOFT 066355B-066513B | - | Missing |

## Lane-2 run S3SP2: writing into a spooling file (2026-12-19)

Command file `tools/image/lane2-commands/S3SP2.cmds`, user SYSTEM, private copy of the lane-2 base image. It follows
the System Supervisor manual (ND-30.003.7 section 6.2.5): write to the printer's peripheral file, and SINTRAN copies
the data onto an unused spooling file.

| Step | Answer |
|---|---|
| SET-PERIPHERAL-FILE "S3-PRINT",5B; CREATE-NEW-VERSION S3-PRINT:;3 with 0 pages | accepted |
| SPOOLING-PAGES-LEFT | 500 SPOOLING PAGES LEFT |
| COPY-FILE S3-PRINT:,LIBRARY-MARKS:SYMB | NO SUCH LOGICAL UNIT |
| SPOOLING-PAGES-LEFT | 500 SPOOLING PAGES LEFT |

The pack's own (SYSTEM)LINE-PRINTER;1 also carries device 5B (flags 2, device word 5, read off the copy), so the
peripheral file is right but this generated system has no device at logical unit 5B. The spooling write path (GPAGE
with flag bit 2, the spooling page pool) cannot be reached on this machine until a printer device with spooling is
present. Still NOT VALIDATED: GPAGE's spooling branch and close on a spooling file.
| 72 | Creating a file with a page count makes it contiguous: a free run searched from the top of the pack downward, flag bit 4, other flag bits cleared; no run: error 67B (contiguous space not available). CRNVE 115436B | - | Missing; S3FS error names from the ND-60.128.5 error table |
| 73 | Creating on pages the caller names: flag bit 5 (allocated); a page in use: 72B; outside the pack: 100B; several versions lie one after another. ALNVE 116136B | - | Missing |
| 74 | Adding pages to a file needs append access (else 120B), the file closed (105B), contiguous or allocated (102B); pages in file grow by the count. EXFIL 116625B | - | Missing |
| 75 | Rename: refused while open (105B), new name taken (76B), delete access needed on each version (70B); renaming one version of several takes it out of the version list, renaming all keeps the list. RNFIL 117354B | `ndfs_rename` (`filesystem.c` line 2978) writes the new name and type into the one entry: no open check, no check that the new name is free, no access check, no version list handling; an empty type part clears the type (no `'` keep-the-old-part) | Different |

## Lane-2 run S3GV1: which versions DELETE-FILE deletes (2026-12-19)

Command file `tools/image/lane2-commands/S3GV1.cmds`, user SYSTEM, private copy of the lane-2 base image.

| Step | LIST-FILES S3-V,TERMINAL afterwards |
|---|---|
| CREATE-FILE S3-V:DATA,0; CREATE-NEW-VERSION S3-V:DATA;3 with 0 pages | FILE 92 `S3-V:DATA;1`, FILE 96 `;2`, FILE 97 `;3` |
| DELETE-FILE S3-V:DATA;2 | FILE 92 `;1`, FILE 97 `;2` |
| DELETE-FILE S3-V:DATA | nothing |

So `GFILI` gives first = last = version v for a name with `;v`, and the first and the last version for a name
without one (DLFIL row 64). A version number is the place in the version list, not a stored number: after
deleting `;2`, object 97 is shown as `;2`. This matches ND-60.128.5 (DELETE-FILE, rule 2). Rows 75 (rename one
version or all) follow the same rule, as RNFIL also takes its range from `GFILI`.
| 76 | A user's access to a file is one 5-bit tier of the access word (byte 26): own, friend (the friend tier AND the friend slot's own bits, for a match among 8 in-use friend slots of the owner's user entry), else public; cut to read + common when bit 3 of `GNFLA` is SET (corrected 2026-12-20, see the live read below). GFIAC 057771B; friend and public rules measured in runs S3AC1-S3AC3 below; owner test read 2026-12-20: the whole `CUSER` word (directory index high byte, user index low byte) must equal the file's object-index A word, so the owner is the same user in the same directory | `ndfs_get_file_access` (ndfs-c b1483c1 and the next commit) works it out by these rules, including the exact-name lookup for a user in another directory and the field 13B bit 3 cut; the same in ndfs-py `get_file_access`, ndfs-ts `getFileAccess` and RetroIO `GetFileRights`. It only answers: no library call checks it | Same (answers only) |
| 77 | A new-name part `'` keeps the old part; `"` anywhere is error 21B, a too long part 44B. SEPFS 042622B | `parse_path` (`filesystem.c`) | Different (no `'` rule) |

## Lane-2 runs S3AC1-S3AC3: friend and public access (2026-12-19)

Command files `tools/image/lane2-commands/S3AC1.cmds` to `S3AC3.cmds`. A private copy of the lane-2 base image
got users S3B and S3C (ndtool --useradd); run 1 ran as owner S3A, runs 2 and 3 as S3B and S3C on the disc run 1
left. Setup in run 1: `CREATE-FILE S3-F:DATA,0`, `CREATE-FRIEND S3B`, `SET-FRIEND-ACCESS S3B,R`,
`SET-FILE-ACCESS S3-F:DATA,RW,RW,RWACD` (public RW, friend RW, owner RWACD).

| User | Read: `COPY-FILE S3-X:DATA,(S3A)S3-F:DATA` | Write: `COPY-FILE (S3A)S3-F:DATA,S3-X:DATA` |
|---|---|---|
| S3B (friend, setting R) | SOURCE EMPTY (opened) | **NOT WRITE ACCESS** |
| S3C (not a friend) | SOURCE EMPTY (opened) | SOURCE EMPTY (opened) |

So a friend gets the file's friend group AND the friend's own setting (RW AND R = R), and does not fall back to
public even when public gives more; a user who is not a friend gets public. This is what GFIAC 057771B does and
what ND-60.128.5 says (SET-FRIEND-ACCESS rule 2, CREATE-FRIEND rule 4). "SOURCE EMPTY" is read as "the open
passed the access check": the write refusal in run 2 came before it for the same command, so the destination is
checked first. The plain rule list for an access layer is in the GFIAC write-up (NDInsight
`tools/sintran-segment-carver/versions/L-VSX-500/re/file-system-s3fs/routines/057771-GFIAC/README.md`).
Not measured: the owner group for the owner, and device-table field 13B bit 3 (all groups cut to read and
common when clear).

## Lane-2 runs S3OW1-S3OW2: the owner's access (2026-12-19)

Command files `tools/image/lane2-commands/S3OW1.cmds` (as owner S3A) and `S3OW2.cmds` (as SYSTEM, on the disc run
1 left). File access: public RWA, friend RWA, owner R.

| User | Read | Write |
|---|---|---|
| S3A (owner) | SOURCE EMPTY (opened) | **NOT WRITE ACCESS** |
| SYSTEM | SOURCE EMPTY (opened) | SOURCE EMPTY (opened) |

The owner gets the owner group only and does not fall back to public. SYSTEM's write does not show whether
SYSTEM gets special access, since public allowed write here (settled by runs S3SY1-S3SY2 below: no). Still NOT VALIDATED: NAME-table
field 13B bit 3 (when SET, every group is cut to read and common - corrected 2026-12-20; see the live read below).

## Lane-2 runs S3SY1-S3SY2: SYSTEM has no special file access (2026-12-19)

Command files `tools/image/lane2-commands/S3SY1.cmds` (as owner S3A: `SET-FILE-ACCESS S3-F:DATA,N,N,RWACD`) and
`S3SY2.cmds` (as SYSTEM, on the disc run 1 left). SYSTEM, who is not a friend of S3A:

| Read `(S3A)S3-F:DATA` | Write `(S3A)S3-F:DATA` |
|---|---|
| **NOT READ ACCESS** | **NOT WRITE ACCESS** |

So SYSTEM gets the public group like anyone else who is not the owner or a friend. An access layer for ndfs must
not give SYSTEM a bypass.

## Lane-2 runs S3FN1-S3FN2: the file number of a file behind an empty block (2026-12-20)

Asked by the test-system lane. Command files `tools/image/lane2-commands/S3FN1.cmds` (as SYSTEM:
`GIVE-OBJECT-BLOCKS S3G,2`) and `S3FN2.cmds` (as S3G, a user added with ndtool to a private copy): create F000-F512
(256 files fill block 0, 256 fill block 1, F512 is the first file of block 2), delete F256-F511 (all of block 1),
then list. No create or delete gave an error.

| Command | Answer |
|---|---|
| LIST-FILES F512,TERMINAL before the deletes | FILE 512 : (PACK-ONE:S3G)F512:DATA;1 |
| LIST-FILES F512,TERMINAL after the deletes | FILE 512 : (PACK-ONE:S3G)F512:DATA;1 |
| LIST-FILES F255,TERMINAL | FILE 255 : (PACK-ONE:S3G)F255:DATA;1 |
| FILE-STATISTICS F512:DATA,TERMINAL | FILE 512 : (PACK-ONE:S3G)F512:DATA;1, public READ, friend READ WRITE APPEND, own all |

So the file number is block * 256 + entry, the block from the file's place (block 2 stays 512 with block 1 empty),
not the rank of the block among the user's used blocks (which would give 256). This matches ROBJE's fixed page
formula (block*2048 + user*8 + entry/32). Whether the printer takes the block from the place or from entry word
16B bits 15-12 is not shown, as both are 2 here.

## Live reads on a private running copy: EXSEC and device field 13B (2026-12-20)

nd100x started by hand with its debugger on a private copy of the lane-2 disc (same machine.ini as lane 2), read
with the DAP tools, then stopped by PID.

| Word | Read | Meaning |
|---|---|---|
| `EXSEC` 004266B (resident), through the data page table of levels 1, 2, 3 and 14 | **000007B** | bit 3 clear: `RLPAG` does not zero a freed page on this system (row 13) |
| NAME table entry 0 (base 127510B, 16B words), at a stop in GNFLA 050336B with T = 0 | name `DISC-75MB-1'` | the table names the device a directory is on |
| its field 13B | **002001B** | bits 0 and 10 set, bit 3 clear |

The stop's code words matched the carve (050336B = 135014B, its pointer = GNAMT 050223B, base word 127510B,
size word 16B). Correction: GFIAC cuts every access group to read and common when field 13B bit 3 is **set**
(060014B `BSKP ONE 30` skips the jump past the cut when the bit is one); earlier text on this page and in
messages to the test-system lane said "clear". On this disc bit 3 is clear, so nothing is cut, which fits every
lane-2 write. What bit 3 is called and what sets
it: NOT VALIDATED. It is NOT the drive's write protection (measured in the last section, 2026-12-20). The physical read at 004266B gave another value (027172B): that low area is not mapped one to
one, so only the page-table reads count.

## Field 13B bit 3 is not write protection; owner test and TUSSY read (2026-12-20)

Command files `tools/image/lane2-commands/S3WP1.cmds` (as SYSTEM: `HELP PROT`, `HELP WRITE` list no command;
`HELP RESERV` lists RESERVE-FILE, RESERVE-DEVICE-UNIT, RESERVE-DIRECTORY, RESERVE-OPEN-FILE-ENTRIES) and
`S3WP2.cmds`/`S3WP3.cmds` (as SYSTEM, archive floppy ND-disk-00178 in floppy unit 0, read-only on the host for
S3WP2 so nd100x marks the drive write-protected, writable for S3WP3). Then the same two set-ups booted by hand
with the debugger, the floppy entered, and NAME-table entry 1 (`FLOPPY-DISC-1'`) read at GNFLA's `GNAMT` call
(050336B, T = 1) through the data page table:

| Floppy | Field 13B | RELEASE-DIRECTORY |
|---|---|---|
| write-protected | **020401B** (bits 0, 8, 13) | MASTER BLOCK TRANSFER ERROR |
| writable | **020401B** | worked |

Read again after the failed release: unchanged. So no access cut comes from a write-protected drive, and an
access layer must not cut access for that reason. What bit 3 means stays NOT VALIDATED.

Owner test (GFIAC 060021B-060027B, read): `CUSER` (resident 146274B; high byte = the user's directory index, as
`GMAIN` uses it, low byte = user index, as `TUSEN` uses it) is compared as one word with the caller's A of the
object index. Owner = same directory and same user index.

`TUSSY` 053047B (read; called by ENTER-DIRECTORY when field 13B bit 8 is set, which the floppy has and the main
disc has not): allowed when 055540B fails with 147B or 47B, when nobody is logged in, when `CUSER` equals the
word 055540B returns, or when word 0 bit 11 of the user's own directory entry is set; otherwise error 25B ("You
are not authorised to do this"). Which user 055540B returns (it reads field 17B through 054527B): NOT VALIDATED.
Full steps: NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/file-system-s3fs/routines/057771-GFIAC/README.md`.

## A file in another directory, and who writes field 13B (2026-12-20, read)

- GFIAC for a user whose directory is not the file's (060035B-060047B): the user's index **in the file's
  directory** is found (`TUSEN`, `GUSEN`, `GUSEI`); no entry there, or index 0, gives the public tier. That index
  is what the owner's friend slots are matched against. An access layer for ndfs must do the same lookup and
  must not match friend slots against the user's index in his own directory.
- Field 13B: every `PNAMT`/`PDNMT` call and every use of the NAME-table base (127510B) or of `GNAMA` in all 71
  carved L07 segments was searched. Only ENTER-DIRECTORY writes field 13B, and only the value it has just
  read. An entry whose field 13B is 0 is treated as unused by `GNNAM` and `GDINA`. Who first fills the table at
  start-up: NOT VALIDATED (a write watch from power-on stopped in the bootstrap's copy loops and was not followed
  further). Details: NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/file-system-s3fs/routines/057771-GFIAC/README.md`.

## The name lookup in another directory, and GSYSI (2026-12-20, read)

- `GUSEN` 055111B copies the asking user's 32-character name out of his user entry; `GUSEI` 053740B walks the
  in-use user entries of the file's directory and compares names with `COMPS` 041552B. Only an **exact** name
  match gives the user an index there; a match only as an abbreviation (A = 0), no match (error 46B) or several
  abbreviation matches (45B) all give the public tier in GFIAC. An access layer for ndfs must look users up by
  exact name in the file's directory.
- `GSYSI` 055540B calls `GMUSI` 054527B with X = 010017B, which holds `SYSTEM'` in the carved data page images
  (044-S3IDPIT, 053-S3SDPIT). `GMUSI` finds that name in the entered directories and returns directory index *
  400B + user index, the `CUSER` layout. So `TUSSY` allows the logged-in user when he is SYSTEM. Not read live:
  that the running machine maps 010017B the same way.
- Still open: who first fills NAME-table field 13B at start-up.

## 010017B read live, and directory word 0 bit 11 (2026-12-20)

- Live, private lane-2 copy, stopped in GNFLA (050336B, level 1): the data page table gives `SYSTEM'` at
  010017B. So `GSYSI` returns user SYSTEM on the running machine too.
- Directory word 0 bit 11 is set by RESERVE-DIRECTORY and cleared by UNRESERVE-DIRECTORY (read: command table
  053723B-053731B, `CREDI`/`CRLDI` 131654B/131656B, `SRESD`/`SRELD` 131256B/131260B, set at 131457B, cleared at
  131537B). `GMAIN` refuses a reserved main directory with 147B; `TUSSY` lets a user whose own directory is
  reserved enter a bit-8 device. ndfs-c has no reserve flag handling; an ndfs library writing a directory must
  keep bit 11 as it finds it.

## Field 13B comes from the generated device-name segment; RESERVE-DIRECTORY errors (2026-12-20, read)

- `GNNAM` 133205B finds the device by name in segment 101-S3DNAM (base 164000B, 21B words an entry) and copies
  the first 16B words into a free NAME-table entry (word 13B = 0). The DISC-75MB-1 and FLOPPY-DISC-1 entries
  match the live values word for word. **No device in this generated table has field 13B bit 3 set**, so the
  GFIAC read+common cut never happens on this system. What bit 3 means and which generation option sets it: open.
- RESERVE-DIRECTORY errors: 326B "Directory already reserved for special use", 41B "Files open on this
  directory", 53B "User is entered". Directory words 25B/26B count users entered with the directory as main
  directory (checked with `CUSER`) and default directory (`USDI` 146275B); which two privileged users are
  allowed (SYSTEM and RT per the manual) is not read.

## Open points (2026-12-20)

- Directory word 0 bit 11 (RESERVE-DIRECTORY): every ndfs library must keep it as it finds it when it writes a
  directory entry. Not tested: word 0 is the directory-table entry in memory, and where (or whether) SINTRAN writes
  it to disc is not read. The extended-info flag word 1754B (bit 15 = entered) is one candidate: GUESS, NOT
  VALIDATED. ndfs-c, ndfs-py and RetroIO keep every bit of 1754B but bit 15 as read (checked in the code); ndfs-ts
  not checked. The carving lane is stopped; tests wait for the disc location.
