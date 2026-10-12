#!/usr/bin/env python3
"""genp3.py - where the list of address words is written in front of a relation between
32-bit values: the first skip of the relation stands d words past the call of 5INIT (the
oldest thing on the list). Probes QA..QE with the distance in the name's last digits."""
import os
P = os.environ.get('PROBE_DIR', 'tests/oracle100')
names = []


def w(name, rel, d, pre):
    """pre: the words between the first statement and the first skip of the relation"""
    f = d - 6 - pre         # 5INIT at 502, first statement at 510: 6 words on
    body = ['1 =: v'] * (f // 2) + (['0 =: w'] if f % 2 else [])
    lines = ['MODULE ' + name.lower(), 'INTEGER ARRAY : stack(0:300)',
             'INTEGER4 : a4, b4', 'INTEGER : v, w', 'PROGRAM : main', 'INISTACK stack'] + body + [
             'IF %s THEN 2 =: v ENDIF' % rel, "OUTPUT(1,'I4',v)", 'ENDROUTINE', 'ENDMODULE']
    open(os.path.join(P, name + '.PLNC'), 'w').write('\n'.join(lines) + '\n')
    names.append(name)


for d in (117, 118, 119, 120, 121, 122):
    w('QA%d' % d, 'a4 < b4', d, 4)
for d in (119, 120, 121, 122, 123):
    w('QB%d' % d, 'a4 = b4', d, 4)
for d in (118, 119, 120, 121, 122):
    w('QC%d' % d, 'a4 >< b4', d, 4)
for d in (119, 120, 121, 122, 123):
    w('QD%d' % d, 'a4 < 0', d, 1)
for d in (120, 121, 122, 123):
    w('QE%d' % d, 'a4 = 0', d, 1)
for d in (120, 121, 122, 123):
    w('QF%d' % d, 'a4 >< 0', d, 1)
print(' '.join(names))
