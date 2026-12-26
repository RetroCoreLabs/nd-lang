#!/usr/bin/env python3
"""shifts.py - one unit of all_units.py's last run, our words and the L07 image words side by side, both decoded,
with our MAC line and the NPL line behind it. For finding where a unit's words first go out of step.

  python3 -I shifts.py --work WORK/U12 --carve <NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500
                       --image 065-S3SIPIT --from 065764 --count 60 [--shift N]

--shift N compares our word at A with the image word at A+N (N may be negative, octal or decimal with a sign), to
check a run that is only moved. Reuses: tools/npl/kernel-match.py (load_images, parse_listing) through
../nd-source-pilot2-2026-12-26/place.py, and NDInsight's tools/boot-floppy/tools/nd100_disasm.py (decode).
The listing is WORK/listing-g.txt (the last group all_units.py assembled at its distance); listing MAC line m is
unit.mac line m - 1 and unit.map gives that line's NPL line (all_units.line_names)."""
import argparse
import importlib.util
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


place = load(os.path.join(HERE, "..", "nd-source-pilot2-2026-12-26", "place.py"), "place")
km = place.load_kernel_match()


def decoder(ndinsight_tools):
    """decode(word, address) -> text, from nd100_disasm (its table read from the nd100-definitions specs)."""
    sys.path.insert(0, os.path.join(ndinsight_tools, "boot-floppy", "tools"))
    import nd100_disasm as d
    entries, iregs = d.load_table()

    def decode(w, a):
        if w is None:
            return "-"
        t, note = d.disasm_word(w, a, entries, iregs)
        return (t or "?") + ((" ; " + note) if note else "")
    return decode


def side_rows(work, getw, lo, n, shift=0, listing="listing-g.txt"):
    """[(address, ours, image, MAC text, NPL text)] for the listing words in [lo, lo+n)."""
    rows = km.parse_listing(os.path.join(work, listing), continued=True)
    mac = open(os.path.join(work, "unit.mac"), encoding="latin-1").read().split("\n")
    npl = open(os.path.join(work, "unit.npl"), encoding="latin-1").read().split("\n")
    nplof = [int(x) for x in open(os.path.join(work, "unit.map")).read().split()]
    out = []
    for ml, addr, words, _s in rows:
        for k, w in enumerate(words):
            a = addr + k
            if lo <= a < lo + n:
                mi = ml - 2
                mt = mac[mi].strip() if 0 <= mi < len(mac) else ""
                nl = nplof[mi] if 0 <= mi < len(nplof) else 0
                nt = npl[nl - 1].strip() if 0 < nl <= len(npl) else ""
                out.append((a, w, getw(a + shift), mt if k == 0 else "", "%d: %s" % (nl, nt) if k == 0 else ""))
    return out


def shift_runs(rows_of, shifts):
    """[(first address, last address, shift)] - runs of our words over which one shift of SHIFTS makes our word equal
    to the image word (the smallest such shift; None when none does). ROWS_OF(shift) is side_rows at that shift."""
    per = {}
    for s in shifts:
        for a, w, i, _m, _n in rows_of(s):
            if w == i and a not in per:
                per[a] = s
    addrs = [a for a, _w, _i, _m, _n in rows_of(0)]
    runs = []
    for a in addrs:
        s = per.get(a)
        if runs and runs[-1][2] == s and runs[-1][1] + 1 == a:
            runs[-1][1] = a
        else:
            runs.append([a, a, s])
    return runs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--work", required=True)
    ap.add_argument("--carve", required=True)
    ap.add_argument("--image", required=True)
    ap.add_argument("--from", dest="lo", required=True)
    ap.add_argument("--count", type=int, default=40)
    ap.add_argument("--shift", default="0")
    ap.add_argument("--scan", type=int, default=0, help="print runs of the shift that makes words equal, |shift|<=N")
    ap.add_argument("--min", type=int, default=1, help="with --scan, print only runs of at least this many words")
    ap.add_argument("--listing", default="listing-g.txt", help="listing-0.txt: our words at origin 0 (use --shift D)")
    ap.add_argument("--groups", metavar="SYMDIR", help="print all_units' label groups (distance, first label) and stop")
    o = ap.parse_args()
    tools = os.path.abspath(os.path.join(o.carve, "..", "..", ".."))
    decode = decoder(tools)
    sh = int(o.shift, 8) if o.shift.lstrip("+-").startswith("0") else int(o.shift)
    if o.groups:
        au = load(os.path.join(HERE, "..", "nd-source-all-units-2026-12-26", "all_units.py"), "all_units")
        values = place.version_values(km, o.groups)
        rows0 = km.parse_listing(os.path.join(o.work, "listing-0.txt"), continued=True)
        ml0 = [""] + open(os.path.join(o.work, "unit.mac"), encoding="latin-1").read().split("\n")
        for d, lo, hi, labs in au.label_groups(rows0, ml0, values):
            print("distance %06o  ours %06o-%06o  at %06o  labels %s" % (d, lo, hi, (lo + d) & 0xFFFF, " ".join(labs[:6])))
        return
    img = km.load_images(o.carve)[o.image]
    if o.scan:
        # the shift that makes each word equal, tried 0 first, then -1, +1, -2, +2 ... up to the given distance
        order = [sh] + [sh + s for k in range(1, o.scan + 1) for s in (-k, k)]
        for lo, hi, s in shift_runs(lambda s: side_rows(o.work, img.get, int(o.lo, 8), o.count, s, o.listing), order):
            if hi - lo + 1 < o.min:
                continue   # short runs: zero words and data match at many shifts by chance
            print("%06o-%06o %4d words  shift %s" % (lo, hi, hi - lo + 1, "none" if s is None else "%+d" % (s - sh)))
        return
    for a, w, i, mt, nt in side_rows(o.work, img.get, int(o.lo, 8), o.count, sh, o.listing):
        mark = "  " if w == i else "!="
        print("%06o %06o %-28s %s %s %-28s | %-24s | %s" % (a, w, decode(w, a)[:28], mark,
              "------" if i is None else "%06o" % i, decode(i, a + sh)[:28], mt[:24], nt[:70]))


if __name__ == "__main__":
    main()
