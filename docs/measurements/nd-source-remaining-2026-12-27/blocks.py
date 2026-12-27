#!/usr/bin/env python3
"""blocks.py - is a library-mark block the cause of the words account.py put after it? (class 2, "option block").

  python3 -I blocks.py --result RESULT.json --account ACCOUNT.json --work WORK --npl NPL --mac MAC
                       --src <NDInsight>/SINTRAN/NPL-SOURCE/NPL --symdir <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/L07
                       --carve <NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500 [--top 3]

For the TOP blocks with the most class-2 words (account.json detail '*"NAME line K'):
  L07 length   ND's listing: from the *"EXPR line to the next *" line, the address difference (kernel-match.listing_rows,
               region_end, MARK_TEXT: the reading listing_mark_names does); the K-th such line is the one with the same
               EXPR and the same number of identical EXPR lines before it as unit.npl line K. Moved to L07's address
               by macros.l07_distance;
  our length   our MAC text compiled again as account.py does (place.compile_unit, the unit's marks), assembled at
               origin 0: from the first word after the *" MAC line of NPL line K (unit.map) to the first word at or
               after the next *" MAC line;
  the check    our words just before the block against the image just before the L07 block, and our words just after
               our block against the image just after the L07 block (the image of the result group that holds the
               L07 address, macros.image_of). Both equal and the lengths different = the block is the difference."""
import argparse
import importlib.util
import json
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("macros", os.path.join(HERE, "macros.py"))
mc = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mc)
acc, km, place = mc.acc, mc.km, mc.place
SIDE = 16   # words compared on each side of the block
DETAIL = re.compile(r'^\*"(\S*) line (\d+)')


# a mark line: *"EXPR in the NPL text and ND's listing, "EXPR in our MAC text (L07 U06 line 937 *"8DBUG is MAC
# line '"8DBUG')
MARK = re.compile(r'^\*?"(.*)$')


def expr_of(text):
    """The EXPR of a *"EXPR or "EXPR line (comment off), or None."""
    m = MARK.match(text.strip())
    return m.group(1).split("%", 1)[0].strip() if m else None


def l07_block(listing, src, line, values):
    """(L07 start address, L07 length, EXPR) of the block at unit.npl line LINE, or None."""
    ex = expr_of(src[line - 1])
    nth = sum(1 for t in src[:line - 1] if expr_of(t) == ex)
    rows = km.listing_rows(mc.listing_lines(listing))
    k = 0
    for i, (addr, text, quoted) in enumerate(rows):
        if quoted or expr_of(text) != ex:
            continue
        if k == nth:
            d = mc.l07_distance(rows, i, values)
            if d is None:
                return None
            return (addr + d) & 0xFFFF, km.region_end(rows, i, km.MARK_TEXT) - addr, ex
        k += 1
    return None


def our_block(o, r, work, umarks, values, line):
    """(placed start, our length, {placed address: word}, image key) of the block at unit.npl LINE: our MAC text
    assembled at the distance its result group was compared at (as account.diff_lines), so the start is where our
    block stands in L07 when the code before it has L07's length. None when the block or its group is not found."""
    src = open(os.path.join(work, "unit.npl"), encoding="latin-1").read().split("\n")
    plines = acc.compared_prelude(r)
    text = place.compile_unit(km, o.npl, plines, src[len(plines):], work, values) or ""
    lst0, ml0, _d = place.assemble(km, o.mac, text, "0", umarks, values, work, "b0")
    rows0 = km.parse_listing(lst0, continued=True)
    mac = text.split("\n")
    nplof = [int(x) for x in open(os.path.join(work, "unit.map")).read().split()]
    j = next((i for i, nl in enumerate(nplof) if nl == line and i < len(mac) and expr_of(mac[i]) is not None), None)
    if j is None:
        return None
    j2 = next((i for i in range(j + 1, len(mac)) if expr_of(mac[i]) is not None), len(mac))
    # listing line m is MAC text line m - 2 (0-based; account.diff_lines)
    start0 = min((a for ml, a, ws, _s in rows0 if ws and ml - 2 > j), default=None)
    end0 = min((a for ml, a, ws, _s in rows0 if ws and ml - 2 >= j2), default=None)
    if start0 is None or end0 is None:
        return None
    groups = acc.er.au.label_groups(rows0, ml0, values)
    last = r["rounds"][-1]["groups"]
    gi = next((k for k, g in enumerate(groups) if g[1] <= start0 < g[2]), None)
    if gi is None or gi >= len(last) or not last[gi].get("image"):
        return None
    dist = (int(last[gi]["from"], 8) - groups[gi][1]) & 0xFFFF
    lst, _ml, _d = place.assemble(km, o.mac, text, "%o" % dist, umarks, values, work, "b")
    words = {}
    for ml, addr, ws, _s in km.parse_listing(lst, continued=True):
        for t, w in enumerate(ws):
            words[addr + t] = w
    return (start0 + dist) & 0xFFFF, end0 - start0, words, last[gi]["image"]


def main():
    ap = argparse.ArgumentParser()
    for a in ("result", "account", "work", "npl", "mac", "src", "symdir", "carve"):
        ap.add_argument("--" + a, required=True)
    ap.add_argument("--top", type=int, default=3)
    o = ap.parse_args()
    values = place.version_values(km, o.symdir)
    marks = km.parse_marks(open(os.path.join(o.symdir, "LIBRARY-MARKS.SYMB.TXT"), encoding="latin-1").read())
    images = km.load_images(o.carve)
    count = {}
    for unit, u in json.load(open(o.account))["units"].items():
        for w in u["words"]:
            m = DETAIL.match(w[1])
            if w[0].startswith("2 option") and m:
                count[(unit, m.group(1), int(m.group(2)))] = count.get((unit, m.group(1), int(m.group(2))), 0) + 1
    res = {r["unit"]: r for r in json.load(open(o.result))}
    for (unit, name, line), n in sorted(count.items(), key=lambda kv: -kv[1])[:o.top]:
        r = res[unit]
        work = os.path.join(o.work, unit)
        ch = r.get("marks_changed", {})
        umarks = km.unit_marks(marks, ch.get("on", []), ch.get("off", []))
        src = open(os.path.join(work, "unit.npl"), encoding="latin-1").read().split("\n")
        lb = l07_block(os.path.join(o.src, r["file"]), src, line, values)
        ob = our_block(o, r, work, umarks, values, line)
        print('%s %s line %d *"%s: %d class-2 words; mark %s in the unit\'s marks' % (
            unit, r["file"], line, lb[2] if lb else name, n, "is" if name in umarks else "is not"))
        if lb is None or ob is None:
            print("    not read: L07 block %s, our block %s" % (lb is not None, ob is not None))
            continue
        _ls, ll, _ex = lb
        ps, ol, ours, key = ob
        img = images[key]
        print("    L07 block %d words (ND's listing); ours %d words, placed at %06o in %s; difference %d" % (
            ll, ol, ps, key, ll - ol))
        before = sum(1 for t in range(1, SIDE + 1) if ours.get(ps - t) is not None and ours.get(ps - t) == img.get(ps - t))
        after = sum(1 for t in range(SIDE) if ours.get(ps + ol + t) is not None
                    and ours.get(ps + ol + t) == img.get(ps + ll + t))
        inside = sum(1 for t in range(min(ol, ll)) if ours.get(ps + t) == img.get(ps + t))
        print("    %d words before the block: %d equal; %d words after it (ours after our end, the image after the L07 "
              "length): %d equal; inside, the first %d words: %d equal" % (SIDE, before, SIDE, after, min(ol, ll), inside))
        print("    image from %06o: %s" % (ps, " ".join("%06o" % (img.get(ps + t) or 0) for t in range(min(ll, 10)))))
        print("    ours  from %06o: %s" % (ps, " ".join("%06o" % ours.get(ps + t, 0) for t in range(min(ol, 10)))))


if __name__ == "__main__":
    main()
