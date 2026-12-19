#!/usr/bin/env python3
"""unit-map.py - find where each SINTRAN NPL unit sits in the carved images of one version.

    python3 -I tools/npl/unit-map.py --npl NPL --mac MAC --carve VERSION_DIR --symdir SYMBOL_DIR
            --units L:UNIT_DIR:SOURCE_DIR [--units J:UNIT_DIR:SOURCE_DIR ...]
            --work WORK_DIR -o OUT.json

This is a placement, not a link (tools/npl/kernel-match.py links a routine only when every word is
equal). Here each unit is compiled the way kernel-match.py compiles it in mode "symbol" (the
version's library marks set, each stand-in that SYMBOL-1-LIST has written as SYMBOL NAME=octal),
and each SUBR ... RBUS block of the unit (the words its lines emit, literal pool included) is
searched for in every carved image of the version.

Each word of a block gets one of three classes, from three assemblies of the same unit:
  addr     the word moves by 10000B when the unit is assembled 10000B higher (an address in our
           assembly; kernel-match.py's rule);
  outside  not an address, but the word changes when the unit is compiled again with every
           stand-in value from SYMBOL-1-LIST increased by 1 (the word depends on an outside name);
  fixed    neither.
  gap      an address inside the block's range that none of the block's lines emitted (an origin
           change or a hole): not compared, and not counted.
Only fixed words are compared. An addr word that points inside its own block is also checked:
the image word must be the same place moved with the block ("internal address words agree").
addr words to other places and outside words may hold anything. Words that depend on a name with
no value in the list (a stand-in left as INTEGER is an addr word, caught above; a mark name is
undefined in our MAC) are NOT recognised as outside words: they count as fixed and can only lower
the score, never make a placement.

Search: start positions are proposed by pairs of consecutive fixed words found in the image (a
pair found more than PAIR_LIMIT times in one image is not used as a seed); every proposed start
is scored. Score of a start: fixed words equal / fixed words, and the longest run of fixed words
equal in a row. A block is PLACED ("words") when fixed words equal >= MIN_EQUAL, share >= MIN_SHARE
and longest run >= MIN_RUN. Several images can hold the same words at the same address (segments
that share code); those are all listed. When a placed block is found in several images at the same address, the fixed words where those
images differ are compared with ours (pick_image): the image equal to ours there is the one the
words pick; with no differing word under the block the words cannot pick. Every pair of images
named together is compared word by word where both are loaded (pair_diff). When the best score is
reached at two different addresses
the block is "ambiguous" and does not count as placed.

A unit's placement: the image holding most of its placed blocks, the address range from the first
to the last word placed there, and how many placed blocks follow source order (each one higher
than the one before).

Name anchors: an entry name of a block (a name on its SUBR line, first 5 characters, as MAC
keeps them) that is a label of the unit (a "NAME =*" line in our MAC text) and whose name has
exactly one value in one of the version's symbol lists (every *.SYMB.TXT in
SYMBOL_DIR except LIBRARY-MARKS). When the label lies in a placed block, the place the words give
(label address + the block's move) is compared with the list value: agree or disagree. A unit
with no placed block but with anchors is class "name only"; a unit with neither is "not found".
"""
import argparse
import importlib.util
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
_spec = importlib.util.spec_from_file_location("kernel_match", os.path.join(HERE, "kernel-match.py"))
km = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(km)

SHIFT = km.SHIFT
PAIR_LIMIT = 400   # a seed pair seen more often than this in one image is not used
MAX_STARTS = 40    # starts scored per block per image (most seeds first)
MIN_EQUAL = 6      # placement rule, see the header
MIN_SHARE = 0.75
MIN_RUN = 4


# ---------------------------------------------------------------------------------------------
# Pure parts (unit tested in tools/npl/test_unit_map.py)
# ---------------------------------------------------------------------------------------------

def blocks_of(rows, lines):
    """SUBR ... RBUS blocks of a unit. rows: (npl line, address, [words], symbol) from the listing;
    lines: the unit's NPL lines. Returns [{first_line, last_line, lo, n, names}] in source order;
    a block whose lines emit no words is returned with n = 0."""
    out = []
    i = 0
    while i < len(lines):
        s = lines[i].strip().upper()
        if s.startswith("SUBR ") or s == "SUBR":
            j = i + 1
            while j < len(lines) and not lines[j].strip().upper().startswith("RBUS"):
                j += 1
            if j >= len(lines):
                break
            first, last = i + 1, j + 1
            lo, hi = None, None
            emitted = set()
            for nl, addr, words, sym in rows:
                if first <= nl <= last and words:
                    emitted.update(range(addr, addr + len(words)))
                    lo = addr if lo is None or addr < lo else lo
                    e = addr + len(words) - 1
                    hi = e if hi is None or e > hi else hi
            names = [n.strip() for n in lines[i].strip()[4:].split(",") if n.strip()]
            out.append({"first_line": first, "last_line": last, "lo": lo or 0,
                        "n": 0 if lo is None else hi - lo + 1, "names": names,
                        "emitted": emitted})
            i = j + 1
        else:
            i += 1
    return out


def word_classes(img0, img1, imgp, lo, n, emitted=None):
    """Class of each word of [lo, lo+n): "addr", "outside" or "fixed" (see the header), or "gap"
    for an address in the range that no line of the block emitted (never compared)."""
    out = []
    for a in range(lo, lo + n):
        w0 = img0.get(a, 0)
        if emitted is not None and a not in emitted:
            out.append("gap")
        elif ((img1.get(a + SHIFT, 0) - w0) & 0xFFFF) == SHIFT:
            out.append("addr")
        elif imgp.get(a, 0) != w0:
            out.append("outside")
        else:
            out.append("fixed")
    return out


def score_at(img0, classes, lo, kimg, start):
    """Score our block (words img0[lo..], classes) placed at image address start.
    Returns {fixed, equal, run, internal, internal_agree} or None when the block leaves the image."""
    n = len(classes)
    delta = start - lo
    fixed = equal = run = best = internal = iagree = 0
    for i in range(n):
        c = classes[i]
        if c == "gap":
            continue
        k = kimg.get(start + i)
        if k is None:
            return None
        w = img0.get(lo + i, 0)
        if c == "fixed":
            fixed += 1
            if w == k:
                equal += 1
                run += 1
                best = run if run > best else best
            else:
                run = 0
        elif c == "addr" and lo <= w < lo + n:
            internal += 1
            if ((w + delta) & 0xFFFF) == k:
                iagree += 1
    return {"fixed": fixed, "equal": equal, "run": best, "internal": internal, "internal_agree": iagree}


def is_placed(s):
    return (s is not None and s["equal"] >= MIN_EQUAL and s["fixed"] > 0
            and s["equal"] / s["fixed"] >= MIN_SHARE and s["run"] >= MIN_RUN)


def pair_index(words):
    """dict pair key -> list of positions, for an image given as a list of words."""
    idx = {}
    for p in range(len(words) - 1):
        idx.setdefault((words[p] << 16) | words[p + 1], []).append(p)
    return idx


def search_image(img0, classes, lo, image, index):
    """Best starts of our block in one image. image: km.Image; index: pair_index(image.words).
    Returns a list of (score, start) for the scored starts, best first."""
    votes = {}
    n = len(classes)
    for i in range(n - 1):
        if classes[i] != "fixed" or classes[i + 1] != "fixed":
            continue
        key = (img0.get(lo + i, 0) << 16) | img0.get(lo + i + 1, 0)
        hits = index.get(key)
        if not hits or len(hits) > PAIR_LIMIT:
            continue
        for p in hits:
            st = image.base + p - i
            votes[st] = votes.get(st, 0) + 1
    order = sorted(votes.items(), key=lambda kv: (-kv[1], kv[0]))[:MAX_STARTS]
    out = []
    for st, _v in order:
        s = score_at(img0, classes, lo, image, st)
        if s is not None:
            out.append((s, st))
    out.sort(key=lambda x: (-x[0]["equal"], -x[0]["run"], x[1]))
    return out


def rank(s):
    return (s["equal"], s["run"], s["internal_agree"])


def place_block(img0, classes, lo, images, indexes):
    """Search every image. Returns {class, best, where:[{image, start}], second} where class is
    "words", "ambiguous" or "none"."""
    found = []
    for name in sorted(images):
        for s, st in search_image(img0, classes, lo, images[name], indexes[name]):
            found.append((s, st, name))
    if not found:
        return {"class": "none", "best": None, "where": []}
    found.sort(key=lambda x: (tuple(-v for v in rank(x[0])), x[2], x[1]))
    top = found[0][0]
    where = [{"image": nm, "start": st} for s, st, nm in found if rank(s) == rank(top)]
    addrs = sorted({w["start"] for w in where})
    if not is_placed(top):
        cls = "none"
    elif len(addrs) > 1:
        cls = "ambiguous"
    else:
        cls = "words"
    return {"class": cls, "best": top, "where": where}


def pair_diff(a, b):
    """Two images: base and length of each, and the words that differ where both are loaded.
    Returns {a_base, a_words, b_base, b_words, overlap, differ, ranges:[[lo, hi], ...]}."""
    lo = max(a.base, b.base)
    hi = min(a.base + len(a.words), b.base + len(b.words))
    ranges = []
    differ = 0
    for x in range(lo, hi):
        if a.words[x - a.base] != b.words[x - b.base]:
            differ += 1
            if ranges and ranges[-1][1] == x - 1:
                ranges[-1][1] = x
            else:
                ranges.append([x, x])
    return {"a_base": a.base, "a_words": len(a.words), "b_base": b.base, "b_words": len(b.words),
            "overlap": max(0, hi - lo), "differ": differ, "ranges": ranges}


def pick_image(img0, classes, lo, start, images):
    """A block placed at start in several images (dict name -> image). At each fixed word where the
    images do not all hold the same word, count per image whether it equals ours.
    Returns {"words": [offsets], "equal": {name: count}}; words empty = the images do not differ
    under this block's fixed words, so the words cannot pick one."""
    names = sorted(images)
    offs = []
    eq = {nm: 0 for nm in names}
    for i, c in enumerate(classes):
        if c != "fixed":
            continue
        vals = [images[nm].get(start + i) for nm in names]
        if len(set(vals)) < 2:
            continue
        offs.append(i)
        w = img0.get(lo + i, 0)
        for nm, v in zip(names, vals):
            if v == w:
                eq[nm] += 1
    return {"words": offs, "equal": eq}


def unit_placement(blocks):
    """blocks: the unit's blocks in source order, each with "placement". Returns the main image
    (most placed blocks; ties by name), its address range, the blocks in it and how many follow
    source order there, and the other images used."""
    per = {}
    for b in blocks:
        p = b.get("placement")
        if not p or p["class"] != "words":
            continue
        for w in p["where"]:
            per.setdefault(w["image"], []).append((w["start"], w["start"] + b["n"] - 1))
    if not per:
        return None
    main = sorted(per, key=lambda k: (-len(per[k]), k))[0]
    spans = per[main]
    in_order = 1 if spans else 0
    for a, b in zip(spans, spans[1:]):
        if b[0] > a[0]:
            in_order += 1
    return {"image": main, "lo": min(s[0] for s in spans), "hi": max(s[1] for s in spans),
            "blocks": len(spans), "in_source_order": in_order,
            "other_images": {k: len(v) for k, v in sorted(per.items()) if k != main}}


def check_anchors(labels, blocks, lists):
    """labels: name -> our address (only labels on lines that emit words). lists: list file ->
    {name: value} (names with one value). Returns [{name, list, value, words_place, agree}]:
    words_place is the place the word placement gives (None when the label is not in a placed
    block), agree is True/False, or None when there is no words place to compare."""
    out = []
    for name in sorted(labels):
        a = labels[name]
        for lf in sorted(lists):
            if name not in lists[lf]:
                continue
            v = lists[lf][name]
            wp = None
            for b in blocks:
                p = b.get("placement")
                if p and p["class"] == "words" and b["lo"] <= a < b["lo"] + b["n"]:
                    wp = (p["where"][0]["start"] + a - b["lo"]) & 0xFFFF
                    break
            out.append({"name": name, "list": lf, "value": v, "words_place": wp,
                        "agree": None if wp is None else wp == v})
    return out


# ---------------------------------------------------------------------------------------------
# Driver
# ---------------------------------------------------------------------------------------------

def symbol_lists(symdir):
    out = {}
    for f in sorted(os.listdir(symdir)):
        if f.endswith(".SYMB.TXT") and "LIBRARY-MARKS" not in f:
            out[f] = km.parse_symbol_list(open(os.path.join(symdir, f), encoding="latin-1").read())
    return out


def entry_labels(cu, blocks):
    """The blocks' SUBR entry names (first 5 characters) that are labels of the unit, defined once,
    not on a stand-in prelude line: name -> our address."""
    npre = len(km.prelude_names(cu["lines"]))
    want = set()
    for b in blocks:
        for nm in b["names"]:
            want.add(nm.upper()[:5])
    out = {}
    for nm in want:
        if nm in cu["labels"] and nm not in cu["twice"] and cu["labels"][nm][1] > npre:
            out[nm] = cu["labels"][nm][0]
    return out


def o6(v):
    return "%06o" % (v & 0xFFFF)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--npl", required=True)
    ap.add_argument("--mac", required=True)
    ap.add_argument("--carve", required=True)
    ap.add_argument("--symdir", required=True)
    ap.add_argument("--units", action="append", required=True)
    ap.add_argument("--work", required=True)
    ap.add_argument("--version", required=True)
    ap.add_argument("-o", required=True)
    a = ap.parse_args()

    images = km.load_images(a.carve)
    indexes = {k: pair_index(v.words) for k, v in images.items()}
    marks = km.parse_marks(open(os.path.join(a.symdir, "LIBRARY-MARKS.SYMB.TXT"), encoding="latin-1").read())
    values = km.parse_symbol_list(open(os.path.join(a.symdir, "SYMBOL-1-LIST.SYMB.TXT"), encoding="latin-1").read())
    bumped = {k: (v + 1) & 0xFFFF for k, v in values.items()}
    lists = symbol_lists(a.symdir)

    units_out = []
    pairs_seen = set()
    for spec in a.units:
        ver, udir, sdir = spec.split(":", 2)
        srcs = sorted(f for f in os.listdir(sdir) if f.upper().endswith(".NPL"))
        for uf in sorted(f for f in os.listdir(udir) if re.match(r"^[UJ]\d+\.npl$", f)):
            idx = int(re.sub(r"\D", "", uf)) - 1
            upath = os.path.join(udir, uf)
            cu = km.compile_unit(a.npl, a.mac, upath, os.path.join(a.work, ver), marks, "symbol", values)
            cp = km.compile_unit(a.npl, a.mac, upath, os.path.join(a.work, ver + "-plus1"), marks, "symbol", bumped)
            u = {"unit": uf[:-4], "source_version": ver,
                 "file": srcs[idx] if 0 <= idx < len(srcs) else None}
            if cu is None or cp is None:
                u.update({"class": "not found", "why": "our npl/mac gave no image for this unit"})
                units_out.append(u)
                print("%s: no image" % uf, file=sys.stderr)
                continue
            blocks = blocks_of(cu["rows"], cu["lines"])
            npre = len(km.prelude_names(cu["lines"]))
            for b in blocks:
                if b["n"] == 0:
                    b["placement"] = {"class": "none", "why": "no words in our assembly"}
                    continue
                cls = word_classes(cu["img0"], cu["img1"], cp["img0"], b["lo"], b["n"], b["emitted"])
                b["words"] = {"fixed": cls.count("fixed"), "addr": cls.count("addr"),
                              "outside": cls.count("outside"), "gap": cls.count("gap")}
                b["placement"] = place_block(cu["img0"], cls, b["lo"], images, indexes)
                wh = b["placement"].get("where", [])
                if b["placement"]["class"] == "words" and len(wh) > 1:
                    b["pick"] = pick_image(cu["img0"], cls, b["lo"], wh[0]["start"],
                                           {w["image"]: images[w["image"]] for w in wh})
                    pairs_seen.add(tuple(sorted(x["image"] for x in wh)))
            anchors = check_anchors(entry_labels(cu, blocks), blocks, lists)
            up = unit_placement(blocks)
            picks = [b["pick"] for b in blocks if b.get("pick")]
            pick_sum = {}
            for pk in picks:
                if pk["words"]:
                    for nm, c in pk["equal"].items():
                        pick_sum[nm] = pick_sum.get(nm, 0) + c
            placed = [b for b in blocks if b["placement"]["class"] == "words"]
            fx = sum(b["placement"]["best"]["fixed"] for b in placed)
            eq = sum(b["placement"]["best"]["equal"] for b in placed)
            if up:
                klass = "words"
            elif anchors:
                klass = "name only"
            else:
                klass = "not found"
            u.update({
                "class": klass,
                "prelude_lines": npre,
                "routines": len(blocks),
                "routines_with_words": sum(1 for b in blocks if b["n"]),
                "routines_placed": len(placed),
                "routines_ambiguous": sum(1 for b in blocks if b["placement"]["class"] == "ambiguous"),
                "image_pick": {
                    "routines_in_several_images": len(picks),
                    "routines_over_differing_words": sum(1 for pk in picks if pk["words"]),
                    "differing_fixed_words": sum(len(pk["words"]) for pk in picks),
                    "equal_to_ours_per_image": pick_sum},
                "fixed_words_equal_pct": round(100.0 * eq / fx, 1) if fx else None,
                "placement": None if not up else {
                    "image": up["image"], "range": [o6(up["lo"]), o6(up["hi"])],
                    "routines_there": up["blocks"], "in_source_order": up["in_source_order"],
                    "other_images": up["other_images"]},
                "anchors": {"count": len(anchors),
                            "agree": sum(1 for x in anchors if x["agree"] is True),
                            "disagree": sum(1 for x in anchors if x["agree"] is False),
                            "name_only": sum(1 for x in anchors if x["agree"] is None),
                            "disagreements": [dict(x, value=o6(x["value"]), words_place=o6(x["words_place"]))
                                              for x in anchors if x["agree"] is False][:20],
                            "name_only_values": sorted({o6(x["value"]) for x in anchors
                                                        if x["agree"] is None})[:40]},
                "blocks": [{
                    "lines": [b["first_line"], b["last_line"]], "names": b["names"], "words": len(b["emitted"]),
                    "classes": b.get("words"),
                    "class": b["placement"]["class"],
                    "score": b["placement"].get("best"),
                    "where": [{"image": w["image"], "start": o6(w["start"])}
                              for w in b["placement"].get("where", [])][:6],
                    "pick": None if not b.get("pick") else {
                        "differing_offsets": b["pick"]["words"], "equal_to_ours": b["pick"]["equal"]},
                } for b in blocks],
            })
            units_out.append(u)
            print("%s %s: %s, %d/%d placed" % (a.version, uf, klass, len(placed), len(blocks)), file=sys.stderr)

    pairs = []
    for grp in sorted(pairs_seen):
        for i in range(len(grp)):
            for j in range(i + 1, len(grp)):
                d = pair_diff(images[grp[i]], images[grp[j]])
                pairs.append({"a": grp[i], "b": grp[j], "overlap_words": d["overlap"],
                              "differ": d["differ"],
                              "ranges": [[o6(r[0]), o6(r[1])] for r in d["ranges"]]})
    counts = {}
    for u in units_out:
        counts[u["class"]] = counts.get(u["class"], 0) + 1
    doc = {"version": a.version, "generator": "tools/npl/unit-map.py",
           "method": __doc__.split("This is a placement")[1].strip(),
           "rule": {"min_equal": MIN_EQUAL, "min_share": MIN_SHARE, "min_run": MIN_RUN,
                    "pair_limit": PAIR_LIMIT, "max_starts": MAX_STARTS},
           "images": {k: {"base": o6(v.base), "words": len(v.words)} for k, v in sorted(images.items())},
           "library_marks": len(marks), "symbol_lists": {k: len(v) for k, v in lists.items()},
           "counts": counts, "image_pairs": pairs, "units": units_out}
    with open(a.o, "w") as f:
        json.dump(doc, f, indent=1)
    print(json.dumps(counts), file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
