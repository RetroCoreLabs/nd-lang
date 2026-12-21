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

### 6.1 What the UE installer does after USER-STATISTICS (lane B, 2026-12-21)

Why: sintranx (ndmonlib 849d13d) stops the installer at its first USER-STATISTICS with two directories
entered. This list says which commands come after it, so they can be built before the next run.

How it was measured:
- **Lane 2:** nd100x's own `tools/installs/user-environment-c02/install.py` was run on a private copy of the
  lane-2 pack ND5000.IMG, with the machine at `fpp = 48` (the script's INI says 32; it was changed in memory
  for the run only, not in nd100x). The three C02 floppies were checked by md5.
- **Result:** the install ended with `** The User Environment version C02 installation is complete. **`. UE's
  log-in screen came up after a second boot. The script's checks passed, and the copy was deleted after.
- **What the screen does not show:** the installer is an XCOM command file, `UE-INSTAL-EN-C02:COM` on
  210518C02-EN-01D. Its `^@` commands are carried out WITHOUT being shown on the screen. So the screen only
  shows which branch lane 2 took. The commands on that branch are READ IN THE COMMAND FILE (2262 lines,
  taken off the floppy with ndtool), not seen on the screen. "Line" below means a line of that file.

The branch lane 2 took (seen on the screen):
- USER-ENVIRONMENT did not exist, so `@CREATE-USER USER-ENVIRONMENT` ran (printed).
- RETURN was given at "type the name of the directory".
- The first USER-STATISTICS ran. Then `USER 9 : PACK-ONE:USER-ENVIRONMENT ... 0 PAGES USED OUT OF 0 PAGES`
  was printed, and the hint `@GIVE-USER-SPACE PACK-ONE:USER-ENVIRONMENT 1230` was typed by the operator.
- The three floppies were copied, the program files were patched and dumped, and UE was enabled.

The commands, in the order of the command file, from the point where sintranx stops (`P` = a parameter of
the routine):

| Step | Command (as written in the command file) | Line | On the lane-2 screen |
|---|---|---|---|
| CE1 | `USER-STATISTICS USER-ENVIRONMENT,<TEMPFILE>`; the file is read for `USER` and `USED OUT OF ` (finds `dir:user`) | 495 | no (sintranx stops here) |
| CE3 | `_PAGES_LEFT(UEUSER)` with UEUSER = `PACK-ONE:USER-ENVIRONMENT`; needs 890 + 240 (menu editor) + 100 (library) = 1230 | 677 | "requires approx. 1230 pages" |
| CE3_1 | `USER-STATISTICS PACK-ONE:USER-ENVIRONMENT,,,` to the terminal | 690 | yes, the USER 9 block |
| CE3_1 | the operator's `@GIVE-USER-SPACE PACK-ONE:USER-ENVIRONMENT 1230`, then `_PAGES_LEFT` again | 694 | yes |
| CE4-CE5_3 | `OPENR` of `UE-ERMSG-EN-C00:ERR`, `UE-RENAME-A:PROG`, `DDBTABLES-E07:VTM` on SYSTEM; `_PAGES_LEFT`, `_FILES_LEFT` of SYSTEM | 705-739 | no |
| CE5_4 | `ENTER 'USER-ENVIRONMENT'`, `HOLD 1,1`, then into the mode file: `CREATE-FRIEND SYSTEM`, `SET-FRIEND-ACCESS SYSTEM RWAD`, `CREATE-FRIEND RT`, `SET-FRIEND-ACCESS RT RWAD`, `SET-DEFAULT-FILE-ACCESS,N,RWAD,,`, `CREATE-FILE` of UE-LOG-FILE, UE-USER-PROFILE, BE-USER-PROFILE, UE-TERM-PROFILE, BE-TERM-PROFILE (:DATA 0), `SET-FILE-ACCESS` of three of them; run by `EXECUTE` (`DISABLE-ESCAPE,,,,` then the mode file) | 752-772 | no |
| CE5_4 | `ENTER 'SYSTEM'`, `DELETE-FRIEND USER-ENVIRONMENT`; `ENTER 'SCRATCH'`, `CREATE-FRIEND USER-ENVIRONMENT`, `SET-FRIEND-ACCESS USER-ENVIRONMENT RWACD`, `SET-DEFAULT-FILE-ACCESS,,RWACD,,` | 773-781 | no |
| COPY_DISCETTES | `LIST-DIRECTORIES-ENTERED,,<TEMPFILE>`, read for `210518C02-EN` | 793 | no |
| FIND_DIR (every enter and release) | `LIST-DIRECTORIES <dir>,<TEMPFILE>`, read for `FLOPPY-DISC-1 UNIT 0` | 1871 | no |
| COPYFILE, each file | `_FULLFILENAME('(<dir>:FLOPPY-USER)<file>')`, then COPY_NEW_FILE: delete old revisions, `CREATE-FILE <dest>,0`, `SET-FILE-ACCESS <dest>,R,R,RWACD`, `COPY-FILE <dest>,<source>`, `FILE-STATISTICS <source>,<TEMPFILE>` | 1245, 1925- | the "-- Copying from ... OK." lines |
| GET_DEF_DIR (inside COPY_NEW_FILE) | `USER-STATISTICS,<_USER>,<TEMPFILE>`, the file read for `USER`, `dir:user` and `OUT OF ... PAGES`; then GIVE_USER_SPACE if needed (`GIVE-USER-SPACE <dir>:<user> <n>`, errors 44 and 112 handled) | 1896, 2215 | no |
| RELEASE_DIR | `RELEASE-DIRECTORY <dir>` | 1830 | "Directory ... released." |
| ENTER_DIRECTORY | `ENTER-DIRECTORY <dir>,FLOPPY-DISC-1,0` (completion codes 28, 32, 121, 132 handled) | 1799 | "Directory ... is entered." |
| COPY_V_FILE | `SET-FILE-ACCESS`/`DELETE-FILE` of an older revision on SYSTEM; `COPY-FILE`; `RENAME-FILE`, `SET-FILE-ACCESS <file>,R,,,` | 887-990 | "is not copied (a more recent revision present)" |
| C_L_1_2 | `CREATE-FILE BE-ACTIV-EN-C:RPRT 10`, `COPY-FILE`, `DELETE-FILE`, `RENAME-FILE`, `SET-FILE-ACCESS ...,RC,RWACD,RWACD` | 1008-1012 | no |
| PATCH_SERVER | into the mode file: `PLACE-PROGRAM (USER-ENVIRONMENT)UE-PSERVER-C:PROG`, `LOOK-AT ALT-MEMORY` with `1/...` to `6/...` and `.`, `DUMP ... 0 0`; the same for UE-FUNC-C (50002), UE-LOGIN-C (13562), UE-RUN-C (077056) | 1260-1292 | no |
| DUMP_CONF | `()UE-PMAN-MAIN-C ;(USER-ENVIRONMENT)UE-PMAN-EN-C,UE-PMAN-MAIN-C` and the same for UE-FUNC-C, UE-LOGIN-C, UE-RUN-C; `DELETE-USERS-FILES ... N` | 1297- | "The English UE files are loaded into the programs and then deleted." |
| MAKE_DUMP, MAKE_ENABLE | `DELETE-USERS-FILES (USER-ENVIRONMENT)UE-LOAD:MODE N`, the file written with `OPENW`; the same for UE-ENABLE:MODE | 1331-1458 | the two "-- The MODE file ..." blocks |
| DO_IT | `MODE (USER-ENVIRONMENT)UE-LOAD:MODE,,,`, `SET-ERROR-DEVICE <terminal>`, `LIST-RTOPEN-FILES <TEMPFILE>` and `RTCLOSE-FILE`, `UE-FUNC-C START`, `MODE (USER-ENVIRONMENT)UE-ENABLE:MODE,,,` | 1459- | "UE P.server is started", "USER-BREAK TERMINATION DISABLED" |
| MAIN0 | `DELETE-FILE UE-INSTALL:PROG`, `ENTER 'USER-ENVIRONMENT'`, `DELETE-USERS-FILES UE-INSTALL:SAVE N` and `:MODE N`, `ENTER 'SYSTEM'`; at the end `DELETE-FILE UE-TEMP:SYMB` | 57-127 | the closing texts |

What this means for sintranx (read, not run in sintranx yet):
- **USER-STATISTICS comes back for every file copied** (GET_DEF_DIR). It names the logged-in user while a
  floppy directory is entered, so it runs with two directories entered. ndmonlib 0580aa8 is meant to answer
  that case; this has not been run yet.
- **After USER-STATISTICS**, these are new to sintranx on this path:
  - `LIST-DIRECTORIES <dir>,<file>` and `LIST-DIRECTORIES-ENTERED,,<file>` (their text is parsed);
  - `FILE-STATISTICS <file>,<file>`;
  - `_FULLFILENAME` of a floppy file;
  - `HOLD`, and `ENTER` of another user (SCRATCH, USER-ENVIRONMENT);
  - friends and `SET-DEFAULT-FILE-ACCESS`;
  - `PLACE-PROGRAM` / `LOOK-AT ALT-MEMORY` / `DUMP` inside a mode file;
  - `SET-ERROR-DEVICE`, `LIST-RTOPEN-FILES`, `RTCLOSE-FILE`;
  - the reentrant dumps of UE-LOAD:MODE.
  The table below says which of them ndmonlib already carries out.

What ndmonlib 0580aa8 has for each command on the path:
- **How it was read:** its command list (`rows[]` in `src/support/mon_command_line.c`; a row's doors say
  whether the command is taken when typed at @, and whether it is taken through 70B from an ND-100
  program). In sintranx's own sources (outside its externals) none of these command names appears, except
  FILE-STATISTICS in a comment of its file window (`src/apps/files.c`), which is not a command. Only the rows and the USER-STATISTICS comment were read, not
  every handler. So "done" means there is a row for that door; which forms stop by name inside the handler
  was not read, except for USER-STATISTICS.
- **Which door each line uses:** in the command file a `^@` line goes through 70B; a plain `@` line is
  written to the mode file UE-TEMP:SYMB and run as a MODE job, which is the typed-at-@ path.

| Command (installer order) | How the installer gives it | At @ (and in a MODE job) | Through 70B (ND-100) |
|---|---|---|---|
| `USER-STATISTICS <user>,<file>` and `USER-STATISTICS <dir>:<user>,,,` | `^@` | missing (no @ row) | partly: DIR:NAME, :NAME, NAME, an empty name, to TERMINAL or a file. Stops: no parameters, another directory, a start of more than one name. Not read: the `,,,` form (empty output unit) |
| `GIVE-USER-SPACE <dir>:<user> <n>` (GIVE_USER_SPACE, and the operator's `@GIVE-USER-SPACE` typed at the installer's question) | `^@` | done (SYSTEM only) | **missing** |
| `HOLD 1,1` | `^@` | done | done |
| `CREATE-FRIEND`, `SET-FRIEND-ACCESS`, `DELETE-FRIEND` | `@` (MODE job) | done | missing (not needed on this path) |
| `SET-DEFAULT-FILE-ACCESS,N,RWAD,,` and `,,RWACD,,` | `@` (MODE job) | **missing** (no row) | **missing** |
| `CREATE-FILE`, `SET-FILE-ACCESS`, `DELETE-FILE`, `COPY-FILE`, `LIST-FILES` | `^@` and `@` | done | done |
| `DISABLE-ESCAPE,,,,` (EXECUTE, before every MODE job; an abbreviation of DISABLE-ESCAPE-FUNCTION) | `^@` | done | done (whether the 70B lookup takes this abbreviation was not read) |
| `MODE <file>` (EXECUTE's `^EXECUTE_MODE`, and `MODE (USER-ENVIRONMENT)UE-LOAD:MODE,,,`) | `@` / XCOM | done | done |
| `ENTER 'SCRATCH'`, `ENTER 'USER-ENVIRONMENT'`, `ENTER 'SYSTEM'` | XCOM `^ENTER` | done (ENTER row) | missing. How XCOM's `^ENTER` reaches SINTRAN was not read |
| `LIST-DIRECTORIES-ENTERED,,<file>` | `^@` | missing (no @ row) | done (with two directories since 0580aa8; not run here) |
| `LIST-DIRECTORIES <dir>,<file>` (FIND_DIR, at every enter and release) | `^@` | **missing** (no row; the name may be an abbreviation of LIST-DIRECTORIES-ENTERED, not checked) | **missing**, same note |
| `ENTER-DIRECTORY <dir>,FLOPPY-DISC-1,0` | `^@` | done | **missing** (the row has the @ door only) |
| `RELEASE-DIRECTORY <dir>` | `^@` | done | done |
| `FILE-STATISTICS <file>,<file>` (COPY_NEW_FILE, every file) | `^@` | **missing** (no row; the name is only in the ND-500 70B name list) | **missing** |
| `USER-STATISTICS,<_USER>,<file>` (GET_DEF_DIR, every file) | `^@` | missing | partly, as in the first row: a bare name with two directories entered is answered since 0580aa8 |
| `RENAME-FILE <a> <b>` (COPY_V_FILE, C_L_1_2) | `^@` | done | **missing** (the row has the @ door only) |
| `LIST-USERS ,<file>` (FIND_NO_USERS, GIVE_USER_SPACE) | `^@` | done | **missing** |
| `CREATE-USER <dir>:<user>` (COPY_NEW_FILE when a user is missing) | `^@` | done | done (the dir:user form not read) |
| `PLACE-PROGRAM`, `LOOK-AT ALT-MEMORY` with `n/value` lines and `.`, `DUMP <file> 0 0` (PATCH_SERVER) | `@` (MODE job) | **missing** (no rows) | not needed |
| `()UE-PMAN-MAIN-C ;(USER-ENVIRONMENT)UE-PMAN-EN-C,UE-PMAN-MAIN-C` and three more (DUMP_CONF: running a program with a `;` argument) | `@` (MODE job) | not a list command (a program call); whether the `;` argument reaches the program was not read | not needed |
| `DELETE-USERS-FILES <names> N` | `^@` | missing (no @ row) | done |
| `SET-ERROR-DEVICE <terminal>` | `^@` | done | done |
| `LIST-RTOPEN-FILES <file>`, `RTCLOSE-FILE <n>` (RTCLOSE_DB) | `^@` | **missing** (no rows) | **missing** |
| `UE-FUNC-C START` (a reentrant program with an argument) | `@` (MODE job) | not a list command; not read | not needed |
| UE-LOAD:MODE itself (reentrant loads and dumps; its lines are written by MAKE_DUMP and not listed here) | `@` | not read | not needed |
