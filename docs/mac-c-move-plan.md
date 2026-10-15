# Plan: move mac-c into nd-lang, TSS keeps building

**Rule that decides everything:** TSS must build and pass at every commit of TSS that anyone can check out. TSS is only switched to
the new place when the new place has been proved equal; until then the old copy stays.

## What is there today (read from the TSS repository, 2026-10-15)

- `TSS/mac-c/` holds 27 tracked files, 804 KB: the assembler in `src/` (`mac_*.c`, `main.c`), `tests/test_mac.c`, one `Makefile`, and
  `scripts/` (`build/`, `verify/`, `attic/`).
- It is C99, built with `gcc -std=c99 -Wall -Wextra`, with its own unit test binary (732 checks) and no python (a decision in its README).
- The assembler core is generic (MAC for ND-100/ND-500 style text). The scripts are NOT: they reach out of `mac-c/` to the TSS files
  with `../src/*.SYMB`, `../Build/`, `../reference/` and write the artifacts there.
- TSS depends on it in four places: the root `Makefile` (`$(MAKE) -C mac-c ...`, `cd mac-c && ./scripts/...`), `.github/workflows/release.yml`
  (`make build`, `compare_asymb.sh`), `.gitignore` (`mac-c/build/`), and docs (`CLAUDE.md`, `docs/MAC-ASSEMBLER.md`, `Build/README.md`, ...).
- nd-lang already has one external as a submodule (`external/ndmonlib`, url `https://github.com/RetroCoreLabs/ndmonlib.git`), so the
  pattern exists. TSS uses an SSH remote (`git@github.com:RetroCoreLabs/TSS.git`); the build machine had no SSH key.

## The split (what goes where)

| part | goes to | why |
|---|---|---|
| `mac-c/src/`, `mac-c/tests/test_mac.c`, `mac_permsym.c` generator note, `scripts/verify/check_coverage.sh`, the assembler `Makefile` rules (`mac`, `test_mac`, `test`, `clean`) | **nd-lang** `src/mac/` | generic assembler; nd-lang's phase 8 (BRF output) is built on it |
| `scripts/build/*`, `scripts/verify/{compare_asymb,cmp_syms,first_divergence,macimg_info,verify_repo}.sh`, `scripts/attic/*`, the artifact targets (`tss`, `drum`, `minit`, `tdump`) | **stay in TSS** | they name TSS files by relative path and write `../Build` |
| `Build/`, `reference/`, `src/*.SYMB` | stay in TSS | the corpus and the golden results |

nd-lang builds mac-c with CMake like its other parts (`add_subdirectory(src/mac)`) AND keeps a plain `Makefile` there, because TSS's
whole workflow is `make` in WSL with nothing else installed.

## How TSS keeps building

1. TSS adds `external/nd-lang` as a submodule, pinned to a commit (url `https://github.com/RetroCoreLabs/nd-lang.git`).
2. `TSS/mac-c/` stays as a thin folder: its `Makefile` runs `$(MAKE) -C ../external/nd-lang/src/mac BUILDDIR=<TSS>/mac-c/build` so the
   binary is still `mac-c/build/mac`, and every script, the root `Makefile` and `.gitignore` keep their paths unchanged. The TSS scripts
   stay in `TSS/mac-c/scripts/`.
3. `release.yml` checks out with `submodules: recursive` (and the same in any other workflow).
4. TSS docs get one sentence each: where the assembler's source now lives (the five docs that say `mac-c/src`).

## Steps, in order (each step ends with a check; stop at the first red one)

1. **nd-lang: bring the code in with its history.** In a clone of TSS, `git subtree split` (or `git filter-repo --path mac-c/src --path mac-c/tests ...`)
   to get the history of the moved paths; merge it into nd-lang under `src/mac/`. *Check:* `make -C src/mac test` says 732 passed, 0 failed.
2. **nd-lang: make the Makefile independent.** Take the artifact targets out of it; leave `mac`, `test_mac`, `test`, `clean`, with `BUILDDIR`
   as a variable. Add `CMakeLists.txt` for the same sources. *Check:* both builds give the same `mac`; nd-lang ctest still passes.
3. **nd-lang: commit and push.** Note the commit id; this is the pin. *Check:* `git remote -v` shows RetroCoreLabs/nd-lang before the push.
4. **TSS, on a branch:** add the submodule at that pin, replace `mac-c/src` and `mac-c/tests` with the thin `Makefile` described above.
   *Check, all from a fresh clone with `--recurse-submodules`:* `make build` (732 tests, all artifacts), `make check-encoding`,
   `compare_asymb.sh` against `reference/ASYMB.SYMB` and `BSYMB.SYMB`, `mac-c/scripts/verify/verify_repo.sh`, and `git status` clean
   (the tracked `Build/` files must come out byte-equal, they are tracked on purpose).
5. **TSS: workflow.** Add `submodules: recursive`; run the `release` workflow by hand (`workflow_dispatch`) on the branch. *Check:* it passes.
6. **TSS: merge** only after 4 and 5 are red-free. Then delete nothing else; the moved sources are gone from TSS because step 4 removed them.
7. **Docs:** nd-lang `docs/PLAN.md` / `docs/npl/plan.md` phase 8 now reads "BRF output in `src/mac`, this repository"; TSS `CLAUDE.md`
   and `docs/MAC-ASSEMBLER.md` point at `external/nd-lang/src/mac`.

## Risks and how each is handled

- **The stale-binary trap** (documented in TSS: `make test` does not relink `mac-c`). Keep the rule that `make build` relinks, and keep
  `check-encoding`; the thin Makefile must make the artifacts depend on the real `mac` target.
- **A TSS clone without submodules gets an empty folder.** Say so in TSS `README.md` (`git clone --recurse-submodules`) and make `make build`
  stop with a clear message if `external/nd-lang/src/mac` is empty.
- **SSH vs https.** TSS is cloned over SSH, the submodule over https; a private nd-lang needs a token in CI. The nd-lang repo is private
  today (seen with `gh repo view`), so the release workflow needs a read token for the submodule (`actions/checkout` with `token:`) or the
  repo must be made readable. **This needs your decision before step 5.**
- **Two copies out of step.** Between steps 3 and 6 the old copy in TSS still builds; do not change mac-c in either place in that window.
- **Windows:** mac-c has only been built with gcc in WSL. nd-lang's Windows build (MinGW, `build.bat`) will compile it too; the
  scripts stay POSIX and stay in TSS, so nothing about Windows is promised.
- **Naming:** `docs/NAMING.md` (RetroCore.*) is for C# packages; the C folder name `mac-c` stays.

## Decisions (owner, 2026-10-15)

0. Name inside nd-lang: `src/mac` (the folder is named after the language, like `src/npl`); the binary stays `mac`. TSS keeps its folder `mac-c/` as the thin wrapper, so no TSS path changes.
1. The split is right: assembler to nd-lang, TSS scripts and artifact builds stay in TSS.
2. nd-lang is made public when PLANC, NPL and MAC are done. Until then it is private, so the TSS release workflow needs a read token for the submodule (interim); step 5 uses it. When nd-lang goes public the token is removed.
3. The history of the moved paths moves with the code (step 1 as written).

Not started. The move itself is a separate go-ahead.
