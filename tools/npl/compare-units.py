#!/usr/bin/env python3
"""compare-units.py - compare our compiler with the real one on the prelude-wrapped SINTRAN units.

  python -I tools/npl/compare-units.py UNIT-DIR NPLC [units...]

UNIT-DIR holds Unn.npl (source), Unn.real.mac and Unn.real.log (what the real compiler wrote and
said: tools/oracle/npl-oracle.sh). For each unit our output is made with NPLC and compared with
the real one; the text and the console lines are compared separately. For the first difference
of the text the source statement that made our line is shown, with the real line and ours.
"""
import glob
import os
import subprocess
import sys


def real_diag(path):
    t = open(path, "rb").read().decode("latin-1").replace("\r", "")
    lines = t.split("\n")[1:]              # the echoed @DEV line
    while lines and lines[-1] in ("", "@"):
        lines.pop()
    return "\n".join(lines) + "\n"


def main():
    d, nplc = sys.argv[1], sys.argv[2]
    only = sys.argv[3:]
    same = 0
    total = 0
    for src in sorted(glob.glob(os.path.join(d, "U[0-9][0-9].npl"))):
        n = os.path.basename(src)[:-4]
        if only and n not in only:
            continue
        rm = os.path.join(d, n + ".real.mac")
        rl = os.path.join(d, n + ".real.log")
        if not os.path.exists(rm) or os.path.getsize(rm) == 0:
            print(n, "no real text (the real compiler hung)")
            continue
        total += 1
        om = os.path.join(d, n + ".ours.mac")
        od = os.path.join(d, n + ".ours.diag")
        mp = os.path.join(d, n + ".ours.map")
        subprocess.run([nplc, src, om, od, mp], stdin=subprocess.DEVNULL)
        a = open(om, "rb").read().decode("latin-1")
        b = open(rm, "rb").read().decode("latin-1").replace("\r", "")
        da = open(od, "rb").read().decode("latin-1")
        db = real_diag(rl)
        ma, mb = a.split("\n"), b.split("\n")
        lmap = [int(x) for x in open(mp).read().split()] if os.path.exists(mp) else []
        sl = open(src, "rb").read().decode("latin-1").split("\n")
        same_mac = ma == mb
        same_diag = da == db
        if same_mac and same_diag:
            same += 1
        k = 0
        while k < min(len(ma), len(mb)) and ma[k] == mb[k]:
            k += 1
        line = "%s text %s | console %s" % (
            n, "equal" if same_mac else "differs at %d (ours %d lines, real %d)" % (k + 1, len(ma), len(mb)),
            "equal" if same_diag else "differs")
        print(line)
        if not same_diag:
            xa = [x for x in da.split("\n") if x]
            xb = [x for x in db.split("\n") if x]
            j = 0
            while j < min(len(xa), len(xb)) and xa[j] == xb[j]:
                j += 1
            print("     console %d: real %r | ours %r" % (j + 1, xb[j] if j < len(xb) else None, xa[j] if j < len(xa) else None))
        if not same_mac:
            s = lmap[k] if k < len(lmap) else (lmap[-1] if lmap else 0)
            print("     source %d: %s" % (s, sl[s - 1].strip()[:100] if 0 < s <= len(sl) else ""))
            print("     real: %r" % (mb[k] if k < len(mb) else None))
            print("     ours: %r" % (ma[k] if k < len(ma) else None))
    print("units equal:", same, "of", total, "with a real text")


main()
