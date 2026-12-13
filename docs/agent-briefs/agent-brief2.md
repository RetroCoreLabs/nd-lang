Task: second round of the house C coding standard for the nd-lang repository (a PLANC compiler in C).

Read first: the brief of round one (same folder: agent-brief.md) - its hard rules, build and test recipe and report
form all apply to you unchanged - and the c-coding-standard skill (SKILL.md).

THIS ROUND, only these rules:
- 2.4 one declaration per line (also one declarator per declaration: "int a, b;" becomes two lines; keep
  initialisers; arrays and pointers declared as "char *p, buf[8];" are split too). Use clang-tidy with
  readability-isolate-declaration --fix if it works on the file (compile_commands.json: cmake -DCMAKE_EXPORT_COMPILE_COMMANDS=ON in
  your WSL build; clang-tidy is ~/.local/bin/clang-tidy), then read every changed hunk. Where the tool breaks a
  macro, a for-header or a struct member list, fix by hand. Do not touch declarations inside macros.
- 5.2 fixed-width types instead of long / unsigned long / unsigned short / short used as DATA types. Rules for this:
  a value that is printed with %ld/%lu keeps its printf format working: change both together (use PRId64/PRIu64
  from <inttypes.h> or a cast to a wider fixed type in the printf call). A struct field that is public API read from
  other directories: change it and fix every reader in YOUR directories; if a reader is in a directory you do not own
  (src/npl/compiler*, src/mac, vscode-npl, external/), leave the field and list it. On Windows long is 32 bits and on Linux 64:
  where a value can exceed 32 bits (file offsets, 64-bit sums) use int64_t/uint64_t; where 32 bits is the real width
  use int32_t/uint32_t; indexes and sizes use size_t or ptrdiff_t. State the choice in the commit message per file.
  Do not change `long` inside comments or string literals, and do not rename anything.
- 8.4 system(): replace with a small helper that runs a program with arguments and no shell (posix_spawnp / fork+execvp
  on POSIX; CreateProcess is not needed - these tests run in WSL/Linux, and the repo already says so in
  docs/setup-new-machine.md section 3). If a command needs a redirection, open the file in the helper and pass it to the child
  (dup2 in the child). Put the helper in one place per test directory, not copy-pasted. Exit status and the output files
  must stay the same.

Which rules apply to you is stated at the end of your prompt; do not do rules not listed for you.

Commit one rule per commit (isolate declarations; fixed-width types; system) with explicit paths. Verify with the
full tests before every commit: planc_unit_tests 202 of 202, and from the build directory with the gate variables of
docs/setup-new-machine.md section 3: ctest -E "npl|mac|e2e_nd100" -j3 </dev/null must say 22 of 22. Build the WHOLE tree
(make -j8, read the exit code) - a stale binary once made a broken tree look green. Also give the Tier A flags on your
files (zero warnings stay zero).
Your worktree may start behind master; first run: git merge --ff-only master  (master has everything).

Extra rules for round 2 (all agents run at the same time on disjoint directories):
- Touch only the directories named for you. A struct field or function in a header that other directories read or call: do NOT change its type (list it in your report instead); change only things whose every user is inside your directories.
- Do not touch src/npl/compiler, src/npl/lsp, src/mac, vscode-npl, tests/npl, tools/npl, docs/npl, external/.
- Stop rule: one pass per rule, then report under 30 lines. No second round, no splitting of long functions.
- No AI name and no co-author trailer in commits. Never push. Leave nothing staged. Delete your WSL copies when done.
