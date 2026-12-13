#!/usr/bin/env python3
"""lst.py OURS.s OURS.BRF REAL.BRF [REAL.CODE] [all] - our object and the real one side
by side, lined up by instruction (displacements relative to P left out of the match).

Written in the ND-100 rounds to find, in a big program (the 25 968 words of the chat client),
the few places where our object differs from the one PLANC-100 F made: it prints the blocks
that differ (insert, delete, replace) with our assembly text beside them and the real word
where our text has none. The gate's comparison is brf_same_image in src/ndtools/brf. Set BRFDUMP to the
`brfdump` binary of the build folder (default: build/src/ndtools/brf/brfdump). See also imgcmp.py."""
import difflib
import os
import re
import subprocess
import sys

DUMP = os.environ.get('BRFDUMP', 'build/src/ndtools/brf/brfdump')


def image(path):
    txt = subprocess.run([DUMP, path], capture_output=True, text=True).stdout
    words = []
    for line in txt.splitlines():
        f = line.split()
        if len(f) < 4 or not f[2].isdigit():
            continue
        g = f[3]
        a = f[4:]
        if g == 'LF':
            words.append(('P', int(a[0], 8)))
        elif g == 'LR':
            words.append(('R', int(a[0], 8)))
        elif g == 'REF':
            words.append(('X', a[0]))
        elif g == 'LNF':
            for w in a[1:]:
                words.append(('P', int(w, 8)))
        elif g == 'AFL':
            words += [('P', 0)] * int(a[0], 8)
        elif g == 'AFR':
            k = int(a[1], 8) - 1
            words[k] = (words[k][0], (words[k][1] + int(a[0], 8)) & 0xffff)
    return words


def key(w):
    if w[0] != 'P':
        return (w[0], 0)
    v = w[1]
    if v < 0o140000 and not (v & 0o400) and v >= 0o4000:
        return ('P', v & 0o177400)      # relative to P: the displacement moves
    if (v & 0o174000) in (0o130000, 0o134000) and not (v & 0o400):
        return ('P', v & 0o177400)
    return w


def ours_text(path):
    t = []
    for line in open(path):
        s = line.split('#')[0].rstrip()
        if not s.strip():
            continue
        m = re.match(r'^(\S+):\s*(.*)$', s)
        if m:
            s = m.group(2)
            if not s.strip():
                continue
        s = s.strip()
        if s.startswith('.globl') or s.startswith('.stabs') or s.startswith('.text'):
            continue
        if s.startswith('.space'):
            t += ['.space'] * int(s.split()[1])
            continue
        t.append(s)
    return t


def real_text(path):
    d = {}
    if not path or not os.path.exists(path):
        return d
    for line in open(path, errors='replace'):
        m = re.match(r'\s*(\d+)\s+(\d+)\s+([A-Z].*?)\s*$', line)
        if m:
            a = int(m.group(1), 8)
            if a not in d or m.group(3).split()[0] not in ('LNF', 'AFR', 'AFL', 'ENTR', 'SRL', 'LF'):
                d[a] = ' '.join(m.group(3).split())
    return d


def fm(w):
    return '%s %s' % (w[0], w[1] if isinstance(w[1], str) else '%06o' % w[1])


def main():
    o = image(sys.argv[2])
    r = image(sys.argv[3])
    ot = ours_text(sys.argv[1])
    rt = real_text(sys.argv[4] if len(sys.argv) > 4 else None)
    show_all = 'all' in sys.argv
    ctx = 3
    sm = difflib.SequenceMatcher(None, [key(w) for w in o], [key(w) for w in r], autojunk=False)
    print('ours %o words, real %o words' % (len(o), len(r)))
    n = 0
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            if show_all:
                for k in range(i2 - i1):
                    print('    %5o %-9s %-26s | %5o %s' % (i1 + k + 1, fm(o[i1 + k]),
                          ot[i1 + k] if i1 + k < len(ot) else '?', j1 + k + 1,
                          rt.get(j1 + k + 1, '')))
            continue
        n += 1
        print('-- %s' % tag)
        for k in range(max(i1 - ctx, 0), i1):
            print('    %5o %-9s %-26s' % (k + 1, fm(o[k]), ot[k] if k < len(ot) else '?'))
        for k in range(i1, i2):
            print('  O %5o %-9s %-26s' % (k + 1, fm(o[k]), ot[k] if k < len(ot) else '?'))
        for k in range(j1, j2):
            print('  R %39s | %5o %-9s %s' % ('', k + 1, fm(r[k]), rt.get(k + 1, '')))
    print('%d block(s) differ' % n)


main()
