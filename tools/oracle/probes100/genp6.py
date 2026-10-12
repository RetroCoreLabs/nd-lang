#!/usr/bin/env python3
"""genp6.py - round five: the limit of a list whose oldest word is a constant pair (QP1)
against a single constant (QP2); values that are never negative (LU); LQ again without
the WRITE parameter that is an element (that is LS now)."""
import os
import re
from genp1 import w, outs, P

names = []


def qp(name, first):
    """a list is written 124 words past the call of 5INIT; some words behind it `first`
    makes the oldest word of the next list; then SAA / STA pairs."""
    body = ['1 =: v'] * 66 + first + ['1 =: v'] * 70
    lines = ['MODULE ' + name.lower(), 'INTEGER ARRAY : stack(0:300)',
             'INTEGER4 : a4', 'INTEGER : v, w, x', 'PROGRAM : main', 'INISTACK stack'] + body + [
             "OUTPUT(1,'I4',v)", 'ENDROUTINE', 'ENDMODULE']
    open(os.path.join(P, name + '.PLNC'), 'w').write('\n'.join(lines) + '\n')
    names.append(name)


qp('QP1', ['100000 =: a4'])
qp('QP2', ['300 =: x'])
qp('QP3', ['0 =: w', '100000 =: a4'])
qp('QP4', ['0 =: w', '300 =: x'])

w('LU', ['INTEGER RANGE (0:100000) : r4, q4', 'INTEGER RANGE (0:65535) : u, u2',
         'INTEGER RANGE (0:255) : b, b2', 'INTEGER : v, w', 'INTEGER4 : a4, x4'], [
    '90000 =: r4', '7 =: q4', '60000 =: u', '3 =: u2', '-5 =: w', '100000 =: a4',
    '200 =: b', '9 =: b2'] + outs([
    'w / u =: v', 'u MOD w =: v', 'w MOD u =: v', 'u MOD u2 =: v', 'u MOD 7 =: v',
    'b / w =: v', 'b MOD w =: v', 'b MOD 7 =: v', 'w / b =: v', 'b / b2 =: v',
    'b MOD b2 =: v', 'u / 7 =: v', 'w MOD 7 =: v',
    ], 'v', 'I7') + [
    'IF r4 <= q4 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF r4 >= q4 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF r4 >< q4 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF r4 > 0 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF r4 < 0 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF r4 >= 0 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF r4 <= 0 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF r4 >< 0 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF a4 < r4 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF r4 + 1 > q4 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF 5 < r4 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    ])
names.append('LU')

# LQ without "wr(la(1), r1.c4)", which our front end refuses; that statement is LS
src = open(os.path.join(P, 'LQ.PLNC')).read()
if 'wr(la(1), r1.c4)' in src:
    lq = re.sub(r"wr\(la\(1\), r1\.c4\)\nOUTPUT\(1,'I11',la\(1\)\)\nOUTPUT\(1,'I11',r1\.c4\)\n", '', src)
    assert lq != src
    open(os.path.join(P, 'LQ.PLNC'), 'w').write(lq)
    ls = src.replace('MODULE lq', 'MODULE ls')
    keep = []
    for line in ls.split('\n'):
        keep.append(line)
    open(os.path.join(P, 'LS.PLNC'), 'w').write(ls)
names += ['LQ', 'LS']
print(' '.join(names))
