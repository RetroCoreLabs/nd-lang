#!/usr/bin/env python3
"""roundtrip.py - round-trip test of npl-decomp.py on real NPL routines.

  python3 -I tools/npl-decomp/roundtrip.py NPL BUILD-DIR WORK-DIR UNIT.NPL...

For every SUBR ... RBUS routine of each SINTRAN unit: the routine alone is made compilable
(tools/npl/clean-unit.py, tools/npl/add-prelude.py, an @EOF line) and compiled with our NPL compiler
(NPL = path of the npl program). Routines with compile errors are skipped. The MAC text is
decompiled (structured; when that does not round-trip, --safe), the NPL text compiled again, and
the two MAC texts compared. One line per routine, then the totals.
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOOLS = os.path.join(HERE, "..", "npl")


def run(args, inp=None):
    return subprocess.run(args, input=inp, capture_output=True, text=True, encoding="latin-1")


def compile_npl(npl, src, work, name):
    p = os.path.join(work, name)
    open(p + ".npl", "w", encoding="latin-1").write(src)
    run([npl, p + ".npl", p + ".mac", p + ".diag"])
    diag = open(p + ".diag", encoding="latin-1").read()
    m = re.search(r"^(\d+) ERRORS DETECTED", diag, re.M)
    mac = open(p + ".mac", encoding="latin-1").read() if os.path.exists(p + ".mac") else ""
    return (int(m.group(1)) if m else -1), mac


def routines(text):
    lines = text.split("\n")
    out = []
    i = 0
    while i < len(lines):
        code = lines[i].split("%")[0]
        if re.search(r"(^|[\s;:])SUBR\s", code):
            j = i
            while j < len(lines) and not re.search(r"(^|[\s;])RBUS\b", lines[j].split("%")[0]):
                j += 1
            if j < len(lines):
                out.append("\n".join(lines[i:j + 1]) + "\n")
            i = j + 1
        else:
            i += 1
    return out


def main():
    npl, work = sys.argv[1], sys.argv[3]
    os.makedirs(work, exist_ok=True)
    tot = {"routines": 0, "clean": 0, "same": 0, "same_struct": 0, "npl": 0, "mac": 0}
    for unit in sys.argv[4:]:
        cleaned = run([sys.executable, "-I", os.path.join(TOOLS, "clean-unit.py"), unit]).stdout
        for n, r in enumerate(routines(cleaned)):
            tot["routines"] += 1
            pre = run([sys.executable, "-I", os.path.join(TOOLS, "add-prelude.py"), "/dev/stdin"], r).stdout
            src = pre + "@EOF\n"
            name = "%s-%03d" % (os.path.basename(unit)[:-4], n)
            errs, mac0 = compile_npl(npl, src, work, name + ".orig")
            if errs != 0:
                continue
            tot["clean"] += 1
            open(os.path.join(work, name + ".orig.mac"), "w", encoding="latin-1").write(mac0)
            result = "DIFF"
            for mode in ([], ["--safe"]):
                d = run([sys.executable, "-I", os.path.join(HERE, "npl-decomp.py")] + mode +
                        [os.path.join(work, name + ".orig.mac")])
                if d.returncode != 0:
                    continue
                st = re.search(r"(\d+) NPL lines, (\d+) inline", d.stderr)
                e2, mac1 = compile_npl(npl, d.stdout, work, name + ".back" + ("s" if mode else ""))
                if e2 == 0 and mac1 == mac0:
                    result = "SAME" + (" safe" if mode else " structured")
                    tot["same"] += 1
                    if not mode:
                        tot["same_struct"] += 1
                    tot["npl"] += int(st.group(1))
                    tot["mac"] += int(st.group(2))
                    break
            print("%-28s %5d MAC lines  %s%s" % (name, mac0.count("\n"), result,
                  "  npl %s mac %s" % (st.group(1), st.group(2)) if result != "DIFF" and st else ""))
    print("routines %(routines)d, compile alone with 0 errors %(clean)d, MAC identical after round trip %(same)d "
          "(structured %(same_struct)d); in those: %(npl)d NPL lines, %(mac)d inline MAC lines" % tot)


if __name__ == "__main__":
    main()
