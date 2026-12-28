#!/usr/bin/env python3
"""Version J control for B50: every MAC conditional line of the J listing, its size, and its value under the
measured FMAC rule with the J build's own undefined table as the mark set.

Run: python3 j-regions.py <NDInsight>/SINTRAN/NPL-SOURCE-2/S3VS-6.SYMB <NDInsight>/SINTRAN/NPL-SOURCE-2/BOUT-6.SYMB

The mark set is the list BOUT-6 prints for the MAC command `?` (the undefined symbol table) after
`)9ASSM (SINTRAN)FILELIST,0`: the names between the `?` line and the next `)9EXIT`. That is the table at ONE
moment of the run, not at the moment each region was assembled (a mark leaves the table when it is defined).
Names are cut to 5 characters, as MAC keys them.

A region runs from a listing line whose text starts with `*"` (an NPL line copied to MAC) to the next such
line. Its size is the address of the next conditional line minus its own; regions that cross a unit border
(@DEV / @EOF inside), or whose next address is lower, are printed as "?". The rule (ND-60.096.01 3.2.3.10 and the
probes NK01-NK06): a name is true when it is in the table; space = AND, + = OR, - = NOT, left to right.
"""
import re
import sys

ADDR = re.compile(r'^"?\s*([0-7]{6})\s(.*)$')


def marks_from_bout(path):
    lines = open(path, encoding="latin-1").read().replace("\r", "").split("\n")
    out = set()
    on = False
    for ln in lines:
        s = ln.strip()
        if s == "?":
            on = True
            continue
        if on:
            if s.startswith(")9EXIT"):
                break
            for w in s.split():
                out.add(w[-5:] if len(w) > 5 else w)
    return out


def evaluate(expr, marks):
    """Left to right: tokens are names with an optional leading '-', joined by space (AND) or '+' (OR)."""
    expr = expr.split(";")[0].split("%")[0].strip()
    if not expr:
        return None
    toks = re.findall(r"[+ ]|-?[A-Z0-9$]+", expr)
    val = None
    op = "AND"
    for t in toks:
        if t == " ":
            if op != "OR":
                op = "AND"
            continue
        if t == "+":
            op = "OR"
            continue
        neg = t.startswith("-")
        name = t[1:] if neg else t
        name = name[-5:]
        v = (name in marks) != neg
        if val is None:
            val = v
        elif op == "OR":
            val = val or v
        else:
            val = val and v
        op = "AND"
    return val


def main(listing, bout):
    marks = marks_from_bout(bout)
    rows = []
    for i, raw in enumerate(open(listing, encoding="latin-1").read().replace("\r", "").split("\n")):
        m = ADDR.match(raw)
        if not m:
            continue
        rows.append((i + 1, int(m.group(1), 8), m.group(2).strip()))
    cond = [k for k, r in enumerate(rows) if r[2].startswith('*"')]
    tally = {}
    for a, k in enumerate(cond):
        line, addr, text = rows[k]
        expr = text[2:]
        val = evaluate(expr, marks)
        nk = cond[a + 1] if a + 1 < len(cond) else None
        size = "?"
        if nk is not None:
            between = [r[2] for r in rows[k + 1:nk]]
            if not any(t.startswith("@DEV") or t.startswith("@EOF") for t in between) and rows[nk][1] >= addr:
                size = rows[nk][1] - addr
        key = (val, "?" if size == "?" else ("0" if size == 0 else ">0"))
        tally[key] = tally.get(key, 0) + 1
        print("%6d %06o %-5s %4s  %s" % (line, addr, val, size if size == "?" else oct(size)[2:], text[:70]))
    print("\n# (value under the rule, size) -> count")
    for k in sorted(tally, key=str):
        print("#", k, tally[k])


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
