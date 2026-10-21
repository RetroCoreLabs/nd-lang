#!/usr/bin/env python3
# wide.py : helpers for the 55-bit form of the OUTPUT literal.
import sys, random
from fractions import Fraction

def dec(s):
    """exact value of a literal text (first 17 digits count)."""
    neg = s.startswith("-")
    if neg:
        s = s[1:]
    exp = 0
    if "E" in s:
        s, e = s.split("E")
        exp = int(e)
    if "." in s:
        ip, fp = s.split(".")
    else:
        ip, fp = s, ""
    digs = (ip + fp).lstrip("0")
    lead = len(ip + fp) - len(digs)
    # position of the decimal point relative to digs
    point = len(ip) - lead          # digits of the integer part left in digs
    if not digs:
        return Fraction(0)
    n = len(digs)
    if n > 17:
        digs = digs[:17]
    # the digits kept are the first 17; the magnitude stays (the rest counts as zeros)
    v = Fraction(int(digs)) * Fraction(10) ** (point - len(digs) + exp)
    return -v if neg else v

def split(v, W=55):
    """v>0 -> (e, M): v = M/2^W * 2^e, 2^(W-1) <= M < 2^W, M as Fraction (not rounded)."""
    e = 0
    a = v
    while a >= 1:
        a /= 2
        e += 1
    while a < Fraction(1, 2):
        a *= 2
        e -= 1
    return e, a * 2 ** W

def words(neg, e, M):
    """four words from exponent e and integer mantissa M of 55 bits."""
    w0 = (0x8000 if neg else 0) | ((e + 256) << 6) | ((M >> 48) & 0x3F)
    return [w0, (M >> 32) & 0xFFFF, (M >> 16) & 0xFFFF, M & 0xFFFF]

def trunc(v, W=55):
    e, M = split(abs(v), W)
    return words(v < 0, e, int(M))

def near(v, W=55):
    e, M = split(abs(v), W)
    fl = int(M)
    fr = M - fl
    if fr >= Fraction(1, 2):
        fl += 1
    if fl == 1 << W:
        fl >>= 1
        e += 1
    return words(v < 0, e, fl)

def parse_words(s):
    return [int(x, 8) for x in s.split()]

if __name__ == "__main__":
    # pick literals where truncation and nearest differ
    random.seed(int(sys.argv[2]) if len(sys.argv) > 2 else 1)
    n = int(sys.argv[1])
    out = []
    while len(out) < n:
        ip = random.randint(0, 999)
        fp = random.randint(1, 999)
        s = "%d.%03d" % (ip, fp)
        v = dec(s)
        if v == 0:
            continue
        if trunc(v) != near(v):
            out.append(s)
    print(" ".join(out))
