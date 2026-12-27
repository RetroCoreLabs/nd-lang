#!/usr/bin/env python3
"""ND's NPL source washed to a plain statement list, and our decompiled NPL text compared with it routine by routine.

    python3 -I tools/npl/npl-wash.py wash FILE.NPL [-o OUT]
    python3 -I tools/npl/npl-wash.py compare --source DIR_OR_FILE [...] --ours OUR.npl [...] [--json OUT] [--rows]

The gate for "a decompiled text is real NPL with the structure of ND's source" (owner rule 2026-12-25): the text is
compared with the original source, not with the words it compiles to.

Wash (what is taken away, and why):
  - the parity bit, the CR and the listing's six-digit address column: kernel-match.py clean_line, the same cleaning
    the unit tools use for the s3vs-4 listing files;
  - comments: % to the end of the line (our npl's lexer, src/npl/compiler/npl.c: "comment to end of line"), except
    where the % is the character of a # constant (#AB two characters, ##A one: the same lexer);
  - a * at the start of a statement (or after its label) is a MAC line to the end of the line, its % comment cut
    (npl.c star_clean);
  - blanks folded to one; empty lines dropped; one statement per line: a line is split at ; (outside a # constant
    and a "..." text), and a label NAME: goes on a line of its own.
A line end is taken as a statement end. That is right for the default CR mode; under @ICR a statement can run over a
line end, and is then two lines here (not measured how often the ND sources do that).

Routines: a SUBR ... RBUS block names its entry points in the SUBR line. In ND's source a routine runs from the label
of an entry point to the next entry label or the RBUS. Our texts put every label in SUBR, so in ours a routine is cut
only at a label whose first five characters (canon5, as the symbol lists keep names) is an entry of ND's source; any
other label of ours stays inside the routine before it.
"""
import argparse
import difflib
import importlib.util
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def _load(name, file):
    spec = importlib.util.spec_from_file_location(name, os.path.join(HERE, file))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


KM = _load("kernel_match", "kernel-match.py")
DC = _load("decompile_corpus", "decompile-corpus.py")

LABEL = re.compile(r"^([0-9A-Z]+)\s*:(?![=:])\s*")
TOKEN = re.compile(r'##.|#..?|"[^"]*"|[0-9A-Z]+|:=:|:=|=:|><|>=|<=|/\\|\\/|\S')
NAME = re.compile(r"^[0-9]*[A-Z][0-9A-Z]*$")
WORD_LIST = re.compile(r"^(INTEGER|DOUBLE|TRIPLE|REAL|BYTE)\s+ARRAY\s+\S+\s*:=\s*\(")


def read_source_bytes(data):
    """the lines of a listing file (bytes): kernel-match clean_line on each (parity, CR, address column, control
    characters off); a macro call's expansion that the listing prints under the call (kernel-match
    listing_macro_expansions) is not source, and each of its lines is an empty line"""
    lines = data.decode("latin-1").replace("\r\n", "\n").split("\n")
    drop = set(KM.listing_macro_expansions(lines)[0])
    return ["" if no in drop else KM.clean_line(x) for no, x in enumerate(lines, 1)]


def read_source(path):
    with open(path, "rb") as f:
        return read_source_bytes(f.read())


def _split(line):
    """one comment-free line split into statements and labels (see the module text)"""
    out, cur, i, q, n = [], "", 0, False, len(line)
    while i < n:
        ch = line[i]
        if not q and not cur.strip():
            rest = line[i:].lstrip()
            m = LABEL.match(rest)
            if m:
                out.append(m.group(1) + ":")
                i = n - len(rest) + m.end()
                cur = ""
                continue
            if rest.startswith("*"):
                out.append(rest)
                break
        if ch == "#" and not q:
            # #AB and ##A are both three characters of source (npl.c, the # constant)
            cur += line[i:i + 3]
            i += 3
            continue
        if ch == '"':
            q = not q
        if ch == "%" and not q:
            break
        if ch == ";" and not q:
            out.append(cur)
            cur = ""
        else:
            cur += ch
        i += 1
    out.append(cur)
    res = []
    for s in out:
        if s.startswith("*"):
            s = s.split("%")[0]  # npl.c star_clean
        s = " ".join(s.split())
        if s:
            res.append(s)
    return res


def wash_numbered(lines):
    """[(line number, statement)] of the lines (1-based numbers of the input lines)"""
    out = []
    for no, line in enumerate(lines, 1):
        for s in _split(line):
            out.append((no, s))
    return out


def wash(lines):
    """the washed statements of the lines, one a line"""
    return [s for _, s in wash_numbered(lines)]


def tokens(stmt):
    return TOKEN.findall(stmt)


def _subr_names(stmts, i):
    """(names in the SUBR statement at i and the lines it continues on, index after it)"""
    text = stmts[i][1][4:]
    i += 1
    while text.rstrip().endswith(",") and i < len(stmts):
        text += stmts[i][1]
        i += 1
    return [KM.canon5(x.strip()) for x in text.split(",") if x.strip()], i


def routines(washed, names=None, origin=""):
    """{canon5 name: [{"name", "origin", "line", "stmts"}]} of a washed text. washed: statements or (line, statement)
    pairs. names None: a routine starts at a label in its block's SUBR line (ND's source). names a set: it starts at a
    label whose canon5 is in names (our texts)."""
    stmts = [x if isinstance(x, tuple) else (k + 1, x) for k, x in enumerate(washed)]
    out, entries, cur, i = {}, set(), None, 0
    while i < len(stmts):
        no, s = stmts[i]
        if s == "SUBR" or s.startswith("SUBR "):
            got, i = _subr_names(stmts, i)
            entries = set(got) if names is None else set(names)
            cur = None
            continue
        i += 1
        if s == "RBUS":
            cur, entries = None, set()
            continue
        m = re.match(r"^([0-9A-Z]+):$", s)
        if m and KM.canon5(m.group(1)) in entries:
            cur = {"name": m.group(1), "origin": origin, "line": no, "stmts": []}
            out.setdefault(KM.canon5(m.group(1)), []).append(cur)
            continue
        if cur is not None:
            cur["stmts"].append(s)
    return out


def _routine_tokens(r):
    """the tokens of a routine, statement ends as ";", every name cut to five characters (our texts can carry only
    the five characters the symbol lists keep, so a long name in ND's source is not counted as a difference)"""
    t = []
    for s in r["stmts"]:
        for x in tokens(s):
            t.append(KM.canon5(x) if NAME.match(x) else x)
        t.append(";")
    return t


def _names(r):
    got = set()
    for s in r["stmts"]:
        for t in tokens(s):
            if NAME.match(t) and t not in DC.NPL_WORDS:
                got.add(KM.canon5(t))
    return got


def _star(r):
    return sum(1 for s in r["stmts"] if s.startswith("*"))


def _arrays(r):
    return sum(1 for s in r["stmts"] if WORD_LIST.match(s))


def similarity(a, b):
    """difflib ratio of two token lists (1.0 the same, 0.0 nothing in common)"""
    if not a and not b:
        return 1.0
    return difflib.SequenceMatcher(None, a, b, autojunk=False).ratio()


def compare(src, ours):
    """one row per routine of ours whose canon5 name is a routine of ND's source; the source routine of that name
    with the highest similarity is taken when there are several"""
    rows = []
    for key in sorted(ours):
        if key not in src:
            continue
        for o in ours[key]:
            ot = _routine_tokens(o)
            best = None
            for s in src[key]:
                sim = similarity(_routine_tokens(s), ot)
                if best is None or sim > best[0]:
                    best = (sim, s)
            sim, s = best
            sn, on = _names(s), _names(o)
            rows.append({"name": key, "src_name": s["name"], "src_origin": s["origin"], "src_line": s["line"],
                         "src_candidates": len(src[key]), "ours_name": o["name"], "ours_line": o["line"],
                         "similarity": round(sim, 3), "src_stmts": len(s["stmts"]), "ours_stmts": len(o["stmts"]),
                         "src_array_lines": _arrays(s), "ours_array_lines": _arrays(o),
                         "src_star_lines": _star(s), "ours_star_lines": _star(o),
                         "names_total": len(sn), "names_found": len(sn & on), "same_label": s["name"] == o["name"]})
    return rows


def load_sources(paths):
    """{canon5: [routine]} over the NPL files of the paths (files, or folders of *.NPL)"""
    files = []
    for p in paths:
        if os.path.isdir(p):
            files.extend(os.path.join(p, f) for f in sorted(os.listdir(p)) if f.upper().endswith(".NPL"))
        else:
            files.append(p)
    src = {}
    for f in files:
        for k, v in routines(wash_numbered(read_source(f)), origin=os.path.basename(f)).items():
            src.setdefault(k, []).extend(v)
    return src, files


def summary(rows, ours_washed):
    """totals of one text: routines matched, mean similarity weighted by source statements, line counts"""
    n = len(rows)
    w = sum(r["src_stmts"] for r in rows) or 1
    return {"routines_matched": n,
            "similarity_weighted": round(sum(r["similarity"] * r["src_stmts"] for r in rows) / w, 3) if n else None,
            "similar_90": sum(1 for r in rows if r["similarity"] >= 0.9),
            "similar_under_50": sum(1 for r in rows if r["similarity"] < 0.5),
            "src_stmts": sum(r["src_stmts"] for r in rows), "ours_stmts": sum(r["ours_stmts"] for r in rows),
            "src_array_lines": sum(r["src_array_lines"] for r in rows),
            "ours_array_lines": sum(r["ours_array_lines"] for r in rows),
            "src_star_lines": sum(r["src_star_lines"] for r in rows),
            "ours_star_lines": sum(r["ours_star_lines"] for r in rows),
            "names_total": sum(r["names_total"] for r in rows), "names_found": sum(r["names_found"] for r in rows),
            "ours_text_stmts": len(ours_washed),
            "ours_text_star": sum(1 for s in ours_washed if s.startswith("*")),
            "ours_text_arrays": sum(1 for s in ours_washed if WORD_LIST.match(s))}


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    a = sub.add_parser("wash")
    a.add_argument("file")
    a.add_argument("-o", "--out")
    c = sub.add_parser("compare")
    c.add_argument("--source", nargs="+", required=True)
    c.add_argument("--ours", nargs="+", required=True)
    c.add_argument("--json")
    c.add_argument("--rows", action="store_true", help="print every routine row, not only the totals")
    args = ap.parse_args()
    if args.cmd == "wash":
        text = "\n".join(wash(read_source(args.file))) + "\n"
        if args.out:
            with open(args.out, "w", encoding="latin-1", newline="\n") as f:
                f.write(text)
        else:
            sys.stdout.write(text)
        return 0
    src, files = load_sources(args.source)
    print("source: %d files, %d routine names" % (len(files), len(src)))
    doc = {"source_files": [os.path.basename(f) for f in files], "texts": []}
    for p in args.ours:
        with open(p, encoding="latin-1") as f:
            washed = wash(f.read().split("\n"))
        rows = compare(src, routines(washed, names=set(src)))
        s = summary(rows, washed)
        doc["texts"].append({"text": p, "summary": s, "rows": rows})
        print(os.path.basename(p), json.dumps(s))
        if args.rows:
            for r in rows:
                print("  %-6s %-10s %s:%d sim %.3f stmts %d/%d arr %d/%d star %d/%d names %d/%d" % (
                    r["name"], r["src_name"], r["src_origin"], r["src_line"], r["similarity"], r["ours_stmts"],
                    r["src_stmts"], r["ours_array_lines"], r["src_array_lines"], r["ours_star_lines"],
                    r["src_star_lines"], r["names_found"], r["names_total"]))
    if args.json:
        with open(args.json, "w") as f:
            json.dump(doc, f, indent=1)
    return 0


if __name__ == "__main__":
    sys.exit(main())
