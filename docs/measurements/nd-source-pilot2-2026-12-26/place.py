#!/usr/bin/env python3
"""place.py - one SINTRAN NPL unit, with the automatic outside-name prelude, compiled and compared with a carve.

  python3 -I place.py --unit ORIG.NPL --key Unn --prelude prelude-<v>.json --symdir SYMBOLS/<v>
                      --npl NPL --mac MAC --origin OCTAL --bin CARVE.bin --base OCTAL --work DIR
                      [--edits EDITS.txt]

Nothing new is made here; it strings existing pieces together:
  1. tools/npl/clean-unit.py, then ../nd-source-pilot-2026-12-26/strip.py (comments off), then
     tools/npl/add-prelude.py (the leading INTEGER stand-in lines);
  2. those stand-in lines replaced, one for one, by the lines tools/npl/kernel-match.py wrote for the unit
     (prelude-<v>.json "lines", its automatic choice of kind for every outside name);
  3. EDITS (optional, written by hand after a word compare): lines "NAME => TEXT"; the prelude line that
     declares NAME has that declaration replaced by TEXT (an empty TEXT removes it);
  4. our npl; kernel-match.rewrite_mac gives every plain INTEGER / INTEGER ARRAY stand-in its list value;
  5. ORIGIN/ in front; our mac with every library mark of the version (kernel-match.parse_marks/mark_args),
     -u and -L; names mac still has undefined get their list value by -d (kernel-match.parse_symbol_lists);
  6. ../nd-source-pilot-2026-12-26/cmp.py: every listed word against the carve.
"""
import argparse
import importlib.util
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
P1 = os.path.join(HERE, "..", "nd-source-pilot-2026-12-26")
TOOLS = os.path.join(HERE, "..", "..", "..", "tools", "npl")
LISTS = ("SYMBOL-1-LIST", "SYMBOL-2-LIST", "FILSYS-SYMBOLS", "RTLO-SYMBOLS", "N500-SYMBOLS", "XMSG-SYMBOL-LIST")


def load_kernel_match():
    spec = importlib.util.spec_from_file_location("kernel_match", os.path.join(TOOLS, "kernel-match.py"))
    km = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(km)
    return km


def run(args, stdin_text=None):
    r = subprocess.run(args, input=stdin_text, capture_output=True, text=True, encoding="latin-1")
    return r.stdout + r.stderr


def apply_edits(lines, path):
    """EDITS: "NAME => TEXT". The declaration of NAME (a ';'-separated part of a prelude line) becomes TEXT."""
    n = 0
    for raw in open(path, encoding="latin-1"):
        raw = raw.split("#")[0].rstrip()
        if "=>" not in raw:
            continue
        name, text = (s.strip() for s in raw.split("=>", 1))
        pat = re.compile(r"(?<![0-9A-Z])" + re.escape(name) + r"(?![0-9A-Z])")
        for i, line in enumerate(lines):
            parts = [p.strip() for p in line.split(";")]
            # a DISP declaration is three parts: DISP v; INTEGER NAME; PSID
            for j, p in enumerate(parts):
                if pat.search(p):   # also a "*NAME=v" MAC part (the prelude gives some names only a MAC value)
                    a, b = j, j + 1
                    if j > 0 and parts[j - 1].startswith("DISP") and j + 1 < len(parts) and parts[j + 1] == "PSID":
                        a, b = j - 1, j + 2
                    elif p.startswith("SUBR") and j + 1 < len(parts) and parts[j + 1] == "RBUS":
                        b = j + 2
                    parts[a:b] = [text] if text else []
                    lines[i] = "; ".join(x for x in parts if x)
                    n += 1
                    break
            else:
                continue
            break
        else:
            sys.exit("edit: no prelude declaration of " + name)
    return n


def main():
    ap = argparse.ArgumentParser()
    for a in ("unit", "key", "prelude", "symdir", "npl", "mac", "origin", "bin", "base", "work"):
        ap.add_argument("--" + a, required=True)
    ap.add_argument("--edits")
    o = ap.parse_args()
    km = load_kernel_match()
    os.makedirs(o.work, exist_ok=True)
    w = lambda n: os.path.join(o.work, n)

    clean = run([sys.executable, "-I", os.path.join(P1, "strip.py")],
                run([sys.executable, "-I", os.path.join(TOOLS, "clean-unit.py"), o.unit]))
    open(w("unit.clean.npl"), "w", encoding="latin-1", newline="\n").write(clean)
    lines = run([sys.executable, "-I", os.path.join(TOOLS, "add-prelude.py"), w("unit.clean.npl")]).split("\n")
    nstand = len(km.prelude_names(lines))
    pre = json.load(open(o.prelude))["units"][o.key]
    if len(pre["lines"]) != nstand:
        sys.exit("prelude has %d lines, the unit %d stand-in lines" % (len(pre["lines"]), nstand))
    plines = list(pre["lines"])
    nedits = apply_edits(plines, o.edits) if o.edits else 0
    open(w("prelude.npl"), "w", encoding="latin-1", newline="\n").write("\n".join(plines) + "\n")
    open(w("unit.npl"), "w", encoding="latin-1", newline="\n").write("\n".join(plines + lines[nstand:]))

    files = []
    for nm in LISTS:
        p = os.path.join(o.symdir, nm + ".SYMB.TXT")
        if os.path.exists(p):
            files.append((nm, open(p, encoding="latin-1").read()))
    base, extra, _src, _cl = km.parse_symbol_lists(files)
    values = dict(extra)
    values.update(base)

    subprocess.run([o.npl, w("unit.npl"), w("unit.mac"), w("unit.diag")], stdin=subprocess.DEVNULL)
    text = open(w("unit.mac"), encoding="latin-1").read()
    ints = []
    for line in plines:
        for part in line.split(";"):
            m = re.match(r"^\s*INTEGER (?:ARRAY )?([0-9A-Z]+)\s*$", part)
            if m:
                ints.append(m.group(1))
    # a plain INTEGER inside "DISP v; INTEGER N; PSID" is a field, not a global: leave those out
    fields = set(re.findall(r"DISP [0-7]+; INTEGER (?:POINTER )?([0-9A-Z]+); PSID", "\n".join(plines)))
    ints = [n for n in ints if n not in fields]
    text = km.rewrite_mac(text, ints, values)
    open(w("unit.symb"), "w", encoding="latin-1", newline="\n").write(o.origin + "/\n" + text)

    marks = km.parse_marks(open(os.path.join(o.symdir, "LIBRARY-MARKS.SYMB.TXT"), encoding="latin-1").read())
    macargs = [o.mac] + km.mark_args(marks) + ["-u", "-L", w("listing.txt"), w("unit.symb")]
    out = run(macargs)
    undef = re.findall(r"^UNDEFINED: (\S+)", out, re.M)
    defs = []
    for n in undef:
        if n in values and n not in marks:   # a mark is a name left undefined on purpose
            defs += ["-d", "%s=%o" % (n, values[n])]
    out = run(macargs[:1] + defs + macargs[1:])
    open(w("mac-defines.txt"), "w").write(" ".join(defs) + "\n")
    open(w("mac.out"), "w").write(out)
    cmp = run([sys.executable, "-I", os.path.join(P1, "cmp.py"), w("listing.txt"), o.bin, o.base])
    open(w("cmp.txt"), "w").write(cmp)
    print("stand-ins %d, hand edits %d, mac -d after %d, marks %d" % (nstand, nedits, len(defs) // 2, len(marks)))
    print(cmp.strip().split("\n")[-1])


main()
