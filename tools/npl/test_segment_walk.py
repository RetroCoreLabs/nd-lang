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
    # round 22: the text is laid out like the real sources, a number word may be indented or follow a label
    nw = getattr(sw, "number_word", lambda _l: None)
    check("number word at column 0", nw("*153122") == 0o153122)
    check("number word indented after a label", nw("L1:       *153122") == 0o153122 and nw("   *2 % x") is None)
    # round 23: the reason comment of an indented * line is no part of its words (strip_reason); before, only a line
    # at column 0 lost it, and the round 22 text's indented number words were all missed (0 runs)
    sr = getattr(sw, "strip_reason", lambda l: l)
    check("reason stripped from an indented number word", nw(sr("       *124010" + " " * 20 + "% word as number")) ==
          0o124010 and sr("L3:    *LDA I (5   % R3") == "L3:    *LDA I (5" and sr("A:=1 % x") == "A:=1 % x")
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
    # EXR SA where A is proved from the words to be a bit skip (the shape of resident 020301-020312: AND a mask,
    # SHA ZIN 3, ADD BSKP ONE 0 DT): the walk goes on at P+1 and P+2. 026000 AND (17), SHA ZIN 3, ADD (175206),
    # EXR SA, EXIT, EXIT; cells 026006 = 17, 026007 = 175206
    ex = [0o070006, 0o156403, 0o060005, 0o140650, 0o146142, 0o146142, 0o000017, 0o175206]
    c = sw.run(p, memory(ex), [0o26000], [])[1]
    check("EXR of a register proved to hold a bit skip: P+1 and P+2", 0o26004 in c and 0o26005 in c)
    # the same, but another reached word jumps into the middle (026010 JMP to 026002): A there is not known
    ej = ex + [0o124372]
    c = sw.run(p, memory(ej), [0o26000, 0o26010], [])[1]
    check("EXR value not used when a jump lands inside the words that compute it", 0o26004 not in c)
    # the caller's L kept in a word of memory across a call, then put back (the shape of resident BRELE 010612-010613
    # and 010721, and of 006-S3FS 035365-035366 and 035446-035450): 026000 COPY SL DA, STA (026010), JPL 026007,
    # LDA (026010), COPY SA DL, EXIT; 026007 EXIT (the called code)
    sv = [0o146145, 0o004007, 0o134005, 0o044005, 0o146154, 0o146142, 0o0, 0o146142, 0o0]
    wk = sw.run(p, memory(sv), [0o26000], [])[0]
    check("L kept in a word across a call and loaded back: return L+0", wk.returns(0o26000) == {"L+0"})
    # the same, returning by JMP I through that word: 026003 JMP I (026010)
    sj = list(sv)
    sj[3] = 0o125005
    wk = sw.run(p, memory(sj), [0o26000], [])[0]
    check("L kept in a word, return by JMP I through it: L+0", wk.returns(0o26000) == {"L+0"})
    # the called code writes that word (026007 STZ (026011), EXIT; the word is 026011): the return is not known
    sz = [0o146145, 0o004010, 0o134005, 0o044006, 0o146154, 0o146142, 0o0, 0o000002, 0o146142, 0o0]
    wk = sw.run(p, memory(sz), [0o26000], [])[0]
    check("L kept in a word that the called code writes: open", wk.returns(0o26000) == {"open"})
    # kept in a word of the B block (STA 7,B ... LDA 7,B, as 035366/035446) with a call between: the called code
    # does not write 7,B and does not change B: L+0
    sb = [0o146145, 0o004407, 0o134005, 0o044407, 0o146154, 0o146142, 0o0, 0o146142]
    wk = sw.run(p, memory(sb), [0o26000], [])[0]
    check("L kept in 7,B across a call that leaves 7,B and B alone: L+0", wk.returns(0o26000) == {"L+0"})
    # walk-not-reached.txt made by the tool (not_reached_runs): number words 001001-001002 behind a JMP the walk
    # reaches as code, 001004 behind a data word; 001006 is reached as code and is no run
    nw = {0o1000: 0o124003, 0o1001: 5, 0o1002: 6, 0o1003: 7, 0o1004: 8, 0o1006: 9}
    nr = getattr(sw, "not_reached_runs", None)
    got = nr(p, {0o1001, 0o1002, 0o1004, 0o1006}, {0o1000: "code", 0o1003: "data", 0o1006: "code"}, nw.get,
             lambda x: "EN") if nr else []
    check("not_reached_runs: one line per run, with what stands in front",
          got == ["001001-001002     2 EN       after a direct jump (JMP); word before: 001000 JMP *+3",
                  "001004-001004     1 EN       after a data word; word before: 001003 STZ *+7"])
    # prologue_starts: a symbol-list start inside a proved routine whose five words are the routine's FENTR prologue
    # (same ASTCK and SPUSH cells) is an entry; other words, other cells, or outside the routine are not (IDEAB 061057)
    pm = [0o146142] * 0o50

    def fentr(at, n, astck=0o40, spush=0o41):
        pm[at] = 0o021000 | ((astck - at) & 0o377)
        pm[at + 1], pm[at + 2], pm[at + 3] = 0o146145, 0o146131, 0o170000 | n
        pm[at + 4] = 0o135000 | ((spush - at - 4) & 0o377)

    fentr(0, 0o32)
    fentr(0o10, 0o32)
    fentr(0o20, 0o5, spush=0o42)
    pm[0o30] = 0o170401
    pm[0o40], pm[0o41], pm[0o42] = 0o1000, 0o3752, 0o3753
    starts = [0o26010, 0o26020, 0o26030, 0o26046]
    got = sw.prologue_starts(memory(pm), starts, [(0o26000, 0o26045)])
    check("prologue_starts: the routine's own prologue inside it is an entry", 0o26010 in got)
    check("prologue_starts: another SPUSH cell value is not", 0o26020 not in got)
    check("prologue_starts: words that are no prologue are not", 0o26030 not in got)
    check("prologue_starts: a start outside the routine is not", 0o26046 not in got)
    # round 34: POF turns paging off, so the next word is fetched from physical memory (ND-06.014), which the words
    # do not hold (the physical words were read on one running machine, --physical until round 34): open
    def pmem(seg_words, _phys_words):
        return memory(seg_words)

    check("POF: the path is open (physical memory is not in the words)",
          sw.step(p, memory([0o150404, 0o146142]), 0o26000)["kind"] == "open"
          and sw.Walk(p, memory([0o150404, 0o146142])).returns(0o26000) == {"open"})
    # EXR ST whose T is proved by a small loop (the shape of ERRFATAL 000222-000240): X counts 0..17, T = 150000
    # OR X, so EXR runs TRA 0 .. TRA 17 (A := an internal register; P not written). 026000 000000 (no way in from
    # above); 026001 SAX 0; LDA I ,X (026022 -> 026023 = 150000); COPY SA DD; COPY 0 DX; 026005 SAT 17;
    # SKP IF DT GRE SX; JMP 026016; COPY SX DA; COPY SD DT; RORA SX DT; EXR ST; AAX 1; JMP 026005; 026016 EXIT
    lp = [0o0, 0o171400, 0o047020, 0o146151, 0o146107, 0o171017, 0o141076, 0o124007, 0o146175, 0o146116, 0o145476,
          0o140660, 0o173401, 0o124370, 0o146142, 0o0, 0o0, 0o0, 0o026023, 0o150000]
    lp = lp[:0o16] + [0o146142] + [0o0] * (0o22 - 0o17) + [0o026023, 0o150000]
    c = sw.run(p, pmem(lp, {}), [0o26001], [])[1]
    check("EXR of TRA values proved through a loop: the walk goes on at P+1", 0o26014 in c)
    lq = list(lp)
    lq[0o23] = 0o146142  # T = EXIT OR X: not an instruction that leaves P alone
    c = sw.run(p, pmem(lq, {}), [0o26001], [])[1]
    check("EXR of values that are no TRA stays open", 0o26014 not in c)
    lj = lp + [0o124000 | ((0o26010 - 0o26024) & 0o377)]  # 026024 JMP 026010: a way into the loop from outside
    c = sw.run(p, pmem(lj, {}), [0o26001, 0o26024], [])[1]
    check("EXR loop values not used when a jump from outside lands inside", 0o26014 not in c)
    # round 29: the caller's L + n in a register or word. RADD AD1 DL (146404) is L := L + 0 + 1 (ND-06.014, RADD AD1:
    # dr := dr + sr + 1; RINC 146400 is RADD AD1), so EXIT after it returns to L+1 (L07 006-S3FS 027642)
    ri = [0o146404, 0o146142]
    check("RADD AD1 DL then EXIT: a return to L+1", sw.Walk(p, memory(ri)).returns(0o26000) == {"L+1"})
    # round 34: the caller's L kept in a word THROUGH a pointer cell (the shape of 006-S3FS 026255-026301): STA I and
    # LDA I name the word by the cell's value at run time, which code outside the words can write (SPOP's STA I
    # through RTREF), so the word is not known and the return is open. 026000 COPY SL DA; STA I *+10 (cell 026011 ->
    # 026012); SAA 0; COPY SA DL; LDA I *+5; AAA 1; COPY SA DL; EXIT
    kp = [0o146145, 0o005010, 0o170400, 0o146154, 0o045005, 0o172401, 0o146154, 0o146142, 0o0, 0o026012, 0o0]
    check("L kept in a word through a pointer cell: open (the cell's run-time value is not in the words)",
          sw.Walk(p, memory(kp)).returns(0o26000) == {"open"})
    check("l_key: a store through a pointer cell names no known word", sw.Walk(p, memory(kp)).l_key(0o26001) is None)
    # the same with direct words: 026000 COPY SL DA; STA *+10 (026011); SAA 0; COPY SA DL; LDA *+5 (026011); AAA 1;
    # COPY SA DL; EXIT: a return to L+1
    kq = [0o146145, 0o004010, 0o170400, 0o146154, 0o044005, 0o172401, 0o146154, 0o146142, 0o0, 0o0]
    check("L kept in a word, read back, AAA 1, COPY SA DL, EXIT: a return to L+1",
          sw.Walk(p, memory(kq)).returns(0o26000) == {"L+1"})
    # a caller of that routine goes on at P+2: 026012 JPL I *+3 (026015 -> 026000); 026013 JMP *+0 (L+0, not
    # reached); 026014 EXIT (L+1)
    kc = kq + [0o135003, 0o124000, 0o146142, 0o026000]
    c = sw.run(p, memory(kc), [0o26012], [])[1]
    check("a call of code that returns to L+1 only goes on at P+2", 0o26014 in c and 0o26013 not in c)
    # a word that reached code uses as a pointer cell is not walked as an instruction (006-S3FS 167317 CALL 034062,
    # which returns to L+1 only, onto the pool 167321; 056557 MIN 35,B skipping onto the pool 056561). 026000 JPL I *+2
    # (cell 026002 -> 026004); 026001 EXIT; 026002 the cell; 026004 RADD AD1 DL; EXIT (returns to L+1 = 026002)
    pc = [0o135002, 0o146142, 0o026004, 0o0, 0o146404, 0o146142]
    c = sw.run(p, memory(pc), [0o26000], [])[1]
    check("a pointer cell of a reached JPL I is not walked as code", 0o26002 not in c and 0o26004 in c)
    # round 34: and the path onto it is open (whether the cell runs is not shown by the words)
    check("a path onto a pointer cell is open", any(x == 0o26002 for x, _w in sw.run(p, memory(pc), [0o26000], [])[3]))
    # returns(): the call at 026000 returns to L+1, the pointer cell 026002: that path gives open
    wk = sw.Walk(p, memory(pc))
    wk.cell_words = {0o26002}
    check("returns: a path onto a pointer cell gives open", "open" in wk.returns(0o26000))
    # round 5 (003-S3CP): a path on which the caller's L was only in L and a call then overwrote it is NOT "no return":
    # the called code can leave through a return word of an outer frame (006-S3FS 101500-101517: JPL, then MIN 4,B
    # and JMP I (SPOP) with B the caller's frame), so such a path stays open
    lg = [0o131002, 0o146142, 0o135002, 0o146142, 0o026005, 0o146142]
    check("L overwritten by a call: that path stays open", sw.Walk(p, memory(lg)).returns(0o26000) == {"L+0", "open"})
    # P from a register that holds the caller's L: a return to L+n (S3IMED TCO 026777 COPY SL DD .. 027014 COPY SD DP)
    pd = [0o146141, 0o146112]
    check("COPY SL DD, COPY SD DP: a return to L+0", sw.Walk(p, memory(pd)).returns(0o26000) == {"L+0"})
    check("COPY SD DP with D not the caller's L: open", sw.Walk(p, memory([0o146112])).returns(0o26000) == {"open"})
    # a register that holds the caller's L stays its holder over a call of code shown not to write that register
    # (S3IMED TCO 027007 JPL I (013605), a routine of BSET/BSKP on A only, then 027012 COPY SD DP). 026000 COPY SL DD;
    # 026001 JPL I *+2 (cell 026003 -> 026004); 026002 COPY SD DP; 026003 the cell; 026004 SAA 1; 026005 EXIT
    kd = [0o146141, 0o135002, 0o146112, 0o026004, 0o170401, 0o146142]
    check("D holds L over a call that writes only A: a return to L+0", sw.Walk(p, memory(kd)).returns(0o26000) == {"L+0"})
    kd2 = list(kd)
    kd2[4] = 0o146151  # COPY SA DD: the called code writes D
    check("D written by the called code: open", sw.Walk(p, memory(kd2)).returns(0o26000) == {"open"})
    kd3 = list(kd)
    kd3[4] = 0o153002  # MON 2: a monitor call may write any register
    check("a MON in the called code: open", sw.Walk(p, memory(kd3)).returns(0o26000) == {"open"})
    # round 33 (owner rule 2026-12-22: no assumption in the walk, not even behind a switch). The framed return is out:
    # SPOP (resident 003776-004006, L07) runs ADD I *+11 and STA I *+10 through the cell 004007 (RTREF=004007 in the L07
    # SYMBOL-1-LIST) BEFORE LDD 4,B reads the return word, and the words do not bound the value in RTREF, so
    # they do not show that this store misses word 4 or 5 of the frame (006-S3FS README, round 31 step 3). A framed
    # routine therefore has no proved return: COPY SL DA, JPL I (push), MIN 4,B, SAA -10, JMP I (SPOP)
    seg = [0o146145, 0o135004, 0o040404, 0o170770, 0o125002, 0o003752, 0o003776]
    check("a framed routine: no framed return, open (SPOP stores through RTREF before LDD 4,B)",
          sw.Walk(p, memory(seg)).returns(0o26000) == {"open"})
    # MIN 4,B is an ordinary MIN: it may skip (the no-skip rule rested on word 4 being the caller's L). 026000 COPY SL
    # DA, JPL I (push), MIN 4,B, JMP I (SPOP), 026004 EXIT (only the skip reaches it); the push returns to L+0
    fm = [0o146145, 0o135004, 0o040404, 0o125003, 0o146142, 0o003752, 0o003776]
    check("MIN 4,B is walked with its skip: the word after the skip is code",
          0o26004 in sw.run(p, memory(fm), [0o26000], [])[1])
    # the text after a call of OUTRC's shape (006-S3FS 040730) is no longer taken as skipped: OUTRC returns through
    # MIN 4,B and SPOP, a framed return. A caller at 026064: JPL I (026000), "AB", "C'", EXIT
    outrc = [0o021055, 0o146145, 0o146131, 0o170006, 0o135052, 0o171047, 0o054404, 0o174000, 0o046000, 0o156770,
             0o174200, 0o142065, 0o124036, 0o171044, 0o140065, 0o124007, 0o051037, 0o044037, 0o135037, 0o170412,
             0o135035, 0o124003, 0o051031, 0o135032, 0o146105, 0o156610, 0o171047, 0o142065, 0o124016, 0o171044,
             0o140065, 0o124007, 0o051017, 0o044017, 0o135017, 0o170412, 0o135015, 0o124003, 0o051011, 0o135012,
             0o040404, 0o124334, 0o040404, 0o170772, 0o125006, 0o147417, 0o003752, 0o146273, 0o000215, 0o026063,
             0o003776]
    tx = outrc + [0o146142, 0o135001, 0o026000, 0o040502, 0o041447, 0o146142]
    code = sw.Walk(p, memory(tx)).closure([0o26064])[0]
    check("a call of OUTRC's shape: its returns are open, the walk does not go on past the text",
          0o26066 not in code and 0o26067 not in code and 0o26070 not in code)
    # the rules that rested on the frame word or on one live run are gone from the tool, with their switches:
    # writes_w4, text_end, framed_min, is_spop (frame words), --enter-leave-outte and --window (one nd100x run)
    src = open(os.path.join(HERE, "segment-walk.py")).read()
    check("no writes_w4, text_end, framed_min, frame_entry, is_spop, b_call_rule, window_rule in the tool",
          not any(hasattr(sw.Walk, n) for n in ("writes_w4", "text_end", "frame_entry")) and
          not any(hasattr(sw, n) for n in ("is_spop", "b_call_rule", "window_rule")) and "framed_min" not in src)
    check("no --enter-leave-outte and no --window switch", "--enter-leave-outte" not in src and '"--window"' not in src)
    # JPL I -37,B and JMP I -36,B (S3CP's ENTER and LEAVE through B) stay open: the cells' values are not in the words
    eb = [0o135741, 0o125742, 0o146142]
    check("JPL I -37,B and JMP I -36,B stay open",
          sw.step(p, memory(eb), 0o26000)["kind"] == "open" and sw.step(p, memory(eb), 0o26001)["kind"] == "open")
    # round 34: LEAVE and ELEAV load P from the stack frame's LINK word (ND-06.029.1), not from L: open
    check("LEAVE and ELEAV are open", sw.step(p, memory([0o140136]), 0o26000)["kind"] == "open" and
          sw.step(p, memory([0o140137]), 0o26000)["kind"] == "open")
    # round 34: a symbol-list start is a walk candidate (the list proves a name, not code): kept when its own walk ends
    # in a proved return (026000 EXIT), refused by name when a path is open (026002 POF)
    r = sw.run(p, memory([0o146142, 0o0, 0o150404, 0o146142]), [], [0o26000, 0o26002])
    check("a symbol-list start whose walk ends in a proved return is kept, one with an open path refused",
          0o26000 in r[5] and 0o26002 in r[6] and 0o26002 not in r[1])
    # round 34: no emulator trace (--executed) and no physical words (--physical) in the tool
    check("no --executed, --physical, read_executed, read_physical in the tool",
          "--executed" not in src and "--physical" not in src and not hasattr(sw, "read_executed")
          and not hasattr(sw, "read_physical"))
    # round 37 of the 006-S3FS README: the proved walk (cell_values=False) takes no pointer cell's carved value (point
    # A, not proved). 026000 JPL I *+2 (cell 026002 = 026003), EXIT, the cell, 026003 EXIT
    cv = [0o135002, 0o146142, 0o026003, 0o146142]
    s = sw.step(p, memory(cv), 0o26000, cell_values=False) if "cell_values" in sw.step.__code__.co_varnames else {}
    check("proved walk: JPL I through a cell has no known target", s.get("call") == -1)
    wk0 = sw.Walk(p, memory(cv))
    check("full walk: JPL I through a cell reaches the cell's value", 0o26003 in wk0.closure([0o26000])[0])
    try:
        c, _d, o, _s = sw.Walk(p, memory(cv), cell_values=False).closure([0o26000])
    except TypeError:
        c, o = {0o26003}, []
    check("proved walk: the cell's value is not reached, the call is open", 0o26003 not in c and 0o26001 not in c
          and any(x == 0o26000 for x, _w in o))
    jv = [0o125002, 0o146142, 0o026003, 0o146142]  # JMP I *+2
    try:
        c = sw.Walk(p, memory(jv), cell_values=False).closure([0o26000])[0]
    except TypeError:
        c = {0o26003}
    check("proved walk: JMP I through a cell is open", 0o26003 not in c)
    try:
        c = sw.run(p, memory(ex), [0o26000], [], cell_values=False)[1]
    except TypeError:
        c = {0o26004}
    check("proved walk: EXR whose value comes from a word is open", 0o26004 not in c and 0o26005 not in c)
    pe = getattr(sw, "proved_entries", None)
    check("proved entries: only starts named in the segment's list or an entry table (MCTAB)",
          pe is not None and pe([0o26000, 0o26010, 0o26020], {0o26000}, {0o26020: "MCTAB slot 012"}) ==
          [0o26000, 0o26020])
    # round 38: segment-walk.py takes its table starts from disk-reverse's entry_table_starts, not from SYMBOL-1-LIST
    src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "segment-walk.py"), encoding="utf-8").read()
    check("proved walk entries: from entry_table_starts, no SYMBOL-1-LIST set", "entry_table_starts(" in src and
          'n.get("file") == "SYMBOL-1-LIST"' not in src)
    # cells that do not settle (K05 006-S3FS 154755, 155042, 155044): the only path to the reader of a cell runs
    # through the cell word itself. 026000 SAA 1; 026001 SAA 2 (the cell); 026002 JMP I *-1 (cell 026001). Cells {}:
    # 026002 is reached and reads 026001 as a cell. Cells {026001}: 026001 is not walked, so 026002 is not reached and
    # 026001 is no cell. The code proved under both sets is the code of the walk with their union as cells: 026000;
    # 026001 and 026002 are open (whether 026001 runs as an instruction is not in the words), no stop
    sc = [0o170401, 0o170402, 0o125377, 0o0]
    try:
        r = sw.run(p, memory(sc), [0o26000], [], cell_values=False)
        swing_ok = (r[1] == {0o26000} and 0o26001 in r[0].cell_words and any(x == 0o26001 for x, _w in r[3])
                    and getattr(r[0], "unsettled", None) == {0o26001})
    except RuntimeError as ex:
        print("     ", ex)
        swing_ok = False
    check("cells that swing between two sets: the union is the cells, the words past it are open, named", swing_ok)
    print("%d failed" % len(FAILS))
    return 1 if FAILS else 0


if __name__ == "__main__":
    sys.exit(main())
