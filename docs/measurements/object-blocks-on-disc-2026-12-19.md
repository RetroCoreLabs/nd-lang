# GIVE-OBJECT-BLOCKS and TAKE-OBJECT-BLOCKS on the disc (lane 2, 2026-12-19)

Why: the C ndfs driver, its Python and TypeScript twins and RetroIO's C# NDFS code should be able to give and take
object blocks exactly as SINTRAN III does. This page says what the commands write on the disc, measured by comparing
whole pack images byte by byte. The S3FS code that does it is being carved by the carving lane; nothing here comes
from code yet, and every claim below is from the images and the console.

Run by an AI session on lane 2 (SINTRAN III VSX/500 L on nd100x, a fresh copy of the base pack per run, logged in as
SYSTEM). Command files `tools/image/lane2-commands/OBG0.cmds` .. `OBG6.cmds`. Each image after a run was compared
with the image after OBG0 (a run that only typed TIME-USED and USER-STATISTICS), page by page and word by word, with
the master block's object-file, user-file and bit-file pointers used to name the pages.

## 1. What the manual says (a claim)

ND-60.128.5 page 152, GIVE-OBJECT-BLOCKS `[dir:]user,n`: n more object blocks, 1-15; each block holds object entries
for 256 files, 16 blocks at most (4096 files). Page 296, TAKE-OBJECT-BLOCKS `[dir:]user,n`: "The object blocks to be
taken must be free", so a user with files 0, 1, 2 and 300 of 512 cannot have one taken. Both: only SYSTEM on a hard
disc, anybody on a floppy. Both are in ndmonlib's command list (`metadata/sintran_commands.txt` lines 251-252).

## 2. What two runs that change nothing differ in

OBG0 run twice: 22 pages differ, all of them file data pages (logs, accounting) and object-file pages 1, 2 and 32
(dates in object entries of files the login opens). None of the user file, the bit file or the master block. Those
pages are left out below.

## 3. Measured

| Run | Typed | SINTRAN printed | USER-STATISTICS RONNY |
|---|---|---|---|
| OBG1 | GIVE-OBJECT-BLOCKS RONNY,1 | nothing | MAXIMUM NUMBER OF FILES : 512 |
| OBG2 | GIVE-OBJECT-BLOCKS RONNY,2 | nothing | 768 |
| OBG3 | GIVE RONNY,1, then TAKE-OBJECT-BLOCKS RONNY,1 | nothing, nothing | 256 |
| OBG4 | GIVE RONNY,2, then TAKE RONNY,1 | nothing, nothing | 512 |
| OBG5 | TAKE RONNY,1 (RONNY has one block); GIVE RONNY,1; TAKE RONNY,2 | ILLEGAL PARAMETER; nothing; ILLEGAL PARAMETER | 512 |
| OBG6 | as SYSTEM: CREATE-FILE F001..F161 (SYSTEM then has 256 files), GIVE SYSTEM,1, CREATE-FILE F162, TAKE SYSTEM,1, DELETE-FILE F162, TAKE SYSTEM,1, CREATE-FILE F162 | ..., nothing, nothing, **USER HAS FILES**, nothing, nothing, **ATTEMPT TO CREATE TOO MANY FILES** | - |

What changed on the disc (RONNY is user entry 7, at byte 448 of user-file page 0, page 44377B):

| Run | User entry byte 47 of RONNY | Anything else |
|---|---|---|
| OBG1 | 00 -> **10** (hex) | nothing |
| OBG2 | 00 -> **20** | nothing (see section 4, the word 15B) |
| OBG3 | 00 -> 00 | nothing |
| OBG4 | 00 -> 10 | nothing |
| OBG5 | 00 -> 10 | nothing |

So GIVE and TAKE on a user who has no file past block 0 write ONE byte: byte 47 of the user entry. Its high 4 bits
hold (number of blocks - 1); GIVE adds n to them, TAKE takes n away. The low 4 bits stayed 0. No page was taken from
or given back to the bit file, the object file was not touched, and the master block did not change. A TAKE of more
blocks than were given beyond the first answers ILLEGAL PARAMETER and writes nothing.

This agrees with norskdata-ndfs `ndfs-py/src/ndfs/user_entry.py`, which reads byte 47 as two nibbles, high = MXOBL - 1
(the most blocks the user may have) and low = ACOBL - 1 (blocks allocated so far). That the low nibble counts blocks
that hold object-file pages is that file's claim, checked in section 5.

**OBG6, the first file in a new block** (SYSTEM, user 0). After the run (that is, after the second TAKE):
- SYSTEM's byte 47 is 00 again;
- the master block's object-file pointer (page 0, bytes 2016-2047) changed from **Indexed, page 44374B** to
  **SubIndexed, page 43245B**. The new sub-index page holds two pointers: slot 0 = the old index page 44374B, slot 4 =
  a new index page 43244B;
- free pages 20835 -> 20828.

So the object-file pages for a new block are not made by GIVE-OBJECT-BLOCKS but when the first file is made in that
block, and making them here turned the whole object file from indexed into sub-indexed. TAKE-OBJECT-BLOCKS after
the file was deleted did not turn it back.

## 4. Not decoded

- Word 15B of user-file page 0 (inside SYSTEM's user entry 0, its bytes 26-27) and word 331B of object-file page 0
  changed together in OBG2-OBG5 (114245B -> 114243B or 114244B), not in OBG1 and not between the two OBG0 runs.
  Different values in different runs: probably a date or counter, NOT VALIDATED.
- The free-page count of OBG6 (7 fewer) mixes the 161 CREATE-FILEs with the new object-file pages.

## 5. Round 2: the first file of a new block, and TAKE of it (OBG7, OBG8), checked against the carve

The carving lane read GIVE-OBJECT-BLOCKS and TAKE-OBJECT-BLOCKS (GIOBL 144771B, TAOBL 144767B, S3FS of L07; NDInsight
`tools/sintran-segment-carver/versions/L-VSX-500/re/file-system-s3fs/routines/144771-GIOBL/`). It says: user entry word
27B (bytes 46-47) holds, as the WHOLE word shifted, bits 4-15 = maximum blocks - 1 and bits 0-3 = allocated blocks - 1;
GIVE adds to the maximum (past 16 blocks: error 210B); TAKE takes from it (below 0: 174B), and while the allocated
number is above the new maximum it checks the top allocated block is empty (else 052B) and lowers the allocated number.

OBG8 = SYSTEM filled to 256 files and nothing else; OBG7 = the same, then GIVE-OBJECT-BLOCKS SYSTEM,1 and CREATE-FILE
F162 (the 257th file, the first of block 1), then stop. OBG6 (section 3) goes on from there: TAKE (USER HAS FILES),
DELETE-FILE F162, TAKE, CREATE-FILE F162 (077B).

| | SYSTEM word 27B | Object file (master block pointer) | Pages taken from / given to the free map |
|---|---|---|---|
| OBG8 (block 0 full) | 000000B | Indexed, index page 44374B, 13 pointers | - |
| OBG7 (F162 made) | **000021B**: max-1 = 1, allocated-1 = 1 | **SubIndexed**, sub-index page 43245B | 3 taken: 43244B, 43245B, 43246B |
| OBG6 (F162 deleted, TAKE done) | 000000B | SubIndexed, 43245B, unchanged | 1 given back: 43246B |

The three pages OBG7 took:
- **43245B, the new sub-index page**: double word 0 = 040000 044374 (type Indexed, the old index page 44374B),
  double word 4 = 040000 043244 (type Indexed, the new index page). Nothing else.
- **43244B, the new index page**: double word 0 = 000000 043246 (type Contiguous, page 43246B). Nothing else.
- **43246B, one object-file page** holding F162's object entry at its start (word 0 = 100000B, the name F162 from
  word 1, word 16 (entry word 16, bytes 32-33) = 010000B: block 1 in bits 15-12). Only one page of block 1 was taken,
  not eight.

Which slots: in the indexed form (OBG8) the index pointers in use are 0-7 (SYSTEM, user 0, its 8 pages of block 0),
16 (user 2), 32-33 (user 4), 48 (user 6), 56 (RONNY, user 7): block 0 of user U is at object-file page U * 8 + entry
/ 32. Block 1 of user 0 went to object-file page 2048 (sub-index slot 4, index slot 0): index-block group 4, skipping
groups 1, 2 and 3. One sample only.

This does NOT agree with what norskdata-ndfs `docs/NDFS-OBJECT-BLOCKS-SPEC.md` section 6.1 measured on a SINTRAN III
K pack with 201 users: there a block past block 0 takes slot U mod 64 in the next higher group, skipping only groups
whose slot is the home of a user that exists (user 8 went to group 2 because user 72 existed). On this L pack users
64, 128 and 192 do not exist (9 users), yet groups 1-3 were skipped. So the placement rule is NOT settled: it may
differ between K and L, or depend on something else (the size of the user file, the directory's user count). The
carving lane's FINDX and page-allocation write-up has to settle it; nothing may be coded from the one sample here.

The carve's FINDX key `block * 2^13 + user * 2^3` does not match the page number in a simple way either (block 1,
user 0 is page 2048 here, the key 8192; user U in block 0 is page 8U, the key 8U). What its unit is stays NOT
VALIDATED until FINDX is read.

TAKE of the empty block (OBG6): word 27B back to 0 (maximum and allocated both lowered, as the carve says), the
index page's slot 0 cleared, page 43246B marked free (its old bytes stay on the disc), and the index page 43244B and
the sub-index page stay in use: the object file is not turned back into indexed.

Checked against the carve:
- the field is the whole word 27B, not byte 47: on this pack byte 46 is 0 for every user looked at, so the two
  readings give the same numbers here; a value with byte 46 not 0 was not seen;
- the low 4 bits are the allocated count - 1: 0 after GIVE alone (OBG1), 1 once a file is in block 1 (OBG7);
- TAKE lowers the allocated count when the dropped block is empty (OBG6), and refuses a block in use with USER HAS
  FILES, which is the carve's 052B (the text of 052B from the console, not from an error table);
- TAKE below one block gives ILLEGAL PARAMETER, the carve's 174B.

## 5b. Round 3: a second page, GIVE when sub-indexed, GIVE before block 0 is full, DELETE alone (OBG13, OBG10, OBG11, OBG9)

| Run | Compared with | SYSTEM word 27B | Pages taken | What else |
|---|---|---|---|---|
| OBG13: as OBG7, then F163..F194 (block 1 entries 1-32) | OBG7 | 000021B, unchanged | **one: 43243B** | the new index page 43244B gets slot 1 = 43243B; F194 is file number 288 (256 + 32) |
| OBG10: as OBG7, then GIVE-OBJECT-BLOCKS SYSTEM,1 again | OBG7 | 000021B -> **000041B** (max-1 2, allocated-1 1) | none | nothing: the object file stays as it was |
| OBG11: base pack (SYSTEM 95 files), GIVE SYSTEM,1, CREATE-FILE G001 | OBG0 | 000000B -> 000020B (allocated-1 stays 0) | none | G001 is file number 92 in block 0 (the lowest free number); the object file stays indexed |
| OBG9 (the carving lane's command file, run again here): as OBG7, then DELETE-FILE F162 alone, no TAKE | OBG7 | 000021B, unchanged | none; **freed: 43246B** | index page 43244B slot 0 cleared; index page 43244B and sub-index page 43245B stay; SYSTEM's pages in use (user entry bytes 32-35) 17098 -> 17097; reserved (bytes 28-31) 24750 unchanged; master block bytes 2016-2047 unchanged |

So:
- an object-file page of a block is taken when the first entry of that page (entries 0, 32, 64, ... of the block) is
  first used; one page at a time, never the whole block of 8;
- the allocated count goes up only when a file goes into a block that was not allocated before; GIVE never takes a
  page, whether the object file is indexed or sub-indexed;
- a new file takes the lowest free number of the user, block 0 first, even when more blocks are given;
- the pages came in falling order in these runs (43246B, 43245B, 43244B, then 43243B). How SINTRAN picks a free page
  is for the carving lane's page-allocation write-up; these four pages are only what this pack gave.

## 5c. SINTRAN III K: the same placement (OBGK1)

OBGK1 (tools/image/lane2-commands/OBGK1.cmds) ran on a private copy of nd100x's BIGDISK0-K-100.IMG, which boots
`SINTRAN III - VSX/500 K`. SYSTEM had 253 files; KF001-KF003 filled block 0, GIVE-OBJECT-BLOCKS SYSTEM,1, then KF004.

| | object file | sub-index slot 4 (index page 43236B) |
|---|---|---|
| before | sub-indexed at 43237B; sub-index slots 0 and 4 in use | slots 64-71 in use (user 8, BIGMAN, block 1), user 0 none |
| after | the same | **slot 0 = page 16550** (user 0, block 1, first page) |

So on K, block 1 of user 0 is at object-file page 2048 (sub-index slot 4, index slot 0), with users 64, 128 and 192
absent (the pack has 14 users) and groups 1-3 left empty: the same as L and the carve's `b*2048 + u*8`. The pack as
shipped also has user 8's block 1 at pages 2112-2119 (sub-index slot 4, slots 64-71), the same formula.
This contradicts norskdata-ndfs `docs/NDFS-OBJECT-BLOCKS-SPEC.md` section 6.1, which records user 8's block 1 in
group 2, then group 3, on a K pack with 201 users. That sequence was not run again here (it needs 201 users).
SYSTEM's files went 253 -> 257 and its pages in use 16007 -> 16014 (data, and pages this table does not show, not
split out).

## 5d. A block placed the old ndfs way is not seen by SINTRAN K (OBGK2)

OBGK2 (tools/image/lane2-commands/OBGK2.cmds) on a copy of nd100x's BIGDISK0-K-100.IMG prepared with the ndtool built
before norskdata-ndfs took the measured placement (`/usr/local/bin/ndtool`, 0.0.9, built 2026-12-03): it gave SYSTEM
a second object block and put KF001-KF004. KF001-KF003 went into block 0 (KF003 at page 7 of the block, entry 30);
KF004, the first file of block 1, went into index group 1 (sub-index slot 1, index slot 0, data page 16557) - the old
"first free higher group" rule - instead of page 2048 (section 5c). The old tool also marked that sub-index pointer
contiguous (type 0), the fault of gap row 31.

What SINTRAN III VSX/500 K said (FILE-STATISTICS, LIST-FILES; an empty answer to OUTPUT FILE):

| File | Where the old tool put it | SINTRAN |
|---|---|---|
| KF001 | block 0 | `FILE 111 : (PACK-ONE:SYSTEM)KF001:DATA;1`, 1 page, 3 bytes |
| KF003 | block 0, page 7 of the block, entry 30 | `FILE 254` (= 7*32 + 30) |
| KF004 | block 1 in group 1 | **nothing**: FILE-STATISTICS KF004:DATA and (SYSTEM)KF004:DATA print no line, LIST-FILES KF004:DATA prints no line |
| KF005 | made by SINTRAN after the above | `FILE 251`, a free number in block 0 |

So a file the old rule put past block 0 does not exist for SINTRAN: it looks for block 1 at page 2048 and never
reads group 1. The file number comes from the position as `block*256 + entry`, with block 1 at page 2048 + u*8.
This contradicts the norskdata-ndfs test vector `test_file_number_vector` ("F0500 on the live pack, user 8, position
18483, SINTRAN reports FILE 307"), which, like spec section 6.1, puts block 1 in group 1; that case was not run again
here.

## 6. Still to measure

- A file deleted from the middle of a block whose page has other entries (is the page kept?). DELETE of the last
  file of an object-file page is measured (OBG9 above): the page is freed by DELETE itself, before any TAKE, and
  the allocated count in word 27B does not change.
- GIVE and TAKE on a floppy as a user other than SYSTEM; the 16-block top (GIVE past 16 blocks).

The carving lane's write-up of the S3FS routines is to be checked against every row above before any API is written.
