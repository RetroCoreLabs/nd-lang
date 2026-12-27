#!/usr/bin/env python3
"""b50.py - which different words sit in or after a *"NAME / *"-NAME block that ND's listing shows assembled and our
build skipped (docs/BUGS.md B50, ../nd-l07-marks-2026-12-27/README.md)?

  python3 -I ../nd-source-remaining2-2026-12-27/with_macros.py --build-macros FILE [--build-macros FILE] b50.py
          --result RESULT.json --account ACCOUNT.json --work WORK --npl NPL --mac MAC
          --src <NDInsight>/SINTRAN/NPL-SOURCE/NPL --symdir <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/L07
          --carve <NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500 --out B50.json

A B50 block: a *" line of unit.npl whose block has more than 0 words in ND's listing (blocks.l07_block: from the *"
line to the next *" line) and 0 words in ours (blocks.our_block: from the "EXPR MAC line to the next " line, our MAC
text assembled at the distance its result group was compared at). The listing is ND's s3vs-4 build, not an L07
listing (../nd-l07-marks-2026-12-27 section 3: every block of it with a size is assembled; CC-P2-COMMON's labels
agree with L07). Blocks whose L07 or our length cannot be read are counted as "not read", never as B50.

A B50 word: a different word of account.json (class 5 left out) in the same label group as a B50 block, at or after
the block's placed start, in a run of different words (runs.py: gaps of at most HEAL words) that has a word within
HEAL words of that start - the same "the different words start at it" rule account.py uses for its events.
Literal-pool words far behind the block are B50 only when they are in such a run (account.py's pool rule is not
repeated here).

Reuses ../nd-source-remaining-2026-12-27/blocks.py (fitted to macros.py's l07_distance by
../nd-source-remaining2-2026-12-27/drift_fit.fit) and ../nd-source-remaining2-2026-12-27/runs.py; copies neither.
place.compile_unit and place.assemble are remembered per call arguments, so a unit is compiled once, not once per
block (the results are the same: both are pure functions of their arguments and the files they write are
overwritten with the same text)."""
import argparse
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
R2 = os.path.join(HERE, "..", "nd-source-remaining2-2026-12-27")
R1 = os.path.join(HERE, "..", "nd-source-remaining-2026-12-27")
sys.path.insert(0, R2)
import with_macros  # noqa: E402
import drift_fit  # noqa: E402
import runs as runs_mod  # noqa: E402
sys.path.insert(0, HERE)
import fit_result  # noqa: E402

blocks = with_macros.load(os.path.join(R1, "blocks.py"))
drift_fit.fit(blocks)
acc, km, place = blocks.acc, blocks.km, blocks.place
HEAL = acc.HEAL


def remember(fn):
    """FN with its results kept per argument text (arguments include lists and dicts, so the key is their repr)."""
    seen = {}

    def call(*a):
        key = repr(a[1:])   # a[0] is the kernel-match module
        if key not in seen:
            seen[key] = fn(*a)
        return seen[key]

    return call




def unit_blocks(o, r, marks, values):
    """[(NPL line, EXPR, L07 length, our length, placed start, image key)] of every *" line of the unit; lengths and
    start None when not read."""
    work = os.path.join(o.work, r["unit"])
    ch = r.get("marks_changed", {})
    umarks = km.unit_marks(marks, ch.get("on", []), ch.get("off", []))
    src = open(os.path.join(work, "unit.npl"), encoding="latin-1").read().split("\n")
    listing = os.path.join(o.src, r["file"])
    out = []
    for k, t in enumerate(src, 1):
        ex = blocks.expr_of(t)
        if not ex or not t.strip().startswith('*"'):
            continue
        lb = blocks.l07_block(listing, src, k, values)
        ob = blocks.our_block(o, r, work, umarks, values, k)
        out.append((k, ex, lb[1] if lb else None, ob[1] if ob else None, ob[0] if ob else None,
                    ob[3] if ob else None))
    return out


def group_of(r, addr):
    """The index of the result group whose compared range holds ADDR, or None."""
    for gi, g in enumerate(r["rounds"][-1]["groups"]):
        lo = int(g["from"], 8) if g.get("from") else None
        if lo is not None and lo <= addr < lo + g.get("words", 0):
            return gi
    return None


def main():
    ap = argparse.ArgumentParser()
    for a in ("result", "account", "work", "npl", "mac", "src", "symdir", "carve", "out"):
        ap.add_argument("--" + a, required=True)
    o = ap.parse_args()
    place.assemble = remember(place.assemble)
    values = place.version_values(km, o.symdir)
    marks = km.parse_marks(open(os.path.join(o.symdir, "LIBRARY-MARKS.SYMB.TXT"), encoding="latin-1").read())
    accj = json.load(open(o.account))
    res = {r["unit"]: r for r in json.load(open(o.result))}
    # rebuild the text and groups as all_units.py compared them (label_fit, defined_after)
    fit_result.mac_of[0] = o.mac
    fit_result.install(blocks, res, marks)
    place.compile_unit = remember(place.compile_unit)
    all_runs = runs_mod.runs(accj)
    out = {"blocks": {}, "b50_words": {}, "runs": []}
    starts = {}   # {(unit, group): [placed start of every B50 block]}
    for unit in accj["units"]:
        r = res[unit]
        if unit in acc.NOT_PLACED or not r.get("rounds"):
            continue
        bl = unit_blocks(o, r, marks, values)
        out["blocks"][unit] = bl
        for _k, _ex, ll, ol, ps, _key in bl:
            if ll and ol == 0 and ps is not None:
                gi = group_of(r, ps)
                if gi is not None:
                    starts.setdefault((unit, gi), []).append(ps)
        print(unit, "blocks", len(bl), "B50", sum(1 for b in bl if b[2] and b[3] == 0),
              "not read", sum(1 for b in bl if b[2] is None or b[3] is None), flush=True)
    for rn in all_runs:
        ss = starts.get((rn["unit"], rn["group"]), [])
        lo, hi = int(rn["first"], 8), rn["last"]
        # the run starts at a block: it has a word within HEAL words after the block's start
        hit = sorted(s for s in ss if lo - HEAL <= s <= hi)
        rn["b50_from"] = hit[0] if hit else None
        out["runs"].append(rn)
    for unit, d in accj["units"].items():
        flags = []
        for cls, _det, a, _w, _i, _st, _nl, gi in d["words"]:
            ai = int(a, 8)
            rn = next((x for x in out["runs"] if x["unit"] == unit and x["group"] == gi
                       and int(x["first"], 8) <= ai <= x["last"]), None)
            flags.append(bool(rn and rn["b50_from"] is not None and ai >= rn["b50_from"]))
        out["b50_words"][unit] = flags
    json.dump(out, open(o.out, "w"), indent=1)
    per = {}
    for unit, d in accj["units"].items():
        for w, f in zip(d["words"], out["b50_words"][unit]):
            n = per.setdefault(w[0], [0, 0])
            n[0] += 1
            n[1] += f
    print("| Class | Words | of them B50 |")
    print("|---|---|---|")
    for cls, (n, b) in sorted(per.items()):
        print("| %s | %d | %d |" % (cls, n, b))
    print("| all | %d | %d |" % (sum(v[0] for v in per.values()), sum(v[1] for v in per.values())))


if __name__ == "__main__":
    main()
