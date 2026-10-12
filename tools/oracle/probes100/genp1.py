#!/usr/bin/env python3
"""genp1.py - writes the 32-bit probes of round five into the folder PROBE_DIR names (default tests/oracle100)."""
import os
P = os.environ.get('PROBE_DIR', 'tests/oracle100')


def w(name, decls, body, routines=''):
    lines = ['MODULE ' + name.lower(), 'INTEGER ARRAY : stack(0:300)'] + decls
    if routines:
        lines += routines.strip('\n').split('\n')
    lines += ['PROGRAM : main', 'INISTACK stack'] + body + ['ENDROUTINE', 'ENDMODULE']
    open(os.path.join(P, name + '.PLNC'), 'w').write('\n'.join(lines) + '\n')


def outs(stmts, var='c4', fmt='I11'):
    r = []
    for s in stmts:
        r.append(s)
        r.append("OUTPUT(1,'%s',%s)" % (fmt, var))
    return r


D4 = ['INTEGER4 : a4, b4, c4, d4', 'INTEGER : v, w', 'BOOLEAN : p']

# LF: constants on the right and on the left of + and -
w('LF', D4, ['100000 =: a4', '7 =: b4'] + outs([
    'a4 + 5 =: c4', 'a4 + 127 =: c4', 'a4 + 128 =: c4', 'a4 + 300 =: c4', 'a4 + 32768 =: c4',
    'a4 + 65535 =: c4', 'a4 + 65536 =: c4', 'a4 - 5 =: c4', 'a4 - 128 =: c4', 'a4 - 129 =: c4',
    'a4 - 300 =: c4', 'a4 - 70000 =: c4', '5 + a4 =: c4', '70000 + a4 =: c4', '5 - a4 =: c4',
    '70000 - a4 =: c4', 'a4 + 2 =: c4', '1 + a4 =: c4', '- a4 + b4 =: c4', 'a4 - (- b4) =: c4']))

# LG: relations - small constants, the jump when it holds, a relation as a value
w('LG', D4, ['100000 =: a4', '7 =: b4', '9 =: c4'] + outs([
    'IF b4 < 5 THEN 1 =: v ELSE 2 =: v ENDIF',
    'IF b4 > 300 THEN 1 =: v ELSE 2 =: v ENDIF',
    'IF a4 >< 0 THEN 1 =: v ELSE 2 =: v ENDIF',
    'IF a4 <= 0 THEN 1 =: v ELSE 2 =: v ENDIF',
    'IF a4 >= 0 THEN 1 =: v ELSE 2 =: v ENDIF',
    'IF 0 < a4 THEN 1 =: v ELSE 2 =: v ENDIF',
    'IF b4 >< 7 THEN 1 =: v ELSE 2 =: v ENDIF',
    'IF b4 <= -3 THEN 1 =: v ELSE 2 =: v ENDIF',
    'IF a4 < b4 OR v = 1 THEN 1 =: v ELSE 2 =: v ENDIF',
    'IF a4 > b4 AND b4 < c4 THEN 1 =: v ELSE 2 =: v ENDIF',
    'IF a4 = b4 OR b4 >< c4 THEN 1 =: v ELSE 2 =: v ENDIF',
    'IF NOT (a4 < b4) THEN 1 =: v ELSE 2 =: v ENDIF',
    'IF a4 + 1 > b4 - 1 THEN 1 =: v ELSE 2 =: v ENDIF',
    'IF a4 + b4 > c4 THEN 1 =: v ELSE 2 =: v ENDIF',
    'IF a4 > b4 + c4 THEN 1 =: v ELSE 2 =: v ENDIF',
    ], 'v', 'I4') + [
    'a4 < b4 =: p', "OUTPUT(1,'L4',p)", 'a4 = b4 =: p', "OUTPUT(1,'L4',p)",
    'a4 >= b4 =: p', "OUTPUT(1,'L4',p)",
    'DO WHILE b4 < c4', 'b4 + 1 =: b4', 'ENDDO', "OUTPUT(1,'I11',b4)",
    'DO', 'b4 - 1 =: b4', 'WHILE b4 > 3', 'ENDDO', "OUTPUT(1,'I11',b4)"])

# LH: multiply, divide, MOD with operands that are worked out; divide by 0
w('LH', D4, ['100000 =: a4', '7 =: b4', '9 =: d4'] + outs([
    '(a4 + 1) * b4 =: c4', 'a4 * (b4 + 1) =: c4', '(a4 + 1) * (b4 + 1) =: c4',
    'a4 * b4 + d4 =: c4', 'd4 + a4 * b4 =: c4', 'a4 / b4 * d4 =: c4', 'a4 - b4 * d4 =: c4',
    'a4 MOD (b4 + d4) =: c4', 'a4 * b4 / d4 =: c4', '3 * a4 =: c4', '100 / b4 =: c4',
    'a4 * a4 =: c4']) + ['0 =: b4'] + outs(['a4 / b4 =: c4', 'a4 MOD b4 =: c4',
    'a4 / 0 =: c4', '- a4 / b4 =: c4']))

# LI: what is remembered of the pair A,D
w('LN', D4 + ['INTEGER4 : e4'], [
    '100000 =: a4', 'a4 =: b4', 'a4 + 1 =: c4', "OUTPUT(1,'I11',c4)",
    '5 =: a4 =: b4', "OUTPUT(1,'I11',b4)",
    'a4 + b4 =: c4', 'c4 + 1 =: d4', "OUTPUT(1,'I11',d4)",
    'a4 =: c4', 'c4 =: d4', 'c4 + a4 =: e4', "OUTPUT(1,'I11',e4)",
    'a4 =: c4', 'b4 + c4 =: e4', "OUTPUT(1,'I11',e4)",
    'a4 =: c4', 'c4 - b4 =: e4', "OUTPUT(1,'I11',e4)",
    'a4 =: c4', 'b4 - c4 =: e4', "OUTPUT(1,'I11',e4)",
    'a4 =: c4', 'IF c4 > b4 THEN 1 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'a4 =: c4', 'IF b4 > c4 THEN 1 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF a4 > b4 THEN 6 =: c4 ELSE 7 =: c4 ENDIF', 'c4 + 1 =: d4', "OUTPUT(1,'I11',d4)",
    'a4 + b4 =: c4', 'a4 + b4 =: d4', "OUTPUT(1,'I11',d4)",
    'a4 =: c4', 'c4 * b4 =: e4', "OUTPUT(1,'I11',e4)",
    'a4 =: c4', 'b4 * c4 =: e4', "OUTPUT(1,'I11',e4)",
    'a4 =: c4', 'c4 CONVERT INTEGER =: v', 'c4 + 1 =: d4', "OUTPUT(1,'I11',d4)",
    '3 =: v', 'v =: a4', 'v + 1 =: w', 'a4 + 1 =: d4', "OUTPUT(1,'I11',d4)",
    'a4 =: c4', "OUTPUT(1,'I11',c4)",
    'a4 =: c4', '- c4 =: d4', "OUTPUT(1,'I11',d4)",
    '0 =: a4', '0 =: b4', 'a4 =: c4', "OUTPUT(1,'I11',c4)"])

# LJ: between 16 and 32 bits
w('LJ', D4 + ['INTEGER RANGE (0:65535) : u', 'INTEGER RANGE (0:100000) : r4',
               'INTEGER RANGE (-70000:70000) : s4'], [
    '-300 =: w', '70000 =: a4', '60000 =: u'] + outs([
    'a4 CONVERT INTEGER =: v', 'w + 1 =: c4', 'a4 + w * 2 =: c4', 'w * 2 + a4 =: c4',
    '(a4 + a4) CONVERT INTEGER =: v', 'a4 CONVERT INTEGER + 1 =: v',
    'w - a4 =: c4', 'a4 - w =: c4', 'u - a4 =: c4', 'a4 * w =: c4', 'w * a4 =: c4',
    'a4 / w =: c4', 'w / a4 =: c4', 'w =: v =: c4', 'u + u =: c4', 'w + u =: c4',
    ]) + ['IF w < a4 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF u > a4 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'IF a4 = w + 1 THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    '90000 =: r4', 'r4 + 1 =: r4', "OUTPUT(1,'I11',r4)",
    '-60000 =: s4', 's4 + r4 =: c4', "OUTPUT(1,'I11',c4)",
    'a4 CONVERT INTEGER =: w', "OUTPUT(1,'I8',w)"])

# LK: parameters, values, locals, records, pointers, array elements
RT = '''
TYPE rt = RECORD
  INTEGER : ca
  INTEGER4 : c4
  INTEGER : cb
  INTEGER4 : e4
ENDRECORD
rt : r1
rt POINTER : rp
INTEGER4 ARRAY : la(1:4)
INTEGER4 ARRAY : lz(0:3)
ROUTINE VOID,INTEGER4 (INTEGER4, INTEGER4) : add4(p, q)
  INTEGER4 : t
  0 =: t
  p + q + t RETURN
ENDROUTINE
ROUTINE INTEGER4,INTEGER4 : twice
  @ + @ RETURN
ENDROUTINE
ROUTINE INTEGER4,INTEGER (INTEGER) : low(n)
  INTEGER4 : t
  @ =: t
  t CONVERT INTEGER + n RETURN
ENDROUTINE
ROUTINE VOID,INTEGER4 (INTEGER4 ARRAY) : sum(arr)
  INTEGER : k
  INTEGER4 : s
  0 =: s
  FOR k IN MININDEX(arr,1):MAXINDEX(arr,1) DO
    s + arr(k) =: s
  ENDFOR
  s RETURN
ENDROUTINE
'''
w('LK', ['INTEGER4 : a4, b4, x4, d4', 'INTEGER : v, w', 'INTEGER : i'], [
    'INTEGER4 : m4',
    '100000 =: a4', '7 =: b4', '2 =: i',
    'add4(a4, 5) + 1 =: x4', "OUTPUT(1,'I11',x4)",
    'add4(a4 + 1, b4 - 1) =: x4', "OUTPUT(1,'I11',x4)",
    '(a4 + 1) twice =: x4', "OUTPUT(1,'I11',x4)",
    'a4 low(3) =: v', "OUTPUT(1,'I8',v)",
    'add4(0, b4) =: m4', 'm4 + 1 =: m4', "OUTPUT(1,'I11',m4)",
    'add4(a4 twice, add4(b4, 1)) =: x4', "OUTPUT(1,'I11',x4)",
    'a4 =: r1.c4', 'r1.c4 + 1 =: r1.e4', "OUTPUT(1,'I11',r1.e4)",
    'ADDR(r1) =: rp', 'rp.e4 + rp.c4 =: x4', "OUTPUT(1,'I11',x4)",
    'b4 =: rp.c4', "OUTPUT(1,'I11',rp.c4)",
    'a4 =: la(i + 1)', 'la(i + 1) + 1 =: la(i)', "OUTPUT(1,'I11',la(i))",
    'b4 =: la(1) =: la(4)', 'sum(la) =: x4', "OUTPUT(1,'I11',x4)",
    'a4 =: lz(0)', 'lz(0) =: lz(i)', 'lz(i) + lz(0) =: lz(3)', "OUTPUT(1,'I11',lz(3))",
    'FOR i IN 1:3 DO', 'la(i) + 1 =: la(i + 1)', 'ENDFOR', "OUTPUT(1,'I11',la(4))",
    'IF la(i - 1) > lz(0) THEN 1 =: v ELSE 2 =: v ENDIF', "OUTPUT(1,'I4',v)",
    'la(2) * lz(3) =: x4', "OUTPUT(1,'I11',x4)"], RT)
