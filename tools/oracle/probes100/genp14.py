#!/usr/bin/env python3
"""genp14.py - probes of round thirteen (ND-100; BUGS.md nd100 D2 and the others of phase 4 todo 2).

  NA1..NAC  D2: a routine inside a routine (its heading, its parameters, its use of the frame
            of the routine around it, a call twice, two inner routines, in the main program)
  NS1..NS3  D2: STANDARD routines
  NP1..NP3  D2: calls through routine pointers
  NI1..NI2  D2: INISTACK in a routine that is not the main program
Usage: genp14.py [FAMILY...]   (no argument: all). Writes into PROBE_DIR (default tests/oracle100).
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


def na():
    """D2: a routine inside a routine."""
    d = ['INTEGER : x, y']
    # NA1: no parameters, no values, a call as a statement
    prog('NA1', d,
         ['ROUTINE VOID,VOID : outer',
          '  ROUTINE VOID,VOID : inner',
          '    x + 1 =: x',
          '  ENDROUTINE',
          '  inner',
          '  inner',
          'ENDROUTINE'],
         ['3 =: x', 'outer', o('x')])
    # NA2: two parameters and an out-value
    prog('NA2', d,
         ['ROUTINE VOID,INTEGER (INTEGER) : outer(n)',
          '  ROUTINE VOID,INTEGER (INTEGER, INTEGER) : inner(a, b)',
          '    a - b RETURN',
          '  ENDROUTINE',
          '  inner(n, 2) RETURN',
          'ENDROUTINE'],
         ['outer(9) =: x', o('x')])
    # NA3: a WRITE parameter
    prog('NA3', d,
         ['ROUTINE VOID,INTEGER (INTEGER) : outer(n)',
          '  INTEGER : loc',
          '  ROUTINE VOID,VOID (INTEGER WRITE) : inner(p)',
          '    p + 1 =: p',
          '  ENDROUTINE',
          '  n =: loc',
          '  inner(loc)',
          '  loc RETURN',
          'ENDROUTINE'],
         ['outer(9) =: x', o('x')])
    # NA4: a local of the inner routine
    prog('NA4', d,
         ['ROUTINE VOID,INTEGER (INTEGER) : outer(n)',
          '  ROUTINE VOID,INTEGER (INTEGER) : inner(m)',
          '    INTEGER : t',
          '    m * 2 =: t',
          '    t + 1 RETURN',
          '  ENDROUTINE',
          '  inner(n) RETURN',
          'ENDROUTINE'],
         ['outer(5) =: x', o('x')])
    # NA5: the inner routine uses the parameter and a local of the outer one
    prog('NA5', d,
         ['ROUTINE VOID,INTEGER (INTEGER) : outer(n)',
          '  INTEGER : loc',
          '  ROUTINE VOID,VOID : inner',
          '    n + loc =: loc',
          '  ENDROUTINE',
          '  4 =: loc',
          '  inner',
          '  inner',
          '  loc RETURN',
          'ENDROUTINE'],
         ['outer(5) =: x', o('x')])
    # NA6: two inner routines
    prog('NA6', d,
         ['ROUTINE VOID,INTEGER (INTEGER) : outer(n)',
          '  ROUTINE VOID,INTEGER (INTEGER) : first(m)',
          '    m + 1 RETURN',
          '  ENDROUTINE',
          '  ROUTINE VOID,INTEGER (INTEGER) : second(m)',
          '    m * 3 RETURN',
          '  ENDROUTINE',
          '  second(first(n)) RETURN',
          'ENDROUTINE'],
         ['outer(5) =: x', o('x')])
    # NA7: two calls in one expression
    prog('NA7', d,
         ['ROUTINE VOID,INTEGER (INTEGER) : outer(n)',
          '  ROUTINE VOID,INTEGER (INTEGER) : inner(m)',
          '    m + 1 RETURN',
          '  ENDROUTINE',
          '  inner(n) + inner(2) RETURN',
          'ENDROUTINE'],
         ['outer(5) =: x', o('x')])
    # NA8: inside the main program
    w('NA8', ['MODULE na8', 'INTEGER ARRAY : stack(0:300)', 'INTEGER : x',
              'PROGRAM : main', 'INISTACK stack',
              '  ROUTINE VOID,INTEGER (INTEGER) : inner(m)', '    m + 1 RETURN', '  ENDROUTINE',
              'inner(4) =: x', o('x'), 'ENDROUTINE', 'ENDMODULE'])
    # NA9: an in-value
    prog('NA9', d,
         ['ROUTINE VOID,INTEGER (INTEGER) : outer(n)',
          '  ROUTINE INTEGER,INTEGER : inner',
          '    @ + 1 RETURN',
          '  ENDROUTINE',
          '  n inner RETURN',
          'ENDROUTINE'],
         ['outer(5) =: x', o('x')])
    # NAA: no RETURN, the end of the routine; an IF with a RETURN inside
    prog('NAA', d,
         ['ROUTINE VOID,INTEGER (INTEGER) : outer(n)',
          '  ROUTINE VOID,INTEGER (INTEGER) : inner(m)',
          '    IF m > 3 THEN m RETURN ENDIF',
          '    0 RETURN',
          '  ENDROUTINE',
          '  inner(n) RETURN',
          'ENDROUTINE'],
         ['outer(5) =: x', o('x'), 'outer(2) =: x', o('x')])
    # NAB: the inner routine as an argument of an ordinary routine; an argument that waits
    prog('NAB', d,
         ['ROUTINE VOID,INTEGER (INTEGER, INTEGER) : plain(a, b)',
          '  a * 10 + b RETURN',
          'ENDROUTINE',
          'ROUTINE VOID,INTEGER (INTEGER) : outer(n)',
          '  ROUTINE VOID,INTEGER (INTEGER) : inner(m)',
          '    m + 1 RETURN',
          '  ENDROUTINE',
          '  plain(inner(n), inner(n + 1)) RETURN',
          'ENDROUTINE'],
         ['outer(5) =: x', o('x')])
    # NAC: a call of the inner routine with an argument that is a call of itself
    prog('NAC', d,
         ['ROUTINE VOID,INTEGER (INTEGER) : outer(n)',
          '  ROUTINE VOID,INTEGER (INTEGER) : inner(m)',
          '    m + 1 RETURN',
          '  ENDROUTINE',
          '  inner(inner(n)) RETURN',
          'ENDROUTINE'],
         ['outer(5) =: x', o('x')])


def ns():
    """D2: STANDARD routines."""
    prog('NS1', ['INTEGER : g'],
         ['ROUTINE STANDARD VOID,VOID (INTEGER, INTEGER WRITE) : st(p, q)',
          '  p + 1 =: q',
          'ENDROUTINE'],
         ['st(5, g)', o('g')])
    prog('NS2', ['INTEGER : g'],
         ['ROUTINE STANDARD VOID,INTEGER (INTEGER) : sf(p)',
          '  p * 2 RETURN',
          'ENDROUTINE'],
         ['sf(g + 4) =: g', o('g'), 'sf(7) =: g', o('g')])
    prog('NS3', ['INTEGER : g'],
         ['ROUTINE STANDARD VOID,VOID : sv',
          '  g + 1 =: g',
          'ENDROUTINE'],
         ['sv', 'sv', o('g')])


def np():
    """D2: calls through routine pointers."""
    base = ['INTEGER : g', 'TYPE rtype = ROUTINE VOID,VOID (INTEGER)',
            'TYPE ftype = ROUTINE VOID,INTEGER (INTEGER)', 'TYPE vtype = ROUTINE VOID,VOID',
            'rtype POINTER : rp', 'ftype POINTER : fp', 'vtype POINTER : vp']
    rts = ['ROUTINE VOID,VOID (INTEGER) : setg(p)', '  p =: g', 'ENDROUTINE',
           'ROUTINE VOID,INTEGER (INTEGER) : dbl(p)', '  p * 2 RETURN', 'ENDROUTINE',
           'ROUTINE VOID,VOID : inc', '  g + 1 =: g', 'ENDROUTINE']
    prog('NP1', base, rts, ['ADDR setg =: rp', 'IND(rp)(42)', o('g')])
    prog('NP2', base, rts, ['ADDR dbl =: fp', 'IND(fp)(21) =: g', o('g')])
    prog('NP3', base, rts, ['ADDR inc =: vp', 'IND(vp)', 'IND(vp)', o('g')])


def ni():
    """D2: INISTACK in a routine that is not the main program."""
    w('NI1', ['MODULE ni1', 'INTEGER ARRAY : stack(0:300)', 'INTEGER ARRAY : stk2(0:100)',
              'INTEGER : g',
              'ROUTINE VOID,VOID : sub', '  INISTACK stk2', '  1 =: g', 'ENDROUTINE',
              'PROGRAM : main', 'INISTACK stack', 'sub', o('g'), 'ENDROUTINE', 'ENDMODULE'])
    w('NI2', ['MODULE ni2', 'INTEGER ARRAY : stack(0:300)', 'INTEGER ARRAY : stk2(0:100)',
              'INTEGER : g',
              'ROUTINE VOID,INTEGER (INTEGER) : sub(n)', '  INISTACK stk2', '  n + 1 RETURN',
              'ENDROUTINE',
              'PROGRAM : main', 'INISTACK stack', 'sub(3) =: g', o('g'), 'ENDROUTINE',
              'ENDMODULE'])


FAM = {'NA': na, 'NS': ns, 'NP': np, 'NI': ni}
for f in (sys.argv[1:] or sorted(FAM)):
    FAM[f]()
