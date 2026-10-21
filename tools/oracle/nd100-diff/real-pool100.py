#!/usr/bin/env python3
# pool.py FILE.CODE [OP] : words the program loads with OP * (default LDD), in order of first use,
# 4 words each (LDD) or 3 (LDF).
import re, sys
lines = open(sys.argv[1], errors="replace").read().split("\n")
op = sys.argv[2] if len(sys.argv) > 2 else "LDD"
n = 3 if op == "LDF" else 4
mem = {}
loads = []
rx = re.compile(r"^\s*(\d+)(\s+)(\d+) (.*)$")
for ln in lines:
    m = rx.match(ln + " ")
    if not m:
        continue
    if m.end(3) < 14:
        continue
    a = int(m.group(1), 8)
    v = int(m.group(3), 8)
    mem[a] = v
    if m.group(4).startswith(op + " * ") and (v & 0xFF) != 0:
        d = v & 0xFF
        if d >= 128:
            d -= 256
        loads.append(a + d)
loads = loads[0::2] if op == "LDD" else loads
seen = []
for t in loads:
    if t not in seen:
        seen.append(t)
for t in seen:
    print("%06o: " % t + " ".join("%06o" % mem.get(t + k, 0) for k in range(n)))
