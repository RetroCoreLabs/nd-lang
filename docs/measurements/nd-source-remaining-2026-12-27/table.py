#!/usr/bin/env python3
"""table.py ACCOUNT.json RESULT.json - account.py's classes as the Markdown table of the README, then the words of
class 1 by groups.py group and of classes 3 and 4 by name."""
import json
import sys

COLS = ["1 after npl error", "2 CAMAC", "2 option block (GUESS)", "3 build-file macro", "4 name in no list",
        "5 unit not placed", "unexplained"]


def main():
    a = json.load(open(sys.argv[1]))
    eqn = {}
    for u in json.load(open(sys.argv[2])):
        last = u["rounds"][-1]["groups"] if u.get("rounds") else []
        eqn[u["unit"]] = (sum(g.get("equal", 0) for g in last), sum(g.get("compared", 0) for g in last))
    print("| Unit | File | Equal/compared | Different | " + " | ".join(COLS) + " |")
    print("|" + "---|" * (4 + len(COLS)))
    tot = [0] * len(COLS)
    by = {}
    for k, d in a["units"].items():
        e, n = eqn[k]
        row = [d["classes"].get(x, 0) for x in COLS]
        tot = [t + v for t, v in zip(tot, row)]
        print("| %s | %s | %d/%d | %d | %s |" % (k, d["file"][:-4], e, n, n - e,
                                                  " | ".join(str(v) if v else "" for v in row)))
        for w in d["words"]:
            if w[0][0] in "134":
                key = w[0][0] + " " + (w[1].split(" | ")[0].replace(" (pool)", "") or "-")
                by[key] = by.get(key, 0) + 1
    e = sum(v[0] for v in eqn.values())
    n = sum(v[1] for v in eqn.values())
    print("| **All** | | **%d/%d** | **%d** | %s |" % (e, n, n - e, " | ".join("**%d**" % v for v in tot)))
    print()
    for k, v in sorted(by.items(), key=lambda kv: -kv[1]):
        print("%6d  %s" % (v, k))


if __name__ == "__main__":
    main()
