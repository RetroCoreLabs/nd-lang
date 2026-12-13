#!/usr/bin/env python3
"""pack-domain.py IN.DOM OUT - keep a real domain file as a small golden file.

A domain file from ND Linker B01 is 6 MB long and nearly all of it is zero: the header,
the link information, the program segment and the data segment lie megabytes apart
(docs/ndlink/measurements.md section 3). This writes only the stretches that are not zero,
with where each one lies, and the length of the whole file. Nothing is left out: a test
that reads the packed file knows every byte of the real file - the bytes of the stretches,
and zero everywhere else - so it can compare a WHOLE domain file with it
(src/ndtools/ndlink/tests/packed.h).

The packed file, every number four bytes, most significant byte first:

    "NDDOMPK1"                 eight bytes that name the format
    length of the domain file
    then for each stretch:  its offset in the file, its length, its bytes

Two stretches with fewer than 16 zero bytes between them are written as one.
"""
import struct
import sys

GAP = 16


def pack(data):
    out = bytearray(b"NDDOMPK1")
    out += struct.pack(">I", len(data))
    n = len(data)
    i = 0
    zero_page = bytes(4096)
    while i < n:
        # skip zero bytes, a page at a time where a whole page is zero
        if data[i] == 0:
            if i % 4096 == 0 and data[i:i + 4096] == zero_page[:min(4096, n - i)]:
                i += 4096
            else:
                i += 1
            continue
        start = i
        end = i + 1          # one past the last byte that is not zero
        j = i + 1
        while j < n and j - end < GAP:
            if data[j] != 0:
                end = j + 1
            j += 1
        out += struct.pack(">II", start, end - start)
        out += data[start:end]
        i = end
    return bytes(out)


def main():
    if len(sys.argv) != 3:
        sys.exit("usage: pack-domain.py IN.DOM OUT")
    with open(sys.argv[1], "rb") as f:
        data = f.read()
    packed = pack(data)
    with open(sys.argv[2], "wb") as f:
        f.write(packed)


if __name__ == "__main__":
    main()
