#!/usr/bin/env python3
"""order.py CODEFILE name1 name2 ... - from the entry code of the first routine of a real
.CODE listing (COPY SB DA, AAA.. STA ,B d ...) say in which order the arrays were placed.
The pointer words are given out in declaration order starting after the parameter and the
value word: the k-th name has the k-th word. Names are the declaration order.

Written in round ten to read the order in which PLANC-100 F places the arrays of a routine
(docs/be-nd100/data-patterns.md 2.15: a hash of the NAME, not the order of declaration): the
.CODE file is what the linker's LIST-BRF-CODE writes for a probe run by planc100-oracle.sh.
ORD_FIRST (octal, default 170) is the stack-element word of the first pointer."""
import re
import sys

code = open(sys.argv[1], errors='replace').read().split('\n')
names = sys.argv[2:]
# the first COPY SB DA after a COPY AD1 SL DX
i = next(k for k, l in enumerate(code) if 'COPY SB DA' in l)
seq = []
k = i + 1
while k < len(code):
    l = code[k]
    m = re.search(r'STA ,B - (\d+)', l)
    a = re.search(r'AAA (- )?(\d+)', l)
    if m:
        seq.append(int(m.group(1), 8))
    elif 'LDA ,B - 172' in l:
        break
    k += 1
# pointer word displacement of the first name: find the lowest -d used among the STAs
# words are -170 (first name) ... in declaration order but the value word comes first
# for a routine with a parameter and an out-value: n at -172, value at -171
import os
first = int(os.environ.get("ORD_FIRST", "170"), 8)
out = []
for d in seq:
    out.append(names[first - d] if 0 <= first - d < len(names) else '?%o' % d)
print(' '.join(out))
