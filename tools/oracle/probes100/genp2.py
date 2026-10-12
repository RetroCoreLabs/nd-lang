#!/usr/bin/env python3
"""genp2.py - 32-bit probes of round five, second set: which operand goes where."""
import os
from genp1 import w, outs, D4

RT = '''
TYPE rt = RECORD
  INTEGER : ca
  INTEGER4 : c4
  INTEGER4 : e4
ENDRECORD
rt : r1
INTEGER4 ARRAY : la(1:4)
ROUTINE VOID,INTEGER4 (INTEGER4) : same(p)
  IF p = 0 THEN 0 RETURN ENDIF
  IF p < 0 THEN 5 RETURN ENDIF
  p RETURN
ENDROUTINE
ROUTINE VOID,VOID (INTEGER4 WRITE, INTEGER4 READ WRITE) : wr(a, b)
  INTEGER4 : t
  b =: t
  77777 =: a
  t + 1 =: b
ENDROUTINE
'''
w('LQ', ['INTEGER4 : a4, b4, x4, d4', 'INTEGER : v, i'], [
    'INTEGER4 : m4, n4',
    '100000 =: a4', '7 =: b4', '9 =: d4', '2 =: i', '11 =: m4', '13 =: n4',
    'a4 =: la(1) =: la(2) =: la(3) =: r1.c4 =: r1.e4'] + outs([
    '(a4 + 1) + (b4 + 2) =: x4', '(a4 + b4) - 5 =: x4', '(a4 + b4) + 5 =: x4',
    '(a4 + b4) * 5 =: x4', '(a4 + b4) - d4 =: x4', '(a4 + b4) + d4 =: x4',
    'r1.c4 + la(i) =: x4', 'a4 + la(i) =: x4', 'la(i) + a4 =: x4', 'a4 + r1.c4 =: x4',
    'r1.c4 + a4 =: x4', 'a4 + la(1) =: x4', 'la(1) + a4 =: x4', 'm4 + a4 =: x4',
    'a4 + m4 =: x4', 'm4 + n4 =: x4', 'a4 + (-5) =: x4', 'a4 - 127 =: x4',
    'a4 - (-5) =: x4', 'a4 + 65537 =: x4', 'la(i) - b4 =: x4', 'b4 - la(i) =: x4',
    'la(i) - la(1) =: x4', 'm4 - n4 =: x4', 'a4 + same(b4) =: x4', 'same(b4) + a4 =: x4',
    'same(a4) - same(b4) =: x4', 'm4 + la(i) =: x4', 'la(i) + la(i + 1) =: x4',
    'r1.c4 - r1.e4 =: x4', '- la(i) =: x4', 'la(i) * b4 =: x4', 'b4 * la(i) =: x4',
    ], 'x4') + [
    'IF a4 + b4 > 5 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF b4 > -200 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF la(i) = 0 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF la(i) > b4 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF b4 > la(i) THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF m4 < n4 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF same(b4) = b4 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    '0 =: la(i)', "OUTPUT(1,'I11',la(2))",
    '5 =: la(i + 1)', "OUTPUT(1,'I11',la(3))",
    'la(1) =: la(i)', "OUTPUT(1,'I11',la(2))",
    'wr(m4, n4)', "OUTPUT(1,'I11',m4)", "OUTPUT(1,'I11',n4)",
    'wr(la(1), r1.c4)', "OUTPUT(1,'I11',la(1))", "OUTPUT(1,'I11',r1.c4)",
    'same(la(i)) =: la(i + 1)', "OUTPUT(1,'I11',la(3))",
    'same(0) =: x4', "OUTPUT(1,'I11',x4)",
    'same(-7) =: x4', "OUTPUT(1,'I11',x4)",
    'same(v) =: x4', "OUTPUT(1,'I11',x4)",
    'a4 =: m4', 'm4 =: n4', 'm4 + 1 =: x4', "OUTPUT(1,'I11',x4)",
    'v =: m4', "OUTPUT(1,'I11',m4)",
    ], RT)
