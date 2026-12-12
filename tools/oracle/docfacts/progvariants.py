#!/usr/bin/env python3
# progvariants.py - make damaged copies of a real :PROG made by BRF-LINKER with
# DEBUG-MODE EXTENDED (header words 6 and 7 = 0 and 2; the debug part is at byte 40000H),
# to see what SINTRAN needs of that part when it starts the program (run in run C of
# docs/ndlink/measurements.md section 17).
#
#   progvariants.py IN.PROG OUTDIR
#
#   PDBGA.PROG   header words 6 and 7 set to 0, the part at 40000H left in the file
#   PDBGB.PROG   header kept, every byte from 40000H on set to 0
#   PDBGC.PROG   header kept, the file cut off at 40000H (no debug part at all)
#   PDBGD.PROG   header word 7 set to 7FFF hex (a large nonsense length), file as it was
import os
import sys

src, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
p = bytearray(open(src, "rb").read())
assert len(p) > 0x40000, "no debug part in the input"
w6 = (p[12] << 8) | p[13]
w7 = (p[14] << 8) | p[15]
print("input header words 6, 7: %06o %06o, length %d" % (w6, w7, len(p)))
a = bytearray(p)
a[12:16] = b"\0\0\0\0"
b = bytearray(p)
b[0x40000:] = bytes(len(p) - 0x40000)
c = bytearray(p[:0x40000])
d = bytearray(p)
d[14], d[15] = 0x7F, 0xFF
for name, data in (("PDBGA", a), ("PDBGB", b), ("PDBGC", c), ("PDBGD", d)):
    open(os.path.join(out, name + ".PROG"), "wb").write(data)
