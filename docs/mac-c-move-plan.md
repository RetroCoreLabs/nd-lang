# Plan: move mac-c into nd-lang, TSS keeps building

**Rule that decides everything:** TSS must build and pass at every commit of TSS that anyone can check out. TSS is only switched to
the new place when the new place has been proved equal; until then the old copy stays.

## What is there today (read from the TSS repository, checked again 2026-10-15)

- `TSS/mac-c/` holds 27 tracked files: the assembler in `src/` (`mac_*.c`, `mac.h`, `mac_internal.h`, `main.c`), `tests/test_mac.c`,
  one `Makefile`, `README.md`, and `scripts/` (`build/`, `verify/`, `attic/`).
- It is C99, built with `gcc -std=c99 -Wall -Wextra -O2`. Its unit test binary prints `732 passed, 0 failed`; that number was measured
  on 2026-10-15 both with the TSS `Makefile` in WSL and with the Windows MinGW gcc 16.2 (same sources, plain `gcc` line). The sources
  use no POSIX-only header or call (checked for `unistd.h`, `sys/`, `getopt`, `mkdir`, `dirent`, `strdup`, `popen`: none). The tests
  write their scratch files `mac_test_*` into the current directory and remove them again (none left after a run).
- The repository is python-free by decision (`mac-c/README.md`); no python in anything that stays in TSS.
- The assembler core is generic (MAC for ND-100 style text). The scripts are NOT: they `cd` to `mac-c/` and reach out with
  `../src/*.SYMB`, `../Build/`, `../reference/`, and they run the binary as `build/mac`. `check_coverage.sh` also reads `../src/*.SYMB`,
  so it is a TSS script, not a generic one.
- The TSS `mac-c/Makefile` makes every artifact target (`tss`, `drum`, `minit`, `tdump`) depend on `$(MAC)`; only `make test` and a
  script started by hand skip the relink. That is the "stale assembler" trap in the TSS docs.
- TSS depends on the folder in these places: the root `Makefile` (`$(MAKE) -C mac-c ...`, `cd mac-c && ./scripts/...`),
  `.github/workflows/release.yml` (`make build`, `make check-encoding`, `compare_asymb.sh`), `.github/workflows/docs.yml` (copies
  `mac-c/README.md` into the docs site on every push to `main`), `.gitignore` (`mac-c/build/`), `scripts/verify/verify_repo.sh`
  (wants a `mac-c/` folder with a README, runs `make` there with the default goal, then `build/test_mac` and `check_coverage.sh`), and
  seven markdown files that name `mac-c/src`: `CLAUDE.md`, `docs/MAC-ASSEMBLER.md`, `docs/PROJECT-DESCRIPTION.md`,
  `docs/TSS-ARCHITECTURE.md`, `docs/TSS-BRINGUP.md`, `docs/TSS-COMMAND-VALIDATION.md`, `mac-c/README.md` (18 lines of it describe
  the `src/` and `tests/` layout).
- History: 27 commits touch `mac-c/`; the first is the big import. `git subtree` is available (Git for Windows and WSL git 2.34.1);
  `git filter-repo` is installed in neither.
- nd-lang already has one external as a submodule (`external/ndmonlib`, url `https://github.com/RetroCoreLabs/ndmonlib.git`), so the
  pattern exists. nd-lang's `.gitignore` has `build/` without a leading slash, so `src/mac/build/` is ignored too. nd-lang has no
  CMake target named `mac` today and no GitHub workflow of its own. `tools/check-paths.sh` skips `external/` and found no
  machine path in the files that move.
- **Visibility: TSS is PUBLIC, nd-lang is PRIVATE** (`gh repo view`, 2026-10-15). `main` of TSS has no branch protection.
- TSS uses an SSH remote (`git@github.com:RetroCoreLabs/TSS.git`) and this machine has no SSH key (`Permission denied (publickey)`).
  The same repository answers over https with the `gh` credentials (`git ls-remote` works), so a push from here needs the remote set
  to `https://github.com/RetroCoreLabs/TSS.git`.
- Noticed while reading, not part of this plan: the release text in `release.yml` still names `github.com/HackerCorpLabs/nd100x`.

## The split (what goes where)

| part | goes to | why |
|---|---|---|
| `mac-c/src/`, `mac-c/tests/test_mac.c`, the assembler `Makefile` rules (`tools`, `mac`, `test_mac`, `test`, `clean`) | **nd-lang** `src/mac/` | generic assembler; nd-lang's phase 8 (BRF output) is built on it |
| `scripts/build/*`, all of `scripts/verify/*` (including `check_coverage.sh`, it reads the TSS corpus), `scripts/attic/*`, `README.md`, the artifact targets (`tss`, `drum`, `minit`, `tdump`, `artifacts`, `all`) | **stay in TSS** `mac-c/` | they name TSS files by relative path and write `../Build` |
| `Build/`, `reference/`, `src/*.SYMB` | stay in TSS | the corpus and the golden results |

nd-lang builds the assembler with CMake like its other parts (`add_subdirectory(src/mac)`, test name `mac_unit`, run with
`WORKING_DIRECTORY` set to the binary dir because the tests write `mac_test_*` files where they run) AND keeps a plain `Makefile`
there, because TSS's whole workflow is `make` in WSL with nothing else installed.

## How TSS keeps building

1. TSS adds `external/nd-lang` as a submodule, pinned to a commit (url `https://github.com/RetroCoreLabs/nd-lang.git`).
2. `TSS/mac-c/` stays as a thin folder: its `Makefile` keeps the same goals (`tools` as the default, `test`, `tss`, `drum`, `minit`,
   `tdump`, `artifacts`, `all`, `clean`) and gets them by running
   `$(MAKE) -C ../external/nd-lang/src/mac BUILDDIR=$(abspath build) <goal>` (absolute, because of `-C`), so both binaries are still
   `mac-c/build/mac` and `mac-c/build/test_mac`, and every script, the root `Makefile`, `verify_repo.sh` and `.gitignore` keep their
   paths unchanged. The artifact targets depend on a phony `mac` goal that always recurses, so they always relink (no stale assembler).
   `make build` stops with a clear message when `../external/nd-lang/src/mac/Makefile` is missing (clone without submodules).
3. `check_coverage.sh` reads `src/mac.h`, `src/mac_*.c` and `tests/test_mac.c` through a variable that points at
   `../external/nd-lang/src/mac`; the corpus part keeps `../src/*.SYMB`.
4. `release.yml` checks out with `submodules: recursive` and, while nd-lang is private, a read token. `docs.yml` needs no submodule
   (it copies markdown only), but `mac-c/README.md` is published by it, so that README must be rewritten in the same TSS commit.
5. TSS docs: the seven files above get the new place of the source (`external/nd-lang/src/mac`); `mac-c/README.md` describes the thin
   folder and the submodule.

## Steps, in order (each step ends with a check; stop at the first red one)

1. **nd-lang: bring the code in with its history.** In a clone of TSS, `git subtree split --prefix=mac-c` (this takes the whole folder;
   `filter-repo` is not installed). Add the result under `src/mac/` (`git subtree add --prefix=src/mac`), then one commit removes
   `scripts/` and `README.md` from `src/mac/` (they stay in TSS). *Check:* `make -C src/mac test` says 732 passed, 0 failed.
2. **nd-lang: make the Makefile independent.** Take the artifact targets out of it; leave `tools`, `mac`, `test_mac`, `test`, `clean`,
   with `BUILDDIR` as a variable that may be absolute. Add `CMakeLists.txt` for the same sources (`mac`, `mac_unit_tests`, test
   `mac_unit`). *Check:* nd-lang ctest in WSL and `build.bat test` on Windows both pass; `tools/check-paths.sh` says 0 hits.
3. **nd-lang: commit and push.** Note the commit id; this is the pin. *Check:* `git remote -v` shows RetroCoreLabs/nd-lang before the push.
4. **TSS, on a branch:** add the submodule at that pin, replace `mac-c/src`, `mac-c/tests` and the old `Makefile` with the thin
   `Makefile`; fix `check_coverage.sh`; rewrite `mac-c/README.md`; update the seven docs. *Check, all from a fresh clone with
   `--recurse-submodules`:* `make build` (732 tests, all artifacts), `make check-encoding`, `make golden` (compare against
   `reference/ASYMB.SYMB` and `BSYMB.SYMB`), `make verify-repo`, and `git status` clean (the tracked `Build/` files must come out
   byte-equal, they are tracked on purpose).
5. **TSS: workflow.** Add `submodules: recursive` and the token; push the branch (https remote) and run the `release` workflow by hand
   (`workflow_dispatch`) on it. *Check:* it passes.
6. **TSS: merge** only after 4 and 5 are red-free. `main` has no protection, so nothing enforces these checks but this plan.
7. **nd-lang docs:** `docs/PLAN.md` / `docs/npl/plan.md` phase 8 now reads "BRF output in `src/mac`, this repository".
8. **Later pin bumps:** every time TSS moves its pin (phase 8 will change the assembler), step 4's checks run again before the bump is merged.

## Risks and how each is handled

- **Public TSS, private nd-lang.** Until nd-lang is public, anyone who clones TSS gets a submodule they cannot fetch, and TSS does not
  build for them. The release workflow can be given a token; the public cannot. This is the one item that is not solved inside this plan;
  see decision 4.
- **The stale-binary trap.** Handled by the phony `mac` goal (item 2 above) and by keeping `check-encoding`.
- **A TSS clone without submodules gets an empty folder.** Say so in TSS `README.md` (`git clone --recurse-submodules`) and let `make
  build` stop with a clear message (item 2 above).
- **Pushing TSS from this machine.** No SSH key here; the remote must be set to https first (decision 5), or the owner pushes.
- **Two copies out of step.** Between steps 3 and 6 the old copy in TSS still builds; do not change the assembler in either place in
  that window.
- **Windows:** measured, not promised: the sources build with MinGW gcc 16.2 and pass 732 checks. The scripts stay POSIX and stay in TSS.
- **The 732 in TSS text.** `CLAUDE.md` and the root `Makefile` help text say "732 assertions"; the pin keeps that true until a bump.

## Not tested yet (assumptions, marked as such)

- A fresh `git clone --recurse-submodules` of TSS on the owner's machine fetches the private nd-lang with the `gh` credential manager.
- `actions/checkout` with a token can fetch a private submodule from a public repository's workflow (step 5 is where this is proved).
- `git subtree split` on these 27 commits gives a tree whose `make test` passes (step 1 is where this is proved).

## Decisions (owner, 2026-10-15)

0. Name inside nd-lang: `src/mac` (the folder is named after the language, like `src/npl`); the binary stays `mac`. TSS keeps its folder `mac-c/` as the thin wrapper, so no TSS path changes.
1. The split is right: assembler to nd-lang, TSS scripts and artifact builds stay in TSS.
2. nd-lang is made public when PLANC, NPL and MAC are done. Until then it is private, so the TSS release workflow needs a read token for the submodule (interim); step 5 uses it. When nd-lang goes public the token is removed.
3. The history of the moved paths moves with the code (step 1 as written).
4. Steps 1 to 3 (the nd-lang side) go ahead now; TSS is switched (steps 4 to 8) only when nd-lang is public, so a public clone of TSS always builds. Two copies in the meantime; no assembler change in either place in that window.
5. No push to TSS yet (owner 2026-10-15). How the TSS branch is pushed is decided when step 4 starts.

Steps 1 to 3 done 2026-10-15: the assembler is in `src/mac` with its 27 commits of history; `mac_unit` 732 passed in WSL (Debug) and on Windows (MinGW, Release). **The pin for TSS is commit `074744d` of nd-lang.** Steps 4 to 8 wait for nd-lang to be public (decision 4); their todos are in `docs/plan-npl-mac-editor.md` phase 6.
