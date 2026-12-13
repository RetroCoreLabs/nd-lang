#!/usr/bin/env bash
# Build xmsg_peer from the libxmsg sources carried in external/ndmonlib/external/libxmsg.
# The --tad mode needs libxmsg's node and TAD asker, so every source of those folders goes in.
# Usage: tools/xmsg-peer/build.sh OUTPUT_FILE
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
L="$HERE/../../external/ndmonlib/external/libxmsg/src"
OUT="${1:?usage: build.sh OUTPUT_FILE}"
gcc -std=gnu11 -O2 -Wall -Wextra -I"$L" -o "$OUT" "$HERE/xmsg_peer.c" \
    "$L"/libhdlc/*.c "$L"/libxmsg/lapb/*.c "$L"/libxmsg/sintran/*.c "$L"/libxmsg_tcp/*.c \
    "$L"/libxmsg/log/*.c "$L"/libxmsg/xmsg/*.c "$L"/libxmsg/tad/*.c "$L"/libxmsg/xrout/*.c
