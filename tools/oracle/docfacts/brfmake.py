#!/usr/bin/env python3
# brfmake.py - write the ND-100 object files (BRF) and program files (:PROG) that the doc-fact
# checks give to the REAL BRF-LINKER C01 (see nd100-fact.sh and docs/ndlink/measurements.md section 17).
#
#   brfmake.py OUTDIR HELLO.BRF XMSG-FIDO-L03.PROG
#
# BRF groups (src/ndtools/brf/brf.h, RL = ND-60.066.04): a control byte, then words, high byte first.
# The checksum of a unit is the sum, in 16 bits, of every control byte (as 8 bits) and every
# word from BEG to END, not counting the checksum word; the stored word is chosen so that
# sum + stored = 0 (two's complement) for the right one.
#
# Files written:
#   HELLOA.BRF  the real object of tests/oracle100/HELLO, as PLANC-100 F wrote it
#   HELLOB.BRF  the same with the checksum word replaced by the ONE'S complement of the sum
#               (sum + stored = 177777 octal; what the NDInsight text says)
#   HELLOC.BRF  the same with the checksum word wrong (the right one + 2), as a control
#   T2L.BRF     a hand-made unit WITH the LONGF group: BEG, LONGF, MAIN, LNF of four marker
#               words (1111 2222 3333 4444 hex), LR 1, LR 2, LR 3, LR 0, END, EOF
#   T2N.BRF     the same WITHOUT LONGF (four-byte symbol, as a MAC unit has)
#   T3N.BRF     a second unit without LONGF and without MAIN, markers 5555 6666 7777 8888 hex,
#               loaded after T2L so that it does not start at the beginning of the program
#   T4N.BRF     a unit with AFR, ARF and SRL (four words 1000 2000 3000 4000 hex, AFR 100 2, ARF 3 8,
#               SRL 6, one word EEEE), loaded behind T2L so that it starts at address 8
#   XFIDO.PROG      the copy of XMSG-FIDO-L03.PROG (a real :PROG with a data-bank-copy)
#   XFIDO6.PROG     the same with header word 7 moved to word 6 (word 7 = 0), what the NDInsight
#                   text says the layout is
#   XFIDOZ.PROG     the same with every byte behind the word-7 stretch of the data-bank-copy
#                   (from 40000H + (word7 + 1) * 2) set to zero
import sys
import os


def words(*w):
    return b"".join(bytes([x >> 8, x & 0xFF]) for x in w)


def unit(groups):
    """groups = list of (control, bytes after the control byte). Adds END and the checksum."""
    s = 0
    out = b""
    for c, data in groups:
        out += bytes([c]) + data
        s += c
        for i in range(0, len(data), 2):
            s += (data[i] << 8) | data[i + 1]
    s &= 0xFFFF
    s = (s + 0o21) & 0xFFFF                     # the END control byte counts
    return out + bytes([0o21]) + words((-s) & 0xFFFF), s


def make_t(markers, longf, main):
    g = [(0o17, b"")]
    if longf:
        g.append((0o32, b""))
    if main:
        # the packed name MAIN: 6 bytes with LONGF (00 00 00 34 12 4E), 4 bytes without
        g.append((0o14, bytes.fromhex("0000003412 4e".replace(" ", "")) if longf
                  else bytes.fromhex("0034124e")))
    g.append((0o24, words(len(markers)) + words(*markers)))
    for k in (1, 2, 3, 0):
        g.append((0o02, words(k)))
    body, _ = unit(g)
    return body + bytes([0o23])


def main():
    out, hello, fido = sys.argv[1], sys.argv[2], sys.argv[3]
    os.makedirs(out, exist_ok=True)

    h = open(hello, "rb").read()
    assert h[-1] == 0o23 and h[-4] == 0o21           # END group, checksum word, EOF
    stored = (h[-3] << 8) | h[-2]
    # the sum of the unit without the checksum word: stored = -sum
    s = (-stored) & 0xFFFF
    for name, v in (("HELLOA", stored), ("HELLOB", (0xFFFF - s) & 0xFFFF),
                    ("HELLOC", (stored + 2) & 0xFFFF)):
        open(os.path.join(out, name + ".BRF"), "wb").write(h[:-3] + words(v) + h[-1:])
        print(name, "stored checksum %06o" % v, "sum %06o" % s)

    open(os.path.join(out, "T2L.BRF"), "wb").write(make_t([0x1111, 0x2222, 0x3333, 0x4444], True, True))
    open(os.path.join(out, "T2N.BRF"), "wb").write(make_t([0x1111, 0x2222, 0x3333, 0x4444], False, True))
    open(os.path.join(out, "T3N.BRF"), "wb").write(make_t([0x5555, 0x6666, 0x7777, 0x8888], False, False))

    # T4N: AFR, ARF and SRL with a base that is not 0 (loaded after T2L, so the unit starts at 8):
    # four words 1000 2000 3000 4000, AFR 0100 2, ARF 0003 8, SRL 6, one word EEEE
    g = [(0o17, b""), (0o24, words(4) + words(0x1000, 0x2000, 0x3000, 0x4000)),
         (0o06, words(0x0100, 2)), (0o05, words(0x0003, 8)), (0o12, words(6)),
         (0o24, words(1) + words(0xEEEE))]
    body, _ = unit(g)
    open(os.path.join(out, "T4N.BRF"), "wb").write(body + bytes([0o23]))

    p = bytearray(open(fido, "rb").read())
    w7 = (p[14] << 8) | p[15]
    open(os.path.join(out, "XFIDO.PROG"), "wb").write(p)
    q = bytearray(p)
    q[12], q[13], q[14], q[15] = p[14], p[15], 0, 0
    open(os.path.join(out, "XFIDO6.PROG"), "wb").write(q)
    z = bytearray(p)
    for i in range(0x40000 + (w7 + 1) * 2, len(z)):
        z[i] = 0
    open(os.path.join(out, "XFIDOZ.PROG"), "wb").write(z)
    print("XFIDO header words 6 and 7: %06o %06o, length %d" %
          ((p[12] << 8) | p[13], w7, len(p)))


if __name__ == "__main__":
    main()
