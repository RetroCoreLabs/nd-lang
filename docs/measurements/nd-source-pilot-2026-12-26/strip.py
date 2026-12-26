#!/usr/bin/env python3
"""strip.py - take the % comments off a unit made by tools/npl/clean-unit.py (stdin -> stdout).
A % inside a "..." or '...' string is kept. Lines that are only a comment become empty lines,
so line numbers stay the same as the cleaned unit."""
import sys
for line in sys.stdin.read().split("\n"):
    out = []
    q = None
    for c in line:
        if q:
            out.append(c)
            if c == q:
                q = None
            continue
        if c in "\"'":
            q = c
        elif c == "%":
            break
        out.append(c)
    print("".join(out).rstrip())
