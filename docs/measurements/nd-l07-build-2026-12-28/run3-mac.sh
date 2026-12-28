#!/usr/bin/env bash
# The run3 texts through FMAC and DMAC-1915F. N = the combined text the real NPL wrote, C = the same with the
# listing lines (starting with %) taken out. Run from the repository root.
set -u
D=docs/measurements/nd-l07-build-2026-12-28
P="$D/probes"
for a in MAC DMAC; do
bash "$D/run-mac-combined.sh" "$a" "mac3-$a" "$P/LZ6N.mac" "$P/LZ6C.mac" "$P/LZ7N.mac" "$P/LZ7C.mac" "$P/LZ8N.mac" "$P/LZ8C.mac" "$P/LZ9N.mac" "$P/LZ9C.mac"
done
