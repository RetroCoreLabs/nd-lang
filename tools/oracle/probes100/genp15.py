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


def cw():
    """D41: a CASE whose selector is worked out (not a plain data-element or parameter)."""
    col = ['TYPE colour = ENUMERATION (red, green, blue)']
    sm = ['TYPE small = INTEGER RANGE (0:3)']
    # the groups of an enumeration CASE and of a range CASE, each one prints its own number
    def ecase(sel):
        return ['CASE ' + sel, 'INCASE red', '1 =: r', 'INCASE green', '2 =: r', 'INCASE blue',
                '3 =: r', 'ENDCASE', o('r')]

    def rcase(sel):
        return ['CASE ' + sel, 'INCASE 0', '10 =: r', 'INCASE 1, 2', '20 =: r', 'ELSE',
                '30 =: r', 'ENDCASE', o('r')]
    # CW1: an enumeration component of a record of the module
    prog('CW1', col + ['TYPE rec = RECORD', '  INTEGER : f1', '  colour : c', 'ENDRECORD',
                       'rec : r1', 'INTEGER : r'], [],
         ['green =: r1.c'] + ecase('r1.c'))
    # CW2: an enumeration array element, constant and variable index
    prog('CW2', col + ['colour ARRAY : ea(0:3)', 'INTEGER : r, i'], [],
         ['2 =: i', 'blue =: ea(2)', 'red =: ea(1)'] + ecase('ea(i)') + ecase('ea(1)'))
    # CW3: an enumeration returned by a routine
    prog('CW3', col + ['INTEGER : r'],
         ['ROUTINE VOID,colour (INTEGER) : pc(n)', '  IF n > 1 THEN blue RETURN ENDIF',
          '  green RETURN', 'ENDROUTINE'],
         ecase('pc(5)'))
    # CW4: a range returned by a routine
    prog('CW4', sm + ['INTEGER : r'],
         ['ROUTINE VOID,small (INTEGER) : rc(n)', '  n RETURN', 'ENDROUTINE'],
         [] + rcase('rc(2)'))
    # CW5: a range array element
    prog('CW5', sm + ['small ARRAY : sa(0:4)', 'INTEGER : r, i'], [],
         ['1 =: i', '2 =: sa(1)'] + rcase('sa(i)'))
    # CW6: a sum of a range data-element and a constant
    prog('CW6', sm + ['small : k', 'INTEGER : r'], [],
         ['1 =: k'] + rcase('k + 1'))
    # CW7: an INTEGER expression as the selector
    prog('CW7', ['INTEGER : n, r'], [], ['2 =: n'] + rcase('n MOD 4'))
    # CW8: a range through a pointer
    prog('CW8', sm + ['small : k', 'small POINTER : kp', 'INTEGER : r'], [],
         ['1 =: k', 'ADDR(k) =: kp'] + rcase('IND(kp)'))
    # CW9: a range component of a record
    prog('CW9', sm + ['TYPE rec = RECORD', '  INTEGER : f1', '  small : c', 'ENDRECORD',
                      'rec : r1', 'INTEGER : r'], [],
         ['2 =: r1.c'] + rcase('r1.c'))
    # CWA: a range element of a record in a routine, by a parameter
    prog('CWA', sm + ['INTEGER : r', 'small ARRAY : sa(0:4)'],
         ['ROUTINE VOID,INTEGER (small ARRAY) : pk(a)', '  INTEGER : q',
          '  CASE a(1)', '  INCASE 0', '  10 =: q', '  INCASE 1, 2', '  20 =: q', '  ELSE',
          '  30 =: q', '  ENDCASE', '  q RETURN', 'ENDROUTINE'],
         ['1 =: sa(1)', 'pk(sa) =: r', o('r')])
    # CWB: a value that waits after a CASE with a worked-out selector (is its word given back?)
    prog('CWB', col + ['colour ARRAY : ea(0:3)', 'INTEGER : r, i, g, h'], [],
         ['1 =: i', '2 =: g', '3 =: h', 'blue =: ea(1)'] + ecase('ea(i)') +
         ['(g + 1) * (h + 2) =: r', o('r')])
    # CWC: the CASE in a loop, and a routine with locals
    prog('CWC', sm + ['small ARRAY : sa(0:4)', 'INTEGER : r'],
         ['ROUTINE VOID,INTEGER : lp', '  INTEGER : i, t', '  0 =: t',
          '  FOR i IN 0:2 DO', '    CASE sa(i)', '    INCASE 0', '    t + 1 =: t',
          '    INCASE 1, 2', '    t + 10 =: t', '    ELSE', '    t + 100 =: t', '    ENDCASE',
          '  ENDFOR', '  t RETURN', 'ENDROUTINE'],
         ['1 =: sa(0)', '2 =: sa(1)', 'lp =: r', o('r')])
    # CWD: a worked-out CASE inside a group of a worked-out CASE
    prog('CWD', col + sm + ['colour ARRAY : ea(0:3)', 'small ARRAY : sa(0:3)',
                            'INTEGER : r, i'], [],
         ['1 =: i', 'green =: ea(1)', '2 =: sa(1)', 'CASE ea(i)', 'INCASE red', '1 =: r',
          'INCASE green', 'CASE sa(i)', 'INCASE 0', '5 =: r', 'INCASE 1, 2', '6 =: r', 'ELSE',
          '7 =: r', 'ENDCASE', 'INCASE blue', '3 =: r', 'ENDCASE', o('r')])


def nq():
    """D2: a call through a routine pointer that is a local or a parameter."""
    ty = ['TYPE rtype = ROUTINE VOID,VOID (INTEGER)', 'TYPE vtype = ROUTINE VOID,VOID',
          'TYPE r2type = ROUTINE VOID,VOID (INTEGER, INTEGER WRITE)',
          'TYPE ftype = ROUTINE VOID,INTEGER (INTEGER)', 'INTEGER : g, h']
    rts = ['ROUTINE VOID,VOID (INTEGER) : setg(p)', '  p =: g', 'ENDROUTINE',
           'ROUTINE VOID,VOID : inc', '  g + 1 =: g', 'ENDROUTINE',
           'ROUTINE VOID,VOID (INTEGER, INTEGER WRITE) : add1(p, q)', '  p + 1 =: q',
           'ENDROUTINE',
           'ROUTINE VOID,INTEGER (INTEGER) : dbl(p)', '  p * 2 RETURN', 'ENDROUTINE']
    # NQ1: the pointer is a local of a routine, the call has a parameter
    prog('NQ1', ty, rts + ['ROUTINE VOID,VOID : r', '  rtype POINTER : lp', '  ADDR setg =: lp',
                           '  IND(lp)(5)', 'ENDROUTINE'], ['r', o('g')])
    # NQ2: the pointer is a parameter of a routine, the call has a parameter
    prog('NQ2', ty + ['rtype POINTER : mp'],
         rts + ['ROUTINE VOID,VOID (rtype POINTER) : r(q)', '  IND(q)(7)', 'ENDROUTINE'],
         ['ADDR setg =: mp', 'r(mp)', o('g')])
    # NQ3: a parameter pointer, no parameters in the call
    prog('NQ3', ty + ['vtype POINTER : mp'],
         rts + ['ROUTINE VOID,VOID (vtype POINTER) : r(q)', '  IND(q)', 'ENDROUTINE'],
         ['ADDR inc =: mp', '3 =: g', 'r(mp)', o('g')])
    # NQ4: a local pointer, no parameters
    prog('NQ4', ty,
         rts + ['ROUTINE VOID,VOID : r', '  vtype POINTER : lp', '  ADDR inc =: lp', '  IND(lp)',
                '  IND(lp)', 'ENDROUTINE'],
         ['r', o('g')])
    # NQ5: a parameter pointer, two parameters one of them WRITE
    prog('NQ5', ty + ['r2type POINTER : mp'],
         rts + ['ROUTINE VOID,VOID (r2type POINTER) : r(q)', '  IND(q)(3, h)', 'ENDROUTINE'],
         ['ADDR add1 =: mp', 'r(mp)', o('h')])
    # NQ6: a local pointer and a local variable argument
    prog('NQ6', ty,
         rts + ['ROUTINE VOID,VOID : r', '  r2type POINTER : lp', '  INTEGER : a, b',
                '  ADDR add1 =: lp', '  4 =: a', '  IND(lp)(a, b)', '  b =: g', 'ENDROUTINE'],
         ['r', o('g')])
    # NQ7: a pointer that is a parameter, called twice, the second with a worked-out argument
    prog('NQ7', ty + ['rtype POINTER : mp'],
         rts + ['ROUTINE VOID,VOID (rtype POINTER) : r(q)', '  IND(q)(7)', '  IND(q)(g + 1)',
                'ENDROUTINE'],
         ['ADDR setg =: mp', 'r(mp)', o('g')])
    # NQ8: the value of a call through a pointer that is a parameter (PLANC-100 F: D44)
    prog('NQ8', ty + ['ftype POINTER : mp'],
         rts + ['ROUTINE VOID,VOID (ftype POINTER) : r(q)', '  IND(q)(3) + 1 =: g', 'ENDROUTINE'],
         ['ADDR dbl =: mp', 'r(mp)', o('g')])
    # NQ9: an in-value on the routine the pointer names
    prog('NQ9', ['TYPE itype = ROUTINE INTEGER,VOID', 'itype POINTER : mp', 'INTEGER : g'],
         ['ROUTINE INTEGER,VOID : seti', '  @ =: g', 'ENDROUTINE'],
         ['ADDR seti =: mp', 'IND(mp)(5)', o('g')])
    prog('NQA', ['TYPE itype = ROUTINE INTEGER,VOID', 'itype POINTER : mp', 'INTEGER : g'],
         ['ROUTINE INTEGER,VOID : seti', '  @ =: g', 'ENDROUTINE'],
         ['ADDR seti =: mp', '(5) IND(mp)', o('g')])


def nr():
    """D2: a routine inside a routine, the shapes that were refused."""
    d = ['INTEGER : x, y', 'INTEGER ARRAY : ar(0:9)', 'INTEGER4 : l']
    # NR1: an array parameter of the inner routine
    prog('NR1', d,
         ['ROUTINE VOID,INTEGER (INTEGER) : outer(n)',
          '  ROUTINE VOID,INTEGER (INTEGER ARRAY) : first(a)',
          '    a(1) + 1 RETURN',
          '  ENDROUTINE',
          '  first(ar) + n RETURN',
          'ENDROUTINE'],
         ['4 =: ar(1)', 'outer(2) =: x', o('x')])
    # NR2: a 32-bit parameter and value of the inner routine
    prog('NR2', d,
         ['ROUTINE VOID,INTEGER (INTEGER) : outer(n)',
          '  ROUTINE VOID,INTEGER4 (INTEGER4) : twice4(a)',
          '    a + a RETURN',
          '  ENDROUTINE',
          '  twice4(l) =: l',
          '  n + 1 RETURN',
          'ENDROUTINE'],
         ['70000 =: l', 'outer(2) =: x', o('x'), "OUTPUT(1,'I11',l)"])
    # NR6: the array parameter of the outer routine passed on to the inner one
    prog('NR6', d,
         ['ROUTINE VOID,INTEGER (INTEGER ARRAY) : outer(b)',
          '  ROUTINE VOID,INTEGER (INTEGER ARRAY) : first(a)',
          '    a(1) + 1 RETURN',
          '  ENDROUTINE',
          '  first(b) + 1 RETURN',
          'ENDROUTINE'],
         ['4 =: ar(1)', 'outer(ar) =: x', o('x')])
    # NR7: an array and then a WRITE parameter of the inner routine
    prog('NR7', d,
         ['ROUTINE VOID,VOID (INTEGER) : outer(n)',
          '  ROUTINE VOID,VOID (INTEGER ARRAY, INTEGER WRITE) : first(a, q)',
          '    a(1) + 1 =: q',
          '  ENDROUTINE',
          '  first(ar, y)',
          '  y + n =: x',
          'ENDROUTINE'],
         ['4 =: ar(1)', 'outer(2)', o('x')])
    # NR8: a 32-bit parameter of the inner routine, no value
    prog('NR8', d,
         ['ROUTINE VOID,VOID (INTEGER) : outer(n)',
          '  ROUTINE VOID,VOID (INTEGER4) : sets(a)',
          '    a + 1 =: l',
          '  ENDROUTINE',
          '  sets(70000)',
          'ENDROUTINE'],
         ['outer(2)', "OUTPUT(1,'I11',l)"])
    # NR9: a 32-bit value of the inner routine, one INTEGER parameter
    prog('NR9', d,
         ['ROUTINE VOID,VOID (INTEGER) : outer(n)',
          '  ROUTINE VOID,INTEGER4 (INTEGER) : wide(a)',
          '    a * 40000 RETURN',
          '  ENDROUTINE',
          '  wide(n) =: l',
          'ENDROUTINE'],
         ['outer(3)', "OUTPUT(1,'I11',l)"])
    # NR3: the inner routine calls the outer one
    prog('NR3', d,
         ['ROUTINE VOID,VOID (INTEGER) : outer(n)',
          '  ROUTINE VOID,VOID : inner',
          '    x + 1 =: x',
          '    IF x < n THEN',
          '      outer(n)',
          '    ENDIF',
          '  ENDROUTINE',
          '  inner',
          'ENDROUTINE'],
         ['0 =: x', 'outer(3)', o('x')])
    # NR4: a routine inside a routine inside a routine
    prog('NR4', d,
         ['ROUTINE VOID,VOID : outer',
          '  ROUTINE VOID,VOID : mid',
          '    ROUTINE VOID,VOID : inner',
          '      x + 1 =: x',
          '    ENDROUTINE',
          '    inner',
          '  ENDROUTINE',
          '  mid',
          'ENDROUTINE'],
         ['0 =: x', 'outer', o('x')])
    # NR5: a BYTES parameter of the inner routine
    prog('NR5', d + ['BYTES : by(0:9)'],
         ['ROUTINE VOID,INTEGER (INTEGER) : outer(n)',
          '  ROUTINE VOID,INTEGER (BYTES) : first(b)',
          '    b(1) RETURN',
          '  ENDROUTINE',
          '  first(by) + n RETURN',
          'ENDROUTINE'],
         ['4 =: by(1)', 'outer(2) =: x', o('x')])


FAMILIES = {'NS': ns, 'CW': cw, 'NQ': nq, 'NR': nr}

if __name__ == '__main__':
    names = sys.argv[1:] or sorted(FAMILIES)
    for n in names:
        FAMILIES[n]()
