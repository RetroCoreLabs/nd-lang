#!/usr/bin/env python3
# verdicts.py - read what run-all.sh collected from the real tools and print one line per
# fact: PASS when the real tool behaved as docs/ndlink/measurements.md section 17 says, FAIL when not.
# It decides nothing by itself: every test is a plain comparison of bytes or text that the
# real tools wrote (domain bytes, program bytes, console text of BRF-LINKER and SINTRAN).
#
#   verdicts.py WORKDIR
#
# WORKDIR holds: r500/NAME.txt (nd500-fact.sh output per case), outA, outB, outC (nd100-fact.sh
# output: transcript.txt and files/). Exit status 0 when every line is PASS.
import os
import re
import sys

W = sys.argv[1]
bad = 0


def say(ok, text):
    global bad
    if not ok:
        bad += 1
    print(("PASS  " if ok else "FAIL  ") + text)


def rd(p):
    return open(os.path.join(W, p), "rb").read()


def txt(p):
    return open(os.path.join(W, p), encoding="latin-1").read()


def words(b, off, n):
    return [(b[off + 2 * i] << 8) | b[off + 2 * i + 1] for i in range(n)]


def section(t, start):
    # the console text between the step "start" and the next step
    i = t.index(">>> " + start)
    j = t.find(">>> ", i + 4)
    return t[i:j if j > 0 else len(t)]


def prog_hex(t, name):
    # bytes 0-31 of the program segment, from nd500-fact.sh output
    out = b""
    for m in re.finditer(r"^004020[01]0: (.*?)  ", t, re.M):
        out += bytes.fromhex(m.group(1).replace(" ", ""))
    return out


# ---- ND-500 lane (ND Linker B01 under nd500x) --------------------------------------------
r = {n[:-4]: txt("r500/" + n) for n in os.listdir(os.path.join(W, "r500"))}
say(all("ERROR" not in r[k] and "rror" not in r[k].split("ND LINKER")[-1]
        for k in ("ENDPLAIN", "ENDTWOS", "ENDBAD", "ENDNONE", "MODOK", "MODSUM", "MODBYTE")),
    "bug 3: ND Linker B01 links NRF files with the right, the two's complement, a wrong and no END "
    "checksum, and a library module with a changed byte, all without a message (it does not check it)")
say(len(prog_hex(r["MODOK"], "")) == 32 and prog_hex(r["MODOK"], "") == prog_hex(r["MODSUM"], "") and
    prog_hex(r["MODOK"], "") != prog_hex(r["MODBYTE"], ""),
    "bug 3: the damaged-byte module changes the program bytes and is not refused")
b = prog_hex(r["AJSOK"], "")
say(b[4] == 0x11 and b[9] == 0x22 and b[5:9] == bytes(4), "bug 4: AJS 4 (no symbolic field) moves the next byte 4 on")
b = prog_hex(r["AJSNEG"], "")
say(b[4:7] == bytes([0x11, 0x77, 0x13]), "bug 4: AJS -2 moves the next byte 2 back")
say("illegal control byte" in r["AJSSYM"], "bug 4: AJS followed by a symbolic field is refused")
say("LRF NRF contol group used" in r["LRFZ"] and prog_hex(r["LRFZ"], "")[:16] == prog_hex(r["REFZ"], "")[:16]
    and prog_hex(r["LRFZ"], "")[5:9] == bytes([8, 0, 0, 0x0B]),
    "bug 5: LRF BB then DEF BB in a later module is filled in exactly as REF BB is")
say(prog_hex(r["LRFDEF"], "")[10:14] == bytes(4) and "1 undefined entries" in r["LRFDEF"],
    "bug 5: LRF of a name that is never defined leaves zeros and one undefined entry")
fa = re.search(r"^00000000: .{4} .{4} (..)(..) (..)", r["TRAPA"], re.M)
fb = re.search(r"^00000000: .{4} .{4} (..)(..) (..)", r["TRAPB"], re.M)
say(fa is not None and fb is not None and fa.group(3) == "f0" and fb.group(3) == "f8",
    "unclear b: FLAGS is F0H without SET-TRAP-CONDITION and F8H with it")

# ---- ND-100 lane (BRF-LINKER C01 and SINTRAN III) ------------------------------------------
a = txt("outA/transcript.txt")
say("Chechsum" not in section(a, "LOAD HELLOA") and "Chechsum" in section(a, "LOAD HELLOB")
    and "Chechsum" in section(a, "LOAD HELLOC"),
    "bug 1: BRF-LINKER accepts HELLO with the two's complement checksum and refuses the one's complement and a wrong one")
for n, want in (("PT2L", [0, 1, 2, 0xFFFF]), ("PT2N", [0, 1, 2, 0xFFFF])):
    p = rd("outA/files/%s.PROG" % n)
    say(words(p, 0x200, 12)[4:8] == want and words(p, 0x200, 4) == [0x1111, 0x2222, 0x3333, 0x4444],
        "bug 2: %s (%s LONGF) at L = 0: LR 1, 2, 3, 0 give %s" %
        (n, "with" if n == "PT2L" else "without", " ".join("%04X" % x for x in want)))
p = rd("outA/files/PT23.PROG")
say(words(p, 0x200, 16)[12:16] == [8, 9, 10, 7], "bug 2: a second unit at L = 8: LR 1, 2, 3, 0 give 8, 9, 10, 7")
bt = txt("outB/transcript.txt")
p = rd("outB/files/PT24.PROG")
say(words(p, 0x200, 14)[8:14] == [0x100A, 0x2100, 0x3000, 0x4000, 0, 0xEEEE],
    "bug 2: AFR 100,2 changes the second word, ARF 3,8 adds 3 + 7, SRL 6 places the next word at 13")
say("Debug           : 000000B - 032154B" in section(a, "PROGRAM-INFORMATION XFIDO   (")
    and "Debug           : 032154B - 000000B" in section(a, "PROGRAM-INFORMATION XFIDO6"),
    "bugs 6, 7: PROGRAM-INFORMATION prints header word 6 as Debug first and word 7 (byte 0EH) as Debug last")
x = rd("outB/files/XFIDO.PROG")
xl = rd("outB/files/XFIDOL.PROG")
xc = rd("outB/files/XFIDOC.PROG")
say(x == xl and len(xc) == 79872 and xc[12:16] == bytes(4) and x[12:16] == bytes([0, 0, 0x34, 0x6C]),
    "bugs 6, 7: COPY-PROGFILE with debug YES gives the same file, with debug NO a file of 79872 bytes with words 6, 7 = 0")
say(any(x[0x40000 + 0x68DA + i] for i in range(0x700)) ,
    "bug 7: the bytes behind the stated length of the part at 40000H are not zero (and the tool copies them)")
e = rd("outB/files/PDBGEXTENDED.PROG")
say(words(e, 0, 8)[6:8] == [0, 2] and len(e) == 264192 and any(e[0x40006:0x40100]),
    "bug 7: a part made by the linker itself (DEBUG-MODE EXTENDED): words 6, 7 = 0, 2 and non-zero bytes behind the 3 words")
c = txt("outC/transcript.txt")
for v in ("PDBGA", "PDBGB", "PDBGC", "PDBGD"):
    say("HELLO, WORLD" in section(c, v + "   (waiting"), "bugs 6, 7: SINTRAN starts %s" % v)
ll = [rd("outC/files/LK%d.DOM" % i)[:4] for i in (1, 2, 3)]
say(len(set(ll)) == 3 and all(l[2:] == bytes(2) for l in ll) and all(rd("outC/files/LK1.DOM")[4:] == rd("outC/files/LK%d.DOM" % i)[4:] for i in (2, 3)),
    "unclear a: three links of one object on real SINTRAN: LINKLOCK %s, lower 16 bits 0, no other byte differs" %
    ", ".join(l.hex().upper() + "H" for l in ll))
sys.exit(1 if bad else 0)
