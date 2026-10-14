#!/usr/bin/env python3
"""make-ours-mac.py - write the MAC text of our NPL compiler for probes, for the object check.

    python tools/npl/make-ours-mac.py NPLC OURS_DIR REAL_DIR PROBE.npl...

Runs NPLC (the nplc program) on every probe, puts our text in OURS_DIR/NAME.mac and the real
compiler's golden (PROBE.mac next to the probe) in REAL_DIR/NAME.mac. Probes without a golden,
and the probes named in tests/npl/probes/OPEN, are left out. Then tools/npl/object-check.sh
OURS_DIR REAL_DIR OUT_DIR assembles both sets on the oracle and compares the BRF files.
"""
import os
import subprocess
import sys


def main():
    if len(sys.argv) < 5:
        print(__doc__)
        return 2
    nplc, ours, real = sys.argv[1:4]
    probes = sys.argv[4:]
    os.makedirs(ours, exist_ok=True)
    os.makedirs(real, exist_ok=True)
    open_names = set()
    for p in probes:
        o = os.path.join(os.path.dirname(p), 'OPEN')
        if os.path.exists(o):
            for line in open(o):
                if line.strip():
                    open_names.add(line.split()[0])
    n = 0
    for p in probes:
        name = os.path.splitext(os.path.basename(p))[0]
        gold = os.path.splitext(p)[0] + '.mac'
        if name in open_names or not os.path.exists(gold):
            continue
        om = os.path.join(ours, name + '.mac')
        od = os.path.join(ours, name + '.diag')
        subprocess.run([nplc, p, om, od], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        os.remove(od)
        with open(gold, 'rb') as f, open(os.path.join(real, name + '.mac'), 'wb') as g:
            g.write(f.read())
        n += 1
    print('%d probes written to %s and %s' % (n, ours, real))
    return 0


if __name__ == '__main__':
    sys.exit(main())
