# ND-PLANC.IMG - one pack with both real PLANC tool chains

`ND-PLANC.IMG` is a SINTRAN III disk pack image for the nd100x emulator. It holds what is
needed to compile and link PLANC programs with the real Norsk Data tools for **both** machines:

- ND-100: PLANC-100 version F (and version I01, if its files are given), BRF-LINKER, the
  runtime libraries, the Monitor Call Package, the XMSG library and the screen libraries.
- ND-500: PLANC-500 version G, the ND Linker, `PLANC-LIB`, the Monitor Call Package, the XMSG
  library and the screen libraries.
- a user `PLANC` with 3000 pages to work in.

The image is **not** in this repository. It is tens of megabytes of Norsk Data software; the
scripts here build it from sources you already have. What is on it, file by file, and where
each file comes from: `docs/image/contents.md`. Proof that it works, with the console text:
`docs/image/verification.md`.

## The files here

| file | what it does |
|---|---|
| `make-nd-planc-img.sh` | builds the image from scratch |
| `verify-nd-planc-img.sh` | boots a copy of the image and runs both tool chains; writes a transcript |
| `nd-session.sh` | starts one nd100x machine and lets a script or a person type at it, one command at a time |
| `files/` | the few files that are ours: the linker job of user PLANC and the small test programs |

All three scripts run on the WSL side (or any Linux with `nd100x` and `ndtool`).

### `files/LINKER-AUTO-PLNC.JOB`

The job file of the work user. It is ours (written for nd-lang by RetroCore Labs), not a Norsk
Data file. The ND Linker reads the job file of the user who runs it before the one on user
SYSTEM. This one adds the Monitor Call Package (ND-210913, `(SYSTEM)MON-CALL-LIB-A00`) in front
of `(SYSTEM)PLANC-LIB`, so a program with `MONITOR_CALL` finds the routine `#MON_P`. Both are
loaded as libraries: only the modules a program refers to are taken.

The file holds nothing but linker commands. The `%` comment lines it had before are not
something the real ND Linker can read (found 2026-11-30), so this note is kept here
instead of in the file. On the pack (`make-nd-planc-img.sh`) and in the private root of
`tools/oracle/planc500-oracle.sh` it gets CR LF line ends; with LF alone the linker reads the
job as one line and loads nothing (measured 2026-11-30 with `tests/oracle/be/BE29`).

## Build

```
tools/image/make-nd-planc-img.sh                # into ~/nd-planc-image
tools/image/make-nd-planc-img.sh ~/some/dir     # into another directory
```

It takes about 40 seconds. It needs:

| variable | what | default |
|---|---|---|
| `ND_BASE_IMAGE` | the pack the image starts as: SINTRAN III with the ND-500 system, PLANC-500 and both linkers | `~/repos/nd100x/ND5000.IMG` |
| `ND100_SOURCE_IMAGE` | a pack with PLANC-100 F, its libraries, the Monitor Call Package and the ND-100 screen libraries on user SYSTEM | `~/repos/nd100x/BIGDISK0-K-100.IMG` |
| `ND500_ROOT` | the SINTRAN root of the standalone nd500x emulator | `~/ND500USERS` |
| `ND_ARCHIVE` | the norskdata-software-archive repository (for the PLANC-SCREEN-H floppy) | `~/repos/norskdata-software-archive` |
| `NDINSIGHT` | the NDInsight repository (for the XMSG library, ND-10609). If it is not there, the same files are taken from `ND100_SOURCE_IMAGE` | `~/repos/NDInsight` |
| `PLANC_I01_DIR` | a directory with the five loose PLANC-100 I01 files. Optional: without it the image has version F only | not set |
| `ND_WORK_USER`, `ND_WORK_QUOTA` | the work user and its pages | `PLANC`, `3000` |
| `NDTOOL`, `ND100X` | the two programs | `ndtool` on the PATH, `~/repos/nd100x/build/bin/nd100x` |

No source is ever written to. The base pack is copied and only the copy is changed. Every
file is checked against the MD5 sum written in the script before it goes on the pack, and is
taken off the pack again afterwards and compared. A missing source is named together with
the variable that points at it. The last step boots the new pack under nd100x and defines
the two standard domains `PLANC-500` and `LINKER` in the ND-500 monitor; if that does not
answer as expected the script stops with exit status 4 and says where - it does not go on.

What you get in the output directory:

| file | what |
|---|---|
| `ND-PLANC.IMG` | the image |
| `machine.ini` | the machine nd100x needs for it: an ND-120/CX, shared memory, the octobus card, one ND-5000 CPU. No telnet port |
| `manifest.txt` | every file: name, user, bytes, MD5, parity, source |
| `standard-domains.txt` | the ND-500 monitor's list after the two definitions |
| `reentrant.txt` | SINTRAN's `LIST-REENTRANT` after PLANC-100-I01 is installed (only with the I01 files) |
| `fsck.txt` | `ndtool --fsck` of the pack, taken before the boot |
| `session.log` | the console text of the install session |

Building again throws the old image away and starts from the base pack. Keep your own work
somewhere else, or take it off the pack first (`ndtool -x -o DIR -F 'PLANC/*' ND-PLANC.IMG`).

## Check it

```
tools/image/verify-nd-planc-img.sh              # reads ~/nd-planc-image
```

About three minutes. It copies the image to `verify/` in the image directory, boots the copy,
runs eight steps (both compilers, both linkers, the programs they make) and writes
`verify/transcript.txt`. The last lines are one result per step. Exit status 0 means every
step worked.

## Use it by hand

Booting SINTRAN writes to the pack. Work on the image if you want your files to stay; work
on a copy if you want the image to stay as built.

```
cd ~/nd-planc-image
~/repos/nd100x/build/bin/nd100x --config machine.ini
```

Press ESCAPE; at `ENTER` type the user name and RETURN twice (no password).

**The ND-500 side comes up by itself.** At every boot the base pack runs `(SYSTEM)LOAD-MODE:BATC`
on batch 1 (the console shows `BATCH NUMBER = 1` before `SINTRAN III RUNNING`): XMSG, the
servers, then `LOAD-CONTROL-STORE` and `START-SWAPPER` in the ND-500 monitor. Nobody logs in as SYSTEM for it. The job takes about 35 s after
`SINTRAN III RUNNING`; wait for it before the first ND-500 program, or the swapper may not be
there yet. `LIST-BATCH-PROCESS` answers `1 ACTIVE, USER SYSTEM LOGGED IN` while it runs and
`1 IDLE, NO USER LOGGED IN` when it has ended (`nd-session.sh startup` waits for that). The
job's own output is appended to `(SYSTEM)SYSTEM-OUTPUT-1:SYMB`, one run per boot, each with
`Allocating memory - 6502B pages`. A second `START-SWAPPER` typed by SYSTEM after the job
gives the prompt back with no message.

**The ND-500 programs are on user DOMAIN-USER**, as the install notes say:
`PLANC-500-G00:DOM` and `LINKER-B01:DOM` (public read). `LINKER-B01:HELP` and `:INIT` stay on
SYSTEM, as the base keeps `CONVERT-DOM-A03`. A bare file name is not found there:
`ND PLANC-500-G00` answers `NO SUCH DOMAIN`. Use the standard domain names `PLANC-500` and
`LINKER`, or the full name `ND (DOMAIN-USER)PLANC-500-G00`.

As user PLANC:

```
@PLANC-100-F00                                   ND-100 compiler; prompt *
*COMPILE HELLO100:PLNC,"HELLO100:LIST","HELLO100"
*EXIT
@BRF-LINKER-C01                                  prompt Brl:
Brl: PROGRAM-FILE "HELLO100"
Brl: LOAD HELLO100
Brl: LIBRARY-MODE ON
Brl: LOAD PLANC-1BANK-F00
Brl: LIST-ENTRIES-UNDEFINED                      must print nothing
Brl: EXIT
@HELLO100

@ND PLANC-500                                    ND-500 compiler; prompt *
*COMPILE HELLO500:PLNC,"HELLO500:LIST","HELLO500:NRF"
*EXIT
@ND LINKER                                       asks the terminal type once: 2 = plain lines
NDL(ADV): OPEN-DOMAIN "HELLO500"
NDL(ADV): LOAD HELLO500
NDL(ADV): CLOSE                                  runs the PLANC job file: loads the libraries
NDL(ADV): EXIT
@ND HELLO500
```

Always write the file types in `COMPILE`: a listing name without a type is the source file.
Source for PLANC-100 goes on the pack with even parity and CR LF line ends: set the parity bits on the
host first (`even` in `make-nd-planc-img.sh`), then `ndtool --put FILE PLANC/NAME:PLNC ND-PLANC.IMG`.
The parity option of `ndtool` is not to be used. PLANC-500 takes text without parity too. Stop the
emulator before you use `ndtool` on the pack.

### Sources for the nd100x and nd500x shells: ndparity

The shells (`nd100x --shell`, `nd500x --monitor`) read files from a host folder, the SINTRAN
root, not from a pack. SINTRAN stores text with even parity in bit 7; no file is converted by
guessing from its type, because a SYMB file can mix text and binary. Since 2026-12-01 a file
on the PC stays plain text, and its side file `NAME.TYPE.xat` says `"ndfs.parity": true` when
SINTRAN keeps it with parity (the key RetroIO uses). ndmonlib's monitor calls add the parity
when a program reads such a file and strip it when a program writes one; a new file a program
writes is flagged at its close when every byte has even parity. Give the source CR LF line
ends, put it in the user folder, and flag it with ndmonlib's `ndparity` (built in ndmonlib,
`<build>/bin/ndparity`):

```
tr -d '\r' < hello.plnc | sed 's/$/\r/' > ~/ND500USERS/GUEST/HELLO.SYMB
ndparity FLAG ~/ND500USERS/GUEST/HELLO.SYMB         # writes HELLO.SYMB.xat
ndparity CHECK ~/ND500USERS/GUEST/HELLO.LIST        # plain, even, mixed; says when flagged
ndparity UNFLAG ~/ND500USERS/GUEST/HELLO.LIST       # the parity back into the bytes
```

COPY-IN and COPY-OUT (parity added or stripped in the bytes, no flag) still work. Inside a
shell the same converter is the shell's own command `SHELL-PARITY` (same actions). A mixed
file is never changed, copied or flagged. Full guide: ndmonlib `docs/parity.md`.
`tools/oracle/planc500-oracle.sh` puts its source in this way (`NDPARITY`) and UNFLAGs a
flagged result before it copies it out, so its output keeps the bytes as SINTRAN has them.

A program with `MONITOR_CALL` needs, on the ND-100, `LOAD MON-CALL-1B-A00` between the
program and `PLANC-1BANK-F00`; on the ND-500 nothing more, because the job file of user
PLANC loads `MON-CALL-LIB-A00`. Another user needs a copy of that job file: the one on SYSTEM
loads `PLANC-LIB` alone, and `docs/measurements/backend-2026-10-11.md` 1.19 measured that the
link then leaves `#MON_P` undefined.

## Drive it from a script

`nd-session.sh` keeps one emulator running between shell commands:

```
S=tools/image/nd-session.sh
$S start  ~/nd-planc-image            # prints the two PIDs it started
$S expect ~/nd-planc-image "SINTRAN III RUNNING" 120
$S quiet  ~/nd-planc-image 3 60       # the boot has gone silent
$S keys   ~/nd-planc-image '\033'     # ESCAPE
$S expect ~/nd-planc-image ENTER 5
$S keys   ~/nd-planc-image 'PLANC\r\r'
$S wait   ~/nd-planc-image "@" 30 OK
$S send   ~/nd-planc-image "PLANC-100-F00"
$S wait   ~/nd-planc-image "*" 60
$S show   ~/nd-planc-image            # what came since the last line typed
$S stop   ~/nd-planc-image            # stops those two PIDs, nothing else
```

`wait` returns when the console text ends with a new line and the prompt and has stood still;
`show` prints the text since the last line typed. `verify-nd-planc-img.sh` is a full example.
The last line this pack prints by itself after a boot is `ERS3WD version B00 has started`.

## How the two oracle scripts can use the image

Neither script in `tools/oracle` was changed. Both were run against the image as they are
(2026-10-12), with variables only.

### `planc100-oracle.sh` - works today, with three variables

```
ND100_IMAGE=~/nd-planc-image/ND-PLANC.IMG \
ND100_BOOT_MARK='ERS3WD version B00 has started' \
ND100_USER=PLANC \
tools/oracle/planc100-oracle.sh tests/oracle100/HELLO.PLNC
```

Measured: `compile: ok`, `load: ok`, `run: ok`, the compiler line `ND-100 PLANC COMPILER -
APRIL 18, 1985   VERSION F`, and an `output.txt` equal to `tests/oracle100/HELLO.out`; boot
and log in took 6 s, the whole run 10 s. The script copies the image for every run, so the
image is not changed. Its own machine (an ND-100/CX with one SMD pack and `rtc = ticks`, no
ND-5000) boots this pack.

What would change if the image became the default of that script:

- the default of `ND100_IMAGE`, and of `ND100_BOOT_MARK` (this pack never prints `START COSMOS
  BASIC MODULE`, the line the script waits for today; as the script is written it would wait
  its 180 s boot limit and then give up - read from the script, not run);
- the default of `ND100_USER` could become `PLANC`; with the old default the script adds a user
  `NPC` to its copy (not tried on this image);
- for version I01: `ND100_PLANC=PLANC-100-A-I01` and `ND100_PLANC_LIB=PLANC-1BANK-I01`, and
  two places in the script that know version F's words: it looks for `PLANC COMPILER` in the
  banner (version I prints `Planc Compiler`) and for `LINES COMPILED` and `N DIAGNOSTICS` in
  the summary (version I prints `8 Lines compiled.  No diagnostics.`). That is a change to
  the script, not a variable; it was not made.

### `planc500-oracle.sh` - two ways

**As it is, with the image as the home of the files.** The script runs the standalone
emulator nd500x on a host directory. That directory can be filled from the image:

```
R=~/some/root; mkdir -p $R/SYSTEM $R/GUEST $R/SCRATCH
for f in 'LINKER-B01:*' 'LINKER-AUTO*:JOB' 'PLANC-LIB*:NRF' 'MON-CALL-*' \
         'DDBTABLES-*:VTM' 'UE-ERMSG-*' 'XMP-500-B02:NRF' 'INTERF:NRF' 'COBOL-85-LIB:NRF'; do
    ndtool -x -o $R/SYSTEM -F "SYSTEM/$f" ~/nd-planc-image/ND-PLANC.IMG
done
# the two domains are on DOMAIN-USER on the image; the oracle script wants them in SYSTEM/
ndtool -x -o $R/SYSTEM -F 'DOMAIN-USER/LINKER-B01:DOM' ~/nd-planc-image/ND-PLANC.IMG
ndtool -x -o $R/SYSTEM -F 'DOMAIN-USER/PLANC-500-G00:DOM' ~/nd-planc-image/ND-PLANC.IMG
SINTRAN_ROOT=$R tools/oracle/planc500-oracle.sh tests/oracle/traps/TRAP2.PLNC
```

Measured: `compile: ok`, `link: ok`, `run: ok (3222 instructions)`, and an `output.txt` equal
to `tests/oracle/traps/TRAP2.out`. `UE-ERMSG-*` (the linker's message file, from the base
pack) must be in the list: without it the linker prints a warning with the word "error" in
it and the script reads that as a failed link. For `MONITOR_CALL` probes put a
`LINKER-AUTO-PLNC.JOB` like `tools/image/files/LINKER-AUTO-PLNC.JOB` into the user directory,
as `docs/measurements/backend-2026-10-11.md` 1.19 says. Nothing in the script changes; the
image replaces `~/ND500USERS` and `~/npc-oracle-root` as the place the files are kept.

**On real SINTRAN, in the image.** This is a second lane, not a change of a default: the
real ND-500 monitor answers the monitor calls instead of nd500x. The script would become the
twin of `planc100-oracle.sh`:

- put the source on a copy of the pack with `ndtool` (type `:PLNC`, no parity needed);
- boot with `machine.ini` (the ND-5000 hardware must be there), log in as PLANC, wait until
  `LIST-BATCH-PROCESS` shows batch 1 idle (the start-up job has started the swapper);
- `ND PLANC-500`, `LIST ON`, `OPTION OBLIST ON`, `COMPILE N:PLNC,"N:LIST","N:NRF"`, `EXIT`;
- `ND LINKER`, answer the terminal type question with `2` if it comes, `OPEN-DOMAIN "N"`,
  `LOAD N`, `CLOSE`, `EXIT`;
- `ND N`, and take everything between that line and the next `@` as the program's output;
- stop the emulator, take `N:LIST`, `N:NRF`, `N:DOM` off the pack with `ndtool -x`.

`verify-nd-planc-img.sh` does exactly these steps (its function `nd500_chain`). Two things
the script could not keep: the test "the program ended through monitor call 0" (nd500x prints
`-- program exited`; real SINTRAN only gives the prompt back, as on the ND-100), and the
count of instructions run. A boot costs time (the whole build of the image, with one boot and
a few commands in it, takes 40 s), so many probes should share one boot.
