#!/usr/bin/env bash
# Does the real assembler print skipped regions in )9SLPL mode, and with which addresses? The NPL source moves its
# object to a scratch file (@DEV ,,"LZTn:MAC"), then sends listing AND object to NAME:MAC (@DEV ,NAME:MAC,NAME:MAC)
# and asks for )9SLPL with a * line. ORACLE_MAC=1 then assembles NAME:MAC with the listing to NAME:LST.
# Argument: MAC or DMAC. Run from the repository root.
set -u
D=docs/measurements/nd-l07-build-2026-12-28/probes
ORACLE_MAC=1 ORACLE_ASM="$1" bash tools/oracle/npl-oracle.sh --batch "$D/slpl-$1" "$D/LZ10.npl" "$D/LZ12.npl" "$D/LZ13.npl" </dev/null
echo "exit $?"
