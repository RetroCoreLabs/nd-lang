#!/usr/bin/env python3
"""genp4.py - 32-bit probes of round five, third set: what the model of the operands
predicts for shapes it was not built from, the edges of the small constants, operators
inside arguments, values that are never negative."""
from genp1 import w, outs

RT = '''
TYPE rt = RECORD
  INTEGER : ca
  INTEGER4 : c4
  INTEGER4 : e4
ENDRECORD
rt : r1
INTEGER4 ARRAY : la(1:4)
ROUTINE VOID,INTEGER4 (INTEGER4) : same(p)
  p RETURN
ENDROUTINE
ROUTINE VOID,INTEGER4 (INTEGER4, INTEGER4) : add4(p, q)
  p + q RETURN
ENDROUTINE
'''
w('LR', ['INTEGER4 : a4, b4, x4', 'INTEGER : v, i'], [
    '100000 =: a4', '7 =: b4', '2 =: i',
    'a4 =: la(1) =: la(2) =: la(3) =: r1.c4 =: r1.e4'] + outs([
    '5 + (a4 + b4) =: x4', '70000 + (a4 + b4) =: x4', '5 - (a4 + b4) =: x4',
    'r1.c4 + (a4 + 1) =: x4', 'la(i) + same(b4) =: x4', '(a4 + 1) + la(i) =: x4',
    '127 + a4 =: x4', '128 + a4 =: x4', '-128 + a4 =: x4', '-129 + a4 =: x4',
    'a4 - (-127) =: x4', 'a4 - (-128) =: x4', 'a4 - 0 =: x4', 'a4 + 0 =: x4',
    'add4(a4, a4 * b4) =: x4', 'add4(a4 * b4, b4) =: x4', 'a4 * b4 * b4 =: x4',
    'a4 * (b4 * b4) =: x4', 'la(i) / la(i + 1) =: x4', 'r1.c4 MOD b4 =: x4',
    '5 + la(i) =: x4', 'a4 =: b4 =: la(i)',
    ], 'x4') + [
    "OUTPUT(1,'I11',a4 * b4)", "OUTPUT(1,'I11',a4 + b4)", "OUTPUT(1,'I11',same(a4))",
    'IF b4 > 127 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF b4 > 128 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF b4 > -128 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF b4 > -129 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF a4 * b4 > b4 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF same(a4) = same(b4) THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    ], RT)

# LT: 32-bit values that are never negative, and 16-bit ones against values with sign
w('LT', ['INTEGER RANGE (0:100000) : r4, q4', 'INTEGER RANGE (0:65535) : u, u2',
         'INTEGER : v, w', 'INTEGER4 : a4, x4'], [
    '90000 =: r4', '7 =: q4', '60000 =: u', '3 =: u2', '-5 =: w', '100000 =: a4'] + outs([
    'r4 / q4 =: x4', 'r4 MOD q4 =: x4', 'r4 * q4 =: x4', 'r4 / 7 =: x4', 'a4 / q4 =: x4',
    'r4 / a4 =: x4', 'u / w =: x4', 'u * u2 =: x4', 'u / u2 =: x4', 'u - u2 =: x4',
    ], 'x4') + [
    'IF r4 > q4 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF r4 > a4 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF r4 = 0 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF r4 < 5 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF u > w THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF w < u THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF u > a4 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'r4 =: w', "OUTPUT(1,'I8',w)",
    'r4 + 1 =: w', "OUTPUT(1,'I8',w)",
    'u + r4 =: w', "OUTPUT(1,'I8',w)",
    ])
