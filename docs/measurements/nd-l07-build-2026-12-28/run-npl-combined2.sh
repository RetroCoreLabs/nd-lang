#!/usr/bin/env bash
# Real NPL-1896D: LZ4 = CC-P2-COMMON lines 4-47 (copy in nd-l07-marks-2026-12-27/probes/CCB01.npl) with
# JMP 8BACS first, listing and object on ONE file; LZ5 = the same text, the usual two files (control).
# Run from the repository root.
set -u
D=docs/measurements/nd-l07-build-2026-12-28/probes
ORACLE_ALL_FILES=1 bash tools/oracle/npl-oracle.sh --batch "$D/run2" "$D/LZ4.npl" "$D/LZ5.npl" </dev/null
echo "exit $?"
