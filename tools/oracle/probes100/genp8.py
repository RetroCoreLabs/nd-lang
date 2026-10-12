#!/usr/bin/env python3
"""genp8.py - two array elements as the two operands of a relation or of an operator
(BUGS.md nd100 D24: the first difference of the chat source CHATARR was "IF inBuf(textAt
+ i - 1) >< myName(i - 1)"). Every index form of the store probes EL3 / EL4 on either
side: a data-element (written 0 below), "data-element + or - a constant" (1), anything
else (2).

  EL5  relations between two BYTES elements, a BYTES element and a value, two word
       elements
  EL6  + - * between two elements, BYTES and words
  EL7  the same inside a routine, with parameters and locals as the indexes (the chat
       source has words of the stack element there)

An OUTPUT stands behind every line that is measured: a call makes the real compiler
forget what A, T and X hold, so each line starts from nothing.
"""
import os
from genp1 import P

HEAD = ['INTEGER ARRAY : stack(0:300)',
        "BYTES : sa(0:29) := 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcd'",
        "BYTES : sb(0:29) := 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcd'",
        'INTEGER ARRAY : ia(0:19), ib(0:19)',
        'INTEGER : i, j, k, x, r']

# index forms: 0 a data-element, 1 data-element +- constant, 2 worked out in A
LEFT = {0: 'i', 1: 'i - 1', 2: 'i + j', 3: 'i + j - 1'}
RIGHT = {0: 'k', 1: 'k + 1', 2: 'k * 2', 3: 'j + k + 1'}


def prog(name, decls, body):
    lines = ['MODULE ' + name.lower()] + HEAD + decls + body + ['ENDMODULE']
    open(os.path.join(P, name + '.PLNC'), 'w').write('\n'.join(lines) + '\n')


def setup():
    return ['FOR i IN 0:19 DO', 'i * 3 =: ia(i)', '60 - i * 3 =: ib(i)', 'ENDFOR',
            '2 =: i', '3 =: j', '4 =: k', '70 =: x', '0 =: r']


def test(cond):
    return ['IF %s THEN r + 1 =: r ENDIF' % cond, "OUTPUT(1,'I4',r)"]


def el5():
    b = ['PROGRAM : main', 'INISTACK stack'] + setup()
    rels = ['><', '=', '<', '>', '<=', '>=']
    n = 0
    # two BYTES elements, every pair of index forms
    for lf in (0, 1, 2, 3):
        for rf in (0, 1, 2, 3):
            b += test('sb(%s) %s sa(%s)' % (LEFT[lf], rels[n % 6], RIGHT[rf]))
            n += 1
    # a BYTES element and a value
    b += test('sb(i) = 67')
    b += test('sb(i + j) = 70')
    b += test('sb(i) = x')
    b += test('x = sb(i)')
    b += test('x = sb(i + j)')
    b += test('x + 1 > sb(i)')
    b += test('sb(i) < x + 1')
    b += test('sb(i - 1) >< x - 4')
    b += test('sb(i + j) < x + 1')
    b += test('x + 1 > sb(i + j)')
    b += test('67 = sb(i)')
    # two word elements
    for lf, rf in ((0, 0), (2, 1), (3, 1), (1, 2), (2, 2), (0, 2), (2, 0), (1, 1)):
        b += test('ia(%s) %s ib(%s)' % (LEFT[lf], rels[n % 6], RIGHT[rf]))
        n += 1
    # a word element and a BYTES element
    b += test('ia(i + j) < sb(k + 1)')
    b += test('sb(i + j) > ia(k + 1)')
    b += test('ia(i) < sb(k)')
    b += ['ENDROUTINE']
    prog('EL5', [], b)


def el6():
    b = ['PROGRAM : main', 'INISTACK stack'] + setup()

    def val(expr):
        return ['%s =: r' % expr, "OUTPUT(1,'I6',r)"]
    for op in ('+', '-', '*'):
        for lf, rf in ((0, 0), (3, 1), (2, 2), (1, 1), (0, 2), (2, 0), (1, 0), (0, 1)):
            b += val('sb(%s) %s sa(%s)' % (LEFT[lf], op, RIGHT[rf]))
    for op in ('+', '-', '*'):
        for lf, rf in ((0, 0), (3, 1), (2, 2), (1, 1), (0, 2), (2, 0)):
            b += val('ia(%s) %s ib(%s)' % (LEFT[lf], op, RIGHT[rf]))
    b += val('x - sb(i)')
    b += val('x * sb(i)')
    b += val('x + 1 - sb(i)')
    b += val('x + 1 - sb(i + j)')
    b += val('(x + 1) * sb(i - 1)')
    b += val('sb(i) - x')
    b += val('sb(i + j) - (x + 1)')
    b += val('sb(i) / sa(k)')
    b += val('sb(i + j) / sa(k + 1)')
    b += val('sb(i) MOD sa(k)')
    b += ['ENDROUTINE']
    prog('EL6', [], b)


def el7():
    b = ['ROUTINE VOID, INTEGER (INTEGER, INTEGER, BYTES) : cmp(p, q, bp)',
         'INTEGER : n, m',
         '0 =: n', '1 =: m',
         'IF sb(p + q - 1) >< sa(q - 1) THEN n + 1 =: n ENDIF',
         "OUTPUT(1,'I4',n)",
         'IF bp(p + q - 1) >< sa(q - 1) THEN n + 1 =: n ENDIF',
         "OUTPUT(1,'I4',n)",
         'IF bp(p + m) = bp(q) THEN n + 1 =: n ENDIF',
         "OUTPUT(1,'I4',n)",
         'IF sb(p) < bp(q + m) THEN n + 1 =: n ENDIF',
         "OUTPUT(1,'I4',n)",
         'IF bp(m - 1) = sa(p * 2) THEN n + 1 =: n ENDIF',
         "OUTPUT(1,'I4',n)",
         'FOR m IN 1:q DO',
         'IF sb(p + m - 1) >< bp(m - 1) THEN n + 1 =: n ENDIF',
         'ENDFOR',
         'bp(p) + bp(q + 1) =: m',
         "OUTPUT(1,'I4',m)",
         'bp(p + q) - sa(m - 1) =: m',
         "OUTPUT(1,'I4',m)",
         'n RETURN',
         'ENDROUTINE',
         'PROGRAM : main', 'INISTACK stack'] + setup()
    b += ['cmp(2, 3, sa) =: r', "OUTPUT(1,'I4',r)", 'ENDROUTINE']
    prog('EL7', [], b)


def el8():
    b = ['PROGRAM : main', 'INISTACK stack'] + setup()

    def val(expr):
        return ['%s =: r' % expr, "OUTPUT(1,'I6',r)"]
    # a data-element, a constant or a value that is worked out against an element whose
    # index is described first (forms 1 and 2), and the other way round
    for c in ('x < ia(k + 1)', 'x < ia(k * 2)', 'x + 1 < ia(k + 1)', 'x + 1 < ia(k * 2)',
              'ia(i + j) < x', 'ia(i - 1) < x', 'ia(i - 1) < x + 1', 'ia(i + j) < x + 1',
              'ia(i) < x + 1', 'ia(i + j) = 15', 'ia(i - 1) = 3', '12 = ia(k + 1)',
              '24 = ia(k * 2)', 'x > sb(k + 1)', 'sb(i + j) > x', 'sb(i - 1) < x',
              'sb(i - 1) = 66', 'x + 1 > sb(k + 1)'):
        b += test(c)
    for e in ('x - ia(k + 1)', 'x - ia(k * 2)', 'x + ia(k * 2)', 'x + ia(k + 1)',
              'x * ia(k + 1)', 'x * ia(k * 2)', 'ia(i + j) - x', 'ia(i - 1) - x',
              '(x + 1) - ia(k * 2)', '(x + 1) - ia(k + 1)', 'ia(i - 1) + (x + 1)',
              'ia(i + j) * (x + 1)', 'ia(i + j) - (x + 1)', 'ia(i) - (x + 1)',
              'sb(i) + (x + 1)', '(x + 1) + sb(i + j)', 'x + sb(i)', 'x + sb(i + j)',
              'x + sb(i - 1)', '5 - sb(i)', 'x - sb(i + j)', 'x - sb(i - 1)',
              'x * sb(i + j)', 'sb(i) + sa(k) + sb(j)', 'sb(i) * 256 + sa(i + 1)',
              'sb(i + j) + x', 'sb(i - 1) * x', 'sb(i) + 1', 'sb(i + j) - 1',
              'x / ia(k + 1)', 'ia(i + j) / x', 'sb(i + j) MOD 7',
              '(x + 1) / sb(i)', 'ia(i) / ib(k * 2)',
              'ia(i + j) / ib(k + 1)'):
        b += val(e)
    b += ['ENDROUTINE']
    prog('EL8', [], b)


def el9():
    b = ['PROGRAM : main', 'INISTACK stack'] + setup()

    def val(expr):
        return ['%s =: r' % expr, "OUTPUT(1,'I6',r)"]
    # a divisor that is worked out behind an element; an operand that needs X while the
    # index of the other one stands in X; an index that is itself an element
    for e in ('ia(i) / (x - 60)', 'sb(i + j) / (x - 60)', 'ia(i - 1) MOD (x - 66)',
              '(x + 1) / ia(k * 2)', '(x + 1) / ia(k + 1)',
              'sb(i - 1) + (sa(k) + 1)', 'ia(i - 1) - (ib(k) + 1)',
              'sb(i + j) + sa(k + 1) * 2', 'ia(i - 1) + ib(k + 1) * 2',
              'ia(i - 1) * (ib(k) + 1)', 'sb(i - 1) - (x + 1)', 'ia(i) * (x + 1)',
              'ia(i + j) + (x + 1)', 'sb(i - 1) * (x + 1)', 'sb(i + j) * (x + 1)'):
        b += val(e)
    for c in ('ia(i - 1) < ib(j) + 1', 'sb(i - 1) = sa(ia(k) * 2)',
              'sb(ia(i)) = sa(ia(k))', 'ia(i - 1) < ib(ia(k))', 'sb(i - 1) < sa(k) + 1',
              'ia(ib(k) - 50) > ib(ia(i))'):
        b += test(c)
    b += ['ENDROUTINE']
    prog('EL9', [], b)


def ela():
    """A written difference (BUGS.md nd100 D26): a data-element, a constant or a value
    that lies in a word of the stack element, divided by a BYTES element. PLANC-100 F
    loads the dividend again behind the LBYT, over the sign word the widening left in
    A. What the manual gives is in ELA.manual."""
    b = ['PROGRAM : main', 'INISTACK stack'] + setup()
    for e in ('x / sb(i)', 'x / sb(i + j)', '100 / sb(i)', 'x MOD sb(i - 1)',
              'x / sa(k + 1)', '(x + 1) / sb(i + j)'):
        b += ['%s =: r' % e, "OUTPUT(1,'I6',r)"]
    b += ['ENDROUTINE']
    prog('ELA', [], b)


def elb():
    """A store into an element, the one order the store probes EL3 / EL4 left out: the
    value an element whose index is "data-element + or - a constant" (described into
    X), the place an element whose index has to be worked out. The chat source CHATVT
    has it."""
    b = ['PROGRAM : main', 'INISTACK stack'] + setup()
    for st in ('sb(i - 1) =: sa(i * 5)', 'sb(i + 1) =: sa(j + k)', 'ib(i - 1) =: ia(i * 2)',
               'sb(i - 1) =: ia(j + k)', 'ib(k + 1) =: sa(i * 5)',
               'sb(i - 1) =: sa(ia(k) * 2)', 'sb(i - 1) =: sa(ia(k) + 1)',
               'sb(i + j) =: sa(ia(k) * 2)', 'x + 1 =: sa(ia(k) * 2)'):
        b += [st, "OUTPUT(1,'I4',r)"]
    b += ["OUTPUT(1,'A30',sa)", 'FOR i IN 0:9 DO', "OUTPUT(1,'I4',ia(i))", 'ENDFOR',
          'ENDROUTINE']
    prog('ELB', [], b)


def elc():
    """A parameter or a local that X holds as an index is loaded from X (COPY SX DA),
    like a data-element of the module (EL3). The chat source CHATVT has "1 =: ia(n) ; n
    ..." with a local."""
    b = ['ROUTINE VOID, INTEGER (INTEGER) : lx(p)',
         'INTEGER : n, m',
         '3 =: n',
         "OUTPUT(1,'I4',n)",
         '1 =: ia(n)',
         'n + 5 =: m',
         "OUTPUT(1,'I4',m)",
         '#A =: sb(p)',
         'p =: m',
         "OUTPUT(1,'I4',m)",
         'ia(n) =: m',
         'n =: r',
         "OUTPUT(1,'I4',m)",
         '2 =: ib(p)',
         'p * 2 =: m',
         "OUTPUT(1,'I4',m)",
         '7 =: ia(n + 1)',
         'n =: m',
         "OUTPUT(1,'I4',m)",
         'm + r RETURN',
         'ENDROUTINE',
         'PROGRAM : main', 'INISTACK stack'] + setup()
    b += ['lx(4) =: r', "OUTPUT(1,'I4',r)", 'ENDROUTINE']
    prog('ELC', [], b)


el5()
el6()
el7()
el8()
el9()
ela()
elb()
elc()
print('EL5 EL6 EL7 EL8 EL9 ELA ELB ELC')
