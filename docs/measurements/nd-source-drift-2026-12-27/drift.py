#!/usr/bin/env python3
"""drift.py - where does a run of different words start? Walks back from a run's first different word to the first
word where our words and the L07 image part, and prints both sides decoded there, with our MAC and NPL lines and
ND's listing lines at the same L07 addresses.

  python3 -I drift.py --result RESULT.json --work WORK --npl NPL --mac MAC --src <NDInsight>/SINTRAN/NPL-SOURCE/NPL
                      --symdir <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/L07
                      --carve <NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500
                      --unit U06 --group 2 --at 044506 [--back 400] [--show 24] [--scan 16]

The group is compiled and assembled as account.py does (account.compared_prelude, place.compile_unit, the unit's
marks, the distance the group was compared at: account.diff_lines). From --at backwards, the PARTING word is the
first different word after the last run of account.HEAL equal words before --at (the shift starts there). At the
parting word: for every shift |s| <= --scan, how many of the next 32 of our words equal the image at A + s (a run
that is only moved shows one shift with most words). ND's listing lines are moved to L07's addresses with
macros.l07_distance. Reuses account.py, macros.py and places.py (its shifts decoder); copies none of them."""
import argparse
import importlib.util
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OLD = os.path.join(HERE, "..", "nd-source-remaining-2026-12-27")


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


mc = load(os.path.join(OLD, "macros.py"), "macros")
pl = load(os.path.join(OLD, "places.py"), "places")
acc, km, place = mc.acc, mc.km, mc.place
WINDOW = 32   # words after the parting word the shift scan counts


def our_rows(o, r, work, umarks, values, gi):
    """(rows, group from, group words, image key): our listing rows of group GI assembled at its compared distance
    as [(address, word, MAC text, NPL line number)]."""
    src = open(os.path.join(work, "unit.npl"), encoding="latin-1").read().split("\n")
    plines = acc.compared_prelude(r)
    text = place.compile_unit(km, o.npl, plines, src[len(plines):], work, values) or ""
    lst0, ml0, _d = place.assemble(km, o.mac, text, "0", umarks, values, work, "d0")
    groups = acc.er.au.label_groups(km.parse_listing(lst0, continued=True), ml0, values)
    g = r["rounds"][-1]["groups"][gi]
    dist = (int(g["from"], 8) - groups[gi][1]) & 0xFFFF
    lst, _ml, _d = place.assemble(km, o.mac, text, "%o" % dist, umarks, values, work, "d")
    mac = text.split("\n")
    nplof = [int(x) for x in open(os.path.join(work, "unit.map")).read().split()]
    rows = []
    for ml, addr, ws, _s in km.parse_listing(lst, continued=True):
        k = ml - 2   # listing line m is MAC text line m - 2 (0-based; account.diff_lines)
        for t, w in enumerate(ws):
            rows.append((addr + t, w, mac[k].strip() if 0 <= k < len(mac) and t == 0 else "",
                         nplof[k] if 0 <= k < len(nplof) else 0))
    return rows, int(g["from"], 8), g["words"], g["image"]


def listing_at(path, values):
    """{L07 address: ND's listing text} of the unit's listing (macros.l07_distance per row)."""
    rows = km.listing_rows(mc.listing_lines(path))
    out = {}
    for i, (addr, text, quoted) in enumerate(rows):
        if quoted:
            continue
        d = mc.l07_distance(rows, i, values)
        if d is not None:
            out.setdefault((addr + d) & 0xFFFF, []).append(text.strip())
    return out


def main():
    ap = argparse.ArgumentParser()
    for a in ("result", "work", "npl", "mac", "src", "symdir", "carve", "unit", "group", "at"):
        ap.add_argument("--" + a, required=True)
    ap.add_argument("--back", type=int, default=600)
    ap.add_argument("--show", type=int, default=24)
    ap.add_argument("--scan", type=int, default=16)
    ap.add_argument("--refs", action="append", default=[],
                    help="also print the image words (any group) that point at this L07 address P-relatively "
                         "(macros.prel_target), with ND's listing line there: who uses a literal cell")
    o = ap.parse_args()
    values = place.version_values(km, o.symdir)
    marks = km.parse_marks(open(os.path.join(o.symdir, "LIBRARY-MARKS.SYMB.TXT"), encoding="latin-1").read())
    images = km.load_images(o.carve)
    decode = pl.shifts.decoder(os.path.abspath(os.path.join(o.carve, "..", "..", "..")))
    r = next(x for x in json.load(open(o.result)) if x["unit"] == o.unit)
    work = os.path.join(o.work, o.unit)
    ch = r.get("marks_changed", {})
    umarks = km.unit_marks(marks, ch.get("on", []), ch.get("off", []))
    rows, glo, gn, key = our_rows(o, r, work, umarks, values, int(o.group))
    img = images[key]
    rows = [x for x in rows if glo <= x[0] < glo + gn]
    at = int(o.at, 8)
    idx = next(k for k, x in enumerate(rows) if x[0] >= at)
    # back from --at: stop at the first run of HEAL equal words; the parting word is the different word after it
    eq = 0
    part = idx
    k = idx
    while k > 0 and idx - k < o.back:
        k -= 1
        if rows[k][1] == img.get(rows[k][0]):
            eq += 1
            if eq >= acc.HEAL:
                break
        else:
            eq = 0
            part = k
    pa = rows[part][0]
    src = open(os.path.join(work, "unit.npl"), encoding="latin-1").read().split("\n")
    lst = listing_at(os.path.join(o.src, r["file"]), values)
    print("%s %s group %s (%06o-%06o, %s): run at %06o; parting word %06o (%d words before the run)%s" % (
        o.unit, r["file"], o.group, glo, glo + gn - 1, key, at, pa, at - pa,
        "" if eq >= acc.HEAL else " - no %d equal words found within %d words back" % (acc.HEAL, o.back)))
    print("shift scan from %06o (our word at A against the image at A + s, %d words): %s" % (
        pa, WINDOW, " ".join("%+d:%d" % (s, sum(1 for x in rows[part:part + WINDOW] if x[1] == img.get(x[0] + s)))
                             for s in range(-o.scan, o.scan + 1))))
    for a, w, mt, nl in rows[max(0, part - 6):part + o.show]:
        i = img.get(a)
        print("%06o %06o %-26s %s %s %-26s | %-22s | %-40s | %s" % (
            a, w, decode(w, a)[:26], "  " if w == i else "!=", "------" if i is None else "%06o" % i,
            decode(i, a)[:26], mt[:22], ("%d: %s" % (nl, src[nl - 1].strip()) if mt and 0 < nl <= len(src) else "")[:40],
            " / ".join(lst.get(a, []))[:60]))
    for ref in o.refs:
        t = int(ref, 8)
        print("image words pointing at %06o (cell holds %s):" % (
            t, "------" if img.get(t) is None else "%06o" % img.get(t)))
        for a in range(t - 128, t + 128):   # the reach of a P-relative operand
            w = img.get(a)
            if w is not None and mc.prel_target(w, a, decode) == t:
                near = max((x for x in lst if x <= a), default=None)
                print("    %06o %06o %-26s | listing at %s: %s" % (
                    a, w, decode(w, a)[:26], "------" if near is None else "%06o" % near,
                    " / ".join(lst.get(near, []))[:70]))


if __name__ == "__main__":
    main()
