#!/usr/bin/env python3
"""gen-macwords.py - write src/npl/compiler/macwords.inc: the MAC words the real NPL compiler knows.

  python -I tools/npl/gen-macwords.py NPL-1896D.BPUN src/npl/compiler/macwords.inc

The real compiler (NPL-1896D, found at word 0x5005 to 0x5410 of the loaded image: 207 entries of
five words, flags 0xB000) keeps a table of the words MAC itself defines: instruction names (LDA
IOF ION TRA JMP ...), register fields (DA DT SA ...), MAC commands (KILL LINE ...). A name a
program declares that is one of them is written with a comma in front (probe: a unit that
declares IOF gets ",IOF=*;0"), which makes it a different symbol for MAC. The table is the
compiler's own data, read from the file by decoding its words in order.

Names are 6-bit characters, right aligned in two words, the last character in the lowest bits;
a value below 32 is the letter at +0x40, a value from 32 up is the ASCII character itself.
"""
import sys

BASE_TEXT = b"NORD PL NOVEMBER 1979"


def main():
    if len(sys.argv) != 3:
        sys.exit("usage: gen-macwords.py FILE.BPUN OUT.inc")
    data = open(sys.argv[1], "rb").read()
    pos = data.find(BASE_TEXT)
    if pos < 0:
        sys.exit("banner not found")
    base = pos - 0x58EB * 2

    def word(a):
        return (data[base + a * 2] << 8) | data[base + a * 2 + 1]

    def unpack(hi, lo):
        v = (hi << 16) | lo
        chars = []
        while v:
            c = v & 0x3F
            chars.append(chr(c + 0x40) if c < 32 else chr(c))
            v >>= 6
        return "".join(reversed(chars))

    start = 0x5005
    a = start
    names = []
    while word(a + 3) == 0xB000:
        names.append(unpack(word(a), word(a + 1)))
        a += 5
    if len(names) != 207:
        sys.exit("expected 207 entries, found %d" % len(names))
    with open(sys.argv[2], "w", newline="\n") as f:
        f.write("/* macwords.inc - made by tools/npl/gen-macwords.py from the real compiler; do not edit. */\n")
        f.write("static const char *const MACWORDS[] = {\n")
        for n in sorted(set(names)):
            f.write('    "%s",\n' % n)
        f.write("    NULL\n};\n")
    print(len(names), "entries,", len(set(names)), "different")


main()
