#!/usr/bin/env bash
# Build xmsg_peer from the libxmsg sources carried in external/ndmonlib/external/libxmsg.
# Usage: tools/xmsg-peer/build.sh OUTPUT_FILE
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
L="$HERE/../../external/ndmonlib/external/libxmsg/src"
OUT="${1:?usage: build.sh OUTPUT_FILE}"
gcc -std=gnu11 -O2 -Wall -Wextra -I"$L" -o "$OUT" "$HERE/xmsg_peer.c" \
    "$L/libhdlc/byte_frame.c" "$L/libhdlc/hdlc.c" "$L/libxmsg/lapb/lapb.c" \
    "$L/libxmsg/sintran/sintran_hdr.c" "$L/libxmsg_tcp/xmsg_tcp.c" "$L/libxmsg/log/xmsg_log.c"
