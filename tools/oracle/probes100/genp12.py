#!/usr/bin/env python3
"""genp12.py - what stopped the chat client and server behind handlers and MONITOR_CALL
(BUGS.md nd100 D23): each construct alone in a small probe, one thing varied per line.

  WO1  the word operators AND, OR, XOR between 16-bit values: a constant that fits an
       instruction and one that does not, a data-element, a local and a parameter, a
       value that is worked out on either side, the operand already in A or in T
  WO2  the same with a BYTE and with an array element
  WO3  measured, not built: a BYTES element as the right operand
  SA1  a part of an array, "name(lo:hi)", as an argument
  FI1  a value stored into a whole BYTES (FI2, FI3, FI4: the count word of the loop)
  DP1  data-elements declared between the routines
  PQ1  the word of 5LEAV at the end of a routine behind a list in the middle
  PQ2  the routine histOpen of the chat server: a word of 5LEAV that nothing uses
       (open: BUGS.md nd100 D36)
  RM1  A is still known behind a load of T through X
  RM2  X is still known behind the label in the middle of a condition with AND and OR
"""
import os
from genp1 import P


def w(name, text):
    lines = [l for l in text.split('\n')]
    while lines and lines[0] == '':
        lines.pop(0)
    while lines and lines[-1] == '':
        lines.pop()
    open(os.path.join(P, name + '.PLNC'), 'w').write('\n'.join(lines) + '\n')


def outs(names):
    return '\n'.join("OUTPUT(1,'I7',%s)" % n for n in names)


w('WO1', """
MODULE wo1
INTEGER ARRAY : stack(0:300)
INTEGER : x, m, y, z
ROUTINE VOID, INTEGER (INTEGER, INTEGER) : loc(p, q)
  INTEGER : c
  p AND q =: c
  c AND m =: c
  c OR q =: c
  c XOR p =: c
  c AND 127 =: c
  c RETURN
ENDROUTINE
PROGRAM : main
INISTACK stack
1234 =: x
255 =: m
x AND 127 =: y
""" + outs(['y']) + """
x AND 300 =: y
""" + outs(['y']) + """
x AND m =: y
""" + outs(['y']) + """
x OR 7 =: y
""" + outs(['y']) + """
x OR 300 =: y
""" + outs(['y']) + """
x OR m =: y
""" + outs(['y']) + """
x XOR 7 =: y
""" + outs(['y']) + """
x XOR 300 =: y
""" + outs(['y']) + """
x XOR m =: y
""" + outs(['y']) + """
(x + 1) AND m =: y
""" + outs(['y']) + """
x AND (m + 1) =: y
""" + outs(['y']) + """
(x + 1) OR (m - 1) =: y
""" + outs(['y']) + """
(x + 1) XOR (m - 1) =: y
""" + outs(['y']) + """
7 AND x =: y
""" + outs(['y']) + """
x =: z
z AND m =: y
m AND z =: y
""" + outs(['y']) + """
x / m =: z
z OR m =: y
""" + outs(['y']) + """
x AND -1 =: y
x AND 0 =: z
""" + outs(['y', 'z']) + """
loc(1023, 4660) =: y
""" + outs(['y']) + """
IF (x AND 2) = 2 THEN
  1 =: y
ENDIF
IF (x AND m) >< 0 THEN
  2 =: z
ENDIF
""" + outs(['y', 'z']) + """
ENDROUTINE
ENDMODULE
""")

w('WO2', """
MODULE wo2
INTEGER ARRAY : stack(0:300)
INTEGER : x, m, y, i
BYTE : b
INTEGER ARRAY : ia(0:4)
BYTES : bs(0:5) := 'abcdef'
ROUTINE VOID, VOID (INTEGER, INTEGER) : put(dev, value)
  BYTE : lb
  value AND 127 =: lb
  lb + dev =: y
ENDROUTINE
PROGRAM : main
INISTACK stack
1234 =: x
255 =: m
2 =: i
77 =: ia(2)
x AND 127 =: b
""" + outs(['b']) + """
b AND 15 =: y
""" + outs(['y']) + """
x AND ia(i) =: y
""" + outs(['y']) + """
ia(i) AND m =: y
""" + outs(['y']) + """
bs(i) AND 95 =: y
""" + outs(['y']) + """
put(3, 300)
""" + outs(['y']) + """
ENDROUTINE
ENDMODULE
""")

# measured, not built (BUGS.md nd100 D33): a BYTES element as the right operand
w('WO3', """
MODULE wo3
INTEGER ARRAY : stack(0:300)
INTEGER : x, y, i
BYTES : bs(0:5) := 'abcdef'
PROGRAM : main
INISTACK stack
1234 =: x
2 =: i
x OR bs(i) =: y
""" + outs(['y']) + """
x AND bs(i + 1) =: y
""" + outs(['y']) + """
ENDROUTINE
ENDMODULE
""")
w('SA1', """
MODULE sa1
INTEGER ARRAY : stack(0:300)
INTEGER : n, lo, r
BYTES : bs(0:15) := 'abcdefghijklmnop'
BYTES : b1(1:6) := 'uvwxyz'
INTEGER ARRAY : ia(0:9)
ROUTINE VOID, INTEGER (BYTES) : len(s)
  MAXINDEX(s,1) - MININDEX(s,1) + 1 RETURN
ENDROUTINE
ROUTINE VOID, INTEGER (BYTES) : lowest(s)
  MININDEX(s,1) RETURN
ENDROUTINE
ROUTINE VOID, INTEGER (BYTES, BYTES) : both(s, t)
  MAXINDEX(s,1) * 100 + MAXINDEX(t,1) RETURN
ENDROUTINE
ROUTINE VOID, INTEGER (INTEGER ARRAY) : suma(a)
  a(MININDEX(a,1)) + MAXINDEX(a,1) RETURN
ENDROUTINE
ROUTINE VOID, INTEGER (BYTES, INTEGER) : inner(s, k)
  len(s(0:k)) RETURN
ENDROUTINE
PROGRAM : main
INISTACK stack
7 =: n
2 =: lo
40 =: ia(2)
len(bs(0:10)) =: r
""" + outs(['r']) + """
len(bs(0:n - 1)) =: r
""" + outs(['r']) + """
len(bs(0:n)) =: r
""" + outs(['r']) + """
len(bs(lo:n - 1)) =: r
""" + outs(['r']) + """
lowest(bs(lo:n - 1)) =: r
""" + outs(['r']) + """
len(bs(lo + 1:15)) =: r
""" + outs(['r']) + """
len(bs(2:300)) =: r
""" + outs(['r']) + """
both(bs(0:n - 1), bs(0:lo)) =: r
""" + outs(['r']) + """
suma(ia(2:4)) =: r
""" + outs(['r']) + """
inner(bs, 3) =: r
""" + outs(['r']) + """
len(b1(1:n - 2)) =: r
""" + outs(['r']) + """
ENDROUTINE
ENDMODULE
""")

w('FI1', """
MODULE fi1
INTEGER ARRAY : stack(0:300)
INTEGER : x, i
BYTES : one(0:0)
BYTES : two(0:1)
BYTES : five(0:4)
BYTES : buf(0:9) := 'ABCDEFGHIJ'
PROGRAM : main
INISTACK stack
2 =: i
buf(i) =: one
OUTPUT(1,'A1',one)
buf(i + 1) =: one
OUTPUT(1,'A1',one)
buf(4) =: one
OUTPUT(1,'A1',one)
75 =: x
x =: one
OUTPUT(1,'A1',one)
72 =: one
OUTPUT(1,'A1',one)
x =: two
OUTPUT(1,'A2',two)
72 =: five
OUTPUT(1,'A5',five)
buf(i) =: five
OUTPUT(1,'A5',five)
x + 1 =: one
OUTPUT(1,'A1',one)
ENDROUTINE
ENDMODULE
""")
FI_HEAD = """
INTEGER ARRAY : stack(0:300)
INTEGER : x, i
BYTES : one(0:0)
BYTES : buf(0:9) := 'ABCDEFGHIJ'
PROGRAM : main
INISTACK stack
2 =: i
"""
FI_TAIL = """
OUTPUT(1,'A1',one)
ENDROUTINE
ENDMODULE
"""
# the count word of the stack element: one store of a constant (FI2), one of a value
# that is worked out (FI3), and a value that waits behind such a store (FI4)
w('FI2', "MODULE fi2" + FI_HEAD + "72 =: one" + FI_TAIL)
w('FI3', "MODULE fi3" + FI_HEAD + "buf(i) =: one" + FI_TAIL)
w('FI4', "MODULE fi4" + FI_HEAD + "buf(i) =: one\n(i + 1) - (x - 2) =: x\n72 =: one\n"
                                  "(i + 3) - (x - 4) =: x" + FI_TAIL)
# data-elements of the module declared between the routines and in front of the main
# program: where they lie in the object
w('DP1', """
MODULE dp1
INTEGER ARRAY : stack(0:300)
INTEGER : a := 1
ROUTINE VOID, INTEGER : r1
  a + 10 RETURN
ENDROUTINE
INTEGER : b := 2
BYTES : t1 := 'text one'
ROUTINE VOID, INTEGER : r2
  a + b RETURN
ENDROUTINE
INTEGER : c := 3
INTEGER ARRAY : arr(1:3)
BYTES : odd(1:3) := 'xyz'
ROUTINE VOID, INTEGER (INTEGER) : r3(p)
  p + c RETURN
ENDROUTINE
INTEGER : d := 4
PROGRAM : main
INISTACK stack
7 =: arr(2)
""" + outs(['r1', 'r2', 'r3(5)', 'd', 'arr(2)']) + """
OUTPUT(1,'A8',t1)
OUTPUT(1,'A3',odd)
ENDROUTINE
ENDMODULE
""")
# the word of 5LEAV at the end of a routine whose first list, in the middle, has one
# already: an early RETURN, 130 words of statements, and then (a) a RETURN with a value as
# the last statement, (b) ENDROUTINE alone, (c) a RETURN without a value, (d) as (a) with
# a handler in between
PQ_FILL = '\n'.join(['  g + %d =: h\n  h + %d =: g' % (200 + k, 300 + k) for k in range(34)])
PQ_HEAD = """
ROUTINE VOID, INTEGER (INTEGER) : %s(t)
  IF t < 1 THEN
    0 RETURN
  ENDIF
"""
w('PQ1', """
MODULE pq1
INTEGER ARRAY : stack(0:300)
INTEGER : g, h, cnt
ROUTINE VOID, INTEGER (INTEGER) : mayfail(p)
  IF p > 5 THEN p ERRETURN ENDIF
  p + 1 RETURN
ENDROUTINE
""" + PQ_HEAD % 'qa' + PQ_FILL + """
  g RETURN
ENDROUTINE
ROUTINE VOID, VOID (INTEGER) : qb(t)
  IF t < 1 THEN
    RETURN
  ENDIF
""" + PQ_FILL + """
  t =: g
ENDROUTINE
ROUTINE VOID, VOID (INTEGER) : qc(t)
  IF t < 1 THEN
    RETURN
  ENDIF
""" + PQ_FILL + """
  RETURN
ENDROUTINE
""" + PQ_HEAD % 'qd' + PQ_FILL + """
  ON ROUTINEERROR DO
    cnt + 1 =: cnt
  ENDON
  mayfail(t) =: g
  g RETURN
ENDROUTINE
""" + PQ_HEAD % 'qe' + PQ_FILL + """
  IF t > 5 THEN
    0 =: g
  ENDIF
  g RETURN
ENDROUTINE
PROGRAM : main
INISTACK stack
1 =: g
qe(1) =: h
qa(1) =: h
""" + outs(['h']) + """
qb(2)
qc(3)
qd(9) =: h
""" + outs(['h', 'cnt']) + """
ENDROUTINE
ENDMODULE
""")
# the routine histOpen of the chat server, whose real object has a word of 5LEAV behind
# its last instruction that nothing uses: the routine as it is (ho), without the last IF
# (hb), and with the last IF in front of the second call (hc)
HO_BODY = """
  INTEGER : dev, i
  BOOLEAN : failed
  IF t < 1 THEN
    0 RETURN
  ENDIF
  IF hdev(t) >< 0 THEN
    hdev(t) RETURN
  ENDIF
  FOR i IN 1:lenu DO
    huser(i - 1) =: hname(i - 1)
  ENDFOR
  FOR i IN 1:5 DO
    hstem(i - 1) =: hname(lenu + i - 1)
  ENDFOR
  dzero + t =: hname(lenu + 5)
  0 =: dev
  ON ROUTINEERROR DO
    TRUE =: failed
  ENDON
  FALSE =: failed
  m50(hname(0:lenu + 5), htype, 2) =: dev
  IF failed THEN
    mkfile(t)
    ON ROUTINEERROR DO
      TRUE =: failed
    ENDON
    FALSE =: failed
    m50(hname(0:lenu + 5), htype, 2) =: dev
  ENDIF
%s  dev =: hdev(t)
  dev RETURN
ENDROUTINE
"""
LAST_IF = "  IF failed THEN\n    0 =: dev\n  ENDIF\n"
w('PQ2', """
MODULE pq2
INTEGER ARRAY : stack(0:300)
INTEGER ARRAY : hdev(1:8)
BYTES : huser(0:7) := 'SYSTEM  '
BYTES : hname(0:21)
INTEGER : lenu := 8
BYTES : hstem := 'CHATH'
BYTES : htype := 'DATA'
INTEGER : dzero := 48
INTEGER : g
ROUTINE VOID, INTEGER (BYTES, BYTES, INTEGER) : m50(nm, ty, md)
  IF md > MAXINDEX(nm,1) THEN md ERRETURN ENDIF
  MAXINDEX(nm,1) RETURN
ENDROUTINE
ROUTINE VOID, VOID (INTEGER) : mkfile(t)
  t =: g
ENDROUTINE
ROUTINE VOID, INTEGER (INTEGER) : ho(t)""" + HO_BODY % LAST_IF + """
ROUTINE VOID, INTEGER (INTEGER) : hb(t)""" + HO_BODY % '' + """
PROGRAM : main
INISTACK stack
ho(2) =: g
""" + outs(['g']) + """
hb(3) =: g
""" + outs(['g', 'hdev(2)']) + """
ENDROUTINE
ENDMODULE
""")
# A is still known behind a load of T through X: the smaller of two elements
w('RM1', """
MODULE rm1
INTEGER ARRAY : stack(0:300)
INTEGER ARRAY : ia(1:4)
INTEGER ARRAY : ib(1:4)
INTEGER : g
ROUTINE VOID, INTEGER (INTEGER) : least(t)
  INTEGER : h
  ia(t) =: h
  IF h > ib(t) THEN
    ib(t) =: h
  ENDIF
  h RETURN
ENDROUTINE
ROUTINE VOID, INTEGER (INTEGER) : most(t)
  INTEGER : h
  ia(t) =: h
  IF h < ib(t) THEN
    ib(t) =: h
  ENDIF
  h + 1 RETURN
ENDROUTINE
PROGRAM : main
INISTACK stack
5 =: ia(2)
3 =: ib(2)
least(2) =: g
""" + outs(['g']) + """
most(2) =: g
""" + outs(['g']) + """
ENDROUTINE
ENDMODULE
""")
# X is still known behind the label in the middle of a condition with AND and OR
w('RM2', """
MODULE rm2
INTEGER ARRAY : stack(0:300)
INTEGER : st, g
ROUTINE VOID, VOID (INTEGER WRITE) : wr(p)
  g =: p
ENDROUTINE
ROUTINE VOID, VOID (BYTES, INTEGER) : show(s, v)
  v + MAXINDEX(s,1) =: g
ENDROUTINE
ROUTINE VOID, VOID : chk
  wr(st)
  IF st >< 0 AND (st < 11 OR st > 16) THEN
    show('abc', st)
  ENDIF
ENDROUTINE
ROUTINE VOID, VOID : chk2
  wr(st)
  IF st = 0 OR (st > 11 AND st < 16) THEN
    show('abcd', st)
  ENDIF
ENDROUTINE
PROGRAM : main
INISTACK stack
20 =: g
chk
""" + outs(['g']) + """
13 =: g
chk
""" + outs(['g']) + """
chk2
""" + outs(['g']) + """
ENDROUTINE
ENDMODULE
""")
print('WO1 WO2 WO3 SA1 FI1 FI2 FI3 FI4 DP1 PQ1 PQ2 RM1 RM2')
