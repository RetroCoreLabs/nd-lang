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


def na2():
    """D2: a routine inside a routine, the harder places."""
    d = ['INTEGER : x, y']
    plain = ['ROUTINE VOID,INTEGER (INTEGER) : plain(a)', '  a * 10 RETURN', 'ENDROUTINE']
    # NAD: the inner routine calls an ordinary routine and writes OUTPUT
    prog('NAD', d, plain +
         ['ROUTINE VOID,INTEGER (INTEGER) : outer(n)',
          '  ROUTINE VOID,INTEGER (INTEGER) : inner(m)',
          '    plain(m) RETURN',
          '  ENDROUTINE',
          '  inner(n) RETURN',
          'ENDROUTINE'],
         ['outer(5) =: x', o('x')])
    prog('NAN', d,
         ['ROUTINE VOID,VOID (INTEGER) : outer(n)',
          '  ROUTINE VOID,VOID (INTEGER) : inner(m)',
          '    ' + o('m'),
          '  ENDROUTINE',
          '  inner(n)',
          'ENDROUTINE'],
         ['outer(5)'])
    # NAE: values that wait, in the inner routine and in the routine round it
    prog('NAE', d,
         ['ROUTINE VOID,INTEGER (INTEGER) : outer(n)',
          '  ROUTINE VOID,INTEGER (INTEGER) : inner(m)',
          '    (m + 1) * (m - 1) RETURN',
          '  ENDROUTINE',
          '  (n + 2) * inner(n + 3) RETURN',
          'ENDROUTINE'],
         ['outer(5) =: x', o('x')])
    # NAG: arguments that are worked out
    prog('NAG', d,
         ['ROUTINE VOID,INTEGER (INTEGER, INTEGER) : outer(n, k)',
          '  ROUTINE VOID,INTEGER (INTEGER, INTEGER) : inner(a, b)',
          '    a - b RETURN',
          '  ENDROUTINE',
          '  inner(n + 1, k * 2) RETURN',
          'ENDROUTINE'],
         ['outer(7, 2) =: x', o('x')])
    # NAI: the inner routine calls itself
    prog('NAI', d,
         ['ROUTINE VOID,INTEGER (INTEGER) : outer(n)',
          '  ROUTINE VOID,INTEGER (INTEGER) : inner(m)',
          '    IF m <= 1 THEN 1 RETURN ENDIF',
          '    m + inner(m - 1) RETURN',
          '  ENDROUTINE',
          '  inner(n) RETURN',
          'ENDROUTINE'],
         ['outer(4) =: x', o('x')])
    # NAM: two outer routines, a data-element between them
    prog('NAM', d,
         ['ROUTINE VOID,INTEGER (INTEGER) : o1(n)',
          '  ROUTINE VOID,INTEGER (INTEGER) : inner(m)',
          '    m + 1 RETURN',
          '  ENDROUTINE',
          '  inner(n) RETURN',
          'ENDROUTINE',
          'INTEGER : z',
          'ROUTINE VOID,INTEGER (INTEGER) : o2(n)',
          '  ROUTINE VOID,INTEGER (INTEGER) : inner(m)',
          '    m + z RETURN',
          '  ENDROUTINE',
          '  inner(n) RETURN',
          'ENDROUTINE'],
         ['3 =: z', 'o1(5) =: x', o('x'), 'o2(5) =: x', o('x')])
    # NAP: two inner routines that both need a word for a value that waits, and the routine
    # round them
    prog('NAP', d,
         ['ROUTINE VOID,INTEGER (INTEGER) : outer(n)',
          '  ROUTINE VOID,INTEGER (INTEGER) : first(m)',
          '    (m + 1) * (m - 1) RETURN',
          '  ENDROUTINE',
          '  ROUTINE VOID,INTEGER (INTEGER) : second(m)',
          '    (m + 2) * (m - 2) RETURN',
          '  ENDROUTINE',
          '  (n + 2) * second(first(n)) RETURN',
          'ENDROUTINE'],
         ['outer(3) =: x', o('x')])
    # NAO: a record parameter and a BOOLEAN value
    prog('NAO', d + ['BOOLEAN : f'],
         ['ROUTINE VOID,BOOLEAN (INTEGER) : outer(n)',
          '  ROUTINE VOID,BOOLEAN (INTEGER) : inner(m)',
          '    m > 3 RETURN',
          '  ENDROUTINE',
          '  inner(n) RETURN',
          'ENDROUTINE'],
         ['outer(5) =: f', "OUTPUT(1,'I7',1)"])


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


def np2():
    """D2: calls through routine pointers, the value forms."""
    base = ['INTEGER : g, h', 'TYPE rtype = ROUTINE VOID,VOID (INTEGER)',
            'TYPE ftype = ROUTINE VOID,INTEGER (INTEGER)', 'TYPE vtype = ROUTINE VOID,VOID',
            'rtype POINTER : rp', 'ftype POINTER : fp', 'vtype POINTER : vp']
    rts = ['ROUTINE VOID,VOID (INTEGER) : setg(p)', '  p =: g', 'ENDROUTINE',
           'ROUTINE VOID,INTEGER (INTEGER) : dbl(p)', '  p * 2 RETURN', 'ENDROUTINE',
           'ROUTINE VOID,VOID : inc', '  g + 1 =: g', 'ENDROUTINE']
    prog('NP4', base, rts, ['ADDR dbl =: fp', 'IND(fp)(21) + 1 =: g', o('g')])
    prog('NP5', base, rts, ['ADDR dbl =: fp', '4 =: h', 'IND(fp)(h) =: g', o('g')])
    prog('NP6', base, rts, ['ADDR dbl =: fp', 'ADDR setg =: rp', 'IND(rp)(IND(fp)(5))', o('g')])
    prog('NP7', base + ['TYPE rec = RECORD', '  INTEGER : a', 'ENDRECORD'],
         rts + ['ROUTINE VOID,VOID (ftype POINTER) : callit(q)', '  IND(q)(3) + 1 =: g',
                'ENDROUTINE'],
         ['ADDR dbl =: fp', 'callit(fp)', o('g')])
    prog('NP8', base, rts, ['ADDR inc =: vp', 'IND(vp) ', 'IND(vp)', o('g')])


def nh():
    """D31: RETURN and ERRETURN in a handler, ON OVERFLOW per operator, ON ASSERTFALSE."""
    d = ['INTEGER : g, h, cnt']
    may = ['ROUTINE VOID,INTEGER (INTEGER) : mayfail(p)',
           '  IF p > 5 THEN p ERRETURN ENDIF', '  p + 1 RETURN', 'ENDROUTINE']
    main_call = ['0 =: cnt', 'ON ROUTINEERROR DO', '  ERRCODE =: h', '  cnt + 1 =: cnt', 'ENDON']
    prog('HR1', d, may +
         ['ROUTINE VOID,INTEGER (INTEGER) : retin(p)',
          '  ON ROUTINEERROR DO', '    55 RETURN', '  ENDON',
          '  mayfail(p) =: g', '  g RETURN', 'ENDROUTINE'],
         main_call + ['retin(2) =: g', o('g'), 'retin(8) =: g', o('g')])
    prog('HR2', d, may +
         ['ROUTINE VOID,INTEGER (INTEGER) : errin(p)',
          '  ON ROUTINEERROR DO', '    ERRCODE + 100 ERRETURN', '  ENDON',
          '  mayfail(p) =: g', '  g RETURN', 'ENDROUTINE'],
         main_call + ['errin(2) =: g', o('g'), 'errin(8) =: g', o('h'), o('cnt')])
    # RETURN without a value in a handler of a routine without out-value
    prog('HR3', d, may +
         ['ROUTINE VOID,VOID (INTEGER) : quiet(p)',
          '  ON ROUTINEERROR DO', '    RETURN', '  ENDON',
          '  mayfail(p) =: g', '  g + 1 =: h', 'ENDROUTINE'],
         ['0 =: h', 'quiet(2)', o('h'), 'quiet(9)', o('h')])
    # ON OVERFLOW per operator: the routine takes u, v as parameters and the result goes to g
    ops = [('OV1', 'u + v', '30000, 30000'), ('OV2', 'u - v', '30000, -30000'),
           ('OV3', 'u * v', '30000, 3'), ('OV4', 'u / v', '-32767 - 1, -1'),
           ('OV5', 'u MOD v', '-32767 - 1, -1'), ('OV6', '- u', '-32767 - 1, 1'),
           ('OV7', 'ABS(u)', '-32767 - 1, 1'), ('OV8', 'u + 1', '32767, 1'),
           ('OV9', 'u * 3', '30000, 1'), ('OV0', 'u ** 2', '300, 1'),
           ('OVA', 'u - 1', '-32767 - 1, 1'), ('OVB', 'u SHIFT 3', '30000, 1'),
           ('OVC', 'u / 3', '30000, 1'), ('OVE', 'u * u', '300, 1'),
           ('OVF', 'u + 1000', '32000, 1'), ('OVG', 'v - u', '30000, -30000')]
    for name, ex, args in ops:
        prog(name, d,
             ['ROUTINE VOID,VOID (INTEGER, INTEGER) : ovf(u, v)',
              '  ON OVERFLOW DO', '    cnt + 1000 =: cnt', '  ENDON',
              '  %s =: g' % ex, 'ENDROUTINE'],
             ['0 =: cnt', 'ovf(%s)' % args, o('cnt'), o('g')])
    # ON OVERFLOW with a handler for a failed call too, and a store
    prog('OVD', d + ['INTEGER ARRAY : ia(0:9)'],
         ['ROUTINE VOID,VOID (INTEGER, INTEGER) : ovf(u, v)',
          '  ON OVERFLOW DO', '    cnt + 1000 =: cnt', '  ENDON',
          '  u * v =: ia(2)', '  ia(2) + 1 =: g', 'ENDROUTINE'],
         ['0 =: cnt', 'ovf(300, 300)', o('cnt'), o('g')])
    # ON ASSERTFALSE
    prog('AS1', d,
         ['ROUTINE VOID,VOID (INTEGER) : chk(p)',
          '  ON ASSERTFALSE DO', '    cnt + 1 =: cnt', '  ENDON',
          '  ASSERT p > 3', '  g + 1 =: g', 'ENDROUTINE'],
         ['0 =: cnt', 'chk(5)', 'chk(1)', o('cnt'), o('g')])
    prog('AS2', d,
         ['ROUTINE VOID,VOID (INTEGER) : chk(p)',
          '  ASSERT p > 3', '  g + 1 =: g', 'ENDROUTINE'],
         ['0 =: cnt', 'chk(5)', o('g')])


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

    # NI3: two parameters, an in-value and a local
    w('NI3', ['MODULE ni3', 'INTEGER ARRAY : stack(0:300)', 'INTEGER ARRAY : stk2(0:100)',
              'INTEGER : g',
              'ROUTINE INTEGER,INTEGER (INTEGER, INTEGER) : sub(a, b)', '  INTEGER : loc',
              '  INISTACK stk2', '  a + b + @ =: loc', '  loc RETURN',
              'ENDROUTINE',
              'PROGRAM : main', 'INISTACK stack', '1 sub(2, 3) =: g', o('g'), 'ENDROUTINE',
              'ENDMODULE'])
    # NI4: a routine with INISTACK that calls another routine; a statement before INISTACK is
    # an error in the main program, here it is tried
    w('NI4', ['MODULE ni4', 'INTEGER ARRAY : stack(0:300)', 'INTEGER ARRAY : stk2(0:100)',
              'INTEGER : g',
              'ROUTINE VOID,INTEGER (INTEGER) : plain(n)', '  n * 2 RETURN', 'ENDROUTINE',
              'ROUTINE VOID,INTEGER (INTEGER) : sub(n)', '  INISTACK stk2', '  plain(n) + 1 RETURN',
              'ENDROUTINE',
              'PROGRAM : main', 'INISTACK stack', 'sub(3) =: g', o('g'), 'ENDROUTINE',
              'ENDMODULE'])


FAM = {'NH': nh, 'NQ': np2, 'NB': na2, 'NA': na, 'NS': ns, 'NP': np, 'NI': ni}
for f in (sys.argv[1:] or sorted(FAM)):
    FAM[f]()
