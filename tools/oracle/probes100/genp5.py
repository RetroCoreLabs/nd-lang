#!/usr/bin/env python3
import genp3
genp3.names.clear()
for d in (117, 118):
    genp3.w('QB%d' % d, 'a4 = b4', d, 4)
    genp3.w('QD%d' % d, 'a4 < 0', d, 1)
    genp3.w('QF%d' % d, 'a4 >< 0', d, 1)
for d in (118, 119):
    genp3.w('QE%d' % d, 'a4 = 0', d, 1)
genp3.w('QG118', 'a4 >= b4', 118, 4)
genp3.w('QG119', 'a4 >= b4', 119, 4)
print(' '.join(genp3.names))
