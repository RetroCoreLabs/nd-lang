# nd500-mkproto - Populate an NDIX File-System Image

**Source:** `src/nd500-mkproto/nd500-mkproto.c`
**Binary:** `bin/nd500-mkproto` (the Makefile copies it there, `src/nd500-mkproto/Makefile:11-13`)
**Origin:** port of the NDIX `mkproto` ("baseline/etc/mkproto.c 3.1 87/12/15", `nd500-mkproto.c:2`)

`nd500-mkproto` fills an ND-500 4.3BSD FFS image that `nd500-mkfs` has already
created. Following a proto file, it creates directories, copies host files in
as regular files, and creates character and block special files
(`nd500-mkproto.c:4-6`). It changes the image in place.

## Synopsis

```
nd500-mkproto <image> <protofile>
```

Any other number of arguments prints `usage: <prog> <image> <protofile>` and
exits with status 1 (`nd500-mkproto.c:625-628`). There are no options.

## Arguments

| Argument | Meaning | Source |
|---|---|---|
| `<image>` | Raw disk image written by `nd500-mkfs`. Opened read-write; must exist and be non-empty | `nd500-mkproto.c:631-634` |
| `<protofile>` | Text file describing the tree to create (format below) | `nd500-mkproto.c:660-661` |

The file system inside the image starts at sector `BLKZERO` = 90 of 1024 bytes,
that is at byte 92160 of the image file (`nd500-mkproto.c:41`, `:72`, `:640`).
Every block access is offset by that amount (`nd500-mkproto.c:144-159`).
`nd500-mkfs` uses the same `BLKZERO` (`src/nd500-mkfs/nd500-mkfs.c:70`).

## The proto file format

### Tokens

The file is read as a stream of tokens by `getstr()` (`nd500-mkproto.c:276-294`):

- Space, tab and newline separate tokens. Line breaks and indentation carry no
  meaning; indentation is only for the reader.
- A token ends at space, tab, newline, a NUL byte or end of file.
- If the first character of a token is `:`, the rest of that line is a comment
  and is skipped (`nd500-mkproto.c:284-286`). A `:` inside a token is an
  ordinary character.
- Carriage return is not a separator, so a file with CRLF line ends puts `\r`
  into the last token of each line.
- The token buffer is `BUFSIZ` bytes and its length is not checked
  (`nd500-mkproto.c:121`, `:289-292`).
- End of file where a token is expected is fatal: `Unexpected EOF`, exit 1
  (`nd500-mkproto.c:283`).
- A comment on the last line with no newline after it makes the loop at
  `nd500-mkproto.c:285` wait for a `\n` that never comes, so the program does not
  terminate. End the file with a newline.

Numbers (`getnum()`, `nd500-mkproto.c:296-311`) are decimal: only the digits
`0`-`9`. Any other character gives `<token>: bad number`, counts as an error and
the value becomes 0.

### No header lines

The first token of the file is the mode of the root directory
(`main()` calls `descend(NULL)` straight after opening the file,
`nd500-mkproto.c:660-663`). The port reads no boot-program line and no size or
inode-count line. Sizes come from the super-block that `nd500-mkfs` wrote
(`read_superblock()`, `nd500-mkproto.c:577-618`).

### One entry

Every entry, including the root, is parsed by `descend()`
(`nd500-mkproto.c:481-574`):

```
<mode> <uid> <gid> <content>
```

**`<mode>`** is one token of at least 6 characters (`nd500-mkproto.c:491-503`):

| Position | Allowed | Meaning | Source |
|---|---|---|---|
| 1 | `-` `b` `c` `d` | regular file, block special, character special, directory | `:492` |
| 2 | `-` `u` | `u` sets set-user-id (04000) | `:493` |
| 3 | `-` `g` | `g` sets set-group-id (02000) | `:494` |
| 4-6 | `0`-`7` each | owner, group, other permission digits | `:495-503` |

Examples: `d--755` (directory, 755), `---644` (regular file, 644),
`-u-755` (set-user-id program), `c--666` (character device), `b--640`
(block device). Characters after the sixth are ignored. A wrong character in
position 1-3 prints `<c>/<token>: bad mode`; a wrong digit prints
`<c>/<token>: bad octal mode digit` and uses 0 (`nd500-mkproto.c:313-323`,
`:497-501`). A bad type character in position 1 leaves no file type in the mode,
and the inode write then stops the program with `bad mode <octal>`, exit 1
(`nd500-mkproto.c:434-436`).

There is no type for symbolic links or hard links.

**`<uid>` `<gid>`** are two decimal numbers, stored as 16-bit values
(`nd500-mkproto.c:504-505`).

**`<content>`** depends on the type (`nd500-mkproto.c:530-572`):

| Type | Content | Source |
|---|---|---|
| `-` regular | One token: the host path of the file to copy in | `:531-544` |
| `b`, `c` special | Two decimal numbers: major, minor | `:546-552` |
| `d` directory | Zero or more `<name> <entry>` pairs, then the token `$` | `:554-571` |

### Directories and nesting

Inside a directory the parser loops (`nd500-mkproto.c:561-566`):

1. Read a token. If it is exactly `$`, the directory is finished.
2. Otherwise the token is the name of a new directory entry, and the next
   tokens are a complete entry (`<mode> <uid> <gid> <content>`), parsed by a
   recursive call to `descend()`.

A subdirectory entry therefore contains its own list closed by its own `$`,
nested to any depth. Each `d` entry needs exactly one `$`, the root included.
A missing `$` runs into end of file and is fatal (`Unexpected EOF`).

Names are used as written: no check for `/`, for length against `MAXNAMLEN`
(defined but unused, `nd500-mkproto.c:58`) or for duplicates. A file cannot be
named `$`, and a name cannot start with `:` (it would start a comment).

### The root entry

The first entry describes the root directory, which `nd500-mkfs` already
created. For it (`nd500-mkproto.c:513-528`, `:555-570`):

- The mode, uid and gid from the proto file replace those of the existing root
  inode (inode 2).
- The link count, size and first data block are taken from the existing root
  inode, and new entries are appended to its existing directory block.
- `.` and `..` are not added (they are already there).
- The code does not check that the root entry has type `d` (not verified what
  happens otherwise).

### Host file paths

The content token of a regular file is passed unchanged to `open(token, 0)`
(read only, `nd500-mkproto.c:533`). A relative path is therefore resolved
against the current directory of the `nd500-mkproto` process, not against the
directory of the proto file. Absolute paths work as they are. Paths cannot
contain spaces or tabs (they end the token).

If the file cannot be opened, `<path>: cannot open` is printed, the error is
counted, and the entry is still created as an empty file
(`nd500-mkproto.c:534-538`, then `iput()` at `:573`).

### Example

```
: root directory - replaces mode/owner of inode 2
d--755 0 0
    etc d--755 0 0
        passwd ---644 0 0 stage/etc/passwd
        rc     ---755 0 0 stage/etc/rc
    $
    bin d--755 0 0
        sh  ---755 0 0 stage/bin/sh
        su  -u-755 0 0 stage/bin/su
    $
    dev d--755 0 0
        console c--622 0 0 0 0
        di0a    b--640 0 0 1 0
    $
    tmp d--777 0 0
    $
$
```

The comment line starts with `:`. The file paths are relative to the directory
`nd500-mkproto` is started from. The device numbers are only an illustration
(not verified against the NDIX kernel's device tables). No proto file is kept
in this repository.

## What it writes

The whole image is read into memory at start and written back in one piece at
the end (`nd500-mkproto.c:630-639`, `:688-690`). A fatal error (any `exit(1)`)
therefore leaves the image file unchanged.

### Byte order

All on-disk fields are written big-endian with explicit offsets through
`put32()`/`put16()` (`nd500-mkproto.c:8-13`, `:75-92`).

### Inodes

- Inode numbers are handed out in proto-file order, depth first, starting at
  11: the counter starts at 10 and is incremented before use
  (`nd500-mkproto.c:119`, `:370`). Inodes 3 to 10 are not touched.
- The counter is not read from the image and `ialloc()` does not check whether an
  inode is already in use (`nd500-mkproto.c:364-385`). Running `nd500-mkproto`
  twice on the same image reuses inode 11 onward.
- An inode number of `fs_ipg * fs_ncg` or above is fatal:
  `inode value out of range` (`nd500-mkproto.c:381-384`).
- The on-disk inode is 128 bytes (`nd500-mkproto.c:59`, `:245-262`):

| Offset | Size | Field |
|---|---|---|
| 0 | 2 | mode |
| 2 | 2 | link count |
| 4 | 2 | uid |
| 6 | 2 | gid |
| 8 | 4 | size (bytes 12-15 written as 0) |
| 16, 24, 32 | 4 each | access, modify, change time (following 4 bytes 0) |
| 40 | 12 x 4 | direct block numbers; for `b`/`c` the first one holds the device number |
| 88 | 3 x 4 | indirect block numbers (only the first is ever used) |
| 100 | 4 | 0 |
| 104 | 4 | block count |

- All three times are set to the host's `time()` when the inode is written
  (`nd500-mkproto.c:409-411`).
- The device number is `(major & 0377) << 8 | (minor & 0377)`
  (`nd500-mkproto.c:548-551`).
- The block count is in 1024-byte units (`btodb_()` shifts by `DEV_BSHIFT` = 10,
  `nd500-mkproto.c:42`, `:130`).
- New directories get link count 2, and the parent's link count goes up by one
  (`nd500-mkproto.c:509`, `:556-557`). Other files get link count 1.

### Directories

- Entry layout (`nd500-mkproto.c:447-478`): inode number (4 bytes), record
  length (2), name length (2), name with a terminating NUL, padded; the entry
  size is `8 + ((namlen + 1 + 3) & ~3)` (`nd500-mkproto.c:265`).
- A new directory starts with `.` and `..`, then the entries in proto order.
  When an entry does not fit in the current 1024-byte chunk (`DIRBLKSIZ`), it
  starts the next one with record length 1024 (`nd500-mkproto.c:469-475`).
- The directory size is set to the end of the last entry
  (`nd500-mkproto.c:477`).
- Each directory is limited to one file-system block: an entry past `fs_bsize`
  is fatal, `directory too large` (`nd500-mkproto.c:471`). The directory block
  is written once, after all its entries (`nd500-mkproto.c:567-570`).

### Data blocks

- A regular file is read in `fs_bsize` pieces; each piece gets one newly
  allocated block (`nd500-mkproto.c:539-542`, `:388-400`).
- `alloc()` takes the first fully free block, searching the cylinder groups in
  order from where the last search stopped (`nd500-mkproto.c:326-361`). When the
  last piece of a file (or a directory) needs less than a full block, the unused
  fragments of that block are marked free again (`nd500-mkproto.c:350-357`).
- The first 12 blocks go into the direct block numbers. With more, one single
  indirect block is allocated for the rest (`nd500-mkproto.c:415-429`). Double
  and triple indirect blocks are not used.
- Size limit: after the `fs_nindir`-th block the program prints
  `indirect block full`, counts an error and starts overwriting its block list
  from the beginning (`nd500-mkproto.c:393-398`). A file can therefore hold at
  most `fs_nindir - 1` blocks, that is `(fs_nindir - 1) * fs_bsize` bytes.
  `fs_nindir` and `fs_bsize` come from the super-block written by `nd500-mkfs`.
- Cylinder-group free counts, block totals, rotational position counts and the
  inode-used bitmap are updated as blocks and inodes are taken
  (`nd500-mkproto.c:346-358`, `:375-379`).

### Super-block and summary

At the end the free-space totals (`cs_ndir`, `cs_nbfree`, `cs_nifree`,
`cs_nffree`, super-block offsets 192-207) are written into the primary
super-block at `SBLOCK` (block 8), and the per-cylinder-group summary area at
`fs_csaddr` is rewritten (`nd500-mkproto.c:665-684`). No other super-block
field is changed, and the backup super-block copies are not written.

### Assumptions the code does not check

- `fs_frag` must be 8: the free-block test compares one bitmap byte with
  `0xff` (`nd500-mkproto.c:161-163`).
- `fs_bsize` must be at most 8192 and `fs_nindir` at most 2048 (buffer sizes
  `MAXBSIZE`, `nd500-mkproto.c:43`, `:487-488`).
- The summary area must be at most 16384 bytes (`nd500-mkproto.c:648`).
- The super-block magic must be `0x011954` at super-block offset 1372; otherwise
  `bad super-block magic ... - not an nd500-mkfs image?`, exit 1
  (`nd500-mkproto.c:49`, `:60`, `:580-585`).

## Output and exit status

`nd500-mkproto` prints nothing on success. Messages go to standard error.

| Exit status | When |
|---|---|
| 0 | No errors |
| 1 | Usage error, image or proto file cannot be opened, image empty, out of memory, read or write of the image failed (`nd500-mkproto.c:625-661`, `:690`) |
| 1 | Fatal errors, image left unchanged: `Unexpected EOF`, `bad super-block magic`, `wtfs out of range`, `rdfs out of range`, `cg <n>: bad magic` (inode allocation), `inode value out of range`, `bad mode <octal>`, `directory too large` |
| number of errors | Non-fatal errors, image IS written: `bad number`, `bad mode`, `bad octal mode digit`, `cannot open`, `indirect block full` (`nd500-mkproto.c:694`) |

The exit status seen by the shell is the error count modulo 256.

Out of space is not counted. When `alloc()` prints `ran out of space`,
`can't find block in cyl <n>` or `cg <n>: bad magic`, it returns block 0
(`nd500-mkproto.c:336-344`), and the caller writes the data to block 0 of the
file system (`nd500-mkproto.c:390-391`). The exit status can then still be 0.
Check standard error for these messages.

## Relation to nd500-mkfs

`nd500-mkfs` creates the empty file system (super-block, cylinder groups, root
directory) inside a raw image; `nd500-mkproto` then fills it. The usual order is:

```bash
bin/nd500-mkfs <special> <fssize> <nsect> <ntrak> <bsize> <fsize> <cpg> <minfree> <rps> <nbpi> root.img
bin/nd500-mkproto root.img root.proto
```

(`nd500-mkfs` usage from `src/nd500-mkfs/nd500-mkfs.c:18`.) See
[ND500-MKFS.md](ND500-MKFS.md) for its arguments.

## Differences from the original NDIX mkproto

Visible in the source:

- It works on an image file, not a disk device, and adds the `BLKZERO`
  offset of 90 sectors to every block (`nd500-mkproto.c:15-17`).
- It runs on a little-endian host and writes every on-disk field explicitly
  big-endian; host structs are never written to disk (`nd500-mkproto.c:8-13`).
- The whole image is held in memory and written back once at the end
  (`nd500-mkproto.c:630-639`, `:688-690`).

The tokenizer and the proto format are described as matching the original
(`nd500-mkproto.c:21`, `:275`). Other differences are not verified: the
original source is not in this repository.

## See also

- [ND500-MKFS.md](ND500-MKFS.md) - creates the empty file-system image
- [ND500-LD.md](ND500-LD.md) - linker that builds the programs copied into the image
