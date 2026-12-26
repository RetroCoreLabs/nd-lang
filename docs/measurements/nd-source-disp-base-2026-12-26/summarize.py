#!/usr/bin/env python3
"""summarize.py - result.json of disp_base.py as tables: per unit and per source block (the BASE / DISP statement
open at the name's declaration in s3vs-4.symb, or "global" when none), the bases found at ",B" uses (I or direct),
with the number of uses and of names for each; names that have ",B" uses only. Then every ",B" use whose base is not
the block's most common base, word by word.

  python3 -I summarize.py result.json
"""
import json
import sys


def main():
    res = json.load(open(sys.argv[1]))
    for u in res:
        blocks = {}
        for nm, e in sorted(u["names"].items()):
            bu = [x for x in e["uses"] if x["mode"] and "B" in x["mode"] and "X" not in x["mode"]]
            if not bu:
                continue
            s = e["source"]
            key = "global" if not s or not s["block"] else "%s (symb line %d)" % (s["block"], s["block_line"])
            b = blocks.setdefault(key, {"names": 0, "bases": {}, "uses": []})
            b["names"] += 1
            for x in bu:
                c = b["bases"].setdefault(x["base"], [0, set()])
                c[0] += 1
                c[1].add(nm)
                b["uses"].append((nm, e["value"], x))
        if not blocks:
            continue
        print("## %s %s (equal %d/%d, npl errors %s)" % (u["unit"], u["file"], u["equal"], u["compared"],
                                                       u["npl_errors"]))
        print("| Source block | Names with ,B uses | Base: uses / names (most common first) |")
        print("|---|---|---|")
        for key, b in sorted(blocks.items(), key=lambda kv: -kv[1]["names"]):
            order = sorted(b["bases"].items(), key=lambda kv: (-kv[1][0], kv[0]))
            txt = ", ".join("%s: %d/%d" % (k, c[0], len(c[1])) for k, c in order[:6])
            if len(order) > 6:
                txt += ", %d more bases" % (len(order) - 6)
            print("| %s | %d | %s |" % (key, b["names"], txt))
            b["top"] = order[0][0]
        print()
        for key, b in sorted(blocks.items()):
            if key == "global":
                continue
            odd = [(nm, v, x) for nm, v, x in b["uses"] if x["base"] != b["top"]]
            if odd:
                print("Not on base %s in %s:" % (b["top"], key))
                for nm, v, x in odd:
                    print("    %-5s value %s at %s ours %s image %s %s disp %d base %s" % (
                        nm, v, x["addr"], x["ours"], x["image"], x["mode"], x["disp"], x["base"]))
                print()


if __name__ == "__main__":
    main()
