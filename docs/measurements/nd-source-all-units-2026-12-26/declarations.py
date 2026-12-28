#!/usr/bin/env python3
"""declarations.py - where ND's NPL sources declare each name of the equal-value literal candidates.

  python3 -I declarations.py --src <NDInsight>/SINTRAN/NPL-SOURCE/NPL [--src DIR|FILE ...] NAME,NAME[@UNIT] ...

A name is the 5-character L07 symbol (SINTRAN symbols keep the first five characters of the NPL name). An NPL
identifier matches when its first five characters are the name. For each file (in name order; the 45 L07 files
are U01..U45, see all_units.py) the lines that declare a matching identifier are printed, with their kind:
  label    IDENT: at the start of a statement (not :=)
  alias    INTEGER/DOUBLE/TRIPLE/... IDENT=OTHER (a name put on another name's address)
  data     INTEGER/DOUBLE/... IDENT, IDENT(n), IDENT:=v (storage)
  symbol   SYMBOL IDENT=v
  mac-assign  IDENT=EXPR at the start of a statement (MAC text inside the NPL, or the build listing's own lines)
  disp     inside DISP ... PSID (a field offset)
Only the declaring lines are read; uses are not.

eof_lines / chain_at (also used by pool_cells.py): the build listing's units come in chains that each end at an
"@EOF" line; chain_at says which chain a listing line is in.
"""
import argparse
import bisect
import os
import re

TYPES = ("INTEGER", "DOUBLE", "TRIPLE", "QUAD", "BYTE", "BYTES", "REAL", "LONG")
IDENT = r"[A-Z0-9][A-Z0-9]*"


def strip_address(line):
    """The statement text of a source line: the leading 6-digit listing address taken off, % comment dropped."""
    s = re.sub(r'^"?\d{6}\s?', "", line.rstrip("\r\n"))
    return s.split("%", 1)[0]


def declarations(path, prefixes):
    """[(line number, kind, identifier, text)] for every declaring line of an identifier with one of PREFIXES."""
    out = []
    in_disp = False
    lines = open(path, encoding="latin-1").read().split("\n")
    for no, raw in enumerate(lines, 1):
        s = strip_address(raw).upper()
        words = s.split()
        if not words:
            continue
        if words[0] == "DISP":
            in_disp = True
        if words[0] == "PSID" or "PSID" in words:
            in_disp = False
        for m in re.finditer(r"(?<![A-Z0-9\"])(" + IDENT + r")", s):
            ident = m.group(1)
            if ident[:5] not in prefixes or ident.isdigit():
                continue
            rest = s[m.end():].lstrip()
            head = s[:m.start()].strip()
            kind = None
            if head.endswith("="):
                continue                      # the right side of an alias (DOUBLE D=X: X is not declared here)
            if rest.startswith(":") and not rest.startswith(":=") and not head.replace(";", "").strip():
                kind = "label"
            elif rest.startswith("=") and not rest.startswith("=:") and (head in ("", "*") or head.endswith(";")):
                kind = "mac-assign"           # MAC text: NAME=* / NAME=63 / * NAME=OTHER
            elif words[0] == "SYMBOL":
                kind = "symbol"
            elif words[0] in TYPES:
                if rest.startswith("=") and not rest.startswith("=:"):
                    kind = "alias"
                else:
                    kind = "data"
                if in_disp:
                    kind = "disp-" + kind
            if kind:
                out.append((no, kind, ident, s.strip()))
    return out


def unit_starts(path):
    """[(line number, unit stem)] of every "@DEV (S-S-L)STEM:NPL" line in a build listing (ND's s3vs-4.symb)."""
    out = []
    for no, raw in enumerate(open(path, encoding="latin-1").read().split(chr(10)), 1):
        m = re.search(r"@DEV \(S-S-L\)([A-Z0-9.-]+):NPL", raw)
        if m:
            out.append((no, m.group(1)))
    return out


def unit_at(starts, no):
    """The unit stem whose @DEV line is the last one at or before line NO, or "-" before the first."""
    stem = "-"
    for at, st in starts:
        if at > no:
            break
        stem = st
    return stem


def eof_lines(lines):
    """Sorted line numbers (from 1) of every "@EOF" command line of a build listing (ND's s3vs-4.symb): the end of
    one chain of units read one after another ("@DEV (S-S-L)X:NPL ... @DEV 1" repeated, then "@EOF"). A "% @EOF"
    comment line is not one."""
    return [no for no, raw in enumerate(lines, 1) if re.match(r'^"?\d{6}\s+@EOF\s*$', raw.rstrip("\r"))]


def chain_at(eofs, no):
    """The chain number of listing line NO: how many @EOF lines (EOFS, from eof_lines) come before it."""
    return bisect.bisect_left(eofs, no)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--src", action="append", required=True)
    ap.add_argument("groups", nargs="+", help="NAME,NAME[@UNIT]: one candidate")
    o = ap.parse_args()
    files = []
    for d in o.src:
        if os.path.isfile(d):
            files.append(d)           # one file, e.g. ND's build listing s3vs-4.symb
        else:
            files += [os.path.join(d, f) for f in sorted(os.listdir(d)) if f.upper().endswith(".NPL")]
    unit_of = {}
    for i, f in enumerate(sorted(os.listdir(o.src[0]))):
        unit_of[os.path.join(o.src[0], f)] = "U%02d" % (i + 1)
    for g in o.groups:
        names, _, unit = g.partition("@")
        print("== %s%s" % (names, " (" + unit + ")" if unit else ""))
        for nm in names.split(","):
            found = False
            for f in files:
                starts = None if f.upper().endswith(".NPL") else unit_starts(f)
                for no, kind, ident, text in declarations(f, {nm}):
                    found = True
                    where = unit_of.get(f, "--") if starts is None else "in " + unit_at(starts, no)
                    print("  %-6s %-10s %-11s %s %s:%d  %s" % (nm, ident, kind, where,
                                                             os.path.basename(f), no, text[:70]))
            if not found:
                print("  %-6s (no declaring line)" % nm)


if __name__ == "__main__":
    main()
