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
        check("statements: label and ; split", dr.statements("  AB: A:=1; T:=2 % note") == ["AB:", "A:=1", "T:=2"])
        check("statements: a * line to its end", dr.statements("  *LDA ,X   % x") == ["*LDA ,X"])
        check("lcs", dr.lcs(["a", "b", "c"], ["a", "x", "c"]) == 2)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print("%d failed" % len(FAILS))
    return 1 if FAILS else 0


if __name__ == "__main__":
    sys.exit(main())
