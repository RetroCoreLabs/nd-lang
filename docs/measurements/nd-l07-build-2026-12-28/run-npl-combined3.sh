#!/usr/bin/env bash
# Real NPL-1896D, listing and object on ONE file. LZ6: a false "8ZZZZ region whose first NPL line holds a quoted
# name ("9LTBP", never defined). LZ8: the same under "-8ZZZZ with 8ZZZZ a mark. LZ9: the quoted name is a defined
# INTEGER. LZ7: CC-P2-COMMON lines 4-47 with NO JMP 8BACS (8BACS not a mark). Run from the repository root.
set -u
D=docs/measurements/nd-l07-build-2026-12-28/probes
ORACLE_ALL_FILES=1 bash tools/oracle/npl-oracle.sh --batch "$D/run3" "$D/LZ6.npl" "$D/LZ7.npl" "$D/LZ8.npl" "$D/LZ9.npl" </dev/null
echo "exit $?"
