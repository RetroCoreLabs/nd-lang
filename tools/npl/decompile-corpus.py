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
import importlib.util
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


# ---------------------------------------------------------------------------------------------
# The words path: the held-out units give the decompiler nothing but their words (assembled by our mac from the
# unit's MAC text) and the version's symbol lists. Names, labels, line breaks and forms of the held-out source are not
# read; the source is used only to score the result.
# ---------------------------------------------------------------------------------------------

PREL = re.compile(r"\*([+-][0-7]+)")
NUMTOK = re.compile(r"(?<![0-9A-Z$])-?[0-7]+(?![0-9A-Z])")
LABELS = re.compile(r"^(?:[0-9A-Z]+:\s*)+")
NPL_WORDS = {"IF", "THEN", "ELSE", "FI", "DO", "WHILE", "OD", "GO", "CALL", "EXIT", "AND", "OR", "MIN", "SUBR",
             "RBUS", "FOR", "BONE", "BZERO", "SH", "SHZ", "SHR", "SHA", "INTEGER", "DOUBLE", "TRIPLE", "POINTER",
             "ARRAY", "DISP", "PSID", "SYMBOL", "A", "B", "D", "L", "P", "S", "T", "X", "GRE", "LST", "EQL", "UEQ",
             "RETURN", "AD1", "CM1", "CM2", "BZ", "BO", "NOT"}


def abstract_words(texts, addrs):
    """decoded words -> (abstract texts, values); a value is ("p", target address) for a P-relative operand,
    ("n", number) for a number; the same value is the same placeholder"""
    vals, out = [], []

    def place(v):
        if v not in vals:
            vals.append(v)
        return "$%d" % (vals.index(v) + 1)

    for t, a in zip(texts, addrs):
        t = PREL.sub(lambda m: place(("p", (a + int(m.group(1), 8)) & 0xFFFF)), t)
        parts = t.split(None, 1)
        if len(parts) == 2:
            rest = NUMTOK.sub(lambda m: place(("n", int(m.group(0), 8) & 0xFFFF)), parts[1])
            t = parts[0] + " " + rest
        out.append(" ".join(t.split()))
    return tuple(out), vals


def strip_labels(src):
    return LABELS.sub("", src)


def abstract_src_values(src, vals, value_of):
    """a training line with every token whose value is an operand value as that placeholder; value_of: the unit's
    own names (five characters) -> value. A number is its own value."""
    out, last = [], 0
    for m in TOKEN.finditer(src):
        t = m.group(0)
        if re.match(r"^[0-7]+$", t):
            v = int(t, 8) & 0xFFFF
        else:
            v = value_of.get(t[:5])
        out.append(src[last:m.start()])
        k = None
        if v is not None:
            for i, (_kind, val) in enumerate(vals):
                if val == v:
                    k = i
                    break
        out.append(t if k is None else "$%d" % (k + 1))
        last = m.end()
    out.append(src[last:])
    return "".join(out)


def fill_words(tmpl, vals, sym_by_value):
    """a template filled from the words: a jump target as L<octal address>; a number as the one symbol-list name with
    that value, else the number"""
    def one(m):
        kind, v = vals[int(m.group(1)) - 1]
        if kind == "p":
            return "L%o" % v
        nm = sym_by_value.get(v, [])
        return nm[0] if len(nm) == 1 else "%o" % v
    return PLACE.sub(one, tmpl)


def mask_names(s):
    return TOKEN.sub(lambda m: m.group(0) if (m.group(0) in NPL_WORDS or re.match(r"^[0-9]+$", m.group(0))) else "N",
                     s)


class WTable:
    def __init__(self):
        self.t = collections.defaultdict(collections.Counter)
        self.maxlen = 1

    def add(self, texts, addrs, src, value_of):
        key, vals = abstract_words(texts, addrs)
        self.t[key][abstract_src_values(strip_labels(src), vals, value_of)] += 1
        self.maxlen = max(self.maxlen, len(key))

    def best(self, key):
        c = self.t.get(key)
        return sorted(c.items(), key=lambda kv: (-kv[1], kv[0]))[0][0] if c else None


def decompile_words(table, texts, addrs, sym_by_value):
    """a routine's decoded words -> [(address, NPL line)]: the fewest * lines, then the fewest lines; a line that
    starts at a jump target of the routine gets the made label L<address>:"""
    n = len(texts)
    INF = (1 << 30, 1 << 30)
    best, how = [INF] * (n + 1), [None] * (n + 1)
    best[n] = (0, 0)
    for i in range(n - 1, -1, -1):
        best[i], how[i] = (best[i + 1][0] + 1, best[i + 1][1] + 1), (1, None)
        for L in range(1, min(table.maxlen, n - i) + 1):
            if addrs[i + L - 1] - addrs[i] != L - 1:
                break
            key, vals = abstract_words(texts[i:i + L], addrs[i:i + L])
            form = table.best(key)
            if form is not None:
                c = (best[i + L][0], best[i + L][1] + 1)
                if c < best[i]:
                    best[i], how[i] = c, (L, (form, vals))
    targets = set()
    for t, a in zip(texts, addrs):
        for m in PREL.finditer(t):
            targets.add((a + int(m.group(1), 8)) & 0xFFFF)
    out, i = [], 0
    while i < n:
        L, fv = how[i]
        line = star_line(texts[i]) if fv is None else fill_words(fv[0], fv[1], sym_by_value)
        if addrs[i] in targets:
            line = "L%o: %s" % (addrs[i], line)
        out.append((addrs[i], line))
        i += L
    return out


def unit_words(mac, macfile, work, marks=()):
    """assemble the unit's MAC text with the version's library marks (kernel-match.py: one "-m NAME" each; without
    them a library section, "NAME ... "-NAME, is left out and so is every word after it): (MAC line -> [(address,
    word)], the unit's own names (five characters) -> value)"""
    lst = os.path.join(work, "u.lst")
    subprocess.run([mac] + KM.mark_args(marks) + ["-L", lst, "-o", os.path.join(work, "u.img"), macfile], stdin=subprocess.DEVNULL,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    by_line = collections.defaultdict(list)
    first_addr = {}
    for macline, addr, words, _sym in DR.listing_rows(lst):
        first_addr.setdefault(macline, addr)
        for k, w in enumerate(words):
            by_line[macline].append((addr + k, w))
    value_of = {}
    for k, ln in enumerate(open(macfile, encoding="latin-1").read().split("\n")):
        m = re.match(r"^\s*([^\s=,]+)=(\*|[0-7]+)", ln)
        if m:
            v = first_addr.get(k + 1) if m.group(2).startswith("*") else int(m.group(2), 8) & 0xFFFF
            if v is not None:
                value_of.setdefault(m.group(1), v)
    return by_line, value_of


def load_symbols(folder):
    """value -> names, from the version's SYMBOL-1 and SYMBOL-2 lists (kernel-match.py parse_symbol_list)"""
    by_value = collections.defaultdict(list)
    for f in ("SYMBOL-1-LIST.SYMB.TXT", "SYMBOL-2-LIST.SYMB.TXT"):
        for nm, v in KM.parse_symbol_list(open(os.path.join(folder, f), encoding="latin-1").read()).items():
            by_value[v & 0xFFFF].append(nm)
    return {v: sorted(set(n)) for v, n in by_value.items()}


DR = KM = None


def main():
    global KEEP, DR, KM
    ap = argparse.ArgumentParser()
    ap.add_argument("corpus")
    ap.add_argument("mac")
    ap.add_argument("outdir")
    ap.add_argument("--hold", required=True)
    ap.add_argument("--units-mac", required=True, help="the folder with <unit>.mac (NPLREV_UNITS_OUT)")
    ap.add_argument("--symbols", required=True, help="NDInsight SINTRAN/NPL-SOURCE/SYMBOLS")
    ap.add_argument("--work", required=True)
    a = ap.parse_args()
    here = os.path.dirname(os.path.abspath(__file__))
    for nm, f in (("KM", "kernel-match.py"), ("DR", "disk-reverse.py")):
        sp = importlib.util.spec_from_file_location(nm.lower(), os.path.join(here, f))
        mod = importlib.util.module_from_spec(sp)
        sys.modules[nm.lower()] = mod
        sp.loader.exec_module(mod)
        globals()[nm] = mod
    perm = DR.load_perm(a.mac)
    os.makedirs(a.work, exist_ok=True)
    hold = set(a.hold.split(","))
    syms = {"U": load_symbols(os.path.join(a.symbols, "L07")), "J": load_symbols(os.path.join(a.symbols, "J"))}
    marks = {k: KM.parse_marks(open(os.path.join(a.symbols, v, "LIBRARY-MARKS.SYMB.TXT"), encoding="latin-1").read())
             for k, v in (("U", "L07"), ("J", "L07"))}  # J units: compiled with the L07 prelude, so the L07 marks too
    routines = collections.OrderedDict()
    for ln in open(a.corpus, encoding="latin-1"):
        r = json.loads(ln)
        routines.setdefault((r["unit"], r["routine"]), []).append(r)
    units = sorted({u for (u, _) in routines})
    words_of, value_of = {}, {}
    for u in units:
        words_of[u], value_of[u] = unit_words(a.mac, os.path.join(a.units_mac, u + ".mac"), a.work, marks[u[0]])
    train = sorted(u for u in units if u.startswith("U") and u not in hold)

    def rec_words(u, r):
        return [aw for k in r.get("macl", []) for aw in words_of[u].get(k, [])]

    table = WTable()
    for (u, _), recs in routines.items():
        if u not in train:
            continue
        for r in recs:
            s = norm(r["src"])
            aw = rec_words(u, r)
            if s and aw:
                table.add([DR.decode(perm, w)[0] for _a, w in aw], [ad for ad, _w in aw], s, value_of[u])
    per_unit = collections.OrderedDict()
    stars = collections.Counter()
    sides = collections.defaultdict(list)
    for (u, rn), recs in routines.items():
        if u in train:
            continue
        allw = sorted({aw for r in recs for aw in rec_words(u, r)})
        texts = [DR.decode(perm, w)[0] for _a, w in allw]
        addrs = [ad for ad, _w in allw]
        gen = decompile_words(table, texts, addrs, syms[u[0]])
        src = [norm(r["src"]) for r in recs if norm(r["src"])]
        src_w = [norm(r["src"]) for r in recs if norm(r["src"]) and rec_words(u, r)]
        gl = [g for _a, g in gen]
        s = score(src, gl)
        sm = score([mask_names(x) for x in src], [mask_names(x) for x in gl])
        pu = per_unit.setdefault(u, collections.Counter())
        pu.update(s)
        pu["routines"] += 1
        pu["lines_words"] += len(src_w)
        pu["lines_same_masked"] += sm["lines_same"]
        pu["stmts_same_masked"] += sm["stmts_same"]
        pu["src_star"] += sum(1 for ln in src for st in statements(ln)
                              if st.startswith("*") or re.match(r"^[0-9A-Z]+: *\*", st))
        for g in gl:
            g2 = LABELS.sub("", g)
            if g2.startswith("*"):
                stars[g2[1:].split()[0] if g2[1:].split() else "*"] += 1
        # side by side, by address: the source line and our line that start at the same word
        word_at = dict(allw)
        src_at = collections.defaultdict(list)
        nowords = []
        for r in recs:
            aw = rec_words(u, r)
            if norm(r["src"]):
                if aw:
                    src_at[min(ad for ad, _w in aw)].append(norm(r["src"]))
                else:
                    nowords.append(norm(r["src"]))
        gen_at = collections.defaultdict(list)
        for ad, g in gen:
            gen_at[ad].append(g)
        sides[u].append("=== %s  (source lines with no words: %d)" % (rn, len(nowords)))
        for x in nowords:
            sides[u].append("%-6s %-6s  %-50.50s |" % ("", "", x))
        for ad in addrs:
            ss, gg = src_at.get(ad, []), gen_at.get(ad, [])
            for k in range(max(len(ss), len(gg), 1)):
                sides[u].append("%06o %06o  %-50.50s | %s" % (ad, word_at[ad], ss[k] if k < len(ss) else "",
                                                               gg[k] if k < len(gg) else "") if k == 0 else
                                "%-6s %-6s  %-50.50s | %s" % ("", "", ss[k] if k < len(ss) else "",
                                                               gg[k] if k < len(gg) else ""))
    os.makedirs(a.outdir, exist_ok=True)
    rows = []
    for u, c in per_unit.items():
        rows.append({"unit": u, "routines": c["routines"], "lines": c["lines"], "lines_words": c["lines_words"],
                     "lines_same": c["lines_same"], "stmts": c["stmts"], "stmts_same": c["stmts_same"],
                     "gen_stmts": c["gen_stmts"], "star": c["star"], "src_star": c["src_star"],
                     "lines_same_masked": c["lines_same_masked"], "stmts_same_masked": c["stmts_same_masked"]})
        with open(os.path.join(a.outdir, u + ".side.txt"), "w") as f:
            f.write("address word    the real source (no comments, one blank)          | decompiled from the words\n")
            f.write("\n".join(sides[u]) + "\n")
    top = []
    for k, c in sorted(table.t.items(), key=lambda kv: -sum(kv[1].values()))[:300]:
        top.append({"words": list(k), "forms": [[f, n] for f, n in c.most_common(5)], "total": sum(c.values())})
    json.dump({"input": "words only (assembled by our mac) + the version's symbol lists", "train": train,
               "held_out": sorted(hold), "per_unit": rows, "keys": len(table.t), "star_kinds": stars.most_common(40),
               "table_top": top}, open(os.path.join(a.outdir, "result.json"), "w"), indent=1)
    for r in rows:
        print("%s %d lines %d/%d (with words %d) stmts %d/%d star %d/%d src star %d | masked lines %d stmts %d" % (
            r["unit"], r["routines"], r["lines_same"], r["lines"], r["lines_words"], r["stmts_same"], r["stmts"],
            r["star"], r["gen_stmts"], r["src_star"], r["lines_same_masked"], r["stmts_same_masked"]))
    print("star kinds", stars.most_common(25))


if __name__ == "__main__":
    main()
