#!/usr/bin/env python3
"""genp16.py - probes for the corners of the lists of address words that BUGS.md nd100 D38 ("Still
open") still named, round fifteen (E13). The helpers are those of genp13.py (not imported: that
script writes all its probes when it is loaded).

  EP00..EP19  (a) a THIRD jump to one label (the end of a CASE) whose oldest word is out of reach while
              the word of the second jump is still on the list: group 0 has the first jump, group 1 is
              100 words of filler and has the second, group 2 is T words of filler (T from 120 to
              139) and has the third.
  EM00..EM11  (b) the word of a far jump back, the call of a handler (EK in genp13.py), with two
              comparisons with 0 in the filler between the two calls: each takes one word out of
              the written count, so the edge of EK (T = 240 to 242) moves if the reach is counted
              in the written addresses. T runs from 236 to 258 in steps of 2.
Usage: genp16.py [FAMILY...]   (no argument: all). Writes into PROBE_DIR (default tests/oracle100).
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


def ep():
    for i in range(20):
        t = 120 + i
        body = ['CASE k', 'INCASE 0', '0 =: b', 'INCASE 1'] + fill(100) + ['INCASE 2'] + fill(t) + \
               ['ELSE'] + fill(150) + ['ENDCASE']
        main_module('EP%02d' % i, ['INTEGER : a, b, c, d', 'INTEGER RANGE (0:3) : k'],
                    ['2 =: k'] + body + ["OUTPUT(1,'I4',b)"])


def em():
    rt = ['ROUTINE VOID, INTEGER (INTEGER) : mayfail(p)',
          '  IF p > 5 THEN p ERRETURN ENDIF',
          '  p + 1 RETURN',
          'ENDROUTINE']
    cmp0 = ['IF c = 0 THEN', '0 =: d', 'ENDIF']
    for i in range(12):
        t = 236 + 2 * i
        rt2 = rt + ['ROUTINE VOID, VOID : guard',
                    '  ON ROUTINEERROR DO', '    cnt + 1 =: cnt', '  ENDON'] + \
                   ['  ' + x for x in fill(135)] + ['  mayfail(1) =: g'] + \
                   ['  ' + x for x in cmp0 + cmp0] + ['  ' + x for x in fill(t)] + \
                   ['  mayfail(2) =: g'] + ['  ' + x for x in fill(20)] + ['ENDROUTINE']
        main_module('EM%02d' % i, ['INTEGER : a, b, c, d, g, cnt'],
                    ['0 =: cnt', 'guard', "OUTPUT(1,'I6',cnt)"], rt2)


FAM = {'EP': ep, 'EM': em}

if __name__ == '__main__':
    for f in (sys.argv[1:] or sorted(FAM)):
        FAM[f]()
