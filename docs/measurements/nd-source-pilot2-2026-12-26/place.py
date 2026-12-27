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


def read_edits(path):
    """EDITS: "NAME => TEXT" lines ("#" starts a comment). Returns {name: text}."""
    out = {}
    for raw in open(path, encoding="latin-1"):
        raw = raw.split("#")[0].rstrip()
        if "=>" in raw:
            name, text = (s.strip() for s in raw.split("=>", 1))
            out[name] = text
    return out


def standin_text(unit, work):
    """Step 1: the unit cleaned (tools/npl/clean-unit.py, then the pilot's strip.py: comments off, written to
    WORK/unit.clean.npl) with the stand-in lines of tools/npl/add-prelude.py in front: the form of a kernel-match
    unit file. Returns that text."""
    w = lambda n: os.path.join(work, n)
    clean = run([sys.executable, "-I", os.path.join(P1, "strip.py")],
                run([sys.executable, "-I", os.path.join(TOOLS, "clean-unit.py"), unit]))
    open(w("unit.clean.npl"), "w", encoding="latin-1", newline="\n").write(clean)
    return run([sys.executable, "-I", os.path.join(TOOLS, "add-prelude.py"), w("unit.clean.npl")])


def unit_lines(km, unit, work, pre_lines):
    """Steps 1-2: the cleaned unit (standin_text) with its stand-in lines replaced by PRE_LINES (one for one).
    Returns (prelude lines, the unit's lines after the stand-ins)."""
    lines = standin_text(unit, work).split("\n")
    nstand = len(km.prelude_names(lines))
    if len(pre_lines) != nstand:
        raise ValueError("prelude has %d lines, the unit %d stand-in lines" % (len(pre_lines), nstand))
    return list(pre_lines), lines[nstand:]


def symbol_lists(km, symdir):
    """(base values, values from the other lists) of the version's lists in SYMDIR: kernel-match.parse_symbol_lists
    on the lists of LISTS that exist, SYMBOL-1-LIST the one base list, as kernel-match --symbols reads them."""
    files = []
    for nm in LISTS:
        p = os.path.join(symdir, nm + ".SYMB.TXT")
        if os.path.exists(p):
            files.append((nm, open(p, encoding="latin-1").read()))
    base, extra, _src, _cl = km.parse_symbol_lists(files, 1)
    return base, extra


def merged_values(base, extra):
    """{name: value}: EXTRA with BASE over it (a value of the base lists wins)."""
    values = dict(extra)
    values.update(base)
    return values


def version_values(km, symdir):
    """{name: value} from the version's symbol lists (symbol_lists; the base lists win)."""
    return merged_values(*symbol_lists(km, symdir))


def compile_unit(km, npl, plines, body, work, values):
    """Step 4: our npl on prelude + body; every plain INTEGER stand-in gets its list value. Returns the MAC text."""
    w = lambda n: os.path.join(work, n)
    open(w("prelude.npl"), "w", encoding="latin-1", newline="\n").write("\n".join(plines) + "\n")
    open(w("unit.npl"), "w", encoding="latin-1", newline="\n").write("\n".join(plines + body))
    for n in ("unit.mac", "unit.diag", "unit.map"):
        if os.path.exists(w(n)):
            os.remove(w(n))
    # unit.map: the NPL line of every MAC line (npl's fourth file)
    subprocess.run([npl, w("unit.npl"), w("unit.mac"), w("unit.diag"), w("unit.map")], stdin=subprocess.DEVNULL,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if not os.path.exists(w("unit.mac")):
        return None
    text = open(w("unit.mac"), encoding="latin-1").read()
    ints = []
    for line in plines:
        for part in line.split(";"):
            m = re.match(r"^\s*(?:INTEGER|DOUBLE|REAL) (?:ARRAY )?([0-9A-Z]+)\s*$", part)
            if m:
                ints.append(m.group(1))
    # a plain INTEGER inside "DISP v; INTEGER N; PSID" is a field, not a global: leave those out
    fields = set(re.findall(r"DISP [0-7]+; (?:INTEGER|DOUBLE|REAL) (?:POINTER )?([0-9A-Z]+); PSID", "\n".join(plines)))
    ints = [n for n in ints if n not in fields]
    return km.rewrite_mac(text, ints, values)


def mac_parts(mac):
    """(the mac program, [the MAC texts assembled in front of a unit]) of MAC: a program path, or a list of the
    program and those texts (assemble)."""
    return (mac, []) if isinstance(mac, str) else (mac[0], list(mac[1:]))


def assemble(km, mac, text, origin, marks, values, work, tag):
    """Step 5: ORIGIN/ in front, our mac with every library mark, -u, -L; names left undefined get their list value
    by -d. MAC is the mac program, or a list: the program, then MAC texts assembled in front of the unit (the
    rebuilt build-file macros, ../nd-source-build-macros-2026-12-27; they write no word, so the unit's addresses
    and the line numbers of its listing rows stay as they are). Returns (listing path, MAC lines as listed,
    -d options)."""
    w = lambda n: os.path.join(work, n)
    src = w("unit-%s.symb" % tag)
    open(src, "w", encoding="latin-1", newline="\n").write(origin + "/\n" + text)
    prog, before = mac_parts(mac)
    macargs = [prog] + km.mark_args(marks) + ["-u", "-L", w("listing-%s.txt" % tag), "-o", w("unit-%s.img" % tag)] + \
        before + [src]
    out = run(macargs)
    defs = []
    for n in re.findall(r"^UNDEFINED: (\S+)", out, re.M):
        if n in values and n not in marks:   # a mark is a name left undefined on purpose
            defs += ["-d", "%s=%o" % (n, values[n])]
    out = run(macargs[:1] + defs + macargs[1:])
    open(w("mac-%s.out" % tag), "w").write(out)
    return w("listing-%s.txt" % tag), (origin + "/\n" + text).split("\n"), defs


def main():
    ap = argparse.ArgumentParser()
    for a in ("unit", "key", "prelude", "symdir", "npl", "mac", "origin", "bin", "base", "work"):
        ap.add_argument("--" + a, required=True)
    ap.add_argument("--edits")
    o = ap.parse_args()
    km = load_kernel_match()
    os.makedirs(o.work, exist_ok=True)
    w = lambda n: os.path.join(o.work, n)
    plines, body = unit_lines(km, o.unit, o.work, json.load(open(o.prelude))["units"][o.key]["lines"])
    nedits = 0
    if o.edits:
        edits = read_edits(o.edits)
        plines, noroom = km.apply_decls(plines, edits)
        nedits = len(edits)
    values = version_values(km, o.symdir)
    text = compile_unit(km, o.npl, plines, body, o.work, values)
    marks = km.parse_marks(open(os.path.join(o.symdir, "LIBRARY-MARKS.SYMB.TXT"), encoding="latin-1").read())
    lst, _ml, defs = assemble(km, o.mac, text, o.origin, marks, values, o.work, "o")
    open(w("mac-defines.txt"), "w").write(" ".join(defs) + "\n")
    cmp = run([sys.executable, "-I", os.path.join(P1, "cmp.py"), lst, o.bin, o.base])
    open(w("cmp.txt"), "w").write(cmp)
    print("stand-ins %d, hand edits %d, mac -d after %d, marks %d" % (len(plines), nedits, len(defs) // 2, len(marks)))
    print(cmp.strip().split("\n")[-1])


if __name__ == "__main__":
    main()
