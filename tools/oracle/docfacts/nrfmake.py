#!/usr/bin/env python3
# nrfmake.py - write the small hand-made ND-500 object files (NRF) that the doc-fact checks
# feed to the REAL ND Linker B01 (see nd500-fact.sh and docs/ndlink/measurements.md section 17).
#
#   nrfmake.py OUTDIR            writes OUTDIR/NAME.NRF for every case below
#
# An NRF group is: control byte = (control number << 3) | NL, then NL numeric bytes
# (big-endian, two's complement), then for the control numbers that have one a symbolic
# field (length byte, then the characters). Control numbers (octal): BEG 1, END 2, DEF 5,
# LRF 7, AJS 14, LDI 21. These numbers are the ones of docs/ndlink/measurements.md, which
# were read from the real libraries; nothing here is taken from the NDInsight digest.
#
# Cases:
#   ENDPLAIN  BEG, LDI 11, LDI 22, END with a 2-byte checksum = plain 16-bit sum of the bytes
#             from the BEG control byte to the END control byte (what the review says)
#   ENDTWOS   the same, checksum = two's complement of that sum (what the NDInsight row says)
#   ENDBAD    the same, checksum = plain sum + 1 (a wrong number, as a control)
#   ENDNONE   the same with NL = 0 (no checksum)
#   AJSOK     BEG, LDI 11, AJS 4 (no symbolic field), LDI 22, END(NL 0)
#   AJSNEG    BEG, LDI 11 12 13, AJS -2, LDI 77, END: where does the 77 land (back two bytes)?
#   LRFDEF    BEG, DEF AA, LDI 11, LRF AA, LDI 22, LRF BB, LDI 33, END (= tests/ndlink/order/N4A.NRF)
#   AJSSYM    BEG, DEF AA, LDI 11, AJS 4 WITH a symbolic field AA, LDI 22, END (the digest form)
#   LRFA, REFA, DEFB   LRFA = BEG, LDI 11, LRF BB, LDI 22, END; REFA = the same with REF;
#             DEFB = BEG, LDI 55, DEF BB, LDI 66, END. Loaded LRFA then DEFB, and REFA then DEFB:
#             is the place of an undefined LRF filled in when BB is defined later, as a REF is?
#   TRAPDEF   BEG, DEF #ILLINDX, LDI 1, END (a module that defines a trap handler name, for
#             SET-TRAP-CONDITION OWN,ENAB,#ILLINDX before CLOSE: the FLAGS byte of the domain)
#   MAIN, MODOK, MODSUM, MODBYTE  (only with a library file as second argument) MAIN = BEG, REF "#FATA", END;
#             MODOK = the real module of PLANC-LIB-F00 that defines #FATA (END checksum right);
#             MODSUM = the same with the stored checksum changed by +1; MODBYTE = the same with one
#             code byte changed and the checksum left as it was.
import os
import sys


def grp(num, nl=0, numeric=b"", sym=None):
    out = bytes([(num << 3) | nl]) + numeric
    if sym is not None:
        out += bytes([len(sym)]) + sym
    return out


def beg():
    return grp(0o1, 2, bytes([0, 2]))          # priority 0, language 2 (PLANC)


def ldi(*b):
    return grp(0o21, len(b), bytes(b))


def end_plain(body):
    # body = every byte from the BEG control byte up to, not including, the END control byte
    pre = body + bytes([(0o2 << 3) | 2])        # the END control byte counts
    s = sum(pre) & 0xFFFF
    return pre, s


def case_end(kind):
    body = beg() + ldi(0x11) + ldi(0x22)
    if kind == "NONE":
        return body + grp(0o2, 0)
    pre, s = end_plain(body)
    v = {"PLAIN": s, "TWOS": (-s) & 0xFFFF, "BAD": (s + 1) & 0xFFFF}[kind]
    return pre + bytes([v >> 8, v & 0xFF])


CASES = {
    "ENDPLAIN": case_end("PLAIN"),
    "ENDTWOS": case_end("TWOS"),
    "ENDBAD": case_end("BAD"),
    "ENDNONE": case_end("NONE"),
    "AJSOK": beg() + ldi(0x11) + grp(0o14, 1, bytes([4])) + ldi(0x22) + grp(0o2, 0),
    "AJSNEG": beg() + ldi(0x11, 0x12, 0x13) + grp(0o14, 1, bytes([0xFE])) + ldi(0x77) + grp(0o2, 0),
    "LRFDEF": (beg() + grp(0o5, 0, b"", b"AA") + ldi(0x11) + grp(0o7, 0, b"", b"AA")
               + ldi(0x22) + grp(0o7, 0, b"", b"BB") + ldi(0x33) + grp(0o2, 0)),
    "AJSSYM": (beg() + grp(0o5, 0, b"", b"AA") + ldi(0x11) + grp(0o14, 1, bytes([4]), b"AA")
               + ldi(0x22) + grp(0o2, 0)),
    "TRAPDEF": beg() + grp(0o5, 0, b"", b"#ILLINDX") + ldi(0x01) + grp(0o2, 0),
    "LRFA": beg() + ldi(0x11) + grp(0o7, 0, b"", b"BB") + ldi(0x22) + grp(0o2, 0),
    "REFA": beg() + ldi(0x11) + grp(0o6, 0, b"", b"BB") + ldi(0x22) + grp(0o2, 0),
    "DEFB": beg() + ldi(0x55) + grp(0o5, 0, b"", b"BB") + ldi(0x66) + grp(0o2, 0),
}

def library_cases(libpath):
    # The module of PLANC-LIB-F00 that defines #FATA: BEG at 3895H, END group (NL 2) at 3A07H
    # (found with nrfscan.py; the stored checksum there equals the plain sum).
    lib = open(libpath, "rb").read()
    mod = bytearray(lib[0x3895:0x3A07 + 3])
    assert mod[0] == 0x0A and mod[-3] == 0x12
    ok = bytes(mod)
    s = bytearray(mod)
    s[-1] = (s[-1] + 1) & 0xFF                  # stored checksum + 1
    b = bytearray(mod)
    assert b[0xC0] == 0x4D and b[0xBF] == 0x89   # the byte of an LDI group (3955H in the file)
    b[0xC0] ^= 0x01                             # one code byte inside the module, checksum left alone
    main = beg() + grp(0o6, 0, b"", b"#FATA") + grp(0o2, 0)
    return {"MAIN": main, "MODOK": ok, "MODSUM": bytes(s), "MODBYTE": bytes(b)}


if __name__ == "__main__":
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    if len(sys.argv) > 2:
        CASES.update(library_cases(sys.argv[2]))
    for name, data in CASES.items():
        with open(os.path.join(out, name + ".NRF"), "wb") as f:
            f.write(data)
        print(name, data.hex())
