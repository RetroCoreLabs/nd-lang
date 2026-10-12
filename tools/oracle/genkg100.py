#!/usr/bin/env python3
"""genkg100.py DIR - write the probes KG1 to KGJ: arithmetic between constants on the
real PLANC-100 F (BUGS.md nd100 D22, docs/be-nd100/const-patterns.md).

    tools/oracle/genkg100.py tests/oracle100
    tools/oracle/run-probes100.sh tests/oracle100/KG?.PLNC

Each probe stores constant expressions into an INTEGER4 (so that all 32 bits of what the
compiler worked out show) or into an INTEGER, and prints every one with I12. The probes
are small on purpose: one that the real compiler never finishes (KGF) costs the whole
time limit of the oracle, and takes everything behind it in the same file with it.
"""
import os
import sys

HEAD = """MODULE %s
INTEGER ARRAY : stack(0:300)
INTEGER : a, b
INTEGER4 : l4
%sPROGRAM : main
INISTACK stack
1 =: a
"""
TAIL = """ENDROUTINE
ENDMODULE
"""


def probe(d, name, lines, decl=''):
    """A line is an expression (stored into l4 and printed), a store (printed from where
    it went) or, with ! in front, a line that is copied as it is."""
    body = HEAD % (name.lower(), decl)
    for ln in lines:
        if ln.startswith('!'):
            body += ln[1:] + '\n'
            continue
        dst = 'b' if ln.endswith('=: b') else 'l4'
        if '=:' not in ln:
            ln += ' =: l4'
        body += ln + '\n' + "OUTPUT(1,'I12',%s)\n" % dst
    body += TAIL
    with open(os.path.join(d, name + '.PLNC'), 'w', newline='\n') as f:
        f.write(body)


def cond(c):
    return ['!IF %s THEN 1 =: b ELSE 2 =: b ENDIF' % c, 'b =: b']


def main():
    if len(sys.argv) != 2:
        sys.stderr.write('usage: genkg100.py DIRECTORY\n')
        return 2
    d = sys.argv[1]
    big = '(-2147483647 - 1)'
    probe(d, 'KG1', ['7 + 3', '7 - 3', '7 * 3', '7 / 3', '(-7) / 3', '7 / (-3)',
                     '300 * 300', '2147483647 + 1', '-2147483647 - 2',
                     '100000 * 100000', '100000 * 100000 / 100000',
                     '7 MOD 3', '(-7) MOD 3', '7 MOD (-3)', '(-7) MOD (-3)',
                     '300 * 300 =: b', '40000 + 40000 =: b'])
    probe(d, 'KG2', ['7 / 0', '(-7) / 0', '0 / 0'])
    probe(d, 'KG3', ['7 MOD 0', '(-7) MOD 0'])
    probe(d, 'KG4', ['2 ** 10', '2 ** 14', '2 ** 15', '2 ** 16', '2 ** 31', '2 ** 32',
                     '3 ** 40', '(-2) ** 31', '0 ** 0', '2 ** 0',
                     '2 ** 14 =: b', '2 ** 15 =: b'])
    probe(d, 'KG5', ['2 ** (-1)', '1 ** (-1)', '(-1) ** (-3)', '0 ** (-1)'])
    probe(d, 'KG6', ['7 SHIFT 2', '(-8) SHIFT (-1)', '1 SHIFT (-1)', '1 SHIFT 15',
                     '1 SHIFT 16', '1 SHIFT 31', '(-8) SHIFT (-31)'])
    probe(d, 'KG7', ['1 SHIFT 32', '1 SHIFT 40', '(-8) SHIFT (-32)', '64 SHIFT 250',
                     '1 SHIFT 257', '1 SHIFT (-250)'])
    probe(d, 'KG8', ['6 AND 3', '6 OR 3', '6 XOR 3', 'NOT 6', '- 7', 'ABS (3 - 7)',
                     'k7 + k3', '17B + 1', '70000 AND 65537', 'NOT 0',
                     '!IF 3 > 4 THEN 1 =: b ELSE 2 =: b ENDIF', 'b =: b',
                     '!IF k7 > k3 THEN 3 =: b ENDIF', 'b =: b'],
          'CONSTANT k7 = 7, k3 = 3\n')
    probe(d, 'KG9', ['a + 4 * 2 =: b', '2 + 4 + a =: b', 'a + 4 + 2 =: b', 'a + 0 =: b',
                     'a + (3 - 3) =: b', '0 + a =: b', 'a - 0 =: b', 'a * 1 =: b',
                     'k7 * 2 + a =: b', 'a - 2 * 3 =: b', 'l4 + 300 * 300',
                     '!7 =: ia(1 + 1)', 'ia(4 - 2) =: b',
                     '!#A =: by(8 + 300)', 'by(8 + 300) =: b',
                     '!sub(65 + (299 MOD 26), by)', '!sub(2 ** 3, by)'],
          'CONSTANT k7 = 7\nINTEGER ARRAY : ia(0:2 * 3)\nBYTES : by(0:9 + 300)\n'
          'ROUTINE VOID, VOID (INTEGER, BYTES) : sub(v, p)\n'
          "OUTPUT(1,'I12',v)\nOUTPUT(1,'I12',MAXINDEX(p,1))\nENDROUTINE\n")
    probe(d, 'KGA', ['100 / 0', '1 / 0', '(-1) / 0', '(-100) / 0', '2147483647 / 0',
                     big + ' / 0', big + ' / (-1)', big + ' MOD (-1)', '0 MOD 0',
                     '100 MOD 0', '7 / 1', '7 / (-1)'])
    probe(d, 'KGB', ['1 SHIFT %d' % n for n in (33, 34, 39, 47, 48, 63, 64, 65, 96, 127,
                                                128, 129, 160, 223, 224, 225, 255, 256)])
    probe(d, 'KGC', ['1073741824 SHIFT (-%d)' % n for n in (30, 31, 32, 33, 34, 40, 63, 64,
                                                            65, 127, 128, 129, 224, 225)]
          + ['(-8) SHIFT (-33)', '(-8) SHIFT (-40)', '(-8) SHIFT (-64)'])
    probe(d, 'KGD', ['1000000 / 7', '(-1000000) / 7', '1000000 / (-7)', '1000000 / 70000',
                     '(-1000000) / 70000', '2147483647 / 1', '2147483647 / 32767',
                     '2147483647 / 32768', '2147483647 / 65535', '2147483647 / 65536',
                     '(-1073741824) / (-32768)', big + ' / 2', '2147483647 / 2147483647',
                     big + ' / 1', big + ' / 3', '2147483647 / 100000',
                     '1000000 MOD 70000'])
    probe(d, 'KGE', ['(-1) ** (-2)', '(-2) ** (-1)', '3 ** (-1)', '(-1) ** (-1)',
                     '1 ** (-2)', '2 ** (-2)', '0 ** 5', '(-3) ** 3', '2 ** 100',
                     '3 ** 100', '(-3) ** 101', '1 ** 100000', '7 ** 65536',
                     '7 ** 65537', '(-1) ** 65537'])
    # the real compiler never finishes this one: its own divide loops on this divisor
    probe(d, 'KGF', ['7 / ' + big])
    probe(d, 'KGH', ['3 ** 32768', '3 ** 65535', '3 ** 65539', '3 ** (-65535)',
                     big + ' / (-2147483647)', '2147483647 / (-2147483647)',
                     big + ' / 32767', big + ' / (-32767)',
                     '(-1073741823) / (-32768)',
                     '1073741824 / (-32768)', '(-2147483647) / 65536',
                     '(-2147483647) / 32768', '2147483647 / 40000', '(-7) MOD 32768',
                     '100000 MOD (-32768)'])
    # where the real compiler's own divide gives another value than the quotient: the
    # dividend -2147483648 with a divisor of 32768 or more in size (BUGS.md nd100 D25)
    probe(d, 'KGJ', [big + ' / 65536', big + ' / 32768', big + ' / (-32768)',
                     big + ' / 65535', big + ' / (-65536)', big + ' MOD 65536'])
    lines = ['ABS ' + big, '-' + big, 'NOT (-1)', '65536 * 65536', '3 - 5 * 2']
    for c in ('TRUE AND FALSE', 'NOT TRUE', '3 = 3', '-1 < 1', '3 >< 3', '3 >= 4',
              '3 <= 3', '40000 > 30000', '65536 = 0', 'TRUE OR FALSE', 'kt AND FALSE'):
        lines += cond(c)
    lines += ['!3 > 4 =: f', '!IF f THEN 1 =: b ELSE 2 =: b ENDIF', 'b =: b',
              '!TRUE AND kt =: f', '!IF f THEN 1 =: b ELSE 2 =: b ENDIF', 'b =: b',
              '!5 =: b', '!DO WHILE 3 > 4', '!6 =: b', '!ENDDO', 'b =: b']
    probe(d, 'KGI', lines, 'CONSTANT kt = TRUE\nBOOLEAN : f\n')
    return 0


if __name__ == '__main__':
    sys.exit(main())
