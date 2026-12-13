# nd500-mkfs - NDIX file-system image creator

**Source:** `src/nd500-mkfs/nd500-mkfs.c`
**Binary:** `bin/nd500-mkfs` (the Makefile copies it there, `src/nd500-mkfs/Makefile:13`)
**Origin:** port of the NDIX `mkfs.c` ("baseline/etc/mkfs.c 3.1 87/12/15", `nd500-mkfs.c:2`)

## Synopsis

```
nd500-mkfs special fssize nsect ntrak bsize fsize cpg minfree rps nbpi outfile
```

All 11 arguments are required. Any other argument count prints this usage line
to stderr and exits with status 1 (`nd500-mkfs.c:699-704`).

## Description

`nd500-mkfs` creates a new host file that holds an empty NDIX 4.3BSD FFS file
system (`nd500-mkfs.c:4`). The file system contains only two directories:

- the root directory, inode 2, with the entries `.`, `..` and `lost+found`
  (`nd500-mkfs.c:508-512`, `nd500-mkfs.c:530-541`);
- `lost+found`, inode 3, one full block (`bsize` bytes) long, with the entries
  `.` and `..` and the rest of the block filled with empty directory entries
  (`nd500-mkfs.c:503-507`, `nd500-mkfs.c:515-528`).

Both directories get mode `040755` (`IFDIR | 0755`, `nd500-mkfs.c:58-59`,
`nd500-mkfs.c:522`, `nd500-mkfs.c:534`), owner and group 0
(`nd500-mkfs.c:310`). Inodes 0 and 1 are marked used and are never written
(`nd500-mkfs.c:443-445`).

To add files, run [nd500-mkproto](ND500-MKPROTO.md) on the image afterwards.

**`special`**: in the original mkfs this names the disk device to write to.
Here it is not used at all: the source comment says "device name,
informational only" and `argv[1]` is never read (`nd500-mkfs.c:705`). The
output always goes to `outfile`.

The program runs entirely in memory: it builds the file system in a buffer of
`fssize * 1024` bytes (`nd500-mkfs.c:667-668`), then writes the whole image to
`outfile` in one `write()` call (`nd500-mkfs.c:726-740`).

## Arguments

All numeric arguments are converted with `atoi()` (`nd500-mkfs.c:706-714`), so
a non-numeric argument becomes 0 without an error message. A "sector" below is
`DEV_BSIZE` = 1024 bytes (`nd500-mkfs.c:34`).

| # | Argument | Meaning and units | Checks done by the code | Source |
|---|---|---|---|---|
| 1 | `special` | Device name; ignored | none | `:705` |
| 2 | `fssize` | File-system size in 1024-byte sectors. Converted to fragments with `dbtofsb()` (`fssize >> fs_fsbtodb`). The size can shrink: if the last cylinder group is too small to hold its own metadata, that group is dropped and the size is cut to a whole number of cylinder groups | Must give at least 1 cylinder, else `need at least 1 cylinder` | `:591-594`, `:638-645` |
| 3 | `nsect` | Sectors per track | Used for `fs_cgoffset` and the rotational tables; `fs_spc = ntrak * nsect` must not exceed `MAXBPG * NSPB` (`too many sect/cyl`) | `:556`, `:558`, `:575`, `:621` |
| 4 | `ntrak` | Tracks per cylinder | Used for `fs_cgmask`; with `ntrak == 1` the rotational position tables are not built (`fs_cpc = 0`) | `:557`, `:576-578`, `:596-597` |
| 5 | `bsize` | Block size in bytes | `fs_frag = bsize / fsize` must be at most 8 (`fragment too small`). No check that it is a power of two or at most 8192 (`MAXBSIZE`) | `:559`, `:565-567` |
| 6 | `fsize` | Fragment size in bytes | Only the `fs_frag` check above. No check against 1024: a value below 1024 gives `fs_nspf = 0` (`:570`), which is then used as a divisor (`:586`) | `:560`, `:570` |
| 7 | `cpg` | Cylinders per cylinder group | Must be 1..32 (`MAXCPG`) and a multiple of `fs_cpc`, else `bad cpg`. The group must also fit in one cylinder-group block (`cyl group too large`) and `(fs_spc * cpg) % fs_nspf` must be 0 (`not tolerable`) | `:585-589`, `:622`, `:627` |
| 8 | `minfree` | Minimum free space, stored in `fs_minfree` (percent in 4.3BSD; the code only stores it) | none | `:657` |
| 9 | `rps` | Revolutions per second, stored in `fs_rps` | none | `:660` |
| 10 | `nbpi` | Bytes of data space per inode, used to compute inodes per group | A value `> 0` is used as given. `0` or less selects the default: the larger of 2048 (`NBPI`) and `fsize`. Inodes per group are capped at 2048 (`MAXIPG`) | `:60`, `:629-635` |
| 11 | `outfile` | Output image file | Created or truncated, mode 0644 | `:715`, `:733` |

`fs_cpc` (cylinders per cycle, needed for the `cpg` check) is computed from the
geometry: start at sectors-per-block, halve it while both it is above 1 and
`fs_spc` is even (`nd500-mkfs.c:579-582`). It must not exceed 32
(`cpc too big`, `nd500-mkfs.c:583`).

Only `fs_frag == 8` (that is, `bsize = 8 * fsize`) is handled correctly by the
block-map code: `setblock`, `clrblock` and `isblock` treat one byte of the free
map as one block (`nd500-mkfs.c:169-172`). The program does not reject other
values.

### Values fixed in the code

These are not arguments:

| Field | Value | Source |
|---|---|---|
| `fs_rotdelay` | 4 | `:61`, `:656` |
| `fs_maxcontig` | 1 | `:62`, `:658` |
| `fs_maxbpg` | `fsize / 4` | `:145`, `:659` |
| `fs_time`, `cg_time`, inode times | 1231164274 (fixed, so the output is the same on every run) | `:717-721` |

## On-disk format written

**Byte order:** big-endian. Every on-disk field is written through `put32()` /
`put16()`, which store the most significant byte first
(`nd500-mkfs.c:100-112`). Host structs are never written directly; the
superblock, cylinder groups, inodes, directory entries and the summary area
are each serialized field by field at fixed offsets (`nd500-mkfs.c:5-12`).

### Image layout

```
file offset 0                 90 * 1024 bytes of zeros
file offset 90 * 1024         the FFS partition (fssize_final * 1024 bytes)
```

The partition starts at sector `BLKZERO` = 90; the output file is
`(90 + fssize_final) * 1024` bytes long (`nd500-mkfs.c:70`,
`nd500-mkfs.c:726-731`). `fssize_final` is the size after the possible
last-group cut described under `fssize`. The source says 90 matches "the NDIX
disk layout" (`nd500-mkfs.c:20-21`); this document has not checked that
against the kernel (not verified).

Within the partition (sector numbers are 1024-byte sectors from the start of
the partition):

| Item | Location | Size | Source |
|---|---|---|---|
| Boot-block area | sectors 0-7 | 8192 bytes, left zero | `:39`, `:41` |
| Primary superblock | sector 8 (`SBLOCK`) | 8192 bytes (`SBSIZE`) | `:40-42`, `:676` |
| Superblock copy | `cgsblock(cyl)` in every cylinder group, including group 0 | 8192 bytes | `:683-686` |
| Cylinder-group block | `cgtod(cyl)` | written as `bsize` bytes | `:495` |
| Inode blocks | from `cgimin(cyl)`, `fs_ipg` inodes of 128 bytes each, zeroed | `fs_ipg * 128` | `:447-450` |
| Summary area (per-group counts) | `fs_csaddr = cgdmin(0)`, 16 bytes per group | `fs_cssize` | `:648-649`, `:678-682` |

Offsets inside each group, in fragments (`nd500-mkfs.c:572-575`,
`nd500-mkfs.c:636`):

- `fs_sblkno = roundup(howmany(8192 + 8192, fsize), fs_frag)`
- `fs_cblkno = fs_sblkno + roundup(howmany(8192, fsize), fs_frag)`
- `fs_iblkno = fs_cblkno + fs_frag`
- `fs_dblkno = fs_iblkno + fs_ipg / INOPF`

Each group starts at `fs_fpg * cyl`, moved forward by
`fs_cgoffset * (cyl & ~fs_cgmask)` (`nd500-mkfs.c:134-135`), as in 4.3BSD.

### Superblock (8192 bytes)

- Bytes 0-7 (`fs_link`, `fs_rlink`) are zero; the 32-bit fields from
  `fs_sblkno` to `cs_nffree` follow from byte 8 (`nd500-mkfs.c:259-272`).
- `fs_fsmnt` (512 bytes) is left zero; `fs_cgrotor` is at 724, `fs_cpc` at 856
  (`nd500-mkfs.c:275-278`).
- `fs_postbl[32][8]` (16-bit) from 860; the magic `0x011954` at byte 1372;
  `fs_rotbl` from 1376 to the end of the 8192 bytes
  (`nd500-mkfs.c:43`, `nd500-mkfs.c:280-285`).

### Cylinder-group block

Magic `0x090255` at byte 980, `cg_iused` (256 bytes) at 724, the free-block
map from byte 984 (`nd500-mkfs.c:44`, `nd500-mkfs.c:192-214`).

### Inode (128 bytes)

`i_mode` at 0, `i_nlink` at 2, `i_uid`/`i_gid` at 4/6 (16-bit); size as a
64-bit value at 8 with the low word at 12 set to 0; access, modify and change
times at 16, 24, 32; 12 direct block addresses at 40; 3 indirect at 88; flags
at 100; `i_blocks` at 104 (`nd500-mkfs.c:304-319`).

Note: the code stores the 32-bit size and times in the FIRST word of each
8-byte pair and 0 in the second (`nd500-mkfs.c:311-314`). Whether the NDIX
kernel reads the size from that word is not checked here (not verified).

### Directory entry

`d_ino` 32-bit at 0, `d_reclen` 16-bit at 4, `d_namlen` 16-bit at 6, name from
8. Entry size is `8 + ((namlen + 1 + 3) & ~3)`; directory blocks are 1024
bytes (`DIRBLKSIZ`) (`nd500-mkfs.c:54`, `nd500-mkfs.c:324-334`).

## Output

- `outfile`: the raw image described above.
- Nothing is printed on stdout. Errors go to stderr.

## Exit status and error messages

Exit status is 0 on success and 1 on every error. All messages go to stderr.

| Message | Cause | Source |
|---|---|---|
| `usage: <prog> special fssize ...` | Not exactly 11 arguments | `:699-704` |
| `fragment too small` | `bsize / fsize > 8` | `:567` |
| `cpc too big` | Computed cylinders per cycle `> 32` | `:583` |
| `bad cpg` | `cpg` below 1, above 32 or not a multiple of `fs_cpc` | `:587-589` |
| `need at least 1 cylinder` | `fssize` too small for one cylinder | `:594` |
| `too many sect/cyl` | `nsect * ntrak` too large for one cylinder-group map | `:621` |
| `cyl group too large` | Fragments per group too large for one cylinder-group map | `:622` |
| `not tolerable` | `(fs_spc * cpg) % fs_nspf != 0` | `:627` |
| `out of memory` | `calloc` failed | `:669`, `:730` |
| `cg 0: bad magic` | Internal: cylinder group 0 unreadable while writing the root and `lost+found` | `:363`, `:395` |
| `fsinit: inode value out of range (N)` | Internal: inode number beyond `fs_ipg * fs_ncg` | `:401-404` |
| `wtfs out of range: bno=N size=N` / `rdfs out of range: ...` | Internal: a block access fell outside the partition buffer | `:153-155`, `:162-164` |
| `<outfile>: <system error>` | `open()` of `outfile` failed | `:734` |
| `write: <system error>` | Short or failed write | `:735-738` |

## Example

This repository has no script or Makefile target that runs `nd500-mkfs`
(the top-level `Makefile:102-105` only builds it). The values below are the
ones used by the NDIX root file-system build script in the separate nd500x
emulator repository:

```bash
bin/nd500-mkfs di0a 7942 18 5 8192 1024 16 10 60 2048 nroot.img
```

Worked through the code by hand (the program was not run for this document):

| Quantity | Value | Source |
|---|---|---|
| `fs_frag` | 8192 / 1024 = 8 (passes the `<= 8` check, and is the value the block-map code expects) | `:565-567` |
| `fs_spc` | 5 * 18 = 90 | `:558` |
| `fs_cpc` | 8, halved once because 90 is even, then 45 is odd: 4 | `:579-582` |
| `cpg` check | 16 is in 1..32 and 16 % 4 = 0 | `:587` |
| `fs_fpg` | 16 * 90 / 1 = 1440 | `:586` |
| `fs_ncyl` | 7942 / 90 = 88, remainder, so 89 | `:592-593` |
| `fs_ncg` | 89 / 16 = 5, remainder, so 6 | `:625-626` |
| `fs_ipg` | 576 | `:629-635` |
| Last group | 7942 - 5 * 1440 = 742 fragments, more than its 224 metadata fragments, so it is kept | `:638-645` |
| Output file size | (90 + 7942) * 1024 = 8,224,768 bytes | `:727-728` |

## Relation to nd500-mkproto

`nd500-mkfs` only makes the empty file system. [nd500-mkproto](ND500-MKPROTO.md)
(`src/nd500-mkproto/nd500-mkproto.c`) then opens the same image in place and
adds directories, files and device nodes from a prototype file. It expects
the partition at sector 90, as `nd500-mkfs` writes it
(`src/nd500-mkproto/nd500-mkproto.c:15-17`):

```bash
bin/nd500-mkfs di0a 7942 18 5 8192 1024 16 10 60 2048 nroot.img
bin/nd500-mkproto nroot.img root.proto
```

## Differences from the original NDIX mkfs

Only what the source shows:

- Writes a host file, not a disk device; `special` is ignored
  (`nd500-mkfs.c:705`, `nd500-mkfs.c:733`).
- Puts the partition at sector 90 inside the output file, with zeros in front
  (`nd500-mkfs.c:726-731`).
- Uses a fixed timestamp (1231164274) instead of the current time, so the
  output matches a reference image byte for byte (`nd500-mkfs.c:717-721`). The
  reference image `rootfs.img` and the script `mkndixfs.py` named in the
  comments (`nd500-mkfs.c:16`, `nd500-mkfs.c:64`) are not in this repository.
- Runs on a little-endian host and writes big-endian fields through explicit
  serialization (`nd500-mkfs.c:6-12`).
- The free-map helpers handle only `fs_frag == 8` (`nd500-mkfs.c:169-172`).

The original `mkfs.c` source is not in this repository, so other differences
(for example which arguments were optional there) are not verified.

## See also

- [ND500-MKPROTO.md](ND500-MKPROTO.md) - populate the image
- [ND500-LD.md](ND500-LD.md) - linker
