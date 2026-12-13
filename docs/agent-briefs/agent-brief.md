Task: bring the C code of ONE directory of the nd-lang repository (a PLANC compiler in C) to the house C
coding standard, without changing what any program built from it does.

Read first, in this order:
1. the c-coding-standard skill (SKILL.md)  (in the skills folder)
2. the c-coding-standard skill, reference/tooling.md  (flags, clang-tidy)
3. docs/PLAN.md top and the CMakeLists.txt of your directory.

Your directory and files are given at the end. The format-only commit (clang-format, Allman braces,
InsertBraces, 100 columns) is already in your tree. Do NOT run clang-format over whole files again unless
you changed them. Run it on the lines or functions you rewrite: ~/.local/bin/clang-format -i --style=file
(use --assume-filename=x.c for .inc files).

Hard rules for this job:
- Behaviour must not change. Every output (diagnostics text, assembler text, bytes, exit codes) stays the same.
  The tests are the guard; run them (below) before every commit and read the numbers.
- Touch only your directory. Never edit src/npl/compiler, src/npl/lsp, src/mac, vscode-npl, tests/npl, tools/npl,
  docs/npl, external/ or generated *_protos.h files.
- Do not rename public functions, types or macros that other directories use unless you also fix every user in
  YOUR directory only; if a rename needs edits elsewhere, do not do it - list it in your report instead.
- Repo files: no AI name, no co-author trailer, no drive letters or home paths, comments state facts and
  sources only, plain short words, ASCII only.
- No workarounds: if a rule cannot be met without changing behaviour, leave the code and list it in the report
  with the file, line and reason. Never silence a warning with a cast or a pragma just to make it go.
- Commit in your worktree with explicit paths (git add <paths>; git commit -m ... -- <paths>); never leave
  anything staged; never push. One commit per rule family so each can be reverted alone.

What to fix (rule numbers from the standard):
- 8.4 banned calls: strcpy, strcat, sprintf, vsprintf, strncpy, atoi/atol/atof, gets, alloca, system ->
  snprintf, bounded copies that always terminate, strtol/strtoul/strtod with end pointer check.
- 7.4 exit/abort/_Exit in library code (not main and not the frontends): return an error instead, and make
  the caller handle it. If that changes behaviour, report it instead.
- 6.9 / 6.10 prototypes: (void) for no parameters; every non-static function declared in its header;
  4.6 make everything that is not API static.
- 3.3 no extern in .c files; 5.1/5.2 fixed-width types where the width matters (not for plain counters);
  5.9 const on pointer parameters and tables that are not written; 6.1 no assignment in a condition;
  6.2 parenthesise mixed operators; 6.5 no VLAs; 6.7 no commented-out code; 1.5 ASCII, LF, no tabs.
- 2.7 every switch has a default; fall-through marked with a comment.
- 8.1/8.3 allocation results checked; realloc through a temporary.
- 7.1 functions over 100 lines or over 6 parameters: report them, do not split them unless trivial.
- 11.2 Doxygen blocks on non-static functions in headers: add where missing (brief, params, return).
- Compile your directory's code with the Tier A flags (-Wall -Wextra -Wformat=2 -Wimplicit-fallthrough
  -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition -Wshadow -Wpointer-arith -Wundef -Wvla
  -Wwrite-strings) and fix the warnings that are real; list the ones you leave.
- Lines over 100 columns that clang-format left (long comments, long strings): wrap comments by hand.
- Hand-aligned tables that clang-format spoiled: restore with // clang-format off / // clang-format on around
  the table, and re-run the format check on the rest.

How to build and test (WSL; the repo is on a Windows drive, builds are slow there, so copy first):
  rsync -a --exclude=.git --exclude=build --exclude=oracle-out --exclude=out <your worktree>/ ~/npc-std-<name>/
  cmake -S ~/npc-std-<name> -B ~/npc-std-<name>-build -DCMAKE_BUILD_TYPE=Debug
  make -C ~/npc-std-<name>-build -j8 planc_unit_tests planc_driver
  ~/npc-std-<name>-build/planc_unit_tests          (must say: all cases passed; read the number)
  ctest must run with </dev/null. Gated groups need the variables in docs/setup-new-machine.md section 3;
  set them and run: ctest -E "npl|mac|e2e_nd100" -j3 </dev/null  from the build directory. Compare with the
  numbers before your change (run once before you start and write the numbers down).
  Kill only processes you started, by PID, never by name. Delete your temporary files and your WSL copies when done.

Report (under 40 lines): commits made (hash + rule family), warnings fixed, what you left and why (file:line),
test numbers before and after, anything you saw that looks wrong in behaviour (do not fix it, only name it).
