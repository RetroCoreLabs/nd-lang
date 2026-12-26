#!/usr/bin/env python3
"""cmp.py LIST BIN BASE - our mac -L listing against a carved segment, word by word.
Prints every listed word: address, ours, image, '=' or '*', and the statement."""
import re, struct, sys
lst, binf, base = sys.argv[1], sys.argv[2], int(sys.argv[3], 8)
b = open(binf, "rb").read()
img = struct.unpack(">%dH" % (len(b) // 2), b)
row = re.compile(r"^(\S+)\s+([0-7]{6})  ((?:[0-7]{6} )*[0-7]{6})?")
eq = ne = 0
for line in open(lst):
    m = row.match(line)
    if not m or not m.group(3):
        continue
    a = int(m.group(2), 8)
    stmt = line[100:].rstrip() if len(line) > 100 else ""
    for k, w in enumerate(m.group(3).split()):
        o = int(w, 8)
        i = img[a + k - base]
        ok = o == i
        eq += ok
        ne += not ok
        print("%06o %06o %06o %s %s" % (a + k, o, i, "=" if ok else "*", stmt if k == 0 else ""))
print("equal %d different %d" % (eq, ne))
