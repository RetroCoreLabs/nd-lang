#!/usr/bin/env python3
"""gendoc100.py - make a document of docs/be-nd100 from its template: the listing lines
are copied out of the real listings, no line is typed.

    tools/oracle/gendoc100.py TEMPLATE OUT.md LISTING-DIRECTORY...

    tools/oracle/run-probes100.sh tests/oracle100/L*.PLNC         # writes oracle-out/nd100
    tools/oracle/gendoc100.py tools/oracle/doc-templates/long-patterns.tpl \
        docs/be-nd100/long-patterns.md oracle-out/nd100
    tools/oracle/check-code-lines.py docs/be-nd100/long-patterns.md oracle-out/nd100

A template is the document with these lines in place of listing lines:

    @@ NAME a b       the lines of NAME.CODE from the first line with the octal address a
                      to the last line with the address b
    @@ NAME ~ text    every line of NAME.CODE that holds the text

NAME.CODE is the real BRF-LINKER's LIST-BRF-CODE of the object the real PLANC-100 wrote,
as tools/oracle/planc100-oracle.sh keeps it: it is looked for as DIRECTORY/*/NAME.CODE in
each directory given, the first one found is taken. A line is written as "address
word-or-group text", which is the form tools/oracle/check-code-lines.py checks.

Exit status: 0 written, 1 a listing or a line was not found, 2 wrong use.
"""
import glob
import os
import re
import sys


def listing(name, roots):
    for root in roots:
        paths = sorted(glob.glob(os.path.join(os.path.expanduser(root), '*', name + '.CODE')))
        if paths:
            rows = []
            with open(paths[0], errors='replace') as f:
                for line in f:
                    m = re.match(r'\s*(\d+)\s+(\d+)\s+([A-Z].*?)\s*$', line)
                    if m:
                        rows.append((m.group(1), m.group(2), ' '.join(m.group(3).split())))
            return rows
    raise SystemExit('gendoc100: no listing %s.CODE under %s' % (name, ', '.join(roots)))


def fmt(row):
    return '%-6s %6s %s' % row


def main():
    if len(sys.argv) < 4:
        sys.stderr.write('usage: gendoc100.py TEMPLATE OUT.md LISTING-DIRECTORY...\n')
        return 2
    roots = sys.argv[3:]
    out = []
    with open(sys.argv[1]) as f:
        for number, line in enumerate(f, 1):
            if not line.startswith('@@ '):
                out.append(line.rstrip('\n'))
                continue
            field = line.split(None, 3)
            rows = listing(field[1], roots)
            if field[2] == '~':
                found = [r for r in rows if field[3].strip() in r[2]]
            else:
                first = [i for i, r in enumerate(rows) if r[0] == field[2]]
                last = [i for i, r in enumerate(rows) if r[0] == field[3].strip()]
                found = rows[first[0]:last[-1] + 1] if first and last else []
            if not found:
                sys.stderr.write('gendoc100: %s:%d: nothing found for %s'
                                 % (sys.argv[1], number, line))
                return 1
            out += [fmt(r) for r in found]
    with open(sys.argv[2], 'w', newline='\n') as f:
        f.write('\n'.join(out) + '\n')
    return 0


if __name__ == '__main__':
    sys.exit(main())
