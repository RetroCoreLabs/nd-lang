#!/usr/bin/env python3
"""all_units.py - every unit of ND's NPL source (NDInsight SINTRAN/NPL-SOURCE/NPL), comments removed, with the
automatic outside-name prelude and the image-word rules, compiled with our npl + mac and compared with the L07 carve.

  python3 -I all_units.py --src <NDInsight>/SINTRAN/NPL-SOURCE/NPL --symdir <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/L07
                          --carve <NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500
                          --prelude ../npl-kernel-match-2026-12-19/prelude-L07.json
                          --npl NPL --mac MAC --work DIR --out RESULT.json [--only U43]

The pieces are the pilot 2 pipeline (../nd-source-pilot2-2026-12-26/place.py: unit_lines, compile_unit, assemble) and
tools/npl/kernel-match.py (load_images, parse_listing, parse_marks, image_kinds, image_decl, apply_decls). New here:
  - the unit key: the 45 files in name order are U01..U45 (the order kernel-match's units were cut from s3vs-4.symb;
    40 of the 45 checked by their first eight SUBR names, the 5 with no SUBR sit between them);
  - where a unit is in L07: every label of our listing (origin 0) that has a value in the L07 lists gives a distance
    (value - our address). Labels next to each other with the same distance form a group; each group is assembled
    again at that distance and compared, word by word, with every carved image; the image with the most equal words
    is the place. A group one label alone places takes the group before's distance when its words agree better
    there (kernel-match.place_lone_groups: a local label can have another unit's L07 symbol name);
  - the image rules: kernel-match.image_kinds on every group's words against its image, refused_decls at the refused
    statements, and base_decls (names of a base field) over the whole unit; the declarations they give
    replace the prelude's (apply_decls), and the unit is compiled again, until no new declaration comes (at most 6
    rounds). No rule looks at a name or an address of its own: only the words and the list values.
"""
import argparse
import importlib.util
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
P2 = os.path.join(HERE, "..", "nd-source-pilot2-2026-12-26")


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


place = load(os.path.join(P2, "place.py"), "place")
km = place.load_kernel_match()
_errs = []


def errs_module():
    """../nd-source-errors-2026-12-26/errs.py (its records, group_of_line, words_at_error), loaded when first
    needed: it loads this file itself."""
    if not _errs:
        _errs.append(load(os.path.join(HERE, "..", "nd-source-errors-2026-12-26", "errs.py"), "errs"))
    return _errs[0]


LABEL_LINE = re.compile(r"^\s*([0-9A-Z]{1,5})=\*\s*$")


def label_groups(rows, mac_lines, values):
    """Groups of labels with one distance: [(distance, first address, end address, [labels])] over our listing at
    origin 0. A label is a MAC line "NAME=*" (how our npl writes a label; a "NAME=value" line is a value, not a place).
    A label with no L07 value joins the group it sits in."""
    labs = []
    for ml, addr, _words, sym in rows:
        m = LABEL_LINE.match(mac_lines[ml - 1]) if 0 < ml <= len(mac_lines) else None
        if sym and m:
            labs.append((addr, sym))
    end = max((addr + len(words) for _ml, addr, words, _s in rows if words), default=0)
    groups = []
    for addr, sym in labs:
        if sym not in values:
            continue
        d = (values[sym] - addr) & 0xFFFF
        if groups and groups[-1][0] == d:
            groups[-1][3].append(sym)
        else:
            groups.append([d, addr, None, [sym]])
    first = min((addr for _ml, addr, words, _s in rows if words), default=0)
    if groups:
        groups[0][1] = min(groups[0][1], first)
    for i, g in enumerate(groups):
        g[2] = groups[i + 1][1] if i + 1 < len(groups) else end
    return groups


def line_names(work, names):
    """{listing MAC line: outside names on its NPL line}: unit.map holds the NPL line of every MAC line of unit.mac;
    the listing's line 1 is the ORIGIN/ line, so listing line m is unit.mac line m - 1."""
    mp = os.path.join(work, "unit.map")
    if not os.path.exists(mp):
        return {}
    nplof = [int(x) for x in open(mp).read().split()]
    src = open(os.path.join(work, "unit.npl"), encoding="latin-1").read().split("\n")
    out = {}
    for i, nl in enumerate(nplof):
        if 0 < nl <= len(src):
            hit = {km.canon5(n) for n in re.findall(r"[0-9A-Z]+", src[nl - 1].upper())} & names
            if hit:
                out[i + 2] = hit
    return out


def compare(rows, lo, hi, img):
    """(equal, compared, [(address, ours, image, MAC line)]) for the words of ROWS in [lo, hi) against IMG."""
    eq = n = 0
    diffs = []
    for ml, addr, words, _s in rows:
        for k, w in enumerate(words):
            a = addr + k
            if not lo <= a < hi:
                continue
            i = img.get(a)
            n += 1
            if i == w:
                eq += 1
            else:
                diffs.append((a, w, i, ml))
    return eq, n, diffs


def best_image(images, rows, lo, hi):
    best = (-1, None)
    keys = []
    for key, img in images.items():
        if img.get(lo) is None and img.get(hi - 1) is None:
            continue
        e = compare(rows, lo, hi, img)[0]
        if e > best[0]:
            best, keys = (e, key), [key]
        elif e == best[0]:
            keys.append(key)
    return best[1], keys


def run_unit(o, key, unit, pre_lines, kinds, values, marks, images, work):
    res = {"unit": key, "file": os.path.basename(unit), "rounds": [], "image_decls": {}, "conflicts": {}}
    try:
        plines, body = place.unit_lines(km, unit, work, pre_lines)
    except ValueError as e:
        res["error"] = str(e)
        return res
    names = set(kinds)
    for rnd in range(6):
        text = place.compile_unit(km, o.npl, plines, body, work, values)
        if text is None:
            res["error"] = "our npl wrote no MAC text"
            return res
        lst0, ml0, _d = place.assemble(km, o.mac, text, "0", marks, values, work, "0")
        rows0 = km.parse_listing(lst0, continued=True)
        groups = label_groups(rows0, ml0, values)
        lnames = line_names(work, names)
        out = []
        decls = {}
        conflicts = {}
        undefined = set()
        asm = {}   # {distance: (listing rows, MAC lines)}, the unit assembled once per distance

        def at(d):
            if d not in asm:
                lst, ml, _defs = place.assemble(km, o.mac, text, "%o" % d, marks, values, work, "g")
                mo = open(os.path.join(work, "mac-g.out"), encoding="latin-1").read()
                undefined.update(re.findall(r"^UNDEFINED: (\S+)", mo, re.M))
                asm[d] = (km.parse_listing(lst, continued=True), ml)
            return asm[d]

        def window(i, d):
            """(first, end address, rows, MAC lines, best_image) of group i assembled at distance d."""
            rows, ml = at(d)
            glo, ghi = (groups[i][1] + d) & 0xFFFF, (groups[i][2] + d) & 0xFFFF
            return glo, ghi, rows, ml, best_image(images, rows, glo, ghi)

        def equal_at(i, d):
            glo, ghi, rows, _ml, (ik, _k) = window(i, d)
            return -1 if ik is None else compare(rows, glo, ghi, images[ik])[0]

        # a group one label alone places is checked against the words (kernel-match.place_lone_groups)
        dists = km.place_lone_groups([(g[0], g[3]) for g in groups], equal_at)
        placed = [(g[3],) + window(i, dists[i]) for i, g in enumerate(groups)]
        # the unit's main image: the one with the most words over the groups it is best for; every group inside it is
        # compared there (a short group can match words anywhere)
        votes = {}
        for _l, glo, ghi, rows, _m, (ik, keys) in placed:
            for k in keys:
                votes[k] = votes.get(k, 0) + (ghi - glo)
        main = max(votes, key=votes.get) if votes else None
        gplaced = {}   # {index in out: (rows, image)}, the form errs.words_at_error takes
        buses = []     # the uses of names whose value does not fit a DISP, for the base-field rule (base_decls)
        for labs, glo, ghi, rows, ml, (ik, keys) in placed:
            if ik is None:
                out.append({"labels": labs, "from": "%06o" % glo, "words": ghi - glo, "image": None})
                continue
            if main is not None and images[main].get(glo) is not None:
                ik = main
            eq, n, diffs = compare(rows, glo, ghi, images[ik])
            grows = [r for r in rows if glo <= r[1] < ghi]
            kinds, conf, iwords = km.image_kinds(grows, ml, names, values, images[ik].get, lnames)
            gplaced[len(out)] = (rows, images[ik])
            buses.extend(km.listing_base_uses(grows, ml, names, values, images[ik].get, lnames))
            for nm, k in kinds.items():
                t = km.image_decl(k, nm, values[nm], iwords[nm])
                if t is not None:
                    decls.setdefault(nm, set()).add(t)
            for nm, ks in conf.items():
                conflicts[nm] = ks
            out.append({"labels": labs, "from": "%06o" % glo, "words": ghi - glo, "image": ik,
                        "also": [k for k in keys if k != ik], "equal": eq, "compared": n,
                        "diffs": [("%06o" % a, "%06o" % w, None if i is None else "%06o" % i,
                                   ml[m - 1].strip() if 0 < m <= len(ml) else "") for a, w, i, m in diffs]})
        # the six rules at the statements our npl refused (kernel-match.refused_decls): the error records, each
        # with the image words where its statement's code sits (errs.py, which counts the words after an error)
        er = errs_module()
        recs = er.records(o.npl, work)
        nerr = len(recs)
        if recs:
            nplof = [int(x) for x in open(os.path.join(work, "unit.map")).read().split()]
            src = open(os.path.join(work, "unit.npl"), encoding="latin-1").read().split("\n")
            g_of = er.group_of_line(o, {"rounds": [{"groups": out}]}, work, text, marks, values)
            ats = {}
            for r in recs:
                eg = next((g_of[ln] for ln in range(r["line"], r["line"] + 50) if ln in g_of), None)
                w = er.words_at_error(gplaced, eg, r["line"], nplof)
                if w:
                    # read where our words before the statement stand in the image (kernel-match.statement_shift)
                    getw = gplaced[eg][1].get
                    ours = {a + j: x for _ml, a, ws, _s in gplaced[eg][0] for j, x in enumerate(ws)}
                    end = int(w[0], 8)
                    end = (end + km.statement_shift(ours, getw, end)) & 0xFFFF
                    ats[id(r)] = ([(end + k, getw(end + k)) for k in range(len(w[2]))], getw)
            rdecls, rconf = km.refused_decls(recs, src, plines, values, lambda r: ats.get(id(r)))
            # a name in no list inside a refused quoted sum R+"U-K" (kernel-match.quoted_sum_decls)
            qdecls, qconf = km.quoted_sum_decls(recs, src, values, lambda r: ats.get(id(r)))
            rconf.update(qconf)
            rdecls.update(qdecls)
            conflicts.update(rconf)
            for nm, t in rdecls.items():
                decls.setdefault(nm, set()).add(t)
            buses.extend(km.refused_base_uses(recs, src, values, lambda r: ats.get(id(r))))
        # the base-field rule (kernel-match.base_decls): a base the image loads into the register of its uses
        # (base_loaded) and a list symbol's value; both checks of every candidate base go into the round
        bdecls, bconf, bbases, bchecks = km.base_decls(buses, values)
        conflicts.update(bconf)
        for nm, t in bdecls.items():
            decls.setdefault(nm, set()).add(t)
        new = {}
        for nm, ts in decls.items():
            # the texts of one name that are one declaration (kernel-match.merge_decls)
            t = km.merge_decls(ts)
            if t is None:
                conflicts[nm] = sorted(ts)
                continue
            # the name's whole present declaration (a DISP triple whole): "INTEGER 9CLO0" is new against
            # "DISP 4127; INTEGER 9CLO0; PSID" (the part-by-part test took it as already there)
            if km.current_decl(plines, nm) != t:
                new[nm] = t
        res["rounds"].append({"groups": out, "new_decls": new, "undefined": sorted(undefined), "npl_errors": nerr,
                              "bases": {"%06o" % b: ns for b, ns in bbases.items()},
                              "base_checks": {"%06o" % b: {"loaded": ld, "symbols": sy}
                                              for b, (ld, sy) in bchecks.items()}})
        res["conflicts"].update(conflicts)
        if not new:
            break
        res["image_decls"].update(new)
        plines, noroom = km.apply_decls(plines, new)
        if noroom:
            res.setdefault("no_room", []).extend(noroom)
    res["prelude"] = plines
    return res


def main():
    ap = argparse.ArgumentParser()
    for a in ("src", "symdir", "carve", "prelude", "npl", "mac", "work", "out"):
        ap.add_argument("--" + a, required=True)
    ap.add_argument("--only", action="append")
    o = ap.parse_args()
    files = sorted(f for f in os.listdir(o.src) if f.upper().endswith(".NPL"))
    pre = json.load(open(o.prelude))["units"]
    values = place.version_values(km, o.symdir)
    marks = km.parse_marks(open(os.path.join(o.symdir, "LIBRARY-MARKS.SYMB.TXT"), encoding="latin-1").read())
    images = km.load_images(o.carve)
    results = []
    for i, f in enumerate(files, 1):
        key = "U%02d" % i
        if o.only and key not in o.only:
            continue
        work = os.path.join(o.work, key)
        os.makedirs(work, exist_ok=True)
        r = run_unit(o, key, os.path.join(o.src, f), pre[key]["lines"], pre[key]["kinds"], values, marks, images, work)
        results.append(r)
        last = r["rounds"][-1]["groups"] if r.get("rounds") else []
        eq = sum(g.get("equal", 0) for g in last)
        n = sum(g.get("compared", 0) for g in last)
        print("%s %-22s rounds %d image decls %d equal %d/%d %s" % (key, f, len(r.get("rounds", [])),
              len(r["image_decls"]), eq, n, r.get("error", "")), flush=True)
    json.dump(results, open(o.out, "w"), indent=1)


if __name__ == "__main__":
    main()
