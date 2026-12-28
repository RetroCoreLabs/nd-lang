#!/usr/bin/env python3
"""all_units.py - every unit of ND's NPL source (NDInsight SINTRAN/NPL-SOURCE/NPL), comments removed, with the
automatic outside-name prelude and the image-word rules, compiled with our npl + mac and compared with the L07 carve.

  python3 -I all_units.py --src <NDInsight>/SINTRAN/NPL-SOURCE/NPL --symdir <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/L07
                          --carve <NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500
                          --corpus-units <junits>:<NDInsight>/SINTRAN/NPL-SOURCE-2/NPL-CLEAN:<NDInsight>/SINTRAN/NPL-SOURCE-2/NPL
                          [--prelude prelude-<v>.json] [--open] [--prelude-out FILE] [--build-macros FILE]
                          --npl NPL --mac MAC --work DIR --out RESULT.json [--only U43]

The pieces are the pilot 2 pipeline (../nd-source-pilot2-2026-12-26/place.py: unit_lines, compile_unit, assemble) and
tools/npl/kernel-match.py (load_images, parse_listing, parse_marks, image_kinds, image_decl, apply_decls,
listing_mac_ends: the "@" a listing never prints after an @MAC block is put back in a copy, WORK/unit.closed.NPL,
before the unit is cleaned). New here:
  - the unit key: the 45 files in name order are U01..U45 (the order kernel-match's units were cut from s3vs-4.symb;
    40 of the 45 checked by their first eight SUBR names, the 5 with no SUBR sit between them);
  - where a unit is in L07: every label of our listing (origin 0) that has a value in the L07 lists gives a distance
    (value - our address). Labels next to each other with the same distance form a group; each group is assembled
    again at that distance and compared, word by word, with every carved image; the image with the most equal words
    is the place. A group one label alone places takes the group before's distance when its words agree better
    there (kernel-match.place_lone_groups: a local label can have another unit's L07 symbol name);
  - the image rules: kernel-match.image_kinds on every group's words against its image, refused_decls at the refused
    statements, and base_decls (names of a base field) over the whole unit; the declarations they give
    replace the prelude's (apply_decls), and the unit is compiled again, until no new declaration comes (at most
    --rounds, default 20). No rule looks at a name or an address of its own: only the words and the list values;
  - the @LIB names the listing proves true (kernel-match.listing_lib_names: the address goes on after a plain
    "@LIB N" and never after "@LIB N-,") get an "@STLIB N" line after the prelude;
  - the MAC library marks the listing proves (kernel-match.listing_mark_names: the address goes on after a *"EXPR
    line of AND terms) replace the marks file's where they disagree, for that unit (unit_marks_of).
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


def label_groups(rows, mac_lines, values, fit=None):
    """Groups of labels with one distance: [(distance, first address, end address, [labels])] over our listing at
    origin 0. A label is a MAC line "NAME=*" (how our npl writes a label; a "NAME=value" line is a value, not a place).
    A label with no L07 value joins the group it sits in. FIT: {label: the address to place it by}
    (kernel-match.listing_fit_values: labels whose L07 value is another program's symbol, by ND's listing)."""
    if fit:
        values = {n: v for n, v in dict(values, **fit).items() if v is not None}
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


def listing_candidates(groups, rows, nplof, line_addrs, front, labels, values):
    """{group index: [distance]} for every group one label places (label_groups): the distance at which its first word
    stands where ND's listing puts that word's line, moved by the label's listing offset (kernel-match.listing_distance),
    a candidate for kernel-match.place_lone_groups. ROWS: our listing at origin 0; NPLOF: unit.map (unit.mac line ->
    unit.npl line); LINE_ADDRS: the listing address of every line of the cleaned unit (kernel-match.listing_line_addresses),
    FRONT the unit.npl lines in front of it; LABELS: {name: listing address} (kernel-match.listing_labels); VALUES: the
    values the groups were placed by."""
    out = {}
    for i, (_d, lo, hi, labs) in enumerate(groups):
        if len(labs) != 1 or not line_addrs:
            continue
        first = next(((ml, a) for ml, a, ws, _s in rows if ws and lo <= a < hi), None)
        if first is None or not 0 <= first[0] - 2 < len(nplof):
            continue
        k = nplof[first[0] - 2] - 1 - front     # listing line m is unit.mac line m - 1 (line_names)
        la = line_addrs[k] if 0 <= k < len(line_addrs) else None
        d = km.listing_distance(la, labels.get(labs[0]), values.get(labs[0]), first[1])
        if d is not None:
            out[i] = [d]
    return out


def line_names(work, names):
    """({listing MAC line: outside names on its NPL line}, {listing MAC line: those of them that stand only between
    quotes there, kernel-match.quoted_only}, {listing MAC line: the quoted sums of outside names on its NPL line,
    kernel-match.quoted_terms}): unit.map holds the NPL line of every MAC line of unit.mac; the listing's line 1 is
    the ORIGIN/ line, so listing line m is unit.mac line m - 1."""
    mp = os.path.join(work, "unit.map")
    if not os.path.exists(mp):
        return {}, {}, {}
    nplof = [int(x) for x in open(mp).read().split()]
    src = open(os.path.join(work, "unit.npl"), encoding="latin-1").read().split("\n")
    out, quoted, sums = {}, {}, {}
    for i, nl in enumerate(nplof):
        if 0 < nl <= len(src):
            line = src[nl - 1].upper()
            hit = {km.canon5(n) for n in re.findall(r"[0-9A-Z]+", line)} & names
            if hit:
                out[i + 2] = hit
                q = {n for n in hit if km.quoted_only(line, n)}
                if q:
                    quoted[i + 2] = q
                qs = km.quoted_terms(line, names)
                if qs:
                    sums[i + 2] = qs
    return out, quoted, sums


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
    best = ((-1, -1), None)
    keys = []
    for key, img in images.items():
        if img.get(lo) is None and img.get(hi - 1) is None:
            continue
        # an image that holds only 000000 over the range ranks below every other (kernel-match.only_zero_words)
        e = (0 if km.only_zero_words(img.get, lo, hi) else 1, compare(rows, lo, hi, img)[0])
        if e > best[0]:
            best, keys = (e, key), [key]
        elif e == best[0]:
            keys.append(key)
    return best[1], keys


def closed_unit(unit, work):
    """The unit file is the listing, and a listing never prints the "@" that ends an @MAC block: it is put back
    (kernel-match.listing_mac_ends) in a copy, WORK/unit.closed.NPL. Returns (the file to compile, the lines an "@"
    was put after, the @MAC lines whose end is not printed); the unit file itself when nothing was added."""
    lst = open(unit, "rb").read().decode("latin-1").split("\n")
    closed, added, still_open = km.listing_mac_ends(lst)
    if added:
        unit = os.path.join(work, "unit.closed.NPL")
        open(unit, "wb").write("\n".join(closed).encode("latin-1"))
    return unit, added, still_open


def load_rebuilt_rules(path):
    """The rules of a rebuilt-lines file (L07-REBUILT-LINES.json): lines of ND's files that are damaged, with the
    lines rebuilt from the L07 image words that replace them. None: no rules."""
    return json.load(open(path, encoding="latin-1"))["rules"] if path else []


def rebuilt_lines(lines, rules, name):
    """(LINES with every rule for file NAME applied, the ids applied). A rule's "damaged" lines (CR dropped) must be
    found exactly once in LINES, else the run stops: a rule that no longer fits is never skipped. The rebuilt lines
    take the line end of the first damaged line. LINES itself is not changed."""
    out, applied = list(lines), []
    for rule in rules:
        if name not in rule["in"]:
            continue
        dam = rule["damaged"]
        bare = [ln.rstrip("\r") for ln in out]
        at = [i for i in range(len(bare) - len(dam) + 1) if bare[i:i + len(dam)] == dam]
        if len(at) != 1:
            sys.exit("rebuilt-lines rule %s: its damaged lines are found %d times in %s, not once"
                     % (rule["id"], len(at), name))
        end = "\r" if out[at[0]].endswith("\r") else ""
        out[at[0]:at[0] + len(dam)] = [ln + end for ln in rule["rebuilt"]]
        applied.append(rule["id"])
    return out, applied


def rebuilt_unit(unit, work, rules):
    """(the unit file to read, the rule ids applied): with a rule for it, the unit's lines with the rebuilt lines
    (rebuilt_lines) in a copy, WORK/unit.rebuilt.NPL; else UNIT itself. ND's file is not changed."""
    lst = open(unit, "rb").read().decode("latin-1").split("\n")
    lst, applied = rebuilt_lines(lst, rules, os.path.basename(unit))
    if not applied:
        return unit, applied
    path = os.path.join(work, "unit.rebuilt.NPL")
    open(path, "wb").write("\n".join(lst).encode("latin-1"))
    return path, applied


def corpus_unit_files(o):
    """The unit files of every --corpus-units UDIR:SDIR:LDIR (kernel-match's --units V:UDIR:SDIR and --listings
    V:LDIR, as prelude-L07.json was made with the version J units): each as kernel-match compiles it
    (listing_unit_source, in WORK/_corpus)."""
    out = []
    for spec in o.corpus_units or []:
        udir, sdir, ldir = spec.split(":", 2)
        srcs = sorted(f for f in os.listdir(sdir) if f.upper().endswith(".NPL"))
        lsts = sorted(f for f in os.listdir(ldir) if f.upper().endswith(".NPL"))
        for uf in sorted(f for f in os.listdir(udir) if re.match(r"^[UJ]\d+\.npl$", f)):
            path = os.path.join(udir, uf)
            idx = int(re.sub(r"\D", "", uf)) - 1
            if 0 <= idx < len(lsts) and 0 <= idx < len(srcs):
                src = km.listing_unit_source(path, os.path.join(sdir, srcs[idx]), os.path.join(ldir, lsts[idx]),
                                             os.path.join(o.work, "_corpus"))[0]
                path = src or path
            out.append(path)
    return out


def unit_marks_of(marks, listing_lines):
    """(the library marks one unit is assembled with, {"on": [...], "off": [...]} the names that differ from MARKS,
    {name: why} for every mark name of its listing): MARKS (the version's marks file, kernel-match.parse_marks) put
    right by what the unit's listing proves (kernel-match.listing_mark_names, unit_marks). L07 U02: the listing
    assembled the text after *"8N500 8F5UD -8MTRA, while the marks file has 8MTRA."""
    on, off, why = km.listing_mark_names(listing_lines)
    changed = {"on": [n for n in on if n not in marks], "off": [n for n in off if n in marks]}
    return km.unit_marks(marks, changed["on"], changed["off"]), changed, why


def made_preludes(o, unit_files, base, extra, unit_marks):
    """The prelude of every unit made as kernel-match --prelude uses --corpus --define-undefined makes
    prelude-<v>.json: UNIT_FILES {key: a kernel-match unit file (place.standin_text)}; the corpus is the uses of all of
    them and of the --corpus-units (kernel-match.unit_uses, corpus_of), each unit then compiled by
    kernel-match.compile_unit with the unit's library marks UNIT_MARKS[key] (unit_marks_of). Returns {key: prelude_entry, or None when our npl wrote no MAC text}."""
    keys = sorted(unit_files)
    paths = [unit_files[k] for k in keys] + corpus_unit_files(o)
    corpus, corpus_q, corpus_e = km.corpus_of([km.unit_uses(o.npl, p) for p in paths])
    mac = place.mac_parts(o.mac)[0]   # the program alone: the preludes are made without the --build-macros texts
    macwords = km.mac_words(mac)
    out = {}
    for k in keys:
        cu = km.compile_unit(o.npl, mac, unit_files[k], os.path.join(o.work, "_prelude"), unit_marks[k], "uses", base,
                             "default", corpus, True, corpus_q, corpus_e, macwords, extra_values=extra)
        out[k] = None if cu is None else km.prelude_entry(cu)
    return out


def run_unit(o, key, unit, lines, pre_lines, kinds, values, marks, images, work, lib_true=(), lst_lines=None):
    """LINES: the unit's place.standin_text lines; PRE_LINES: the prelude lines that replace its stand-in lines;
    LIB_TRUE: the @LIB names the listing proves the build took (kernel-match.listing_lib_names), each set by an
    "@STLIB NAME" line after the prelude (real NPL-1896D, probes SL01-SL03 in the 2026-12-27 section: an @STLIB
    before the first SUBR writes no words and holds through RBUS). LST_LINES: the listing the unit was cleaned from
    (closed_unit): the words ND's build wrote for each line (kernel-match.listing_line_words against WORK/unit.clean.npl)
    give the length of a refused statement (errs.words_at_error)."""
    res = {"unit": key, "file": os.path.basename(unit), "rounds": [], "image_decls": {}, "conflicts": {}}
    nstand = len(km.prelude_names(lines))
    if len(pre_lines) != nstand:
        res["error"] = "prelude has %d lines, the unit %d stand-in lines" % (len(pre_lines), nstand)
        return res
    plines, body = list(pre_lines), ["@STLIB " + n for n in lib_true] + lines[nstand:]
    clean = open(os.path.join(work, "unit.clean.npl"), encoding="latin-1").read().split("\n")
    # the cleaned unit is the stand-in text after its stand-in lines, line for line (place.standin_text)
    if lst_lines is not None and len(clean) == len(lines) - nstand:
        res["line_words"] = km.listing_line_words(lst_lines, clean)
        line_addrs = km.listing_line_addresses(lst_lines, clean)
    else:
        line_addrs = None
    res["front"] = len(plines) + len(lib_true)
    # labels whose L07 value is another program's symbol of the same name, by ND's listing (listing_fit_values)
    llabs = km.listing_labels(lst_lines) if lst_lines is not None else {}
    fit = km.listing_fit_values(llabs, values) if lst_lines is not None else {}
    if fit:
        res["label_fit"] = {n: "%06o" % v for n, v in sorted(fit.items())}
    names = set(kinds)
    clash = getattr(o, "clashes", {})
    for rnd in range(o.rounds):
        text = place.compile_unit(km, o.npl, plines, body, work, values)
        if text is None:
            res["error"] = "our npl wrote no MAC text"
            return res
        if o.marks_inert:
            # every "EXPR line left out (kernel-match.inert_marks): the measurement of L07 U35, every region assembled
            text, res["marks_inert"] = km.inert_marks(text)
        # stand-ins defined after the unit (kernel-match.late_stand_ins: literal-only, value shared with another
        # literal): in the real build they were not defined yet at their use, so each has its own pool cell
        raw = open(os.path.join(work, "unit.mac"), encoding="latin-1").read()
        late = km.late_stand_ins(text, [n for n in km.standin_mac_names(raw) if n in values], values)
        # only the names ND's build listing defines after this unit's @DEV line (--build-listing); a name it defines
        # before, or nowhere, keeps its value in front (L07 U40 PISEG/PIPPA share one cell in the image). "Before but in
        # another @EOF chain" is not used: L07 U30's 0NX21 (chain 4) shares a cell with TBLX2 at 054166 (2026-12-28)
        at = km.build_unit_line(o.build_lines, os.path.splitext(os.path.basename(unit))[0]) if o.build_lines else None
        late = [n for n in late if at is not None and o.build_defs.get(n, -1) > at]
        moved = km.define_after(text, late)
        lst0, ml0, _d = place.assemble(km, o.mac, moved, "0", marks, values, work, "0")
        rows0 = km.parse_listing(lst0, continued=True)
        if late and any(d.split("=", 1)[0] in late for d in _d[1::2]):
            # our mac did not reach the end of the text (L07 U30): put them after the unit's last line that wrote a
            # word (the listing's MAC line, 1 = the origin line in front of the text)
            last = max((r[0] for r in rows0 if r[2]), default=None)
            if last is not None:
                moved = km.define_after(text, late, last - 2)
                lst0, ml0, _d = place.assemble(km, o.mac, moved, "0", marks, values, work, "0")
                rows0 = km.parse_listing(lst0, continued=True)
        text = moved
        if late:
            res["defined_after"] = late
        groups = label_groups(rows0, ml0, values, fit)
        lnames, qnames, qsums = line_names(work, names)
        out = []
        decls = {}
        conflicts = {}
        undefined = set()
        asm = {}   # {distance: (listing rows, MAC lines)}, the unit assembled once per distance

        def at(d):
            if d not in asm:
                # a location set of the text moves by d too (kernel-match.shift_location_sets: L07 U03's *P2CCC/)
                textd, unknown = km.shift_location_sets(text, d)
                for ln, st in unknown:
                    res.setdefault("location_sets_not_moved", {})[str(ln + 1)] = st
                lst, ml, _defs = place.assemble(km, o.mac, textd, "%o" % d, marks, values, work, "g")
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

        labv = dict(values, **fit) if fit else values   # the values label_groups placed by

        def holds(i, d):
            """True when our word at group i's first label is equal to its image word at distance d."""
            _glo, _ghi, rows, _ml, (ik, _k) = window(i, d)
            v = labv[groups[i][3][0]]
            w = next((ws[v - a] for _m, a, ws, _s in rows if ws and a <= v < a + len(ws)), None)
            return ik is not None and w is not None and images[ik].get(v) == w

        # a group one label alone places is checked against the words (kernel-match.place_lone_groups), with the
        # distance ND's listing gives its first word as one more candidate (listing_candidates: L07 U35)
        mp = os.path.join(work, "unit.map")
        nplof0 = [int(x) for x in open(mp).read().split()] if os.path.exists(mp) else []
        more = listing_candidates(groups, rows0, nplof0, line_addrs, res["front"], llabs, labv)
        dists = km.place_lone_groups([(g[0], g[3]) for g in groups], equal_at, holds, more)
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
        found = {}     # {name: {value}}: names with two list values, the one the image confirms (clash_values)
        for labs, glo, ghi, rows, ml, (ik, keys) in placed:
            if ik is None:
                out.append({"labels": labs, "from": "%06o" % glo, "words": ghi - glo, "image": None})
                continue
            if main is not None and images[main].get(glo) is not None:
                ik = main
            eq, n, diffs = compare(rows, glo, ghi, images[ik])
            grows = [r for r in rows if glo <= r[1] < ghi]
            # each name use is read where the image has that word (kernel-match.local_place): a group placed by one
            # label has our code before it longer or shorter than the image's (L07 U24, 2026-12-28)
            gwords = {a + k: w for _m, a, ws, _s in grows for k, w in enumerate(ws)}
            view = km.LocalImage(images[ik].get, km.local_shifts(gwords, images[ik].get))
            where = view.place
            kinds, conf, iwords = km.image_kinds(grows, ml, names, values, images[ik].get, lnames, qnames,
                                                 quoted_sums=qsums, where=where)
            # errs.words_at_error looks for a refused statement through the view (kernel-match.LocalImage): near
            # where our words before it stand in the image, which can be more than SHIFT_REACH words on (L07 U36)
            gplaced[len(out)] = (rows, view)
            # a name only MAC text uses (no stand-in) is a clash too when our mac left it undefined (L07 U24's
            # "JPL I (XRTEN" in an @MAC block: 021361 in SYMBOL-2-LIST, 177611 in XMSG-SYMBOL-LIST). A name the text
            # defines itself is the unit's own (L07 U20's label STAPROC, left undefined by our mac where it skips text)
            own = set().union(*km.text_labels(text))
            cnames = names | ((undefined & set(clash)) - own)
            for nm, v in km.clash_values(grows, ml, cnames, values, clash, images[ik].get, lnames, where).items():
                found.setdefault(nm, set()).add(v)
            buses.extend(km.listing_base_uses(grows, ml, names, values, images[ik].get, lnames, qnames, where=where))
            for nm, k in kinds.items():
                t = km.image_decl(k, nm, values[nm], iwords[nm])
                if t is not None:
                    decls.setdefault(nm, set()).add(t)
            for nm, ks in conf.items():
                conflicts[nm] = ks
            if o.pool_cells:
                # every literal use's pool cell, ours and the image's, with the MAC line that wrote our cell (one
                # )FILL line writes one pool): pool_cells.py reads which equal-value names share a cell in L07
                mlof = {a + k: m for m, a, ws, _s in rows for k in range(len(ws))}
                lits = [(nm, "%06o" % a, "%06o" % c, mlof.get(c), "%06o" % ic) for nm, a, c, ic in
                        km.literal_cells(grows, ml, images[ik].get, glo, ghi, values)]
            out.append({"labels": labs, "from": "%06o" % glo, "words": ghi - glo, "image": ik,
                        "also": [k for k in keys if k != ik], "equal": eq, "compared": n,
                        "diffs": [("%06o" % a, "%06o" % w, None if i is None else "%06o" % i,
                                   ml[m - 1].strip() if 0 < m <= len(ml) else "") for a, w, i, m in diffs]})
            if o.pool_cells:
                out[-1]["literal_cells"] = lits
        # the six rules at the statements our npl refused (kernel-match.refused_decls): the error records, each
        # with the image words where its statement's code sits (errs.py, which counts the words after an error)
        er = errs_module()
        recs = er.records(o.npl, work)
        nerr = len(recs)
        if recs:
            nplof = [int(x) for x in open(os.path.join(work, "unit.map")).read().split()]
            src = open(os.path.join(work, "unit.npl"), encoding="latin-1").read().split("\n")
            # the lines of each group the words were compared in (kernel-match.lines_in_groups); a grouping made
            # again (errs.group_of_line) has no label fits and lost groups when a stand-in moved a distance (U30)
            g_of = km.lines_in_groups(rows0, [(g[1], g[2]) for g in groups], nplof)
            ats = {}
            for r in recs:
                eg = next((g_of[ln] for ln in range(r["line"], r["line"] + 50) if ln in g_of), None)
                w = er.words_at_error(gplaced, eg, r["line"], nplof,
                                      er.line_words(res.get("line_words"), res["front"], r["line"]))
                if w:
                    # the image words of the whole statement, from where our words before it stand in the image
                    # (errs.words_at_error: kernel-match.statement_shift and statement_length)
                    getw = gplaced[eg][1].getw
                    start = gplaced[eg][1].start_of(int(w[0], 8))
                    ats[id(r)] = ([(start + k, getw(start + k)) for k in range(len(w[2]))], getw)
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
        # a name with two list values takes the one value every group that confirms one confirms
        # (kernel-match.clash_values); the unit is compiled again with it (image rules and our mac's -d see it)
        chosen = {nm: next(iter(vs)) for nm, vs in found.items() if len(vs) == 1 and nm not in values}
        if chosen:
            res["rounds"][-1]["clash_values"] = {nm: "%06o" % v for nm, v in sorted(chosen.items())}
            res.setdefault("clash_values", {}).update(res["rounds"][-1]["clash_values"])
            values = dict(values, **chosen)
        if not new and not chosen:
            break
        res["image_decls"].update(new)
        plines, noroom = km.apply_decls(plines, new)
        if noroom:
            res.setdefault("no_room", []).extend(noroom)
    res["prelude"] = plines
    # the round cap reached while the last round still found declarations: they are in the prelude but no round
    # compared with them (U02 5RSEG, U30 CINDA at 6 rounds, 2026-12-27), so the unit's numbers are not its last word
    if res["rounds"] and res["rounds"][-1]["new_decls"]:
        res["rounds_cap_hit"] = sorted(res["rounds"][-1]["new_decls"])
    return res


def main():
    ap = argparse.ArgumentParser()
    for a in ("src", "symdir", "carve", "npl", "mac", "work", "out"):
        ap.add_argument("--" + a, required=True)
    ap.add_argument("--prelude", help="a stored prelude-<v>.json; without it the prelude of each unit is made from the "
                    "text compiled here (made_preludes)")
    ap.add_argument("--open", action="store_true", help="leave the @MAC blocks open (no closed_unit), as before")
    ap.add_argument("--prelude-out", help="write the preludes made (made_preludes) as JSON {key: entry}")
    ap.add_argument("--corpus-units", action="append", metavar="UDIR:SDIR:LDIR",
                    help="more kernel-match unit files for the corpus only (made_preludes): the units, the files they "
                         "were cleaned from, the listings")
    ap.add_argument("--only", action="append")
    ap.add_argument("--rounds", type=int, default=20, help="most compile rounds per unit (default 20: every L07 unit ends by itself in at most 8, 2026-12-27); a unit whose last "
                    "round still found new image declarations stops there, its new_decls not yet applied")
    ap.add_argument("--build-macros", action="append", metavar="FILE",
                    help="a MAC text assembled in front of every unit (place.assemble), e.g. the rebuilt build-file "
                         "macros ../nd-source-build-macros-2026-12-27/L07-BUILD-MACROS.MAC; not used by the "
                         "prelude maker (made_preludes), which runs as before")
    ap.add_argument("--build-listing", help="ND's build listing (NDInsight SINTRAN/NPL-SOURCE/s3vs-4.symb): a stand-in "
                    "it defines after the unit is defined after the unit here too (kernel-match.late_stand_ins)")
    ap.add_argument("--pool-cells", action="store_true", help="write every literal use's pool cell, ours and the "
                    "image's, in each group (kernel-match.literal_cells), for pool_cells.py")
    ap.add_argument("--marks-inert", action="store_true", help="assemble every unit with no \"EXPR line turning "
                    "assembly off (kernel-match.inert_marks): a measurement, L07 U35 holds the text of every region")
    ap.add_argument("--rebuilt-lines", help="a rebuilt-lines file (L07-REBUILT-LINES.json): damaged lines of ND's "
                    "unit files and build listing replaced by lines rebuilt from the L07 words, in copies "
                    "(rebuilt_unit, rebuilt_lines)")
    o = ap.parse_args()
    rules = load_rebuilt_rules(o.rebuilt_lines)
    o.build_lines = (open(o.build_listing, encoding="latin-1").read().split("\n") if o.build_listing else [])
    if o.build_listing:
        o.build_lines = rebuilt_lines(o.build_lines, rules, os.path.basename(o.build_listing))[0]
    o.build_defs = km.build_definition_lines(o.build_lines)
    if o.build_macros:
        o.mac = [o.mac] + [os.path.abspath(f) for f in o.build_macros]
    files = sorted(f for f in os.listdir(o.src) if f.upper().endswith(".NPL"))
    base, extra = place.symbol_lists(km, o.symdir)
    # the names the lists give more than one value (kernel-match.clash_values chooses one by the image words)
    o.clashes = km.parse_symbol_lists(km.read_symbol_lists(o.symdir, place.LISTS), 1)[3]
    values = place.merged_values(base, extra)
    marks = km.parse_marks(open(os.path.join(o.symdir, "LIBRARY-MARKS.SYMB.TXT"), encoding="latin-1").read())
    images = km.load_images(o.carve)
    # every unit first: its text to compile (closed_unit) and its stand-in text, kept as a kernel-match unit file
    # WORK/_units/Unn.npl; the corpus of made_preludes needs all 45
    units = {}
    os.makedirs(os.path.join(o.work, "_units"), exist_ok=True)
    for i, f in enumerate(files, 1):
        key = "U%02d" % i
        work = os.path.join(o.work, key)
        os.makedirs(work, exist_ok=True)
        nd_src, rebuilt = rebuilt_unit(os.path.join(o.src, f), work, rules)
        src, added, still_open = (nd_src, [], []) if o.open else closed_unit(nd_src, work)
        text = place.standin_text(src, work)
        upath = os.path.join(o.work, "_units", key + ".npl")
        open(upath, "w", encoding="latin-1", newline="").write(text)
        lst_lines = open(nd_src, "rb").read().decode("latin-1").split("\n")
        lib_true, lib_why = km.listing_lib_names(lst_lines)
        umarks, mchanged, _mwhy = unit_marks_of(marks, lst_lines)
        lst_src = open(src, "rb").read().decode("latin-1").split("\n")
        units[key] = (f, upath, text.split("\n"), added, still_open, lib_true, lib_why, umarks, mchanged, lst_src,
                      rebuilt)
    if o.prelude:
        pre = json.load(open(o.prelude))["units"]
    else:
        pre = made_preludes(o, {k: u[1] for k, u in units.items()}, base, extra, {k: u[7] for k, u in units.items()})
        if o.prelude_out:
            json.dump(pre, open(o.prelude_out, "w"), indent=0)
    results = []
    for key in sorted(units):
        if o.only and key not in o.only:
            continue
        f, _upath, lines, added, still_open, lib_true, lib_why, umarks, mchanged, lst_src, rebuilt = units[key]
        work = os.path.join(o.work, key)
        if pre.get(key) is None:
            r = {"unit": key, "file": f, "rounds": [], "image_decls": {}, "error": "no prelude made"}
        else:
            r = run_unit(o, key, os.path.join(o.src, f), lines, pre[key]["lines"], pre[key]["kinds"], values, umarks,
                         images, work, lib_true, lst_src)
        if lib_why:
            r["lib_names"] = lib_why
        if rebuilt:
            r["rebuilt_lines"] = rebuilt
        if mchanged["on"] or mchanged["off"]:
            r["marks_changed"] = mchanged
        if added:
            r["mac_ends_added"] = added
        if still_open:
            r["mac_open"] = still_open
        results.append(r)
        last = r["rounds"][-1]["groups"] if r.get("rounds") else []
        eq = sum(g.get("equal", 0) for g in last)
        n = sum(g.get("compared", 0) for g in last)
        print("%s %-22s rounds %d image decls %d equal %d/%d %s" % (key, f, len(r.get("rounds", [])),
              len(r["image_decls"]), eq, n, r.get("error", "")), flush=True)
    json.dump(results, open(o.out, "w"), indent=1)


if __name__ == "__main__":
    main()
