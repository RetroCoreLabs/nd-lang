#!/usr/bin/env bash
# make-sintran-root.sh - make the private SINTRAN root that SINTRAN_ROOT names.
#
# Usage:  tools/make-sintran-root.sh ROOT SOURCE_DIR [SOURCE_DIR ...]
#   ROOT         the folder to make (it is the value for SINTRAN_ROOT). It may exist; files already
#                in ROOT/SYSTEM are kept and never overwritten.
#   SOURCE_DIR   a folder that holds Norsk Data files. Every plain file in it (no sub-folders) is
#                copied to ROOT/SYSTEM with its name in upper case. The first source that holds a
#                name wins, so list the folder you trust most first.
# Environment (extra sources, used after the arguments):
#   ND_SOURCES   a list of folders separated by colons.
#
# The repository's own PLANC-500 G domain (nd500/planc-500-g00.dom) is used when no source holds
# PLANC-500-G00.DOM.
#
# What the folder needs (from tools/oracle/planc500-oracle.sh, src/ndtools/ndlink/tests/e2e_nd500.c and
# tools/run-gates.sh, 2026-10-19):
#   SYSTEM/PLANC-500-G00.DOM, LINKER-B01.DOM       the oracle script stops without them
#   SYSTEM/LINKER-B01.INIT, LINKER-B01.HELP,
#          LINKER-AUTO-PLNC.JOB                    the linker reads them at start and when it closes
#   SYSTEM/PLANC-LIB.NRF, MON-CALL-LIB-A00.NRF     NDLINK_PLANC_LIB, NDLINK_MON_LIB
#   SYSTEM/XMP-500-B02.NRF, INTERF.NRF,
#          COBOL-85-LIB.NRF                        NDLINK_XMP_LIB, NDLINK_INTERF_LIB,
#                                                  NDLINK_SCREEN_LIB, NDLINK_VTM_LIB (chat gates)
#   GUEST/, SYSTEM/, SCRATCH/, CHAT/               user folders (GUEST is the default user)
# The script lists what is missing. A missing "needed" file gives exit status 1; a missing "chat"
# file only gives a warning and exit status 0, and the chat gates then say NOT RUN.
set -eu

if [ "$#" -lt 1 ]; then
    echo "usage: $0 ROOT SOURCE_DIR [SOURCE_DIR ...]" >&2
    exit 2
fi

here="$(cd "$(dirname "$0")" && pwd)"
repo="$(cd "$here/.." && pwd)"
root="$1"
shift

sys="$root/SYSTEM"
mkdir -p "$sys" "$root/GUEST" "$root/SCRATCH" "$root/CHAT"

# Source list: arguments first, then ND_SOURCES.
sources=("$@")
if [ -n "${ND_SOURCES:-}" ]; then
    IFS=':' read -r -a extra <<< "$ND_SOURCES"
    sources+=("${extra[@]}")
fi

copied=0
for src in "${sources[@]}"; do
    if [ ! -d "$src" ]; then
        echo "make-sintran-root: not a folder, skipped: $src" >&2
        continue
    fi
    for f in "$src"/*; do
        [ -f "$f" ] || continue
        base="$(basename "$f")"
        up="$(printf '%s' "$base" | tr '[:lower:]' '[:upper:]')"
        # Disk images, text notes and logs are not SINTRAN files.
        case "$up" in
            *.IMG|*.MD|*.TXT|*.LOG) continue ;;
        esac
        if [ -e "$sys/$up" ]; then
            continue
        fi
        cp "$f" "$sys/$up"
        copied=$((copied + 1))
    done
done
echo "make-sintran-root: copied $copied files into $sys"

# The repository carries the PLANC-500 G domain.
if [ ! -e "$sys/PLANC-500-G00.DOM" ] && [ -f "$repo/nd500/planc-500-g00.dom" ]; then
    cp "$repo/nd500/planc-500-g00.dom" "$sys/PLANC-500-G00.DOM"
    echo "make-sintran-root: PLANC-500-G00.DOM taken from the repository (nd500/planc-500-g00.dom)"
fi

# The user file: directory and user index of each user (143B) and the page quota and used
# pages (221B and CREATE-FILE with a page count; ndmonlib BUGS.md M23). An existing file is kept.
if [ ! -e "$root/USERS.JSON" ]; then
    cp "$repo/tools/sintran-users.json" "$root/USERS.JSON"
    echo "make-sintran-root: USERS.JSON taken from the repository (tools/sintran-users.json)"
fi
# The logical-device start values: terminal type 93 for every terminal (owner decision
# 2026-12-12; ndmonlib reads DEVICES.JSON in the root, 0 without it). An existing file is kept.
if [ ! -e "$root/DEVICES.JSON" ]; then
    cp "$repo/tools/sintran-devices.json" "$root/DEVICES.JSON"
    echo "make-sintran-root: DEVICES.JSON taken from the repository (tools/sintran-devices.json)"
fi

missing_needed=0
check() {
    # check KIND NAME
    if [ ! -f "$sys/$2" ]; then
        echo "make-sintran-root: $1 file missing: $sys/$2"
        if [ "$1" = "needed" ]; then
            missing_needed=1
        fi
    fi
}
for n in PLANC-500-G00.DOM LINKER-B01.DOM LINKER-B01.INIT LINKER-B01.HELP LINKER-AUTO-PLNC.JOB \
         PLANC-LIB.NRF MON-CALL-LIB-A00.NRF; do
    check needed "$n"
done
for n in XMP-500-B02.NRF INTERF.NRF COBOL-85-LIB.NRF; do
    check chat "$n"
done

if [ "$missing_needed" -ne 0 ]; then
    echo "make-sintran-root: the root is NOT complete: name more source folders"
    exit 1
fi
echo "make-sintran-root: root ready: SINTRAN_ROOT=$root"
