#!/usr/bin/env python3
"""genp11.py - the designed probes for ON ROUTINEERROR handlers and MONITOR_CALL on the
ND-100 (BUGS.md nd100 D27, D28; docs/be-nd100/handler-patterns.md). One thing is varied
in each routine.

  HN2  which handler is in force where: a call inside the first handler, a call inside a
       later handler, a handler declared inside an IF and the call behind its ENDIF
  HN3  what stands in a handler and under one: ERRCODE as the first statement, an IF and
       an OUTPUT in a handler, an empty handler, OUTPUT, a text move and a 32-bit
       multiplication while a handler is in force, a handler inside a loop of the main
       program
  HN4  what is remembered: A, T, X and the data-element set to 0 over the jump round a
       handler, A at the entry of a handler, A behind a call a handler is in force for;
       where the handler's word of the stack element lies beside the words for values
       that wait
  HN5  a handler more than 128 words in front of its call, and a handler longer than
       the reach of the jump round it
  HN6  measured only, not built: RETURN and ERRETURN inside a handler, ON OVERFLOW
  HN7  measured, partly not built: a value that waits inside a handler (it takes the
       words of the statement that was cut off), OUTPUT of a BOOLEAN and MOD of 32-bit
       values under a handler, a WRITE parameter and a call in an argument under a
       handler, the limit of a FOR in front of and behind an ON
  HN8  a handler behind a statement that kept an index in a word, an array part behind
       it, a second handler: which word each takes
  MC2  MONITOR_CALL with the operands the chat sources have: BYTES, 32-bit
       data-elements, locals, a parameter, a constant, an array element; with a handler
       in force (load it with the Monitor Call Package: ORACLE_LIBS=MON-CALL-1B-A00)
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


MAYFAIL = """
ROUTINE VOID, INTEGER (INTEGER) : mayfail(p)
  IF p > 5 THEN p ERRETURN ENDIF
  p + 1 RETURN
ENDROUTINE
"""

w('HN2', """
MODULE hn2
INTEGER ARRAY : stack(0:300)
INTEGER : g, h, cnt
""" + MAYFAIL + """
ROUTINE VOID, VOID (INTEGER) : first(p)
  ON ROUTINEERROR DO
    cnt + 1 =: cnt
    mayfail(p) =: h
  ENDON
  mayfail(9) =: g
ENDROUTINE
ROUTINE VOID, VOID (INTEGER) : second(p)
  ON ROUTINEERROR DO
    cnt + 10 =: cnt
  ENDON
  ON ROUTINEERROR DO
    cnt + 100 =: cnt
    mayfail(p) =: h
  ENDON
  mayfail(9) =: g
ENDROUTINE
ROUTINE VOID, VOID (INTEGER) : inif(p)
  ON ROUTINEERROR DO
    cnt + 1000 =: cnt
  ENDON
  IF p = 1 THEN
    ON ROUTINEERROR DO
      cnt + 5 =: cnt
    ENDON
    mayfail(9) =: g
  ENDIF
  mayfail(9) =: g
ENDROUTINE
PROGRAM : main
INISTACK stack
0 =: cnt
0 =: h
ON ROUTINEERROR DO
  cnt + 20000 =: cnt
ENDON
first(2)
OUTPUT(1,'I6',cnt)
OUTPUT(1,'I6',h)
first(8)
OUTPUT(1,'I6',cnt)
second(2)
OUTPUT(1,'I6',cnt)
second(8)
OUTPUT(1,'I6',cnt)
OUTPUT(1,'I6',h)
inif(1)
OUTPUT(1,'I6',cnt)
inif(2)
OUTPUT(1,'I6',cnt)
ENDROUTINE
ENDMODULE
""")

w('HN3', """
MODULE hn3
INTEGER ARRAY : stack(0:300)
INTEGER : g, h, cnt, i
INTEGER4 : a4, b4
BYTES : bs(0:5)
""" + MAYFAIL + """
ROUTINE VOID, VOID : errfirst
  ON ROUTINEERROR DO
    ERRCODE =: h
  ENDON
  mayfail(7) =: g
ENDROUTINE
ROUTINE VOID, VOID (INTEGER) : inside(p)
  ON ROUTINEERROR DO
    IF ERRCODE >< 7 THEN
      OUTPUT(1,'A3','bad')
    ENDIF
    0 =: g
  ENDON
  mayfail(p) =: g
ENDROUTINE
ROUTINE VOID, VOID : empty
  ON ROUTINEERROR DO
  ENDON
  mayfail(9) =: g
ENDROUTINE
ROUTINE VOID, VOID : under
  ON ROUTINEERROR DO
    cnt + 1 =: cnt
  ENDON
  OUTPUT(1,'I6',g)
  OUTPUT(1,'A3','txt')
  'abcdef' =: bs
  a4 * b4 =: a4
  a4 / b4 =: b4
  OUTPUT(1,'I8',a4)
ENDROUTINE
PROGRAM : main
INISTACK stack
0 =: cnt
0 =: h
errfirst
OUTPUT(1,'I6',g)
OUTPUT(1,'I6',h)
inside(7)
OUTPUT(1,'I6',g)
inside(9)
OUTPUT(1,'I6',g)
empty
OUTPUT(1,'I6',g)
5 =: a4
7 =: b4
3 =: g
under
OUTPUT(1,'A6',bs)
OUTPUT(1,'I6',cnt)
1 =: i
DO WHILE i < 4
  ON ROUTINEERROR DO
    cnt + 100 =: cnt
  ENDON
  mayfail(i + 4) =: g
  i + 1 =: i
ENDDO
OUTPUT(1,'I6',cnt)
OUTPUT(1,'I6',g)
ENDROUTINE
ENDMODULE
""")

w('HN4', """
MODULE hn4
INTEGER ARRAY : stack(0:300)
INTEGER : g, h, cnt, x
""" + MAYFAIL + """
ROUTINE VOID, VOID (INTEGER WRITE) : wr(p)
  77 =: p
ENDROUTINE
ROUTINE VOID, VOID (INTEGER) : keepa(p)
  p =: g
  ON ROUTINEERROR DO
    cnt + 1 =: cnt
  ENDON
  g + 1 =: h
ENDROUTINE
ROUTINE VOID, VOID (INTEGER) : keept(p)
  g / h =: x
  ON ROUTINEERROR DO
    cnt + 1 =: cnt
  ENDON
  x + h =: g
ENDROUTINE
ROUTINE VOID, VOID : keepz
  0 =: g
  ON ROUTINEERROR DO
    cnt + 1 =: cnt
  ENDON
  g =: h
ENDROUTINE
ROUTINE VOID, VOID : keepx
  wr(g)
  ON ROUTINEERROR DO
    cnt + 1 =: cnt
  ENDON
  mayfail(3) =: h
ENDROUTINE
ROUTINE VOID, VOID : entrya
  ON ROUTINEERROR DO
    ERRCODE + 1 =: h
  ENDON
  mayfail(7) =: g
ENDROUTINE
ROUTINE VOID, VOID : entryx
  ON ROUTINEERROR DO
    mayfail(2) =: h
  ENDON
  mayfail(7) =: g
ENDROUTINE
ROUTINE VOID, VOID (INTEGER) : behind(p)
  ON ROUTINEERROR DO
    cnt + 1 =: cnt
  ENDON
  mayfail(p) =: g
  g + 1 =: h
  mayfail(p) =: x
  cnt + 2 =: cnt
ENDROUTINE
ROUTINE VOID, VOID : waits
  INTEGER : la
  (g + 1) - (h - 2) =: la
  ON ROUTINEERROR DO
    cnt + 1 =: cnt
  ENDON
  (g + 3) - (h - 4) =: x
  mayfail(la) =: g
  ON ROUTINEERROR DO
    cnt + 2 =: cnt
  ENDON
  (g + 5) - (h - 6) =: x
ENDROUTINE
PROGRAM : main
INISTACK stack
0 =: cnt
9 =: h
keepa(4)
OUTPUT(1,'I6',h)
40 =: g
8 =: h
keept(1)
OUTPUT(1,'I6',g)
keepz
OUTPUT(1,'I6',h)
keepx
OUTPUT(1,'I6',g)
OUTPUT(1,'I6',h)
entrya
OUTPUT(1,'I6',h)
entryx
OUTPUT(1,'I6',h)
behind(2)
OUTPUT(1,'I6',h)
behind(8)
OUTPUT(1,'I6',h)
OUTPUT(1,'I6',cnt)
waits
OUTPUT(1,'I6',x)
OUTPUT(1,'I6',cnt)
ENDROUTINE
ENDMODULE
""")

FILL = '\n'.join(['  g + %d =: h\n  h + %d =: g' % (200 + k, 300 + k) for k in range(26)])

w('HN5', """
MODULE hn5
INTEGER ARRAY : stack(0:300)
INTEGER : g, h, cnt
""" + MAYFAIL + """
ROUTINE VOID, VOID : far
  ON ROUTINEERROR DO
    cnt + 1 =: cnt
  ENDON
""" + FILL + """
  mayfail(9) =: g
  mayfail(8) =: g
ENDROUTINE
ROUTINE VOID, VOID : longh
  ON ROUTINEERROR DO
""" + FILL + """
    cnt + 10 =: cnt
  ENDON
  mayfail(9) =: g
ENDROUTINE
PROGRAM : main
INISTACK stack
0 =: cnt
1 =: g
far
OUTPUT(1,'I6',cnt)
OUTPUT(1,'I6',g)
longh
OUTPUT(1,'I6',cnt)
OUTPUT(1,'I6',g)
ENDROUTINE
ENDMODULE
""")

w('HN6', """
MODULE hn6
INTEGER ARRAY : stack(0:300)
INTEGER : g, h, cnt
""" + MAYFAIL + """
ROUTINE VOID, INTEGER (INTEGER) : retin(p)
  ON ROUTINEERROR DO
    55 RETURN
  ENDON
  mayfail(p) =: g
  g RETURN
ENDROUTINE
ROUTINE VOID, INTEGER (INTEGER) : errin(p)
  ON ROUTINEERROR DO
    ERRCODE + 100 ERRETURN
  ENDON
  mayfail(p) =: g
  g RETURN
ENDROUTINE
ROUTINE VOID, VOID (INTEGER) : ovf(p)
  ON OVERFLOW DO
    cnt + 1000 =: cnt
  ENDON
  p * 30000 =: g
  mayfail(2) =: h
ENDROUTINE
PROGRAM : main
INISTACK stack
0 =: cnt
ON ROUTINEERROR DO
  ERRCODE =: h
  cnt + 1 =: cnt
ENDON
retin(2) =: g
OUTPUT(1,'I6',g)
retin(8) =: g
OUTPUT(1,'I6',g)
errin(2) =: g
OUTPUT(1,'I6',g)
errin(8) =: g
OUTPUT(1,'I6',h)
OUTPUT(1,'I6',cnt)
ovf(3)
OUTPUT(1,'I6',cnt)
ENDROUTINE
ENDMODULE
""")

w('MC2', """
MODULE mc2
INTEGER ARRAY : stack(0:300)
INTEGER : g, a, b
INTEGER4 : s4, n4
BYTES : nm(0:63)
INTEGER ARRAY : ia(0:3)
ROUTINE VOID, VOID (INTEGER) : nothand(p)
  INTEGER : x, y
  INTEGER4 : l4
  MONITOR_CALL(221B, nm, s4, n4)
  MONITOR_CALL('ExecutionInfo', x, y, p, a)
  MONITOR_CALL(11B, l4, x)
  MONITOR_CALL(11B, ia(2), 300)
ENDROUTINE
ROUTINE VOID, VOID (INTEGER) : hand(p)
  INTEGER : x
  ON ROUTINEERROR DO
    g + 1 =: g
  ENDON
  MONITOR_CALL(221B, nm, s4, n4)
  MONITOR_CALL('TimeOut', a, b, x)
  x + p =: g
ENDROUTINE
PROGRAM : main
INISTACK stack
0 =: g
IF g = 12345 THEN
  nothand(1)
  hand(2)
ENDIF
65 =: a
MONITOR_CALL(2B, 1, a)
MONITOR_CALL(2B, 1, 66)
OUTPUT(1,'I4',a)
ENDROUTINE
ENDMODULE
""")
w('HN7', """
MODULE hn7
INTEGER ARRAY : stack(0:300)
INTEGER : g, h, cnt, x
INTEGER4 : a4, b4
""" + MAYFAIL + """
ROUTINE VOID, VOID (INTEGER WRITE) : wr(p)
  77 =: p
ENDROUTINE
ROUTINE VOID, INTEGER (INTEGER, INTEGER) : add2(p, q)
  p + q RETURN
ENDROUTINE
ROUTINE VOID, VOID (INTEGER) : share(p)
  ON ROUTINEERROR DO
    (g + 3) - (h - 4) =: x
  ENDON
  (g + 1) - mayfail(p) =: h
ENDROUTINE
ROUTINE VOID, VOID (INTEGER) : libs(p)
  BOOLEAN : bb
  ON ROUTINEERROR DO
    cnt + 1 =: cnt
  ENDON
  TRUE =: bb
  OUTPUT(1,'B5',bb)
  a4 MOD b4 =: a4
  wr(g)
  mayfail(mayfail(p) + 1) =: h
  add2(1, mayfail(p)) =: h
ENDROUTINE
ROUTINE VOID, VOID (INTEGER) : forlim(p)
  INTEGER : i
  FOR i IN 1:p + 1 DO
    cnt + 1 =: cnt
  ENDFOR
  ON ROUTINEERROR DO
    cnt + 1 =: cnt
  ENDON
  FOR i IN 1:p + 2 DO
    cnt + 1 =: cnt
  ENDFOR
  (g + 1) - (h - 2) =: x
ENDROUTINE
PROGRAM : main
INISTACK stack
0 =: cnt
10 =: g
20 =: h
share(2)
OUTPUT(1,'I6',h)
10 =: g
20 =: h
share(8)
OUTPUT(1,'I6',h)
OUTPUT(1,'I6',x)
17 =: a4
5 =: b4
libs(2)
OUTPUT(1,'I6',g)
OUTPUT(1,'I6',h)
OUTPUT(1,'I8',a4)
forlim(3)
OUTPUT(1,'I6',cnt)
OUTPUT(1,'I6',x)
ENDROUTINE
ENDMODULE
""")
w('HN8', """
MODULE hn8
INTEGER ARRAY : stack(0:300)
INTEGER : n, g
BYTES : hs(0:4) := 'HIST-'
BYTES : hn(0:15)
ROUTINE VOID, INTEGER (BYTES, INTEGER) : opn(s, m)
  IF MAXINDEX(s,1) > m THEN MAXINDEX(s,1) ERRETURN ENDIF
  MAXINDEX(s,1) RETURN
ENDROUTINE
ROUTINE VOID, INTEGER (INTEGER) : hist(t)
  INTEGER : dev, i
  BOOLEAN : failed
  FOR i IN 1:5 DO
    hs(i - 1) =: hn(n + i - 1)
  ENDFOR
  48 + t =: hn(n + 5)
  0 =: dev
  ON ROUTINEERROR DO
    TRUE =: failed
  ENDON
  FALSE =: failed
  opn(hn(0:n + 5), t) =: dev
  IF failed THEN
    ON ROUTINEERROR DO
      TRUE =: failed
    ENDON
    FALSE =: failed
    opn(hn(0:n + 5), 20) =: dev
  ENDIF
  dev RETURN
ENDROUTINE
PROGRAM : main
INISTACK stack
2 =: n
hist(9) =: g
OUTPUT(1,'I6',g)
hist(3) =: g
OUTPUT(1,'I6',g)
ENDROUTINE
ENDMODULE
""")
print('HN2 HN3 HN4 HN5 HN6 HN7 HN8 MC2')
