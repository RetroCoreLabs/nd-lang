#!/usr/bin/env bash
# cmp-lzd.sh WORK-DIR: for every probe run by run-lzd.sh under WORK-DIR, copy the BRF and the transcript into
# probes/sdmacg-NAME/, write DMACG-NAME.groups, and say whether it equals MAC-NAME.groups (FMAC-1408D) and
# DMAC-NAME.groups (DMAC-1915F). Run from the repository root (WSL).
set -u
D=docs/measurements/nd-l07-build-2026-12-28/probes
G=docs/measurements/nd-source-shifts-2026-12-26/brfgroups.py
for o in "$1"/*/run; do
    n="$(basename "$(dirname "$o")")"
    mkdir -p "$D/sdmacg-$n"
    cp "$o/transcript.txt" "$D/sdmacg-$n/transcript.txt"
    if [ -f "$o/back/$n.BRF" ]; then
        cp "$o/back/$n.BRF" "$D/sdmacg-$n/$n.BRF"
        python3 "$G" "$o/back/$n.BRF" > "$D/DMACG-$n.groups"
        r="$n: $(stat -c %s "$o/back/$n.BRF") bytes"
        for a in MAC DMAC; do
            if [ -f "$D/$a-$n.groups" ]; then
                if cmp -s "$D/$a-$n.groups" "$D/DMACG-$n.groups"; then r="$r, = $a"; else r="$r, DIFFERS from $a"; fi
            fi
        done
        echo "$r"
    else
        echo "$n: no BRF"
    fi
done
