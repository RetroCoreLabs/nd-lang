#!/usr/bin/env python3
"""groups.py ERRS.json - errs.py's error records sorted into cause groups, from the record text only (message, element,
source line, prelude declaration, L07 value). First match wins; the order is the order of GROUPS.

A follow-on record (ILL. ELSE/FI/OD, ERROR IN ELSE/FI, NO FI/OD, an error on a line our npl reads in the declaration
mode 0 after a failed DISP) is counted with the group of the record before it in the same unit: its words are the
words of the statement that failed first.

Prints one line per group (records, units, words counted after them) and every record with its group."""
import json
import re
import sys

FOLLOW = re.compile(r"ILL\. ELSE/FI/OD|ERROR IN ELSE/FI|NO FI/OD")


def group(e):
    c, el, src, decl = e["classic"], e["element"], e["source"], e["decl"] or ""
    q = re.escape(el)
    if e["unit"] == "U01":
        return "mac-text"
    if "TOO LONG INPUT LINE" in c:
        return "prelude-line-too-long"
    if "END OF FILE" in c or (not src and ("EOF" in c or "ILL. STATEMENT" in c)):
        return "unit-end"
    # listing text left in the NDInsight file: an address column glued to the text ("07340LSE"), a "" marked line,
    # a line out of order (MP-P2-N500 line 1749); a prelude name made from such text ("INTEGER 07340")
    if (re.match(r'^""?[0-7]{6}', src) or re.match(r"^[0-7]{5}[A-Z]", src) or "INTEGER POINTER O INCREMENT" in src
            or re.match(r"^INTEGER [0-7]{5}$", src)):
        return "source-damage"
    if src.startswith('*"'):
        return "mac-conditional-line"
    if FOLLOW.search(c):
        return "follow-on"
    if e["unit"] == "U38":
        # the records after U38's first refused *" line and its DISP: read with that unit (README)
        return "u38-after-mac-conditional"
    if el and re.search(r'(\.|=: ?)"' + q, src):
        return "quoted-field-or-store" if e["value"] is not None else "quoted-name-in-no-list"
    if el and re.search(r'"[0-9A-Z]+-' + q + '"', src):
        return "quoted-expression-name-in-no-list"
    if el and re.search(r"(BONE|BZERO|NBIT|BIT) +" + q, src):
        return "bit-number-name"
    if not el and src.startswith("CALL "):
        return "call-through-field"
    if el == "A" and re.search(r'A *\+ *"', src):
        return "register-plus-quote"
    if el and "ILL. OPERATION" in c and re.search(r"\+" + q, src) and decl.startswith("INTEGER " + el):
        return "added-name-integer"
    if el and "ERROR IN EXPR." in c and re.search(r"[0-9A-Z)]\." + q, src):
        return "field-after-period"
    if el and e["value"] is None and not decl:
        return "name-in-no-list"
    if el and re.search(r"(?<![0-9A-Z])\*" + q + "=", decl):
        return "mac-only-name"
    if el and "ILL. OPERATION" in c and re.search(r"=: ?" + q, src):
        return "store-width"
    if el and re.search(r"\.[0-9A-Z]+=: ?" + q, src):
        return "store-width"
    if "ERROR IN DECL" in c and e["value"] is not None and not decl:
        return "decl-name-not-in-prelude"
    if el and e["value"] is not None and not decl:
        return "name-not-in-prelude"
    return "other"


def main():
    recs = json.load(open(sys.argv[1]))
    last = {}
    broke = {}   # per unit: the group whose record was followed by the first ILL. ELSE/FI/OD (it broke the nesting)
    out = {}
    for e in recs:
        g = group(e)
        if g == "follow-on" and e["unit"] in last:
            # NO FI/OD at RBUS: the nesting was broken where the first stray ELSE/FI/OD came
            base = broke.get(e["unit"], last[e["unit"]]) if "NO FI/OD" in e["classic"] else last[e["unit"]]
            broke.setdefault(e["unit"], last[e["unit"]])
            g = base + " (follow-on)"
        else:
            last[e["unit"]] = g
        e["group"] = g
        s = out.setdefault(g.replace(" (follow-on)", ""), {"records": 0, "follow": 0, "units": set(), "words": 0})
        s["records"] += 1
        s["follow"] += g.endswith("(follow-on)")
        s["units"].add(e["unit"])
        s["words"] += e["words"]
    for g, s in sorted(out.items(), key=lambda kv: -kv[1]["words"]):
        print("%-28s records %4d (follow-on %3d) words %5d units %s" % (g, s["records"], s["follow"], s["words"],
                                                                          " ".join(sorted(s["units"]))))
    print()
    for e in recs:
        print("%s %5d %4d %-34s %-44s | %s | %s" % (e["unit"], e["line"], e["words"], e["group"], e["classic"][-40:],
                                                     e["source"][:60], (e["decl"] or "")[:50]))


if __name__ == "__main__":
    main()
