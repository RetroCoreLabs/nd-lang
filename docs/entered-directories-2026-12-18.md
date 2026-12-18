# Entered directories in sintranx and ndmonlib (design, 2026-12-18)

Ronny, 2026-12-18: "ENTER-DIRECTORY comes AFTER the HDD or floppy has been mounted in sintranx. We can have 2
floppies, FLOPPY-DISC-1 unit 0 and 1, and 'unlimited' HDD mounts."

## 1. What is there today (read in the code, 2026-12-18)

- ndmonlib's file layer reaches every file through a host path: `mon_translate_path` (src/support/mon_path.c)
  turns `(USER)NAME:TYPE` into `<root>/<USER>/<NAME>.<TYPE>`, and about 25 call sites in the file table, the
  command line and the handlers open that path. `(DIR:USER)` is accepted, but the directory part is dropped.
- ndmonlib has the list of entered directories as a host entry (`MonDirectoryHost.dir_count`, `dir_entry`,
  include/ndmon/mon_host_files.h) and the name matching (`mon_directory_find`: whole or short name, 026B
  DIRECTORY NOT ENTERED, 027B AMBIGUOUS DIRECTORY NAME). The built-in list has one directory, PACK-ONE.
- sintranx sets no directory entry of its own, so it uses the built-in: one directory, PACK-ONE.
- RELEASE-DIRECTORY is built for the measured cases (the main directory: FILES OPEN ON THIS DIRECTORY; a name
  not entered: DIRECTORY NOT ENTERED). ENTER-DIRECTORY is not built.
- COPY-FILE accepts `(PACK-ONE:USER)` or `(:USER)` and answers any other directory DIRECTORY NOT ENTERED.
- norskdata-ndfs (the C library `ndfs-c`: `ndfs_open_file`, `ndfs_list_directory`, `ndfs_read_file`,
  `ndfs_write_file`, `ndfs_delete_file`, `ndfs_rename`) is not an external of ndmonlib or sintranx today.

## 2. What real SINTRAN does (lane 2, measured)

| Typed | Lane 2 printed | Where |
|---|---|---|
| `ENTER-DIRECTORY ,FLOPPY-DISC-1,0` (floppy 210518C03-SW-01D in unit 0) | nothing; listed as `DIR INDEX 40 : FLOPPY-DISC-1 UNIT 0 : 210518C03-SW-01D` | core-round29 section 4 |
| `ENTER-DIRECTORY FLOPPY-1,FLOPPY-DISC-1,0` | `DIRECTORY NOT ON SPECIFIED UNIT` | same |
| `ENTER-DIRECTORY ,FLOPPY-DISC-1,7` | `NO SUCH LOGICAL UNIT` | same |
| `ENTER-DIRECTORY ,NO-SUCH-DEVICE,0` | `NO SUCH DEVICE NAME` | same |
| `RELEASE-DIRECTORY 210518C03-SW-01D` | nothing; gone from the list | same |
| `LIST-FILES (210518C03-SW-01D:FLOPPY-USER),TERMINAL` | the floppy's 17 files | same, FLE2 |
| `ENTER-DIRECTORY SCSI-PACK,DISC-SCSI-1,0` | nothing; `DIR INDEX 1 : DISC-SCSI-1 UNIT 0 ** 125 MB ** : SCSI-PACK` | scsi-disc-answers sections 1 and 6 |
| `ENTER-DIRECTORY NOPACK DISC-75MB-1 0` (a unit already in use) | `UNIT OCCUPIED` | initial-command-fails-lane2 |
| a SCSI disc whose control record is wrong | `TRANSFER ERROR` (and the DIR INDEX is used up) | scsi-disc-answers section 6 |

Not measured: why the floppy got DIR INDEX 40; ENTER-DIRECTORY of floppy unit 1; an HDD of the SMD kind other
than the system pack; what a program sees when its floppy is changed while it runs.

## 3. Who owns what (Ronny's design, 2026-12-18)

Ronny: "Read the image directly. We have the ndfs C library, probably mounted as a virtual file system in
sintranx, so the file browser and more see it. ENTER-DIRECTORY just makes it available inside the 100 and 500
CPUs."

**sintranx owns the drives and the files on them:**

- a mount table: FLOPPY-DISC-1 unit 0 and unit 1, each empty or holding one image file; any number of hard
  discs, each an image file with its kind: SMD (device DISC-xxMB-n) or SCSI (DISC-SCSI-m, unit 0 - the SCSI
  page section 6: this pack refuses unit 1);
- a mounted image is a virtual file system in sintranx, backed by norskdata-ndfs, read and written in place (no
  unpacking). sintranx's own file browser and tools see it as soon as it is mounted;
- the table is read from the root's settings at start, and a sintranx command (an operator action, not a SINTRAN
  command) puts another image in a floppy unit while it runs, as the operator does for the UE installer's three
  floppies. sintranx has no virtual file system yet (its PLAN.md and analysis-cosmos-xmsg-placement.md name one
  as the kernel's; checked 2026-12-18: no code).

**ENTER-DIRECTORY only makes a mounted disc visible to SINTRAN programs** (on the ND-100 and the ND-500).

**ndmonlib owns the SINTRAN side**: the command text, its questions and errors, the DIR INDEX numbers, the
LIST-DIRECTORIES-ENTERED lines, and the `(DIR:USER)` resolution in every file call (built: ndmonlib 4b7732e).
ndmonlib opens, reads and writes every SINTRAN file through the host file interface that sintranx serves: a local
folder for the main root, an ndfs image for each entered directory. This is step 3 of ndmonlib's
`docs/plan-host-services.md` ("the bytes of open files through the entry"), which says the same: no ndfs code
inside ndmonlib. The built-in interface (nd100x and nd500x shell mode) stays the local folder, as today.

## 4. The host file interface (added to `MonDirectoryHost`; nothing removed)

Already there (`mon_host_files.h`): `stat`, `list`, `make_dir`, `remove_dir`, `remove`, `rename`, `dir_count`,
`dir_entry`. Added at the end:

- an open-file handle in place of `FILE*`: `open(ctx, path, mode, &handle)`, `read`, `write`, `seek`, `tell`,
  `size`, `truncate`, `flush`, `close`. The built-in does what `mon_host_open` does now (no device opened, never
  waits);
- `enter_dir(ctx, name, device, unit, out)` - the host checks the device and unit against its mount table and
  answers with one of the measured errors of section 2 - and `release_dir(ctx, index)`;
- `MonDirectoryInfo.host_root` (built in 4b7732e) is the path prefix the host knows the directory by: a folder for
  the main root, a mount name for an image. The path string `mon_translate_path` makes stays the one key ndmonlib
  hands the host for every call.

norskdata-ndfs reads and writes a file only whole today (`ndfs_read_file`, `ndfs_write_file`). SINTRAN reads and
writes at any byte and grows files, so ndfs-c needs an open-file API of its own first: open, read and write at an
offset through the file's page pointers, size, set size, close (root repository first). Only the C library gets
these calls for now: they do not change the disc format, so norskdata-ndfs's rule (the C, Python and TypeScript
libraries kept in step on on-disk behaviour) does not ask for ports. The Python and TypeScript copies are not done.

sintranx's virtual file system is built by the same lane as the rest of this feature; the core lane only moves the
pins.

### 4.1 The file calls in ndmonlib and how each goes through the interface

Counted in ndmonlib at 4b7732e (grep for the host calls, then each site read for what it does):

| Where | What it does on the host today | Through the interface |
|---|---|---|
| `mon_path.c` `mon_host_open` (1 place) | open a path, refuse devices | the built-in's `open`; callers get a handle |
| `mon_file_table.c` `mon_host_open` (16 places: open for MON 50B, scans, copy, delete check, scratch file, `CREATE-FILE` contents) | open | `open` |
| `mon_file_table.c` bytes of open files (57 uses of `entry->host_file`; 78 `fread`/`fwrite`/`fseek`/`ftell`/`fflush`/`fclose`) | read, write, seek of open files | `read`, `write`, `seek`, `tell`, `flush`, `close` |
| `mon_file_table.c` `ftruncate` at close (line ~222) | set the size to BYTES IN FILE | `truncate` |
| `mon_file_table.c` same-file test by device and inode (~129), `stat` for size (~5409) | stat | `stat` (same file: the host answers by path) |
| `mon_file_table.c` `host_mkdir_private` (~1032), exclusive create (`open O_EXCL` ~964, `CreateFileA` ~953) | private folder, create only when absent | `make_dir`; `open` with a create-new mode |
| handlers that hold `host_file`: 1B, 2B, 24B, 62B, 74B, 117B, 120B, 144B, 327B, 412B, 416B, 503B, 504B (13 files) | read, write, seek, size of an open file | the same handle calls |
| `mon_xat.c` side file (temp file, `rename`, `stat`, `open O_EXCL`) | write the dates file next to the file | `open`, `write`, `rename`, `stat` |
| `mon_parity.c` (2 opens, 1 stat) | parity copy and check | `open`, `stat` |
| `mon_segments.c`, `mon_rt.c` (1 `fopen` each, writing a file) | write a segment file | `open` |
| `mon_terminal_types.c` (open, `opendir`) | read its own data folder | stays on the host folder: not a SINTRAN directory |
| 256B, 257B, `mon_command.c` (one `access` each) | does the file exist | `stat` |
| `mon_binary.c`, `mon_dump.c` (one `stat` each) | size of a host file | `stat` where the path is a SINTRAN file; host-only tools stay |

## 5. Build order (each piece test-first, root repository first, then the pins)

Done: ndmonlib 4b7732e, `(DIR:USER)` through the entered list, `host_root`; norskdata-ndfs e9f0188 (read at any
byte) and the write calls after it (`ndfs_file_pwrite`, `ndfs_file_set_size`); ndmonlib 9daf12b, the byte calls
in `MonDirectoryHost` (`open`, `pread`, `pwrite`, `size`, `truncate`, `flush`, `close`) with the folder built-in.
Not built in ndfs-c, refused by name: an indexed file growing past page 511 (to sub-indexed; not measured on
SINTRAN); what happens to the pages past a smaller size (not measured).

1. norskdata-ndfs (`ndfs-c`): an open-file API - open, read and write at an offset, size, set size, close - with
   tests on a made image.
2. ndmonlib: the handle calls in `MonDirectoryHost` with the folder built-in; `mon_file_table.c` and the 13
   handlers moved from `FILE*` to the handle, a few sites at a time, the whole suite green after each.
3. ndmonlib: the rest of section 4.1.
4. ndmonlib: `enter_dir` / `release_dir`; ENTER-DIRECTORY and RELEASE-DIRECTORY of an entered directory with the
   lines and errors of section 2; LIST-DIRECTORIES-ENTERED from the list.
5. sintranx: norskdata-ndfs as an external, the mount table and its virtual file system, the interface served
   from it, the floppy-change command. Pins moved by the core lane.
6. The UE installer from its three floppies, as the end-to-end check.
