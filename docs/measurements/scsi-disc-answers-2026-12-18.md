# SCSI disc answers on lane 2: LIST-DIRECTORIES-ENTERED and 245B GetNameEntry (2026-12-18)

Why: the owner's answer to test-system-layout questions 21/22 (2026-12-18): "Mounted HDD files will be easy to map
to a DISC-xxxx; maybe we need to map folders to a SCSI disc that can be quite big. Analyse the correct response for
SCSI." This page gives what SINTRAN III VSX/500 L prints and returns for a directory on a SCSI disc, the size limits
found in the carve and the manuals, and a proposal for sintranx. Nothing is coded yet.

## 1. The run

Lane 2 (SINTRAN III VSX/500 L on nd100x, the base pack ND5000.IMG as in `tools/image/lane2-nd100.sh`), as SYSTEM,
with one thing added to the machine: nd100x's ND-3201 SCSI controller (IOX 144300B, thumbwheel 0) with a copy of the
nd100x repository's `SCSI-K.image` as SCSI ID 0:

```
[controller.scsi.0]
enabled = yes
disk0 = SCSI0.IMG
```

The copy was released first (`ndtool --release`: entered flag cleared, system number 51366B -> 0). No telnet and no
HDLC in the machine, so no network port was opened. The image (132415488 bytes = 129312 blocks of 1024 bytes) holds
the directory SCSI-PACK, 64656 pages by ndtool. Its last block is the SCSI control record: header
`0800 54d9 8000 0000 0000 0000 0001 dcd8`, so UHLIM = 0001DCD8 hex = 122072 blocks = 61036 pages (NDInsight
`SINTRAN/Devices/SCSI/scsi-control-record-and-mount-math.md` section 1 decodes the same bytes on `tor-disk.img`).

Typed at @, in order, each answered with @:

| Line | Printed (CR LF line ends, from session.log) |
|---|---|
| `LIST-DIRECTORIES-ENTERED ,TERMINAL` | CR LF CR LF `DIR INDEX 0 : DISC-75MB-1 UNIT 0 : PACK-ONE` |
| `ENTER-DIRECTORY SCSI-PACK,DISC-SCSI-1,0` | nothing |
| `LIST-DIRECTORIES-ENTERED ,TERMINAL` | the line of index 0, then `DIR INDEX 1 : DISC-SCSI-1 UNIT 0 ** 125 MB ** : SCSI-PACK` |
| `LIST-DIRECTORIES-ENTERED SCSI-PACK,TERMINAL` | CR LF CR LF `DIR INDEX 1 : DISC-SCSI-1 UNIT 0 ** 125 MB ** : SCSI-PACK` |
| `RELEASE-DIRECTORY SCSI-PACK` | nothing; the list afterwards has index 0 only |

So the SCSI line has the SMD line's shape with ` ** 125 MB **` put between the unit and the colon. An SMD disc's
size is in its device name (DISC-75MB-1); a SCSI disc's name has none, and SINTRAN prints the size there instead.
61036 pages x 2048 bytes = 125001728 bytes, which fits "125 MB" as millions of bytes (as the 75MB of DISC-75MB-1 =
36945 pages = 75.7 million bytes). **Not validated:** only one SCSI size was run, so how the MB number is rounded
(and whether it is millions of bytes or 2^20) is open; one more run with a disc of another size settles it.

## 2. MON 245B GetNameEntry with the SCSI directory entered

Probe `tools/image/nd100-probes/MB9B.MAC` (unchanged, as in `monb9-2026-12-14.md` section 3), run after the
ENTER-DIRECTORY above: T the index, X a 14-word buffer filled with 052525B, A 11B and D 22B loaded. All skip return.

| T | A D T X after | The 14 words |
|---|---|---|
| 0 | 11 22 0 66 | `042111 051503 026467 032515 041055 030447 0 0 0 110121 001000 002001 030346 000515` (as on 2026-12-14) |
| 1 | 11 22 1 66 | `042111 051503 026523 041523 044455 030447 0 0 0 167154 001000 002021 030346 000515` |
| 2, 3, 4, 10B | as loaded | 14 words of 0 |
| 177777B | as loaded | `0 0 0 127504 127505 127506 127506 127506 127506 127507 000010 000073 0 000044` (as on 2026-12-14) |

T 1 decoded in the manual's layout (the same reading as T 0 on 2026-12-14):
- name, words 0-7: `DISC-SCSI-1'`;
- capacity, words 8-9 as one double: 0, 167154B = **61036 pages**, the control record's UHLIM / 2 - not the 64656 pages
  ndtool reads in the directory entry;
- sector size, word 10: 1000B, the same as the SMD entry;
- flags, word 11: **2021B**; the SMD entry has 2001B, so bit 4 (20B) is the difference. What bit 4 means was not
  looked up;
- words 12 and 13: 030346B and 515B, the same values as the SMD entry (the 2026-12-14 page reads them as transfer
  routine and semaphore LDN). NDInsight `tools/boot-floppy/CARVED-DISC-SUPPORT.md` section 2A.2 names word 12 BABST
  (030346B) and leaves word 13 undecoded; that the SCSI entry carries the SMD's values here was not explained.

So T is the DIR INDEX of LIST-DIRECTORIES-ENTERED: T 1 gave nothing on 2026-12-14 (one directory entered) and the
SCSI disc's entry now (two entered). One run, one SCSI disc: what T 1 gives for a second SCSI disc, a disc with
subunits, or after a RELEASE of index 0 was not measured.

## 3. How big a SCSI disc SINTRAN takes

From the carve and the manuals, nothing run:
- **No size table.** Every `DISC-[n-]SCSI-m` name entry has size 0 and points at the disc-type record DTSSS, whose
  geometry is all zero (CARVED-DISC-SUPPORT.md sections 2A.3 and 4.3, byte-verified in L07). The size is asked from
  the drive (READ CAPACITY) and from the control record on its last block, a 32-bit block count (UHLIM), which
  245B then gives as a 32-bit page count (section 2 above).
- **The one hard limit is the block size:** READ CAPACITY's block length must fit in 16 bits, be more than 1 and be a
  power of two, else ILLEGAL RECORD SIZE (same file, section 4.3, carved `065-S3SIPIT` 062757B-063121B). The
  control record must have 2 < NPART <= 10 (section 4.4).
- **Addresses:** 32-bit LBA, with a 10-byte CDB when the 6-byte form cannot hold it (section 4.3).
- **The manuals:** the K-version release information (ND-60230-5, section 22) lists SCSI discs of 60 to 630 MB and a
  1 GB optical disc. Section 22.8: on a SCSI disc the directory size is the disc's capacity divided by its number of
  subunits; SET-MASS-STORAGE-SIZE changes it, and all units of one device name get the same size (error 3204
  INCOMPATIBLE DIRECTORY SIZES ON THIS CONTROLLER). Section 22.9.1 advises subunits of at least 125 MB. The M-version
  adds EXPAND-DIRECTORY, for directories on SCSI and DOMINO discs only.
- **Not found: a largest directory.** No manual page or carve found so far states the most pages one directory (one
  subunit) may have. The 32-bit capacity says nothing about the file system's own page numbers (object entries,
  index blocks, the bit file). **Open:** carve where the file system keeps a page address (object entry, index
  block) and its width, or measure on lane 2 with a control record of a large UHLIM. Until then a size above the
  largest measured (61036 pages here; 630 MB in the manual's list) is a guess.

## 4. Proposal for sintranx (not built; for the owner)

**A host folder as a SCSI disc.**
- Each folder the owner mounts gets the next free SCSI disc number m (1 to 14) and is entered as
  `DISC-SCSI-m UNIT 0`, one directory, no subunits (n left out of the name, as measured).
- LIST-DIRECTORIES-ENTERED prints, for it, `DIR INDEX i : DISC-SCSI-m UNIT 0 ** N MB ** : NAME` with NAME the
  directory name the folder is given.
- 245B with T = i gives the entry measured in section 2:
  - the name;
  - the capacity as the double page count;
  - 1000B as the sector size;
  - 2021B as the flags;
  - 030346B and 515B in words 12 and 13 - measured, but their meaning on a SCSI entry is not known.
- **The size to report** is the owner's choice, since a folder has no fixed size. Suggestion: a fixed size per
  folder, written in its settings, no larger than a measured size until the limit in section 3 is found.
- What the MB number in the list is for another size is open (section 1).

**A mounted HDD image as its DISC-xxxx.**
- SMD and Winchester images carry their size in the device name (DISC-75MB-1 for the lane-2 pack; the families
  and their page counts are in CARVED-DISC-SUPPORT.md section 2A.3: 36945 pages for 75MB, 69530 for 140MB, and so
  on).
- An image is matched to the family whose page count equals the directory's size in the image. The lane-2 pack's
  directory entry and 245B T 0 both give DISC-75MB-1 with 110121B = 36945 pages.
- A SCSI image (with a control record) is entered as DISC-SCSI-m, as a folder is, with the control record's
  UHLIM / 2 as its pages.
- **Not checked:** which family an image of another size belongs to; each family used needs one lane-2 run, or the
  carve's table read for it.

**Still to measure before coding:**
1. 245B for T 2 (a second SCSI directory entered at once): not possible on this pack, which takes one SCSI unit
   (section 6). The MB rounding is settled (section 6).
2. A disc entered with subunits (`DISC-2-SCSI-1`): asked, section 5; a disc that takes subunits is still needed.
3. Using pages above the drive's end on a directory that claims more (section 6): not run. A larger drive needs
   nd100x to offer one.

## 5. Second run, 2026-12-18 (lane B): another size cannot be made by hand

**No second real SCSI disc exists on this machine.** Every image of 10 MB or more under the WSL home, E: and D: (to
depth 7) whose last block starts `0800 54d9` is 132415488 bytes, and all eleven named differently (SCSI-K.image,
HD00_imaged, MacDisk, SI1, scsi-1, scsi-125, test.IMG, tor-disk, disk.image, nd-scsi-disk, and copies) carry the
very same last block, byte for byte: one disc. The ND software archive has SCSI test programs (ND-210523,
`SCSI-TV-*:TEST`, stand-alone test programs) but no SCSI disc image and nothing on SINTRAN's side that writes a
control record. ndtool makes only the 126 MB size and copies the real control page into it.

Runs on the lane-2 machine with the SCSI controller (as section 1), each disc a copy, released first:

| Disc at SCSI ID | Typed | Printed |
|---|---|---|
| the real disc, ID 0 | `ENTER-DIRECTORY SCSI-PACK,DISC-SCSI-1,0` | nothing; then listed as `DIR INDEX 1 : DISC-SCSI-1 UNIT 0 ** 125 MB ** : SCSI-PACK` (as section 1) |
| none at 1 | `ENTER-DIRECTORY SCSI-TWO,DISC-SCSI-2,0` | `NO SUCH DEVICE NAME` |
| none at 2 | `ENTER-DIRECTORY SCSI-THREE,DISC-SCSI-3,0` | `NO SUCH DEVICE NAME` |
| the real disc, ID 0 | `ENTER-DIRECTORY SCSI-PACK,DISC-2-SCSI-1,0` | `DEVICE SUB-UNIT: `; answered `0`: `CONFLICTING DEVICE TYPE ALREADY DEFINED FOR THIS UNIT` (the disc had been entered and released as DISC-SCSI-1 in the same run) |
| hand-made discs at ID 1 and 2 | `ENTER-DIRECTORY ...,DISC-SCSI-1,1` and `,2` | `TRANSFER ERROR` each; afterwards the real disc entered as `DIR INDEX 3`, so the two refused ENTERs used up indexes 1 and 2 |
| hand-made disc at ID 0, the real disc at ID 1 | `...,DISC-SCSI-1,0` and `SCSI-PACK,DISC-SCSI-1,1` | `TRANSFER ERROR` each |
| the real disc, only UHLIM changed (122072 -> 125500 blocks) | `ENTER-DIRECTORY SCSI-PACK,DISC-SCSI-1,0` | `TRANSFER ERROR` |
| the real disc, only one byte of the zero tail of the last block changed (offset 200 hex, 00 -> 01) | the same | `TRANSFER ERROR` |

What this shows:
- **The device name carries the controller's disc number, not the SCSI ID:** `DISC-SCSI-2` and `-3` do not
  exist on this pack. Unit 1 of DISC-SCSI-1 gave TRANSFER ERROR with the real disc at SCSI ID 1, so how SINTRAN's
  unit maps to nd100x's `disk1` is not known (NOT VALIDATED that unit n is SCSI ID n).
- **The last block is checked as a whole.** Changing one byte in its unused zero tail is enough for TRANSFER
  ERROR, so word 0 (`080054d9`) is most likely a checksum of the block, not a fixed value. Where the check is
  made is NOT VALIDATED: a search of nd100x's SCSI disc code (`src/devices/scsi`) finds no checksum, so it is
  most likely SINTRAN's (the function-42 control-record read); the carve of that code settles it and gives the
  algorithm. (Settled in section 6: the check is SINTRAN's, an XOR of the 512 words.)
- ~~The 125 MB comes from the control record~~ **WRONG, corrected in section 6:** it comes from the directory's
  "Pages Available" in the NDFS master area, not from the control record.
- The hand-made discs: `ndtool --create custom --pages 40000 --boot scsi`, the file grown to UHLIM plus the real
  disc's 7240 spare blocks, and the real control record copied to its last block with UHLIM and the spare
  extents moved. They tell nothing beyond the checksum finding above.

## 6. Third run, 2026-12-18 (lane B): the control record's check, the size printed, the limits

**How SINTRAN checks the control record** (carved `065-S3SIPIT`, NDInsight
`SINTRAN/Devices/SCSI/SCSI-DISKLAYER-CONTROL-RECORD-PSEUDOCODE.md` section 7b, re-read here):
- the 16-bit words of the last block are XORed together and the result must be 0; NPART, the high byte of word 0,
  must be 3 to 10; otherwise the record is refused (T := 11B, NOCRC) and ENTER-DIRECTORY prints TRANSFER ERROR;
- the loop count is the cell `060007`, read by `057677 LDA 110` (057677 + 110 = 060007). The carved listing has
  `060007 177000`, which is -512: all 512 words, the whole 1024-byte block. (The write-up had this cell as not
  checked; the listing line settles it.)
- On the real block: the 512 words XOR to 0, NPART = 8, and word 1 (`052331` = 0x54D9) is the word that makes the
  XOR 0. So word 0x54D9 is not a magic number; it closes the checksum.
- **Checked on the machine:** the real disc with one byte of the zero tail changed and word 1 made to close the XOR
  again enters (run D); the same byte change without that gives TRANSFER ERROR (section 5). A program that makes
  the record, run with the real size, gives back the real image byte for byte.

**Where the printed size comes from.** With the control record's partition-0 size changed to 125500 blocks
(62750 pages) and the checksum closed, the disc still printed `** 125 MB **` (run E). The size printed is the
directory's **Pages Available** (NDFS page 0, bytes 7DC-7DF hex, with its additive checksum at 7D0;
norskdata-ndfs `docs/NDFS-FORMAT.md`). Discs made from the real one with Pages Available and the control record
both set to N pages (both checksums closed; the real 126 MB file, so the drive is unchanged):

| Pages | N x 2048 bytes | Printed | Rounded | 2^20 units |
|---|---|---|---|---|
| 61036 (the real disc) | 125,001,728 | `** 125 MB **` | 125 | 119 |
| 62750 | 128,512,000 | `** 128 MB **` | 129 | 122 or 123 |
| 65535 | 134,215,680 | `** 134 MB **` | 134 | 127 or 128 |
| 65536 | 134,217,728 | `** 134 MB **` | 134 | 128 |
| 131072 | 268,435,456 | `** 268 MB **` | 268 | 256 |
| 1000000 | 2,048,000,000 | `** 2048 MB **` | 2048 | 1953 |

**The MB number is pages x 2048 / 1,000,000, cut off** (62750 settles it: rounding would give 129, 2^20 units 122
or 123).

**The largest directory:** every size above entered, up to 1,000,000 pages (more than 16 bits, and more than
the drive holds: SINTRAN does not compare Pages Available or the control record with the drive's READ CAPACITY
at ENTER-DIRECTORY). What happens when a page above the drive's end is used was not tested. A real larger drive
cannot be run: nd100x has one ND SCSI drive, the Micropolis 1375-ND, 898 x 8 x 18 blocks of 1024 bytes, whatever
the image file's size (`src/devices/scsi/disk_scsi.c`). An image file grown past that (runs A, G, H) gives
TRANSFER ERROR, because the drive's last block, where SINTRAN reads the control record, stays at 129311.

**Flags bit 4:** "SCSI disk", in the manual's list for GetNameEntry (ND-860228.2 page 256): bit 10 EEC disks,
bit 4 SCSI disk, bits 2-0 the most subunits (001 = one). The measured flags fit it exactly: SMD 2001B = EEC + one
subunit; SCSI 2021B = EEC + SCSI disk + one subunit.

**Unit to SCSI ID:** on this pack, SINTRAN refuses unit 1 of DISC-SCSI-1 itself. `ENTER-DIRECTORY
SCSI-PACK,DISC-SCSI-1,1` gave TRANSFER ERROR with the real disc alone at SCSI ID 1, and with discs at ID 0 and 1.
With nd100x's `--scsi-debug` the SCSI log had no line after the controller's start-up (40 lines), while
unit 0 in the same machine gave 119,689 lines, 245 of them naming target 0. So unit 1 never reaches the
emulator, and which SCSI ID a second unit would use cannot be measured on this pack. Only one SCSI disc per
controller is usable on it.

## Files

- Machine and steps: the private run used the lane2-nd100.sh machine plus the SCSI section above, and the MB9B
  steps of lane2-nd100.sh; no new tool was added to this repository.
- Run 2026-12-18 (lane B), base pack `ND5000.IMG` and `SCSI-K.image` of the nd100x repository (copies; the images
  themselves were only read).
