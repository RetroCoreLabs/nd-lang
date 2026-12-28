#!/usr/bin/env bash
# The combined texts (listing + object in one file, written by the real NPL) through the real assembler:
# ORACLE_MAC=2 makes NAME:BRF. Usage: run-mac-combined.sh MAC|DMAC <out-dir under probes> <file.mac>...
# (MAC = FMAC-1408D, DMAC = DMAC-1915F:BPUN). Run from the repository root.
set -u
D=docs/measurements/nd-l07-build-2026-12-28/probes
A="$1"; shift; OUT="$1"; shift
ORACLE_MAC=2 ORACLE_ASM="$A" bash tools/oracle/npl-oracle.sh --batch "$D/$OUT" "$@" </dev/null
echo "exit $?"
