#!/usr/bin/env python3
"""side.py LO HI BASE... - the words LO to HI (octal, 0-based word addresses of the loaded unit)
of each unit BASE (made by dis.sh: BASE.bin.kind and BASE.dis), with the kind of the word (P
plain, R relocatable, X name) and the disassembly. Give the real unit and ours one after the
other, and compare the two lists with the displacements and the words of the lists in mind
(lst.py does that match by instruction). Written in round nine."""
import sys
lo, hi = int(sys.argv[1], 8), int(sys.argv[2], 8)
def load(s):
    kinds = open(s + '.bin.kind').read().split('\n')
    dis = {}
    for l in open(s + '.dis'):
        f = l.rstrip('\n').split('\t')
        if not l.strip() or l.startswith(";"): continue
        a = int(l.split()[0], 8)
        dis[a] = f[1] if len(f) > 1 else ''
    return kinds, dis
for s in sys.argv[3:] or ['R']:
    kinds, dis = load(s)
    print('====', s)
    for a in range(lo, hi):
        if a < len(kinds):
            print('%06o  %-12s %s' % (a, kinds[a], dis.get(a, '')))
