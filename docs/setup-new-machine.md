# Set-up on a new machine

Written 2026-10-18 from what runs on the main machine today. Nothing below was run on a clean machine:
where a step depends on a file that is not in this repository, the page says so and does not guess.

## 1. What you need on the host

- Linux or WSL with `gcc`, `make` and `cmake` (the tests are built and run there; the main machine builds in a
  copy on the Linux disk, because the Windows drive is slow). `build.bat` builds natively on Windows; the gates
  below are not run that way.
- `python3` (used by a few tools), `rsync` (only to copy the tree for a build on the Linux disk).
- Optional: `clang-format` for the house C style (`pip install --user clang-format`; the repo has a
  `.clang-format`).

## 2. Build and the first gate

    cmake -S <source> -B <build> -DCMAKE_BUILD_TYPE=Debug
    cmake --build <build> -j8
    <build>/planc_unit_tests          # 202 of 202 on 2026-10-18; needs nothing outside the repo

`ctest` must run with `</dev/null` (an old `nd500-as` waits on standard input).

## 3. What the other gates need (not in this repository)

The oracle gates run the real compilers on emulators from sibling repositories and read Norsk Data files. They
say NOT RUN, never passed, when a file is missing. The list, the sizes and how each is made again is in
`repo-hygiene.md`, section 1. In short:

| variable | what | default `tools/run-gates.sh` tries |
|---|---|---|
| `ND500X` | the `nd500x` emulator binary | `~/repos/nd500x/build/bin/nd500x` |
| `SINTRAN_ROOT` | a private SINTRAN root that holds the real `PLANC-500`, the libraries and the users | `~/npc-oracle-root` |
| `NDLINK_PLANC_LIB`, `NDLINK_MON_LIB` | real NRF libraries from `SYSTEM/` of that root | under `SINTRAN_ROOT` |
| `NDLINK_XMP_LIB`, `NDLINK_INTERF_LIB`, `NDLINK_SCREEN_LIB`, `NDLINK_VTM_LIB` | chat and screen libraries | `~/npc-chat/root/SYSTEM/` |
| `ND100X`, `ND100_IMAGE` | the `nd100x` emulator and a pack image with SINTRAN, `BRF-LINKER-C01` and `PLANC-1BANK-F00` (only `e2e_nd100`, 14 minutes) | `~/repos/nd100x/build/bin/nd100x`, `~/repos/nd100x/BIGDISK0-K-100.IMG` |

Not solved yet: a script that makes the private SINTRAN root from named sources (plan item J2). The script that
makes it today, `populate-system.sh`, lives in the owner's `~/ND500USERS`, not in this repository, and the
Norsk Data files in it are not in the repository either (question Q16). On a new machine you need them from
the owner.

## 4. Run everything

    tools/run-gates.sh [--nd100] [BUILD_DIR]

It builds the tree, sets the variables above to their usual places (a variable that is set is kept), runs every
gate and names each one that was NOT RUN. Exit status 0: all ran and passed. 1: one failed. 2: all that ran
passed, but one was NOT RUN (`e2e_nd100` without `--nd100` counts). 3: the build failed.

## 5. Where to read next

`PLAN.md` (what is outstanding), `BUGS.md` (named defects), `real-compiler-faults.md` (odd things the real
compilers do), `tools/oracle/README.md` and `tools/oracle/README-ND100.md` (how the real compilers are run).
