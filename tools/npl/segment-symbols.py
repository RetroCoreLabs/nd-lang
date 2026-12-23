#!/usr/bin/env python3
"""segment-symbols.py - a carved segment's own symbol list, from the symbol files of its SINTRAN version.

    python3 -I tools/npl/segment-symbols.py --carve <carve> --symbols-dir <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/<ver> \
        --segment SEG [--tables T1,T2] -o SEG.symbols.txt

The output is the form of the L07 carve's re/segments-ref/<SEG>/<SEG>.symbols.txt (NDInsight
tools/sintran-segment-carver/make-segment-ref.py), which disk-reverse.py read_symbols and segment-walk.py read:
one line per address inside the segment, "<octal>B  NAME(TABLE) / NAME(TABLE) ...", the names in the order of the
tables, then the order of the lines in each file. Why a tool here: the K05 carve has no re/ folder, and
make-segment-ref.py maps K-VSX-500 to the K03 symbols, which come from an older 1988 K pack (NDInsight
SINTRAN/NPL-SOURCE/SYMBOLS/K05/README.md). The version's folder is a parameter, so no version is written in here.

The tables are the segment's meta.json "symbol_file" (one name or a list), or --tables for an image with no meta.json
(the resident common code). The range is the image's base and length as kernel-match.py load_images places it: the
base of the segment table record (027-S3ISGT) when meta.json disagrees. A table whose file is not in the folder gives
no name, and is named on stderr and in the list's first line (a line read_symbols does not take).
"""
import argparse
import importlib.util
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SYM_RE = re.compile(r"^([A-Z0-9#\-\.]+)=([0-7]+)\s*$")  # make-segment-ref.py load_symbols, the same pattern


def read_tables(symdir, tables):
    """(address -> ["NAME(TABLE)", ...], [tables with no file]) for the tables, in their order"""
    out, missing = {}, []
    for tab in tables:
        p = os.path.join(symdir, tab + ".SYMB.TXT")
        if not os.path.exists(p):
            missing.append(tab)
            continue
        for line in open(p, errors="replace"):
            m = SYM_RE.match(line.strip())
            if m:
                out.setdefault(int(m.group(2), 8), []).append("%s(%s)" % (m.group(1), tab))
    return out, missing


def segment_lines(syms, base, nwords):
    """the list's lines for the addresses base .. base + nwords - 1, in address order"""
    return ["%oB  %s" % (a, " / ".join(syms[a])) for a in sorted(syms) if base <= a < base + nwords]


def main():
    ap = argparse.ArgumentParser()
    for opt in ("--carve", "--symbols-dir", "--segment", "-o"):
        ap.add_argument(opt, required=True)
    ap.add_argument("--tables", help="comma list of symbol files (without .SYMB.TXT); default: meta.json symbol_file")
    a = ap.parse_args()
    spec = importlib.util.spec_from_file_location("km", os.path.join(HERE, "kernel-match.py"))
    km = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(km)
    imgs = km.load_images(a.carve)
    img = imgs.get(a.segment)
    if img is None:
        print("segment %s: no placed image in %s (no load address)" % (a.segment, a.carve), file=sys.stderr)
        return 1
    if a.tables:
        tables = [t for t in a.tables.split(",") if t]
    else:
        mp = os.path.join(a.carve, "segments", a.segment + ".meta.json")
        if not os.path.exists(mp):
            print("segment %s: no meta.json, give --tables" % a.segment, file=sys.stderr)
            return 1
        tables = json.load(open(mp)).get("symbol_file") or []
        if isinstance(tables, str):
            tables = [tables]
    syms, missing = read_tables(a.symbols_dir, tables)
    lines = segment_lines(syms, img.base, len(img.words))
    with open(a.o, "w", newline="\n") as f:
        if missing:
            f.write("# no symbol file for %s in the version's folder: no names from it\n" % ", ".join(missing))
        for ln in lines:
            f.write(ln + "\n")
    print("%s: base %06o, %d words, tables %s, %d addresses named%s" % (
        a.segment, img.base, len(img.words), ",".join(tables) or "none", len(lines),
        ("; no file: " + ",".join(missing)) if missing else ""), file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
