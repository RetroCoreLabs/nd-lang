#!/usr/bin/env bash
# check-paths.sh - list every drive letter, WSL mount path or home path inside the tracked
# files of this repository. The house rule is: no machine-specific path in a file here
# (a sibling repository is named, not located; a home folder is written ~ or $HOME).
#
# Use:    tools/check-paths.sh          run from anywhere inside the checkout
# Result: one line per hit (file:line:text) and the count; exit 0 when there is none,
#         exit 1 when there is at least one.
# Looks at: files from `git ls-files`, except external/ (a submodule of somebody else).
# Patterns: X:\ or X:/ followed by a name (a drive), /mnt/<letter>, /home/<name>,
#           /Users/, and a folder named C:Users... (a Windows path with its slashes lost).
# Known and allowed: the example "c:/Source" in src/planc/lsp/server.c (it shows how a file
#           URI turns into a path; it is not a real location).
# The pattern skips "%s:\n" style text of C format strings: a letter in front of the
# colon must not follow a word character, a backslash or a percent sign.
set -u
cd "$(git rev-parse --show-toplevel)" || exit 2
hits=$(git ls-files -z | grep -zv '^external/' | xargs -0 grep -InE \
  '(^|[^A-Za-z0-9_\%])[A-Za-z]:[\/][A-Za-z$.]|/home/[A-Za-z]+|/mnt/[a-z](/|$|\.)|/Users/|C:Users' \
  2>/dev/null | grep -v 'c:/Source/A.PLNC' | grep -v '^tools/check-paths.sh:')
if [ -n "$hits" ]; then
  printf '%s\n' "$hits"
  printf '%s hit(s)\n' "$(printf '%s\n' "$hits" | wc -l)"
  exit 1
fi
echo "0 hits"
