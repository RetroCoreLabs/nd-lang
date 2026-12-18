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

## 3. Who owns what

**sintranx owns the drives** (Ronny's order: mount first, then ENTER):

- a mount table: FLOPPY-DISC-1 unit 0 and unit 1, each empty or holding one image file; any number of hard
  discs, each an image file with its kind: SMD (device DISC-xxMB-n) or SCSI (DISC-SCSI-m, unit 0 - the
  SCSI page section 6: this pack refuses unit 1);
- the table is read from the root's settings at start, and a sintranx command (an operator action, not a
  SINTRAN command) puts another image in a floppy unit while it runs, as the operator does for the UE
  installer's three floppies;
- reading the images, with norskdata-ndfs, which sintranx carries as a new external (the host does file I/O;
  ndmonlib asks the host).

**ndmonlib owns the SINTRAN side**: the command text, its questions and errors, the DIR INDEX numbers, the
LIST-DIRECTORIES-ENTERED lines, and the `(DIR:USER)` resolution in every file call. New, added at the end of the
existing host entry (nothing removed): `enter_dir(ctx, name, device, unit, out)` - the host checks the device
and unit against its mount table and answers with one of the measured errors - and `release_dir(ctx, index)`.
`MonDirectoryInfo` gets the host folder the directory's users are in (`host_root`); empty means the main root.

## 4. How the files of an image are reached

Two ways; the first is the one being built unless the owner says otherwise.

- **(a) The host unpacks at ENTER (being built).** At ENTER-DIRECTORY sintranx copies the image's users and files
  into a private folder in the root (`SINTRANX/mounts/<directory>/<USER>/`) with norskdata-ndfs, and gives that
  folder as `host_root`. The file layer stays as it is: `mon_translate_path` puts `(DIR:USER)` under that
  folder. At RELEASE-DIRECTORY (and when the floppy is changed) the files that were written go back into the
  image with `ndfs_write_file`. Cost: a write reaches the image only at release, so a crash loses it; a large
  disc takes time to unpack (not measured).
- **(b) A file layer that reads the image itself.** Every open in the file table goes through norskdata-ndfs
  for a directory on an image. Writes land in the image at once, but about 25 call sites change.

## 5. Build order (each piece test-first, root repository first, then the pins)

1. ndmonlib: `host_root` in `MonDirectoryInfo`; `mon_translate_path` resolves `(DIR:USER)` through
   `mon_directory_find` and uses the directory's folder; a directory not entered is refused.
2. ndmonlib: `enter_dir` / `release_dir` in the host entry; ENTER-DIRECTORY and RELEASE-DIRECTORY of an entered
   directory with the lines and errors of section 2; LIST-DIRECTORIES-ENTERED from the list.
3. sintranx: the mount table, norskdata-ndfs, the host entries, the floppy-change command.
4. The UE installer from its three floppies, as the end-to-end check.
