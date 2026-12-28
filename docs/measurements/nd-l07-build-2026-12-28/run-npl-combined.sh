#!/usr/bin/env bash
# Real NPL-1896D (ND-100 oracle lane) on the LZ probes: listing and object written to ONE file
# (@DEV ,"X:MAC","X:MAC" and the unquoted second form), the way ND's build made the S3VS listings
# (MAC manual ND-60.096.01 4.2.10.5: "@DEV INPUT, OBJECT, OBJECT"). LZ3 is the control (two files).
# Run from the repository root:  bash docs/measurements/nd-l07-build-2026-12-28/run-npl-combined.sh
set -u
D=docs/measurements/nd-l07-build-2026-12-28/probes
ORACLE_ALL_FILES=1 bash tools/oracle/npl-oracle.sh --batch "$D/run1" "$D/LZ1.npl" "$D/LZ2.npl" "$D/LZ3.npl" </dev/null
echo "exit $?"
