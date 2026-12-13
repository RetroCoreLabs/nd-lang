#!/usr/bin/env python3
# make-f-cases.py OUTDIR - write the hand-made NRF files of the linker probes N1, N2, N5,
# N6, N7, N8 (no vector), N10, N11 and N12 (docs/ndlink/measurements.md section 14,
# docs/BUGS.md under the same numbers) into OUTDIR. Run as
#
#     python3 tests/ndlink/order/make-f-cases.py tests/ndlink/order
#
# Every file is an NRF module (or several) written byte by byte: grp() makes one group,
# control byte = (control number << 3) | NL, then NL numeric bytes, then for the groups
# that have a symbolic field (DEF, REF, LRF, DDF, DRF, LIB, RMV, SLA, FMO) a length byte
# and the name. The control numbers are those of src/ndtools/ndlink/nrf.h, in decimal here.
#
# The names of the objects used as partners: RAA (LDI A1, REF AA), R1E (the same with the
# name 1EH,"QQ"), RZZ (REF ZZ), DAA (LDI EE, DEF AA, LDI 66; AA = 08000005H), DAD and DAZ
# (DEF AD = 3, DEF AZ = 0), DBB (LDI DD, DEF BB, LDI 55; BB = 0800000BH after N1x).
import os, sys


def grp(num, nl=0, numeric=b"", sym=None):
    out = bytes([(num << 3) | nl]) + numeric
    if sym is not None:
        out += bytes([len(sym)]) + sym
    return out


BEGc, ENDc, LIB, DEF, REF, LRF, DDF, DRF, RMV, SLA, AJS, PMO, DMO, FMO, REP, LDI, ADI, APA, ADA = \
    1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20
MIS, LDN = 26, 27


def beg():
    return grp(BEGc, 2, bytes([0, 2]))


def end():
    return grp(ENDc, 0)


def ldi(*b):
    return grp(LDI, len(b), bytes(b))


def sym(c, n):
    return grp(c, 0, b"", n)


def nm(n):
    return n if isinstance(n, bytes) else n.encode()


C = {}
# --- F1: modules without END in a file without a vector
C["RAA"] = beg() + ldi(0xA1) + sym(REF, b"AA") + end()
C["R1E"] = beg() + ldi(0xA1) + sym(REF, b"\x1eQQ") + end()
C["F1A"] = beg() + sym(DEF, b"AA") + ldi(0x11, 0x22)
C["F1B"] = beg() + sym(DEF, b"\x1eQQ") + ldi(0x11, 0x22)
C["F1C"] = beg() + sym(LIB, b"AA") + sym(DEF, b"AA") + ldi(0x11, 0x22)
C["F1D"] = beg() + sym(DEF, b"AA") + ldi(0x11, 0x22) + sym(REF, b"BB")
C["F1E"] = (beg() + sym(DEF, b"AA") + ldi(0x11, 0x22) + end() +
            beg() + sym(DEF, b"BB") + ldi(0x33, 0x44))
C["F1F"] = beg() + sym(DEF, b"AA") + ldi(0x11, 0x22) + beg() + ldi(0x33) + end()
C["F1G"] = beg() + sym(DEF, b"AA") + grp(DMO) + ldi(0x11, 0x22, 0x33)
C["F1H"] = beg() + sym(DEF, b"AA") + ldi(0x11, 0x22) + grp(REP, 1, bytes([2])) + ldi(0x55)

C["F1I"] = beg() + sym(DEF, b"AA") + ldi(0x11, 0x22) + sym(REF, b"AA")
C["F1J"] = beg() + sym(DEF, b"AA") + ldi(0x11, 0x22) + grp(APA, 1, bytes([0]))
C["F1L"] = beg() + sym(DEF, b"AA") + ldi(0x11, 0x22) + sym(DRF, b"AA")
C["RZZ"] = beg() + ldi(0xA1) + sym(REF, b"ZZ") + end()
C["F1N"] = beg() + sym(LIB, b"ZZ") + sym(DEF, b"ZZ") + ldi(0x11, 0x22)
C["F1O"] = beg() + sym(LIB, b"ZZ") + ldi(0x11, 0x22)
C["F1P"] = (beg() + sym(LIB, b"YY") + sym(DEF, b"YY") + ldi(0x11, 0x22) + end() +
            beg() + sym(LIB, b"ZZ") + sym(DEF, b"ZZ") + ldi(0x33, 0x44))
C["F1Q"] = (beg() + sym(DEF, b"AA") + ldi(0x11, 0x22) + beg() + sym(DEF, b"BB") + ldi(0x33) + end())
C["F1R"] = (beg() + sym(DEF, b"AA") + ldi(0x11, 0x22) + grp(BEGc, 2, bytes([0, 1])) +
            sym(DEF, b"BB") + ldi(0x33) + end())
C["F1S"] = (beg() + sym(DEF, b"AA") + ldi(0x11, 0x22) + sym(DEF, b"BB") + ldi(0x33) + end())
C["F1T"] = (beg() + sym(DEF, b"AA") + ldi(0x11, 0x22) + beg() + sym(DEF, b"BB") + ldi(0x33) +
            end() + end())
C["F1U"] = beg() + beg() + sym(DEF, b"\x1eQQ") + ldi(0x11, 0x22) + end()
C["F1V"] = beg() + sym(DEF, b"AA") + ldi(0x11, 0x22) + end() + end()
C["F1W"] = beg() + sym(DEF, b"AA") + ldi(0x11, 0x22) + end() + ldi(0x99)
C["F1X"] = beg() + sym(DEF, b"AA") + ldi(0x11, 0x22) + end() + sym(DEF, b"BB")
C["F1Y"] = beg() + sym(DEF, b"AA") + ldi(0x11, 0x22) + end() + beg() + sym(DEF, b"BB")
LB = grp(BEGc, 2, bytes([0, 1]))
C["G1"] = LB + grp(DMO) + ldi(0x11) + end() + ldi(0x22) + sym(DEF, b"AA") + sym(DDF, b"BB")
C["G2"] = LB + grp(DMO) + ldi(0x11) + end()
def begn(*b):
    return grp(BEGc, len(b), bytes(b))


def one(b):
    return b + sym(DEF, b"AA") + ldi(0x11, 0x22) + end()


C["N10C"] = one(begn(0, 2, 4))
C["N10A"] = one(begn(0, 2, 4, 5))
C["N10B"] = one(begn(0, 2, 4, 5, 6))
C["N10D"] = one(begn(0, 2, 4, 5, 6, 7))
C["N10E"] = one(begn(0, 2, 0, 9))
C["N10F"] = one(begn(7, 2))
C["N10G"] = one(begn(0, 2, 5))
def one2(b, n):
    return b + sym(DEF, n) + ldi(0x11, 0x22) + end()


C["N10H"] = one2(begn(0, 2, 4, 5, 6), b"AA") + one2(begn(0, 2, 4, 9, 3), b"BB")
C["N10I"] = one2(begn(0, 2, 4, 0, 0), b"AA") + one2(begn(0, 2, 4, 9, 3), b"BB")
C["N10J"] = one2(begn(0, 2, 4, 9, 3), b"AA") + one2(begn(0, 2, 4, 0, 0), b"BB")
for v in (10, 31, 44, 64):
    C["N10V%d" % v] = one2(begn(0, 2, 4, v, 0), b"AA")
C["N10L"] = one2(begn(0, 2, 4, 5, 0), b"AA") + one2(begn(0, 2, 4, 9, 3), b"BB")
# ---- F2
def rep(n):
    return grp(REP, 1, bytes([n & 0xFF]))


CGR0 = grp(MIS, 1, bytes([0]))
CGR1 = grp(MIS, 1, bytes([1]))
# N2: REP count 0 and negative
C["N2A"] = beg() + rep(0) + ldi(0x11) + ldi(0x22) + end()                  # REP 0 of a group
C["N2B"] = beg() + rep(0) + CGR0 + ldi(0x11) + ldi(0x12) + CGR1 + ldi(0x22) + end()
C["N2C"] = beg() + rep(2) + ldi(0x11) + ldi(0x22) + end()                  # baseline
C["N2D"] = beg() + rep(-1) + ldi(0x11) + ldi(0x22) + end()
C["N2E"] = beg() + grp(REP, 0) + ldi(0x11) + ldi(0x22) + end()             # REP with NL 0
# N7: a symbol defined twice
C["N7A"] = beg() + sym(DEF, b"AA") + ldi(0x11) + sym(DEF, b"AA") + ldi(0x22) + end()
C["N7B"] = (beg() + sym(DEF, b"AA") + ldi(0x11) + end() + beg() + sym(DEF, b"AA") + ldi(0x22) +
            end())
C["N7C"] = beg() + sym(DEF, b"AA") + ldi(0x11) + sym(DDF, b"AA") + ldi(0x22) + end()
C["N7D"] = beg() + sym(DDF, b"AA") + ldi(0x11) + sym(DEF, b"AA") + ldi(0x22) + end()
C["N7E"] = (beg() + sym(DEF, b"AA") + ldi(0x11) + sym(REF, b"AA") + end() + beg() +
            sym(DEF, b"AA") + ldi(0x22) + end())
# N6: REF to a DDF symbol, DRF to a DEF symbol (module with the definition first, then later)
C["N6A"] = beg() + sym(DDF, b"AA") + ldi(0x11) + sym(REF, b"AA") + end()
C["N6B"] = beg() + sym(DEF, b"AA") + ldi(0x11) + sym(DRF, b"AA") + end()
C["N6C"] = beg() + sym(REF, b"AA") + ldi(0x11) + end()
C["N6D"] = beg() + sym(DRF, b"AA") + ldi(0x11) + end()
C["N6E"] = beg() + sym(DDF, b"AA") + ldi(0x11) + end()
C["N6F"] = beg() + sym(DEF, b"AA") + ldi(0x11) + end()
# N5: bytes changed while a place waits for an undefined symbol
FMOB4 = grp(FMO, 1, bytes([0xFC]), b"")        # FMO -4: back over the place of the reference
C["N5A"] = beg() + sym(REF, b"AA") + FMOB4 + grp(ADI, 1, bytes([5])) + ldi(0x77) + end()
C["N5B"] = beg() + sym(REF, b"AA") + FMOB4 + sym(REF, b"BB") + ldi(0x77) + end()
C["N5C"] = beg() + sym(REF, b"AA") + FMOB4 + ldi(0x01, 0x02, 0x03, 0x04) + ldi(0x77) + end()
C["N5D"] = beg() + sym(REF, b"AA") + FMOB4 + ldi(0x01) + ldi(0x77) + end()
C["N5E"] = beg() + sym(REF, b"AA") + FMOB4 + grp(ADI, 4, bytes([0, 0, 0, 5])) + ldi(0x77) + end()
C["N5F"] = beg() + sym(REF, b"AA") + FMOB4 + grp(APA, 0) + ldi(0x77) + end()
C["DAA"] = beg() + ldi(0xEE) + sym(DEF, b"AA") + ldi(0x66) + end()
# N11: a library file whose modules have no LIB group
C["LN1"] = (beg() + sym(DEF, b"AA") + ldi(0x11) + end() + beg() + sym(DEF, b"BB") + ldi(0x22) +
            end() + beg() + ldi(0x33) + end())
C["LN2"] = beg() + ldi(0x33, 0x44) + end()
# N12: bytes above or below the load address
C["N12A"] = beg() + ldi(1, 2, 3, 4, 5, 6) + grp(SLA, 4, bytes([0x08, 0, 0, 6]), b"") + ldi(0x77) + end()
C["N12B"] = beg() + ldi(1, 2) + grp(FMO, 1, bytes([8]), b"") + ldi(0x33, 0x44) + end()
C["N12C"] = beg() + ldi(1, 2) + grp(FMO, 1, bytes([8]), b"") + ldi(0x33, 0x44) + grp(PMO) + ldi(0x55) + end()
C["N12D"] = beg() + grp(DMO) + ldi(1, 2, 3, 4, 5, 6) + grp(SLA, 4, bytes([0x08, 0, 0, 6]), b"") + ldi(0x77) + end()
C["N12E"] = beg() + ldi(1, 2, 3, 4, 5, 6) + grp(AJS, 1, bytes([0xFC])) + ldi(0x77) + end()
C["N5G"] = beg() + sym(REF, b"AA") + grp(FMO, 1, bytes([0xFE]), b"") + ldi(0xAB) + ldi(0x77) + end()
C["N5H"] = beg() + sym(REF, b"AA") + grp(FMO, 1, bytes([0xFE]), b"") + sym(REF, b"BB") + ldi(0x77) + end()
C["N5I"] = beg() + sym(REF, b"AA") + FMOB4 + grp(REF, 2, bytes([0, 0]), b"BB") + ldi(0x77) + end()
C["N5J"] = beg() + sym(REF, b"AA") + FMOB4 + sym(REF, b"AA") + ldi(0x77) + end()
C["N5K"] = beg() + sym(REF, b"AA") + FMOB4 + sym(DRF, b"BB") + ldi(0x77) + end()
C["N5L"] = beg() + sym(REF, b"AA") + grp(FMO, 0, b"", b"") + sym(REF, b"BB") + ldi(0x77) + end()
C["N5M"] = beg() + sym(REF, b"AA") + grp(PMO) + sym(REF, b"BB") + ldi(0x77) + end()
C["N5N"] = beg() + sym(REF, b"AA") + sym(REF, b"BB") + ldi(0x77) + end()
C["N5O"] = beg() + sym(REF, b"AA") + grp(FMO, 0, b"", b"") + sym(REF, b"AA") + ldi(0x77) + end()
C["N5P"] = beg() + grp(FMO, 0, b"", b"") + sym(REF, b"AA") + ldi(0x77) + end()
C["N5Q"] = beg() + grp(FMO, 0, b"", b"") + sym(DRF, b"AA") + ldi(0x77) + end()
C["N5R"] = beg() + ldi(1, 2, 3, 4, 5, 6, 7, 8) + grp(FMO, 1, bytes([0xF8]), b"") + sym(REF, b"AA") + end()
def mis(n):
    return grp(MIS, 1, bytes([n]))


# N1: MIS ADD / SUB / MUL / DIV, with AA = 08000005 defined first (DAA)
BASE4 = ldi(0, 0, 0, 0x10)
for nm_, code in (("ADD", 2), ("SUB", 3), ("MUL", 4), ("DIV", 5)):
    C["N1" + {"ADD": "A", "SUB": "S", "MUL": "M", "DIV": "D"}[nm_]] =beg() + BASE4 + FMOB4 + mis(code) + sym(REF, b"AA") + ldi(0x99) + end()
C["N1U"] = beg() + BASE4 + FMOB4 + mis(2) + sym(REF, b"BB") + ldi(0x99) + end()
C["N1N"] = beg() + BASE4 + FMOB4 + mis(2) + grp(REF, 1, bytes([3]), b"AA") + ldi(0x99) + end()
C["N1R"] = beg() + BASE4 + FMOB4 + mis(2) + sym(DRF, b"BB") + ldi(0x99) + end()
for nm_, code in (("T", 3), ("W", 4), ("X", 5)):
    C["N1" + nm_] = beg() + BASE4 + FMOB4 + mis(code) + sym(REF, b"BB") + ldi(0x99) + end()
C["DAD"] = beg() + grp(DEF, 1, bytes([3]), b"AD") + ldi(0x66) + end()
C["DAZ"] = beg() + grp(DEF, 1, bytes([0]), b"AZ") + ldi(0x66) + end()
NEG = ldi(0xFF, 0xFF, 0xFF, 0xF0)
C["N1H"] = beg() + NEG + FMOB4 + mis(5) + sym(REF, b"AD") + ldi(0x99) + end()
C["N1I"] = beg() + NEG + FMOB4 + mis(4) + sym(REF, b"AD") + ldi(0x99) + end()
C["N1J"] = beg() + BASE4 + FMOB4 + mis(5) + sym(REF, b"AZ") + ldi(0x99) + end()
C["N1Y"] = (beg() + BASE4 + FMOB4 + mis(2) + sym(REF, b"AA") + ldi(0, 0, 0, 0x20) + FMOB4 +
            sym(REF, b"AA") + ldi(0x99) + end())
C["LN3"] = beg() + ldi(0x11) + sym(DEF, b"BB") + ldi(0x22) + end()
C["LN4"] = beg() + sym(DEF, b"AA") + sym(DEF, b"BB") + ldi(0x33) + end()
C["LN5"] = beg() + sym(DEF, b"BB") + sym(DEF, b"AA") + ldi(0x44) + end()
C["LN6"] = beg() + sym(DDF, b"BB") + ldi(0x55) + end()
C["LN7"] = beg() + sym(DEF, b"AA") + ldi(0x33) + end() + beg() + ldi(0x44) + end()
C["LN8"] = beg() + sym(REF, b"CC") + ldi(0x66) + end()
C["LN9"] = beg() + sym(DEF, b"AA") + ldi(0x11) + sym(DEF, b"BB") + ldi(0x22) + end()
C["N1Z"] =(beg() + BASE4 + FMOB4 + mis(2) + ldi(0x99) + grp(FMO, 1, bytes([0xFF]), b"") +
            sym(REF, b"AA") + end())
C["N1Q"] = (beg() + BASE4 + FMOB4 + mis(2) + mis(3) + sym(REF, b"AA") + ldi(0x99) + end())
C["N1P"] = (beg() + BASE4 + FMOB4 + mis(2) + grp(PMO) + sym(REF, b"AA") + ldi(0x99) + end())
C["N12F"] = beg() + grp(PMO, 1, bytes([8])) + end()
C["N12G"] = beg() + sym(DEF, b"AA") + end()
C["N12H"] = beg() + sym(REF, b"AA") + end()
C["N12I"] = beg() + ldi(0) + end()
C["N12J"] = beg() + grp(PMO, 1, bytes([8])) + ldi(0x11) + end()
C["N12K"] = beg() + grp(DMO) + ldi(0x11) + end()
C["DBB"] = beg() + ldi(0xDD) + sym(DEF, b"BB") + ldi(0x55) + end()
C["N1E"] = beg() + BASE4 + FMOB4 + mis(2) + ldi(0x99) + end()
C["N1F"] = beg() + BASE4 + mis(2) + sym(REF, b"AA") + ldi(0x99) + end()
C["N1G"] = beg() + BASE4 + FMOB4 + mis(2) + sym(LRF, b"AA") + ldi(0x99) + end()
# F3: a reference to a name of n letters (and to SHORT), for the printed list of undefined
# entries; LONGn.list holds the text the real linker printed (tests/ndlink/long-names.cmake)
for n in (16, 17, 18, 19, 24, 58, 59, 70):
    letters = ("ABCDEFGHIJKLMNOPQRSTUVWXYZ" * 3)[:n].encode()
    C["LONG%d" % n] = beg() + ldi(0x11) + sym(REF, letters) + sym(REF, b"SHORT") + end()
# N19: REF, DRF and LRF with a numeric field of 1 to 3 bytes (docs/ndlink/measurements.md
# section 16). SLA to 08010203H gives a symbol value with four different bytes.
def nref(c, nl, n, s):
    return grp(c, nl, n.to_bytes(nl, "big"), s)


def sla(v):
    return grp(SLA, 4, v.to_bytes(4, "big"), b"")


def n19_three(c, s):
    # NL 1, 2, 3 with the numbers 22H, 4455H, 778899H, then NL 0; a LDI byte between
    return (ldi(0x11) + nref(c, 1, 0x22, s) + ldi(0x33) + nref(c, 2, 0x4455, s) + ldi(0x66) +
            nref(c, 3, 0x778899, s) + ldi(0xAA) + sym(c, s) + ldi(0xBB))


N19NUMS = {1: [0x7F, 0x80, 0x81, 0xFE, 0x01],
           2: [0x0001, 0x00FF, 0x0100, 0x7FFF, 0x8000, 0xFF00, 0x01FF, 0x8001],
           3: [0x000001, 0x0000FF, 0x000100, 0x010000, 0x800000, 0x7FFFFF, 0x123456]}


def n19_many(c, s):
    # every number of N19NUMS, each behind a LDI 11
    o = b""
    for nl in (1, 2, 3):
        for n in N19NUMS[nl]:
            o += ldi(0x11) + nref(c, nl, n, s)
    return o + ldi(0xBB)


N19PRE = ldi(*[0xEE] * 7) + ldi(*[0xEE] * 7) + ldi(0xEE, 0xEE)


def n19_over(s):
    # the places over sixteen bytes EEH, so the bytes a reference leaves alone show
    return (nref(REF, 1, 0x22, s) + nref(REF, 2, 0x4455, s) + nref(REF, 3, 0x778899, s) +
            nref(REF, 1, 0x81, s) + ldi(0xBB))


C["N19A"] = beg() + sla(0x08010203) + sym(DEF, b"AA") + n19_three(REF, b"AA") + end()
C["N19B"] = beg() + sla(0x08010203) + sym(DEF, b"AA") + n19_many(REF, b"AA") + end()
C["N19F"] = beg() + n19_many(REF, b"AA") + sla(0x08010203) + sym(DEF, b"AA") + ldi(0xCC) + end()
C["N19U"] = beg() + sla(0x0801FFFF) + sym(DEF, b"AA") + n19_many(DRF, b"AA") + end()
C["N19D"] = (beg() + grp(DMO) + sla(0x0801FFFF) + sym(DDF, b"AA") + n19_many(DRF, b"AA") +
             end())
C["N19L"] = beg() + sla(0x08010203) + sym(DEF, b"AA") + n19_three(LRF, b"AA") + end()
C["N19MA"] = beg() + n19_three(REF, b"BB") + end()
C["N19MB"] = beg() + sla(0x08010203) + sym(DEF, b"BB") + ldi(0xCC) + end()
C["N19O"] = (beg() + sla(0x08010203) + sym(DEF, b"AA") + N19PRE + sla(0x08010203) +
             nref(REF, 1, 0x22, b"AA") + nref(REF, 2, 0x4455, b"AA") +
             nref(REF, 3, 0x778899, b"AA") + ldi(0xBB) + end())
C["N19OU"] = beg() + sla(0x08010203) + N19PRE + sla(0x08010203) + n19_over(b"ZZ") + end()
C["N19OF"] = (beg() + sla(0x08010203) + N19PRE + sla(0x08010203) + n19_over(b"AA") +
              sla(0x08020000) + sym(DEF, b"AA") + ldi(0xCC) + end())
if __name__ == "__main__":
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    for k, v in C.items():
        open(os.path.join(out, k + ".NRF"), "wb").write(v)
