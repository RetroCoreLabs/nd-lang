#!/usr/bin/env python3
"""segment.py - one L07 segment made from ND's own NPL source: the units of the segment, each washed and with its
outside-name prelude decided by the image rules (../nd-source-all-units-2026-12-26/all_units.py run_unit), joined
into ONE NPL text in segment order, compiled once with our npl, assembled once with our mac and compared with every
word of the carved segment.

  python3 -I segment.py --src <NDInsight>/SINTRAN/NPL-SOURCE/NPL --symdir <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/L07
                        --carve <NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500
                        --prelude ../npl-kernel-match-2026-12-19/prelude-L07.json
                        --npl NPL --mac MAC --work DIR --out RESULT.json
                        --segment 060-S3SECOM --units U43,U44,U45 --origin PITST --end EEXCC
                        [--real-mac REAL.MAC]

The text, in this order:
  1. the preludes of the units joined (merge_preludes): the first unit's lines, then every declaration of the later
     units that no earlier line has; a name declared twice with two texts is a conflict (reported, the first kept);
     a name that one of the unit bodies declares itself (kernel-match.unit_declared) loses its prelude declaration,
     since in one text it is defined there;
  2. "*ORIGIN/" - the build file's own line (s3vs-4.symb line 16128: "*PITST/" before "@DEV (S-S-L)XC-P2-1:NPL");
  3. the unit bodies, in segment order;
  4. "*END=*" - the build file's own line after the last unit (s3vs-4.symb: "*EEXCC=*").
Lines 2 and 4 come from the build file, not from a unit; the unit bodies are ND's source with comments taken off
(place.unit_lines: clean-unit.py, strip.py, add-prelude.py), nothing else changed.

--real-mac: instead of compiling, take this MAC text (the real NPL-1896D's output for the same NPL text) and run
steps rewrite_mac / assemble / compare on it, so its words are compared the same way.
"""
import argparse
import importlib.util
import json
import os
import re
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


au = load(os.path.join(HERE, "..", "nd-source-all-units-2026-12-26", "all_units.py"), "all_units")
place, km = au.place, au.km

DECL_NAME = re.compile(r"^(?:SYMBOL|SUBR|\*|(?:INTEGER|DOUBLE|REAL|TRIPLE)(?: POINTER| ARRAY)?)\s*([0-9A-Z]+)")


def prelude_decls(lines):
    """[(name, declaration text)] of prelude LINES in order: a "DISP v; ...; PSID" triple and a "SUBR N; RBUS" pair
    are one declaration (the same grouping as kernel-match._find_decl); "SYMBOL A=1", "*A=1", "INTEGER A" one each."""
    out = []
    for line in lines:
        parts = [p.strip() for p in line.split(";")]
        j = 0
        while j < len(parts):
            p = parts[j]
            if p.startswith("DISP") and j + 2 < len(parts) and parts[j + 2] == "PSID":
                m = DECL_NAME.match(parts[j + 1])
                out.append((m.group(1) if m else parts[j + 1], "; ".join(parts[j:j + 3])))
                j += 3
                continue
            if p.startswith("SUBR") and j + 1 < len(parts) and parts[j + 1] == "RBUS":
                out.append((DECL_NAME.match(p).group(1), p + "; RBUS"))
                j += 2
                continue
            m = DECL_NAME.match(p)
            if m:
                out.append((m.group(1), p))
            j += 1
    return out


def merge_preludes(preludes, declared):
    """One prelude for the joined text (module doc, step 1). Returns (lines, conflicts {name: [texts]},
    dropped [names a body declares])."""
    merged = list(preludes[0])
    have = dict(prelude_decls(merged))
    conflicts = {}
    for pl in preludes[1:]:
        add = []
        for nm, text in prelude_decls(pl):
            if nm in have:
                if have[nm] != text:
                    conflicts.setdefault(nm, [have[nm]]).append(text)
                    # "SYMBOL N=v" writes the MAC line N=v itself (km.rewrite_prelude), so it covers "*N=v"
                    if text == "SYMBOL " + have[nm][1:]:
                        merged, _n = km.apply_decls(merged, {nm: text})
                        have[nm] = text
                continue
            have[nm] = text
            add.append(text)
        # new lines at the end, not km.apply_decls/_add_line: that joins a part after a line's last part, and when
        # that is a "*" MAC part the new part becomes MAC text (a * line runs to the line end, npl.c star_clean)
        merged += km._split_line([t for t in add if not t.startswith("*")]) + [t for t in add if t.startswith("*")]
    dropped = sorted(nm for nm in have if nm in declared)
    merged, _n = km.apply_decls(merged, {nm: "" for nm in dropped})
    return merged, conflicts, dropped


def body_declared(npl, lines, work):
    """The names the unit bodies declare themselves (kernel-match.unit_declared over npl --tokens)."""
    p = os.path.join(work, "bodies.npl")
    open(p, "w", encoding="latin-1", newline="\n").write("\n".join(lines) + "\n")
    tk = subprocess.run([npl, "--tokens", p], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                        stderr=subprocess.DEVNULL)
    tokens = json.loads(tk.stdout.decode("latin-1") or "[]")
    return {km.canon5(n) for n in km.unit_declared(lines, tokens, 1)}


def runs(diffs):
    """Neighbouring different addresses joined: [(first, last, [(addr, ours, image, MAC line, unit)])]."""
    out = []
    for d in diffs:
        if out and d[0] == out[-1][1] + 1:
            out[-1][1] = d[0]
            out[-1][2].append(d)
        else:
            out.append([d[0], d[0], [d]])
    return out


def main():
    ap = argparse.ArgumentParser()
    for a in ("src", "symdir", "carve", "prelude", "npl", "mac", "work", "out", "segment", "units", "origin", "end"):
        ap.add_argument("--" + a, required=True)
    ap.add_argument("--real-mac")
    ap.add_argument("--edits")
    o = ap.parse_args()
    files = sorted(f for f in os.listdir(o.src) if f.upper().endswith(".NPL"))
    pre = json.load(open(o.prelude))["units"]
    values = place.version_values(km, o.symdir)
    marks = km.parse_marks(open(os.path.join(o.symdir, "LIBRARY-MARKS.SYMB.TXT"), encoding="latin-1").read())
    images = km.load_images(o.carve)
    img = images[o.segment]
    keys = o.units.split(",")
    preludes, bodies, unit_res = [], [], []
    for key in keys:
        path = os.path.join(o.src, files[int(key[1:]) - 1])
        uw = os.path.join(o.work, key)
        os.makedirs(uw, exist_ok=True)
        r = au.run_unit(o, key, path, pre[key]["lines"], pre[key]["kinds"], values, marks, images, uw)
        _pl, body = place.unit_lines(km, path, uw, pre[key]["lines"])
        preludes.append(r["prelude"])
        bodies.append((key, os.path.basename(path), body))
        last = r["rounds"][-1]["groups"]
        unit_res.append({"unit": key, "file": os.path.basename(path),
                         "alone_equal": sum(g.get("equal", 0) for g in last),
                         "alone_compared": sum(g.get("compared", 0) for g in last)})
    sw = os.path.join(o.work, "seg")
    os.makedirs(sw, exist_ok=True)
    blines = ["*%s/" % o.origin]
    spans = []   # (unit, first NPL line in the body list, end)
    for key, _f, body in bodies:
        spans.append((key, len(blines), len(blines) + len(body)))
        blines += body
    blines.append("*%s=*" % o.end)
    declared = body_declared(o.npl, blines, sw)
    merged, conflicts, dropped = merge_preludes(preludes, declared)
    if o.edits:
        # a probe of one cause, written by hand (place.read_edits form "NAME => TEXT"); never a rule
        merged, _n = km.apply_decls(merged, place.read_edits(o.edits))
    np = len(merged)
    if o.real_mac:
        text = open(o.real_mac, encoding="latin-1").read()
        ints = [nm for nm, t in prelude_decls(merged) if re.match(r"^(?:INTEGER|DOUBLE|REAL) (?:ARRAY )?\w+$", t)]
        text = km.rewrite_mac(text, ints, values)
    else:
        text = place.compile_unit(km, o.npl, merged, blines, sw, values)
    diag = open(os.path.join(sw, "unit.diag"), encoding="latin-1").read() if os.path.exists(
        os.path.join(sw, "unit.diag")) else ""
    # a one-letter tag, as all_units' "g": km.parse_listing reads the listing in fixed columns, and a longer file
    # name ("unit-seg.symb:1000") overflows mac's 16-wide source column, so every row past MAC line 999 is lost
    lst, ml, defs = place.assemble(km, o.mac, text, "0", marks, values, sw, "s")
    macout = open(os.path.join(sw, "mac-s.out"), encoding="latin-1").read()
    rows = km.parse_listing(lst, continued=True)
    nplof = [int(x) for x in open(os.path.join(sw, "unit.map")).read().split()] if not o.real_mac else []

    def unit_of(mline):
        # listing line m is unit.mac line m - 1 (the ORIGIN line in front); unit.map: its NPL line
        i = mline - 2
        if not 0 <= i < len(nplof):
            return "?"
        b = nplof[i] - 1 - np
        if b < 0:
            return "prelude"
        for key, lo, hi in spans:
            if lo <= b < hi:
                return key
        return "build line"

    ours = {}
    for mline, addr, words, _s in rows:
        for k, w in enumerate(words):
            ours[addr + k] = (w, mline)
    addrs = list(range(img.base, img.base + len(img.words)))
    eq = 0
    diffs = []
    per_unit = {}
    for a in addrs:
        w, mline = ours.get(a, (None, 0))
        u = unit_of(mline) if mline else "no word of ours"
        pu = per_unit.setdefault(u, [0, 0])
        pu[1] += 1
        if w == img.get(a):
            eq += 1
            pu[0] += 1
        else:
            diffs.append((a, w, img.get(a), ml[mline - 1].strip() if 0 < mline <= len(ml) else "", u))
    outside = sorted(a for a in ours if a not in set(addrs))
    # Second view, to find the causes behind a shift: all_units.label_groups (labels with one distance between
    # our address and the L07 value) and each group compared at its distance. Not the segment's count: a word
    # equal here only is not at its L07 address in our text.
    groups = []
    for d, glo, ghi, labs in au.label_groups(rows, ml, values):
        rd = [(m, (a + d) & 0xFFFF, w, s) for m, a, w, s in rows if glo <= a < ghi]
        geq, gn, gd = au.compare(rd, (glo + d) & 0xFFFF, (ghi + d) & 0xFFFF, img)
        groups.append({"distance": "%06o" % d, "from": "%06o" % glo, "to": "%06o" % ghi, "labels": labs,
                       "equal": geq, "compared": gn,
                       "diffs": [("%06o" % a, "%06o" % w, None if i is None else "%06o" % i,
                                  ml[m - 1].strip() if 0 < m <= len(ml) else "", unit_of(m)) for a, w, i, m in gd]})
    res = {"groups": groups,"segment": o.segment, "units": unit_res, "prelude_lines": np, "conflicts": conflicts,
           "dropped_declarations": dropped, "npl_diagnostics": diag.strip().split("\n") if diag.strip() else [],
           "mac_output": macout.strip().split("\n")[-20:], "mac_defines": defs,
           "equal": eq, "total": len(addrs), "per_unit": per_unit,
           "words_of_ours_outside_segment": len(outside),
           "runs": [{"from": "%06o" % f, "to": "%06o" % t, "words": t - f + 1,
                     "diffs": [("%06o" % a, None if w is None else "%06o" % w, "%06o" % i, line, u)
                               for a, w, i, line, u in ds]} for f, t, ds in runs(diffs)]}
    json.dump(res, open(o.out, "w"), indent=1)
    print("%s: %d of %d words equal; npl diagnostics %d; prelude %d lines, conflicts %d, dropped %d"
          % (o.segment, eq, len(addrs), len(res["npl_diagnostics"]), np, len(conflicts), len(dropped)))
    for u, (e, n) in per_unit.items():
        print("  %-16s %d/%d" % (u, e, n))
    for r in res["runs"]:
        print("  run %s-%s %d words  %s" % (r["from"], r["to"], r["words"], r["diffs"][0][3:]))
    for g in groups:
        print("  group %s-%s at +%s: %d/%d %s" % (g["from"], g["to"], g["distance"], g["equal"], g["compared"],
                                                 ",".join(g["labels"][:3])))


if __name__ == "__main__":
    main()
