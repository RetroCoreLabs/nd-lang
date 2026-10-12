#!/usr/bin/env python3
"""genp7.py - multiplication and division by a power of two (BUGS.md nd100 D21): which
constants PLANC-100 F shifts for, with which instruction. Probes SH1 (with sign) and SH2
(a value that is never negative)."""
import os
from genp1 import P

MUL = [2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 4096, 16384, 32768, -2, -4, -256, 3, 1, 0]
DIV = [2, 4, 8, 16, 256, 1024, 16384, -2, 1]


def w(name, decl, var):
    body = ['3000 =: %s' % var] if name == 'SH2' else ['-300 =: %s' % var]
    for c in MUL:
        body += ['%s * %d =: k' % (var, c) if c >= 0 else '%s * (%d) =: k' % (var, c),
                 "OUTPUT(1,'I7',k)"]
    for c in (2, 256, 1024):
        body += ['%d * %s =: k' % (c, var), "OUTPUT(1,'I7',k)"]
    for c in DIV:
        body += ['%s / %d =: k' % (var, c) if c >= 0 else '%s / (%d) =: k' % (var, c),
                 "OUTPUT(1,'I7',k)"]
    for c in (2, 256):
        body += ['%s MOD %d =: k' % (var, c), "OUTPUT(1,'I7',k)"]
    lines = ['MODULE ' + name.lower(), 'INTEGER ARRAY : stack(0:300)', decl,
             'INTEGER : k', 'PROGRAM : main', 'INISTACK stack'] + body + ['ENDROUTINE', 'ENDMODULE']
    open(os.path.join(P, name + '.PLNC'), 'w').write('\n'.join(lines) + '\n')


w('SH1', 'INTEGER : v', 'v')
w('SH2', 'INTEGER RANGE (0:65535) : v', 'v')
print('SH1 SH2')
