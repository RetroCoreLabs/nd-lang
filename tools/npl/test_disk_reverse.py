#!/usr/bin/env python3
"""Unit tests for tools/npl/disk-reverse.py (NPL from the words of a carved routine).

    python3 -I tools/npl/test_disk_reverse.py MAC WORK_DIR

MAC is our MAC assembler (src/mac). The decoder is checked over the whole word space: every one of the 65536 words is
written as MAC text and assembled by our mac, and every word must come back the same. Then small made-up routines: the
literal pool, labels, and the closeness measure. WORK_DIR is made and its files are removed at the end.
Exit 0 when every case passes.
"""
import importlib.util
import os
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("disk_reverse", os.path.join(HERE, "disk-reverse.py"))
dr = importlib.util.module_from_spec(spec)
spec.loader.exec_module(dr)

FAILS = []


def check(name, cond):
    if not cond:
        FAILS.append(name)
        print("FAIL", name)
    else:
        print("ok  ", name)


def main():
    mac, work = sys.argv[1], sys.argv[2]
    os.makedirs(work, exist_ok=True)
    try:
        p = dr.load_perm(mac)
        bad = dr.check_table(p, mac, os.path.join(work, "table"))
        check("all 65536 words come back from their MAC text (%d differ)" % len(bad), not bad)
        check("SAT -1 for 171377 (signed byte)", dr.decode(p, 0o171377)[0] == "SAT -1")
        check("EXIT is the table's whole word", dr.decode(p, 0o146142)[0] == "EXIT")
        check("SKP ST DA LST order", dr.decode(p, 0o143065)[0] == "SKP ST DA LST")
        # a routine of 4 words: LDA (pool), JAZ to the EXIT, EXIT, the pool word (browser: code, code, code, data)
        words = [0o044003, 0o131001, 0o146142, 0o000005]
        lo = 0o1000
        kinds = {lo: "code", lo + 1: "code", lo + 2: "code", lo + 3: "data"}
        text, nout, info = dr.words_to_mac(p, words, lo, lo + 3, lo, kinds, {}, {}, ["EN"])
        check("pool word written as a literal", "LDA (5" in text and info["pool"] == 1)
        check("jump target gets an anonymous label", "JAZ ,0001" in text and "              ,0001=*" in text)
        res = dr.assemble(mac, text.replace("\f", ""), os.path.join(work, "r"), "t", lo)
        check("the routine's MAC text assembles to its words",
              res is not None and [res[0].get(lo + i) for i in range(4)] == words)
        text2, _n, info2 = dr.words_to_mac(p, words, lo, lo + 3, lo, kinds, {}, {}, ["EN"], use_pool=False)
        check("without the pool the word is labelled data", info2["pool"] == 0 and "LDA ,0002" in text2)
        # words before the entry that a jump of the routine reaches are code (PACK 006-S3FS 057374: JMP 057350 at
        # 057375): SAA 1 at lo, EXIT at lo+1, the entry at lo+2 jumps back to lo (JMP -2 = 124376)
        words3 = [0o170401, 0o146142, 0o124376]
        kinds3 = {lo + 2: "code"}
        text3, _n, _i = dr.words_to_mac(p, words3, lo, lo + 2, lo + 2, kinds3, {}, {}, ["EN"])
        check("a jump back into the words before the entry makes them code",
              "SAA 1" in text3 and "\nEXIT\n" in text3 and "\n170401\n" not in text3)
        # JPL I through the next word, which holds an address: one * line "JPL I *1; NAME", as the sources write it
        # (MP-P2-PERF-SAMP.NPL "*JPL I *1; XENDX"): JPL I *+1 (135001), the address of EXIT, EXIT
        words4 = [0o135001, lo + 2, 0o146142]
        kinds4 = {lo: "code", lo + 1: "data", lo + 2: "code"}
        text4, _n, _i = dr.words_to_mac(p, words4, lo, lo + 2, lo, kinds4, {lo + 2: ["XENDX"]}, {}, ["EN"])
        check("JPL I *1; XENDX on one line", "\nJPL I *1; XENDX\n" in text4 and "              XENDX=*" in text4)
        res4 = dr.assemble(mac, text4.replace("\f", ""), os.path.join(work, "r4"), "t", lo)
        check("JPL I *1; XENDX assembles to the words",
              res4 is not None and [res4[0].get(lo + i) for i in range(3)] == words4)
        # a zero displacement as the sources write it: "*LDA ,X" (RP-P2-MSYSU.NPL), not LDA 0,X
        check("LDA ,X", dr.decode(p, 0o046000)[0] == "LDA ,X")
        check("STA ,B", dr.decode(p, 0o004400)[0] == "STA ,B")
        # a JPL through a literal whose value is the start of a routine the browser names: that name (ALTON)
        words5 = [0o135002, 0o146142, 0o004076]
        kinds5 = {lo: "code", lo + 1: "code", lo + 2: "data"}
        text5, n5, _i = dr.words_to_mac(p, words5, lo, lo + 2, lo, kinds5, {}, {}, ["EN"], routine_names={0o4076: "ALTON"})
        check("JPL I (ALTON from the browser's routine name", "JPL I (ALTON" in text5 and "ALTON=4076" in text5)
        # a variable read through a literal (LDA I (ACTMP, MP-P2-PERF-SAMP.NPL "IF ACTMPERFORM=0"): an outside variable
        # declaration ACTMP=*;0, so that npl-rev reads A:=ACTMP; the literal is then an address word of our assembly
        words6 = [0o045002, 0o146142, 0o011072]
        kinds6 = {lo: "code", lo + 1: "code", lo + 2: "data"}
        text6, n6, i6 = dr.words_to_mac(p, words6, lo, lo + 2, lo, kinds6, {}, {0o11072: {"ACTMP"}}, ["EN"])
        check("global through a literal declared as a variable",
              "\nACTMP=*;0\n" in text6 and "LDA I (ACTMP" in text6 and i6.get("globals") == {"ACTMP": 0o11072})
        # every browser label inside the span is printed, also one nothing in the span jumps to: a second entry point
        # (WDATA commoncode 003527 has QFIX at 003533), which needs its own line for a breakpoint; the words stay
        words7 = [0o170401, 0o170402, 0o146142]
        kinds7 = {lo: "code", lo + 1: "code", lo + 2: "code"}
        text7, _n, _i = dr.words_to_mac(p, words7, lo, lo + 2, lo, kinds7, {lo + 1: ["QFIX"]}, {}, ["EN"])
        check("a label nothing jumps to is still printed", "              QFIX=*" in text7)
        res7 = dr.assemble(mac, text7.replace("\f", ""), os.path.join(work, "r7"), "t", lo)
        check("the extra label does not change the words",
              res7 is not None and [res7[0].get(lo + i) for i in range(3)] == words7)
        # each NPL line gets the addresses of the words it compiles to, in match-*.json's form ("line", "text",
        # "addresses" as 6-digit octal); listing rows are (MAC line, address, words, symbol), the npl map gives the NPL
        # line of each MAC line; words outside the span (outside variables before it) are left out
        rows = [(1, 0o777, [0], None), (2, 0o1000, [0o44003], None), (3, 0o1001, [0o131001, 0o146142], None)]
        la = dr.line_addresses("SUBR EN\nEN: A:=5\nEXIT\n", rows, [1, 2, 3], 0o1000, 0o1002)
        check("per-line addresses in match-*.json form",
              la == [{"line": 2, "text": "EN: A:=5", "addresses": ["001000"]},
                     {"line": 3, "text": "EXIT", "addresses": ["001001", "001002"]}])
        # a label line compiles to no word, but it gets the address the label stands for (a breakpoint on QFIX)
        rows2 = [(1, 0o1000, [0o170401], None), (2, 0o1001, [], "QFIX"), (3, 0o1001, [0o146142], None)]
        la2 = dr.line_addresses("A+1\nQFIX:\nEXIT\n", rows2, [1, 2, 3], 0o1000, 0o1001)
        check("a label line gets its label's address",
              {"line": 2, "text": "QFIX:", "addresses": ["001001"]} in la2)
        # level and register fields as the SINTRAN sources write them (counted in NPL-SOURCE: TRR PCR 80, TRA IIC 92,
        # MST PID 139, SRB 10 / IRW ALEVB DP: the level field as its octal value, bits 3-6)
        check("TRR PCR", dr.decode(p, 0o150103)[0] == "TRR PCR")
        check("TRA IIC", dr.decode(p, 0o150005)[0] == "TRA IIC")
        check("MST PID", dr.decode(p, 0o150306)[0] == "MST PID")
        check("TRR 0, not a bare TRR", dr.decode(p, 0o150100)[0] == "TRR 0")
        check("SRB 10", dr.decode(p, 0o152412)[0] == "SRB 10")
        check("statements: label and ; split", dr.statements("  AB: A:=1; T:=2 % note") == ["AB:", "A:=1", "T:=2"])
        check("statements: a * line to its end", dr.statements("  *LDA ,X   % x") == ["*LDA ,X"])
        check("lcs", dr.lcs(["a", "b", "c"], ["a", "x", "c"]) == 2)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print("%d failed" % len(FAILS))
    return 1 if FAILS else 0


if __name__ == "__main__":
    sys.exit(main())
