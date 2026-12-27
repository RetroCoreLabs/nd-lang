"""Label offsets of one NPL unit against L07, with every `*"` line of the unit shown where it falls.

usage: python3 label-offsets.py UNIT.NPL SYMBOL-DIR

UNIT.NPL   a unit of NDInsight SINTRAN/NPL-SOURCE/NPL (listing address in columns 1-6, a `"` may stand before it)
SYMBOL-DIR NDInsight SINTRAN/NPL-SOURCE/SYMBOLS/L07 (every NAME=VALUE in its *.SYMB.TXT files is read)

A label is a name before `:` at the start of a statement, or the name after SUBR/INTEGER/DOUBLE/ARRAY... is not
taken (only code labels). Names are cut to 5 characters, as in the L07 lists. A name defined twice in the lists
with different values is left out. Output: listing line, listing address, name, L07 value, L07 minus listing (octal).
"""
import glob
import re
import sys

ADDR = re.compile(r'^"?([0-7]{6})\s?(.*)$')
LABEL = re.compile(r'^\s*([0-9A-Z]+)\s*:(?!=)')
SYM = re.compile(r'([0-9A-Z]+)=([0-7]{6})\b')


def l07_values(folder):
    vals, bad = {}, set()
    for f in glob.glob(folder + '/*.SYMB.TXT'):
        for m in SYM.finditer(open(f, encoding='latin-1').read()):
            n, v = m.group(1)[:5], int(m.group(2), 8)
            if n in vals and vals[n] != v:
                bad.add(n)
            vals[n] = v
    for n in bad:
        del vals[n]
    return vals


def main():
    vals = l07_values(sys.argv[2])
    for no, line in enumerate(open(sys.argv[1], encoding='latin-1'), 1):
        m = ADDR.match(line.rstrip('\n'))
        if not m:
            continue
        addr, text = int(m.group(1), 8), m.group(2)
        body = text.strip()
        if body.startswith('*"'):
            print(f'{no:5} {addr:06o}  {body}')
            continue
        lm = LABEL.match(text)
        if lm and lm.group(1)[:5] in vals:
            v = vals[lm.group(1)[:5]]
            print(f'{no:5} {addr:06o}    {lm.group(1):12} {v:06o}  {(v - addr) & 0xFFFF:06o}')


main()
