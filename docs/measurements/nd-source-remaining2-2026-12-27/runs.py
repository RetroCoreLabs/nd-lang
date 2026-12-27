#!/usr/bin/env python3
"""runs.py ACCOUNT.json [N] - the N (default 10) largest runs of different words in account.py's output.

A run: different words of one unit and one label group, each within account.HEAL (8) words of the one before (the
same gap rule as ../nd-source-drift-2026-12-27, but every class, not only "2 option block" and "unexplained").
Class 5 (unit not placed: U01, U03, U24) is left out: its groups have no placement to walk back in.
Prints: unit, group, first address, words, then the words per class in the run (largest first)."""
import json
import sys

HEAL = 8   # account.HEAL


def runs(acc):
    out = []
    for unit, d in acc["units"].items():
        cur = None
        for cls, _det, a, _w, _i, _st, _nl, gi in d["words"]:
            if cls.startswith("5"):
                continue
            ai = int(a, 8)
            if cur is None or cur["group"] != gi or ai - cur["last"] > HEAL:
                cur = {"unit": unit, "group": gi, "first": a, "last": ai, "words": 0, "classes": {}}
                out.append(cur)
            cur["words"] += 1
            cur["last"] = ai
            cur["classes"][cls] = cur["classes"].get(cls, 0) + 1
    out.sort(key=lambda r: -r["words"])
    return out


def main():
    acc = json.load(open(sys.argv[1]))
    n = int(sys.argv[2]) if len(sys.argv) > 2 else 10
    for r in runs(acc)[:n]:
        cl = ", ".join("%s %d" % (k, v) for k, v in sorted(r["classes"].items(), key=lambda kv: -kv[1]))
        print("%s g%d %s..%06o %d | %s" % (r["unit"], r["group"], r["first"], r["last"], r["words"], cl))


if __name__ == "__main__":
    main()
