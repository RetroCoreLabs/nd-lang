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
    check("is_push: the resident push routine", sw.is_push(p, m, 0o3752))
    # round 23: the reason comment of an indented * line is no part of its words (strip_reason); before, only a line
    # at column 0 lost it, and the round 22 text's indented number words were all missed (0 runs)
    sr = getattr(sw, "strip_reason", lambda l: l)
    check("reason stripped from an indented number word", nw(sr("       *124010" + " " * 20 + "% word as number")) ==
          0o124010 and sr("L3:    *LDA I (5   % R3") == "L3:    *LDA I (5" and sr("A:=1 % x") == "A:=1 % x")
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
    # a framed routine that calls code which writes word 4 of the frame (B not changed on the way): the return word is
    # not the caller's L any more, so the return is open. 026000 COPY SL DA, JPL I (push), JPL 026007, JMP I (SPOP);
    # 026007 SAA 1, STA 4,B, EXIT (the shape of resident WDATA 003527-003534)
    fw = [0o146145, 0o135004, 0o134005, 0o125003, 0o0, 0o003752, 0o003776, 0o170401, 0o004404, 0o146142]
    check("a call that writes the frame's word 4 makes the framed return open",
          sw.Walk(p, memory(fw)).returns(0o26000) == {"open"})
    # the same callee with B set first (COPY SA DB at 026007): word 4 of another block, the return stays L+0
    fb = fw[:7] + [0o146153, 0o004404, 0o146142]
    check("a write of 4,B after B is set elsewhere leaves the framed return L+0",
          sw.Walk(p, memory(fb)).returns(0o26000) == {"L+0"})
    # a framed routine whose entry jumps to the frame call (006-S3FS 050124: BSET, BSET, JMP *+6, ... COPY SL DA,
    # JPL I (push)): the frame is found through the unconditional JMP. 026000 BSET ZRO 70, JMP *+2; 026003 COPY SL
    # DA, JPL I (push), JMP I (SPOP)
    fj = [0o174070, 0o124002, 0o0, 0o146145, 0o135003, 0o125003, 0o0, 0o003752, 0o003776]
    check("a frame call reached through a JMP at the entry: the framed return is L+0",
          sw.Walk(p, memory(fj)).returns(0o26000) == {"L+0"})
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
    # a framed routine that far-jumps to other code with the frame still in B (006-S3FS 035537 JMP I): the flow
    # goes on there with the same frame, and that code's JMP I (SPOP) returns to L+0. 026000 COPY SL DA, JPL I
    # (push), JMP I (026007); 026007 JMP I (SPOP)
    ft = [0o146145, 0o135004, 0o125004, 0o0, 0o0, 0o003752, 0o026007, 0o125001, 0o003776]
    check("a framed far jump to code other than SPOP goes on with the same frame",
          sw.Walk(p, memory(ft)).returns(0o26000) == {"L+0"})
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
    # text_end: the words of L07 006-S3FS OUTRC (040730-041012) moved to 026000, its print cell (041011, 031030)
    # pointed at an EXIT at 026043. A caller at 026044: JPL I (026000), the text "AB" "C'" , then EXIT. The call
    # returns past the word that holds the byte 047; the text words are data, not code
    outrc = [0o021055, 0o146145, 0o146131, 0o170006, 0o135052, 0o171047, 0o054404, 0o174000, 0o046000, 0o156770,
             0o174200, 0o142065, 0o124036, 0o171044, 0o140065, 0o124007, 0o051037, 0o044037, 0o135037, 0o170412,
             0o135035, 0o124003, 0o051031, 0o135032, 0o146105, 0o156610, 0o171047, 0o142065, 0o124016, 0o171044,
             0o140065, 0o124007, 0o051017, 0o044017, 0o135017, 0o170412, 0o135015, 0o124003, 0o051011, 0o135012,
             0o040404, 0o124334, 0o040404, 0o170772, 0o125006, 0o147417, 0o003752, 0o146273, 0o000215, 0o026063,
             0o003776]
    # outrc is 51 words (026000-026062); behind it: 026063 EXIT (the print cell's target), 026064 JPL I *+1, cell
    # 026065 = 026000, 026066 "AB", 026067 "C'", 026070 EXIT
    tx = outrc + [0o146142, 0o135001, 0o026000, 0o040502, 0o041447, 0o146142]
    wt = sw.Walk(p, memory(tx))
    check("text_end: OUTRC's shape gives the end byte 047", wt.text_end(0o26000) == 0o47)
    code, data, _o, _s = wt.closure([0o26064])
    check("after a call of OUTRC's shape the walk goes on past the text", 0o26070 in code)
    check("after a call of OUTRC's shape the call returns past the text word that holds the 047 byte",
          wt.after_call(0o26064, wt.st(0o26064)) == [0o26070])
    check("the text after the call is data, not code", 0o26066 not in code and 0o26067 not in code and
          data.get(0o26066, "").startswith("inline text"))
    tw = list(outrc)
    tw[12] = 0o124001  # the high byte's exit no longer jumps to the MIN 4,B
    tw[28] = 0o124001
    check("text_end: no exit to MIN 4,B, no text end", sw.Walk(p, memory(tw)).text_end(0o26000) is None)
    tm = list(outrc)
    tm[40] = 0o040405  # the exits jump to MIN 5,B, not to the return-word count MIN 4,B
    tm[42] = 0o040405
    check("text_end: the exit word must be MIN 4,B", sw.Walk(p, memory(tm)).text_end(0o26000) is None)
    # read_executed: level-1 words only, 056250 left out
    import tempfile
    with tempfile.NamedTemporaryFile("w", suffix=".txt", delete=False) as f:
        f.write("# address count levels\n026331 12 1\n052142 1 0\n037005 2 1,3\n056250 1 1\n")
    try:
        got = sw.read_executed(f.name)
    finally:
        os.unlink(f.name)
    check("read_executed: level 1 only, 056250 not taken", got == [0o26331])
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
    # round 28: POF turns paging off, so the next word is fetched from physical memory, not from the page table's
    # word at the same address (ND-06.014; resident ERRFATAL 000241 POF, then JPL I to physical 031346, read on a
    # running L07). Physical words are their own space (PHYS + address); PON goes back to the paged words.
    phys = getattr(sw, "PHYS", 0o200000)

    def pmem(seg_words, phys_words):
        res = [0] * 0o3752 + PUSH + SPOP + [0o100] * 8
        try:
            return sw.Memory(Img(0o26000, seg_words), Img(0, res), phys_words)
        except TypeError:
            return sw.Memory(Img(0o26000, seg_words), Img(0, res))

    # 026000 POF; logical 026001 is the word 000000, physical 026001 is EXIT
    m1 = pmem([0o150404, 0o0], {0o26001: 0o146142})
    check("POF: the next word is the physical word (EXIT there: L+0)", sw.Walk(p, m1).returns(0o26000) == {"L+0"})
    # physical 026001 PON: back to the paged word 026002, EXIT
    m2 = pmem([0o150404, 0o0, 0o146142], {0o26001: 0o150410, 0o26002: 0o0})
    check("PON in physical memory: the next word is the paged one", sw.Walk(p, m2).returns(0o26000) == {"L+0"})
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
    # MIN 4,B in a framed routine adds 1 to the caller's return word (the caller's L, kept by the push routine). It
    # skips only when the word becomes 0, which needs a caller at 177774-177777: in 006-S3FS those are words of the
    # zero tail (173566-177777), so the skip is not a way on. 026000 COPY SL DA, JPL I (push), MIN 4,B, JMP I (SPOP),
    # 026004 EXIT (only the skip reaches it)
    fm = [0o146145, 0o135004, 0o040404, 0o125003, 0o146142, 0o003752, 0o003776]
    wm = sw.Walk(p, memory(fm))
    check("MIN 4,B on the frame's return word does not skip: L+1 only", wm.returns(0o26000) == {"L+1"})
    check("MIN 4,B on the frame's return word: the word after the skip is not code",
          0o26004 not in sw.run(p, memory(fm), [0o26000], [])[1])
    # round 29: the caller's L + n in a register or word. RADD AD1 DL (146404) is L := L + 0 + 1 (ND-06.014, RADD AD1:
    # dr := dr + sr + 1; RINC 146400 is RADD AD1), so EXIT after it returns to L+1 (L07 006-S3FS 027642)
    ri = [0o146404, 0o146142]
    check("RADD AD1 DL then EXIT: a return to L+1", sw.Walk(p, memory(ri)).returns(0o26000) == {"L+1"})
    # the caller's L kept in a word through a pointer cell, L used for other values, the word read back, AAA 1,
    # COPY SA DL, EXIT: a return to L+1 (the shape of 006-S3FS 026255-026301). 026000 COPY SL DA; STA I *+10 (cell
    # 026011 -> 026012); SAA 0; COPY SA DL; LDA I *+5; AAA 1; COPY SA DL; EXIT
    kp = [0o146145, 0o005010, 0o170400, 0o146154, 0o045005, 0o172401, 0o146154, 0o146142, 0o0, 0o026012, 0o0]
    kp = kp[:0o10] + [0o0, 0o026012, 0o0]
    check("L kept in a word, read back, AAA 1, COPY SA DL, EXIT: a return to L+1",
          sw.Walk(p, memory(kp)).returns(0o26000) == {"L+1"})
    # a caller of that routine goes on at P+2: 026013 JPL I *+3 (026016 -> 026000); 026014 JMP *+0 (L+0, not
    # reached); 026015 EXIT (L+1)
    kc = kp + [0o135003, 0o124000, 0o146142, 0o026000]
    c = sw.run(p, memory(kc), [0o26013], [])[1]
    check("a call of code that returns to L+1 only goes on at P+2", 0o26015 in c and 0o26014 not in c)
    # a word that reached code uses as a pointer cell is not walked as an instruction (006-S3FS 167317 CALL 034062,
    # which returns to L+1 only, onto the pool 167321; 056557 MIN 35,B skipping onto the pool 056561). 026000 JPL I *+2
    # (cell 026002 -> 026004); 026001 EXIT; 026002 the cell; 026004 RADD AD1 DL; EXIT (returns to L+1 = 026002)
    pc = [0o135002, 0o146142, 0o026004, 0o0, 0o146404, 0o146142]
    c = sw.run(p, memory(pc), [0o26000], [])[1]
    check("a pointer cell of a reached JPL I is not walked as code", 0o26002 not in c and 0o26004 in c)
    # the ENTER/LEAVE/OUTTE rule (--enter-leave-outte, off by default; NOT PROVED, see b_call_rule). 026000 JPL I -37,B
    # (135741, as S3CP 026751 has it); 026001 EXIT; 026002 a word 0; 026003 EXIT (the called code)
    ec = [0o135741, 0o146142, 0o000000, 0o146142]
    me = memory(ec)
    check("rule off: JPL I -37,B stays open", sw.step(p, me, 0o26000)["kind"] == "open")
    rule = getattr(sw, "b_call_rule", None)
    sysw = [0] * 0o140 + [0o015436, 0o027346, 0o027430, 0o036561] + [0] * 0o34
    try:
        got = rule(Img(0o144000, sysw)) if rule else None
    except ValueError:
        got = None
    check("b_call_rule: the three words at 144141-144143",
          got == {-0o37: 0o027346, -0o36: 0o027430, -0o35: 0o036561})
    try:
        rule(Img(0o144000, [0] * 0o200)) if rule else None
        zero_refused = False
    except ValueError:
        zero_refused = True
    check("b_call_rule: a segment holding 0 there is refused", zero_refused)
    me.b_calls = {-0o37: 0o26003}
    s = sw.step(p, me, 0o26000)
    check("rule on: JPL I -37,B is a call to the cell's word", s["kind"] is None and s["call"] == 0o26003)
    c = sw.run(p, me, [0o26000], [])[1]
    check("rule on: the walk goes on after the call and walks the called code", 0o26001 in c and 0o26003 in c)
    me.b_calls = {-0o35: 0o26003}
    check("rule on: only the displacements of the rule", sw.step(p, me, 0o26000)["kind"] == "open")
    # the window rule (--window LO-HI=SEG, off by default; NOT PROVED, see window_rule). The segment at 030000:
    # 030000 JPL I *+2 (cell 030002 -> 026000); 030001 EXIT; 030002 the cell. The resident is 0 at 026000 (as the L07
    # common code is at 024130-027777); the other segment at 026000 holds EXIT there
    wseg = Img(0o30000, [0o135002, 0o146142, 0o026000])
    wres = Img(0, [0] * 0o30000)
    wimg = Img(0o26000, [0o146142] + [0] * 0o1777)
    mw = sw.Memory(wseg, wres)
    r = sw.run(p, mw, [0o30000], [])
    check("window off: the call into 026000 meets the word 0", any(x == 0o26000 for x, _w in r[4]))
    wr = getattr(sw, "window_rule", None)
    try:
        got = wr("026000-027777=S", {"S": wimg}, wseg) if wr else None
    except ValueError:
        got = None
    check("window_rule: LO-HI=SEG gives the window and the segment's words", got == (0o26000, 0o27777, wimg))
    bad = 0
    for spec, imgs in (("026000=S", {"S": wimg}), ("026000-027777=T", {"S": wimg}),
                       ("026000-030000=S", {"S": wimg}), ("026000-027777=S", {"S": Img(0o26000, [1] * 10)}),
                       ("030000-030001=S", {"S": Img(0o30000, [1] * 2)})):
        try:
            wr(spec, imgs, wseg) if wr else None
        except ValueError:
            bad += 1
    check("window_rule: a bad form, no such segment, a window it does not cover, the segment's own words refused",
          bad == 5)
    mw.windows = [(0o26000, 0o27777, wimg)]
    r = sw.run(p, mw, [0o30000], [])
    check("window on: the call is walked in the other segment's words and returns",
          0o26000 in r[1] and 0o30001 in r[1] and not r[4])
    check("window on: the segment's own words are read from the segment", mw.get(0o30000) == 0o135002)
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
    # round 6 (003-S3CP): the ENTER/LEAVE frame stack, only with --enter-leave-outte (NOT PROVED, b_call_rule). The words
    # at 027346-027465 are 041-S3IMED's (L07) as the carve has them: ENTER 027346, LEAVE forms 027371 (L+2), 027404 and
    # 027417 (L+1), 027430 (L+0), the stack-full/empty exit 027452
    el = [0o030625, 0o014630, 0o044662, 0o064110, 0o130100, 0o146175, 0o054662, 0o022000, 0o034600, 0o032002,
          0o034603, 0o032005, 0o034606, 0o032010, 0o173413, 0o014662, 0o034625, 0o054630, 0o146142, 0o030625,
          0o014630, 0o044662, 0o172765, 0o004662, 0o146157, 0o064063, 0o130452, 0o042001, 0o042001, 0o124034,
          0o030625, 0o146176, 0o044662, 0o172765, 0o004662, 0o146157, 0o064050, 0o130437, 0o042001, 0o012000,
          0o124021, 0o030625, 0o044662, 0o172765, 0o004662, 0o146157, 0o064036, 0o130425, 0o042001, 0o124010,
          0o030625, 0o044662, 0o172765, 0o004662, 0o146157, 0o064025, 0o130414, 0o036002, 0o030600, 0o036005,
          0o030603, 0o036010, 0o030606, 0o026000, 0o146157, 0o146114, 0o034625, 0o146142, 0o044010, 0o004662,
          0o044007, 0o171003, 0o135006, 0o135743, 0o125005, 0o144744, 0o144566, 0o027340, 0o004735, 0o050273]
    ew = [0] * 0o2000
    ew[0o1346:0o1346 + len(el)] = el
    # 026000 COPY SL DD; JPL I -37,B (ENTER); JMP I -36,B (LEAVE)
    ew[0o0:0o3] = [0o146141, 0o135741, 0o125742]
    # 026010 the same with JMP I *+1 through a cell holding 027417 (L+1); 026020 with 027371 (L+2)
    ew[0o10:0o14] = [0o146141, 0o135741, 0o125001, 0o027417]
    ew[0o20:0o24] = [0o146141, 0o135741, 0o125001, 0o027371]
    # 026030 no COPY SL DD: D is not the caller's L when ENTER stores it
    ew[0o30:0o32] = [0o135741, 0o125742]
    # 026040 a call between ENTER and LEAVE of code that writes only A (026050 SAA 1, EXIT)
    ew[0o40:0o45] = [0o146141, 0o135741, 0o135002, 0o125742, 0o026050]
    ew[0o50:0o52] = [0o170401, 0o146142]
    # 026060 the same, the called code stores to the stack pointer -116,B (026070 STA -116,B, EXIT)
    ew[0o60:0o65] = [0o146141, 0o135741, 0o135002, 0o125742, 0o026070]
    ew[0o70:0o72] = [0o004662, 0o146142]
    ew[0o100] = 0o146142  # the OUTTE the error exit calls: EXIT
    rules = {-0o37: 0o027346, -0o36: 0o027430, -0o35: 0o026100}

    def emem(on):
        m2 = sw.Memory(Img(0o26000, ew), Img(0, [0] * 0o20000))
        if on:
            m2.b_calls = dict(rules)
        return m2
    check("enter/leave off: R stays open", sw.Walk(p, emem(False)).returns(0o26000) == {"open"})
    check("enter/leave off: JMP I -36,B stays open", sw.step(p, emem(False), 0o26002)["kind"] == "open")
    s = sw.step(p, emem(True), 0o26002)
    check("rule on: JMP I -36,B is a far jump to LEAVE", s["kind"] is None and s["tail"] == 0o27430)
    wk = sw.Walk(p, emem(True))
    ie, il = getattr(wk, "is_enter", None), getattr(wk, "is_leave", None)
    check("is_enter: ENTER's words give the pointer -116,B, the frame of 13 words and the limit 144744",
          ie is not None and ie(0o27346) == (-0o116, 0o13, 0o144744))
    check("is_leave: the four LEAVE forms return to L+0, L+1, L+1, L+2",
          il is not None and [il(x) for x in (0o27430, 0o27417, 0o27404, 0o27371)] ==
          [(-0o116, 0o13, 0o144566, n) for n in (0, 1, 1, 2)])
    check("is_enter / is_leave: other words are not ENTER or LEAVE",
          ie is not None and il is not None and ie(0o27430) is None and il(0o27346) is None and il(0o26000) is None)
    check("ENTER then LEAVE: L+0 (the error exit stays open)", sw.Walk(p, emem(True)).returns(0o26000) == {"L+0", "open"})
    check("ENTER then LEAVE+1 through a cell: L+1", sw.Walk(p, emem(True)).returns(0o26010) == {"L+1", "open"})
    check("ENTER then LEAVE+2 through a cell: L+2", sw.Walk(p, emem(True)).returns(0o26020) == {"L+2", "open"})
    check("ENTER with D not the caller's L: open", sw.Walk(p, emem(True)).returns(0o26030) == {"open"})
    check("a call that writes only A between ENTER and LEAVE: L+0",
          sw.Walk(p, emem(True)).returns(0o26040) == {"L+0", "open"})
    check("a call that writes the stack pointer between ENTER and LEAVE: open",
          sw.Walk(p, emem(True)).returns(0o26060) == {"open"})
    print("%d failed" % len(FAILS))
    return 1 if FAILS else 0


if __name__ == "__main__":
    sys.exit(main())
