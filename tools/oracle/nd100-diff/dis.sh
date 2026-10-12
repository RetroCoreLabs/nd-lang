#!/bin/bash
# dis.sh X.BRF OUTBASE - the loaded words of a BRF as OUTBASE.bin, OUTBASE.bin.kind (img2bin.py)
# and OUTBASE.dis (nd100-dis). side.py OUTBASE LO HI lists the words together with their kind.
# Set BRFDUMP to the brfdump binary of the build folder (see imgcmp.py).
here="$(cd "$(dirname "$0")" && pwd)"
python3 "$here/img2bin.py" "$1" "$2.bin"
nd100-dis -a -b 0 "$2.bin" > "$2.dis" 2>&1
