#!/usr/bin/env python3
# real-fold-model100.py : the fitted model of the fold arithmetic. Values are (neg, e, M) with M a 55-bit
# integer (2^54 <= M < 2^55), value = M/2^55 * 2^e, or None for zero.
import re
from fractions import Fraction
import importlib.util
import os

_spec = importlib.util.spec_from_file_location(
    "wide", os.path.join(os.path.dirname(os.path.abspath(__file__)), "real-wide100.py"))
wide = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(wide)

W = 55
TIE = "up"         # mul tie rule
LITTIE = "down"

def lit(s):
    v = wide.dec(s)
    return fromfrac(v, "down")

def fromfrac(v, mode):
    if v == 0:
        return None
    neg = v < 0
    a = -v if neg else v
    e, M = wide.split(a, W)
    fl = int(M)
    fr = M - fl
    if mode == "down":
        up = fr > Fraction(1, 2)
    elif mode == "even":
        up = fr > Fraction(1, 2) or (fr == Fraction(1, 2) and (fl & 1))
    elif mode == "up":
        up = fr >= Fraction(1, 2)
    else:
        up = False
    if up:
        fl += 1
    if fl == 1 << W:
        fl >>= 1
        e += 1
    return (neg, e, fl)

def tofrac(x):
    if x is None:
        return Fraction(0)
    neg, e, M = x
    v = Fraction(M, 2 ** W) * Fraction(2) ** e
    return -v if neg else v

def add(a, b, sub=False):
    if sub and b is not None:
        b = (not b[0], b[1], b[2])
    if a is None:
        return b
    if b is None:
        return a
    # larger exponent first
    if (a[1], a[2]) < (b[1], b[2]):
        a, b = b, a
    na, ea, Ma = a
    nb, eb, Mb = b
    d = ea - eb
    Mb = Mb >> d if d < 120 else 0              # truncating alignment
    if na == nb:
        S = Ma + Mb
        e = ea
        if S >= 1 << W:
            S >>= 1                            # carry out: truncating
            e += 1
        return (na, e, S)
    S = Ma - Mb
    if S == 0:
        return None
    e = ea
    while S < 1 << (W - 1):
        S <<= 1
        e -= 1
    return (na, e, S)

def mul(a, b):
    if a is None or b is None:
        return None
    na, ea, Ma = a
    nb, eb, Mb = b
    P = Ma * Mb                    # exact, 2^108 <= P < 2^110, value P/2^110 * 2^(ea+eb)
    # p = P/2^110 in [0.25,1): round to W fraction bits at that scale
    sh = 110 - W
    q = P >> sh
    r = P & ((1 << sh) - 1)
    half = 1 << (sh - 1)
    if TIE == "even":
        up = r > half or (r == half and (q & 1))
    elif TIE == "up":
        up = r >= half
    elif TIE == "down":
        up = r > half
    else:
        up = False
    if up:
        q += 1
    e = ea + eb
    # q is the W-bit rounded fraction: p' = q/2^W, in [0.25, 1]
    if q >= 1 << W:
        q >>= 1
        e += 1
    while q < 1 << (W - 1):
        q <<= 1
        e -= 1
    return (na != nb, e, q)

def div(a, b):
    v = tofrac(a) / tofrac(b)
    return fromfrac(v, "even")

class V:
    def __init__(s, x): s.x = x
    def __add__(s, o): return V(add(s.x, o.x))
    def __sub__(s, o): return V(add(s.x, o.x, True))
    def __mul__(s, o): return V(mul(s.x, o.x))
    def __truediv__(s, o): return V(div(s.x, o.x))
    def __neg__(s): return V(None if s.x is None else (not s.x[0], s.x[1], s.x[2]))

def evalexpr(text):
    t = re.sub(r"(\d+\.\d*(?:E-?\d+)?|\d+E-?\d+)", lambda m: "V(lit('%s'))" % m.group(1), text)
    return eval(t).x

def to_words(x):
    if x is None:
        return [0, 0, 0, 0]
    neg, e, M = x
    return wide.words(neg, e, M)
