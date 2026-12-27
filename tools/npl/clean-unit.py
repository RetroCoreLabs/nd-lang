#!/usr/bin/env python3
"""clean-unit.py - turn a SINTRAN NPL listing into a source the compiler can read.

  python -I tools/npl/clean-unit.py IN.NPL > OUT.npl

The s3vs-4 listing (NPL-SOURCE/NPL in the NDInsight repository) has a six digit octal address
and one blank in front of every line (a line inside a MAC text string has a quote in front of the
address; a line with no text has the address alone); the version J files (NPL-CLEAN) have none. Every @DEV
line is dropped: the oracle script and our own driver set the files themselves. A final @EOF
line is dropped too (the oracle script writes its own). CR LF becomes LF, the parity bit is
cleared. A macro call's expansion that the listing prints under it (kernel-match.listing_macro_expansions) is not
source: each of its lines becomes an empty line (one line out for one line in, so line numbers still map). A call whose
following lines do not read as its expansion is named on stderr.
"""
import importlib.util
import os
import re
import sys

_spec = importlib.util.spec_from_file_location("kernel_match", os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                                                            "kernel-match.py"))
KM = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(KM)


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: clean-unit.py IN.NPL")
    with open(sys.argv[1], "rb") as f:
        data = f.read()
    raws = data.split(b"\n")
    drop, bad = KM.listing_macro_expansions([r.decode("latin-1") for r in raws])
    for no in bad:
        sys.stderr.write("clean-unit.py: line %d calls a macro, the lines after it are not its expansion\n" % no)
    drop = set(drop)
    out = []
    for no, raw in enumerate(raws, 1):
        if no in drop:
            out.append("")
            continue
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
