#!/usr/bin/env python3
# decompile-corpus.py - the words-to-NPL table mined from the SINTRAN NPL units, and its test on units held out
# (docs/measurements/npl-decompile-corpus-2026-12-20.md).
#
# Input: corpus.jsonl from tests/npl/test_nplrev_units.c (NPLREV_UNITS_OUT=DIR): for every routine our compiler compiles
# without an error, one record per source line with the MAC lines our compiler made from it (its line map). Equal MAC text
# is equal words (our mac is proved against the real MAC), so the table is kept on MAC text.
#
# The table: a source line's MAC lines with every name and number in an operand made a placeholder $1.. (the mnemonic,
# mac's permanent symbols, an I for indirect and a register letter after a comma stay), and the source line with the same
# tokens as the same placeholders (a MAC name is the first five characters of the source name). Key: the abstract MAC
# lines; value: the abstract source lines that gave them, with counts.
#
# The decompile: a routine's MAC lines are cut into keys of the table with the fewest MAC lines left over; a left-over line
# is written as a * line. Each key gives its most common source form, with the placeholders filled in; a five-character
# name becomes the unit's own full name when exactly one name in the unit starts with it.
#
# Usage: decompile-corpus.py CORPUS.jsonl MAC OUTDIR --hold U41,U42,...   (the table is made from the L units not held
# out; the test runs on the held-out L units and on every J unit)
import argparse
import collections
import json
import os
import re
import subprocess
import sys

KEEP = set()  # mac's permanent symbols (load_keep); a name in it is not a placeholder
TOKEN = re.compile(r"[0-9A-Z]+")
PLACE = re.compile(r"\$(\d+)")


def load_keep(mac):
    g = subprocess.run([mac, "--grammar"], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, check=True)
    doc = json.loads(g.stdout.decode("latin-1"))
    return {e["text"] for e in doc["permanentSymbols"]}


def norm(line):
    """a source line without its % comment (a % inside quotes stays), blanks made single, ends stripped"""
    out = []
    q = False
    for ch in line:
        if ch == '"':
            q = not q
        if ch == "%" and not q:
            break
        out.append(ch)
    return " ".join("".join(out).split())


def statements(line):
    """a normalised line split at ; outside quotes; from a * that starts a statement (or follows its label) to the end
    of the line is one statement (a MAC line in NPL)"""
    out, cur, q, i = [], "", False, 0
    while i < len(line):
        ch = line[i]
        if ch == '"':
            q = not q
        st = cur.strip()
        if ch == "*" and not q and (st == "" or st.endswith(":")):
            cur += line[i:]
            break
        if ch == ";" and not q:
            if cur.strip():
                out.append(cur.strip())
            cur = ""
        else:
            cur += ch
        i += 1
    if cur.strip():
        out.append(cur.strip())
    return out


def abstract_mac(lines):
    """MAC lines -> (abstract lines, values); the same value is the same placeholder"""
    vals, outl = [], []
    for ln in lines:
        s = ln.strip()
        parts = s.split(None, 1)
        if not parts:
            outl.append("")
            continue
        head = parts[0]
        rest = parts[1] if len(parts) > 1 else ""
        if "=" in head and not rest:
            # a label or definition line NAME=value
            name, _, v = head.partition("=")
            head = ""
            rest = name + "=" + v
        pieces, last = [], 0
        for m in TOKEN.finditer(rest):
            t = m.group(0)
            before = rest[:m.start()].rstrip()
            keep = t in KEEP or before.endswith(",") or (t == "I" and before == "")
            pieces.append(rest[last:m.start()])
            if keep:
                pieces.append(t)
            else:
                if t not in vals:
                    vals.append(t)
                pieces.append("$%d" % (vals.index(t) + 1))
            last = m.end()
        pieces.append(rest[last:])
        a = "".join(pieces)
        a = " ".join(a.split())
        outl.append((head + " " + a).strip() if head else a)
    return tuple(outl), vals


def tok_matches(t, v):
    return t == v or (len(v) == 5 and len(t) > 5 and t[:5] == v)


def abstract_src(src, vals):
    """the source line with every token equal to a value (or starting with a five-character name) as its placeholder"""
    out, last = [], 0
    for m in TOKEN.finditer(src):
        t = m.group(0)
        out.append(src[last:m.start()])
        for k, v in enumerate(vals):
            if tok_matches(t, v):
                out.append("$%d" % (k + 1))
                break
        else:
            out.append(t)
        last = m.end()
    out.append(src[last:])
    return "".join(out)


def fill(tmpl, vals, names):
    """a template with its placeholders filled; a five-character name becomes the unit's full name when only one
    name of the unit starts with it"""
    def one(m):
        v = vals[int(m.group(1)) - 1]
        full = names.get(v, [])
        return full[0] if len(v) == 5 and len(full) == 1 else v
    return PLACE.sub(one, tmpl)


class Table:
    def __init__(self):
        self.t = collections.defaultdict(collections.Counter)
        self.maxlen = 1

    def add(self, mac_lines, src):
        key, vals = abstract_mac(mac_lines)
        self.t[key][abstract_src(src, vals)] += 1
        self.maxlen = max(self.maxlen, len(key))

    def best(self, key):
        c = self.t.get(key)
        if not c:
            return None
        # the most common form; equal counts: the first in sorted order, so the result does not depend on input order
        return sorted(c.items(), key=lambda kv: (-kv[1], kv[0]))[0][0]


def star_line(ln):
    return "*" + " ".join(ln.split())


def decompile(table, mac_lines, names):
    """MAC lines -> NPL lines: the fewest * lines, then the fewest output lines"""
    n = len(mac_lines)
    INF = (1 << 30, 1 << 30)
    best = [INF] * (n + 1)
    how = [None] * (n + 1)
    best[n] = (0, 0)
    for i in range(n - 1, -1, -1):
        cand = (best[i + 1][0] + 1, best[i + 1][1] + 1)
        best[i], how[i] = cand, (1, None)
        for L in range(1, min(table.maxlen, n - i) + 1):
            key, vals = abstract_mac(mac_lines[i:i + L])
            form = table.best(key)
            if form is None:
                continue
            c = (best[i + L][0], best[i + L][1] + 1)
            if c < best[i]:
                best[i], how[i] = c, (L, (form, vals))
    out, i = [], 0
    while i < n:
        L, fv = how[i]
        out.append(star_line(mac_lines[i]) if fv is None else fill(fv[0], fv[1], names))
        i += L
    return out


def lcs(a, b):
    prev = [0] * (len(b) + 1)
    for x in a:
        cur = [0]
        for j, y in enumerate(b):
            cur.append(prev[j] + 1 if x == y else max(prev[j + 1], cur[j]))
        prev = cur
    return prev[-1]


def score(src_lines, gen_lines):
    ss = [s for ln in src_lines for s in statements(ln)]
    gs = [s for ln in gen_lines for s in statements(ln)]
    return {"lines_same": lcs(src_lines, gen_lines), "lines": len(src_lines),
            "stmts_same": lcs(ss, gs), "stmts": len(ss),
            "star": sum(1 for s in gs if s.startswith("*") or re.match(r"^[0-9A-Z]+: *\*", s)), "gen_stmts": len(gs)}


def main():
    global KEEP
    ap = argparse.ArgumentParser()
    ap.add_argument("corpus")
    ap.add_argument("mac")
    ap.add_argument("outdir")
    ap.add_argument("--hold", required=True)
    a = ap.parse_args()
    KEEP = load_keep(a.mac)
    hold = set(a.hold.split(","))
    routines = collections.OrderedDict()
    for ln in open(a.corpus, encoding="latin-1"):
        r = json.loads(ln)
        routines.setdefault((r["unit"], r["routine"]), []).append(r)
    names = collections.defaultdict(lambda: collections.defaultdict(set))
    for (u, _), recs in routines.items():
        for r in recs:
            for t in TOKEN.findall(norm(r["src"])):
                if len(t) > 5:
                    names[u][t[:5]].add(t)
    table = Table()
    train = sorted({u for (u, _) in routines if u.startswith("U") and u not in hold})
    for (u, _), recs in routines.items():
        if u in train:
            for r in recs:
                s = norm(r["src"])
                if r["mac"] and s:
                    table.add(r["mac"], s)
    per_unit = collections.OrderedDict()
    stars = collections.Counter()
    for (u, rn), recs in routines.items():
        if u in train:
            continue
        mac = [m for r in recs for m in r["mac"]]
        src = [norm(r["src"]) for r in recs if norm(r["src"])]
        nm = {k: sorted(v) for k, v in names[u].items()}
        gen = decompile(table, mac, nm)
        s = score(src, gen)
        pu = per_unit.setdefault(u, collections.Counter())
        pu.update(s)
        pu["routines"] += 1
        # source lines that made no MAC line (declarations, SUBR lines): no words carry them back
        pu["lines_no_words"] += sum(1 for r in recs if norm(r["src"]) and not r["mac"])
        # the real source's own * statements, for comparison with the generated share
        pu["src_star"] += sum(1 for ln in src for st in statements(ln)
                              if st.startswith("*") or re.match(r"^[0-9A-Z]+: *\*", st))
        for g in gen:
            if g.startswith("*"):
                stars[g.split()[0][1:] if g.split() else "*"] += 1
    os.makedirs(a.outdir, exist_ok=True)
    rows = []
    for u, c in per_unit.items():
        rows.append({"unit": u, "routines": c["routines"], "lines": c["lines"], "lines_same": c["lines_same"],
                     "stmts": c["stmts"], "stmts_same": c["stmts_same"], "gen_stmts": c["gen_stmts"], "star": c["star"], "lines_no_words": c["lines_no_words"], "src_star": c["src_star"]})
    top = []
    for k, c in sorted(table.t.items(), key=lambda kv: -sum(kv[1].values()))[:300]:
        top.append({"mac": list(k), "forms": [[f, n] for f, n in c.most_common(5)], "total": sum(c.values())})
    json.dump({"star_kinds": stars.most_common(40), "train": train, "held_out": sorted(hold), "per_unit": rows, "keys": len(table.t), "table_top": top},
              open(os.path.join(a.outdir, "result.json"), "w"), indent=1)
    for r in rows:
        print("%s %d routines lines %d/%d (no words %d) stmts %d/%d star %d/%d src star %d" % (r["unit"], r["routines"], r["lines_same"], r["lines"], r["lines_no_words"],
              r["stmts_same"], r["stmts"], r["star"], r["gen_stmts"], r["src_star"]))
    print("star kinds", stars.most_common(25))


if __name__ == "__main__":
    main()
