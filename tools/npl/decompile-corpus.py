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


# Instructions whose number is a plain number in NPL, never a name (our npl's code generator: SYMBOL and DISP names are
# made numbers before any code is made; npl-decompile-corpus-2026-12-20.md, inventory): the bit field of the bit
# instructions, written in the word as the bit number times 10 octal (A BZERO 7 is BSET ZRO 70 DA), and a shift count.
BIT_MN = {"BSET", "BSKP", "BSTC", "BSTA", "BLDC", "BLDA", "BANC", "BAND", "BORC", "BORA"}
SHIFT_MN = {"SHA", "SHT", "SHD", "SAD"}


def abstract_words(texts, addrs, pool=None):
    """decoded words -> (abstract texts, values); a value is ("p", target address) for a P-relative operand,
    ("n", number) for a number, ("b", number) for a bit number (the field divided by 10 octal) or a shift count, which
    stay numbers; the same value is the same placeholder. pool: {address: word} of the literal pool, a P-relative
    operand that reads one is the literal "(" and the word's value, as the compiler writes it"""
    vals, out = [], []

    def place(v):
        if v not in vals:
            vals.append(v)
        return "$%d" % (vals.index(v) + 1)

    def prel(m, a):
        t = (a + int(m.group(1), 8)) & 0xFFFF
        if pool and t in pool:
            return "(" + place(("n", pool[t]))
        return place(("p", t))

    for t, a in zip(texts, addrs):
        t = PREL.sub(lambda m: prel(m, a), t)
        parts = t.split(None, 1)
        if len(parts) == 2:
            mn = parts[0]
            if mn in BIT_MN:
                rest = NUMTOK.sub(lambda m: place(("b", (int(m.group(0), 8) & 0xFFFF) >> 3)), parts[1])
            elif mn in SHIFT_MN:
                rest = NUMTOK.sub(lambda m: place(("b", int(m.group(0), 8) & 0xFFFF)), parts[1])
            else:
                rest = NUMTOK.sub(lambda m: place(("n", int(m.group(0), 8) & 0xFFFF)), parts[1])
            t = mn + " " + rest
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


CALLED = set()  # five-character names the training units CALL or GO to (mine_called_names)


def mine_called_names(srcs):
    """the names (first five characters, as the symbol lists hold them) that the training source lines name after CALL
    or GO (FAR). Used to pick the routine among several symbol-list names with one value: L07 GET0=000374 shares it
    with VDCSE, 7WHO and ER237, so U41 MCALL printed CALL 374 where the source has CALL GET0"""
    out = set()
    for src in srcs:
        for m in re.finditer(r"\b(?:CALL|GO)\s+(?:FAR\s+)?([0-9A-Z]+)", src.split("%")[0]):
            out.add(m.group(1)[:5])
    return out


def call_name(names, called):
    """the one name of a call target among a value's symbol-list names: the only one, or the only one the training
    units call; None when that is not one"""
    names = sorted(set(names))
    if len(names) == 1:
        return names[0]
    hit = [n for n in names if n in called]
    return hit[0] if len(hit) == 1 else None


def fill_words(tmpl, vals, sym_by_value, called=None):
    """a template filled from the words: a jump target as L<octal address>; a number as the one symbol-list name with
    that value, else the number. After CALL or GO, a number with several names takes the one the training units call
    (call_name), if there is exactly one"""
    def one(m):
        kind, v = vals[int(m.group(1)) - 1]
        if kind == "p":
            return "L%o" % v
        if kind == "b":
            return "%o" % v  # a bit number or shift count: never a name (U43 printed A BZERO 7 as A BZERO 5ALEC)
        nm = sym_by_value.get(v, [])
        if called is not None and re.search(r"\b(?:CALL|GO)\s+(?:FAR\s+)?$", tmpl[:m.start()]):
            c = call_name(nm, called)
            return c if c else "%o" % v
        return nm[0] if len(nm) == 1 else "%o" % v
    return PLACE.sub(one, tmpl)


def mask_names(s):
    return TOKEN.sub(lambda m: m.group(0) if (m.group(0) in NPL_WORDS or re.match(r"^[0-9]+$", m.group(0))) else "N",
                     s)


class WTable:
    def __init__(self):
        self.t = collections.defaultdict(collections.Counter)
        self.maxlen = 1

    def add(self, texts, addrs, src, value_of, pool=None):
        key, vals = abstract_words(texts, addrs, pool)
        self.t[key][abstract_src_values(strip_labels(src), vals, value_of)] += 1
        self.maxlen = max(self.maxlen, len(key))

    def best(self, key):
        c = self.t.get(key)
        return sorted(c.items(), key=lambda kv: (-kv[1], kv[0]))[0][0] if c else None


def pool_text(t, a, pool):
    """a decoded word with an operand that reads a pool word written as that word's literal, (value"""
    return PREL.sub(lambda m: "(%o" % pool[(a + int(m.group(1), 8)) & 0xFFFF]
                    if pool and (a + int(m.group(1), 8)) & 0xFFFF in pool else m.group(0), t)


def literal_pool(perm, wmap, entry_addrs, chain=True):
    """{address: word} of a routine's literal pool, from its words only: a word not reached as code from the entries
    (disk-reverse.py flow, with the skip return of code_kinds) that only operands of code words read, not as a jump
    target and never a store (a call or jump through I reads it: JPL I (X)"""
    if not wmap or not entry_addrs:
        return {}
    lo, hi = min(wmap), max(wmap)
    words = [wmap.get(a, 0) for a in range(lo, hi + 1)]
    kinds = code_kinds(perm, words, lo, hi, [a for a in entry_addrs if lo <= a <= hi], chain=chain, pac_rule=chain,
                       other={a for a in range(lo, hi + 1) if a not in wmap})
    reads, other = {}, set()
    for a in range(lo, hi + 1):
        if kinds.get(a) != "code":
            continue
        t, info = DR.decode(perm, wmap[a])
        if info:
            _k, d, ind, mn = info
            tg = (a + d) & 0xFFFF
            if (mn in ("JMP", "JPL") and not ind) or mn == "MIN" or mn.startswith("ST") or mn in perm.jump8.values():
                other.add(tg)
            else:
                reads.setdefault(tg, []).append(a)
    return {t: wmap[t] for t in reads if t in wmap and kinds.get(t) == "data" and t not in other}


def decompile_words(table, texts, addrs, sym_by_value, pool=None):
    """a routine's decoded words -> [(address, NPL line)]: the fewest * lines, then the fewest lines; a line that
    starts at a jump target of the routine gets the made label L<address>: (a jump: a J mnemonic, not through I; a word
    only read gets no label). pool: {address: word} of the literal pool: those words make no line of their own, an
    operand that reads one is its literal"""
    pool = pool or {}
    keep = [k for k, a in enumerate(addrs) if a not in pool]
    targets = set()
    for t, a in zip(texts, addrs):
        parts = t.split()
        if parts and parts[0].startswith("J") and "I" not in parts[1:]:
            for m in PREL.finditer(t):
                targets.add((a + int(m.group(1), 8)) & 0xFFFF)
    texts, addrs = [texts[k] for k in keep], [addrs[k] for k in keep]
    n = len(texts)
    INF = (1 << 30, 1 << 30)
    best, how = [INF] * (n + 1), [None] * (n + 1)
    best[n] = (0, 0)
    for i in range(n - 1, -1, -1):
        best[i], how[i] = (best[i + 1][0] + 1, best[i + 1][1] + 1), (1, None)
        for L in range(1, min(table.maxlen, n - i) + 1):
            if addrs[i + L - 1] - addrs[i] != L - 1:
                break
            key, vals = abstract_words(texts[i:i + L], addrs[i:i + L], pool)
            form = table.best(key)
            if form is not None:
                c = (best[i + L][0], best[i + L][1] + 1)
                if c < best[i]:
                    best[i], how[i] = c, (L, (form, vals))
    out, i = [], 0
    while i < n:
        L, fv = how[i]
        line = star_line(pool_text(texts[i], addrs[i], pool)) if fv is None else fill_words(fv[0], fv[1], sym_by_value, CALLED)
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
    image = {}
    for macline, addr, words, _sym in DR.listing_rows(lst):
        first_addr.setdefault(macline, addr)
        for k, w in enumerate(words):
            by_line[macline].append((addr + k, w))
            image[addr + k] = w
    value_of = {}
    for k, ln in enumerate(open(macfile, encoding="latin-1").read().split("\n")):
        m = re.match(r"^\s*([^\s=,]+)=(\*|[0-7]+)", ln)
        if m:
            v = first_addr.get(k + 1) if m.group(2).startswith("*") else int(m.group(2), 8) & 0xFFFF
            if v is not None:
                value_of.setdefault(m.group(1), v)
                # every value: a name the prelude stands in for (NAME=*;0 at the top) is defined again as a label
                value_of.setdefault(("all", m.group(1)), []).append(v)
    by_line["image"] = image
    # the MAC text of the word at each address (literal_holes reads the literal's name in it)
    text = open(macfile, encoding="latin-1").read().split("\n")
    by_line["line_of"] = {ad: text[k - 1] for k, aws in list(by_line.items()) if isinstance(k, int) and 0 < k <= len(text)
                          for ad, _w in aws}
    return by_line, value_of


HOLES = collections.Counter()  # literal pool words filled from the symbol lists: "filled", "left" (no single value)


def outside_literals(perm, wmap, line_of, unit_names):
    """the literal cells of names the unit does not define: read by a P-relative word whose MAC line names the literal
    (I (NAME or (NAME), NAME not a number and not in unit_names. Since round 23 our mac lists such a cell as a word
    (src/mac/src/mac_cmd.c cmd_fill), but in one unit's assembly it holds no linked value (0 or the constant part), so
    frame() takes it out and literal_holes fills it from the symbol lists, as it did when the listing left it out"""
    out = set()
    for a, w in wmap.items():
        _t, info = DR.decode(perm, w)
        if not info or info[0] != "prel":
            continue
        m = re.search(r"\s\(([0-9A-Z]+)" if not info[2] else r"I\s+\(([0-9A-Z]+)", line_of.get(a, ""))
        t = a + info[1]
        if m and t in wmap and not re.fullmatch(r"[0-7]+", m.group(1)) and m.group(1) not in unit_names:
            out.add(t)
    return out


HOLE_WHY = collections.Counter()  # round 17: why a hole read by a P-relative indirect word is filled or not
HOLE_NAMES = collections.Counter()  # the literal names that leave a hole unfilled


def literal_holes(perm, wmap, lo, hi, line_of, name_values):
    """{address: value} for the words of a routine's literal pool our mac leaves out: the literal of a name the unit does
    not define (JMP I (T1BEX, J20 SNDRE; JPL I (GET0, J07 GTRT) has no word in the image, so the routine is no run of
    addresses. On a disk that word holds the linked value. A hole is filled only where a P-relative indirect word of the
    routine reads it, that word's MAC line names the literal (I (NAME), and NAME has exactly one value in the version's
    symbol lists (name_values: name -> set of values). The decompiler then sees only the value"""
    got = collections.defaultdict(set)
    for a, w in wmap.items():
        _t, info = DR.decode(perm, w)
        if not info or info[0] != "prel":
            continue
        # round 18: a direct read of the literal (LDA (NAME: A gets NAME's address) reads the same word, NAME's linked
        # value; filled by the same rule (316 such reads in round 17 were left as holes)
        t = a + info[1]
        if lo <= t <= hi and t not in wmap:
            m = re.search(r"\s\(([0-9A-Z]+)" if not info[2] else r"I\s+\(([0-9A-Z]+)", line_of.get(a, ""))
            vs = name_values.get(m.group(1), set()) if m else set()
            if m and re.fullmatch(r"[0-7]+", m.group(1)):
                # round 21: a literal written as an octal number holds that number (U41 SGMTY (377, (17, (7400: the
                # )FILL pool has no words in our mac's listing because a name in the same pool is not defined)
                vs = {int(m.group(1), 8) & 0o177777}
            if not info[2] and len(vs) != 1:
                # a direct read with no literal name of one value says nothing about the word (a local name the unit
                # does not define, LDA OUT); it does not stop an indirect read from filling it
                HOLE_WHY["read direct, no literal of one value"] += 1
                continue
            got[t] |= vs if len(vs) == 1 else {None, -1}
            HOLE_WHY[("no name in the MAC line" if not m else "name not in the symbol lists" if not vs else
                      "name has %d values" % len(vs) if len(vs) > 1 else "one value") + ("" if not m else "")] += 1
            if m and len(vs) != 1:
                HOLE_NAMES[m.group(1)] += 1
    return {t: next(iter(vs)) for t, vs in got.items() if len(vs) == 1 and None not in vs}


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
    ap.add_argument("--npl", required=True)
    ap.add_argument("--npl-rev", required=True)
    a = ap.parse_args()
    tools = {"mac": a.mac, "npl": a.npl, "npl_rev": a.npl_rev}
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
    unit_names = {u: {k[1] for k in value_of[u] if isinstance(k, tuple)} for u in units}
    name_values ={k: collections.defaultdict(set) for k in syms}
    for k, by_v in syms.items():
        for v, ns in by_v.items():
            for nm in ns:
                name_values[k][nm].add(v)
    DROPPED_MARKS.update(dropped_marks(open(os.path.join(a.symbols, "L07", "LIBRARY-MARKS.SYMB.TXT"),
                                            encoding="latin-1").read()))
    LONG_NAMES.update(mine_long_names(r["src"] for (u2, _n), rs in routines.items() if u2 in train for r in rs))
    CALLED.update(mine_called_names(r["src"] for (u2, _n), rs in routines.items() if u2 in train for r in rs))
    disp_names = mine_disp_names({u: [r for (u2, _n), rs in routines.items() if u2 == u for r in rs] for u in train},
                                 value_of)
    # round 16: the names of one training routine that covers all of a routine's B offsets (family_names); measured
    # against the unique names alone on the held-out units: 170 lines named in 37 routines against 32 in 17, all proved
    disp_names["__fam__"] = mine_routine_fields({k: rs for k, rs in routines.items() if k[0] in train}, value_of)

    def rec_words(u, r):
        return [aw for k in r.get("macl", []) for aw in words_of[u].get(k, [])]

    def frame(u, recs):
        """a routine's words in address order, their decoded texts and addresses, {address: word} from its lowest to its
        highest address (gaps from the unit's image, as a disk has them), and its entries [(address, name)]: the SUBR's
        names (on a disk: the symbol lists' names at those addresses), five characters"""
        allw = sorted({aw for r in recs for aw in rec_words(u, r)})
        img = words_of[u]["image"]
        addrs = [ad for ad, _w in allw]
        wmap = {ad: img[ad] for ad in range(addrs[0], addrs[-1] + 1) if ad in img} if addrs else {}
        # round 23: the cells of outside names are holes again (outside_literals), so literal_holes fills them
        for t in outside_literals(perm, wmap, words_of[u]["line_of"], unit_names[u]):
            del wmap[t]
        if addrs and len(wmap) != addrs[-1] - addrs[0] + 1:
            fill = literal_holes(perm, wmap, addrs[0], addrs[-1], words_of[u]["line_of"], name_values[u[0]])
            HOLES["filled"] += len(fill)
            wmap.update(fill)
            HOLES["left"] += addrs[-1] - addrs[0] + 1 - len(wmap)
        subr = next((norm(r["src"]) for r in recs if norm(r["src"]).startswith("SUBR ")), "")
        enames = [x.strip()[:5] for x in subr[5:].split(";")[0].split(",") if x.strip()]
        entries = []
        for nm in enames:
            inside = [v for v in value_of[u].get(("all", nm), []) if v in wmap]
            if inside:
                entries.append((inside[-1], nm))
        return allw, [DR.decode(perm, w)[0] for _a, w in allw], addrs, wmap, entries

    # round 18: the fields each training routine reads through B, keyed by the value B was loaded from (b_uses).
    # frame() counts literal holes; this pass is not counted twice
    holes0 = collections.Counter(HOLES)
    for (u, _), recs in routines.items():
        if u not in train:
            continue
        _allw, _t, _ad, wmap, entries = frame(u, recs)
        if not wmap or not entries:
            continue
        lo, hi = min(wmap), max(wmap)
        kinds = code_kinds(perm, [wmap.get(x, 0) for x in range(lo, hi + 1)], lo, hi, [ad for ad, _n in entries],
                           other={x for x in range(lo, hi + 1) if x not in wmap})
        names_at = {}
        for r in recs:
            toks = set(re.findall(r"[0-9A-Z]+", r["src"].split("%")[0]))
            for k, ml in zip(r.get("macl", []), r.get("mac", [])):
                mm = re.search(r",[BX]\s+([0-9A-Z]+)\b", ml)
                if not mm or (",X" in ml and ",B" in ml):
                    continue
                full = {t for t in toks if t == mm.group(1) or (len(mm.group(1)) == 5 and t.startswith(mm.group(1)))}
                if len(full) == 1:
                    for ad, _w in words_of[u].get(k, []):
                        names_at[ad] = next(iter(full))
        got = bkey_fields(b_uses(lambda w: DR.decode(perm, w), wmap, {x for x, kk in kinds.items() if kk == "code"},
                                 set(literal_pool(perm, wmap, [ad for ad, _n in entries]))), names_at)
        for key, c in got.items():
            BKEY_TABLE.setdefault(key, collections.Counter()).update(c)
    HOLES.clear()
    HOLES.update(holes0)
    BKEY_STATS["keys"] = len(BKEY_TABLE)
    BKEY_STATS["keys with one name"] = sum(1 for c in BKEY_TABLE.values() if len(c) == 1)
    table = WTable()
    for (u, _), recs in routines.items():
        if u not in train:
            continue
        _allw, _t, _ad, wmap, entries = frame(u, recs)
        # the table path (training and held-out) keeps the round 16 code walk: one JMP after a call (chain=False).
        # Measured in round 17: the walk past CALL X; GO E1; GO E2 in the table's literal pools changed its keys and made
        # its guesses worse (J names hidden 34.4 % -> 32.9 %, J20); the grammar path uses it, where every routine is proved
        pool = literal_pool(perm, wmap, [ad for ad, _n in entries], chain=False)
        for r in recs:
            s = norm(r["src"])
            aw = rec_words(u, r)
            if s and aw:
                table.add([DR.decode(perm, w)[0] for _a, w in aw], [ad for ad, _w in aw], s, value_of[u], pool)
    # round 22: each held-out unit's routine entries {address: name}, for calls between its routines (made_call_names).
    # Only a name in the version's symbol lists: on a disk the name at that address comes from those lists
    unit_entries = collections.defaultdict(dict)
    holes_e = collections.Counter(HOLES)
    for (u, _rn), recs in routines.items():
        if u in train:
            continue
        for ad, nm in frame(u, recs)[4]:
            if name_values[u[0]].get(nm):
                unit_entries[u].setdefault(ad, nm)
    HOLES.clear()
    HOLES.update(holes_e)
    per_unit = collections.OrderedDict()
    stars = collections.Counter()
    refusals = collections.Counter()
    refused_by_routine = []  # [unit, routine, reason, address range, words]: why the grammar path did not take it
    sides = collections.defaultdict(list)
    for (u, rn), recs in routines.items():
        if u in train:
            continue
        allw, texts, addrs, wmap, entries = frame(u, recs)
        why_nw = None
        if routine_class(wmap, entries) == "no words":
            # a routine that makes no word (SUBR X; RBUS, or only DISP/SYMBOL lines): nothing on a disk to decompile.
            # Counted by name ("no words"), left out of the scores; one with words and no entry stays a miss
            # a source with code that made no words (J08 PANEL, J11 PRTDR) is a fault in how the corpus is assembled,
            # not an empty routine: named apart so it is not hidden
            # round 17: a library-mark line ("CAMA) and a label line (CATES=*) make no word either (U43 CATES is labels
            # and marks only; it was named "the source has code")
            code = any(m.strip() and not m.startswith(")") and not m.startswith('"') and
                       not re.match(r"^\s*[^\s=]+=[^*]*$", m) and not re.match(r"^\s*[^\s=]+=\*$", m)
                       for r in recs for m in r.get("mac", []))
            sect = None
            if code:
                # the first of the routine's MAC lines that a library section leaves out (U43 CATES: its EXIT is
                # inside "CAMA .. ", its label line before it is not)
                with open(os.path.join(a.units_mac, u + ".mac"), encoding="latin-1") as f_mac:
                    mlines = f_mac.read().split("\n")
                for k in sorted(k for r in recs for k in r.get("macl", [])):
                    sect = mark_section(mlines, k, set(marks[u[0]]))
                    if sect is not None:
                        break
            if sect is not None:
                dropped = [t for t in re.findall(r"[0-9A-Z]+", sect) if t in DROPPED_MARKS]
                if dropped:
                    why_nw = "no words: library section \"%s left out, but mark %s is in the marks file and " \
                             "kernel-match.py parse_marks drops it (scored as missed)" % (sect, ",".join(dropped))
                else:
                    why_nw = "no words: library section \"%s, which the version's marks leave out (not scored)" % sect
                    per_unit.setdefault(u, collections.Counter())["no_words"] += 1
                    refusals[why_nw[:60]] += 1
                    refused_by_routine.append([u, rn, why_nw, "", 0])
                    continue
            if not code:
                per_unit.setdefault(u, collections.Counter())["no_words"] += 1
                refusals["no words (SUBR .. RBUS only, not scored)"] += 1
                refused_by_routine.append([u, rn, "no words (SUBR .. RBUS only, not scored)", "", 0])
                continue
        got, why = (None, (why_nw or "no words, the source has code (scored as missed)") if not wmap else
                    "no entry address") \
            if not entries else rev_routine(
            perm, tools, wmap, entries, {v: set(n) for v, n in syms[u[0]].items()},
            {nm: {v} for v, ns in syms[u[0]].items() for nm in ns}, os.path.join(a.work, "r"), disp_names, unit_entries[u])
        # every routine's MAC text and npl-rev text kept under WORK/keep/<unit>-<routine>.* to read a refusal
        keep = os.path.join(a.work, "keep")
        os.makedirs(keep, exist_ok=True)
        for ext in ("mac", "npl"):
            src_f = os.path.join(a.work, "r", "w." + ext)
            if entries and os.path.exists(src_f):
                with open(src_f, encoding="latin-1") as f_in, open(os.path.join(keep, "%s-%s.%s" % (u, rn, ext)), "w",
                                                                  encoding="latin-1", newline="\n") as f_out:
                    f_out.write(f_in.read())
                os.remove(src_f)
        if got:
            gen = [g for g in routine_body(*got)]
            pu_path = "grammar"
        else:
            gen = decompile_words(table, texts, addrs, syms[u[0]],
                                  literal_pool(perm, wmap, [ad for ad, _n in entries], chain=False))
            pu_path = "table"
            refusals[re.sub(r"[0-7]{6}", "N", why)[:90]] += 1
            refused_by_routine.append([u, rn, why, "%o-%o" % (addrs[0], addrs[-1]) if addrs else "", len(wmap)])
        src = [norm(r["src"]) for r in recs if norm(r["src"])]
        src_w = [norm(r["src"]) for r in recs if norm(r["src"]) and rec_words(u, r)]
        gl = [g for _a, g in gen]
        s = score(src, gl)
        if DUMP:
            # DC_DUMP=FILE: one record per scored routine (source and output lines, which path), to sort what differs
            with open(DUMP, "a", encoding="latin-1") as f_d:
                f_d.write(json.dumps({"unit": u, "routine": rn, "path": pu_path, "src": src, "gen": gl}) + "\n")
        sm = score([mask_names(x) for x in src], [mask_names(x) for x in gl])
        pu = per_unit.setdefault(u, collections.Counter())
        pu.update(s)
        pu["routines"] += 1
        pu[pu_path] += 1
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
        # the real source lines in source order; one that makes no word (FI, a label alone, SYMBOL, a declaration) stands
        # on a row with no address just above the next line that makes words (side_rows; round 17). Round 14 printed
        # them all at the top of the routine; rounds 15-16 put them on the next word's own row, so "SUBR CLRBMAP" sat
        # beside 000035 056025. The scores do not use this pairing: score() compares the two line lists in order.
        nowords = []
        placed = []
        for r in recs:
            aw = rec_words(u, r)
            if norm(r["src"]):
                placed.append((min(ad for ad, _w in aw) if aw else None, norm(r["src"])))
                if not aw:
                    nowords.append(norm(r["src"]))
        own_gen = [g for g in routine_body(*got, fill=False)] if got else gen
        sides[u].append("=== %s  (source lines with no words: %d)" % (rn, len(nowords)))
        sides[u].extend(side_rows(addrs, word_at, placed, own_gen))
    os.makedirs(a.outdir, exist_ok=True)
    rows = []
    for u, c in per_unit.items():
        rows.append({"unit": u, "routines": c["routines"], "lines": c["lines"], "lines_words": c["lines_words"],
                     "lines_same": c["lines_same"], "stmts": c["stmts"], "stmts_same": c["stmts_same"],
                     "gen_stmts": c["gen_stmts"], "star": c["star"], "src_star": c["src_star"],
                     "lines_same_masked": c["lines_same_masked"], "stmts_same_masked": c["stmts_same_masked"],
                     "by_grammar": c["grammar"], "by_table": c["table"], "no_words": c["no_words"]})
        with open(os.path.join(a.outdir, u + ".side.txt"), "w") as f:
            f.write("address word    the real source (no comments, one blank)          | decompiled from the words\n")
            f.write("\n".join(sides[u]) + "\n")
    top = []
    for k, c in sorted(table.t.items(), key=lambda kv: -sum(kv[1].values()))[:300]:
        top.append({"words": list(k), "forms": [[f, n] for f, n in c.most_common(5)], "total": sum(c.values())})
    json.dump({"input": "words only (assembled by our mac) + the version's symbol lists", "train": train,
               "held_out": sorted(hold), "disp_names_mined": len([k for k in disp_names if k != "__fam__"]), "disp_names_used": dict(DISP_STATS), "disp_mode": DISP_MODE, "layout": dict(LAYOUT_STATS), "layout_forms": sorted(LAYOUT), "b_load_keys": dict(BKEY_STATS), "literal_holes": dict(HOLES), "literal_hole_reads": dict(HOLE_WHY), "literal_hole_names": HOLE_NAMES.most_common(40), "per_unit": rows, "keys": len(table.t), "star_kinds": stars.most_common(40), "grammar_refused": refusals.most_common(40),
               "grammar_refused_routines": refused_by_routine,
               "table_top": top}, open(os.path.join(a.outdir, "result.json"), "w"), indent=1)
    for r in rows:
        print("%s %d lines %d/%d (with words %d) stmts %d/%d star %d/%d src star %d | masked lines %d stmts %d" % (
            r["unit"], r["routines"], r["lines_same"], r["lines"], r["lines_words"], r["stmts_same"], r["stmts"],
            r["star"], r["gen_stmts"], r["src_star"], r["lines_same_masked"], r["stmts_same_masked"]))
    print("star kinds", stars.most_common(25))
    print("grammar path refused:", refusals.most_common(20))



# ---------------------------------------------------------------------------------------------
# The compiler's own grammar: words -> MAC text (disk-reverse.py words_to_mac) -> npl-rev --words (nplrev.c: IF/ELSE/
# DO/WHILE from the jump shapes, chains, register forms) -> our npl -> our mac -> every word compared. The table is used
# only when this path refuses.
# ---------------------------------------------------------------------------------------------

def code_kinds(perm, words, lo, hi, starts, other=None, chain=True, pac_rule=True):
    """code: the words reached from the entry (disk-reverse.py flow); every other word is data. A pool word read only as
    an operand is not reached, so it stays data and words_to_mac writes it as a literal.
    The skip return: a call (JPL) followed by a jump is CALL x; GO err, and the routine called returns to the word
    after the jump on success, so that word is reached too (our npl: "CALL X; GO E" is JPL I (X, JMP E; the code after
    it was data before this, J17 NN310 72 words, U42 SNDRE 59). other: addresses that are not this routine's."""
    other = other or set()
    starts = list(starts)
    pool_after_call = set()
    while True:
        kinds0 = {s: "code" for s in starts}
        kinds0.update({a: "other" for a in other | pool_after_call})
        # the table path (pac_rule False) keeps the round 17 flow: a register jump into P falls through there
        reached = DR.flow(perm, words, lo, hi, kinds0) if pac_rule else DR.flow(perm, words, lo, hi, kinds0, False)
        # round 18: the word after a call that is also read through I by the routine's code, and that no jump goes to,
        # is the literal pool, not code: the routine called does not return there (J06 TSTOW "L=:D; CALL ERRFATAL" as
        # its last line, then the literal of ERRFATAL; it printed *JPL I L1 and *STZ *-163). Grammar path only
        # (pac_rule): in the table path's literal pools it changed the table's keys (J06 CTOBA, U44 DIALO worse)
        ind_reads, jump_to = set(), set()
        for a in reached:
            _t, info = DR.decode(perm, words[a - lo])
            if info:
                tg = (a + info[1]) & 0xFFFF
                (ind_reads if info[2] else jump_to if info[3] in ("JMP", "JPL") or info[3] in perm.jump8.values()
                 else set()).add(tg)
        pac = {x for x in reached if pac_rule and x - 1 in reached and x in ind_reads and x not in jump_to and x not in starts
               and DR.decode(perm, words[x - 1 - lo])[0].split(" ")[0] == "JPL"} - pool_after_call
        if pac:
            pool_after_call |= pac
            continue
        more = []
        for a in sorted(reached):
            t, _info = DR.decode(perm, words[a - lo])
            if t.split(" ")[0] != "JPL" or a + 1 not in reached:
                continue
            # round 17: one or more JMP words after the call (CALL X; GO E1; GO E2, J20 BM8OU "CALL BDTCH; GO OKRET;
            # GO LASBY"): the word after the last of them is reached
            k = a + 1
            while k <= hi and k in reached and DR.decode(perm, words[k - lo])[0].split(" ")[0] == "JMP" and \
                    (chain or k == a + 1):
                k += 1
            # round 20: not a word the routine reads through I: that is a literal (U43 DDRIV "CALL ID13; GO DDRIVER"
            # and then its literal pool, which became code)
            if k > a + 1 and k <= hi and k not in reached and k not in other and not (pac_rule and k in ind_reads):
                more.append(k)
        if not more:
            break
        starts += more
    return {a: ("other" if a in other else "code" if a in reached else "data") for a in range(lo, hi + 1)}


def made_call_names(perm, wmap, pool, vnames, called=frozenset(), unit_entries=None):
    """{value: {made name}} for the routines called through a pool word whose value has not exactly one name in the symbol lists:
    CALL needs a name (our npl: CALL X is JPL I (X), so the value gets R<octal value> (five characters at most), an
    outside definition that adds no word. Only for a value that is read by JPL I / JMP I alone, never as data.
    Round 22: a value that is the entry of another routine of the same image (unit_entries {address: name}; on a disk the
    symbol lists' name at that address, in the corpus the unit's SUBR name, kept only when it is in the version's lists)
    gets that name before a training call name or R<value> (U42 BDTOU "CALL SNDBUF": JPL I to 132, SNDBUF's entry)."""
    calls, data = set(), set()
    for a, w in wmap.items():
        if a in pool:
            continue
        _t, info = DR.decode(perm, w)
        if not info:
            continue
        _k, d, ind, mn = info
        t = (a + d) & 0xFFFF
        if t in pool:
            (calls if ind and mn in ("JPL", "JMP") else data).add(pool[t])
    out = {}
    for v in calls - data:
        if len(vnames.get(v, ())) == 1:
            continue
        # round 17: several names, one of them a routine the training units call (GET0 among VDCSE, 7WHO, ER237)
        c = call_name(vnames.get(v, ()), called) if vnames.get(v) else None
        if unit_entries and v in unit_entries:
            out[v] = {unit_entries[v]}
        elif c:
            out[v] = {c}
        elif len("R%o" % v) <= 5:
            out[v] = {"R%o" % v}
    return out


def made_data_names(perm, wmap, pool, vnames):
    """{value: {made name}} for the variables read or written through a pool word (an MRI with I, not JPL/JMP) whose
    value has not exactly one name in the symbol lists. Our npl writes a global scalar, declared outside the SUBR, as
    "<mn> I (<name>" (OPND_FORM, npl.c:4078), so the value gets G<octal value>: an outside variable whose made name has
    that one value (rev_routine adds it to the names the proof checks). J06 MLVULOC: LDA I (6 is MLVSAV, a variable at
    the unit's own address 6. Only a value no call, jump or direct read uses, and at most five characters (a MAC
    name)."""
    calls, data = set(), set()
    for a, w in wmap.items():
        if a in pool:
            continue
        _t, info = DR.decode(perm, w)
        if not info:
            continue
        _k, d, ind, mn = info
        t = (a + d) & 0xFFFF
        if t in pool:
            (data if ind and mn not in ("JPL", "JMP") else calls).add(pool[t])
    return {v: {"G%o" % v} for v in data - calls if len(vnames.get(v, ())) != 1 and len("G%o" % v) <= 5}


REACH_CODE = os.environ.get("DC_REACH_CODE", "1") == "1"  # round 19: words_to_mac takes code_kinds' code
MADE_DATA = os.environ.get("DC_MADE_DATA", "1") == "1"  # round 19: made_data_names on (measured on the page)
DISP_STATS = collections.Counter()  # made DISP names replaced by mined ones: "named" (lines), "proved", "fell back"
LAYOUT_STATS = collections.Counter()  # round 20: texts proved in the source layout ("proved") or not ("fell back")
BKEY_STATS = collections.Counter()  # round 18: size of BKEY_TABLE
BKEY_TABLE = {}  # round 18: {(key, offset): Counter(name)} from the training routines (b_uses, bkey_fields)
DISP_MODE = os.environ.get("DC_DISP_MODE", "fam")  # how DISP names are chosen (rev_routine); measured in round 18


def mine_disp_names(recs_by_unit, value_of):
    """{(base "B" or "X", 16-bit offset): name}: the DISP field names the training units use through B and X. A MAC
    operand ",B NAME" or ",X NAME" of a source line's words gives the offset (NAME's one value in that unit's listing)
    and the name as the source writes it (the source token NAME is the first five characters of). Kept only where
    exactly one name was seen for the base and offset"""
    seen = collections.defaultdict(collections.Counter)
    for u, recs in recs_by_unit.items():
        for r in recs:
            toks = set(re.findall(r"[0-9A-Z]+", r["src"].split("%")[0]))
            for ml in r.get("mac", []):
                for base, nm in re.findall(r",([BX])\s+([0-9A-Z]+)\b", ml):
                    vs = set(value_of[u].get(("all", nm), []))
                    full = {t for t in toks if t == nm or (len(nm) == 5 and t.startswith(nm))}
                    if len(vs) == 1 and len(full) == 1:
                        seen[(base, vs.pop())][full.pop()] += 1
    return {k: next(iter(c)) for k, c in seen.items() if len(c) == 1}


def mine_routine_fields(recs_by_routine, value_of):
    """[{offset: name}]: per training routine, the B-relative DISP fields it uses (as mine_disp_names reads them: the
    name's one value in its unit's listing, the source token). A routine family works on one datafield kind, so one
    routine's names may cover all of another's B offsets at once"""
    out = []
    for (u, _rn), recs in recs_by_routine.items():
        got = mine_disp_names({u: recs}, value_of)
        f = {v: nm for (base, v), nm in got.items() if base == "B"}
        if f:
            out.append(f)
    return out


def family_names(offsets, fams):
    """{("B", offset): name} when every training routine whose B fields cover all of offsets gives the same names,
    and there is at least one; else {} (round 16: one datafield kind per routine, named nothing where not unique)"""
    offsets = sorted(set(offsets))
    cands = {tuple(f[o] for o in offsets) for f in fams if offsets and all(o in f for o in offsets)}
    if len(cands) != 1:
        return {}
    return {("B", o): nm for o, nm in zip(offsets, cands.pop())}


LOAD_REG = {"LDA": "A", "LDX": "X", "LDT": "T"}


def b_uses(dec, wmap, code, pool=frozenset()):
    """round 18: [(address, key, offset)] for every word of code that reads or writes a field through B alone (n,B), with
    key the value B was loaded from, read from the words before it in address order:
      ("G", w)        B came from a global: LDA I (G then COPY SA DB (w: the pool word, the global's address);
      ("V", w)        B came from a literal: LDA (4530 then COPY SA DB (XSGRT=:B);
      ("F", k, off)   B came from a field of the datafield of key k: LDT ,B DEDFA then SWAP SB DT;
      None            not known: the entry's B (set by the caller), a register loaded some other way, or after a jump
                      target (paths join there).
    dec(word) -> (MAC text, info) is disk-reverse.py's decode; code is the set of addresses that are code; pool the
    literal pool's addresses. A call (JPL) forgets A, D, T, X; B is kept (GUESS, NOT VALIDATED: the training sources
    write B=:SAVB around calls where it matters; this is only a key, names are checked by the score)."""
    regs, bkey, out = {}, None, []
    targets = set()
    for a in sorted(code):
        t, info = dec(wmap[a])
        if info and info[3].startswith("J") and not info[2]:
            targets.add((a + info[1]) & 0xFFFF)
    for a in sorted(code):
        if a in targets:
            regs, bkey = {}, None
        t, info = dec(wmap[a])
        toks = t.split()
        mn = toks[0]
        m = re.match(r"^(\w+)(?: I)? (-?[0-7]*),B$", t)
        mx = re.match(r"^(\w+)(?: I)? (-?[0-7]*),X$", t)
        if m:
            out.append((a, "B", bkey, int(m.group(2) or "0", 8) & 0xFFFF))
        if mx:
            out.append((a, "X", regs.get("X"), int(mx.group(2) or "0", 8) & 0xFFFF))
        if mn in LOAD_REG:
            r, key = LOAD_REG[mn], None
            if info and info[0] == "prel":
                tg = (a + info[1]) & 0xFFFF
                if tg in wmap and info[2]:
                    key = ("G", wmap[tg])
                elif tg in wmap and tg in pool:
                    key = ("V", wmap[tg])
            elif m and " I " not in t:
                key = ("F", bkey, int(m.group(2) or "0", 8) & 0xFFFF)
            elif mx and " I " not in t:
                key = ("FX", regs.get("X"), int(mx.group(2) or "0", 8) & 0xFFFF)
            regs[r] = key
            continue
        if mn in ("COPY", "SWAP") and len(toks) == 3 and toks[1][0] == "S" and toks[2][0] == "D":
            s, d = toks[1][1:], toks[2][1:]
            if mn == "SWAP":
                vs, vd = (bkey if s == "B" else regs.get(s)), (bkey if d == "B" else regs.get(d))
                for r, v in ((s, vd), (d, vs)):
                    if r == "B":
                        bkey = v
                    else:
                        regs[r] = v
            elif d == "B":
                bkey = regs.get(s)
            else:
                regs[d] = bkey if s == "B" else regs.get(s)
            continue
        if mn == "JPL":
            regs = {}
            continue
        for tk in toks[1:]:
            if re.match(r"^D[A-Z]$", tk):
                if tk[1] == "B":
                    bkey = None
                else:
                    regs.pop(tk[1], None)
        if mn in ("LDD", "LDF"):
            regs.pop("A", None)
            regs.pop("D", None)
            regs.pop("T", None)
    return out


def bkey_fields(uses, names_at):
    """{(key, offset): Counter(name)} from one training routine's b_uses and {address: the source's name of the field
    the word at that address reads through B}; uses with no key are left out"""
    got = collections.defaultdict(collections.Counter)
    for a, base, key, off in uses:
        if key is not None and a in names_at:
            got[(base, key, off)][names_at[a]] += 1
    return got


def bkey_names(uses, table):
    """{("B", offset): name} for a held-out routine: an offset is named when it has a key at every one of its uses and
    every such (key, offset) has exactly one name in the training table, the same for all (named nothing that is not
    unique)"""
    by_off = collections.defaultdict(set)
    for _a, base, key, off in uses:
        by_off[(base, off)].add(key)
    out = {}
    for (base, off), keys in by_off.items():
        if None in keys:
            continue
        cands = set()
        for k in keys:
            c = table.get((base, k, off))
            if not c or len(c) != 1:
                cands = None
                break
            cands |= set(c)
        if cands and len(cands) == 1:
            out[(base, off)] = cands.pop()
    return out


def bare_disp_offsets(text):
    """the offsets of the made DISP names npl-rev's text uses bare (through B)"""
    body = [ln for ln in text.split("\n") if not ln.startswith("DISP ")]
    out = []
    for v, made in re.findall(r"^DISP ([0-7]+); INTEGER (DM?[0-7]+); PSID$", text, re.M):
        if any(re.search(r"(?<![\w.])%s\b" % made, ln) for ln in body):
            out.append(int(v, 8) & 0xFFFF)
    return out


def name_disps(text, names):
    """npl-rev's text with each made DISP name (DISP v; INTEGER D<n>; PSID in the head) replaced by the mined name of
    its offset, where every base it is used with (bare: B, X.name: X) gives the same one name and that name is not in
    the text already. -> (text, lines changed outside the head)"""
    out = text
    for v, made in re.findall(r"^DISP ([0-7]+); INTEGER (DM?[0-7]+); PSID$", text, re.M):
        v = int(v, 8) & 0xFFFF
        body = [ln for ln in out.split("\n") if not ln.startswith("DISP ")]
        cand = set()
        if any(re.search(r"(?<![\w.])%s\b" % made, ln) for ln in body):
            cand.add(names.get(("B", v)))
        if any(re.search(r"\bX\.%s\b" % made, ln) for ln in body):
            cand.add(names.get(("X", v)))
        if len(cand) != 1 or None in cand:
            continue
        nm = cand.pop()
        if re.search(r"(?<![\w])%s\b" % re.escape(nm), out):
            continue
        out = re.sub(r"\b%s\b" % made, nm, out)
    changed = sum(1 for a, b in zip(text.split("\n"), out.split("\n")) if a != b and not a.startswith("DISP "))
    return out, changed


def rev_routine(perm, tools, wmap, entries, vnames, syms, work, disp_names=None, unit_entries=None):
    """one routine's words {address: word} and its entries [(address, name)], the first the SUBR's own -> ((NPL text,
    NPL line -> address), None) proved word-equal, or (None, reason)"""
    lo, hi = min(wmap), max(wmap)
    if hi - lo + 1 != len(wmap):
        return None, "the routine's words are not one run"
    words = [wmap[a] for a in range(lo, hi + 1)]
    start, entry = entries[0]
    labels = {}
    for ad, nm in entries[1:]:
        labels.setdefault(ad, []).append(nm)
    kinds = code_kinds(perm, words, lo, hi, [ad for ad, _n in entries])
    # a routine called through a pool word with no name in the symbol lists: a made name, so the call is CALL R<value>
    made = made_call_names(perm, {a: w for a, w in wmap.items() if kinds.get(a) == "code"},
                           literal_pool(perm, wmap, [ad for ad, _n in entries]), vnames, CALLED,
                           unit_entries if UNIT_ENTRIES else None)
    if made:
        vnames = dict(vnames)
        vnames.update(made)
    # round 19: a variable read through a literal with no single name gets G<value> (made_data_names); the proof takes
    # the made name's one value as it takes a symbol-list name's
    made_d = made_data_names(perm, {a: w for a, w in wmap.items() if kinds.get(a) == "code"},
                             literal_pool(perm, wmap, [ad for ad, _n in entries]), vnames) if MADE_DATA else {}
    if made_d:
        vnames = dict(vnames)
        vnames.update(made_d)
        syms = dict(syms)
        syms.update({next(iter(ns)): {v} for v, ns in made_d.items()})
    os.makedirs(work, exist_ok=True)
    why = "words to MAC"
    for use_pool in (True, False):
        text, nout, info = DR.words_to_mac(perm, words, lo, hi, start, kinds, labels, vnames, [entry], use_pool,
                                           reach_only_code=REACH_CODE)
        if text is None:
            why = "words to MAC: " + info
            continue
        org = lo - len(info["globals"])
        res = DR.assemble(tools["mac"], text.replace(chr(12), ""), work, "words", org)
        if res is None:
            why = "words to MAC: no image"
            continue
        cmp = DR.compare_words(res, info["globals"], wmap, lo, len(words), syms, kinds)
        if not cmp["equal"]:
            why = "words to MAC: other words (%s)" % cmp["reason"]
            continue
        why = None
        break
    if why:
        return None, why
    macf, nplf = os.path.join(work, "w.mac"), os.path.join(work, "w.npl")
    with open(macf, "w", encoding="latin-1", newline="\n") as f:
        f.write(text)
    rv = subprocess.run([tools["npl_rev"], "--words", "--outside", str(nout), "--names",
                         ",".join([entry] + [n for _a, n in entries[1:]]), macf, nplf],
                        stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if rv.returncode != 0:
        return None, "npl-rev: " + rv.stderr.decode("latin-1").strip().split("\n")[0].replace("npl-rev: refused, ", "")
    plain = open(nplf, encoding="latin-1").read()
    names = dict(disp_names or {})
    fams = names.pop("__fam__", None)
    fam = family_names(bare_disp_offsets(plain), fams) if fams is not None else {}
    # round 18: the datafield B points to, from the words that load B (b_uses), named from the training routines'
    # (key, offset) fields (bkey_names). DISP_MODE: "fam" the round 16 family names alone, "bload" the B-load names
    # alone, "agree" only where both give the same name, "union" both, an offset where they differ named by neither
    bl = {}
    if BKEY_TABLE and DISP_MODE != "fam":
        code = {a for a, k in kinds.items() if k == "code"}
        bl = bkey_names(b_uses(lambda w: DR.decode(perm, w), wmap, code,
                               set(literal_pool(perm, wmap, [ad for ad, _n in entries]))), BKEY_TABLE)
    if DISP_MODE == "bload":
        fam = {}
    elif DISP_MODE == "agree":
        fam = {k: v for k, v in fam.items() if bl.get(k) == v}
        bl = {}
    elif DISP_MODE == "union":
        both = dict(fam)
        for k, v in bl.items():
            if k in both and both[k] != v:
                del both[k]
            elif k not in fam:
                both[k] = v
        fam, bl = both, {}
    if fam:
        DISP_STATS["family routines"] += 1
        names.update(fam)
    if bl:
        DISP_STATS["B-load routines"] += 1
        names.update(bl)
    named, nch = name_disps(plain, names)
    # the text with mined DISP names first; its proof failing, the text with the made names
    for npl_text in ([named, plain] if named != plain else [plain]):
        # round 20: the source layout first (layout); its proof failing, npl-rev's own lines
        laid = layout(npl_text)
        if laid != npl_text:
            got = prove(tools, work, laid, org, info, wmap, lo, words, syms, kinds, hi)
            if got[0] is not None:
                LAYOUT_STATS["proved"] += 1
                if npl_text is named and named != plain:
                    DISP_STATS["named"] += nch
                    DISP_STATS["proved"] += 1
                return got
            LAYOUT_STATS["fell back"] += 1
        got = prove(tools, work, npl_text, org, info, wmap, lo, words, syms, kinds, hi)
        if got[0] is not None:
            if npl_text is named and named != plain:
                DISP_STATS["named"] += nch
                DISP_STATS["proved"] += 1
            return got
        if npl_text is named and named != plain:
            DISP_STATS["fell back"] += 1
    return got


UNIT_ENTRIES = os.environ.get("DC_UNIT_ENTRIES", "1") == "1"  # round 22: calls named by the same unit's entries
DUMP = os.environ.get("DC_DUMP", "")  # round 21: a file to write every scored routine to (analysis only)
LAYOUT = set(x for x in os.environ.get("DC_LAYOUT", "if1,int0,aload,rstore,long,split,xload").split(",") if x)  # round 20: "label" is a switch only (it lost 6 equal statements on U41-U45: made labels are not the source names)
REGS = {"A", "B", "D", "L", "P", "T", "X", "AD", "TAD", "K", "Z", "Q", "O", "C", "M", "S"}
# A:=NAME at the start of a statement, after THEN / ELSE, or as the start of a condition; NAME not a number, not quoted,
# not a chain from a register (X.D7); the round 21 "aload" layout
ALOAD = re.compile(r"(^|\bTHEN |\bELSE |\bIF |\bAND |\bOR |\bWHILE )A:=([0-9]*[A-Z][0-9A-Z]*)(?![0-9A-Z.(])")
# A:=X.F or A:=B.F at the start of a statement or a condition, not indexed; the round 22 "xload" layout
XLOAD = re.compile(r"(^|\bTHEN |\bELSE |\bIF |\bAND |\bOR |\bWHILE )A:=([BX]\.[0-9A-Z\"]+)(?![0-9A-Z.(\"])")
# R1:=R2 as a whole statement (two 16-bit registers); the round 21 "rstore" layout
RCOPY = re.compile(r"(^|\bTHEN |\bELSE )([ABDLPTX]):=([ABDLPTX])(?=$| FI\b| ELSE\b)")
# a * line that is one instruction: not a number (data), not )FILL or another MAC command, not a quoted text
STARINS = re.compile(r"^\*(?![0-7]+$)(?![)\"])[A-Z]")
# mnemonics our npl's code generator writes (the inventory on the measurements page): a * line with one of them is a
# word npl-rev could not read as NPL yet, and the sources write NPL there, so it is not joined into a run of
# machine-only * lines (measured round 21: joining them lost 17 equal statements on the J units)
NPL_WRITES = {"LDA", "STA", "ADD", "SUB", "AND", "ORA", "MPY", "MIN", "JMP", "JPL", "STZ", "LDX", "STX", "LDT", "STT",
              "LDD", "STD", "LDF", "STF", "FAD", "FSB", "FMU", "FDV", "SKP", "JAZ", "JAF", "JAP", "JAN", "JXZ", "JXN",
              "JNC", "SAA", "SAX", "SAT", "SAB", "AAA", "AAX", "AAT", "AAB", "COPY", "RADD", "RSUB", "RAND", "RORA",
              "SWAP", "REXO", "SHA", "SHT", "SHD", "SAD", "BSET", "BSKP", "EXIT"}


def star_joinable(x):
    """a * line that is one machine-only instruction (round 21 "star4")"""
    return bool(STARINS.match(x)) and x[1:].split()[0] not in NPL_WRITES
NOJOIN = re.compile(r"^(SUBR|RBUS|INTEGER|DOUBLE|TRIPLE|REAL|BYTES|DISP|PSID|FI|ELSE|OD|DO|WHILE)\b|^[0-9A-Z]+:")


CHAIN_REGS = {"A", "B", "D", "L", "T", "X"}
SPLIT_SKIP = re.compile(r"^(IF|WHILE|DO|OD|FI|ELSE|GO|CALL|EXIT|SUBR|RBUS|INTEGER|DOUBLE|TRIPLE|REAL|BYTES|DISP|PSID|"
                        r"MIN|SYMBOL)\b|^[0-9A-Z]+:(?!=)|;|\bTHEN\b|:=:")


def split_stores(x):
    """round 22 "split": a statement whose chain stores A into memory and then loads A again (=:V:=E) written as two
    statements, the second A:=E. The chain's register: the one the statement starts with (R:= or R=:), else A, changed
    by every store into a register (=:R); only where it is A at the store (the counted case). Not inside brackets or
    quotes; not a line with ;, IF, a label or a * line. The words are the same (STA V, then the load); proved again"""
    if not x or x.startswith("*") or SPLIT_SKIP.search(x):
        return [x]
    m0 = re.match(r"^([ABDLTX])(:=|=:)", x)
    reg = m0.group(1) if m0 else "A"
    depth, q, i = 0, False, 0
    while i < len(x):
        ch = x[i]
        if ch == '"':
            q = not q
        elif not q and ch == "(":
            depth += 1
        elif not q and ch == ")":
            depth -= 1
        elif not q and depth == 0 and x.startswith("=:", i):
            m = re.match(r"=:([0-9A-Z]+(?:\.[0-9A-Z]+)*|\"[^\"]*\")(:=)?", x[i:])
            if m:
                tgt = m.group(1)
                if tgt in CHAIN_REGS:
                    reg = tgt
                elif m.group(2) and reg == "A":
                    j = i + len(m.group(0))
                    return [x[:i + 2 + len(tgt)]] + split_stores("A:=" + x[j:])
                i += len(m.group(0)) - (2 if m.group(2) else 0)
                continue
        i += 1
    return [x]


LONG_NAMES = {}  # round 22: five characters -> the one long form in the training sources (mine_long_names)


def mine_long_names(srcs):
    """{five characters: long name} from source lines (comments and quoted text left out): a name longer than five
    characters whose first five no other long name shares and that is never a whole name itself. Our npl and mac keep
    five characters of a name, so the words cannot carry the rest; the training units are allowed input"""
    longs, whole = collections.defaultdict(set), set()
    for s in srcs:
        s = re.sub(r'"[^"]*"', " ", norm(s))
        for t in re.findall(r"[0-9A-Z]+", s):
            if t.isdigit() or t in NPL_WORDS:
                continue
            if len(t) > 5:
                longs[t[:5]].add(t)
            else:
                whole.add(t)
    return {k: next(iter(v)) for k, v in longs.items() if len(v) == 1 and k not in whole}


def long_names(x, names):
    """a line with every five-character name that has a long form written long; not a * line, not in quotes"""
    if x.startswith("*"):
        return x
    parts = x.split('"')
    for k in range(0, len(parts), 2):
        parts[k] = re.sub(r"(?<![0-9A-Z])[0-9A-Z]{5}(?![0-9A-Z])", lambda m: names.get(m.group(0), m.group(0)),
                          parts[k])
    return '"'.join(parts)


def layout(npl_text, forms=None, long_map=None):
    """round 20: npl-rev's text laid out as the real sources write it. Counted in the 40 training units:
    - "label": a label on the line of the statement after it, 3846 times, against 273 on a line of its own
      (U41 "NOTSET: MIN CCPOTADDR; 0/\\0");
    - "if1": an IF with one statement in its THEN part and no ELSE on one line, 629 times, against 77 on three lines
      (U43 "IF X.NLINK >< 0 THEN CALL ERRFATAL FI");
    - "int0": INTEGER V:=0 written INTEGER V (713 declarations with no value among code, 49 with one); the same word.
    A label and a line break make no word, so the words stay the same; the caller proves the text again."""
    forms = LAYOUT if forms is None else forms
    lines = npl_text.split("\n")
    if "long" in forms:
        # round 22: names longer than five characters as the training sources write them (mine_long_names); the words
        # keep five characters, so the proof still compares the same words
        lm = LONG_NAMES if long_map is None else long_map
        lines = [long_names(x, lm) for x in lines]
    if "int0" in forms:
        lines = [re.sub(r"^(INTEGER (?:POINTER )?[0-9A-Z]+):=0$", r"\1", x) for x in lines]
    out, i = [], 0
    while i < len(lines):
        x = lines[i]
        if ("if1" in forms and re.match(r"^IF\b.*\bTHEN$", x) and i + 2 < len(lines) and lines[i + 2] == "FI"
                and lines[i + 1] and not lines[i + 1].startswith("*") and not NOJOIN.match(lines[i + 1])
                and not re.search(r"\b(IF|DO|GO)\b", lines[i + 1])):
            x = "%s %s FI" % (x, lines[i + 1])
            i += 2
        out.append(x)
        i += 1
    if "ifexpr" in forms:
        # round 23: A+n / A-n and then an IF whose condition starts with A is one condition, IF A+n<0 (training units:
        # 29 joined, 7 split). Our npl gives the same words for both (probe: AAA 1, JAP; AAA 177775, SKP DA UEQ, JMP).
        # Only A was measured; T and X are left as they are
        joined = []
        for x in out:
            m = re.match(r"^IF A\s*(><|>=|<=|>>|<<|=|<|>)", x)
            if m and joined and re.fullmatch(r"A[+\-][0-9A-Z]+", joined[-1]):
                joined[-1] = "IF " + joined[-1] + x[4:]
            else:
                joined.append(x)
        out = joined
    if "split" in forms:
        out = [y for x in out for y in split_stores(x)]
    if "dowhile" in forms:
        # round 21: DO WHILE on one line, 152 times in the training units, against DO and WHILE on two lines 9 times;
        # DO makes no word (its start label), so the words are the same (our npl, probe: both give the same MAC)
        joined = []
        for x in out:
            if joined and joined[-1] == "DO" and x.startswith("WHILE "):
                joined[-1] = "DO " + x
            else:
                joined.append(x)
        out = joined
    if "aload" in forms:
        # round 21: a statement or a condition that loads a name starts with the name: training units 1295 statements
        # and 918 conditions, against 37 and 3 with "A:=" written. A variable starting a statement or a condition is
        # loaded into its primary register (inventory section 2); npl-rev writes A:= only for a one-word variable
        out = [ALOAD.sub(lambda m: m.group(1) + m.group(2) if m.group(2) not in REGS else m.group(0), x)
               if not x.startswith("*") else x for x in out]
    if "xload" in forms:
        # round 22: a field loaded through X or B starts its statement or condition: training units 223 statements and
        # 221 conditions, against 1 with "A:=" written (U43 "IF X.NLINK >< 0 THEN CALL ERRFATAL FI"); proved again
        out = [XLOAD.sub(r"\1\2", x) if not x.startswith("*") else x for x in out]
    if "rstore" in forms:
        # round 21: a register copy written R2=:R1, 398 times in the training units, against R1:=R2 8 times (the same
        # COPY word: our npl writes COPY SD DX and COPY DX SD, one word)
        out = [RCOPY.sub(r"\1\3=:\2", x) if not x.startswith("*") else x for x in out]
    if "star4" in forms:
        # round 21: a run of 2 to 4 * instructions on one line, joined with "; " (training units: 190 runs on one line,
        # 41 on more lines); a run of 5 or more is on two or more lines 18 times of 21, where to break is not counted
        joined, run = [], []
        for x in out + [None]:
            if x is not None and star_joinable(x):
                run.append(x)
                continue
            if 2 <= len(run) <= 4:
                joined.append("*" + "; ".join(r[1:] for r in run))
            else:
                joined.extend(run)
            run = []
            if x is not None:
                joined.append(x)
        out = joined
    if "ifelse" in forms:
        # round 22: IF c THEN x ELSE y FI on one line when the line is at most 48 characters, x and y are no * line
        # and hold at most two statements together. Training units: that shape is on one line 37 times and on five
        # lines 17 times; the other IFs with an ELSE on five lines 40 times and on one line 12 times. Line breaks make
        # no word; proved again
        joined, i = [], 0
        while i < len(out):
            x = out[i]
            if (re.match(r"^IF\b.*\bTHEN$", x) and i + 4 < len(out) and out[i + 2] == "ELSE" and out[i + 4] == "FI"
                    and all(y and not y.startswith("*") and not NOJOIN.match(y) and not re.search(r"\b(IF|DO)\b", y)
                            for y in (out[i + 1], out[i + 3]))
                    and len(statements(out[i + 1])) + len(statements(out[i + 3])) <= 2):
                one = "%s %s ELSE %s FI" % (x, out[i + 1], out[i + 3])
                if len(one) <= 48:
                    joined.append(one)
                    i += 5
                    continue
            joined.append(x)
            i += 1
        out = joined
    if "label" in forms:
        joined = []
        for x in out:
            if joined and re.match(r"^[0-9A-Z]+:$", joined[-1]) and x and not NOJOIN.match(x):
                joined[-1] = joined[-1] + " " + x
            else:
                joined.append(x)
        out = joined
    return "\n".join(out)


def prove(tools, work, npl_text, org, info, wmap, lo, words, syms, kinds, hi):
    """compile npl_text with our npl, assemble with our mac, compare with the routine's words: ((text, NPL line ->
    address), None) or (None, reason)"""
    src = os.path.join(work, "again.npl")
    with open(src, "w", encoding="latin-1", newline="\n") as f:
        f.write(npl_text + "@EOF\n")
    m2 = os.path.join(work, "again.mac")
    if os.path.exists(m2):
        os.remove(m2)
    subprocess.run([tools["npl"], src, m2, os.path.join(work, "again.diag"), os.path.join(work, "again.map")],
                   stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if not os.path.exists(m2):
        return None, "proof: our npl wrote no MAC text"
    res = DR.assemble(tools["mac"], open(m2, encoding="latin-1").read(), work, "again", org)
    if res is None:
        return None, "proof: our mac wrote no image"
    cmp = DR.compare_words(res, info["globals"], wmap, lo, len(words), syms, kinds)
    if not cmp["equal"]:
        return None, "proof: " + cmp["reason"]
    # the address of each NPL line: its first word in the proof's listing (assemble put the origin line first, so
    # listing line k is again.mac line k-1; again.map gives the NPL line of each again.mac line)
    mapf = os.path.join(work, "again.map")
    nmap = [int(x) for x in open(mapf).read().split()] if os.path.exists(mapf) else []
    at = {}
    for macline, addr, ws, _s in res[2]:
        k = macline - 2
        if ws and 0 <= k < len(nmap) and lo <= addr <= hi:
            at.setdefault(nmap[k], addr)
    return (npl_text, at), None


def routine_body(npl_text, at, fill=True):
    """[(address or None, line)]: the routine's own lines of npl-rev's text, from its SUBR line on (the outside
    declarations before it are left out); at: NPL line number -> the address of its first word"""
    lines = npl_text.split("\n")
    k = 0
    for i, ln in enumerate(lines):
        if ln.strip().startswith("SUBR "):
            k = i
    out = [(at.get(i + 1), norm(x)) for i, x in enumerate(lines) if i >= k and norm(x)]
    # a line that makes no word (a label, FI, ELSE, OD, a declaration) stands at the address of the next line that makes
    # one, the place it has in the NPL text; at the end, at the last address. Before this every such line was printed at
    # the top of the routine in the side-by-side files (U43 TECHO "L3: / L4: / FI / L6:"), though the NPL text had it
    # in its place. fill=False keeps None for such a line (the side-by-side files place it themselves, side_rows).
    return fill_addresses(out) if fill else out


DROPPED_MARKS = set()  # marks written "LOC/^ NAME" (a leading blank) that kernel-match.py parse_marks does not read


def dropped_marks(text):
    """the names of LIBRARY-MARKS lines "175777/^ 8MT1": a blank after the ^ (L07 has 42 such lines, 4-character
    names). kernel-match.py MARK_LINE takes no blank there, so these marks are never set (round 17, J09 MC144)"""
    return {m.group(1) for m in re.finditer(r"(?m)^[0-7]+/\^ +([A-Z0-9]+)", text)}


def eval_mark(expr, marks):
    """our mac's library-mark condition (src/mac/src/mac_stmt.c eval_mark): terms split at blanks and '-', '-' is NOT
    of the next term, '+' ORs the next term, else AND; left to right, no brackets"""
    result, any_t, neg, orn = True, False, False, False
    for t in re.findall(r"[+-]|[^\s+-]+", expr):
        if t == "+":
            orn = True
        elif t == "-":
            neg = True
        else:
            v = (t in marks) != neg
            result = (result or v) if (orn and any_t) else (v if not any_t else result and v)
            any_t, neg, orn = True, False, False
    return result


def mark_section(mac_lines, line_no, marks):
    """the library-mark expression that leaves MAC line line_no (1-based) out, or None when it is assembled: the last
    '"' line before it decides (a bare '"' assembles again, as our mac does)"""
    expr = None
    for ln in mac_lines[:line_no - 1]:
        if ln.startswith('"'):
            e = ln[1:].strip()
            expr = None if not e or eval_mark(e, marks) else e
    return expr


def routine_class(wmap, entries):
    """how a held-out routine is scored: "no words" (it makes none: SUBR X; RBUS, or only DISP/SYMBOL lines; left out
    of the scores and counted by name), "no entry" (words but no entry address: a miss, the table is used), "words" """
    if not wmap:
        return "no words"
    return "no entry" if not entries else "words"


def source_at(placed):
    """{address: [source lines]} for the side-by-side files from [(address of the line's first word or None, line)]
    in source order (fill_addresses places the lines with no word)"""
    at = collections.defaultdict(list)
    for ad, x in fill_addresses(placed):
        at[ad].append(x)
    return at


def side_rows(addrs, word_at, src, gen):
    """the side-by-side rows of one routine. src, gen: [(address of the line's own first word, or None for a line
    that makes no word), line] in text order. A row with an address and a word holds only lines whose own first word
    is that word; the lines that make no word stand on rows with no address just above the next line that has one
    (in each column), and after the last word at the end. Round 17: before this a line with no word took the address
    of the next word, so "SUBR CLRBMAP" sat on the row of 000035 056025 (U41)."""
    def blocks(col):
        pre, out, tail = [], {}, []
        for ad, ln in col:
            if ad is None:
                pre.append(ln)
            else:
                b = out.setdefault(ad, ([], []))
                b[0].extend(pre)
                b[1].append(ln)
                pre = []
        return out, pre
    sb, stail = blocks(src)
    gb, gtail = blocks(gen)
    rows = []

    def put(ad, ss, gg):
        for k in range(max(len(ss), len(gg))):
            x = ss[k] if k < len(ss) else ""
            y = gg[k] if k < len(gg) else ""
            if k == 0 and ad is not None:
                rows.append("%06o %06o  %-50.50s | %s" % (ad, word_at[ad], x, y))
            else:
                rows.append("%-6s %-6s  %-50.50s | %s" % ("", "", x, y))
    seen = set(addrs)
    for ad in addrs:
        sp, so = sb.get(ad, ([], []))
        gp, go = gb.get(ad, ([], []))
        put(None, sp, gp)
        put(ad, so or [""], go or [""])
    # lines whose first word is outside the routine's words, then the lines with no word after the last word
    for ad in sorted(set(sb) | set(gb)):
        if ad not in seen:
            put(None, sb.get(ad, ([], []))[0] + sb.get(ad, ([], []))[1], gb.get(ad, ([], []))[0] + gb.get(ad, ([], []))[1])
    put(None, stail, gtail)
    return rows


def fill_addresses(out):
    """[(address or None, line)] in text order: a line with no address takes the address of the next line that has one,
    and at the end the last address (a label, FI, ELSE, OD, a declaration makes no word and stands where the text has
    it)"""
    out = list(out)
    nxt = None
    for j in range(len(out) - 1, -1, -1):
        if out[j][0] is None:
            out[j] = (nxt, out[j][1])
        else:
            nxt = out[j][0]
    last = None
    for j, (ad, ln) in enumerate(out):
        if ad is None:
            out[j] = (last, ln)
        else:
            last = ad
    return out


if __name__ == "__main__":
    main()
