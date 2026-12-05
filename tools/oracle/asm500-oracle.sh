#!/usr/bin/env bash
# Run a source through the real ND-500 Assembler (ND-10311, ASSEMBLER-500 version 2.15,
# 13 JANUARY 1982) and keep what it writes: the listing, the NRF object and the console text.
#
#   tools/oracle/asm500-oracle.sh SOURCE.SYMB OUTDIR
#
# Writes OUTDIR/NAME.LIST, OUTDIR/NAME.NRF (if the assembler made one) and OUTDIR/console.txt
# (everything the program printed, carriage returns as line ends).
#
# How it runs (measured 2026-12-04, NDInsight Developer/ND500/ASSEMBLER-500-GUIDE.md): the
# assembler is an ND-100 program; nd100x runs it in shell mode, with no SINTRAN, and ndmonlib
# answers its monitor calls. It reads its commands from a terminal only - from a pipe it reads no
# command - so it runs under `script`, which gives it a pseudo-terminal. The commands typed are
# RUN-PROGRAM ASSEMBLER-500, then ASSEMBLE NAME,"NAME","NAME" (source :SYMB, listing :LIST,
# object :NRF), then EXIT for the assembler and EXIT for the shell.
#
# Needs (none of these files are in this repository):
#   ASSEMBLER500_PROG  the program file ASSEMBLER-500:PROG, version 2.15 (the owner's copy; the
#                      archive's ASSEMBLER-500:BPUN is version 2.13, not the reference)
#   ND100X             the nd100x emulator (default $HOME/repos/nd100x/build/bin/nd100x)
#   script             util-linux, for the pseudo-terminal
# When one is missing the script prints NOT RUN and exits 2; it never reports a pass.
#
# Each run has its own SINTRAN root in a fresh temporary folder (the program runs as user SYSTEM,
# so its files are under SYSTEM/), removed at the end. The shared shell root is not touched.

set -u

if [ $# -ne 2 ]; then
    echo "usage: $0 SOURCE.SYMB OUTDIR" >&2
    exit 1
fi
src="$1"
out="$2"
: "${ND100X:=$HOME/repos/nd100x/build/bin/nd100x}"
: "${ASM500_TIMEOUT:=120}"

if [ -z "${ASSEMBLER500_PROG:-}" ] || [ ! -f "${ASSEMBLER500_PROG:-}" ]; then
    echo "NOT RUN: set ASSEMBLER500_PROG to the ASSEMBLER-500:PROG file (version 2.15)" >&2
    exit 2
fi
if [ ! -x "$ND100X" ]; then
    echo "NOT RUN: nd100x not found at $ND100X (set ND100X)" >&2
    exit 2
fi
if ! command -v script >/dev/null 2>&1; then
    echo "NOT RUN: the program script (util-linux) is not installed" >&2
    exit 2
fi
if [ ! -f "$src" ]; then
    echo "no such source: $src" >&2
    exit 1
fi

# The SINTRAN name: the file name without its type, in capitals (HELLO.SYMB -> HELLO).
base="$(basename "$src")"
name="${base%.*}"
name="$(printf '%s' "$name" | tr '[:lower:]' '[:upper:]')"
case "$name" in
    *[!A-Z0-9-]* | "")
        echo "the source name must be letters, digits and '-' only: $name" >&2
        exit 1
        ;;
esac

: "${NDPARITY:=$HOME/repos/ndmonlib/build/bin/ndparity}"
if [ ! -x "$NDPARITY" ]; then
    echo "NOT RUN: ndparity not found at $NDPARITY (set NDPARITY; build it in ndmonlib)" >&2
    exit 2
fi

root="$(mktemp -d)"
trap 'rm -rf "$root"' EXIT
mkdir -p "$root/SYSTEM" "$out"
cp "$ASSEMBLER500_PROG" "$root/ASSEMBLER-500.PROG"
# The source as planc500-oracle.sh puts it: CR LF line ends, 7-bit, and flagged with ndmonlib's
# ndparity FLAG, so the monitor calls add the even parity SINTRAN keeps on text when the
# assembler reads it. A plain LF file gave an empty object (4 bytes of program, 4 of data).
tr -d '\r' < "$src" | sed 's/$/\r/' | tr -d '\200-\377' > "$root/SYSTEM/$name.SYMB"
"$NDPARITY" FLAG "$root/SYSTEM/$name.SYMB" >/dev/null || {
    echo "ndparity FLAG of the source failed" >&2
    exit 1
}
# ndmonlib stops at monitor call 143B (ExecutionInfo) when the user is not in USERS.JSON of the
# root. SYSTEM has directory index 0 and user index 0, as on the lane-2 pack (the USERS.JSON of
# the oracle roots says where those numbers come from).
cat > "$root/USERS.JSON" <<'EOF'
{
  "users": [
    { "name": "SYSTEM", "directory_index": 0, "user_index": 0 }
  ]
}
EOF
cat > "$root/nd100x.ini" <<EOF
[machine]
cpu = 100

[boot]
device = none

[runtime]
shell = yes
nd100_root = $root
EOF

# The commands, carriage return after each, as typed at the terminal.
# ASM500_CODE=1 types LIST GENERATED-CODE first: the listing then has the bytes of every
# instruction, in octal (NDInsight ASSEMBLER-500-GUIDE.md section 4).
listcode=""
if [ "${ASM500_CODE:-0}" = "1" ]; then
    listcode='LIST GENERATED-CODE\r'
fi
printf "RUN-PROGRAM ASSEMBLER-500\\r${listcode}ASSEMBLE %s,\"%s\",\"%s\"\\rEXIT\\rEXIT\\r" \
    "$name" "$name" "$name" > "$root/typed"

(
    cd "$root" || exit 1
    timeout "$ASM500_TIMEOUT" script -qfc "\"$ND100X\" --shell --config \"$root/nd100x.ini\"" \
        /dev/null < "$root/typed" > "$root/console.raw" 2>&1
)
rc=$?
tr '\r' '\n' < "$root/console.raw" > "$out/console.txt"
if [ $rc -eq 124 ]; then
    echo "TIMEOUT: the assembler run took more than $ASM500_TIMEOUT seconds; console in $out/console.txt" >&2
    exit 3
fi

# The files the assembler made, found by their SINTRAN types under SYSTEM/.
found=0
for t in LIST NRF; do
    f="$(find "$root/SYSTEM" -maxdepth 1 -iname "$name.$t" | head -1)"
    if [ -n "$f" ]; then
        # A file the program wrote with even parity in every byte is kept plain on the host
        # and flagged in NAME.TYPE.xat; put the parity back so OUTDIR has the bytes as
        # SINTRAN holds them (as planc500-oracle.sh does).
        if [ -f "$f.xat" ]; then
            "$NDPARITY" UNFLAG "$f" >/dev/null || {
                echo "ndparity UNFLAG of $f failed" >&2
                exit 1
            }
        fi
        cp "$f" "$out/$name.$t"
        found=1
    fi
done
if [ $found -eq 0 ]; then
    echo "the assembler wrote no listing and no object; console in $out/console.txt" >&2
    exit 1
fi
grep -E "ERRORS? DETECTED|NO ERRORS" "$out/console.txt" | head -1
exit 0
