#!/usr/bin/env python3
"""pool_cells.py - which literal names of one value share a pool cell in L07, and the lists each name is in.

  python3 -I pool_cells.py --result RESULT.json --symdir <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/L07
                           --build-listing <NDInsight>/SINTRAN/NPL-SOURCE/s3vs-4.symb

RESULT.json: an all_units.py run with --pool-cells (each group's "literal_cells": the uses kernel-match.literal_cells
found, [name, address, our cell, the MAC line that wrote our cell, image cell]). Only the last round is read.

A candidate is one pool of ours (one MAC line wrote it: a )FILL) and one value, with uses of two or more names of
that value in it: in ours those names may share one cell. For each candidate the image cells of every name's uses
are read: "shared" when all names' uses read one image cell, "split" when no two names read a common image cell,
"mixed" otherwise. Each name gets the lists that hold it (SYMBOL-1-LIST, SYMBOL-2-LIST, ...) and whether ND's build
listing defines it before the unit's @DEV line, after it, or nowhere (kernel-match.build_definition_lines,
build_unit_line), and whether that definition is in the unit's own @EOF chain of the listing ("same-chain") or in
another ("chainN"; declarations.eof_lines, chain_at). After each name: its image cells and "xN", its number of uses
in the pool. Prints one line per candidate and a table: shared / split / mixed per combination of lists.
"""
import argparse
import importlib.util
import json
import os

_spec = importlib.util.spec_from_file_location("all_units", os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                                                    "all_units.py"))
all_units = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(all_units)

km = all_units.km
place = all_units.place
decl = all_units.load(os.path.join(all_units.HERE, "declarations.py"), "declarations")


def name_lists(symdir):
    """{name: sorted list names that hold it} over place.LISTS (kernel-match.parse_symbol_list per list)."""
    out = {}
    for nm in place.LISTS:
        p = os.path.join(symdir, nm + ".SYMB.TXT")
        if os.path.exists(p):
            for s in km.parse_symbol_list(open(p, encoding="latin-1").read()):
                out.setdefault(s, set()).add(nm)
    return {s: sorted(v) for s, v in out.items()}


def candidates(groups, values):
    """[(our pool MAC line, value, {name: set of image cells})] for every pool of ours with uses of 2+ names of one
    value (GROUPS: one round's groups with literal_cells)."""
    pools = {}
    uses = {}
    for g in groups:
        for nm, _a, _c, pml, ic in g.get("literal_cells", ()):
            if pml is None:
                continue
            key = (g.get("image"), pml, values[nm] & 0xFFFF)
            pools.setdefault(key, {}).setdefault(nm, set()).add(int(ic, 8))
            uses[(key, nm)] = uses.get((key, nm), 0) + 1
    return [(k[1], k[2], ns, k[0], {nm: uses[(k, nm)] for nm in ns})
            for k, ns in sorted(pools.items(), key=lambda x: (x[0][1], x[0][2])) if len(ns) > 1]


def verdict(cells):
    """"shared", "split" or "mixed" for {name: image cells}."""
    sets = list(cells.values())
    common = set.intersection(*sets)
    if common and all(len(s) == 1 for s in sets):
        return "shared"
    pairs_meet = any(sets[i] & sets[j] for i in range(len(sets)) for j in range(i + 1, len(sets)))
    return "mixed" if pairs_meet else "split"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--result", required=True)
    ap.add_argument("--symdir", required=True)
    ap.add_argument("--build-listing", required=True)
    o = ap.parse_args()
    base, extra = place.symbol_lists(km, o.symdir)
    values = place.merged_values(base, extra)
    lists = name_lists(o.symdir)
    blines = open(o.build_listing, encoding="latin-1").read().split("\n")
    bdefs = km.build_definition_lines(blines)
    eofs = decl.eof_lines(blines)
    table = {}
    for r in json.load(open(o.result)):
        if not r.get("rounds"):
            continue
        at = km.build_unit_line(blines, os.path.splitext(r["file"])[0])
        chain = None if at is None else decl.chain_at(eofs, at)
        late = set(r.get("defined_after", ()))
        for pml, v, cells, img, nuses in candidates(r["rounds"][-1]["groups"], values):
            vd = verdict(cells)
            parts = []
            for nm in sorted(cells):
                d = bdefs.get(nm)
                when = "nowhere" if d is None or at is None else ("before" if d < at else "after")
                if d is not None and chain is not None:
                    when += ",same-chain" if decl.chain_at(eofs, d) == chain else ",chain%d" % decl.chain_at(eofs, d)
                parts.append("%s[%s;%s%s]{%s}x%d" % (nm, "+".join(x.replace("-LIST", "").replace("-SYMBOLS", "")
                                                                  for x in lists.get(nm, ["none"])), when,
                                                     ";moved" if nm in late else "",
                                                     ",".join("%06o" % c for c in sorted(cells[nm])), nuses[nm]))
            print("%s chain%s %-12s pool-line %-5s value %06o %-6s %s" % (r["unit"], chain, img, pml, v, vd,
                                                                         " ".join(parts)))
            combo = " / ".join(sorted("+".join(lists.get(nm, ["none"])) for nm in cells))
            t = table.setdefault(combo, {"shared": 0, "split": 0, "mixed": 0})
            t[vd] += 1
    print()
    print("| Lists of the names | shared | split | mixed |")
    print("|---|---|---|---|")
    for combo, t in sorted(table.items()):
        print("| %s | %d | %d | %d |" % (combo, t["shared"], t["split"], t["mixed"]))


if __name__ == "__main__":
    main()
