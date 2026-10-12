#!/usr/bin/env python3
"""img2bin.py X.BRF OUT.bin - the unit's words as a flat file OUT.bin (two bytes a word, low
byte first) and a kind file OUT.bin.kind (one line a word: P plain, R relocatable, X a name).
dis.sh runs nd100-dis over the .bin; side.py lists both together. Uses image() of imgcmp.py in
the same folder (set BRFDUMP as there)."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from imgcmp import image  # noqa: E402

w, e = image(sys.argv[1])
open(sys.argv[2], 'wb').write(b''.join(bytes([v & 255, (v >> 8) & 255]) if k != 'X' else b'\0\0' for k, v in w))
open(sys.argv[2] + '.kind', 'w').write('\n'.join('%s %s' % (k, v if isinstance(v, str) else '%06o' % v) for k, v in w))
