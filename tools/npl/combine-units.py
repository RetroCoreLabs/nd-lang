#!/usr/bin/env python3
"""combine-units.py - join the SINTRAN NPL units into one source, in the order of the real build.

  python -I tools/npl/combine-units.py NDINSIGHT-NPL-SOURCE-DIR OUT.npl

NDINSIGHT-NPL-SOURCE-DIR is SINTRAN/NPL-SOURCE of the NDInsight repository (it holds s3vs-4.symb
and NPL/). The units were compiled one after the other in ONE compiler session, so their symbols
depend on the units before them; the order is the order of the "@DEV (S-S-L)NAME:NPL" lines of
s3vs-4.symb (first occurrence of each name). Every unit is cleaned as clean-unit.py does.
"""
import os
import re
import subprocess
import sys


def main():
    if len(sys.argv) != 3:
        sys.exit("usage: combine-units.py NPL-SOURCE-DIR OUT.npl")
    root, out = sys.argv[1], sys.argv[2]
    here = os.path.dirname(os.path.abspath(__file__))
    order = []
    with open(os.path.join(root, "s3vs-4.symb"), "rb") as f:
        for raw in f:
            m = re.search(rb"@DEV \(S-S-L\)([A-Z0-9.-]+):NPL", raw)
            if m:
                name = m.group(1).decode()
                if name not in order:
                    order.append(name)
    parts = []
    for name in order:
        path = os.path.join(root, "NPL", name + ".NPL")
        if not os.path.exists(path):
            sys.exit("missing unit " + path)
        text = subprocess.run([sys.executable, "-I", os.path.join(here, "clean-unit.py"), path],
                              capture_output=True, check=True, stdin=subprocess.DEVNULL).stdout
        parts.append(text)
    with open(out, "wb") as f:
        for p in parts:
            f.write(p)
    print(len(order), "units written to", out)


main()
