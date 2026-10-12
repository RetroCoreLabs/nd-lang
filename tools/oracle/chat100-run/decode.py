#!/usr/bin/env python3
"""decode.py LOG [FROM-MARK] - print a captured terminal session in a readable form:
every cursor address on a line of its own, line-drawing characters and runs of blanks dropped."""
import re
import sys

d = open(sys.argv[1], "rb").read()
if len(sys.argv) > 2:
    i = d.find(sys.argv[2].encode())
    if i >= 0:
        d = d[i:]
t = re.sub(rb"\x1b\[(\d+);(\d+)H", lambda m: b"\n<%s,%s>" % (m.group(1), m.group(2)), d)
t = re.sub(rb"\x0e[a-z]\x0f", b"", t)
t = re.sub(rb" {4,}", b" ~ ", t)
t = t.replace(b"\r", b"")
for line in t.split(b"\n"):
    line = line.strip()
    if re.fullmatch(rb"<\d+,\d+>( ~)*", line) or re.fullmatch(rb"<\d+,\d+>-+", line):
        continue
    if line:
        print(line.decode("latin-1")[:170])
