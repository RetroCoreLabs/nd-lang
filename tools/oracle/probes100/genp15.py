#!/usr/bin/env python3
"""genp15.py - probes of round fourteen (ND-100; BUGS.md nd100 D2, D41).

  NS4..NSJ  D2: STANDARD routines: the kinds of argument (local, parameter, element, array,
            record, BYTES, INTEGER4), two worked-out arguments, a call in an argument,
            a STANDARD routine called from a routine and from a STANDARD routine
Usage: genp15.py [FAMILY...]   (no argument: all). Writes into PROBE_DIR (default tests/oracle100).
"""
import os
import sys
P = os.environ.get('PROBE_DIR', 'tests/oracle100')


def w(name, lines):
    open(os.path.join(P, name + '.PLNC'), 'w').write('\n'.join(lines) + '\n')


def prog(name, decls, routines, body):
    lines = ['MODULE ' + name.lower(), 'INTEGER ARRAY : stack(0:300)'] + decls + routines
    lines += ['PROGRAM : main', 'INISTACK stack'] + body + ['ENDROUTINE', 'ENDMODULE']
    w(name, lines)


def o(v):
    return "OUTPUT(1,'I7',%s)" % v


def ns():
    d = ['INTEGER : g, h']
    st2 = ['ROUTINE STANDARD VOID,VOID (INTEGER, INTEGER WRITE) : st(p, q)',
           '  p + 1 =: q', 'ENDROUTINE']
    st3 = ['ROUTINE STANDARD VOID,VOID (INTEGER, INTEGER, INTEGER WRITE) : st3(p, q, s)',
           '  p + q =: s', 'ENDROUTINE']
    # NS4: a local of the caller as the arguments
    prog('NS4', d, st2 + ['ROUTINE VOID,VOID : r', '  INTEGER : a, b',
                          '  7 =: a', '  st(a, b)', '  ' + o('b'), 'ENDROUTINE'],
         ['r'])
    # NS5: a parameter of the caller as the arguments (in-value and WRITE)
    prog('NS5', d, st2 + ['ROUTINE VOID,VOID (INTEGER, INTEGER WRITE) : r(a, b)',
                          '  st(a, b)', 'ENDROUTINE'],
         ['r(9, g)', o('g')])
    # NS6: two worked-out arguments
    prog('NS6', d, st3, ['3 =: g', 'st3(g + 1, g + 2, h)', o('h')])
    # NS7: a call in an argument (an ordinary routine)
    prog('NS7', d, st2 + ['ROUTINE VOID,INTEGER (INTEGER) : dbl(n)', '  n * 2 RETURN',
                          'ENDROUTINE'],
         ['st(dbl(4), g)', o('g')])
    # NS8: an element of a global array as the arguments, constant and variable index
    prog('NS8', ['INTEGER : g, h', 'INTEGER ARRAY : ar(0:9)'], st2,
         ['3 =: h', '5 =: ar(2)', 'st(ar(2), ar(3))', o('ar(3)'), 'st(ar(h), ar(h + 1))',
          o('ar(4)')])
    # NS9: a STANDARD routine that calls a STANDARD routine, passing its parameters on
    prog('NS9', d, st2 + ['ROUTINE STANDARD VOID,VOID (INTEGER, INTEGER WRITE) : st2x(p, q)',
                          '  st(p, q)', 'ENDROUTINE'],
         ['st2x(11, g)', o('g')])
    # NSA: a whole array as the argument
    prog('NSA', ['INTEGER : g', 'INTEGER ARRAY : ar(0:9)'],
         ['ROUTINE STANDARD VOID,VOID (INTEGER ARRAY) : sa(a)', '  a(1) + 1 =: a(2)', 'ENDROUTINE'],
         ['4 =: ar(1)', 'sa(ar)', o('ar(2)')])
    # NSB: an INTEGER4 argument
    prog('NSB', ['INTEGER4 : l', 'INTEGER : g'],
         ['ROUTINE STANDARD VOID,VOID (INTEGER4, INTEGER WRITE) : sl(p, q)',
          '  q + 1 =: q', 'ENDROUTINE'],
         ['5 =: l', 'sl(l, g)', o('g')])
    # NSC: a record element
    prog('NSC', ['TYPE rec = RECORD', '  INTEGER : f1', '  INTEGER : f2', 'ENDRECORD', 'rec : r1'], st2,
         ['6 =: r1.f1', 'st(r1.f1, r1.f2)', o('r1.f2')])
    # NSD: a STANDARD routine without parameters but with an out-value, called in an expression
    prog('NSD', d, ['ROUTINE STANDARD VOID,INTEGER : sv', '  g + 1 RETURN', 'ENDROUTINE'],
         ['2 =: g', 'sv + 1 =: h', o('h')])
    # NSE: a STANDARD routine with a local and a READ WRITE parameter
    prog('NSE', d, ['ROUTINE STANDARD VOID,VOID (INTEGER READ WRITE) : sr(p)',
                    '  INTEGER : t', '  p * 3 =: t', '  t + 1 =: p', 'ENDROUTINE'],
         ['4 =: g', 'sr(g)', o('g')])
    # NSF: two calls in a row, the second reads what the first wrote
    prog('NSF', d, st2, ['st(1, g)', 'st(g, h)', o('h')])
    # NSG: a global as the first of three
    prog('NSG', d, ['ROUTINE STANDARD VOID,VOID (INTEGER, INTEGER, INTEGER WRITE) : st3(p, q, s)',
                    '  p - q =: s', 'ENDROUTINE'], ['5 =: g', 'st3(g, 2, h)', o('h')])
    # NSH: the out-value of a STANDARD routine as an argument of another call
    prog('NSH', d, st2 + ['ROUTINE STANDARD VOID,INTEGER (INTEGER) : sf(p)', '  p * 2 RETURN',
                          'ENDROUTINE'],
         ['st(sf(3), g)', o('g')])
    # NSI: an INTEGER2 variable as an argument
    prog('NSI', ['INTEGER2 : s2', 'INTEGER : g'],
         ['ROUTINE STANDARD VOID,VOID (INTEGER2, INTEGER WRITE) : sh(p, q)', '  p + 1 =: q',
          'ENDROUTINE'],
         ['2 =: s2', 'sh(s2, g)', o('g')])
    # NSJ: a BOOLEAN argument
    prog('NSJ', ['BOOLEAN : bo', 'INTEGER : g'],
         ['ROUTINE STANDARD VOID,VOID (BOOLEAN, INTEGER WRITE) : sb(p, q)',
          '  IF p THEN 1 =: q ELSE 2 =: q ENDIF', 'ENDROUTINE'],
         ['TRUE =: bo', 'sb(bo, g)', o('g')])
    # NSK: a BYTES argument
    prog('NSK', ['BYTES : by(0:9)', 'INTEGER : g'],
         ['ROUTINE STANDARD VOID,VOID (BYTES, INTEGER WRITE) : sy(b, q)', '  b(1) =: q',
          'ENDROUTINE'],
         ['5 =: by(1)', 'sy(by, g)', o('g')])
    # NSL: a whole record as the argument
    prog('NSL', ['TYPE rec = RECORD', '  INTEGER : f1', '  INTEGER : f2', 'ENDRECORD',
                 'rec : r1', 'INTEGER : g'],
         ['ROUTINE STANDARD VOID,VOID (rec) : sr(r)', '  r.f1 + 1 =: r.f2', 'ENDROUTINE'],
         ['6 =: r1.f1', 'sr(r1)', o('r1.f2')])
    # NSM: an array and then an INTEGER WRITE (where does the second parameter lie?)
    prog('NSM', ['INTEGER : g', 'INTEGER ARRAY : ar(0:9)'],
         ['ROUTINE STANDARD VOID,VOID (INTEGER ARRAY, INTEGER WRITE) : sa(a, q)',
          '  a(1) + 1 =: q', 'ENDROUTINE'],
         ['4 =: ar(1)', 'sa(ar, g)', o('g')])
    # NSN: an INTEGER WRITE and then an array
    prog('NSN', ['INTEGER : g', 'INTEGER ARRAY : ar(0:9)'],
         ['ROUTINE STANDARD VOID,VOID (INTEGER WRITE, INTEGER ARRAY) : sa(q, a)',
          '  a(1) + 1 =: q', 'ENDROUTINE'],
         ['4 =: ar(1)', 'sa(g, ar)', o('g')])
    # NSO: a STANDARD routine passes its array parameter on
    prog('NSO', ['INTEGER : g', 'INTEGER ARRAY : ar(0:9)'],
         ['ROUTINE STANDARD VOID,VOID (INTEGER ARRAY, INTEGER WRITE) : sa(a, q)',
          '  a(1) + 1 =: q', 'ENDROUTINE',
          'ROUTINE STANDARD VOID,VOID (INTEGER ARRAY, INTEGER WRITE) : sb(a, q)',
          '  sa(a, q)', 'ENDROUTINE'],
         ['4 =: ar(1)', 'sb(ar, g)', o('g')])
    # NSQ: a record and then an INTEGER WRITE
    prog('NSQ', ['TYPE rec = RECORD', '  INTEGER : f1', '  INTEGER : f2', 'ENDRECORD',
                 'rec : r1', 'INTEGER : g'],
         ['ROUTINE STANDARD VOID,VOID (rec, INTEGER WRITE) : sr(r, q)', '  r.f1 + 1 =: q',
          'ENDROUTINE'],
         ['6 =: r1.f1', 'sr(r1, g)', o('g')])
    sf = ['ROUTINE STANDARD VOID,INTEGER (INTEGER) : sf(p)', '  p * 2 RETURN', 'ENDROUTINE']
    # NSR: a local index of an element of a global array
    prog('NSR', ['INTEGER : g', 'INTEGER ARRAY : ar(0:9)'],
         st2 + ['ROUTINE VOID,VOID : r', '  INTEGER : i', '  3 =: i', '  st(ar(i), g)',
                'ENDROUTINE'],
         ['5 =: ar(3)', 'r', o('g')])
    # NSZ: a local index plus a constant
    prog('NSZ', ['INTEGER : g', 'INTEGER ARRAY : ar(0:9)'],
         st2 + ['ROUTINE VOID,VOID : r', '  INTEGER : i', '  3 =: i', '  st(ar(i + 1), g)',
                'ENDROUTINE'],
         ['5 =: ar(4)', 'r', o('g')])
    # NSS: the out-value of a STANDARD routine in a condition
    prog('NSS', d, sf + ['PROGRAM : dummy'][:0],
         ['3 =: g', 'IF sf(g) > 5 THEN 1 =: h ELSE 2 =: h ENDIF', o('h')])
    # NST: two statements that both need a word for a constant
    prog('NST', d, st2, ['st(5, g)', 'st(6, h)', o('g'), o('h')])
    # NSU: a STANDARD call inside a STANDARD call inside a STANDARD call
    prog('NSU', d, st2 + sf, ['st(sf(sf(1)), g)', o('g')])
    # NSW: an INTEGER4 WRITE argument
    prog('NSW', ['INTEGER4 : l', 'INTEGER : g'],
         ['ROUTINE STANDARD VOID,VOID (INTEGER, INTEGER4 WRITE) : sl(p, q)', '  p + 1 =: q',
          'ENDROUTINE'],
         ['sl(5, l)', o('l')])
    # NSX: the value of a STANDARD routine as the second argument of a normal routine
    prog('NSX', d, sf + ['ROUTINE VOID,INTEGER (INTEGER, INTEGER) : two(a, b)', '  a + b RETURN',
                         'ENDROUTINE'],
         ['two(1, sf(g)) =: h', o('h')])
    # NSY: a STANDARD call as the second argument of a STANDARD call
    prog('NSY', d, sf + ['ROUTINE STANDARD VOID,VOID (INTEGER, INTEGER, INTEGER WRITE) : st3(p, q, s)',
                         '  p + q =: s', 'ENDROUTINE'],
         ['st3(1, sf(g), h)', o('h')])


FAMILIES = {'NS': ns}

if __name__ == '__main__':
    names = sys.argv[1:] or sorted(FAMILIES)
    for n in names:
        FAMILIES[n]()
