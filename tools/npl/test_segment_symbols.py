#!/usr/bin/env python3
"""Unit tests for tools/npl/segment-symbols.py (a segment's own symbol list from a version's SYMB.TXT files).

    python3 -I tools/npl/test_segment_symbols.py

The files below are small made-up symbol files in the form of NDInsight SINTRAN/NPL-SOURCE/SYMBOLS/<version>.
Exit 0 when every case passes.
"""
import importlib.util
import os
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
FAILS = []


def check(name, cond):
    if not cond:
        FAILS.append(name)
        print("FAIL", name)
    else:
        print("ok  ", name)


def load():
    p = os.path.join(HERE, "segment-symbols.py")
    if not os.path.exists(p):
        return None
    spec = importlib.util.spec_from_file_location("segment_symbols", p)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


def main():
    ss = load()
    check("segment-symbols.py is there", ss is not None)
    if ss is None:
        print("%d failed" % len(FAILS))
        return 1
    d = tempfile.mkdtemp()
    try:
        with open(os.path.join(d, "SYMBOL-1-LIST.SYMB.TXT"), "w") as f:
            f.write("UPITN=000001\n FPIT=026000\nBSWAP=026000\nXLAST=031777\nXOUT=032000\n")
        with open(os.path.join(d, "SYMBOL-2-LIST.SYMB.TXT"), "w") as f:
            f.write("ABC=026001\nFPIT=026000\n")
        syms, missing = ss.read_tables(d, ["SYMBOL-1-LIST", "SYMBOL-2-LIST"])
        check("names of every table, in table order then file order", syms.get(0o26000) ==
              ["FPIT(SYMBOL-1-LIST)", "BSWAP(SYMBOL-1-LIST)", "FPIT(SYMBOL-2-LIST)"] and missing == [])
        lines = ss.segment_lines(syms, 0o26000, 0o4000)
        check("only the names inside the segment, in the carver's form",
              lines == ["26000B  FPIT(SYMBOL-1-LIST) / BSWAP(SYMBOL-1-LIST) / FPIT(SYMBOL-2-LIST)",
                        "26001B  ABC(SYMBOL-2-LIST)", "31777B  XLAST(SYMBOL-1-LIST)"])
        _s, missing = ss.read_tables(d, ["XMSG-SYMBOL-LIST"])
        check("a table with no file is named, and gives no name", missing == ["XMSG-SYMBOL-LIST"] and _s == {})
        # the form disk-reverse.py read_symbols takes
        spec = importlib.util.spec_from_file_location("disk_reverse", os.path.join(HERE, "disk-reverse.py"))
        dr = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(dr)
        p = os.path.join(d, "seg.symbols.txt")
        with open(p, "w") as f:
            f.write("\n".join(lines) + "\n")
        check("disk-reverse read_symbols reads the list", dr.read_symbols(p) ==
              {0o26000: ["FPIT", "BSWAP", "FPIT"], 0o26001: ["ABC"], 0o31777: ["XLAST"]})
    finally:
        for f in os.listdir(d):
            os.remove(os.path.join(d, f))
        os.rmdir(d)
    print("%d failed" % len(FAILS))
    return 1 if FAILS else 0


if __name__ == "__main__":
    sys.exit(main())
