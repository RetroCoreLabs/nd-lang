#!/usr/bin/env python3
"""fit_result.py - run an existing measurement script so that it rebuilds the MAC text and the label groups the way
all_units.py (commit 7b60b4194) compared them.

  python3 -I ../nd-source-remaining2-2026-12-27/with_macros.py --build-macros FILE [--build-macros FILE] fit_result.py
          --fit-result RESULT.json --fit-symdir <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/L07 [--drift-fit]
          [--set NAME=V1,V2] SCRIPT.py SCRIPT-ARGS...

Two steps of all_units.run_unit came after errs.py / account.py / drift.py / blocks.py were written, and those scripts
rebuild the text without them (account.py stops with "assert len(groups) == len(last)" on U04: 4 groups, 2 compared):
  - label_fit (U03 U04 U09 ...): labels placed by another address (kernel-match.listing_fit_values); the result keeps
    them as res["label_fit"]. Here every label_groups(rows, ml, values) call of the script gets fit=that dict;
  - defined_after (U27 U30 U37): stand-ins defined after the unit (kernel-match.define_after); the result keeps the
    names as res["defined_after"]. Here every place.compile_unit result for that unit's WORK folder goes through
    km.define_after with those names, and, when our mac then still leaves one of them undefined (U30: the end of the
    text is not assembled), through define_after after the last line that wrote a word - the same two calls in the
    same order as all_units.run_unit (that check is all_units' own logic, written again here in 8 lines because it
    sits inside run_unit and cannot be called alone; GUESS, NOT VALIDATED that a later all_units keeps it so).
The unit is found by the WORK folder name (work = WORK/Unn in every script). Nothing of the scripts is copied.

--drift-fit: also give the script's macros module the old l07_distance form (../nd-source-remaining2-2026-12-27/
drift_fit.fit), for drift.py and blocks.py. --set: as with_macros.py --set, on SCRIPT's module (with_macros applies
its own --set to this file's module, not to SCRIPT's)."""
import json
import os
import sys
import types

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "nd-source-remaining2-2026-12-27"))
import with_macros  # noqa: E402
import drift_fit  # noqa: E402


def modules_named(root, name):
    """Every module object reachable from module ROOT through module attributes whose __name__ is NAME."""
    seen, todo, out = set(), [root], []
    while todo:
        m = todo.pop()
        if id(m) in seen:
            continue
        seen.add(id(m))
        if m.__name__ == name:
            out.append(m)
        todo.extend(v for v in vars(m).values() if isinstance(v, types.ModuleType))
    return out


def install(script, res, marks):
    """Patch every place.compile_unit and all_units.label_groups reachable from SCRIPT (see the module text)."""
    cur = {"r": None}
    for place in modules_named(script, "place"):
        orig = place.compile_unit

        def compile_unit(km, npl, plines, body, work, values, _orig=orig, _place=place):
            text = _orig(km, npl, plines, body, work, values)
            r = res.get(os.path.basename(os.path.normpath(work)))
            cur["r"] = r
            late = (r or {}).get("defined_after")
            if text is None or not late:
                return text
            ch = r.get("marks_changed", {})
            umarks = km.unit_marks(marks, ch.get("on", []), ch.get("off", []))
            moved = km.define_after(text, late)
            lst0, _ml0, d = _place.assemble(km, mac_of[0], moved, "0", umarks, values, work, "fit0")
            if any(x.split("=", 1)[0] in late for x in d[1::2]):
                rows0 = km.parse_listing(lst0, continued=True)
                last = max((x[0] for x in rows0 if x[2]), default=None)
                if last is not None:
                    moved = km.define_after(text, late, last - 2)
            return moved

        place.compile_unit = compile_unit
    for au in modules_named(script, "all_units"):
        orig_lg = au.label_groups

        def label_groups(rows, ml, values, fit=None, _orig=orig_lg):
            if fit is None and cur["r"] and cur["r"].get("label_fit"):
                fit = {n: int(v, 8) for n, v in cur["r"]["label_fit"].items()}
            return _orig(rows, ml, values, fit)

        au.label_groups = label_groups


mac_of = [None]   # the mac (program, or [program, front texts]) the script was given, set by parse_args below


def main():
    argv = sys.argv[1:]
    opts = {"--fit-result": None, "--fit-symdir": None}
    dfit, sets = False, []
    while argv and argv[0] in ("--fit-result", "--fit-symdir", "--drift-fit", "--set"):
        if argv[0] == "--drift-fit":
            dfit, argv = True, argv[1:]
        elif argv[0] == "--set":
            sets.append(argv[1])
            argv = argv[2:]
        else:
            opts[argv[0]], argv = argv[1], argv[2:]
    res = {r["unit"]: r for r in json.load(open(opts["--fit-result"]))}
    script = with_macros.load(argv[0])
    # kernel-match, found by its parse_marks (place.load_kernel_match gives it a name of its own)
    km = [m for p in modules_named(script, "all_units") for m in [p.km]]
    lm = os.path.join(opts["--fit-symdir"], "LIBRARY-MARKS.SYMB.TXT")
    marks = km[0].parse_marks(open(lm, encoding="latin-1").read()) if km else None
    assert marks is not None, "kernel-match module not found under " + argv[0]
    install(script, res, marks)
    if dfit:
        drift_fit.fit(script)
    for s in sets:
        name, _eq, vals = s.partition("=")
        setattr(script, name, type(getattr(script, name))(v for v in vals.split(",") if v))
    # the mac the script parses (with_macros already makes it [mac, front texts]) is the one define_after's check uses
    import argparse
    orig = argparse.ArgumentParser.parse_args

    def parse_args(self, *a, **k):
        o = orig(self, *a, **k)
        if getattr(o, "mac", None) is not None:
            mac_of[0] = o.mac
        return o

    argparse.ArgumentParser.parse_args = parse_args
    sys.argv = [argv[0]] + argv[1:]
    script.main()


if __name__ == "__main__":
    main()
