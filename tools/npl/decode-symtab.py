"""Decode the NPL-1896D predefined symbol table from the raw bytes of the BPUN image.

The image is loaded at word 0, big endian, two bytes per word (as Ghidra shows it). An entry is
five words: name (two words, 6-bit characters right-aligned, code = char - 0x40), code, flags,
value. Usage: python -I decode_symtab.py FILE.BPUN START_WORD END_WORD   (hex)
"""
import sys
data = open(sys.argv[1], "rb").read()
start = int(sys.argv[2], 16)
end = int(sys.argv[3], 16)
# The BPUN file on disk has a leading zero block; find the offset where the words of the image
# begin by locating the banner text "NORD PL" (word 0x58EB in Ghidra) and computing back.
pos = data.find(b"NORD PL NOVEMBER 1979")
if pos < 0:
    raise SystemExit("banner not found")
base = pos - 0x58EB * 2
def word(a):
    return (data[base + a * 2] << 8) | data[base + a * 2 + 1]
def unpack(hi, lo):
    v = (hi << 16) | lo
    chars = []
    while v:
        c = v & 0x3F
        chars.append(chr(c + 0x40) if 1 <= c <= 26 else ("<%d>" % c))
        v >>= 6
    return "".join(reversed(chars))
a = start
while a + 5 <= end:
    hi, lo, code, flags, value = (word(a + i) for i in range(5))
    print("%04x  %04x%04x  code=%02x flags=%04x value=%04x  %s" % (a, hi, lo, code, flags, value, unpack(hi, lo)))
    a += 5
