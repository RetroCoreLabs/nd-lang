#!/usr/bin/env bash
# object-check.sh - phase 5 of docs/npl/plan.md: the object check of the NPL compiler.
#
#   tools/npl/object-check.sh OURS_DIR REAL_DIR OUT_DIR
#
# OURS_DIR holds NAME.mac texts written by our compiler (tools/npl/make-ours-mac.py), REAL_DIR the
# NAME.mac texts the real compiler wrote (the goldens in tests/npl/probes). Each set goes through the
# real MAC assembler on the oracle (npl-oracle.sh with ORACLE_MAC=2: NAME:MAC between )9BEG and
# )9END )9EOF, then )9ASSM NAME:MAC,,"NAME:BRF"), one boot per set, and the two BRF files of every
# name are compared byte for byte. MAC must report 000000 DIAGNOSTICS for both.
# Prints one line per name and the count "N equal, M not equal"; exit 1 when M is not 0.
# Runs under Linux/WSL where the oracle runs (see tools/oracle/README.md).
set -u
here="$(cd "$(dirname "$0")" && pwd)"
[ $# -eq 3 ] || { echo "usage: object-check.sh OURS_DIR REAL_DIR OUT_DIR" >&2; exit 2; }
ours="$1"; real="$2"; out="$3"
mkdir -p "$out/ours" "$out/real" || exit 2
set -- "$ours"/*.mac
[ -f "$1" ] || { echo "object-check: no .mac files in $ours" >&2; exit 2; }
# one boot takes at most 256 sources (npl-oracle.sh); 200 a boot
assemble_set() {
    local dir="$1" outroot="$2" log="$3"
    local files=("$dir"/*.mac) i=0 n=${#files[@]}
    : > "$log"
    while [ $i -lt $n ]; do
        ORACLE_MAC=2 ORACLE_NPL_OUT="$outroot" "$here/../oracle/run-probes-npl.sh" "${files[@]:$i:200}" >> "$log" 2>&1
        i=$((i+200))
    done
}
assemble_set "$ours" "$out/ours" "$out/ours.log"
assemble_set "$real" "$out/real" "$out/real.log"
eq=0; ne=0
for f in "$ours"/*.mac; do
    b="$(basename "$f")"; n="${b%.*}"
    sn="$(echo "$n" | tr '[:lower:]' '[:upper:]' | tr -c 'A-Z0-9-\n' '-')"
    o="$out/ours/$sn/$sn.BRF"; r="$out/real/$sn/$sn.BRF"
    so="$(cat "$out/ours/$sn/status" 2>/dev/null || echo 1)"; sr="$(cat "$out/real/$sn/status" 2>/dev/null || echo 1)"
    if [ "$so" = 0 ] && [ "$sr" = 0 ] && cmp -s "$o" "$r"; then
        echo "$n equal"; eq=$((eq+1))
    else
        echo "$n NOT equal (ours status $so, real status $sr)"; ne=$((ne+1))
    fi
done
echo "objects: $eq equal, $ne not equal"
[ "$ne" -eq 0 ]
