# Set-up on a new machine

Written 2026-10-18 from what runs on the main machine today. Nothing below was run on a clean machine:
where a step depends on a file that is not in this repository, the page says so and does not guess.

## 1. What you need on the host

- Linux or WSL with `gcc`, `make` and `cmake` (the tests are built and run there; the main machine builds in a
  copy on the Linux disk, because the Windows drive is slow: the host gate `e2e_host` takes 62 to 68 seconds with the
  build directory on the Linux disk and 481 seconds with it on the Windows disk, BUGS.md H5). `build.bat` builds natively on Windows; the gates
  below are not run that way.
- `python3` (used by a few tools), `rsync` (only to copy the tree for a build on the Linux disk).
- Optional: `clang-format` for the house C style (`pip install --user clang-format`; the repo has a
  `.clang-format`).

## 2. Build and the first gate

    cmake -S <source> -B <build> -DCMAKE_BUILD_TYPE=Debug
    cmake --build <build> -j8
    <build>/planc_unit_tests          # 202 of 202 on 2026-10-18; needs nothing outside the repo

`ctest` must run with `</dev/null` (an old `nd500-as` waits on standard input).

### Building with make

The `Makefile` in the repository root is a front door to CMake and holds no build rules of its own. The first
target that needs a build folder runs the CMake set-up when the folder has no `CMakeCache.txt`; after that only
the build step runs. `make help` lists the targets and shows the options as they are now.

| Target | What it does |
|---|---|
| `make` / `make all` | build in `BUILD_DIR` (default `build`) as `BUILD_TYPE` (default `Debug`) |
| `make debug`, `make release` | Debug build in `build`; Release build in `build-release` (or the `BUILD_DIR` given) |
| `make test` | every ctest entry, standard input from `/dev/null`; gates without their emulators say Skipped |
| `make test-unit` | only the unit test programs, under `ulimit -v $(UNIT_VMEM)` where the shell has it |
| `make reconfigure` | throw away the CMake set-up of `BUILD_DIR` and run it again |
| `make install PREFIX=<folder>` | the programs into `<folder>/bin`, `libplanc.a` into `lib`, `planc_rt.h` into `include` |
| `make clean`, `make distclean` | clean the built files; remove `BUILD_DIR` and `build-release` |
| `make submodules` | fetch `external/ndmonlib` (with cJSON); the ND tools are in `toolchain/` |

Options: `BUILD_DIR`, `BUILD_TYPE`, `GENERATOR` (Ninja when `ninja` is found), `JOBS`, `PREFIX`, `CC` (given to
CMake only when you set it), `STATIC=1` (link with `-static`), `UNIT_VMEM` (KiB, 0 = no cap) and `CMAKE_ARGS`
(passed to the set-up as they are). A build folder set up for another `BUILD_TYPE` is set up again by itself.

- **Ubuntu / WSL:** `sudo apt install build-essential cmake ninja-build python3`, then `make`. Under WSL the
  Makefile leaves the Windows folders (`/mnt/...`) out of `PATH` while it runs, because CMake searches `PATH` and
  every look-up on the Windows drive is slow.
- **macOS:** `xcode-select --install`, `brew install cmake ninja coreutils flex bison` (GNU `timeout`, which
  `tools/moncall/run-host.sh` needs; flex and bison for `toolchain/`, put the Homebrew ones first on `PATH`), then
  `make`. The compiler is Apple clang.
- **Windows 11:** the `make` of w64devkit (or MSYS2 MINGW64 with `mingw-w64-x86_64-gcc`, `-cmake`, `-ninja`,
  `-make`) on `PATH`, then `make STATIC=1 release` in a normal command window: `.exe` files that need no MinGW DLL
  beside them. `build.bat` still does the same without make.

### Making a release

Pushing a tag `v*` (for example `git tag v0.4.0 && git push origin v0.4.0`) runs `.github/workflows/build.yml`:
each platform job (Linux x64, Windows x64, macOS arm64) builds, runs the tests and stages `bin/`, `runtime/`,
`README.md` and `LICENSE`. On Linux and macOS the archive also holds the ND toolchain from `toolchain/` (nd100-as,
nd100-ld, nd100-dump, nd100-dis, nd100-nd-bsd-pcc, nd500-as, nd500-ld, nd500-cc and their helper programs in `bin/`
and `libexec/`, with the `include/`, `lib/` and `share/` they install); Windows has no toolchain yet (CMake says
`toolchain: ... NOT BUILT` for each tool, because the tools need a Unix shell, make, fork and wait). The two C
compiler drivers carry the build machine's folders inside them (BUGS.md T2). The `release`
job runs only when every job it needs passed, packs a `.tar.gz` (Linux, macOS) or `.zip` (Windows) per platform
plus `SHA256SUMS.txt` and the VS Code extension, and attaches them to a GitHub Release. A branch push or a pull
request never makes a release.

## 3. What the other gates need (not in this repository)

The oracle gates run the real compilers on emulators from sibling repositories and read Norsk Data files. They
say NOT RUN, never passed, when a file is missing. Where they come from (measured 2026-10-13): the private
SINTRAN roots (`~/ND500USERS`, 2.9 GB, the owner's and never written; `~/npc-oracle-root`, 1.2 GB, a copy with the libraries)
are made by a `populate-system.sh` that lives inside the root folder itself, not in this repository; the real NRF libraries
are copied from their `SYSTEM/` folder (`PLANC-LIB.NRF` 16 KB, `MON-CALL-LIB-A00.NRF` 7.9 KB, `COBOL-85-LIB.NRF` 289 KB, which
holds the VTM library; `INTERF.NRF` is found by `docs/be-nd500/vtm-library-search.md`); `ND-PLANC.IMG` is made by
`tools/image/make-nd-planc-img.sh` and checked by `tools/image/verify-nd-planc-img.sh`. The table:

| variable | what | default `tools/run-gates.sh` tries |
|---|---|---|
| `ND500X` | the `nd500x` emulator binary | `~/repos/nd500x/build/bin/nd500x` |
| `SINTRAN_ROOT` | a private SINTRAN root that holds the real `PLANC-500`, the libraries and the users | `~/npc-oracle-root` |
| `NDLINK_PLANC_LIB`, `NDLINK_MON_LIB` | real NRF libraries from `SYSTEM/` of that root | under `SINTRAN_ROOT` |
| `NDLINK_XMP_LIB`, `NDLINK_INTERF_LIB`, `NDLINK_SCREEN_LIB`, `NDLINK_VTM_LIB` | chat and screen libraries | `~/npc-chat/root/SYSTEM/` |
| `ND100X`, `ND100_IMAGE` | the `nd100x` emulator and a pack image with SINTRAN, `BRF-LINKER-C01` and `PLANC-1BANK-F00` (only `e2e_nd100`: by default in the nd100x shell lane, 15 minutes on 2026-12-11, see `docs/measurements/shell-mode-oracle-2026-12-11.md` section 9; `E2E100_SHELL=0` runs it on SINTRAN only, 14 minutes when last timed; and `tutorial_nd100`, one boot of about a minute) | `~/repos/nd100x/build/bin/nd100x`, `~/repos/nd100x/BIGDISK0-K-100.IMG` |

`SINTRAN_ROOT` is only read (its `SYSTEM` folder). Every program of the gates and every run of
`tools/oracle/planc500-oracle.sh` works in a private root made fresh for it (`SYSTEM` a link, new
empty user folders) and removed after; `ORACLE_WORK` (default `$HOME`) says where the oracle makes it.

The `nd500x` binary must include the Table 13 fix of 2026-10-19 (short constants in F and D
instructions are converted to float or double; float divide by zero gives the largest value, ND-05.009.4
6.5.1). Without it the real compiler under nd500x writes wrong REAL literals (BUGS.md B3) and the
golden output of tutorial program T1706 differs. The fix was written in the nd500x repository on
2026-10-19; check that your build has it (the conformance test file has the `FConst_` cases).


`tools/make-sintran-root.sh ROOT SOURCE_DIR [SOURCE_DIR ...]` makes the private SINTRAN root (the folder
`SINTRAN_ROOT` names). It copies every plain file of each source folder into `ROOT/SYSTEM` with the name in
upper case (the first folder that holds a name wins), makes `GUEST`, `SCRATCH` and `CHAT`, takes
`PLANC-500-G00.DOM` from `nd500/` of this repository when no source holds it, and lists what is missing.
Needed: `PLANC-500-G00.DOM`, `LINKER-B01.DOM`, `.INIT`, `.HELP`, `LINKER-AUTO-PLNC.JOB`, `PLANC-LIB.NRF`,
`MON-CALL-LIB-A00.NRF` (exit status 1 without them). Chat gates only: `XMP-500-B02.NRF`, `INTERF.NRF`,
`COBOL-85-LIB.NRF` (a warning). Tested 2026-10-19 in a copy in the WSL home: with the owner's sources it made a
root of 88 files whose six library and domain files have the same MD5 sums as the ones in `~/npc-oracle-root`
and `~/npc-chat/root`. Source folders that held those files on the main machine (the Norsk Data files are not in
this repository, question Q16):

| file | folder on the main machine |
|---|---|
| `LINKER-B01.*`, `LINKER-AUTO-PLNC.JOB`, `PLANC-LIB.NRF` | the vendor tree's `500/ND500USERS/SYSTEM` (also `500/nd-linker` for the linker files) |
| `MON-CALL-LIB-A00.NRF` | `SYSTEM/` of several images unpacked in `~/npc-vtm-search/img-nrf/` (images 1, 12, 13 give the same MD5 sum) |
| `XMP-500-B02.NRF` | the vendor tree's `tingo/extracted/coslib` |
| `INTERF.NRF` | the vendor tree's `tingo/extracted/planc-screen-h` |
| `COBOL-85-LIB.NRF` | the vendor tree's `500/ND500USERS/SYSTEM` |

Not verified: which image number is the right source of `MON-CALL-LIB-A00.NRF` (only that the MD5 sums are the
same); whether the gates need more files in `SYSTEM/` than the list above (the old root held 58 files, the
script's test root 88; the gates were not run against the new root); whether `e2e_chat_host` needs the `SYSTEM`
user folder (the script does not make one; it sets `PLANC_SINTRAN_USER=SYSTEM`); the `nd500x.ini` file of the
old root (not made). The old `populate-system.sh` is not in this repository.
## 4. Run everything

    tools/run-gates.sh [--nd100] [BUILD_DIR]

It builds the tree, sets the variables above to their usual places (a variable that is set is kept), runs every
gate and names each one that was NOT RUN. Exit status 0: all ran and passed. 1: one failed. 2: all that ran
passed, but one was NOT RUN (`e2e_nd100` without `--nd100` counts). 3: the build failed.

Traps that cost hours before (2026-10-21):

- Start the gate only after the commit it is meant to test has gone through, and let it end: a run stopped
  halfway says nothing.
- A reused build folder once gave three false failures (a stale `planc` that wrote none of the NRF marks). Use a
  fresh build folder for a gate that matters.
- Gate programs run in their own empty roots (`tests/common/tmproot.h`). A new probe that reads or writes a
  file must create it itself.
- Before a probe run, check with `ls` that the probe name is free: two probes were once overwritten and had to be
  taken back from git. Delete stray trace files a probe run leaves in the repository root (a 46 MB `1.compile`
  appeared once).

## 5. Where to read next

`PLAN.md` (what is outstanding), `BUGS.md` (named defects), `real-compiler-faults.md` (odd things the real
compilers do), `tools/oracle/README.md` and `tools/oracle/README-ND100.md` (how the real compilers are run).
