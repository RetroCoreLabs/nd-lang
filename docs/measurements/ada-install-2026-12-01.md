# ND-Ada (ND-10745 A00) installed on lane 2, then tried in nd500x --shell (2026-12-01)

Measured by the nd-lang session, 2026-12-01. Lane 2 = SINTRAN III VSX/500 L on nd100x (81ba989) with its emulated
ND-5000. Lane 1 shell = nd500x 0ae1554 `--monitor` with ndmonlib 7b4b4b1. No real ND hardware.

## Result in short

- **The install works on lane 2**, but only on a pack that has the reentrant `ND-500-MONITOR` and the
  `LINKAGE-LOADER` standard domain. On the bare lane-2 pack it prints `INSTALLATION COMPLETE` with no
  compiler and an empty library (section 2).
- **The compiler works on lane 2**: `COMPILE ADA-DEMO 0` gives `*** NO DIAGNOSTICS ***`, 2587 code
  bytes, 552 data bytes.
- **The demo does not run on lane 2.** Two faults, neither explained: `COMPILE ADA-DEMO 1` (with a
  listing on the terminal) stops in the middle of listing line 1, and `ADA-PROGRAM-LOAD HANOI TEST` in
  LINK-LOAD-ADA ends with `NO SUCH PAGE` (section 4).
- **In the nd500x shell ADA stops at MON 214B GetUserName, second call**, in `COMPILE ADA-DEMO 0`,
  after `CREATE-LIBRARY-PARTITION TEST` has worked (section 6).

## 1. Sources

All from `~/repos/norskdata-software-archive/images` (WSL), user FLOPPY-USER on each floppy:

| Floppy | Image | Files |
|---|---|---|
| 10745A00-XX-01D | `fa0a2c6f.../8_nd_f17b_10745a00-xx-01d.img.gz` | INSTALL-ADA-A00:PROG, ADA-INST-DD-A00:PROG, DESCRIPTION-FILE:DESC, ADA-COMPILER-A00:PSEG/DSEG/LINK, ADA-BLD-ENV-A00:MODE, five :ADA sources, ADA-LILO-A00:PSEG/DSEG/LINK (0 bytes) |
| 10745A00-XX-02D | `0cf0bd0a.../8_nd_f17b_10745a00-xx-02d.img.gz` | ADA-DEMO-A00:ADA/:MODE, ADA-LILO-COPY:PSEG/DSEG/LINK, ADA-RUN-TIME-A00:NRF, ADA-TIO-A00:NRF, ADA-CAL-A00:NRF |
| 211224B01-XX-01D | `1097cc3b.../ND-disk-00029.img.gz` | LINKER-AUTO-ADA:JOB (only read: it loads `(SYSTEM)ADA-LIB`, which no floppy holds; not used, the demo links with LINK-LOAD-ADA) |

No ND-Ada manual is in NDInsight (ND-60.198 not found); the installer's own screen text was the guide.

## 2. First try: the bare lane-2 pack - the install "completes" and makes nothing

Private copy of `~/repos/nd100x/ND5000.IMG`, users ADA-COMMON (5000 pages) and ADA-TEST (2000 pages)
added with `ndtool --useradd`, floppy 01D in unit 0, `ENTER-DIRECTORY,,FLOPPY-DISC-1,0`, then
`(10745A00-XX-01D:FLOPPY-USER)INSTALL-ADA-A00`. The installer asks only for Return and for the floppy
changes. It printed every step and `INSTALLATION COMPLETE`, but:

- no ADA-COMPILER-A00 files and no DESCRIPTION-FILE:DESC in ADA-COMMON;
- `ADA-ENVIRONMENT:ALIB` 0 bytes, no ADA-ADA--*:NRF;
- `"ADA-LILO:PSEG" NO SUCH FILE NAME` (and :DSEG, :LINK) after floppy 02D.

The lane-2 pack has no `ND-500-MONITOR` in `@LIST-REENTRANT` and no `LINKAGE-LOADER` standard domain.
nd100x `tools/installs/nd500-monitor-reentrant/README.md` describes the same silent failure for the
other ND-500 installers. With both installed (section 3) the same installer made everything. Which of
the two ADA needs, or both, was not separated.

## 3. The install that worked

1. `python3 tools/installs/nd500-monitor-reentrant/install.py ND5000.IMG N5MON.IMG` (nd100x): PASS, J04.
2. `python3 tools/installs/linkage-loader-h02/install.py N5MON.IMG NLL.IMG`: PASS, H.02.
3. Copy of NLL.IMG; users ADA-COMMON 5000 and ADA-TEST 2000 (`ndtool --useradd`; slots 11B and 12B).
4. Boot (tools/image/lane2-lib.sh `lane2_boot_login`, user SYSTEM; machine.ini of `lane2_machine_ini` plus
   `[controller.floppy.0] disk0 =` a copy of floppy 01D), driven with tools/image/nd-session.sh.
5. The dialogue, as on the screen:

   | Installer says | Typed |
   |---|---|
   | `IMPORTANT NOTE: ... user ... called ADA-COMMON ... at least 70 available pages ... at least 700 ... space for 26 new files` / `Type "CR" to continue, or "ABORT"` | Return |
   | `Checking ADA-COMMON ...`, `Initialising`, `Deleting unwanted files`, `Copying compiler and linker loader domains`, `Copying files required for ADA-ENVIRONMENT`, `Building ADA-ENVIRONMENT` (about 2 minutes) | - |
   | `Remove floppy  10745A00-XX-01D from unit 0 and type <CR> :` | eject 0, Return |
   | `Insert floppy  10745A00-XX-02D in floppy station 1 unit 0 and type <CR> :` | mount floppy 02D copy, Return |
   | `Copying run-time system and remaining required files`, `INSTALLATION COMPLETE`, `You may now set the ND-ADA Compiler as a STANDARD-DOMAIN if you desire.` | - |
   | `Remove floppy from unit 0 and type <CR> :` | eject 0, Return |
   | `Don't forget to delete (SYSTEM)X-COM-:MODE!` then `NO SUCH FILE NAME` | - |

   The file it left is `(SYSTEM)X-COM-1:MODE` (with `X-COM-1:SAVE`, 33 pages, and an empty
   `INSTALL-ADA:TEMP`); `DELETE-FILE (SYSTEM)X-COM-1:MODE` was typed by hand. X-COM-1:MODE holds two
   `@DELETE-FILE` lines (ADA-INST-DD-A00:PROG and INSTALL-ADA:TEMP) that were never run: both files are
   still there.
6. In the ND-500 monitor (`ND-500-MONITOR`), as the installer suggests and the demo MODE needs (`@ND ADA`,
   `@ND LINK-LOAD-ADA`):
   `DEFINE-STANDARD-DOMAIN ADA,(ADA-COMMON)ADA-COMPILER-A00` and
   `DEFINE-STANDARD-DOMAIN LINK-LOAD-ADA,(ADA-COMMON)LINK-LOAD-ADA`. `LIST-DOMAIN (ADA-COMMON)` gives
   domain 1 ADA-COMPILER-A00 (SA 1000037551) and domain 2 LINK-LOAD-ADA (SA 1000053623).

Note: the lane-2 clock showed 16 December 1988 (SINTRAN's date window); every file date below is that day.

## 4. The demo on lane 2 (user ADA-TEST)

ADA-DEMO-A00:ADA and :MODE copied from ADA-COMMON, then `MODE ADA-DEMO-A00:MODE,,`:

- `CREATE-LIBRARY-PARTITION TEST` works (`PARENT-LIBRARY-PARTITION-NAME:` asked, empty line).
- `COMPILE ADA-DEMO 1` prints `SOURCE FILE : (ADA-TEST)ADA-DEMO-A00:ADA` and listing line 1 cut at
  column 79 (`... various featu`), then nothing for 7 minutes (nd100x at 45-75 % CPU). ESCAPE gave
  `ADA :` back. Not known why.
- Typed by hand instead: `OPEN-LIBRARY-PARTITION TEST`, `COMPILE ADA-DEMO 0`:
  `LINE : 100   LINE : 200`, `*** NO DIAGNOSTICS ***`, 2587 code bytes, 552 data bytes, 202 source
  lines, 14.72 s real time. It made ADA-TEST-0000001:NRF (5000 bytes). `DOCUMENT-UNIT HANOI` works.
- `ND LINK-LOAD-ADA` prints `ND-Linkage-Loader /  A D A     24. May 1985`. The first command,
  `RELEASE-DOMAIN TEST`, prints `The "DESCRIPTION-FILE" will now be initialized`, then `NO SUCH PAGE`,
  and the loader ends (`@`). The DESCRIPTION-FILE:DESC is made, but its SCRATCH-SEG-01:PSEG/DSEG are
  0 bytes, where the installer's in ADA-COMMON are 5 and 1029 bytes.
- Started again: `SET-DOMAIN "TEST"`, `OPEN-SEGMENT "TEST",,`, `ADA-PROGRAM-LOAD HANOI TEST` prints
  `Defining the exception table pointers by loading 100`, then `NO SUCH PAGE`, and the loader ends.
  Same after `RELEASE-DOMAIN`/`DELETE-DOMAIN TEST` (repeated twice). TEST:PSEG/DSEG/LINK stay 0 bytes.
  So `ND TEST` (the Tower of Hanoi) was not reached.

Open: what gets `NO SUCH PAGE`. Both times it is LINK-LOAD-ADA writing a file it has just made. The
LINKAGE-LOADER H02 install on the same emulator copies a domain without it. Not known whether this is
an nd100x/ND-5000 fault or ADA-LILO itself; the lane-2 transcript is the only evidence.

## 5. Files the install made

ADA-COMMON (25 files, 670 pages; taken off with `ndtool -x`, no `-p`):

| File | Bytes | Same as the floppy file (MD5) |
|---|---|---|
| ADA-COMPILER-A00:PSEG / :DSEG / :LINK | 372882 / 271951 / 38593 | yes (01D) |
| ADA-LILO-A00:PSEG / :DSEG / :LINK | 161555 / 398889 / 25889 | yes: ADA-LILO-COPY of 02D |
| DESCRIPTION-FILE:DESC | 22528 | no (made by the install; the floppy's differs from byte 4) |
| SCRATCH-SEG-01:PSEG / :DSEG / :LINK | 5 / 1029 / 0 | made |
| ADA-ENVIRONMENT:ALIB | 10241 | built by ADA-BLD-ENV |
| ADA-ADA--0000001 / 2 / 4:NRF | 299 / 604 / 927 | built (no 0000003) |
| ADA-RUN-TIME-A00, ADA-TIO-A00, ADA-CAL-A00:NRF | 19874 / 52232 / 3182 | yes (02D) |
| ADA-SYS, ADA-IOX-SPEC, ADA-TIO-SPEC, ADA-TIO-BODY, ADA-CAL-SPEC:ADA | sources | yes (01D) |
| ADA-DEMO-A00:ADA / :MODE | sources | yes (02D) |
| ADA-INST-DD-A00:PROG | 219856 | yes (01D); the installer meant to delete it |

SYSTEM: X-COM-1:MODE (deleted by hand), X-COM-1:SAVE, INSTALL-ADA:TEMP.

## 6. ADA in the nd500x shell

Private root `/tmp/ndl-ada/root` (deleted after the run): SYSTEM = a copy of `~/ND500USERS/SYSTEM`
(only read), ADA-COMMON and ADA-TEST = the files of section 5, USERS.JSON with ADA-COMMON at user
index 9 and ADA-TEST at 10 (the lane-2 slots 11B, 12B), `nd500x.ini` with `user = ADA-COMMON`, and an
empty `TEST.ALIB` in ADA-COMMON (as `@CREATE-FILE TEST:ALIB` would make). The shell runs old-format
domains only by their DESC name, so the program is `ADA-COMPILER-A00` (no standard domain `ADA`).
Input on stdin (with `--script` the lines go to the shell, not to the program: the compiler read end of
input at `ADA :` and ended):

```
ADA-COMPILER-A00
LIBRARY
CREATE-LIBRARY-PARTITION TEST
(empty line)
EXIT
COMPILE ADA-DEMO 0
EXIT
```

Output: the banner `- ND - ADA COMPILER -   Version: A00 -   MAY 17, 1985`, the library dialogue as
on lane 2 (TEST.ALIB grew to 10240 bytes), then at `COMPILE ADA-DEMO 0`:

```
[STOP] MON halt: GetUserName (214B): a second call in the same program: SINTRAN III gave 260B there, not understood
-- program exited (260925 instructions) --
```

This is the stop recorded in sintranx src/docs/plan-monitor-calls.md M6b (2026-11-30); the lane-2 compile now runs
past it, so what ADA's second 214B gets can be measured on this install.

## 7. How to repeat it

In WSL, all temporary files under `/tmp/ndl-ada*`:

1. Unpack the two ADA floppies (`zcat`), run the two nd100x install scripts of section 3 (set
   `TMPDIR=/tmp/ndl-ada/tmp`), copy the result pack into a session folder.
2. `ndtool --useradd ADA-COMMON 5000` and `--useradd ADA-TEST 2000` on that copy.
3. `lane2_machine_ini`, add the floppy controller with floppy 01D, `lane2_boot_login` with `U=SYSTEM`.
4. Type the table of section 3; change floppies with nd-session.sh `keys` and the control lines
   `\377eject 0\n` and `\377mount 0 /ABSOLUTE/PATH\n`.
5. Define the two standard domains, log in as ADA-TEST, copy the demo, type the demo steps (compile with
   option 0).
6. Stop the emulator by its recorded PIDs (`nd-session.sh stop`), `ndtool -x -F 'ADA-COMMON/*'`, build the
   root of section 6, feed the commands on stdin to `nd500x --monitor --config ROOT/nd500x.ini`.
