#!/usr/bin/env bash
# line-length.sh - fails when a source of the PLANC screen library has a line the real PLANC-100 F
# compiler refuses.
#
# PLANC-100 F gives LINE IS TOO LONG for a line of 150 characters or more and reads 149
# (docs/measurements/planc100-f-line-limit-2026-12-09.md; probes FLN15, FLM09 and LLC, LLN, LLT, LLU, LLV in
# tests/oracle100-fe). A tab counts as the blanks it becomes. The ND-500 compiler (PLANC-500 G)
# reads up to 255, so the ND-100 limit is the one the shared library must keep.
#
# Usage: line-length.sh <runtime-dir>     (the repository's src/planc/runtime/ folder)
# Exit 0 when every line is short enough, 1 with the file, line and length of each long one.

set -u
dir="${1:?usage: line-length.sh <runtime-dir>}/screen-planc"
[ -d "$dir" ] || { echo "line-length.sh: no folder $dir" >&2; exit 1; }

limit=150 # first length PLANC-100 F refuses
bad=0
while IFS= read -r -d '' f; do
    # length of the line without its end (a CR of a CR LF file is not counted), a tab as the
    # blanks the compiler makes of it: up to the first tab stop above its column, stops 8, 14,
    # 30, 40, 50, 60, 70, 80, none past the last (src/planc/fe/lexer.c tab_stop_after)
    out=$(awk -v lim="$limit" '
        BEGIN { n = split("8 14 30 40 50 60 70 80", stop, " ") }
        {
            sub(/\r$/, "")
            v = 0
            for (i = 1; i <= length($0); i++) {
                if (substr($0, i, 1) == "\t") {
                    for (k = 1; k <= n; k++) if (stop[k] > v + 1) { v = stop[k] - 1; break }
                } else {
                    v++
                }
            }
            if (v >= lim) printf "%s:%d: %d characters\n", FILENAME, FNR, v
        }' "$f")
    if [ -n "$out" ]; then
        printf '%s\n' "$out"
        bad=1
    fi
done < <(find "$dir" -type f \( -name '*.PLNC' -o -name '*.DEFS' \) -print0)

if [ "$bad" -ne 0 ]; then
    echo "line-length.sh: lines of $limit characters or more: PLANC-100 F says LINE IS TOO LONG" >&2
    exit 1
fi
echo "line-length.sh: every line of $dir is under $limit characters"
exit 0
