#!/usr/bin/env python3
"""genp13.py - probes of round twelve for the edges of the rules of round eleven (BUGS.md nd100
D43) and for what D2 and the other "measured and not built" entries still lack.

  EA00..EA19  P4b, the reach (D43 item 1): a jump forward to a label whose word was written
              in an earlier list. Group 0 of a CASE has the first jump to the end; the list
              behind it holds the word; group 1 is T words of filler, then its own jump to the
              end. T runs from 222 to 241, so every distance from the written word to the
              second jump is covered round 127 and 128.
  EB00..EB27  the same, with two comparisons with 0 in the filler (each is one word less in the
              written count than in the first count: which count is the reach counted in)
  EK00..EK100  the word of a far jump back, the call of a handler (D43 item 2): handler at the
              top of a routine, call 1 more than 128 words from it, call 2 T words behind call 1
  EO1..EO4    the same at T = 237, 239, 241, 243 (the edge lies between EK90 and EK91)
  EC1..EC7    the control variable of a FOR (D43 items 3 and 4)
  ED1..EDA    `element OP value with a call` (D43 item 5)
  EE1..EE5    OUTPUT of a part of BYTES with two bounds, and of a part of a BYTES parameter
              (D43 item 6)
  EF1..EF7    a relation with the right side in A and an element on the left (D43 item 7)
  EN1..EN6    D2: a routine after the main program, INISTACK in a routine, a routine inside a
              routine, values of two words as parameter, in-value, out-value and local
  EG1..EG8    D38: a call as the left operand, other operators, a word or BYTES element on the right
  EH00..EH29  D38: the address of a data-element used again about 127 words after its word
  ES1..ES3    D41: an enumeration data-element of the module and a parameter with a group for every
              value and no ELSE; a constant selector
  EJ1, EJ2    D9: the address of a BYTES data-element used by two OUTPUT statements
  TY00..TY13  D4: assignments and WRITE parameters between INTEGER, INTEGER1, INTEGER2, INTEGER4
Usage: genp13.py [FAMILY...]   (no argument: all). Writes into PROBE_DIR (default tests/oracle100).
"""
import os
import sys
P = os.environ.get('PROBE_DIR', 'tests/oracle100')


def w(name, lines):
    open(os.path.join(P, name + '.PLNC'), 'w').write('\n'.join(lines) + '\n')


def fill(words):
    """statements that make exactly `words` words: a + 1 =: b is 3 words, 0 =: c and 0 =: d 1 word."""
    out = []
    for _ in range(words // 3):
        out.append('a + 1 =: b')
    k = words % 3
    for i in range(k):
        out.append('0 =: %s' % ('c' if i == 0 else 'd'))
    return out


def main_module(name, decls, body, routines=None):
    lines = ['MODULE ' + name.lower(), 'INTEGER ARRAY : stack(0:300)'] + decls
    if routines:
        lines += routines
    lines += ['PROGRAM : main', 'INISTACK stack'] + body + ['ENDROUTINE', 'ENDMODULE']
    w(name, lines)


def ea():
    for i in range(20):
        t = 222 + i
        body = ['CASE k', 'INCASE 0', '0 =: b', 'INCASE 1'] + fill(t) + ['ELSE'] + fill(150) + ['ENDCASE']
        main_module('EA%02d' % i, ['INTEGER : a, b, c, d', 'INTEGER RANGE (0:3) : k'],
                    ['1 =: k'] + body + ["OUTPUT(1,'I4',b)"])


def eb():
    cmp0 = ['IF c = 0 THEN', '0 =: d', 'ENDIF']
    for i in range(28):
        t = 216 + i
        body = ['CASE k', 'INCASE 0', '0 =: b', 'INCASE 1'] + cmp0 + cmp0 + fill(t) + ['ELSE'] + \
               fill(150) + ['ENDCASE']
        main_module('EB%02d' % i, ['INTEGER : a, b, c, d', 'INTEGER RANGE (0:3) : k'],
                    ['1 =: k'] + body + ["OUTPUT(1,'I4',b)"])


def ek():
    rt = ['ROUTINE VOID, INTEGER (INTEGER) : mayfail(p)',
          '  IF p > 5 THEN p ERRETURN ENDIF',
          '  p + 1 RETURN',
          'ENDROUTINE']
    for i in range(101):
        t = 60 + 2 * i
        rt2 = rt + ['ROUTINE VOID, VOID : guard',
                    '  ON ROUTINEERROR DO', '    cnt + 1 =: cnt', '  ENDON'] + \
                   ['  ' + s for s in fill(135)] + ['  mayfail(1) =: g'] + \
                   ['  ' + s for s in fill(t)] + ['  mayfail(2) =: g'] + \
                   ['  ' + s for s in fill(20)] + ['ENDROUTINE']
        main_module('EK%02d' % i, ['INTEGER : a, b, c, d, g, cnt'],
                    ['0 =: cnt', 'guard', "OUTPUT(1,'I6',cnt)"], rt2)


def eo():
    """EK at the odd values of T round the edge of the reach (EK90 is T = 240, EK91 is 242)."""
    rt = ['ROUTINE VOID, INTEGER (INTEGER) : mayfail(p)',
          '  IF p > 5 THEN p ERRETURN ENDIF',
          '  p + 1 RETURN',
          'ENDROUTINE']
    for i, t in enumerate((237, 239, 241, 243)):
        rt2 = rt + ['ROUTINE VOID, VOID : guard',
                    '  ON ROUTINEERROR DO', '    cnt + 1 =: cnt', '  ENDON'] +                    ['  ' + x for x in fill(135)] + ['  mayfail(1) =: g'] +                    ['  ' + x for x in fill(t)] + ['  mayfail(2) =: g'] +                    ['  ' + x for x in fill(20)] + ['ENDROUTINE']
        main_module('EO%d' % (i + 1), ['INTEGER : a, b, c, d, g, cnt'],
                    ['0 =: cnt', 'guard', "OUTPUT(1,'I6',cnt)"], rt2)


def ec():
    # EC1: the arguments of a call, A holds the control variable (STA ,X 6 beside STA ,X I ,B)
    main_module('EC1', ['INTEGER : x'],
                ['two(3) =: x', "OUTPUT(1,'I7',x)"],
                ['ROUTINE VOID, INTEGER (INTEGER, INTEGER) : add(u, v)',
                 '  u + v RETURN', 'ENDROUTINE',
                 'ROUTINE VOID, INTEGER (INTEGER) : two(n)',
                 '  INTEGER : i', '  INTEGER : r', '  0 =: r',
                 '  FOR i IN 0:n DO', '    add(i, i) + r =: r', '  ENDFOR',
                 '  add(n, n) + r RETURN', 'ENDROUTINE'])
    # EC2: STZ into an element between two uses of the variable
    main_module('EC2', ['INTEGER : x'],
                ['f(3) =: x', "OUTPUT(1,'I7',x)"],
                ['ROUTINE VOID, INTEGER (INTEGER) : f(n)',
                 '  INTEGER ARRAY : q(0:3)', '  INTEGER : r', '  INTEGER : s', '  INTEGER : i',
                 '  0 =: s',
                 '  FOR i IN 0:n DO', '    i =: r', '    0 =: q(1)', '    i + s =: s', '  ENDFOR',
                 '  n =: r', '  0 =: q(2)', '  n + s =: s',
                 '  r + s RETURN', 'ENDROUTINE'])
    # EC3: the step of a FOR when A holds the control variable by a plain store behind it
    main_module('EC3', ['INTEGER : x, g'],
                ['f(3) =: x', "OUTPUT(1,'I7',x)", "OUTPUT(1,'I7',g)"],
                ['ROUTINE VOID, INTEGER (INTEGER) : f(n)',
                 '  INTEGER : r', '  INTEGER : i', '  0 =: r',
                 '  FOR i IN 0:n DO', '    r + 1 =: r', '    i =: g', '  ENDFOR',
                 '  r RETURN', 'ENDROUTINE'])
    main_module('EC4', ['INTEGER : x'],
                ['f(3) =: x', "OUTPUT(1,'I7',x)"],
                ['ROUTINE VOID, INTEGER (INTEGER) : f(n)',
                 '  INTEGER : r', '  INTEGER : s', '  INTEGER : i', '  0 =: r',
                 '  FOR i IN 0:n DO', '    r + 1 =: r', '    i =: s', '  ENDFOR',
                 '  r + s RETURN', 'ENDROUTINE'])
    # EC5: X behind the end of a loop (an index loaded before it)
    main_module('EC5', ['INTEGER : x', 'INTEGER ARRAY : p(0:5)'],
                ['2 =: p(1)', '3 =: p(2)', 'f(3, 1) =: x', "OUTPUT(1,'I7',x)"],
                ['ROUTINE VOID, INTEGER (INTEGER, INTEGER) : f(n, k)',
                 '  INTEGER : r', '  INTEGER : s', '  INTEGER : i', '  0 =: r',
                 '  p(k) =: s',
                 '  FOR i IN 0:n DO', '    r + 1 =: r', '  ENDFOR',
                 '  p(k) + s + r RETURN', 'ENDROUTINE'])
    # EC6 and EC7: an IMPORTed data-element as the control variable (two modules)
    w('EC6', ['MODULE ec6', 'IMPORT (INTEGER : gi)', 'INTEGER ARRAY : stack(0:300)',
              'INTEGER ARRAY : arr(0:3)', 'INTEGER : r',
              'PROGRAM : main', 'INISTACK stack', '0 =: r',
              'FOR gi IN 0:3 DO', '  gi =: arr(0)', '  gi + r =: r', 'ENDFOR',
              "OUTPUT(1,'I7',r)", 'ENDROUTINE', 'ENDMODULE'])
    w('EC7', ['MODULE ec7', 'EXPORT gi', 'INTEGER : gi', 'ENDMODULE'])


def ed():
    base = ['INTEGER : x', 'INTEGER ARRAY : p(0:3)', 'BYTES : q(0:4)']
    inc = ['ROUTINE VOID,INTEGER (INTEGER) : inc1(v)', '  v + 1 RETURN', 'ENDROUTINE']

    def one(name, expr):
        rt = inc + ['ROUTINE VOID,INTEGER (INTEGER) : acc(n)',
                    '  INTEGER : i', '  INTEGER : s', '  0 =: s',
                    '  FOR i IN 0:n DO', '    i * 2 =: p(i)', '    #a + i =: q(i)', '  ENDFOR']
        rt += ['  ' + l for l in expr] + ['ENDROUTINE']
        main_module(name, base, ['acc(3) =: x', "OUTPUT(1,'I7',x)"], rt)
    one('ED1', ['p(1) - (p(2) * q(3) + inc1(p(3))) + s RETURN'])
    one('ED2', ['p(3) / inc1(p(1)) + s RETURN'])
    one('ED3', ['p(3) MOD inc1(p(1)) + s RETURN'])
    one('ED4', ['IF p(1) < inc1(p(3)) THEN 1 =: s ENDIF', 's RETURN'])
    one('ED5', ['IF p(1) = inc1(p(0)) THEN 1 =: s ENDIF', 's RETURN'])
    one('ED6', ['q(1) * inc1(p(3)) + s RETURN'])
    one('ED7', ['q(1) + (p(2) * q(3) + inc1(p(3))) + s RETURN'])
    one('ED8', ['q(1) - inc1(p(3)) + s RETURN'])
    one('ED9', ['q(3) / inc1(p(1)) + s RETURN'])
    one('EDA', ['IF q(1) < inc1(p(3)) THEN 1 =: s ENDIF', 's RETURN'])


def ee():
    base = ['BYTES : lineb(0:19)', 'INTEGER : j, k']
    fl = ['10 =: j', '14 =: k', "'abcdefghijklmnopqrst' =: lineb"]
    main_module('EE1', base, fl + ["OUTPUT(1,'A1',lineb(j:k))"])
    main_module('EE2', base, fl + ["OUTPUT(1,'A1',lineb(2:5))"])
    main_module('EE3', base, fl + ["OUTPUT(1,'A1',lineb(j:15))"])
    main_module('EE4', base, fl + ["OUTPUT(1,'A1',lineb(3:k))"])
    main_module('EE5', base, fl + ['show(lineb)'],
                ['ROUTINE VOID,VOID (BYTES) : show(s)',
                 '  INTEGER : a', '  INTEGER : b', '  4 =: a', '  8 =: b',
                 "  OUTPUT(1,'A1',s(a:b))", "  OUTPUT(1,'A1',s(a:7))", 'ENDROUTINE'])


def ef():
    base = ['INTEGER : x, r', 'BYTES : bs(0:7)', 'INTEGER ARRAY : p(0:7)']
    wnt = ['ROUTINE VOID,INTEGER (INTEGER) : wnt(n)', '  n + 1 RETURN', 'ENDROUTINE']

    def one(name, cond, local=False):
        body = (['  BYTES : lb(0:7)'] if local else [])
        rt = wnt + ['ROUTINE VOID,INTEGER (INTEGER, INTEGER) : t(i, k)', '  INTEGER : w'] + body + \
             ['  0 =: r', '  wnt(k) =: w'] + ['  ' + c for c in cond] + ['  r RETURN', 'ENDROUTINE']
        main_module(name, base, ["3 =: bs(2)", "4 =: p(2)", 't(2, 3) =: x', "OUTPUT(1,'I7',x)",
                                 't(2, 2) =: x', "OUTPUT(1,'I7',x)"], rt)
    one('EF1', ['IF bs(i) >< w THEN 1 =: r ENDIF'])
    one('EF2', ['IF bs(i) < w THEN 1 =: r ENDIF'])
    one('EF3', ['IF bs(i) = w THEN 1 =: r ENDIF'])
    one('EF4', ['IF p(i + 1) >< w THEN 1 =: r ENDIF'])
    one('EF5', ['bs(i) =: lb(1)', 'IF lb(i) >< w THEN 1 =: r ENDIF'], local=True)
    one('EF7', ['IF bs(i + 1) >< w THEN 1 =: r ENDIF'])
    main_module('EF6', base, ["3 =: bs(2)", 't(bs, 2, 3) =: x', "OUTPUT(1,'I7',x)"],
                wnt + ['ROUTINE VOID,INTEGER (BYTES, INTEGER, INTEGER) : t(s, i, k)', '  INTEGER : w',
                       '  0 =: r', '  wnt(k) =: w', '  IF s(i) >< w THEN 1 =: r ENDIF',
                       '  r RETURN', 'ENDROUTINE'])


def en():
    """D2: what a routine may be on the ND-100 (BUGS.md nd100 D2)."""
    # EN1: a routine after the main program (the main program calls nothing of it)
    w('EN1', ['MODULE en1', 'INTEGER ARRAY : stack(0:300)', 'INTEGER : x',
              'PROGRAM : main', 'INISTACK stack', '5 =: x', "OUTPUT(1,'I7',x)", 'ENDROUTINE',
              'ROUTINE VOID,INTEGER (INTEGER) : after(n)', '  n + 1 RETURN', 'ENDROUTINE',
              'ENDMODULE'])
    # EN2: INISTACK in a routine that is not the main program
    w('EN2', ['MODULE en2', 'INTEGER ARRAY : stack(0:300)', 'INTEGER : x',
              'ROUTINE VOID,INTEGER (INTEGER) : lib(n)', '  INTEGER ARRAY : own(0:50)',
              '  INISTACK own', '  n + 1 RETURN', 'ENDROUTINE',
              'PROGRAM : main', 'INISTACK stack', 'lib(4) =: x', "OUTPUT(1,'I7',x)",
              'ENDROUTINE', 'ENDMODULE'])
    # EN3: a routine inside a routine
    w('EN3', ['MODULE en3', 'INTEGER ARRAY : stack(0:300)', 'INTEGER : x',
              'ROUTINE VOID,INTEGER (INTEGER) : outer(n)',
              '  ROUTINE VOID,INTEGER (INTEGER) : inner(m)', '    m + 1 RETURN', '  ENDROUTINE',
              '  inner(n) + 1 RETURN', 'ENDROUTINE',
              'PROGRAM : main', 'INISTACK stack', 'outer(4) =: x', "OUTPUT(1,'I7',x)",
              'ENDROUTINE', 'ENDMODULE'])
    # EN4, EN5, EN6: a value of two words: parameter, in-value and out-value, local
    w('EN4', ['MODULE en4', 'INTEGER ARRAY : stack(0:300)', 'INTEGER4 : x',
              'ROUTINE VOID,INTEGER4 (INTEGER4) : twice(n)', '  n + n RETURN', 'ENDROUTINE',
              'PROGRAM : main', 'INISTACK stack', 'twice(70000) =: x', "OUTPUT(1,'I11',x)",
              'ENDROUTINE', 'ENDMODULE'])
    w('EN5', ['MODULE en5', 'INTEGER ARRAY : stack(0:300)', 'INTEGER4 : x',
              'ROUTINE VOID,INTEGER4 (INTEGER) : wide(n)', '  INTEGER4 : loc',
              '  n * 1000 =: loc', '  loc + 1 RETURN', 'ENDROUTINE',
              'PROGRAM : main', 'INISTACK stack', 'wide(70) =: x', "OUTPUT(1,'I11',x)",
              'ENDROUTINE', 'ENDMODULE'])
    w('EN6', ['MODULE en6', 'INTEGER ARRAY : stack(0:300)', 'INTEGER : x',
              'ROUTINE VOID,INTEGER (INTEGER4, INTEGER) : lowpart(n, k)', '  INTEGER4 : t',
              '  INTEGER : r', '  n + k =: t', '  t MOD 1000 =: r', '  r RETURN', 'ENDROUTINE',
              'PROGRAM : main', 'INISTACK stack', 'lowpart(70000, 5) =: x', "OUTPUT(1,'I7',x)",
              'ENDROUTINE', 'ENDMODULE'])


def en7():
    # EN7: two routines after the main program, a data-element declared between them
    w('EN7', ['MODULE en7', 'INTEGER ARRAY : stack(0:300)', 'INTEGER : x, y',
              'PROGRAM : main', 'INISTACK stack', '5 =: x', "OUTPUT(1,'I7',x)", 'ENDROUTINE',
              'ROUTINE VOID,INTEGER (INTEGER) : after1(n)', '  n + x RETURN', 'ENDROUTINE',
              'INTEGER : z',
              'ROUTINE VOID,VOID (INTEGER) : after2(n)', '  n + 1 =: z', 'ENDROUTINE',
              'ENDMODULE'])


def eg():
    """D38: a call as the left operand with other operators and a word element or a BYTES
    element on the right (CE1 was `=` / `><` with a BYTES element)."""
    base = ['INTEGER : x, r', 'BYTES : bs(0:7)', 'INTEGER ARRAY : p(0:7)']
    wnt = ['ROUTINE VOID,INTEGER (INTEGER) : wnt(n)', '  n + 1 RETURN', 'ENDROUTINE']

    def one(name, stmts):
        rt = wnt + ['ROUTINE VOID,INTEGER (INTEGER, INTEGER) : t(i, k)', '  0 =: r'] +              ['  ' + c for c in stmts] + ['  r RETURN', 'ENDROUTINE']
        main_module(name, base, ["3 =: bs(2)", "4 =: p(2)", 't(2, 3) =: x', "OUTPUT(1,'I7',x)",
                                 't(2, 2) =: x', "OUTPUT(1,'I7',x)"], rt)
    one('EG1', ['IF wnt(k) < bs(i) THEN 1 =: r ENDIF'])
    one('EG2', ['IF wnt(k) = p(i) THEN 1 =: r ENDIF'])
    one('EG3', ['IF wnt(k) >= bs(i) THEN 1 =: r ENDIF'])
    one('EG4', ['wnt(k) - p(i) =: r'])
    one('EG5', ['wnt(k) - bs(i) =: r'])
    one('EG6', ['wnt(k) / p(i + 1) =: r'])
    one('EG7', ['wnt(k) + p(i) =: r'])
    one('EG8', ['wnt(k) * bs(i) =: r'])


def eh():
    """D38: the address of a data-element used again 127 and 128 words after its word, with
    comparisons with 0 in between (two words in the first count, fewer in the written ones)."""
    cmp0 = ['IF c = 0 THEN', '0 =: d', 'ENDIF']
    for i in range(30):
        t = 226 + i
        fl = ['c + 1 =: d'] * (t // 3) + ['0 =: d'] * (t % 3)
        main_module('EH%02d' % i, ['INTEGER : a, b, c, d'],
                    ['a + 1 =: b'] + cmp0 * 3 + fl + ['a + 1 =: b', "OUTPUT(1,'I4',b)"])


def es():
    """D41: CASE kinds that were refused: an enumeration data-element of the module, an
    enumeration parameter with a group for every value and no ELSE, a constant selector."""
    ty = 'TYPE colour = ENUMERATION (red, green, blue)'
    w('ES1', ['MODULE es1', 'INTEGER ARRAY : stack(0:300)', ty, 'colour : c', 'INTEGER : r',
              'PROGRAM : main', 'INISTACK stack', 'green =: c',
              'CASE c', 'INCASE red', '1 =: r', 'INCASE green', '2 =: r', 'INCASE blue', '3 =: r',
              'ENDCASE', "OUTPUT(1,'I4',r)", 'ENDROUTINE', 'ENDMODULE'])
    w('ES2', ['MODULE es2', 'INTEGER ARRAY : stack(0:300)', ty, 'INTEGER : x',
              'ROUTINE VOID,INTEGER (colour) : pick(c)', '  INTEGER : r',
              '  CASE c', '  INCASE red', '  1 =: r', '  INCASE green', '  2 =: r',
              '  INCASE blue', '  3 =: r', '  ENDCASE', '  r RETURN', 'ENDROUTINE',
              'PROGRAM : main', 'INISTACK stack', 'pick(blue) =: x', "OUTPUT(1,'I4',x)",
              'ENDROUTINE', 'ENDMODULE'])
    w('ES3', ['MODULE es3', 'INTEGER ARRAY : stack(0:300)', 'INTEGER : r',
              'PROGRAM : main', 'INISTACK stack',
              'CASE 2', 'INCASE 1', '1 =: r', 'INCASE 2', '2 =: r', 'ELSE', '3 =: r',
              'ENDCASE', "OUTPUT(1,'I4',r)", 'ENDROUTINE', 'ENDMODULE'])


def ej():
    """D9: the address of a BYTES data-element used by two OUTPUT statements."""
    main_module('EJ1', ["BYTES : bs(0:7) := 'abcdefgh'"],
                ["OUTPUT(1,'A',bs)", "OUTPUT(1,'A',bs)"])
    main_module('EJ2', ["BYTES : bs(0:7) := 'abcdefgh'", 'INTEGER : a, b'],
                ['a + 1 =: b', "OUTPUT(1,'A',bs)", 'a + 1 =: b', "OUTPUT(1,'A',bs)",
                 "OUTPUT(1,'A',bs)", 'b + 1 =: a'])


def ty():
    """D4: type rules that depend on a size, for the ND-100: which of these PLANC-100 F takes
    (messages only: the front end's answer for --target 100 is compared with the .diag)."""
    decl = ['INTEGER : i', 'INTEGER2 : h', 'INTEGER1 : b', 'INTEGER4 : l', 'INTEGER : r']
    rt = ['ROUTINE VOID,VOID (INTEGER WRITE) : setw(p)', '  1 =: p', 'ENDROUTINE',
          'ROUTINE VOID,VOID (INTEGER2 WRITE) : seth(p)', '  1 =: p', 'ENDROUTINE']
    cases = ['h =: i', 'i =: h', 'b =: i', 'i =: b', 'l =: i', 'i =: l', 'h =: b',
             'setw(h)', 'setw(b)', 'setw(l)', 'seth(i)', 'seth(b)', 'i + h =: r', 'b + b =: r']
    for k, c in enumerate(cases):
        main_module('TY%02d' % k, decl, ['0 =: i', '0 =: h', '0 =: b', '0 =: l', c], rt)


FAM = {'TY': ty, 'EJ': ej, 'ES': es, 'EH': eh, 'EG': eg, 'EO': eo, 'E7': en7, 'EA': ea, 'EB': eb, 'EK': ek, 'EC': ec, 'ED': ed, 'EE': ee, 'EF': ef, 'EN': en}
for f in (sys.argv[1:] or sorted(FAM)):
    FAM[f]()
