#!/usr/bin/env python3
"""make-session.py - one NPL session over the SINTRAN units, in the order of the real build.

  python -I tools/npl/make-session.py NPL-SOURCE-DIR MARKS-FILE OUT.npl [unit-count]

NPL-SOURCE-DIR is SINTRAN/NPL-SOURCE of the NDInsight repository (s3vs-4.symb and NPL/). The units
were compiled one after the other in ONE session: the symbols a unit declares are there for the
next. The order is the order of the "@DEV (S-S-L)NAME:NPL" lines of s3vs-4.symb. MARKS-FILE is a
LIBRARY-MARKS list of SYMBOLS/ (the library marks of a generation: MAC symbols with the value
175777); here every mark becomes an "@STLIB mark" line so that "@LIB mark" is true.

Before each unit a line  @DEV ,"NAME:LIST","NAME:MAC"  switches the list and object files only
(a missing first field keeps the old input, manual 7.1), so every unit has its own text file
and the symbol table runs through. Every unit is cleaned as clean-unit.py does.
"""
import os
import re
import subprocess
import sys


def main():
    if len(sys.argv) < 4:
        sys.exit("usage: make-session.py NPL-SOURCE-DIR MARKS-FILE OUT.npl [unit-count]")
    root, marks_file, out = sys.argv[1], sys.argv[2], sys.argv[3]
    limit = int(sys.argv[4]) if len(sys.argv) > 4 else 1000
    here = os.path.dirname(os.path.abspath(__file__))
    order = []
    with open(os.path.join(root, "s3vs-4.symb"), "rb") as f:
        for raw in f:
            m = re.search(rb"@DEV \(S-S-L\)([A-Z0-9.-]+):NPL", raw)
            if m:
                name = m.group(1).decode()
                if name not in order:
                    order.append(name)
    marks = []
    with open(marks_file, "rb") as f:
        for raw in f:
            line = raw.decode("latin-1").split("%")[0]
            if "/" in line:
                line = line.split("/", 1)[1]
            for w in line.split():
                if re.fullmatch(r"[A-Z0-9]{3,5}", w) and "=" not in w and w not in marks:
                    marks.append(w)
    parts = []
    for w in marks:
        parts.append(("@STLIB %s\n" % w).encode())
    for i, name in enumerate(order[:limit]):
        path = os.path.join(root, "NPL", name + ".NPL")
        if not os.path.exists(path):
            sys.exit("missing unit " + path)
        short = "U%02d" % (i + 1)
        parts.append(('@DEV ,"%s:LIST","%s:MAC"\n' % (short, short)).encode())
        text = subprocess.run([sys.executable, "-I", os.path.join(here, "clean-unit.py"), path],
                              capture_output=True, check=True, stdin=subprocess.DEVNULL).stdout
        parts.append(text.replace(b"\r\n", b"\n"))
    with open(out, "wb") as f:
        for p in parts:
            f.write(p)
    with open(out + ".map", "w") as f:
        for i, name in enumerate(order[:limit]):
            f.write("U%02d %s\n" % (i + 1, name))
    print(len(marks), "marks,", min(len(order), limit), "units written to", out)


main()
