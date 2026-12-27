#!/usr/bin/env python3
"""errs.py - every error record of our npl on the units of ../nd-source-all-units-2026-12-26, with what is needed to
sort it by cause, and the different words that follow it.

  python3 -I errs.py --result RESULT.json --work WORK --npl NPL --mac MAC --symdir <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/L07
                     --carve <NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500 --out ERRS.json

WORK is the --work folder all_units.py wrote (one Unn folder per unit, its last unit.npl in each). Nothing is
compiled differently: unit.npl is compiled again with our npl --messages=json (the same records as unit.diag, with
the source line), and the last round's groups of RESULT.json are assembled again (all_units.label_groups,
place.assemble, all_units.compare) to know the NPL line of every different word.

Words after an error: a different word is counted for the last error whose NPL line is at or before the word's NPL
line, in the same label group (a group is placed at its own distance, so a shift ends where the next group starts).
A different word with no error before it in its group is counted for no error.

Per record: unit, line, classic text, element, the source line, the prelude line that declares the element (or
none), the element's L07 list value (or none), the words counted for it."""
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


def records(npl, work):
    """Our npl's error records on WORK/unit.npl, in the json form (line, classic, element)."""
    out = os.path.join(work, "errs.json")
    subprocess.run([npl, "--messages=json", os.path.join(work, "unit.npl"), os.path.join(work, "errs.mac"), out],
                   stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return json.load(open(out)) if os.path.exists(out) else []


def decl_of(plines, name):
    """The prelude line (one ';' part) that declares NAME, or None."""
    pat = re.compile(r"(?<![0-9A-Z])" + re.escape(name) + r"(?![0-9A-Z])")
    for line in plines:
        for part in line.split(";"):
            if pat.search(part):
                return line.strip()
    return None


def word_lines(o, r, work, text, marks, values, images):
    """([(group index, NPL line, MAC line)] of every different word of the last round (all_units' groups, assembled
    again), {group index: (rows of its assembly, image)})."""
    nplof = [int(x) for x in open(os.path.join(work, "unit.map")).read().split()]
    last = r["rounds"][-1]["groups"]
    out = []
    placed = {}
    lst0, ml0, _d = place.assemble(km, o.mac, text, "0", marks, values, work, "e0")
    groups = au.label_groups(km.parse_listing(lst0, continued=True), ml0, values)
    for gi, g in enumerate(last):
        if not g.get("image"):
            continue
        glo = int(g["from"], 8)
        ghi = (glo + g["words"]) & 0xFFFF
        dist = None
        for d, _lo, _hi, labs in groups:
            if labs == g["labels"]:
                dist = d
        if dist is None:
            continue
        lst, _ml, _defs = place.assemble(km, o.mac, text, "%o" % dist, marks, values, work, "e")
        rows = km.parse_listing(lst, continued=True)
        _eq, _n, diffs = au.compare(rows, glo, ghi, images[g["image"]])
        placed[gi] = (rows, images[g["image"]])
        for _a, _w, _i, ml in diffs:
            k = ml - 2   # listing line m is unit.mac line m - 1 (all_units.line_names)
            out.append((gi, nplof[k] if 0 <= k < len(nplof) else 0, ml))
    return out, placed


def words_at_error(placed, gi, line, nplof, n):
    """(image address, our words, image words) of the N words of the refused statement at LINE in group GI (N: the
    words ND's build wrote for that line, read from its listing, line_words). They start where our words before it
    stand in the image: the address after the last word our npl wrote for the lines before LINE, moved by
    kernel-match.statement_shift. Our words are listed from that last word on. None when our npl wrote nothing
    before LINE or N is not known."""
    if gi not in placed or n is None:
        return None
    rows, img = placed[gi]
    end = None
    ours = {}
    for ml, addr, words, _s in rows:
        for j, w in enumerate(words):
            ours[addr + j] = w
        k = ml - 2
        if words and 0 <= k < len(nplof) and nplof[k] < line:
            end = max(end or 0, addr + len(words))
    if end is None:
        return None
    start = (end + km.statement_shift(ours, img.get, end)) & 0xFFFF
    return ("%06o" % start, ["%06o" % ours[a] if a in ours else None for a in range(end, end + n)],
            ["%06o" % img.get(a) if img.get(a) is not None else None for a in range(start, start + n)])


def line_words(lw, front, line):
    """The words ND's build wrote for unit.npl line LINE: LW one entry per line of the cleaned unit
    (kernel-match.listing_line_words, all_units' "line_words"), FRONT the unit.npl lines in front of the cleaned unit's
    text (the prelude and the "@STLIB" lines, all_units.run_unit). None when LINE is not a line of the cleaned unit."""
    k = line - 1 - front
    return lw[k] if lw and 0 <= k < len(lw) else None


def group_of_line(o, r, work, text, marks, values):
    """{NPL line: group index} for the lines whose words lie in a group of the last round."""
    nplof = [int(x) for x in open(os.path.join(work, "unit.map")).read().split()]
    lst0, ml0, _d = place.assemble(km, o.mac, text, "0", marks, values, work, "e0")
    rows0 = km.parse_listing(lst0, continued=True)
    groups = au.label_groups(rows0, ml0, values)
    last = r["rounds"][-1]["groups"]
    idx = {tuple(g["labels"]): i for i, g in enumerate(last)}
    out = {}
    for _d, lo, hi, labs in groups:
        gi = idx.get(tuple(labs))
        if gi is None:
            continue
        for ml, addr, _w, _s in rows0:
            k = ml - 2
            if lo <= addr < hi and 0 <= k < len(nplof):
                out.setdefault(nplof[k], gi)
    return out


def main():
    ap = argparse.ArgumentParser()
    for a in ("result", "work", "npl", "mac", "symdir", "carve", "out"):
        ap.add_argument("--" + a, required=True)
    o = ap.parse_args()
    values = place.version_values(km, o.symdir)
    marks = km.parse_marks(open(os.path.join(o.symdir, "LIBRARY-MARKS.SYMB.TXT"), encoding="latin-1").read())
    images = km.load_images(o.carve)
    allrec = []
    for r in json.load(open(o.result)):
        work = os.path.join(o.work, r["unit"])
        recs = records(o.npl, work)
        if not recs:
            continue
        src = open(os.path.join(work, "unit.npl"), encoding="latin-1").read().split("\n")
        plines = r["prelude"]
        # the unit's library marks as all_units.py assembled it (unit_marks_of: what its listing proves)
        ch = r.get("marks_changed", {})
        umarks = km.unit_marks(marks, ch.get("on", []), ch.get("off", []))
        # the MAC text as the last compile wrote it, with the stand-ins' values (place.compile_unit does this)
        text = place.compile_unit(km, o.npl, plines, src[len(plines):], work, values) or ""
        wl, placed = word_lines(o, r, work, text, umarks, values, images) if r["rounds"][-1]["groups"] else ([], {})
        nplof = [int(x) for x in open(os.path.join(work, "unit.map")).read().split()]
        g_of = group_of_line(o, r, work, text, umarks, values) if wl else {}
        counts = [0] * len(recs)
        egs = []
        for e in recs:
            # the group of the error line, or (a line that wrote no word) of the next line that did
            eg = None
            for ln in range(e["line"], e["line"] + 50):
                if ln in g_of:
                    eg = g_of[ln]
                    break
            egs.append(eg)
        for gi, nl, _ml in wl:
            best = None
            for k, e in enumerate(recs):
                if egs[k] == gi and e["line"] <= nl and (best is None or recs[best]["line"] <= e["line"]):
                    best = k
            if best is not None:
                counts[best] += 1
        for k, e in enumerate(recs):
            el = e.get("element") or ""
            allrec.append({"unit": r["unit"], "line": e["line"], "classic": e["classic"], "element": el,
                           "source": src[e["line"] - 1].strip() if 0 < e["line"] <= len(src) else "",
                           "in_prelude": e["line"] <= len(plines),
                           "decl": decl_of(plines, el) if el and not el.startswith(",") else None,
                           "value": "%o" % values[el] if el in values else None,
                           "words": counts[k], "diff_words_unit": len(wl),
                           "at": words_at_error(placed, egs[k], e["line"], nplof, line_words(r.get("line_words"), r.get("front", 0), e["line"]))})
        print("%s %d records, %d different words, %d counted" % (r["unit"], len(recs), len(wl), sum(counts)),
              flush=True)
    json.dump(allrec, open(o.out, "w"), indent=1)


if __name__ == "__main__":
    main()
