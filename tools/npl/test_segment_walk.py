#!/usr/bin/env python3
"""Unit tests for tools/npl/segment-walk.py (our control-flow walk of a carved segment).

    python3 -I tools/npl/test_segment_walk.py MAC

MAC is our MAC assembler (src/mac): the instruction set comes from its permanent symbol table. The words below are
small made-up memories; the push and SPOP routines copy the shape of the L07 resident words 003752 and 003776.
Exit 0 when every case passes.
"""
import importlib.util
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("segment_walk", os.path.join(HERE, "segment-walk.py"))
sw = importlib.util.module_from_spec(spec)
spec.loader.exec_module(sw)

FAILS = []


def check(name, cond):
    if not cond:
        FAILS.append(name)
        print("FAIL", name)
    else:
        print("ok  ", name)


class Img:
    def __init__(self, base, words):
        self.base, self.words = base, words

    def get(self, x):
        return self.words[x - self.base] if 0 <= x - self.base < len(self.words) else None


# the resident words of L07 003752-004006 (push, then SPOP at 003776), as the carve has them
PUSH = [0o015020, 0o055020, 0o022004, 0o045015, 0o006000, 0o146073, 0o044014, 0o141035, 0o124000, 0o015007,
        0o144073, 0o015006, 0o025007, 0o030401, 0o054400, 0o146142, 0o147422, 0o147421, 0o147410, 0o147417]
SPOP = [0o061011, 0o005010, 0o146137, 0o024404, 0o146154, 0o146113, 0o036001, 0o056000, 0o146142]


def memory(seg_words):
    res = [0] * 0o3752 + PUSH + SPOP + [0o100] * 8
    seg = Img(0o26000, seg_words)
    return sw.Memory(seg, Img(0, res))


def main():
    p = sw.dr.load_perm(sys.argv[1])
    m = memory([0])
    check("is_push: the resident push routine", sw.is_push(p, m, 0o3752))
    check("is_spop: the resident SPOP routine", sw.is_spop(p, m, 0o3776))
    check("is_spop: the push routine is not SPOP", not sw.is_spop(p, m, 0o3752))
    # a framed routine at 026000: COPY SL DA, JPL I (push), MIN 4,B, SAA -10 (the word a skip of MIN would land on,
    # as 006-S3FS 055250-055251 has it), JMP I (SPOP); then its cells
    seg = [0o146145, 0o135004, 0o040404, 0o170770, 0o125002, 0o003752, 0o003776]
    wk = sw.Walk(p, memory(seg))
    check("a framed routine with one MIN 4,B returns to L+1", wk.returns(0o26000) == {"L+1"})
    # without the MIN: L+0
    seg0 = list(seg)
    seg0[2] = 0o170401  # SAA 1
    check("a framed routine without MIN returns to L+0", sw.Walk(p, memory(seg0)).returns(0o26000) == {"L+0"})
    # a write of 4,B (STA 4,B) makes the return not known
    seg1 = list(seg)
    seg1[2] = 0o004404
    check("STA 4,B makes the framed return open", sw.Walk(p, memory(seg1)).returns(0o26000) == {"open"})
    # a caller: JPL to the framed routine; the strict walk goes on at P+2 only (the routine returns to L+1)
    # 026007: JPL to 026000 is displacement -7 (371)
    caller = seg + [0o134371, 0o000000, 0o146142]
    code, data, opens, stops = sw.Walk(p, memory(caller)).closure([0o26007])
    check("after a call that returns to L+1 the walk goes on at P+2, not at P+1",
          0o26011 in code and 0o26010 not in code)
    # an unframed routine that calls and then EXITs: its L is not the caller's any more, so the return is open
    unf = [0o134002, 0o146142, 0o0, 0o146142]  # JPL *+2 -> 026002? 026002 is 0: use 026003
    unf[0] = 0o134003
    check("EXIT after a call in an unframed routine is open", sw.Walk(p, memory(unf)).returns(0o26000) == {"open"})
    check("EXIT with the caller's L returns to L+0", sw.Walk(p, memory(unf)).returns(0o26003) == {"L+0"})
    # the strict walk does not go on after a call whose returns are not known; the browser's rule does
    op = [0o134002, 0o170401, 0o146172]  # JPL *+2 -> 026002: COPY SX DP (P from a register)
    c1 = sw.Walk(p, memory(op)).closure([0o26000])[0]
    c2 = sw.Walk(p, memory(op), assume_return=True).closure([0o26000])[0]
    check("strict walk: no P+1 after a call whose return is not known", 0o26001 not in c1)
    check("browser's rule: P+1 after it", 0o26001 in c2)
    # a pointer cell that reached code writes is not followed
    wr = [0o125002, 0o005001, 0o026003, 0o146142]  # JMP I *+2 (cell 026002 = 026003); STA I *+1 at 026001
    s = sw.step(p, memory(wr), 0o26000)
    check("JMP I through a cell: the cell's value is the target", s["tail"] == 0o26003 and s["cell"] == 0o26002)
    print("%d failed" % len(FAILS))
    return 1 if FAILS else 0


if __name__ == "__main__":
    sys.exit(main())
