#!/usr/bin/env bash
# lane2-mac-text.sh SOURCE.MAC OUT-FILE
#
# Makes a MAC source file the way SINTRAN III keeps text, for FMAC-1408D: )9BEG, the text, )9END,
# )9EOF, )LINE, CR LF line ends, even parity in bit 7. Without the )LINE, FMAC-1408D reads on past
# the end of the file and stops with "I/O-ERROR NO SUCH PAGE" (measured 2026-11-30); )LINE gives it
# back its command mode. A source put as plain LF text makes MAC print "ILL. CHARACTER" on every
# line (MON lane low's boot 272, 2026-12-26).
#
# The source must be plain 7-bit text (as in nd100-probes); one with a byte of bit 7 set stops here,
# because it is either already converted or not a probe source.
# Used by lane2-nd100.sh (its probes) and lane2-commands.sh (LANE2_FILES entries of type :MAC).
set -euo pipefail
[ $# -eq 2 ] || { echo "usage: lane2-mac-text.sh SOURCE.MAC OUT-FILE" >&2; exit 2; }
src="$1"
out="$2"
[ -f "$src" ] || { echo "lane2-mac-text: no such file: $src" >&2; exit 1; }
if LC_ALL=C grep -q '[^[:print:][:space:]]' "$src" || LC_ALL=C grep -q $'[\x80-\xff]' "$src"; then
    echo "lane2-mac-text: $src is not plain 7-bit text (already converted?)" >&2
    exit 1
fi
{ echo ')9BEG'; tr -d '\r' < "$src"; echo ')9END'; echo ')9EOF'; echo ')LINE'; } | sed 's/$/\r/' \
    | python3 -c 'import sys; sys.stdout.buffer.write(bytes(c | ((bin(c).count("1") & 1) << 7) for c in sys.stdin.buffer.read()))' \
    > "$out"
