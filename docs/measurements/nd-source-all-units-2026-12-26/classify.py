#!/usr/bin/env python3
"""classify.py RESULT.json LIBRARY-MARKS.SYMB.TXT WORKDIR - the word differences of all_units.py's last round, sorted into cause classes.

Classes, decided from the listing text and the words only, first match wins:
  undefined   the MAC line names a name our mac left undefined after the list values (-u), so the word is not the
              build's (the TX instructions, CNVBYADR/CNVWADR and other names no build file we have defines);
  moved       the word is inside a run of 4 or more different words in a row, or within 3 words after one: the code
              before it has another length than L07 (an option block, a 3-word form), so the words compared are not
              the same statements;
  lone        any other different word: read one by one (the table in the README).
Prints one line per unit and the lone words."""
import json
import re
import sys

import os
res = json.load(open(sys.argv[1]))
# library marks are left undefined on purpose (kernel-match.parse_marks): not a cause
MARKS = set(re.findall(r"^[0-7]+/\^ ?([A-Z0-9]+)", open(sys.argv[2], encoding="latin-1").read(), re.M))


def npl_errors(unit):
    """Error records in our npl's diagnostics for the unit's last compile (lines with "ERROR")."""
    p = os.path.join(sys.argv[3], unit, "unit.diag")
    return sum(1 for ln in open(p, encoding="latin-1") if "ERROR" in ln and "ERRORS DETECTED" not in ln) if os.path.exists(p) else -1



tot = {"equal": 0, "compared": 0, "undefined": 0, "moved": 0, "lone": 0}
for r in res:
    if not r.get("rounds"):
        print("%s %s ERROR %s" % (r["unit"], r["file"], r.get("error")))
        continue
    last = r["rounds"][-1]
    undef = set(last["undefined"]) - MARKS
    c = {"undefined": 0, "moved": 0, "lone": 0}
    lone = []
    undef_seen = set()
    places = {}
    eq = n = 0
    for g in last["groups"]:
        if not g.get("compared"):
            continue
        eq += g["equal"]
        n += g["compared"]
        places[g["image"]] = places.get(g["image"], 0) + g["compared"]
        d = g["diffs"]
        addrs = [int(x[0], 8) for x in d]
        aset = set(addrs)
        run = set()
        i = 0
        while i < len(addrs):
            j = i
            while j + 1 < len(addrs) and addrs[j + 1] == addrs[j] + 1:
                j += 1
            if j - i + 1 >= 4:
                for a in range(addrs[i], addrs[j] + 4):
                    run.add(a)
            i = j + 1
        for (a, w, im, st), ai in zip(d, addrs):
            names = set(re.findall(r"[0-9A-Z]+", st.upper()))
            if names & undef:
                undef_seen.update(names & undef)
                c["undefined"] += 1
            elif ai in run:
                c["moved"] += 1
            else:
                c["lone"] += 1
                lone.append((a, w, im, st))
    for k in c:
        tot[k] += c[k]
    tot["equal"] += eq
    tot["compared"] += n
    pl = ", ".join("%s %d" % kv for kv in sorted(places.items(), key=lambda kv: -kv[1]))
    print("%s|%s|%s|%d/%d|%d|%d|%d|%d|%d|%s" % (r["unit"], r["file"], pl, eq, n, c["undefined"], c["moved"], c["lone"],
                                                len(r["image_decls"]), npl_errors(r["unit"]),
                                                " ".join(sorted(undef_seen))))
    for x in lone:
        print("    lone %s ours %s L07 %s  %s" % x)
print("TOTAL", tot)
