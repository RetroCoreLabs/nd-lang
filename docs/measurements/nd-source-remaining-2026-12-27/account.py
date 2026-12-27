#!/usr/bin/env python3
"""account.py - every different word of all_units.py's last round put into one cause class.

  python3 -I account.py --result RESULT.json --work WORK --npl NPL --mac MAC
                        --symdir <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/L07
                        --carve <NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500
                        --classify CLASSIFY.txt --groups GROUPS.txt --out ACCOUNT.json

Inputs made by the existing tools, not done again here:
  CLASSIFY.txt  ../nd-source-all-units-2026-12-26/classify.py on RESULT.json (per unit the names our mac left undefined
                after the list values, library marks left out);
  GROUPS.txt    ../nd-source-errors-2026-12-26/groups.py on errs.py's output (the cause group of every npl error
                record, follow-ons with the record that broke the nesting).
The NPL line and label group of every different word come from errs.word_lines and errs.group_of_line (they assemble
the last round again); the error records from errs.records.

Classes, per word, in this order:
  5 unit not placed      the unit is U01, U24 or U03 (no placement, or no two label groups at one distance);
  3 CNV macro            the word's own MAC line names CNVBY/CNVWA (the build-file macros *CNVBYADR / *CNVWADR);
  4 name in no list      the word's own MAC line names another name our mac left undefined;
  otherwise the class of the nearest CAUSE EVENT before the word whose different words START at it (the first
  different word after it lies within HEAL words of the first word written for its line) in its label group (by NPL line):
    an npl error record (class 1, with its groups.py group), a CNV or undefined-name line (3, 4), a library-mark
    block line *"MARK (class 2; CAMA = the CAMAC block of pilot 2, any other mark = option block GUESS, NOT
    VALIDATED as the cause). An event stops counting when HEAL or more equal words follow the last different word
    after it (the shift has ended there);
  unexplained            no event: these words are the input of classes 6, 7, 8 (read by hand, README).
A run of unexplained words is a PLACE: it starts at a different word after HEAL equal words; places are listed
largest first with their first word."""
import argparse
import importlib.util
import json
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
HEAL = 8
NOT_PLACED = ("U01", "U24", "U03")
CNV = ("CNVBY", "CNVWA")
# build-file macros of the segment/common access family: the source writes them as *NAME ARG lines. LDASG read in
# U13 (ours 1 word, the image 7 words at 034105); the others by the same form, GUESS, NOT VALIDATED one by one
MACROS = {"LDASG", "LDXSG", "LDACM", "STASG", "STACM", "STZCM", "ILDAC", "ILDAS", "ILDXC", "ILDXS", "LDXCM"}
MARK_LINE = re.compile(r'^\s*\*"([0-9A-Z]*)')


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


er = load(os.path.join(HERE, "..", "nd-source-errors-2026-12-26", "errs.py"), "errs")
place, km = er.place, er.km


def classify_undefined(path):
    """{unit: set of undefined names} from classify.py's per-unit lines (last '|' field)."""
    out = {}
    for ln in open(path, encoding="latin-1"):
        f = ln.rstrip("\n").split("|")
        if len(f) == 10 and re.match(r"U\d\d$", f[0]):
            out[f[0]] = set(f[9].split())
    return out


def error_groups(path):
    """{(unit, line): group} from groups.py's record lines ("Unn  line words group ...")."""
    out = {}
    for ln in open(path, encoding="latin-1"):
        m = re.match(r"(U\d\d) +(\d+) +\d+ (\S+(?: \(follow-on\))?)", ln)
        if m:
            out[(m.group(1), int(m.group(2)))] = m.group(3).replace(" (follow-on)", "")
    return out


def group_at(g_of, line):
    """The label group of NPL LINE, or of the first line after it (within 50) that wrote a word."""
    for ln in range(line, line + 50):
        if ln in g_of:
            return g_of[ln]
    return None


def diff_lines(o, r, work, text, marks, values, images):
    """[(group index, NPL line, MAC line)] of every different word of the last round, in the order of the groups'
    diffs. Like errs.word_lines, but each group is assembled at the distance it was compared at (its "from" minus
    its first address at origin 0): errs.word_lines takes the label distance, which differs for a group that
    kernel-match.place_lone_groups moved to its neighbour's distance."""
    au = er.au
    nplof = [int(x) for x in open(os.path.join(work, "unit.map")).read().split()]
    lst0, ml0, _d = place.assemble(km, o.mac, text, "0", marks, values, work, "e0")
    groups = au.label_groups(km.parse_listing(lst0, continued=True), ml0, values)
    last = r["rounds"][-1]["groups"]
    assert len(groups) == len(last), (r["unit"], len(groups), len(last))   # all_units writes one entry per group
    out = []
    starts = {}   # {group index: [(NPL line, address)]} of every listing row in the group, for the event addresses
    for gi, g in enumerate(last):
        if not g.get("image"):
            continue
        glo = int(g["from"], 8)
        dist = (glo - groups[gi][1]) & 0xFFFF
        lst, _ml, _defs = place.assemble(km, o.mac, text, "%o" % dist, marks, values, work, "e")
        rows = km.parse_listing(lst, continued=True)
        ghi = (glo + g["words"]) & 0xFFFF
        _eq, _n, diffs = au.compare(rows, glo, ghi, images[g["image"]])
        starts[gi] = sorted((nplof[ml - 2], addr) for ml, addr, words, _s in rows
                            if words and glo <= addr < ghi and 0 <= ml - 2 < len(nplof))
        for _a, _w, _i, ml in diffs:
            k = ml - 2   # listing line m is unit.mac line m - 1 (all_units.line_names)
            out.append((gi, nplof[k] if 0 <= k < len(nplof) else 0, ml))
    return out, starts


def event_address(starts, line):
    """The address of the first word written for NPL LINE or a later line of the group, or None."""
    for nl, a in starts:
        if nl >= line:
            return a
    return None


def pool_ref(mac_line, ours, img):
    """True when the word is a literal cell (its MAC line is the )FILL) or a literal reference "(X" whose two words
    have the same operation and mode (only the cell's place differs)."""
    if ")FILL" in mac_line:
        return True
    return "(" in mac_line and img is not None and int(ours, 8) >> 8 == int(img, 8) >> 8


# NPL words and register names that our mac reports undefined: NPL text our npl left in the MAC text (U06 after its
# errors, U28 DISP/PSID, U29 OD/SUBR); counted with the npl errors, not as names in no list
NPL_WORDS = {"ARRAY", "B", "D", "L", "BONE", "CALL", "ELSE", "FI", "GO", "FAR", "THEN", "SUBR", "RBUS", "DISP",
             "PSID", "SHZ", "OD", "PNT"}


def own_class(mac_line, undef):
    """Class 1, 3 or 4 when the word's own MAC line names an undefined name, else None (with the names)."""
    words = set(re.findall(r"[0-9A-Z]+", mac_line.upper()))
    first = mac_line.split()[0].upper() if mac_line.split() else ""
    cnv = {w for w in words if w.startswith(CNV)} | ({first} & MACROS)
    if cnv:
        return "3 build-file macro", cnv   # our mac writes 000000 for the bare name, the build file's 3 words are not here
    names = words & undef
    if names & NPL_WORDS:
        return "1 after npl error", {"NPL text in the MAC text"}
    if names:
        return "4 name in no list", names
    return None, names


def compared_prelude(r):
    """The prelude the last compared round was compiled with. all_units.run_unit applies the last round's new_decls
    to "prelude" after that round's compare when it stops at its round cap (L07 U30: CINDA goes INTEGER POINTER /
    INTEGER in turn, every round, so round 6 still has a new declaration); each such name is put back to the
    declaration an earlier round gave it. A name no earlier round gave stops the run (the made prelude is not in the
    result)."""
    plines = list(r["prelude"])
    last = r["rounds"][-1].get("new_decls") or {}
    if not last:
        return plines
    old = {}
    for nm in last:
        prev = [rd["new_decls"][nm] for rd in r["rounds"][:-1] if nm in rd.get("new_decls", {})]
        assert prev, (r["unit"], nm, "no earlier declaration to put back")
        old[nm] = prev[-1]
    plines, noroom = km.apply_decls(plines, old)
    assert not noroom, (r["unit"], noroom)
    return plines


def account_unit(o, r, undef, egroups, marks, values, images):
    work = os.path.join(o.work, r["unit"])
    last = r["rounds"][-1]["groups"]
    words = []   # (class, detail, address, ours, image, MAC line, NPL line, group)
    if r["unit"] in NOT_PLACED:
        for g in last:
            for a, w, i, st in g.get("diffs", []):
                words.append(("5 unit not placed", "", a, w, i, st, 0, None))
        return words, []
    src = open(os.path.join(work, "unit.npl"), encoding="latin-1").read().split("\n")
    plines = compared_prelude(r)
    text = place.compile_unit(km, o.npl, plines, src[len(plines):], work, values) or ""
    wl, starts = diff_lines(o, r, work, text, marks, values, images)
    g_of = er.group_of_line(o, r, work, text, marks, values)
    # cause events: (NPL line, group, class, detail)
    events = []
    for e in er.records(o.npl, work):
        grp = egroups.get((r["unit"], e["line"]), "?")
        events.append((e["line"], group_at(g_of, e["line"]), "1 after npl error",
                       "%s | %s" % (grp, e["classic"].strip())))
    for k, s in enumerate(src, 1):
        m = MARK_LINE.match(s)
        if m and m.group(1):
            cls = "2 CAMAC" if m.group(1).startswith("CAMA") else "2 option block (GUESS)"
            # the line number in the detail tells the blocks of one mark apart (blocks.py reads each block)
            events.append((k, group_at(g_of, k), cls, "*\"%s line %d" % (m.group(1), k)))
    fills = [k for k, t in enumerate(src, 1) if ")FILL" in t]
    for k, t in enumerate(src, 1):
        m = re.match(r"\s*\*([0-9A-Z]+)", t)
        if m and (m.group(1) in MACROS or m.group(1).startswith(CNV)):
            events.append((k, group_at(g_of, k), "3 build-file macro", m.group(1)))
    per_group = {}
    for gi, nl, ml in wl:
        per_group.setdefault(gi, []).append((nl, ml))
    places = []
    for gi, g in enumerate(last):
        if gi not in per_group:
            continue
        lines = per_group[gi]
        assert len(lines) == len(g["diffs"]), (r["unit"], gi)
        evs = sorted(e for e in events if e[1] == gi)
        cur = None
        k = 0
        prev = None
        for (a, w, i, st), (nl, _ml) in zip(g["diffs"], lines):
            ai = int(a, 8)
            fresh = False
            while k < len(evs) and evs[k][0] <= nl:
                ea = event_address(starts.get(gi, []), evs[k][0])
                # an event is a cause only when the different words start at it (within HEAL words)
                if ea is not None and 0 <= ai - ea <= HEAL:
                    cur = evs[k]
                    fresh = True
                k += 1
            if prev is not None and ai - prev > HEAL and not fresh:
                cur = None
            own_err = [e for e in evs if e[0] == nl and e[2].startswith("1")]
            cls, names = own_class(st, undef)
            if own_err:
                # the word's own NPL line was refused (MAC text after an error names NPL words as undefined)
                cur = own_err[-1]
                cls, det = cur[2], cur[3]
            elif cls:
                cur = (nl, gi, cls, " ".join(sorted(names)))
                det = cur[3]
            elif pool_ref(st, w, i):
                # a literal-cell reference that differs only in where the cell is: the cells of one )FILL are
                # placed after all the code since the )FILL before it, so the cause is an event anywhere in that
                # range (any label group; a CNV macro's ADD I through a cell adds a cell, U39 line 289), the first
                # one after the word first, else the first one before it
                fill = next((f for f in fills if f >= nl), None)
                pfill = max((f for f in fills if f < nl), default=0)
                rng = sorted(e for e in events if pfill < e[0] and (fill is None or e[0] <= fill))
                ahead = [e for e in rng if e[0] >= nl] + [e for e in rng if e[0] < nl]
                # a word-length cause (error, macro, undefined name) before a mark block, whose length is unknown
                ahead = [e for e in ahead if not e[2].startswith("2")] + [e for e in ahead if e[2].startswith("2")]
                if ahead:
                    cls, det = ahead[0][2], ahead[0][3] + " (pool)"
                    if ")FILL" in st:
                        cur = ahead[0]   # the code after a longer pool is moved by the same cause
                elif cur:
                    cls, det = cur[2], cur[3]
                else:
                    cls, det = "unexplained", "pool"
            elif cur:
                cls, det = cur[2], cur[3]
            else:
                cls, det = "unexplained", ""
            if cls == "unexplained":
                if not places or places[-1]["group"] != gi or ai - places[-1]["last"] > HEAL:
                    places.append({"unit": r["unit"], "group": gi, "first": a, "first_npl": nl,
                                   "npl_text": src[nl - 1].strip() if 0 < nl <= len(src) else "",
                                   "ours": w, "image": i, "mac": st, "image_key": g["image"], "words": 0})
                places[-1]["words"] += 1
                places[-1]["last"] = ai
            words.append((cls, det, a, w, i, st, nl, gi))
            prev = ai
    return words, places


def main():
    ap = argparse.ArgumentParser()
    for a in ("result", "work", "npl", "mac", "symdir", "carve", "classify", "groups", "out"):
        ap.add_argument("--" + a, required=True)
    o = ap.parse_args()
    values = place.version_values(km, o.symdir)
    marks = km.parse_marks(open(os.path.join(o.symdir, "LIBRARY-MARKS.SYMB.TXT"), encoding="latin-1").read())
    images = km.load_images(o.carve)
    undef = classify_undefined(o.classify)
    egroups = error_groups(o.groups)
    out = {"units": {}, "places": []}
    total = {}
    for r in json.load(open(o.result)):
        if not r.get("rounds"):
            continue
        # the unit's library marks as all_units.py assembled it (unit_marks_of: what its listing proves), as errs.py
        ch = r.get("marks_changed", {})
        umarks = km.unit_marks(marks, ch.get("on", []), ch.get("off", []))
        words, places = account_unit(o, r, undef.get(r["unit"], set()), egroups, umarks, values, images)
        per = {}
        for w in words:
            per[w[0]] = per.get(w[0], 0) + 1
            total[w[0]] = total.get(w[0], 0) + 1
        out["units"][r["unit"]] = {"file": r["file"], "classes": per, "words": words}
        out["places"].extend(places)
        print(r["unit"], json.dumps(per, sort_keys=True), flush=True)
    out["places"].sort(key=lambda p: -p["words"])
    out["total"] = total
    print("TOTAL", json.dumps(total, sort_keys=True))
    json.dump(out, open(o.out, "w"), indent=1)


if __name__ == "__main__":
    main()
