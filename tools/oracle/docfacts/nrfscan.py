#!/usr/bin/env python3
# nrfscan.py - list the modules of an NRF file whose END group carries a checksum
# (NL = 2): where the module starts, the stored checksum, the plain 16-bit sum of the bytes
# from the BEG control byte to the END control byte, and the first names the module defines.
# Used by the doc-fact checks (docs/ndlink/measurements.md section 17, bug 3) to find a library
# module to damage.   usage: nrfscan.py FILE.NRF
#
# Group layout (docs/ndlink/measurements.md): control byte = number * 8 + NL, NL numeric
# bytes, then a symbolic field (length byte + characters) for the numbers that have one.
# LDN (33 octal) is different: its numeric bytes are a COUNT and that many raw bytes follow.
import sys

d = open(sys.argv[1], 'rb').read()
SYM = {0o4, 0o5, 0o6, 0o7, 0o10, 0o11, 0o12, 0o13, 0o17, 0o30, 0o31}
i = 0
beg = None
defs = []
while i < len(d):
    c = d[i]
    num = c >> 3
    nl = c & 7
    st = i
    if num == 0o1:
        beg = i
        defs = []
    i += 1
    if num == 0o33:
        cnt = int.from_bytes(d[i:i + nl], 'big')
        i += nl + cnt
        continue
    val = d[i:i + nl]
    i += nl
    if num in SYM:
        sl = d[i]
        sym = d[i + 1:i + 1 + sl]
        i += 1 + sl
        if num in (0o5, 0o10):
            defs.append(sym.decode('latin1'))
    if num == 0o2 and nl == 2:
        s = sum(d[beg:st + 1]) & 0xffff
        print("END at %X beg %X stored %s plain %04X defs %s" % (st, beg, val.hex(), s, defs[:4]))
    if num == 0o26:
        break
