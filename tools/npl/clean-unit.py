#!/usr/bin/env python3
"""clean-unit.py - turn a SINTRAN NPL listing into a source the compiler can read.

  python -I tools/npl/clean-unit.py IN.NPL > OUT.npl

The s3vs-4 listing (NPL-SOURCE/NPL in the NDInsight repository) has a six digit octal address
and one blank in front of every line (a line inside a MAC text string has a quote in front of the
address; a line with no text has the address alone); the version J files (NPL-CLEAN) have none. Every @DEV
line is dropped: the oracle script and our own driver set the files themselves. A final @EOF
line is dropped too (the oracle script writes its own). CR LF becomes LF, the parity bit is
cleared.
"""
import re
import sys

def main():
    if len(sys.argv) != 2:
        sys.exit("usage: clean-unit.py IN.NPL")
    with open(sys.argv[1], "rb") as f:
        data = f.read()
    out = []
    for raw in data.split(b"\n"):
        line = bytes(c & 0x7F for c in raw.rstrip(b"\r")).decode("ascii", "replace")
        line = re.sub(r"^\"?[0-7]{6}( |$)", "", line)   # address column; a quote in front marks a line inside a MAC string
        line = line.replace("", "")
        s = line.strip().upper()
        if s.startswith("@DEV") or s == "@EOF":
            continue
        out.append(line)
    while out and out[-1].strip() == "":
        out.pop()
    sys.stdout.write("\n".join(out) + "\n")

main()
