#!/usr/bin/env python3
"""Compare our PLANC-100 messages with the real PLANC-100 F ones for the FS[WXYZ] probes.

usage: python3 -I tools/oracle/compare-f-probes.py BUILD_DIR [PREFIX]
BUILD_DIR holds the planc program (cmake build folder). PREFIX defaults to FS[WXYZ].
Prints how many probes are equal and, for each that differs, the real and our (line, text) list.
"""
import glob, os, re, subprocess, sys

root = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
build = sys.argv[1]
pat = sys.argv[2] if len(sys.argv) > 2 else "FS[WXYZ]*"
d = os.path.join(root, "tests", "oracle100-fe")
names = sorted(os.path.basename(f)[:-5] for f in glob.glob(os.path.join(d, pat + ".PLNC")))
ok = 0
bad = []
for n in names:
    real = []
    for l in open(os.path.join(d, n + ".diag"), errors="replace"):
        m = re.match(r"\s*(\d+)(?:\s*\(\d+\))?(?:/\S+)?\s+\*\*\* (ERROR|WARNING)\s+- (.*)$", l.rstrip())
        if m:
            real.append((int(m.group(1)), m.group(3).strip()))
    r = subprocess.run([os.path.join(build, "planc"), "--messages", "nd", "--target", "100",
                        os.path.join(d, n + ".PLNC"), "-o", os.devnull],
                       capture_output=True, text=True)
    ours = []
    for l in (r.stderr + r.stdout).splitlines():
        m = re.match(r".*?:(\d+): (.*)$", l)
        if m:
            ours.append((int(m.group(1)), m.group(2).strip()))
    if ours == real:
        ok += 1
    else:
        bad.append((n, real, ours))
print(ok, "of", len(names), "equal")
for n, a, b in bad:
    print("==", n)
    print("  real", a)
    print("  ours", b)
