#!/usr/bin/env python3
"""imgcmp.py OURS.BRF REAL.BRF [N] - compare two BRF units as loaded images and print the first
N words that differ (default 6), the lengths and the entries.

Written for the ND-100 rounds nine to eleven to find the places where our object differs from the
one PLANC-100 F made (the gate's own comparison is brf_same_image in src/ndtools/brf; this is the
readable version of it). It reads the units through `brfdump` of the build folder: set BRFDUMP
to that binary (default: build/src/ndtools/brf/brfdump under the current folder). A word of a unit is
(kind, value): P plain, R relocatable, X a reference to a name. Companions: lst.py (the two
objects side by side by instruction), side.py and img2bin.py (a unit as a flat file and a
disassembly), cmp.sh and sweep.sh (compile with ours and compare, one name or all of
tests/nd100-golden)."""
import os
import subprocess
import sys

DUMP = os.environ.get('BRFDUMP', 'build/src/ndtools/brf/brfdump')


def image(path):
    # A two-bank unit (PMO, DMO groups) has a program area and a data area, each counted from
    # 0; words go to the area of the mode in force (src/ndtools/brf/brf.h). The image is the program
    # area, then the marker word ('|', 'data area') and the data area, so one comparison
    # covers both. LRP is the kind 'RP' (program base), LRD 'RD' (data base).
    txt = subprocess.run([DUMP, path], capture_output=True, text=True).stdout
    areas = {'P': [], 'D': []}
    mode = 'P'
    words, entries = areas[mode], []
    moved = None
    two_bank = False
    for line in txt.splitlines():
        f = line.split()
        if len(f) < 4 or not f[2].isdigit():
            continue
        g = f[3]
        a = f[4:]
        if g in ('LF',):
            words.append(('P', int(a[0], 8)))
        elif g == 'LR':
            words.append(('R', int(a[0], 8)))
        elif g in ('LRP', 'LRD'):
            words.append(('RP' if g == 'LRP' else 'RD', int(a[0], 8)))
        elif g in ('PMO', 'DMO'):
            two_bank = True
            mode = 'P' if g == 'PMO' else 'D'
            words = areas[mode]
        elif g == 'REF':
            words.append(('X', a[0]))
        elif g == 'LNF':
            for w in a[1:]:
                words.append(('P', int(w, 8)))
        elif g == 'AFL':
            words += [('P', 0)] * int(a[0], 8)
        elif g == 'AFR':
            k = int(a[1], 8) - 1
            words[k] = (words[k][0], (words[k][1] + int(a[0], 8)) & 0xffff)
        elif g == 'SRL':
            loc = (int(a[0], 8) - 1) & 0xffff
            moved = loc if loc != len(words) else None
        elif g in ('ENTR', 'MAIN'):
            entries.append((a[0], moved if moved is not None else len(words), g + (' in data' if mode == 'D' else '')))
    if two_bank:
        return areas['P'] + [('|', 'data area')] + areas['D'], entries
    return words, entries


def main():
    o, r = image(sys.argv[1]), image(sys.argv[2])
    ok = True
    n = min(len(o[0]), len(r[0]))
    shown = 0
    for i in range(n):
        if o[0][i] != r[0][i]:
            ok = False
            if shown < int(sys.argv[3]) if len(sys.argv) > 3 else shown < 6:
                def fm(w):
                    return '%s %s' % (w[0], w[1] if isinstance(w[1], str) else '%06o' % w[1])
                print('  word %o (1-based %o): ours %s, real %s' % (i, i + 1, fm(o[0][i]), fm(r[0][i])))
                shown += 1
    if len(o[0]) != len(r[0]):
        ok = False
        print('  %o words, real %o' % (len(o[0]), len(r[0])))
    if o[1] != r[1]:
        ok = False
        print('  entries differ:\n   ours', o[1], '\n   real', r[1])
    print('SAME' if ok else 'DIFFERENT', sys.argv[1])
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
