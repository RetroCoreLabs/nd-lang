#!/usr/bin/env python3
"""monscan.py DOMAIN LINKLOG - list every monitor call instruction in the program segment
of a linked ND-500 domain, with the library module it lies in.

    python3 tools/chat/monscan.py OCHAT.DOM OCHAT.link.log

LINKLOG is what "ndlink -v ... > LINKLOG 2>&1" printed while it made DOMAIN (its lines
"NAME: a.out object loaded at program NB" and "LIB.NRF: module at XH loaded at program NB,
data NB: NAME is ..."; src/ndtools/ndlink/link.c). The program segment is found from the domain
header (base and size at byte 0x28C).

Two ways, compared with each other:
  1. the bytes B5 CF F8 00 hh ll (CALLG with a 32-bit direct address in segment 31);
  2. every other F8 00 pair, with the bytes around it, to see what the first way misses
     (data, or a call written another way).
"""
import re
import struct
import sys

dom, linklog = sys.argv[1], sys.argv[2]
d = open(dom, "rb").read()
lb, sz = struct.unpack(">II", d[0x28C:0x294])
prog = d[lb:lb + sz]

# modules, by program address
mods = []
for line in open(linklog, errors="replace"):
    m = re.search(r"([^/ :]+): a\.out object loaded at program ([0-7]+)B", line)
    if m:
        mods.append((int(m.group(2), 8), m.group(1), "(program)"))
        continue
    m = re.search(r"([^/ :]+)\.NRF: module at \w+ loaded at program ([0-7]+)B, data [0-7]+B: (\S+) is", line)
    if m:
        mods.append((int(m.group(2), 8), m.group(1), m.group(3)))
        continue
    m = re.search(r"([^/ :]+)\.NRF: .*loaded at program ([0-7]+)B", line)
    if m:
        mods.append((int(m.group(2), 8), m.group(1), "?"))
mods.sort()


def module_of(addr):
    best = ("?", "?")
    for a, lib, name in mods:
        if a <= addr:
            best = (lib, name)
        else:
            break
    return best


hits = []
for m in re.finditer(rb"\xB5\xCF\xF8\x00(..)", prog, re.S):
    n = struct.unpack(">H", m.group(1))[0]
    hits.append((m.start(), n))

# any other mention of F8 00 as the top of a 32-bit value, to see what the first way misses
other = []
for m in re.finditer(rb"\xF8\x00(..)", prog, re.S):
    if m.start() >= 2 and prog[m.start() - 2:m.start()] == b"\xB5\xCF":
        continue
    other.append((m.start(), struct.unpack(">H", m.group(1))[0], prog[max(0, m.start() - 4):m.start() + 4].hex()))

print("program segment: %d bytes" % sz)
print("CALLG #F800nnnn found: %d" % len(hits))
per = {}
for off, n in hits:
    lib, name = module_of(off)
    per.setdefault(n, []).append((lib, name, off))
for n in sorted(per):
    where = sorted(set("%s:%s" % (lib, name) for lib, name, _ in per[n]))
    print("MON %4oB  x%-3d %s" % (n, len(per[n]), ", ".join(where)))
print("other places with F8 00 as two bytes (not behind B5 CF): %d" % len(other))
for off, n, ctx in other[:40]:
    lib, name = module_of(off)
    print("   at %oB  value %oB  bytes %s  in %s:%s" % (off, n, ctx, lib, name))
