#!/usr/bin/env python3
# dom-diff-kind.py - compare a domain made on lane 1 (ND Linker B01 under nd500x) with the same
# domain made on lane 2 (ND Linker B01 under SINTRAN III on nd100x with its ND-5000), and say
# whether every byte that differs is one of the two differences already measured
# (docs/ndlink/link-information-format.md section 7, BUGS.md N14):
#
#   LINKLOCK   bytes 0 to 3 of the file: a new number for every link ("a random link lock is
#              assigned", ND-860289-2). Under nd500x it was 0 until ndmonlib d8e2242 made 11B
#              count from the system start; since then it is small but not 0 (0001H for GIO1,
#              2026-12-01), so any value there is this kind.
#   SEGMENT    in the link information (file 202000H up to the program at 402000H): the top
#              byte of an address in the linker's own address space - 18H (segment 3, the
#              domain file) and 10H (segment 2, the linker's table) under nd500x, 08H and 00H
#              (segments 1 and 0) under SINTRAN III.
#
#   dom-diff-kind.py LANE1.DOM LANE2.DOM
#
# Prints one line: "same", "known" (only those two kinds), or "other N first=OFFSET ..." with
# the offsets (hexadecimal) of the first differing bytes that are neither. Exit status 0 for
# same or known, 1 for other, 2 when a file cannot be read.
import sys

LINK_AT, PROGRAM_AT = 0x202000, 0x402000

def main():
    if len(sys.argv) != 3:
        print("usage: dom-diff-kind.py LANE1.DOM LANE2.DOM", file=sys.stderr)
        return 2
    try:
        a = open(sys.argv[1], 'rb').read()
        b = open(sys.argv[2], 'rb').read()
    except OSError as e:
        print(e, file=sys.stderr)
        return 2
    if len(a) != len(b):
        print("other length %d %d" % (len(a), len(b)))
        return 1
    known = 0
    other = []
    for o in range(len(a)):
        x, y = a[o], b[o]
        if x == y:
            continue
        if o < 4:
            known += 1
        elif LINK_AT <= o < PROGRAM_AT and (x, y) in ((0x18, 0x08), (0x10, 0x00)):
            known += 1
        else:
            other.append(o)
    if not known and not other:
        print("same")
        return 0
    if not other:
        print("known")
        return 0
    print("other %d first=%s" % (len(other), ",".join("%X" % o for o in other[:6])))
    return 1

sys.exit(main())
