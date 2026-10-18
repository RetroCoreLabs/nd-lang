# Repository hygiene (card T42, measured 2026-10-13)

**Next:** the owner reads section 4 (stray folders, tracked `.pyc` files) and answers Q16 (which Norsk Data files stay in
the repository); then PLAN.md phase 10 todos 1, 2 and 4 can start.

Nothing was moved or deleted for this page. Sizes are from `du -sh --apparent-size` run on the WSL side. "Home" means
the WSL home folder. The check for paths is `tools/check-paths.sh` (section 3).

## 1. What lives only outside the repository

Decision words: **in repo** = small and needed to repeat a test, should be committed (owner decides, Q16, because
the files are Norsk Data property); **rebuilt** = big, a script makes it again; **scratch** = delete when the cards
that use it are finished.

| name | named in | size | decision | how it is rebuilt |
|---|---|---|---|---|
| `ND-PLANC.IMG` (in `~/nd-planc-image/`, with `stage`, logs) | `docs/image/contents.md`, `docs/image/verification.md`, `docs/chat/status.md`, `docs/ndlink/link-information-*.md`, the project skill file (`skills/nd-lang/SKILL.md`), `PLAN.md` Q9 | 75 MB image, 152 MB the folder | rebuilt | `tools/image/make-nd-planc-img.sh` (check with `tools/image/verify-nd-planc-img.sh`); sources named in `docs/image/contents.md` |
| `~/ND500USERS` (owner's SINTRAN root, never written) | `tools/oracle/planc500-oracle.sh` (default `SINTRAN_ROOT`), `tools/oracle/README.md`, `docs/be-nd500/vtm-library-search.md` | 2.9 GB | rebuilt | `populate-system.sh` inside the folder itself (not in this repo; todo 1 of phase 10 moves a version of it into `tools/`) |
| `~/npc-oracle-root` (private copy with the libraries; `SINTRAN_ROOT` of the e2e test) | `SKILL.md`, `BUGS.md`, `docs/image/contents.md`, `docs/be-nd500/vtm-library-search.md` | 1.2 GB | rebuilt | same `populate-system.sh`, pointed at a new folder; `npc-nd500-r16-root` is a second copy of the same layout |
| real NRF libraries: `PLANC-LIB.NRF` | variable `NDLINK_PLANC_LIB` (`e2e_nd500.c`, `e2e_chat.c`, `src/ndlink/CMakeLists.txt`, `PLAN.md`) | 16 KB | in repo (Q16) | copy from `SYSTEM/` of the root above |
| `MON-CALL-LIB-A00.NRF` | `NDLINK_MON_LIB` | 7.9 KB | in repo (Q16) | same |
| `XMP-500-B02.NRF` | `NDLINK_XMP_LIB` | not measured (file not found in the root's `SYSTEM/` by name; not verified where it is) | in repo (Q16) | the image build, `docs/image/contents.md` |
| `INTERF.NRF` (screen library) | `NDLINK_SCREEN_LIB` | found in `~/npc-vtm-search/nrf/` and `img-nrf/64/FLOPPY-USER/`; size not measured | in repo (Q16) | `docs/be-nd500/vtm-library-search.md` |
| `COBOL-85-LIB.NRF` (holds the VTM library) | `NDLINK_VTM_LIB` | 289 KB | in repo (Q16) | copy from `SYSTEM/` of the root |
| packed real objects and domains | `PLAN.md` phase 10 says they are committed | in repo already: `tests/bytes/golden` 8.6 MB, `tests/nd100-golden` 3.0 MB, `tests/ndlink` 13 MB, `tests/corpus` 1.1 MB, `nd500` 3.6 MB | nothing to do | n/a |
| `oracle-out/` (inside the checkout, ignored) | `.gitignore`, `tools/oracle/planc500-oracle.sh` default output | 2.6 GB | rebuilt | `tools/oracle/planc500-oracle.sh` (needs `~/ND500USERS` and `nd500x`) |
| `build/` (inside the checkout, ignored) | `.gitignore`, `PLAN.md` | 2.0 GB | rebuilt | `cmake` (WSL) or `build.bat` (Windows) |
| `~/npc-vtm-search` (VTM library search: scripts and results) | `docs/be-nd500/vtm-library-search.md` section 9 | 91 MB | rebuilt, scripts should move to `tools/` | scripts are in the folder (`brfsyms.py`, `bytescan.py` and more); phase 10 todo 1 |
| `~/npc-nd100-oracle` (`run.<pid>` folders of the ND-100 oracle, each holds a pack copy) | `docs/be-nd100/oracle-findings.md` | 227 MB | scratch | `tools/oracle/planc100-oracle.sh` makes a new one each run; delete the old `run.*` when no card reads them |
| `~/npc-chat` (objects, domains, private root, run logs, 18 scripts in `scripts/`, `sin/*.sh`) | `docs/chat/status.md` | 324 MB | scripts: move to `tools/` (phase 10 todo 2; part is already in `tools/oracle/chat100-run`); the data is scratch | the scripts in `tools/oracle/chat100-run` and `~/npc-chat/scripts` |
| `~/npc-linkinfo` (`mkpack.sh`, `start.sh`, `say.sh`, `stop.sh`, `doms`, run folders) | `docs/ndlink/link-information-on-real-sintran.md` | 201 MB | scripts: move to `tools/`; run folders are scratch | the four scripts |
| `~/npc-n18` | none found by `grep npc-` in tracked files | 2.2 GB | scratch | its own `build.log`, `cmake.log`; no card uses it (not verified for untracked notes) |
| `~/npc-ndl-r4` | none found | 375 MB | scratch | no card uses it |
| `~/npc-n14` | none found | 25 MB | scratch (holds `*.packed`) | no card uses it |
| `~/npc-fe-probes` | none found | 363 MB | scratch | no card uses it |
| `~/npc-nd500-r17-work`, `npc-nd500-r17` | `docs/be-nd500/byte-differences.md` lines 2507 and 2528 (probes T1A, T1B and their traces) | 224 MB + 118 MB | scratch, but KEEP until cards T1 to T3 are finished (they read it) | rerun the probes with `tools/oracle/planc500-oracle.sh` |
| `~/npc-nd100-r11-work` | `docs/chat/status.md` line 697 | 6.5 MB | scratch, after the chat measurement text is checked | n/a |
| `~/npc-x-r1-work` and the `npc-x-r1-*.log` | `docs/chat/status.md` line 813 | 7.3 MB | scratch, after the same check | n/a |
| round folders `npc-nd500-r9` to `r22` and `-work`, `npc-nd100-r8` to `r14`, `npc-r4/r5/r7`, `npc-host-r1*`, `npc-house-r1*`, `npc-h12-build*`, `npc-d1-build*`, `npc-n100r6`, `npc-rec-work`, `npc-plan-t`, `npc-docfacts`, `npc-scratch` | not named in tracked files, except where listed above | together about 4.4 GB for all `npc-*` (the largest: r18 1.5 GB, r19 1.9 GB, r20 1.6 GB, r21 1.9 GB, r22 1.6 GB, host-r1 471 MB, house-r1 478 MB; those are build folders) | scratch | each is a build folder or work folder of one finished agent round; phase 10 todo 5 deletes them after todos 1 and 2. The agent that owns a round (house-r1 and later, and the open cards) names its own folder |

The environment variables that tests need (`NDLINK_PLANC_LIB`, `NDLINK_MON_LIB`, `NDLINK_XMP_LIB`,
`NDLINK_SCREEN_LIB`, `NDLINK_VTM_LIB`, `ND500X`, `SINTRAN_ROOT`, `ND100X`, `PLANC_SINTRAN_ROOT`, `PLANC_SINTRAN_USER`)
are read by `src/ndlink/tests/e2e_nd500.c`, `e2e_chat.c`, `runtime/planc_mon_ndmon.c` and the oracle scripts. When one
is missing the test says NOT RUN; that is not a pass.
`tools/run-gates.sh [--nd100] [BUILD_DIR]` builds the whole tree, sets these variables to their usual places (a variable that is already set is kept), runs every gate and names each one that was NOT RUN; its exit status is 0 only when all ran and passed, 1 for a failure, 2 when all that ran passed but one was NOT RUN (e2e_nd100 without --nd100 counts), 3 when the build failed.

Not measured: `ND500X`, `ND100X` and `ndtool` (the emulators and tool, in sibling repositories and not part of this one).

## 2. `.gitignore`

Before: `oracle-out/`, `build/`, `SCRATCH/`, `/nd100-work/`. `build/win` and `build/win-debug` were already covered by
`build/` (checked with `git check-ignore -v`). `vscode/*.vsix` was covered by `vscode/.gitignore` (`*.vsix`).
`tools/**/__pycache__` was NOT covered.

Added to `.gitignore`: `build/win/`, `build/win-debug/` (named so nobody drops them), `vscode/*.vsix`, `__pycache__/`,
`*.pyc`. Checked with `git check-ignore -v`: all five new patterns match.

**Found, not touched:** three byte-code files are already tracked, so the new ignore does not hide them:

- `tools/host/__pycache__/screen-diff.cpython-310.pyc`
- `tools/oracle/nd100-diff/__pycache__/imgcmp.cpython-310.pyc`
- `tools/oracle/probes100/__pycache__/genp1.cpython-310.pyc`

Remove them from the index with `git rm --cached` (the files can stay on disk). Owner step.

Also on disk and not ignored: `vscode/planc-0.1.0.vsix` is ignored by `vscode/.gitignore` (fine); `vscode/node_modules`
and `vscode/out` likewise.

## 3. Drive letters and home paths in tracked files

Tool: `tools/check-paths.sh` (looks at `git ls-files` except `external/`; exit 1 when it finds a hit). First run, before
the fixes: 5 real hits in 3 files, plus one allowed example. After the fixes: 0 hits.

| file | what it was | action |
|---|---|---|
| the project skill file (`skills/nd-lang/SKILL.md`) line 332 to 333 | the trap that a file tool given a `/mnt/e/...` path makes a folder `E:\mnt\e\...` | text kept, written as `/mnt/<drive>/...` |
| the project skill file (`skills/nd-lang/SKILL.md`) line 696 | `/mnt/c/...` path and `/c/...` in a Git Bash note | written as `/mnt/<drive>/...` and `/<drive>/...` |
| `BUGS.md` H-series entry near line 1560 | the diagnostic of `tests/tools/test_lsp.c:143` loses `E:` | worded as "the drive letter" |
| `BUGS.md` line 1568 | `build/` seen from WSL as `/mnt/e/...` | written as `/mnt/<drive>/` |
| `src/lsp/server.c` line 227 | a comment example of a file URI, `file:///c%3A/Source/A.PLNC` to `c:/Source/A.PLNC` | left: it is an example of the rule the code implements, not a location. The script lists it in its head comment as allowed |

Looked at and not a path: the lower-case name `ronny` in `tests/corpus/ndinsight/CHATSV.PLNC` line 4891 and its listing
(program text of the real chat source, and a real object listing; must not be edited). Code and scripts that need a path
use `$HOME`, `~`, or variables (`SINTRAN_ROOT`, `ND500X`); no code or script hit was found, so nothing was left as a
code exception.

Not in scope of the script: untracked files, and `external/ndmonlib` (a submodule).

## 4. Stray entries in the checkout root (not deleted; for the owner)

| entry | what is in it | which tool probably made it | tracked? |
|---|---|---|---|
| `C:Usersronny/` | a chain of empty folders `C:Usersronny/npc-nd100-r11-work/orc/`, 0 bytes, made 2026-10-12 15:57 | a script run from Git Bash or PowerShell that wrote `C:\Users\ronny\npc-nd100-r11-work\orc` with the backslashes lost (the name matches the work folder of the ND-100 round r11, `npc-nd100-r11-work`). Not verified which script | untracked, not ignored |
| `SCRATCH/` | one empty folder, 2026-10-12 22:26 | the emulator, when a probe opens the file `SCRATCH64` (the comment in `.gitignore` says so; `runtime/planc_mon_ndmon.c` line 398 says ndmonlib makes a directory SCRATCH in the root) | ignored by `.gitignore` already |
| `out/` | one empty folder `out/MX2/`, 2026-10-12 09:06 | a probe run of `MX2` (an ND-100 module probe, `docs/be-nd100/place-patterns.md`) with an output folder named `out`. Not verified which script | untracked, not ignored |

All three are empty. Git does not track empty folders, so `git status` shows them only as clutter when they hold
files. Removal and the question of ignoring `/out/` and `C:Usersronny/` are the owner's.

## 5. Left for other cards

- Phase 10 todo 1 (script that makes the private root), todo 2 (move the chat scripts: 18 files in `~/npc-chat/scripts`,
  `sin/*.sh`, `tn.py` and `decode.py` outside), todo 4 (one set-up page), todo 5 (delete round folders) are not done.
- Sizes of `XMP-500-B02.NRF` and `INTERF.NRF` were not measured.
- Q16 (which Norsk Data files stay committed) decides the "in repo" rows.
