#!/usr/bin/env python3
"""genp10.py - what the chat client and server need next on the ND-100 (BUGS.md nd100
D2, D27): measured on PLANC-100 F, not built yet.

  HN1  ON ROUTINEERROR handlers: in a routine with two calls behind it, two handlers in
       one routine, a handler in the main program, ERRCODE inside a handler
  CS1  CASE over a range, with and without ELSE
  MC1  MONITOR_CALL with a number and with a name (load it with the Monitor Call
       Package: ORACLE_LIBS=MON-CALL-1B-A00)
"""
import os
from genp1 import P


def w(name, lines):
    open(os.path.join(P, name + '.PLNC'), 'w').write('\n'.join(lines) + '\n')


def out(what, fmt='I6'):
    return "OUTPUT(1,'%s',%s)" % (fmt, what)


w('HN1', ['MODULE hn1',
          'INTEGER ARRAY : stack(0:300)',
          'INTEGER : g, h, cnt',
          'ROUTINE VOID, INTEGER (INTEGER) : mayfail(p)',
          '  IF p > 5 THEN p ERRETURN ENDIF',
          '  p + 1 RETURN',
          'ENDROUTINE',
          'ROUTINE VOID, INTEGER (INTEGER) : guard(p)',
          '  INTEGER : loc',
          '  0 =: loc',
          '  ON ROUTINEERROR DO',
          '    cnt + 1 =: cnt',
          '    ERRCODE =: h',
          '  ENDON',
          '  mayfail(p) =: loc',
          '  mayfail(p + 4) =: loc',
          '  loc RETURN',
          'ENDROUTINE',
          'ROUTINE VOID, VOID : two',
          '  ON ROUTINEERROR DO',
          '    cnt + 10 =: cnt',
          '  ENDON',
          '  mayfail(9) =: g',
          '  ON ROUTINEERROR DO',
          '    cnt + 100 =: cnt',
          '  ENDON',
          '  mayfail(9) =: g',
          'ENDROUTINE',
          'PROGRAM : main',
          'INISTACK stack',
          '0 =: cnt', '0 =: h',
          'guard(1) =: g', out('g'), out('h'), out('cnt'),
          'guard(3) =: g', out('g'), out('h'), out('cnt'),
          'guard(7) =: g', out('g'), out('h'), out('cnt'),
          'two', out('cnt'),
          'ON ROUTINEERROR DO',
          '  cnt + 1000 =: cnt',
          'ENDON',
          'mayfail(8) =: g',
          out('cnt'),
          'ENDROUTINE', 'ENDMODULE'])

w('CS1', ['MODULE cs1',
          'INTEGER ARRAY : stack(0:300)',
          'INTEGER RANGE (0:5) : s',
          'INTEGER : k, n',
          'PROGRAM : main',
          'INISTACK stack',
          'FOR n IN 0:5 DO',
          '  n =: s',
          '  CASE s',
          '    0 : 10 =: k',
          '    1 : 11 =: k',
          '    2, 3 : 23 =: k',
          '    ELSE 99 =: k',
          '  ENDCASE',
          '  ' + out('k', 'I4'),
          'ENDFOR',
          '2 =: s',
          'CASE s',
          '  0 : 1 =: k',
          '  1 : 2 =: k',
          '  2 : 3 =: k',
          '  3 : 4 =: k',
          '  4 : 5 =: k',
          '  5 : 6 =: k',
          'ENDCASE',
          out('k', 'I4'),
          'ENDROUTINE', 'ENDMODULE'])

w('MC1', ['MODULE mc1',
          'INTEGER ARRAY : stack(0:300)',
          'INTEGER : ch, a, b',
          "BYTES : nm(0:5) := 'ABCDEF'",
          'PROGRAM : main',
          'INISTACK stack',
          '65 =: ch',
          'MONITOR_CALL(2B, 1, ch)',
          "MONITOR_CALL('OutByte', 1, ch + 1)",
          '0 =: a',
          'MONITOR_CALL(11B, a, b)',
          out('ch', 'I4'),
          'ENDROUTINE', 'ENDMODULE'])
print('HN1 CS1 MC1')
