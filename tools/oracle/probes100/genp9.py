#!/usr/bin/env python3
"""genp9.py - where an array lies and where its exported name points when index 0 is not
its first element (BUGS.md nd100 D13; the chat server CHATSV exports "INTEGER4 ARRAY :
memberMagic(1:16)" and "BYTES ARRAY : memberName(1:16, 1:16)").

  MX1 + MX2  a main module that imports, a module that exports: arrays of INTEGER4, BYTES
             of one and two dimensions with an even and an odd distance to index 0
  DA10       BYTES of the module with an odd lowest index, and of two dimensions:
             elements read and written, as an argument, with a start value
"""
import os
from genp1 import P


def w(name, lines):
    open(os.path.join(P, name + '.PLNC'), 'w').write('\n'.join(lines) + '\n')


def mx():
    decl = ['INTEGER4 ARRAY : lfour(1:16)',
            'BYTES ARRAY : btwo(1:16, 1:16)',
            'BYTES ARRAY : bthree(1:3, 0:2)',
            'BYTES ARRAY : bfour(2:3, 0:3)',
            'BYTES : bone(1:4)',
            'INTEGER4 ARRAY : nfour(-1:2)',
            'BYTES ARRAY : bfive(0:1, 1:3)',
            'INTEGER ARRAY : mark(0:1)']
    w('MX2', ['MODULE mx2',
              'EXPORT lfour, btwo, bthree, bfour, bone, nfour, bfive, mark, fill'] + decl + [
              'ROUTINE VOID, VOID : fill',
              '  100000 =: lfour(1)',
              '  200000 =: lfour(16)',
              '  #A =: btwo(1, 1)',
              '  #B =: btwo(16, 16)',
              '  #C =: bthree(1, 0)',
              '  #D =: bthree(3, 2)',
              '  #E =: bfour(2, 0)',
              '  #F =: bfour(3, 3)',
              '  #G =: bone(1)',
              '  #H =: bone(4)',
              '  300000 =: nfour(-1)',
              '  400000 =: nfour(2)',
              '  #I =: bfive(0, 1)',
              '  #J =: bfive(1, 3)',
              '  77 =: mark(0)',
              'ENDROUTINE',
              'ENDMODULE'])
    imp = ['IMPORT (%s)' % d for d in decl] + ['IMPORT (ROUTINE VOID, VOID : fill)']
    body = ['fill']
    for e in ('lfour(1)', 'lfour(16)', 'nfour(-1)', 'nfour(2)'):
        body += ['%s =: q' % e, "OUTPUT(1,'I8',q)"]
    for e in ('btwo(1, 1)', 'btwo(16, 16)', 'bthree(1, 0)', 'bthree(3, 2)', 'bfour(2, 0)', 'bfour(3, 3)',
              'bone(1)', 'bone(4)', 'bfive(0, 1)', 'bfive(1, 3)', 'btwo(i, j)', 'bthree(i, j)'):
        body += ['%s =: k' % e, "OUTPUT(1,'I4',k)"]
    w('MX1', ['MODULE mx1'] + imp + ['INTEGER ARRAY : stack(0:300)',
              'INTEGER : i, j, k', 'INTEGER4 : q',
              'PROGRAM : main', 'INISTACK stack', '1 =: i', '1 =: j'] + body + [
              "OUTPUT(1,'I4',mark(0))", 'ENDROUTINE', 'ENDMODULE'])


def da10():
    w('DA10', ['MODULE da10',
               'INTEGER ARRAY : stack(0:300)',
               'INTEGER : m1',
               'BYTES : b1(1:4)',
               'INTEGER : m2',
               "BYTES : b6(1:3) := 'xyz'",
               'INTEGER : m3',
               'BYTES ARRAY : c2(1:3, 1:4)',
               'INTEGER : m4',
               'BYTES ARRAY : c3(0:1, 1:3)',
               'INTEGER : m5',
               'BYTES : b7(3:7)',
               'INTEGER : m6',
               'INTEGER : i, j, k',
               'ROUTINE VOID, INTEGER (BYTES, INTEGER) : at(b, n)',
               '  b(n) RETURN',
               'ENDROUTINE',
               'ROUTINE VOID, INTEGER (BYTES) : lo(b)',
               '  MININDEX(b,1) * 100 + MAXINDEX(b,1) RETURN',
               'ENDROUTINE',
               'PROGRAM : main', 'INISTACK stack',
               '1 =: m1', '2 =: m2', '3 =: m3', '4 =: m4', '5 =: m5', '6 =: m6',
               '2 =: i', '3 =: j',
               '#a =: b1(1)', '#b =: b1(4)', '#c =: b1(i)', '#d =: b1(i + 1)',
               "OUTPUT(1,'A4',b1)",
               "OUTPUT(1,'A3',b6)",
               'b6(i) =: k', "OUTPUT(1,'I4',k)",
               '#e =: c2(1, 1)', '#f =: c2(3, 4)', '#g =: c2(i, j)',
               'c2(1, 1) + c2(3, 4) + c2(i, j) =: k', "OUTPUT(1,'I4',k)",
               '#h =: c3(0, 1)', '#i =: c3(1, 3)',
               'c3(0, 1) + c3(1, 3) =: k', "OUTPUT(1,'I4',k)",
               '#j =: b7(3)', '#k =: b7(7)', '#l =: b7(j + 1)',
               "OUTPUT(1,'A5',b7)",
               'at(b1, 4) =: k', "OUTPUT(1,'I4',k)",
               'at(b7, 7) =: k', "OUTPUT(1,'I4',k)",
               'lo(b1) =: k', "OUTPUT(1,'I5',k)",
               'lo(b7) =: k', "OUTPUT(1,'I5',k)",
               "OUTPUT(1,'I4',m1 + m2 + m3 + m4 + m5 + m6)",
               'ENDROUTINE', 'ENDMODULE'])


mx()
da10()
print('MX1+MX2 DA10')
