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
that hold object-file pages is that file's claim; it is NOT VALIDATED here (see section 5).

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

## 5. Still to measure (next round)

- OBG6 again, stopped right after `CREATE-FILE F162` (before TAKE), and a run stopped right after the fill: which
  pages the first file of block 1 takes (the new index page, the sub-index page, the object-file pages of block 1),
  what bits the bit file changes, what SYSTEM's byte 47 holds then (does its low nibble count block 1?), and whether
  TAKE gives any of those pages back.
- Why slot 4 of the sub-index: which object-file page numbers block 1 of user 0 maps to.
- GIVE and TAKE on a floppy as a user other than SYSTEM; the 16-block top (GIVE past 16 blocks).

The carving lane's write-up of the S3FS routines is to be checked against every row above before any API is written.
