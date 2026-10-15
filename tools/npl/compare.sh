#!/usr/bin/env bash
# compare.sh - run the NPL compiler over probe sources and compare with the golden files.
#   tools/npl/compare.sh NPLC PROBE-DIR [name-filter]
# For each NAME.npl with NAME.mac next to it: the .mac text and the .diag text must be equal, and the listing
# (npl --list) must equal NAME.list when the probe has one (the real compiler's NAME.LIST, CR taken out).
# Prints one line per differing probe and a count. Probes listed in PROBE-DIR/OPEN are named
# there with a cause and are counted separately.
npl="$1"; dir="$2"; filt="${3:-}"
pass=0; fail=0; open=0; failed=""; lists=0
for f in "$dir"/*${filt}*.npl; do
    n="$(basename "$f" .npl)"
    [ -f "$dir/$n.mac" ] || continue
    "$npl" --list=/tmp/npl-cmp.list "$f" /tmp/npl-cmp.mac /tmp/npl-cmp.diag < /dev/null
    same=0
    if cmp -s /tmp/npl-cmp.mac "$dir/$n.mac" && cmp -s /tmp/npl-cmp.diag "$dir/$n.diag"; then same=1; fi
    if [ "$same" = 1 ] && [ -f "$dir/$n.list" ]; then
        lists=$((lists+1))
        cmp -s /tmp/npl-cmp.list "$dir/$n.list" || same=0
    fi
    if [ "$same" = 1 ]; then
        pass=$((pass+1))
    elif [ -f "$dir/OPEN" ] && grep -q "^$n " "$dir/OPEN"; then
        open=$((open+1))
    else
        fail=$((fail+1)); failed="$failed $n"
    fi
done
echo "equal $pass, open $open, different $fail (listings checked: $lists)"
for n in $failed; do echo "  $n"; done
