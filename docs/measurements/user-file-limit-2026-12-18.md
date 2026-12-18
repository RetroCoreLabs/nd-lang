# How many files a user may hold, and what 215B gives past entry 256 (lane 2, 2026-12-18)

Why: the User Environment installer `UE-INSTALL-C01:PROG` refuses on a copy of the sintranx test root with
"You must delete 4 file(s) from the Sintran user SYSTEM" (`xmsg-200b-plan-2026-12-18.md`, `lane-c-round12-2026-12-14.md`
section 2: it reads 256 file entries of SYSTEM with 215B and finds none free). The root's SYSTEM holds 350 files and
the lane-2 pack's SYSTEM 95. Questions: what limit does real SINTRAN III set, what does 215B give past entry 256,
what should sintranx answer, and does the test root break a real limit.

Run by an AI session on lane 2 (SINTRAN III VSX/500 L on nd100x, a fresh copy of the base pack each run), logged in
as SYSTEM. No real ND hardware.

## 1. What the manual says (a claim, checked in section 2)

ND-60.128.5 (SINTRAN III Commands Reference Manual), GIVE-OBJECT-BLOCKS (page 152): "Each object block contains
object entries for 256 files. The maximum number of object blocks per user is 16 (which means a maximum of 4096
files)." A user starts with one block; GIVE-OBJECT-BLOCKS gives 1-15 more, only SYSTEM may give them on a hard disk.
TAKE-OBJECT-BLOCKS takes back free blocks. USER-STATISTICS prints "MAXIMUM NUMBER OF FILES". Error 077B "Attempt to
create too many files" ("The user already has the maximum number of files"), 305B "Object index too large", 247B
"Object entry not used".

## 2. Measured on lane 2

`tools/image/lane2-commands/OBL1.cmds` and `OBL2.cmds` (`ND_WORK_USER=SYSTEM`; OBL2 with `LANE2_FILES` holding
`nd100-probes/MONOB.MAC` as SYSTEM/MONOB:MAC). Transcripts were in `~/obl-work/obl1` and `~/obl-work/ob3` (removed
after this page was written).

| Step | What SINTRAN answered |
|---|---|
| base pack | `ndtool --objblocks SYSTEM`: 1 block of 1, 95 files; RONNY 1 block, 1 file |
| USER-STATISTICS SYSTEM | `MAXIMUM NUMBER OF FILES : 256` |
| CREATE-FILE F001..F161 (OBL1; SYSTEM then 256 files) | `@` each time |
| CREATE-FILE F162 (the 257th file) | `ATTEMPT TO CREATE TOO MANY FILES` (077B) |
| GIVE-OBJECT-BLOCKS SYSTEM,1 | `@` |
| USER-STATISTICS SYSTEM | `MAXIMUM NUMBER OF FILES : 512` |
| CREATE-FILE F162, F163 | `@`; ndtool: 2 blocks of 2, 258 files of 512 |

The new files go into the second block from its entry 0: ndtool lists F001..F160 in block 0 up to entry 377B, then
F161, F162, M5MACIMG:DATA, MONOB:BRF and PMONOB:PROG as entries 0, 1, 2, 3, 4 (OBL2). Both runs gave the same.

**215B GetObjectEntry, probe MONOB.MAC** (the MONWH.MAC form: T = directory 0 and user 0, X = the object index; run
inside OBL2 after the second block was given). Row: letter, N (P+1) or S (skip), A D T X after, then the buffer:

| Row | X | Answer | The entry |
|---|---|---|---|
| a | 377B | skip | F160:DATA; words 11, 12, 17 = 000377B; word 14 = 0 |
| b | 400B | skip | **F161:DATA**, the first file of block 1; words 11, 12, 17 = **0**; word 14 = **010000B** |
| c | 401B | skip | F162:DATA; words 11, 12, 17 = 1; word 14 = 010000B |
| d | 402B | skip | M5MACIMG:DATA; words 11, 12, 17 = 2; word 14 = 010010B; header 110000B |
| e | 777B | A = 247B | Object entry not used (block 1 is given, its entry 377B is free) |
| f | 1000B | A = 305B | Object index too large (block 2 not given) |
| g | 7777B | A = 305B | the same |
| i | 0 | skip | SINTRAN:DATA, as MONWH gave it |

So:
- 215B takes the object index as block * 400B + entry in X. Only the entry is kept in the entry's own index words
  (11, 12, 17); the block is in bits 15-12 of word 14, as `OBJECT-ENTRY-CARVE-BYTES-32-35-2026-07-30.md` (NDInsight)
  says.
- 305B means "the index is in a block the user has not been given". 400B gave 305B in the earlier measurement
  (`nd100-calling-forms-batch4-2026-12-09.md`, MONWH row j) only because SYSTEM then had one block.
- A user with one block can hold 256 files, no more. The 257th CREATE-FILE gives 077B.

Not measured: the 345B case "No more versions can be created in this object block"; TAKE-OBJECT-BLOCKS; 273B past
377B; 215B with a block given but never used; why M5MACIMG's header was 110000B and its word 14 had bit 3 set.

Found on the way, not root-caused: `ndtool --put` of MONOB:MAC into SYSTEM's second block (the pack OBL1 left, via
`lane2-nd100.sh`) gave a file that ndtool lists as entry 2 of the second block, but FMAC-1408D answered `NO SUCH FILE
NAME` at `)9ASSM MONOB:MAC`. Not found whether it was the MAC file or the new BRF it could not find, so this is NOT
VALIDATED as an ndtool fault. OBL2 puts the file before the first block fills, so the second block holds no file put
by ndtool.

## 3. The UE installer on real SINTRAN

The installer reads SYSTEM's 256 entries of block 0 with 215B and wants at least 4 free. On real SINTRAN a user's new
files fill the lowest free entry, block 0 first (section 2). A real SYSTEM holding 350 files has a full block 0, so
the installer would refuse the same way. Its refusal on the sintranx root follows from the root holding 350 SYSTEM
files. It is not a sintranx answer that differs from SINTRAN. The lane-2 pack's SYSTEM (95 files) leaves 161 entries
free, so the installer goes on there.

## 4. The test root against the real limit

`~/sintranx-test/root/SYSTEM` holds 350 files (424 host files with the `.xat` side files), and USERS.JSON pins
SYSTEM file numbers up to 788 (block 3). On a real pack that needs SYSTEM to have been given more blocks: 2 for 350
files numbered from 0 without gaps, and 4 for the numbers as pinned. The real pack's SYSTEM has 1 block. So the
root is a SYSTEM no real pack had without GIVE-OBJECT-BLOCKS, and with one block it breaks the 256-file limit.

## 5. What sintranx (ndmonlib) does today, and what it should do

Today ndmonlib has no object blocks:
- a user may hold any number of files; a new file gets the lowest free number, with no top (no 077B);
- 215B and 273B answer 305B for every index above 377B, so files numbered 400B and up can never be read with
  215B (`mon_file_object_entry_at`, `mon_file_name_at` in `src/support/mon_file_table.c`);
- the entry writes the whole number in words 11, 12 and 17 (`index = (ui << 8) | oi`; the walk entry also stops by
  name for a number above 255), and never sets the block bits of word 14.

What the measurement says it should do, for each user:
1. keep a number of object blocks, 1 to 16. A user with no value has 1, as real CREATE-USER gives (SYSTEM and RONNY
   on the base pack);
2. a new file past blocks * 256 files: 077B ATTEMPT TO CREATE TOO MANY FILES;
3. 215B: an index in a block the user does not have: 305B. A free entry in a block the user has: 247B. A file: its
   entry, with only the low 8 bits in words 11, 12, 17 and the block in bits 15-12 of word 14;
4. a way to give blocks, as GIVE-OBJECT-BLOCKS does (the command, and the field in USERS.JSON).

Not built in this round. Point 2 makes sintranx refuse every new SYSTEM file in the owner's root at once, because
that root's SYSTEM holds 350 files with no blocks recorded. So the root needs a decision first: record 4 blocks for
SYSTEM as the pinned numbers need (what a real SYSTEM with those files would have been given), or renumber and give
2, or move files out of SYSTEM. That changes the owner's root, so it is not done here.
