#!/usr/bin/env python3
"""Unit tests for tools/npl/disk-reverse.py (NPL from the words of a carved routine).

    python3 -I tools/npl/test_disk_reverse.py MAC WORK_DIR [NPL]

MAC is our MAC assembler (src/mac), NPL our NPL compiler (src/npl; without it the declare_walk_data cases are left
out). The decoder is checked over the whole word space: every one of the 65536 words is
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
    # our npl (optional third argument): the declare_walk_data cases compile with it
    npl = sys.argv[3] if len(sys.argv) > 3 else None
    os.makedirs(work, exist_ok=True)
    try:
        p = dr.load_perm(mac)
        bad = dr.check_table(p, mac, os.path.join(work, "table"))
        check("all 65536 words come back from their MAC text (%d differ)" % len(bad), not bad)
        check("SAT -1 for 171377 (signed byte)", dr.decode(p, 0o171377)[0] == "SAT -1")
        check("EXIT is the table's whole word", dr.decode(p, 0o146142)[0] == "EXIT")
        check("SKP ST DA LST order", dr.decode(p, 0o143065)[0] == "SKP ST DA LST")
        check("EXR SD: the register by name (U43 GETBIT)", dr.decode(p, 0o140610)[0] == "EXR SD")
        # made_name: our npl compares a name on its first five characters (npl.c, NPL_WORDS note), so made-up
        # declaration names must differ there and be five characters at most. 003-S3CP (L07) needs more than 7777B of
        # them: D10000 and D10001 were the same name, 140 ERROR, DOUBLE DEF (measured 2026-12-22)
        # equal_word_segments: a segment whose carved words and base equal another's takes that one's browser
        # routines (017-S3SMPIT = 026-S3IMPIT at 032000, cmp equal). By bytes and base, never by name: equal bytes at
        # another base, and other bytes at the same base, are not taken
        cv = os.path.join(work, "carve")
        os.makedirs(os.path.join(cv, "segments"), exist_ok=True)
        for nm, data in (("017-AA", b"\x01\x02\x03\x04"), ("026-BB", b"\x01\x02\x03\x04"), ("030-CC", b"\x01\x02\x03\x04"),
                         ("031-DD", b"\x01\x02\x03\x05")):
            with open(os.path.join(cv, "segments", nm + ".bin"), "wb") as f:
                f.write(data)
        ims = {"017-AA": dr.km.Image(os.path.join(cv, "segments", "017-AA.bin"), 0o32000),
               "026-BB": dr.km.Image(os.path.join(cv, "segments", "026-BB.bin"), 0o32000),
               "030-CC": dr.km.Image(os.path.join(cv, "segments", "030-CC.bin"), 0o26000),
               "031-DD": dr.km.Image(os.path.join(cv, "segments", "031-DD.bin"), 0o32000)}
        ew = getattr(dr, "equal_word_segments", None)
        check("equal_word_segments: 017 takes 026 (equal bytes, equal base), not 030 (other base) nor 031 (other bytes)",
              ew is not None and ew(cv, ims, "017-AA") == ["017-AA", "026-BB"] and ew(cv, ims, "031-DD") == ["031-DD"])
        mn = [dr.made_name(k) for k in range(1, 0o30001)]
        check("made_name: five characters at most, all different (%d names)" % len(mn),
              all(len(x) <= 5 and x[0].isalpha() for x in mn) and len(set(mn)) == len(mn)
              and mn[0] == "D0001" and mn[0o7776] == "D7777")
        # inner_entry_names: a symbol-list name inside a routine piece is a SUBR name when the text writes it as a label
        # there. A piece joined in front of another keeps the other's start as a line with no browser label, which the
        # text labels from the symbol list (segment_label); read from the raw line it was no SUBR name, an earlier
        # routine's *GNAMT=50223 stayed in, and our mac gave ALREADY DEFINED GNAMT (006-S3FS, 2026-12-22)
        lst = {0o50220: {"addr": "050220", "kind": "code", "label": ""},
               0o50223: {"addr": "050223", "kind": "code", "label": ""}}
        ie = dr.inner_entry_names(0o50220, 0o50230, lst, {0o50220: ["GDNMT"], 0o50223: ["GNAMT"]}, set(), ["GDNMT"])
        check("inner_entry_names: a joined piece's start named from the symbol list (GNAMT)",
              ie == [(0o50223, "GNAMT")])
        # unlabelled_entries: an inner name whose word our npl writes as a pool word labels no line, so it is no SUBR
        # name. L07 resident 003775: SUBR SPOP,...,RTREF, the word at 004007 RTREF is the pool word of *ADD I (147421;
        # with RTREF in the SUBR list every (RTREF of a later routine assembled to 0 (5 words, 2026-12-23)
        spop = ("SUBR SPOP,NCLEA,K5LOC,MTOR,RTREF\nSPOP:  *ADD I (147421\nNCLEA: *STA I (147421\nK5LOC: X:=B\n"
                "A1: MTOR:  EXIT\nRBUS\n")
        ue = getattr(dr, "unlabelled_entries", None)
        check("unlabelled_entries: RTREF (a pool word) labels no line; NCLEA, K5LOC and MTOR (behind A1:) do",
              ue is not None and ue(spop, ["NCLEA", "K5LOC", "MTOR", "RTREF"]) == ["RTREF"])
        check("unlabelled_entries: a name inside an INTEGER ARRAY (LAMIH in MAXOP) labels no line",
              ue is not None and ue("INTEGER ARRAY MAXOP:=(124033,175045)\nKABAC: *IOF\n", ["LAMIH", "KABAC"])
              == ["LAMIH"])
        fs = getattr(dr, "file_stem", None)
        check("file_stem: the resident key's blank is a '-'; a segment name stays as it is",
              fs is not None and fs("resident SINTRAN-DATA_commoncode") == "resident-SINTRAN-DATA_commoncode"
              and fs("044-S3IDPIT") == "044-S3IDPIT")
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
        # JMP I through the next word whose value has no name in the span: that word is a labelled data word, an
        # INTEGER POINTER local, so npl-rev writes GO Ln (real NPL-1896D, probe JI01 in the 006-S3FS folder,
        # probes-round20: INTEGER POINTER QQ=?; GO QQ; INTEGER POINTER QQ:=173551 is JMP I QQ, QQ=*, 173551; TUSRT
        # 006-S3FS "JMP I *1; 173551")
        words4b = [0o125001, 0o173551, 0o146142]
        kinds4b = {lo: "code", lo + 1: "data", lo + 2: "code"}
        text4b, _n, _i = dr.words_to_mac(p, words4b, lo, lo + 2, lo, kinds4b, {}, {}, ["EN"])
        check("JMP I through the next word with no name is a labelled data word",
              "I *1" not in text4b and "JMP I ,0001" in text4b and "              ,0001=*\n173551\n" in text4b)
        res4b = dr.assemble(mac, text4b.replace("\f", ""), os.path.join(work, "r4b"), "t", lo)
        check("JMP I ,0001 with its data word assembles to the words",
              res4b is not None and [res4b[0].get(lo + i) for i in range(3)] == words4b)
        # round 22, hand check A: a data word that the routine only jumps or calls through (JPL I / JMP I to its label)
        # holds the address of code; its value gets the list name, as a literal would (RUSPW "CALL L4" with
        # L4 = 003752 = SPUSH; real NPL-1896D NA01: *SPUSH=3752; INTEGER POINTER QQ:=SPUSH is the word SPUSH)
        words4c = [0o135002, 0o146142, 0o003752]
        kinds4c = {lo: "code", lo + 1: "code", lo + 2: "data"}
        text4c, _n, _i = dr.words_to_mac(p, words4c, lo, lo + 2, lo, kinds4c, {}, {0o3752: {"SPUSH"}}, ["EN"],
                                         use_pool=False, globals_ok=False)
        check("a call-through data word by its list name",
              "JPL I ,0001" in text4c and "              ,0001=*\nSPUSH\n" in text4c and "SPUSH=3752" in text4c)
        res4c = dr.assemble(mac, text4c.replace("\f", ""), os.path.join(work, "r4c"), "t", lo)
        check("the named call-through data word assembles to the words",
              res4c is not None and [res4c[0].get(lo + i) for i in range(3)] == words4c)
        # the same word also read as data (LDA I): no name, the word stays a number
        words4d = [0o135003, 0o045002, 0o146142, 0o003752]
        kinds4d = {lo: "code", lo + 1: "code", lo + 2: "code", lo + 3: "data"}
        text4d, _n, _i = dr.words_to_mac(p, words4d, lo, lo + 3, lo, kinds4d, {}, {0o3752: {"SPUSH"}}, ["EN"],
                                         use_pool=False, globals_ok=False)
        check("a data word also loaded keeps its number", "\n3752\n" in text4d and "SPUSH" not in text4d)
        # a zero displacement as the sources write it: "*LDA ,X" (RP-P2-MSYSU.NPL), not LDA 0,X
        check("LDA ,X", dr.decode(p, 0o046000)[0] == "LDA ,X")
        # I ,X is "((P)+D)+(X)": the real MAC reads the number as an address and makes it P-relative, so "LDX I 30,X"
        # at 037352 is RANGE EXCEEDED (tests/mac/range RA01, B45); "LDX I *+30,X" gives the word (RB15)
        check("LDX I *+30,X for 057030", dr.decode(p, 0o057030)[0] == "LDX I *+30,X")
        check("STA I *-2,X for 007376", dr.decode(p, 0o007376)[0] == "STA I *-2,X")
        check("LDA I *+0,X for 047000", dr.decode(p, 0o047000)[0] == "LDA I *+0,X")
        check("LDA 5,X stays a number", dr.decode(p, 0o046005)[0] == "LDA 5,X")
        # B45: names declared outside every SUBR are killed after the first RBUS at or after their last line (the real
        # MAC's table of 3584 names, tests/mac/range TJ, TL; the real NPL passes *)KILL on, NK01 NK02)
        kt = "\n".join(["INTEGER D1:=5,D2:=(1,2),D3=?", "INTEGER ARRAY D4:=(0,0)", "SUBR AB", "AB: A:=D1+D4",
                        "EXIT", "RBUS", "SUBR CD", "CD: A:=D2 % D3", "EXIT", "RBUS", "INTEGER D3:=4", "INTEGER Q:=D3"])
        kl = getattr(dr, "kill_after_last_use", lambda t: (t, 0))(kt)
        check("D1 D4 killed after the first RBUS, D2 after the second; D3 and Q stay",
              kl == ("\n".join(kt.split("\n")[:6] + ["*)KILL D1 D4"] + kt.split("\n")[6:10] + ["*)KILL D2"] +
                               kt.split("\n")[10:]), 3))
        nine = "INTEGER " + ",".join("E%d" % k for k in range(1, 10))
        k9 = getattr(dr, "kill_after_last_use", lambda t: (t, 0))(nine + "\nSUBR X\nX: EXIT\nRBUS")[0].split("\n")
        check("eight names to a *)KILL line", k9[-2:] == ["*)KILL E1 E2 E3 E4 E5 E6 E7 E8", "*)KILL E9"])
        # a data text with no RBUS (102-S3SXMFI): with top, names are killed after the line where the eighth of them had
        # its last use, in the order declared; fewer than eight at the end stay (real NPL and MAC, tests/npl/probes NK03)
        dt = ["INTEGER E%d:=%d" % (k, k) for k in range(1, 9)] + ["INTEGER E9:=E1", "INTEGER E10:=10"]
        kd = getattr(dr, "kill_after_last_use", lambda t, **_k: (t, 0))("\n".join(dt), top=True)
        check("data text: E1..E8 killed after the E9 line, E9 and E10 stay",
              kd == ("\n".join(dt[:9] + ["*)KILL E1 E2 E3 E4 E5 E6 E7 E8"] + dt[9:]), 8))
        # with top, a name whose last line is outside every SUBR goes by the eight rule even when an RBUS comes later
        # (077-S3XROU: 3,700 data lines between two SUBRs fill the table before the next RBUS)
        mt = dt + ["SUBR X", "X: A:=E10", "EXIT", "RBUS"]
        km = getattr(dr, "kill_after_last_use", lambda t, **_k: (t, 0))("\n".join(mt), top=True)
        check("data between SUBRs: E1..E8 after the E9 line, E9 stays, E10 after the RBUS",
              km == ("\n".join(mt[:9] + ["*)KILL E1 E2 E3 E4 E5 E6 E7 E8"] + mt[9:] + ["*)KILL E10"]), 9))
        check("data text: without top nothing is killed",
              getattr(dr, "kill_after_last_use", lambda t, **_k: (t, 0))("\n".join(dt)) == ("\n".join(dt), 0))
        # round 22, hand check E: each text line that writes words gets its first address, as the browser's lines do
        # ("addr" in octal, six digits); a line writing no word (SUBR, a declaration of no word, a comment) has none
        jl = getattr(dr, "json_lines", lambda *_x: None)(["SUBR AB", "AB:", "A:=1", "EXIT", "RBUS"],
                                                          {3: 0o26000, 4: 0o26001})
        # round 22, hand check F: the layout of the real sources (README section 22): SUBR, RBUS, declarations and *
        # lines at column 0; statements at column 7, 3 more per THEN/DO level, FI/OD/ELSE at the level of their IF; a
        # label alone on its line goes in front of the next statement; a comment at column 49. A * line inside a SUBR
        # is indented like a statement (the sources: 1897 of 3101 indented, MP-P2-TERM-DRIV "MTP03: *JMP I *1; MTP00");
        # an outside line *NAME=value in front of a SUBR stays at column 0
        # round 24: prologues as *DATA n-1 / *FENTR (probes-round24 MF01, MG07 = MG08, MH03, MH10)
        mp = getattr(dr, "macro_prologues", lambda t: (t, 0))
        t1 = ("SUBR S\nINTEGER POINTER L17=?,L9=?\nDOUBLE POINTER L16=?\nS:     AD=:L16\n       A:=L\n"
              "       B=:D:=32\n       CALL L17\n       A:=1\nDOUBLE POINTER L16:=147417\n"
              "INTEGER POINTER L17:=SPUSH\nRBUS")
        n1, c1 = mp(t1)
        check("macro_prologues: pool form -> *DATA 31 / S: *FENTR / *)FILL, pair and =? names gone (%d)" % c1,
              c1 == 1 and n1.startswith("*)MCDEF DATA $PAR\n") and
              "\n       *DATA 31\nS:     *FENTR\n       A:=1\n       *)FILL\nRBUS" in n1
              and "INTEGER POINTER L9=?\n" in n1 and "L16" not in n1 and "L17" not in n1)
        t2 = ("SUBR S\nS:     *STD I (ASTCK % R3\n       A:=L\n       B=:D:=6\n       CALL SPUSH\nRBUS")
        n2, c2 = mp(t2)
        check("macro_prologues: literal form -> *DATA 5 / S: *FENTR (%d)" % c2,
              c2 == 1 and "\n       *DATA 5\nS:     *FENTR\nRBUS" in n2)
        t3 = t1.replace("       A:=1\n", "       A:=L16\n")
        n3, c3 = mp(t3)
        check("macro_prologues: a pool word named elsewhere keeps the prologue (%d)" % c3, c3 == 0 and n3 == t3)
        t4 = ("SUBR S,U\nINTEGER POINTER L17=?,L19=?\nDOUBLE POINTER L16=?,L18=?\nS:     AD=:L16\n       A:=L\n"
              "       B=:D:=6\n       CALL L17\n       A:=1\nDOUBLE POINTER L16:=147417\n"
              "INTEGER POINTER L17:=SPUSH\nU:     AD=:L18\n       A:=L\n       B=:D:=6\n       CALL L19\n"
              "DOUBLE POINTER L18:=147417\nINTEGER POINTER L19:=SPUSH\nRBUS")
        n4, c4 = mp(t4)
        check("macro_prologues: two pairs whose names share one =? line both go (%d)" % c4,
              c4 == 2 and all(x not in n4 for x in ("L16", "L17", "L18", "L19")))
        # round 25 (probes-round25 MD01 = MD02, MN01 = MN02, MN03, real NPL-1896D and real MAC): *DATA names the frame's
        # last field when the SUBR has it (24-SYMBOLIC-DEBUGGER "*DATA FUBU2", "*DATA ERRCO"); the one exit
        # A:=-n; GO FAR SPOP of a *DATA's stretch with n = the frame is *FLEAV, a label kept; two exits in one stretch
        # stay (FLEAV kills A; the sources jump to the one FLEAV: PT3FUSER GO FAR NSGSX)
        t5 = ("SUBR S,U\nDISP 31; INTEGER D31; PSID\nS:     *STD I (ASTCK\n       A:=L\n       B=:D:=32\n"
              "       CALL SPUSH\n       A:=1\nL1:    A:=177746; GO FAR SPOP\nU:     *STD I (ASTCK\n       A:=L\n"
              "       B=:D:=6\n       CALL SPUSH\n       A:=177772; GO FAR SPOP\n       A:=177772; GO FAR SPOP\nRBUS")
        n5, c5 = mp(t5)
        check("macro_prologues: *DATA D31 for the frame's last field, *FLEAV for the one exit (%d)" % c5,
              c5 == 2 and "\n       *DATA D31\nS:     *FENTR\n       A:=1\nL1:    *FLEAV\n" in n5
              and "*)MCDEF FLEAV\n*SAA -A; JMP I (SPOP; )KILL A; ]\n" in n5
              and "\n       *DATA 5\nU:     *FENTR\n       A:=177772; GO FAR SPOP\n       A:=177772; GO FAR SPOP\nRBUS" in n5)
        # a SUBR whose every SPOP is a FLEAV leaves SPOP defined (NPL kills it at RBUS only after a GO FAR SPOP, MN02):
        # the next *SPOP=3776 is dropped, until a SUBR with a GO FAR SPOP kills it again (a pool word :=SPOP does not)
        t6 = ("*SPOP=3776\nSUBR S\nS:     *STD I (ASTCK\n       A:=L\n       B=:D:=6\n       CALL SPUSH\n"
              "       A:=177772; GO FAR SPOP\nRBUS\nSUBR P\nINTEGER POINTER L7:=SPOP\nRBUS\n*SPOP=3776      % outside value\nSUBR U\nU:     A:=1; GO FAR SPOP\nRBUS\n"
              "*SPOP=3776\nSUBR W\nRBUS")
        n6, c6 = mp(t6)
        check("macro_prologues: SPOP left defined by a FLEAV, its next *SPOP= line dropped (%d)" % c6,
              c6 == 1 and "\n       *FLEAV\nRBUS\nSUBR P\nINTEGER POINTER L7:=SPOP\nRBUS\nSUBR U\n" in n6 and n6.endswith("RBUS\n*SPOP=3776\nSUBR W\nRBUS"))
        # round 25 task 3: in a SUBR whose *)FILL would also put out the literal of a GO FAR waiting there (SOUTB), each
        # GO FAR NAME becomes GO Lz through a pool word INTEGER POINTER Lz:=NAME, put where the literal lands: in front of
        # the next *)FILL, else in front of RBUS, one word per name and place, in the order of first use
        pf = getattr(dr, "pool_far_literals", lambda t, h: t)
        t7 = ("SUBR S\nINTEGER POINTER L7=?\nS:     A:=1; GO FAR SPOP\n       GO FAR X1\n       *)FILL\n"
              "       A:=177772; GO FAR SPOP\n       GO FAR SPOP\nINTEGER POINTER L7:=X2\nRBUS\nSUBR U\n       GO FAR SPOP\nRBUS")
        n7 = pf(t7, {"SUBR S"})
        check("pool_far_literals: GO FAR NAME through pool words where the literals land", n7 ==
              "SUBR S\nINTEGER POINTER L10=?,L11=?,L12=?\nINTEGER POINTER L7=?\nS:     A:=1; GO L10\n       GO L11\n"
              "INTEGER POINTER L10:=SPOP\nINTEGER POINTER L11:=X1\n       *)FILL\n       A:=177772; GO L12\n       GO L12\n"
              "INTEGER POINTER L7:=X2\nINTEGER POINTER L12:=SPOP\nRBUS\nSUBR U\n       GO FAR SPOP\nRBUS")
        # round 26: the other literals that wait at a *)FILL get pool words too: CALL NAME of a name the SUBR does
        # not label (JPL I (NAME), *JPL I (v as CALL Lz, *JMP I (v as GO Lz, *LDX (v as X:=Lz with INTEGER Lz:=v
        # (our npl: JPL I L5, LDX L6); a value is the full 16-bit word, never negative, as in npl-rev's pool words.
        # CALL of the SUBR's own entry is a literal too (JPL I (MOCTA, RJ01); CALL of a name the SUBR declares (DISP
        # 10; INTEGER POINTER Q10: JPL I,B Q10) or of a label Ln is not
        t8 = ("SUBR S\nDISP 10; INTEGER POINTER Q10; PSID\nS:     CALL RELBU; GO L1\n       CALL S\n       CALL Q10\n"
              "L1:    *JPL I (215                % R21\n"
              "       *LDX (6                 % R42\n       *JMP I (101120\n       *)FILL\nRBUS")
        n8 = pf(t8, {"SUBR S"})
        check("pool_far_literals: CALL NAME, *JPL I (v, *JMP I (v, *LDX (v through pool words", n8 ==
              "SUBR S\nINTEGER POINTER L2=?,L3=?,L4=?,L6=?\nINTEGER L5=?\nDISP 10; INTEGER POINTER Q10; PSID\n"
              "S:     CALL L2; GO L1\n       CALL L3\n       CALL Q10\n"
              "L1:    CALL L4\n       X:=L5\n       GO L6\nINTEGER POINTER L2:=RELBU\nINTEGER POINTER L3:=S\n"
              "INTEGER POINTER L4:=215\nINTEGER L5:=6\nINTEGER POINTER L6:=101120\n       *)FILL\nRBUS")
        # and a number of a statement that our npl puts out as a literal (nums, measured from its MAC text: AND (377,
        # LDT (147715) is INTEGER Lz:=n; the same number elsewhere on the line, or not measured, stays
        n9 = pf("SUBR S\nS:     A/\\377\n       IF X><147715 GO S\n       A:=377\n       *)FILL\nRBUS", {"SUBR S"},
                {"SUBR S": {"A/\\377": ["377"], "IF X><147715 GO S": ["147715"]}})
        # *LDA I (v, *STA I (v, *ADD I (v, *LDT I (v, *STT I (v, *LDX I (v, *STX I (v as A:=Lz, A=:Lz, A+Lz, ...
        # through INTEGER POINTER Lz:=v (our npl: LDA I L5, STA I L5, ADD I L5, LDT I L5, STT I L5, LDX I L5)
        n10 = pf("SUBR S\nS:     *LDA I (SUSDN       % R4\n       *STA I (146274\n       *ADD I (USNO\n"
                 "       *LDT I (SUSDN\n       *STT I (X1\n       *LDX I (X2\n       *STX I (X3\nRBUS", {"SUBR S"})
        check("pool_far_literals: * loads and stores through pool words", n10 ==
              "SUBR S\nINTEGER POINTER L1=?,L2=?,L3=?,L4=?,L5=?,L6=?\nS:     A:=L1\n       A=:L2\n       A+L3\n"
              "       T:=L1\n       T=:L4\n       X:=L5\n       X=:L6\nINTEGER POINTER L1:=SUSDN\n"
              "INTEGER POINTER L2:=146274\nINTEGER POINTER L3:=USNO\nINTEGER POINTER L4:=X1\nINTEGER POINTER L5:=X2\n"
              "INTEGER POINTER L6:=X3\nRBUS")
        # round 26 task 2: a DO..OD whose body holds a label a GO outside names is labels and GO: DO a label on the
        # first statement, OD GO to it, WHILE c IF not-c GO a label after OD; a WHILE whose opposite is not one
        # relation (>>=) keeps the loop, and so does a loop with no outside entry
        ol = getattr(dr, "open_loops", lambda t, s=(): (t, 0, []))
        t11 = ("SUBR S\nS:     A:=1\n       DO\n          X:=10015\n          WHILE A><0\nL3:       MIN D4\n       OD\n"
               "       A:=25\n       IF A=47 GO L3\n       DO\n          WHILE A>>=X\nL4:       A:=1\n       OD\n"
               "       GO L4\n       DO\n          WHILE T>=A\n       OD\nRBUS")
        n11, c11, h11 = ol(t11)
        check("open_loops: a loop entered from outside as labels and GO (%d)" % c11, c11 == 1 and h11 == ["SUBR S"]
              and n11 == ("SUBR S\nS:     A:=1\nL5:\n          X:=10015\nIF A=0 GO L6\nL3:       MIN D4\nGO L5\n"
                          "L6:\n       A:=25\n"
                          "       IF A=47 GO L3\n       DO\n          WHILE A>>=X\nL4:       A:=1\n       OD\n"
                          "       GO L4\n       DO\n          WHILE T>=A\n       OD\nRBUS"))
        # item O: a pool pointer word read only by CALL / GO, whose value has one list name that the text defines
        # where every SUBR sees it (an entry on a SUBR line, or an outside *NAME=v line), or a label of its own SUBR,
        # is written by that name; a word also read as data, a value with several names or none keeps its number
        npw = getattr(dr, "name_pointer_words", lambda t, la, vn: (t, {}))
        t12 = ("SUBR P,GDIRT\nP:     A:=1\nGDIRT: A:=2\nRBUS\n*BACKG=4004\nSUBR S\nS:     CALL L1; GO L2\nL3:    CALL L4\n"
               "       A:=L5; CALL L5\n       CALL L6\n       GO L7\nINTEGER POINTER L1:=50124\nINTEGER POINTER L2:=3\n"
               "INTEGER POINTER L4:=4004\nINTEGER POINTER L5:=4004\nINTEGER POINTER L6:=215\nINTEGER POINTER L7:=40000\nRBUS")
        la = {2: 0o50123, 3: 0o50124, 7: 0o40000, 8: 0o40001}
        vn = {0o50124: {"GDIRT"}, 0o4004: {"BACKG"}, 0o215: {"ER126", "ERRFA"}, 0o3: {"XX"}, 0o40001: {"L3NM"}}
        n12, r12 = npw(t12, la, vn)
        check("name_pointer_words: one list name the text defines, by name (%s)" % sorted(r12.items()), n12 ==
              t12.replace("L1:=50124", "L1:=GDIRT").replace("L4:=4004", "L4:=BACKG") and r12 == {
                  "named": 2, "read as data": 1, "several list names": 1, "no list name": 1,
                  "list name not defined where the SUBR sees it": 1})
        # round 27: a value with several list names takes the name the real sources use most (counts, as the
        # literals); a name the text does not define gets one outside *NAME=v line (returned, the caller puts it in
        # front); a tie or no use keeps the number with every name in the comment (as CUSER or XSTZ)
        t13 = ("SUBR S\nS:     CALL L6; GO L2\n       CALL L7\nINTEGER POINTER L6:=215\nINTEGER POINTER L7:=146274\n"
               "INTEGER POINTER L2:=3\nRBUS")
        vn13 = {0o215: {"ER126", "ERRFA", "GSGFP"}, 0o146274: {"CUSER", "XSTZ"}}
        try:
            n13, r13, o13 = npw(t13, {}, vn13, {"ERRFA": 24, "ER126": 0, "GSGFP": 0, "CUSER": 0, "XSTZ": 0})
        except TypeError:
            n13, r13, o13 = "", {}, {}
        check("name_pointer_words: several list names, the one the real sources use most (%s)" % sorted(r13.items()),
              n13 == t13.replace("L6:=215", "L6:=ERRFA").replace(
                  "INTEGER POINTER L7:=146274", "INTEGER POINTER L7:=146274".ljust(49) + "% CUSER or XSTZ")
              and o13 == {"ERRFA": 0o215} and r13 == {"several list names, named by use in the real sources": 1,
                                                      "several list names, a tie or no use (names in the comment)": 1,
                                                      "no list name": 1})
        check("add_outside_lines: after the last outside line of the head",
              getattr(dr, "add_outside_lines", lambda t, o: t)("*)MCDEF X\n*ASTCK=147417 % outside value\nSUBR S\nRBUS",
                                                               {"ERRFA": 0o215})
              == "*)MCDEF X\n*ASTCK=147417 % outside value\n" + "*ERRFA=215".ljust(49) + "% outside value\nSUBR S\nRBUS")
        check("pool_far_literals: measured number literals through pool words", n9 ==
              "SUBR S\nINTEGER L1=?,L2=?\nS:     A/\\L1\n       IF X><L2 GO S\n       A:=377\n"
              "INTEGER L1:=377\nINTEGER L2:=147715\n       *)FILL\nRBUS")
        lay = getattr(dr, "layout_text", lambda t: t)(
            "SUBR AB\nINTEGER L1=?\nAB:\nIF A<0 THEN\nA:=1\nELSE\nL2:\nT:=2; GO L2\nFI\n*JMP I *1 % no form\nRBUS\n")
        check("layout like the real sources", lay ==
              "SUBR AB\nINTEGER L1=?\nAB:    IF A<0 THEN\n          A:=1\n       ELSE\nL2:       T:=2; GO L2\n"
              "       FI\n       *JMP I *1" + " " * 33 + "% no form\nRBUS\n")
        lay2 = getattr(dr, "layout_text", lambda t: t)("*SPOP=3776 % outside value\nSUBR AB\nAB:\n*JMP I *1; 1\nRBUS\n")
        check("layout: outside line at column 0, a label in front of a * line", lay2 ==
              "*SPOP=3776" + " " * 39 + "% outside value\nSUBR AB\nAB:    *JMP I *1; 1\nRBUS\n")
        long_ln = "*STD I (ASTCK % " + "X" * 120
        lay3 = getattr(dr, "layout_text", lambda t: t)("SUBR AB\nAB:\n" + long_ln + "\nRBUS\n")
        check("layout: a line too long stays as it was, its label alone", lay3 == "SUBR AB\nAB:\n" + long_ln + "\nRBUS\n")
        check("star_line: a * line after a label and blanks", dr.star_line("L2:    *LDA I (5 % x") == "*LDA I (5 % x"
              if hasattr(dr, "star_line") else False)
        check("json lines: first address per line", jl == [{"line": 3, "addr": "026000", "text": "A:=1"},
                                                            {"line": 4, "addr": "026001", "text": "EXIT"}])
        # round 23, hand check L: each line's own words (mac -S: every address a line writes) against the carve at the
        # line's json address: a word that differs, a line whose words are not one run from its json address, an
        # address two lines claim
        lc = getattr(dr, "line_word_check", lambda *_x: None)(
            [(3, 0o26000), (4, 0o26001), (4, 0o26002), (5, 0o26004), (6, 0o26005), (7, 0o26005)],
            {0o26000: [1], 0o26001: [2], 0o26002: [9], 0o26004: [5], 0o26005: [6]},
            {0o26000: 1, 0o26001: 2, 0o26002: 3, 0o26004: 5, 0o26005: 6},
            [{"line": 3, "addr": "026000"}, {"line": 4, "addr": "026001"}, {"line": 5, "addr": "026003"},
             {"line": 6, "addr": "026005"}, {"line": 7, "addr": "026005"}])
        check("line words against the carve", lc == {
            "lines": 5, "words": 5, "mismatches": [
                {"line": 4, "addr": "026002", "why": "word: ours 000011, carve 000003"},
                {"line": 5, "addr": "026004", "why": "first address 026004, json 026003"},
                {"line": 7, "addr": "026005", "why": "address also written by line 6"}]})
        # mac -S maps only the first row of a )FILL of more than six literals; the rows after it (an address, no
        # "file:line") belong to the same MAC line, so to the npl line of that MAC line (the o.map line of it)
        lst_t = os.path.join(work, "fill.lst")
        with open(lst_t, "w") as f:
            f.write("source           addr    emitted words (octal)                     ascii          symbol   "
                    "statement\n---------------- ------  ----------------------------------------- -------------- "
                    "-------- ---------\n"
                    "x.mac:2          026000  000001 000002 000003 000004 000005 000006                         )FILL\n"
                    "                 026006  000007 000010                                    \n")
        map_t = os.path.join(work, "fill.map")
        with open(map_t, "w") as f:
            f.write("0\n9\n")
        xp = getattr(dr, "listing_line_pairs", lambda *_x: None)(lst_t, map_t)
        check("every listing word belongs to its npl line, the )FILL rows after the first too",
              xp == [(9, 0o26000 + k) for k in range(8)])
        # round 23, H and step 1: a long reason of a * line is a short code in the text (R1, R2, ... by count, most
        # first, ties by the reason's text) and the full text goes into the json's table; a reason of 20 characters
        # or fewer stays as it is
        mon = "MON: no NPL element (MON as a statement is ILL. ELEM, MO01); the real sources write *MON"
        oth = "jump into a later piece: GO alone is killed at RBUS, word unfilled (FE02 FE04)"
        cr = getattr(dr, "code_reasons", lambda *_x: (None, None))(
            ["*MON 123 % " + mon, "*124010 % word as number", "*JMP 3 % " + oth, "A:=1", "*MON 5 % " + mon])
        check("long reasons as codes", cr == (["*MON 123 % R1", "*124010 % word as number", "*JMP 3 % R2", "A:=1",
                                               "*MON 5 % R1"], {"R1": mon, "R2": oth}))
        # round 23, I: an INTEGER POINTER inside a SUBR whose number is the first word of a named declaration outside
        # every SUBR (earlier or later in the text) is written by that name (real NPL-1896D FP02: INTEGER POINTER
        # L2:=FCCLD with INTEGER ARRAY FCCLD after RBUS, 0 errors, the word FCCLD); a word inside the array, or a
        # declaration inside a SUBR, keeps the number
        ndp = getattr(dr, "name_data_pointers", lambda *_x: None)(
            ["SUBR RA", "RA:    GO L2", "INTEGER POINTER L2:=173551", "INTEGER POINTER L3:=173552",
             "INTEGER LOC:=5", "INTEGER POINTER L4:=27000", "RBUS", "INTEGER ARRAY FCCLD:=(1,2)"],
            {3: 0o26001, 4: 0o26002, 5: 0o27000, 6: 0o26003, 8: 0o173551})
        check("pointer to a named data piece by its name", ndp == (
            ["SUBR RA", "RA:    GO L2", "INTEGER POINTER L2:=FCCLD", "INTEGER POINTER L3:=173552",
             "INTEGER LOC:=5", "INTEGER POINTER L4:=27000", "RBUS", "INTEGER ARRAY FCCLD:=(1,2)"], 1))
        # round 23, J: a * line through a literal whose value has several list names and no pick (none used in the
        # real sources) keeps the number and names the candidates in its comment, in front of the reason code
        nl = getattr(dr, "note_literal_names", lambda *_x: None)(
            ["*LDA I (146274 % R3", "*LDT I (146274", "*LDA I (5 % R3", "A:=1"], {0o146274: "CUSER or XSTZ"})
        check("literal with several names: the names in the comment", nl == [
            "*LDA I (146274 % CUSER or XSTZ, R3", "*LDT I (146274 % CUSER or XSTZ", "*LDA I (5 % R3", "A:=1"])
        check("STA ,B", dr.decode(p, 0o004400)[0] == "STA ,B")
        # a JPL through a literal whose value is the start of a routine the browser names: that name (ALTON)
        words5 = [0o135002, 0o146142, 0o004076]
        kinds5 = {lo: "code", lo + 1: "code", lo + 2: "data"}
        text5, n5, _i = dr.words_to_mac(p, words5, lo, lo + 2, lo, kinds5, {}, {}, ["EN"], routine_names={0o4076: "ALTON"})
        check("JPL I (ALTON from the browser's routine name", "JPL I (ALTON" in text5 and "ALTON=4076" in text5)
        # a JPL through a literal whose value is an entry of the whole text, here a LATER SUBR (forbid holds it): the
        # text's own name, CALL AB (real NPL-1896D LQ06 earlier, LQ07 later: JPL I (AB, no )KILL, 0 errors)
        words5b = [0o135002, 0o146142, 0o052100]
        text5b, _n, _i = dr.words_to_mac(p, words5b, lo, lo + 2, lo, kinds5, {}, {0o52100: {"X1", "X2"}}, ["EN"],
                                         globals_ok=False, forbid={"AB"}, text_entries={0o52100: "AB"})
        check("JPL I (AB from the whole text's entry, later SUBR", "JPL I (AB" in text5b and "AB=52100" in text5b)
        # a direct (not indirect) load of the same value stays its number: LDA (n is A:="NAME", not a call
        words5c = [0o044002, 0o146142, 0o052100]
        text5c, _n, _i = dr.words_to_mac(p, words5c, lo, lo + 2, lo, kinds5, {}, {}, ["EN"], globals_ok=False,
                                         text_entries={0o52100: "AB"})
        check("LDA (52100 not named by a text entry", "LDA (52100" in text5c)
        # a value with several names: the one the real sources call most (SPUSH 003752 has EMCOM and SPUSH; the sources
        # write JPL I (SPUSH), a tie or no use at all keeps the number
        sd = os.path.join(work, "srcs")
        os.makedirs(sd, exist_ok=True)
        with open(os.path.join(sd, "A.NPL"), "w") as f:
            f.write("*JPL I (SPUSH\nCALL ESCOF\nGO FAR FCPUN\nCALL SPUSHX\n% EMCOM\n")
        cnt = dr.source_call_counts(sd, {"SPUSH", "EMCOM", "ESCOF", "FCPUN", "COPYT"})
        check("source call counts", cnt == {"SPUSH": 1, "EMCOM": 0, "ESCOF": 1, "FCPUN": 1, "COPYT": 0})
        check("pick SPUSH over EMCOM", dr.pick_by_count({"SPUSH", "EMCOM"}, cnt) == "SPUSH")
        check("tie ESCOF FCPUN: no name", dr.pick_by_count({"ESCOF", "FCPUN"}, cnt) is None)
        check("no use: no name", dr.pick_by_count({"COPYT", "EMCOM"}, cnt) is None)
        # the kernel browser's decompiled NPL (NDInsight SINTRAN/kernel-browser/npl/<ver>/*.json, made from the carved
        # words, partly by these tools) is no real source. Counted, L07 025-S3IRPIT 215 went from ERRFA to ER126 between
        # two runs with the same tools, as that folder changed (2026-12-23). A file there changes no count
        kd = os.path.join(sd, "kernel-browser", "npl", "L07")
        os.makedirs(kd, exist_ok=True)
        with open(os.path.join(kd, "025-S3IRPIT.json"), "w") as f:
            f.write('{"npl": "CALL EMCOM\\nCALL EMCOM\\n"}\n')
        with open(os.path.join(kd, "X.NPL"), "w") as f:
            f.write("CALL EMCOM\n% EMCOM\n")
        cnt2 = dr.source_call_counts(sd, {"SPUSH", "EMCOM", "ESCOF", "FCPUN", "COPYT"})
        check("source call counts: the kernel browser's decompiled NPL is not counted", cnt2 == cnt)
        check("source use counts: the kernel browser's decompiled NPL is not counted",
              dr.source_use_counts(sd, {"EMCOM"}) == {"EMCOM": 1})
        shutil.rmtree(os.path.join(sd, "kernel-browser"))
        # the reasons of literal lines (real NPL-1896D: LQ01-LQ05 round 13, LC01 LC02 round 14 ERROR IN JUMP)
        check("call of a data word", dr.literal_reason(["JPL", "I", "(101120"], 0o101120, "data", 0) == dr.LIT_CALL_DATA)
        check("far jump inside another SUBR",
              dr.literal_reason(["JMP", "I", "(26301"], 0o26301, "inside", 0) == dr.LIT_OTHER_SUBR)
        check("resident tie", dr.literal_reason(["JPL", "I", "(1732"], 0o1732, "out", 2) == dr.LIT_TIE)
        check("STD I absolute", dr.literal_reason(["STD", "I", "(147417"], 0o147417, "out", 1) == dr.LIT_ABSOLUTE)
        check("direct literal", "(3 names in" in dr.literal_reason(["LDA", "(27"], 0o27, "out", 3))
        # a SKP followed by a label or FI: the test and its jump cannot be one statement (SK01-SK08)
        check("SKP before a label", dr.noform_reason(["SKP", "DD", "EQL"], set(), "L32:") == dr.NOFORM_SKP_TARGET)
        check("SKP before FI", dr.noform_reason(["SKP", "SA", "DT", "GRE"], set(), "FI") == dr.NOFORM_SKP_TARGET)
        # round 15: BSET BAC / BSET BCM (BS02 ILL. ELEM -,BCM-), RADD AD1 Dr with no source (RA04 RA05)
        check("BSET BAC", dr.noform_reason(["BSET", "BAC", "40", "DA"], set(), "EXIT") == dr.NOFORM_BSET_BAC)
        check("BSET BCM", dr.noform_reason(["BSET", "BCM", "170", "DT"], set(), "EXIT") == dr.NOFORM_BSET_BAC)
        check("RADD AD1 DX", dr.noform_reason(["RADD", "AD1", "DX"], set(), "EXIT") == dr.NOFORM_RADD_NO_SOURCE)
        check("RADD AD1 SA DX is NPL", dr.noform_reason(["RADD", "AD1", "SA", "DX"], set(), "EXIT") is None)
        # round 19, probes-round19 (real NPL-1896D): forms not found, and tests NPL has that npl-rev does not write yet
        r19 = getattr(dr, "NOFORM_R19", {})
        nf = dr.noform_reason
        check("bare SKP: ILL. ELEM (SN19)", nf(["SKP"], set(), "MIN D26") == r19.get("SKP", "missing"))
        check("JPL ,X: no CALL form (SN07 SN21 SN34)", nf(["JPL", ",X"], set(), "GO L26") == r19.get("JPL ,X", "missing"))
        check("SWAP CLD SA DD (SN08 SN09 SN22)", nf(["SWAP", "CLD", "SA", "DD"], set(), "AD SHZ 1") ==
              r19.get("SWAP CLD", "missing"))
        # round 20, probes-round20: at least 5 forms tried for each line with no form, the reason names them
        for key, probes in (("JPL ,X", ("XC01", "XC02", "XC03")), ("SWAP CLD", ("XS01", "XS02", "XS03")),
                            ("BSKP ONE C", ("XK01", "XK02", "XK03")), ("RADD CM1", ("XM01", "XM02", "XM03")),
                            ("RADD CM1 CLD", ("XN01", "XN02", "XN03")),
                            ("RADD ADC CM1 CLD", ("XN04", "XN05", "XN06"))):
            check("round 20 reason of %s names %s" % (key, " ".join(probes)),
                  all(pr in r19.get(key, "") for pr in probes))
        check("COPY SA DA: A:=A is no word (RJ05)", nf(["COPY", "SA", "DA"], set(), "A=:D") == r19.get("COPY SA DA", "missing"))
        check("RADD CM1 DA (SN16 SN28)", nf(["RADD", "CM1", "DA"], set(), "X:=6+B") == r19.get("RADD CM1", "missing"))
        check("RADD CM1 CLD ST DD (SN17 SN24 SN29)", nf(["RADD", "CM1", "CLD", "ST", "DD"], set(), "A:=D3") ==
              r19.get("RADD CM1 CLD", "missing"))
        check("RADD ADC CM1 CLD SA DA (SN18 SN30 SN31)",
              nf(["RADD", "ADC", "CM1", "CLD", "SA", "DA"], set(), "AD=:DD62") == r19.get("RADD ADC CM1 CLD", "missing"))
        check("BSKP ONE 60: jump on C=0 (SN20 SN26 SN27)", nf(["BSKP", "ONE", "60"], set(), "GO L15") ==
              r19.get("BSKP ONE C", "missing"))
        check("BSKP BAC", nf(["BSKP", "BAC", "30", "DT"], set(), "GO L3") == dr.NOFORM_BSET_BAC)
        check("BSKP ZRO 170 DA + GO: IF A BIT 17 GO (SN01)", nf(["BSKP", "ZRO", "170", "DA"], set(), "GO L10") ==
              r19.get("IF BIT GO", "missing"))
        check("SKP DA UEQ + GO FAR: IF A=0 GO FAR (SN02)", nf(["SKP", "DA", "UEQ"], set(), "GO FAR UNLQ") ==
              r19.get("IF GO FAR", "missing"))
        check("SKP ST DA UEQ + GO FAR: IF A=T GO FAR (SN03)", nf(["SKP", "ST", "DA", "UEQ"], set(), "GO FAR L3") ==
              r19.get("IF GO FAR", "missing"))
        check("SKP DD UEQ + GO: IF D=0 GO (SN25)", nf(["SKP", "DD", "UEQ"], set(), "GO L27") == r19.get("IF D GO", "missing"))
        check("JNC: only the end of FOR X (Y121 Y125)", nf(["JNC", "L4"], set(), "AD=:DD2") == r19.get("JNC", "missing"))
        check("outside name starting with a digit (SN14)", nf(["STA", "I", "(3FINR"], set(), "A:=1") ==
              dr.NOFORM_OUTSIDE_VAR)
        check("r19 reasons are not empty", len(r19) == 12 and all(r19.values()))
        # a variable read through a literal (LDA I (ACTMP, MP-P2-PERF-SAMP.NPL "IF ACTMPERFORM=0"): an outside variable
        # declaration ACTMP=*;0, so that npl-rev reads A:=ACTMP; the literal is then an address word of our assembly
        words6 = [0o045002, 0o146142, 0o011072]
        kinds6 = {lo: "code", lo + 1: "code", lo + 2: "data"}
        text6, n6, i6 = dr.words_to_mac(p, words6, lo, lo + 2, lo, kinds6, {}, {0o11072: {"ACTMP"}}, ["EN"])
        check("global through a literal declared as a variable",
              "\nACTMP=*;0\n" in text6 and "LDA I (ACTMP" in text6 and i6.get("globals") == {"ACTMP": 0o11072})
        # whole segment (006-S3FS): no outside variable declaration, its word would be an extra word in one text
        text6b, _n, i6b = dr.words_to_mac(p, words6, lo, lo + 2, lo, kinds6, {}, {0o11072: {"ACTMP"}}, ["EN"],
                                          globals_ok=False)
        check("whole segment: no outside variable declaration", "=*;0" not in text6b and not i6b.get("globals"))
        # the segment map: every address in one piece; a symbol a routine lists is its label, not a cut
        pcs = dr.segment_map(0o100, 0o117, 0o113, {0o104}, set(range(0o104, 0o110)), {0o106, 0o110})
        check("segment map pieces", pcs == [(0o100, 0o103, "data"), (0o104, 0o107, "routine"),
                                            (0o110, 0o113, "data"), (0o114, 0o117, "data")])
        # a symbol-list address inside the zero words after content_end also cuts (L07 003-S3CP ENTER 144141 in the
        # zero tail 123252-177777 gets its own declaration with its list name)
        check("segment map: a symbol-list address in the zero tail starts a piece",
              dr.segment_map(0o100, 0o117, 0o113, set(), set(), {0o116}) ==
              [(0o100, 0o113, "data"), (0o114, 0o115, "data"), (0o116, 0o117, "data")])
        # content_end: the last word that is not 0; a segment of zero words only (L07 011-S3ERRL, 020-S3SDT5,
        # 021-S3NMS5, 040-S3FUDRT, 043-S3PATCH) has none, and the whole segment is the zero tail (seg_lo - 1)
        # the base from the segment table record (027-S3ISGT, 8 words a segment, LOGADR word 2, first page bits 0-5,
        # 1,024 words a page): L07 075-S3SXROU record 0 0 000100 000050 001067 000111 162000 0 gives 000000, its
        # meta.json says 120000 (a manual row of S3SXMK); 003-S3CP LOGADR 001114 gives 030000
        sgt75 = [0] * (8 * 0o100)
        sgt75[8 * 0o75:8 * 0o75 + 8] = [0, 0, 0o100, 0o50, 0o1067, 0o111, 0o162000, 0]
        sgt75[8 * 3:8 * 3 + 8] = [0, 0, 0o1114, 0o64, 0o2600, 0o111, 0o162000, 0]
        check("segment table base: 075-S3SXROU at 000000", dr.km.segment_table_base(sgt75, 0o75) == 0)
        check("segment table base: 003-S3CP at 030000", dr.km.segment_table_base(sgt75, 3) == 0o30000)
        check("segment table base: no record of length 0", dr.km.segment_table_base(sgt75, 0o20) is None)
        class _Im75:
            def __init__(self, base, words):
                self.base, self.words = base, words
        im75 = {"075-S3SXROU": _Im75(0o120000, [1] * 0o50 * 1024), "003-S3CP": _Im75(0o30000, [1] * 4),
                "027-S3ISGT": _Im75(0, sgt75)}
        moved = dr.km.place_by_segment_table(im75)
        check("segment table base wins over meta.json, and the change is named",
              im75["075-S3SXROU"].base == 0 and im75["003-S3CP"].base == 0o30000
              and moved == {"075-S3SXROU": (0o120000, 0)})
        # an image past 177777 is refused by name (L07 075-S3SXROU: base 120000, 40,960 words)
        check("segment fits: 40,960 words from 120000 do not fit", dr.segment_does_not_fit(0o120000, 40960) is not None)
        check("segment fits: 24,576 words from 120000 fit", dr.segment_does_not_fit(0o120000, 24576) is None)
        check("content end: the last word not 0", dr.segment_content_end(0o100, [1, 0, 2, 0, 0]) == 0o102)
        check("content end: a segment of zero words only ends before its first word",
              dr.segment_content_end(0o100, [0, 0, 0, 0]) == 0o77)
        check("segment map: a segment of zero words only is one data piece",
              dr.segment_map(0o100, 0o103, 0o77, set(), set(), set()) == [(0o100, 0o103, "data")])
        cnt = {}
        for plo, phi, _k in pcs:
            for x in range(plo, phi + 1):
                cnt[x] = cnt.get(x, 0) + 1
        check("segment map: every address exactly once", sorted(cnt) == list(range(0o100, 0o120))
              and set(cnt.values()) == {1})
        made = iter(["D0001", "D0002"])
        dl = dr.data_lines("TAB", list(range(1, 15)), lambda: next(made))
        check("data lines: 12 values a line, the next line a made name",
              dl == ["INTEGER ARRAY TAB:=(1,2,3,4,5,6,7,10,11,12,13,14)", "INTEGER ARRAY D0001:=(15,16)"])
        check("data lines: one word is INTEGER", dr.data_lines("X", [0o177777], None) == ["INTEGER X:=177777"])
        ol, cl = dr.merge_outside([["*FREA=77542", "*SPOP=3776"], ["*SPOP=3776", "*FWRT=100130"]],
                                  {"FREA": 0o77542, "FWRT": 0o100131})
        check("outside lines: before each routine (npl kills SPOP at RBUS), none for a name the text defines",
              ol == [["*SPOP=3776"], ["*SPOP=3776"]])
        ol2, _c = dr.merge_outside([["*MOFTY=4"], ["*MOFTY=4"], ["*MOFTY=4"]], {}, [set(), {"MOFTY"}, set()])
        check("outside lines: again only after npl killed the name (MAC: ALREADY DEFINED)",
              ol2 == [["*MOFTY=4"], [], ["*MOFTY=4"]])
        check("location lines: *+5/ and * *+40/ are, the statement 0/\\0 is not",
              dr.is_location_line("*+5/") and dr.is_location_line("* *+40/") and dr.is_location_line("26000/")
              and not dr.is_location_line("0/\\0"))
        ol3, _c = dr.merge_outside([["*UNLQ=26277"], ["*UNLQ=26277"]], {"UNLQ": 0o26277}, [{"UNLQ"}, set()],
                                   [{"UNLQ"}, set()])
        check("outside lines: a name defined later keeps its line when npl kills it (UNLQ 026102 was 000000)",
              ol3 == [["*UNLQ=26277"], []])
        check("outside lines: a name defined at another address is a clash", cl == [("FWRT", 0o100130, 0o100131)])
        # a literal * line to a word inside another SUBR takes the name the real sources write for that value (hand
        # check B: STD I (147417 is ASTCK; NPL-SOURCE-2 "STD I (ASTCK; COPY SL DA; ..."), with one outside line in
        # front of the text; the reason stays
        nil = getattr(dr, "name_inner_literals", None)
        got = nil(["SUBR X", "*STD I (147417 % why", "*LDA I (146274 % why", "RBUS"], {0o147417: "ASTCK"}) if nil else None
        check("inner literal named from the sources",
              got == (["SUBR X", "*STD I (ASTCK % why", "*LDA I (146274 % why", "RBUS"], ["*ASTCK=147417 % outside value"]))
        # hand check D: a word of a routine that the segment's own symbol list names, with no browser label, gets that
        # name as its label (LEAVE 054624 inside a routine)
        check("segment_label adds the list's name to an unlabelled word",
              dr.segment_label({"addr": "054624", "kind": "code"}, {0o54624: ["LEAVE"]}).get("label") == "LEAVE")
        # K05 resident: SYMBOL-1-LIST and SYMBOL-2-LIST give 9ERR two addresses (013261, 013361), both in the placed
        # range; with a name at each the text had DOUBLE DEF -9ERR-. Nothing proves which is right: no name at either
        dn = getattr(dr, "drop_names_with_two_addresses", None)
        got = dn({0o13261: ["9ERR"], 0o13361: ["9ERR", "X1"], 0o13400: ["Y"]}) if dn else None
        check("a list name with two addresses names neither", got == ({0o13361: ["X1"], 0o13400: ["Y"]},
                                                                    {"9ERR": [0o13261, 0o13361]}))
        check("a list with no such name is unchanged", dn is not None and dn({1: ["A"], 2: ["B"]}) == ({1: ["A"], 2: ["B"]}, {}))
        # hand check D: a data piece whose address has several list names takes the one the real sources use most
        # (054330 SDATA 9 uses, SPOOD 8); a tie keeps no name
        # a list name of the form npl-rev gives a routine's DISP fields (nplrev.c disp_name: D3, DM22, DD6, TD4, Q1,
        # QD3, QT5, ED2, ET2, E5) names no data piece: L07 resident 000020-000022 are D1, D2, D3 in the symbol list,
        # and "DISP 3; INTEGER D3; PSID" in a SUBR after INTEGER D3:=42645 is ERROR IN DECL -D3- in our npl (161
        # errors in the resident text, measured 2026-12-23)
        check("piece_name: a name of npl-rev's DISP form names no piece",
              dr.piece_name(["D3"], set()) is None and dr.piece_name(["DM164"], set()) is None
              and dr.piece_name(["QD3"], set()) is None
              and dr.piece_name(["D3X"], set()) == "D3X" and dr.piece_name(["DMAC"], set()) == "DMAC")
        # such a name sharing the address with another (003-S3CP 177776: DBCOU and E2) is left out before the choice
        check("piece_name: a name of the DISP form does not stop another name at the same address",
              dr.piece_name(["DBCOU", "E2"], set()) == "DBCOU")
        check("piece_name: several names, the sources' most used",
              dr.piece_name(["SDATA", "SPOOD"], set(), {"SDATA": 9, "SPOOD": 8}) == "SDATA"
              and dr.piece_name(["ALPON", "ALPOF"], set(), {"ALPON": 0, "ALPOF": 0}) is None)
        # every name of a )KILL line is killed, not only the first ()KILL D14 DD0)
        kf = os.path.join(work, "kills.mac")
        with open(kf, "w") as f:
            f.write("EXIT\n)FILL\n)KILL D14 DD0 SPOP\n)KILL ,0001\n")
        check("read_kills takes every name of a )KILL line",
              getattr(dr, "read_kills", lambda _p: set())(kf) == {"D14", "DD0", "SPOP", ",0001"})
        # every browser label inside the span is printed, also one nothing in the span jumps to: a second entry point
        # (WDATA commoncode 003527 has QFIX at 003533), which needs its own line for a breakpoint; the words stay
        words7 = [0o170401, 0o170402, 0o146142]
        kinds7 = {lo: "code", lo + 1: "code", lo + 2: "code"}
        text7, _n, _i = dr.words_to_mac(p, words7, lo, lo + 2, lo, kinds7, {lo + 1: ["QFIX"]}, {}, ["EN"])
        check("a label nothing jumps to is still printed", "              QFIX=*" in text7)
        # WBFBL 050545 "JPL I (TSTWP" and 050560 "STZ (47365" read ONE pool word (050564 = 047365). MAC keeps an
        # absolute number and a relocatable name with the same value as two cells, so in the whole 006-S3FS text
        # (TSTWP a label there) they were two words and every later word moved one address. One pool word, one text.
        words8 = [0o135003, 0o000002, 0o146142, 0o047365]
        kinds8 = {lo: "code", lo + 1: "code", lo + 2: "code", lo + 3: "data"}
        try:
            text8, _n, _i = dr.words_to_mac(p, words8, lo, lo + 3, lo, kinds8, {}, {}, ["EN"],
                                            routine_names={0o47365: "TSTWP"})
        except TypeError:
            text8 = ""
        check("one pool word read by two instructions has one literal text (WBFBL 050564)",
              "JPL I (TSTWP" in text8 and "STZ (TSTWP" in text8 and "(47365" not in text8)
        # a name the whole text defines only after the routine is not used for a value (a forward use assembles to
        # other words than the routine's own proof, where an outside line defines it in front)
        try:
            text9, _n, _i = dr.words_to_mac(p, words8, lo, lo + 3, lo, kinds8, {}, {}, ["EN"],
                                            routine_names={0o47365: "TSTWP"}, forbid={"TSTWP"})
        except TypeError:
            text9 = "TSTWP"
        check("a name defined later in the whole text is written as its value",
              "TSTWP" not in text9 and "JPL I (47365" in text9 and "STZ (47365" in text9)
        # FCSTA 026017 "*LDATX 30" (143330): the L07 symbol list has LDATX at 143300, inside 006-S3FS. A data piece
        # named LDATX made the instruction a forward use of a label, which our mac assembled as 143312
        pn = getattr(dr, "piece_name", None)
        check("a data piece never takes a TX instruction name (LDATX at 143300)",
              pn is not None and pn(["LDATX"], set()) is None and pn(["FCSTA"], set()) == "FCSTA"
              and pn(["FCSTA"], {"FCSTA"}) is None and pn(["A", "B"], set()) is None)
        # 006-S3FS 054400: the L07 symbol list names it DATA, an NPL reserved word (src/npl WORDS). "INTEGER ARRAY
        # DATA:=(...)" gave no word at all from our npl, so every later word was 52 addresses too low (measured
        # 2026-12-21, whole text: first difference 054400)
        check("a data piece never takes an NPL reserved word as its name (DATA at 054400)",
              pn is not None and pn(["DATA"], set()) is None and pn(["IF"], set()) is None
              and pn(["DATAX"], set()) == "DATAX")
        # the browser labels a word with a name of ANY symbol list whose value is that address: 107442 in 006-S3FS
        # carries RUSER (025-S3IRPIT's value), but 006-S3FS's own list has RUSER at 053246, a SUBR of the whole text,
        # so the label inside 500WD was a second definition ("DOUBLE DEF -RUSER-", measured 2026-12-21)
        # a symbol-list piece the browser never walked (006-S3FS 131654-173565) is tried as a routine only when its first
        # word is one a browser routine of the segment starts with and the flow from it reaches an EXIT
        cc = getattr(dr, "code_candidate", None)
        check("a named piece is tried as code: routine-start word and an EXIT reached",
              cc is not None and cc(p, [0o021002, 0o146142, 0o000000], lo, {"STD"})
              and not cc(p, [0o000005, 0o000006], lo, {"STD"})
              and not cc(p, [0o021002, 0o124000], lo, {"STD"})
              and not cc(p, [0o021002, 0o146142], lo, {"BSET"}))
        # or its first word is STD I through a pool word whose value the browser routines' STD I entries use (the 83
        # STD I routines of 006-S3FS all store through a pool word 147417; the 93 STD I entries of 131654-173565 too;
        # they return through GO FAR SPOP, not EXIT)
        check("an STD I entry through the segment's push word is tried as code",
              cc is not None and cc(p, [0o021002, 0o124000, 0o147417], lo, {"STD"}, {0o147417})
              and not cc(p, [0o021002, 0o124000, 0o147416], lo, {"STD"}, {0o147417}))
        # or our walk (segment-walk.py) reaches its first word as code: 003-S3CP has no browser routine, so start_ops is
        # empty and only the walk can make a piece a routine (19 proved, 2026-12-22). A word the walk reads as data or
        # both, or does not reach, is not enough
        wc = getattr(dr, "walk_entry_candidate", None)
        check("a named piece is tried as code when the walk reaches its first word as code",
              wc is not None and wc({lo: "code"}, lo) and not wc({lo: "both"}, lo) and not wc({lo: "data"}, lo)
              and not wc({}, lo))
        # every * line of the whole text gets its reason, by kind (the owner's bar: a * line only where NPL cannot, with
        # a reason); the instructions the real NPL writes are measured from the probe goldens (tests/npl/probes/*.mac)
        rs = getattr(dr, "star_reason", None)
        gold = {"JMP", "LDA", "STZ"}
        check("a * line's reason by kind",
              rs is not None and rs("*SPOP=3776", gold) == "outside value"
              and rs("*40404", gold) == "word as number"
              and rs("*LDA (11", gold) == "literal, no name"
              and rs("*JMP *+2 % (21062", gold) == dr.PREL_FORWARD_JMP
              and rs("*JMP *-45 % (4412", gold) == dr.PREL_BACKWARD_JMP
              and rs("*LDA *+35 % (164635", gold) == getattr(dr, "PREL_FORWARD_OTHER", None)
              and rs("*LDA *-35 % (164635", gold) == getattr(dr, "PREL_BACKWARD_OTHER", None)
              and rs("*MON 140", gold) == dr.NOFORM_ELEM["MON"]
              and rs("*MST PID", gold) == dr.NOFORM_ELEM.get("MST")
              and rs("*SKP DA EQL", gold) == "SKP in no probe output"
              and rs("*STZ I L10", gold) == "no npl-rev statement yet")
        # round 18: instructions that are ILL. ELEM as a statement (real NPL-1896D, probes RI01-RI18, probes-round18)
        check("ILL. ELEM instructions carry their probe",
              "RI01" in (rs("*RDIV 60", gold) or "") and "RI03" in (rs("*STATX", gold) or "")
              and "RI18" in (rs("*REXO CLD SD DT", gold) or "") and "*RDIV" in (rs("*RDIV 60", gold) or "")
              and "RI14" in (rs("*BORA 170 DX", gold) or "") and "XOR" in (rs("*REXO CLD SD DT", gold) or ""))
        # the measured no-form reasons (real NPL-1896D, probes RG01-RG07 and SC01, SD02-SD05)
        g2 = {"STD", "LDA", "SAX", "SKP", "BSKP", "JPL"}
        check("a * line with no NPL form gets its measured reason",
              rs("*STD L44", g2, {"L44"}) == dr.NOFORM_LABEL
              and rs("*JPL I L26", g2, {"L26"}) == dr.NOFORM_LABEL
              and rs("*STD L44", g2, set()) == "no npl-rev statement yet"
              and rs("*STD I ,B ,X 0", g2) == dr.NOFORM_INDEXED
              and rs("*LDA I 21,X", g2) == dr.NOFORM_X_POINTER
              and rs("*SAX 0", g2) == dr.NOFORM_ZERO
              # LDD/STD on a local declared INTEGER: AD=:L1, AD:=L1 are ILL. OPERATION (RP01, probes-round12)
              and rs("*STD L40", g2, set(), None, None, {"L40"}) == getattr(dr, "NOFORM_DOUBLE_ON_INTEGER", 0)
              and rs("*STD L40", g2, set(), None, None, set()) == "no npl-rev statement yet"
              # LDD/STD on a local INTEGER POINTER: AD=:"QP", AD:="QP", AD=:QP are ILL. OPERATION (ST05-ST07,
              # probes-round16); A=:"QP" is STA QP (ST08), a one-word load or store is not this reason
              and rs("*STD L41", g2, set(), None, None, set(), {"L41"}) == getattr(dr, "NOFORM_DOUBLE_ON_POINTER", 0)
              # MON n, ION, IOF, SBYT, LBYT as statements are ILL. ELEM on the real NPL-1896D (MO01 IO01 IO02 BY01
              # BY02, probes-round16); the real kernel sources write *MON 2, *IOF
              and rs("*MON 122", g2) == getattr(dr, "NOFORM_ELEM", {}).get("MON", 0)
              and rs("*SBYT", g2) == getattr(dr, "NOFORM_ELEM", {}).get("SBYT", 0)
              and rs("*MST PID", g2) == dr.NOFORM_ELEM["MST"]  # RI07, probes-round18
              and rs("*LDA L41", g2, set(), None, None, set(), {"L41"}) == "no npl-rev statement yet"
              and rs("*SKP DA UEQ", g2, set(), "GO L4") == dr.NOFORM_SKP_A
              and rs("*BSKP ZRO 60 DA", g2, set(), "A BZERO 5") == dr.NOFORM_ONE_SKIP
              and rs("*BSKP ZRO 60 DA", g2, set(), "GO L4") == dr.NOFORM_R19["IF BIT GO"]
              and rs("*SKP ST DA UEQ", g2, set(), "*JMP I L52 % x") == dr.NOFORM_SKIPS_STAR
              and rs("*SKP ST DA UEQ", g2, set(), "GO L4") == "no npl-rev statement yet"
              # a direct JMP to a SUBR name of the text: earlier (SF01) or later (FE02, FE04) than this SUBR
              and rs("*JMP RV36", {"JMP"}, set(), None, ({"RV36"}, {"RV36", "RV55"})) == dr.PREL_BACKWARD_JMP
              and rs("*JMP RV55", {"JMP"}, set(), None, ({"RV36"}, {"RV36", "RV55"})) == dr.PREL_FORWARD_JMP
              and rs("*JMP QQ", {"JMP"}, set(), None, ({"RV36"}, {"RV36", "RV55"})) == "no npl-rev statement yet"
              # IF A=0 GO entry is SKP DA UEQ + JMP I (entry (RJ01, RJ02): that SKP has an NPL form; in front of a
              # * jump it is left with the jump's line, in front of a statement it is not counted as no-form
              and rs("*SKP DA UEQ", g2, set(), "*JMP I (AA % x") == dr.NOFORM_SKIPS_STAR
              and rs("*SKP DA UEQ", g2, set(), "GO FAR AA") == dr.NOFORM_R19["IF GO FAR"]
              # a direct JMP to an entry of its own SUBR: GO entry is JMP I (entry (RJ01, RJ02)
              and rs("*JMP RV36", {"JMP"}, {"RV36", "L4"}, None, ({"RV36"}, {"RV36"})) == dr.NOFORM_OWN_ENTRY
              and rs("*JMP L4", {"JMP"}, {"RV36", "L4"}, None, ({"RV36"}, {"RV36"})) == "no npl-rev statement yet"
              # a variable of another segment through a literal: *NAME=value is ILL. OPERATION in NPL (RK01, RK02)
              and rs("*LDA I (BLDN", g2) == dr.NOFORM_OUTSIDE_VAR
              and rs("*JPL I (BLDN", g2) == "no npl-rev statement yet")
        sl = getattr(dr, "segment_label", None)
        segsym = {0o53246: ["RUSER"], 0o107436: ["500WD"]}
        check("a browser label is kept only where the segment's own symbol list has it",
              sl is not None and sl({"addr": "107442", "label": "RUSER", "kind": "code"}, segsym).get("label") is None
              and sl({"addr": "053246", "label": "RUSER", "kind": "code"}, segsym)["label"] == "RUSER"
              and sl({"addr": "107436", "label": "500WD X", "kind": "code"}, segsym)["label"] == "500WD")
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
        # the physical-memory words 1433t0..1433t6 (ND-06.014.2A 3.3.10.1: type in bits 0-2, displacement in bits 3-5).
        # The real MAC has no such names (measured: its BRF holds them as undefined symbols); the SINTRAN symbol lists
        # define them (STZTX=143305) and the sources write the name with the field's octal value ("*STZTX 10",
        # IP-P2-SCSI-DISK.NPL). Written as NAME field with an outside line NAME=value, as the sources assemble them.
        check("STZTX for 143305", dr.decode(p, 0o143305)[0] == "STZTX")
        check("STZTX 10 for 143315", dr.decode(p, 0o143315)[0] == "STZTX 10")
        check("LDATX 70 for 143370", dr.decode(p, 0o143370)[0] == "LDATX 70")
        check("143307 has no name (type 7)", "TX" not in dr.decode(p, 0o143307)[0])
        words8 = [0o143315, 0o146142]
        kinds8 = {lo: "code", lo + 1: "code"}
        text8, n8, _i = dr.words_to_mac(p, words8, lo, lo + 1, lo, kinds8, {}, {}, ["EN"])
        check("STZTX defined outside", "\nSTZTX=143305\n" in text8 and "\nSTZTX 10\n" in text8 and n8 == 1)
        res8 = dr.assemble(mac, text8.replace("\f", ""), os.path.join(work, "r8"), "t", lo)
        check("STZTX 10 assembles to 143315",
              res8 is not None and [res8[0].get(lo + i) for i in range(2)] == words8)
        # a line that writes no word of its own gets no address: the literal pool comes from the )FILL MAC line, which
        # npl's map gives to RBUS (7OUTB commoncode 031441: RBUS had 031450, the cell of "*STA (0"); a pool word goes
        # to the lines whose words read it, and to a line of its own when nothing reads it
        rows3 = [(1, 0o1000, [0o004002], None), (2, 0o1001, [0o146142], None), (3, 0o1002, [0, 7], None)]
        la3 = dr.line_addresses("*STA (0\nEXIT\nRBUS\n", rows3, [1, 2, 3], 0o1000, 0o1003,
                                mac_lines=["STA (0", "EXIT", ")FILL"], pool_users={0o1002: [0o1000]})
        check("RBUS gets no pool address", all(x["text"] != "RBUS" for x in la3))
        check("the pool cell goes to the line that reads it",
              {"line": 1, "text": "*STA (0", "addresses": ["001000", "001002"]} in la3)
        check("an unread pool cell has a line of its own",
              {"line": None, "text": "literal pool word", "addresses": ["001003"]} in la3)
        # the reader is the line whose own word reads the cell, not a label line at the same address (7OUTB:)
        rows4 = [(1, 0o1000, [], "EN"), (2, 0o1000, [0o004002], None), (3, 0o1001, [0o146142], None),
                 (4, 0o1002, [0], None)]
        la4 = dr.line_addresses("EN:\n*STA (0\nEXIT\nRBUS\n", rows4, [1, 2, 3, 4], 0o1000, 0o1002,
                                mac_lines=["EN=*", "STA (0", "EXIT", ")FILL"], pool_users={0o1002: [0o1000]})
        check("a label line does not take the pool cell",
              {"line": 1, "text": "EN:", "addresses": ["001000"]} in la4 and
              {"line": 2, "text": "*STA (0", "addresses": ["001000", "001002"]} in la4)
        # a span the browser did not list in full (its code walk lists only the words it reaches: COMSB 006-S3FS
        # 050673 is JMP 105 -> 051000): the words between are read from the carve, kind "not listed"
        rg = {"start": "001000", "decoded": True, "lines_every_word": False,
              "lines": [{"addr": "001000", "kind": "code", "label": "EN"}, {"addr": "001003", "kind": "code"}]}
        spg, _why = dr.routine_span(rg)
        check("a span with gaps is read, the gap words marked not listed",
              spg is not None and spg[0] == 0o1000 and spg[1] == 0o1003 and spg[2].get(0o1001) == "not listed"
              and spg[2].get(0o1002) == "not listed")
        check("a routine with no lines is still refused", dr.routine_span({"start": "001000", "decoded": True})[0] is None)
        # JMP *+3 over two gap words to EXIT: the gap words nothing reaches are data, a gap word a jump reaches is code
        words9 = [0o124003, 0o000007, 0o170401, 0o146142]
        kinds9 = {lo: "code", lo + 1: "not listed", lo + 2: "not listed", lo + 3: "code"}
        text9, _n, _i = dr.words_to_mac(p, words9, lo, lo + 3, lo, kinds9, {}, {}, ["EN"])
        check("an unreached gap word is data", "\n7\n" in text9 and "\n170401\n" in text9 and "SAA 1" not in text9)
        # JMP *+2 into the gap: SAA 1 there is code and the flow goes on to EXIT; the word jumped over stays data
        words10 = [0o124002, 0o000005, 0o170401, 0o146142]
        kinds10 = {lo: "code", lo + 1: "not listed", lo + 2: "not listed", lo + 3: "not listed"}
        text10, _n, _i = dr.words_to_mac(p, words10, lo, lo + 3, lo, kinds10, {}, {}, ["EN"])
        check("a gap word a jump reaches is code, with flow from there",
              "SAA 1" in text10 and "\nEXIT\n" in text10 and "\n5\n" in text10)
        # round 17: T GOSW L1,L2 (our npl: RADD ST DP, JMP L1, JMP L2): every JMP word right after RADD .. DP is reached,
        # not only the first (J08 HOSTI printed the jump list as numbers)
        gosw = [w for w in range(0o146000, 0o147000) if dr.decode(p, w)[0] == "RADD ST DP"]
        words11 = [gosw[0] if gosw else 0, 0o124002, 0o124002, 0o170401, 0o170402, 0o146142]
        reached11 = dr.flow(p, words11, lo, lo + 5, {lo: "code"})
        check("the JMP words after RADD .. DP are code", bool(gosw) and {lo + 1, lo + 2, lo + 3, lo + 4} <= reached11)
        # round 18: EXIT AD1 (EXITA, 146542) goes back to the caller: the word after it is not reached (U41 CBERS)
        reached12 = dr.flow(p, [0o146542, 0o000055, 0o146142], lo, lo + 2, {lo: "code"})
        check("nothing falls through EXIT AD1", reached12 == {lo})
        # round 17 (006-S3FS): a call whose next word is listed data does not go on there (CALL RET then the literal
        # pool, 026556; the text after CALL OUTRC). JPL I *+2, then a data word, then the cell
        words17 = [0o135002, 0o064556, 0o026000]
        check("no flow into a data word after a call",
              dr.flow(p, words17, lo, lo + 2, {lo: "code", lo + 1: "data", lo + 2: "data"}) == {lo})
        check("a call goes on at P+1 when that word is not listed data",
              lo + 1 in dr.flow(p, words17, lo, lo + 2, {lo: "code", lo + 2: "data"}))
        # round 17 (006-S3FS) apply_walk: a word listed code that the walk reads as data and reaches as code only if
        # calls return (the pool after CALL RET, 026557) or never (class "data") is data; inline text that was "not
        # listed" is data; a word listed code that the walk reaches as code ("both") stays code
        lw = {}
        ls = {1: {"addr": "000001", "kind": "code", "label": ""}, 2: {"addr": "000002", "kind": "code", "label": ""},
              3: {"addr": "000003", "kind": "not listed", "label": ""}, 4: {"addr": "000004", "kind": "code", "label": ""},
              5: {"addr": "000005", "kind": "not listed", "label": ""}}
        dr.apply_walk(ls, lw, {1: "both if calls return", 2: "data", 3: "not reached", 4: "both", 5: "not reached"},
                      {3}, {"code"}, 1, 5)
        check("apply_walk: listed code read as data, code only if calls return -> data", ls[1]["kind"] == "data")
        check("apply_walk: listed code the walk only reads -> data", ls[2]["kind"] == "data")
        check("apply_walk: not listed inline text -> data", ls[3]["kind"] == "data")
        check("apply_walk: listed code the walk reaches as code stays code", ls[4]["kind"] == "code")
        check("apply_walk: not listed and not text stays not listed", ls[5]["kind"] == "not listed")
        # round 37 (006-S3FS): with the walk's proved code, a walk "code" word that the proved walk does not reach is
        # not made code; a browser code word not proved is data (keep_proved_code); a start is taken only when a list
        # names it or the proved walk reaches it (start_proof)
        ls = {1: {"addr": "000001", "kind": "not listed", "label": ""}, 2: {"addr": "000002", "kind": "not listed",
                                                                           "label": ""}}
        try:
            dr.apply_walk(ls, {}, {1: "code", 2: "code"}, set(), {"code"}, 1, 2, proved={2})
        except TypeError:
            ls[1]["kind"] = "code"
        check("apply_walk: walk code not proved stays as it was", ls[1]["kind"] == "not listed" and
              ls[2]["kind"] == "code")
        kp = getattr(dr, "keep_proved_code", None)
        lk = {1: {"addr": "000001", "kind": "code", "label": ""}, 2: {"addr": "000002", "kind": "code", "label": ""},
              3: {"addr": "000003", "kind": "code", "label": ""}, 4: {"addr": "000004", "kind": "data", "label": ""}}
        n_kp = kp(lk, {2}, {1}) if kp else None
        check("keep_proved_code: browser code not proved is data, a proved word or a taken start stays code",
              n_kp == 1 and lk[1]["kind"] == "code" and lk[2]["kind"] == "code" and lk[3]["kind"] == "data"
              and lk[4]["kind"] == "data")
        sp = getattr(dr, "start_proof", None)
        check("start_proof: own list, entry table, proved walk; else None",
              sp is not None and sp(1, {1: ["A"]}, {}, set()) and sp(2, {}, {2: "MCTAB slot 012"}, set())
              == "MCTAB slot 012" and sp(3, {}, {}, {3}) and sp(4, {}, {}, {3}) is None)
        # round 38 (006-S3FS): a SYMBOL-1-LIST name alone proves no start (that list also holds numbers, SGSTA=000006);
        # an entry-address table the lists name (MCTAB, one word per MON call) does, read word for word in its carve
        class _Img:
            def __init__(self, base, words):
                self.base, self.words = base, words

            def get(self, x):
                i = x - self.base
                return self.words[i] if 0 <= i < len(self.words) else None
        ets = getattr(dr, "entry_table_starts", None)
        # round 38b: a slot is a start of SEG only when its page-table byte (MPPTA, 1 byte per slot, left byte first)
        # names a page table on which the segment table image has SEG and no other segment over the address
        kbt = {"symbols": [{"addr": "000010", "names": [{"name": "MCTAB", "file": "SYMBOL-1-LIST"}]},
                           {"addr": "000020", "names": [{"name": "MPPTA", "file": "SYMBOL-1-LIST"}]},
                           {"addr": "000006", "names": [{"name": "SGSTA", "file": "SYMBOL-1-LIST"}]}]}
        sgt = [0] * 0o100
        sgt[6 * 8 + 2], sgt[6 * 8 + 3] = 0o413, 0o65        # segment 6: PIT 4, first page 013 (026000), 065 pages
        imt = {"044-S3IDPIT": _Img(0o10, [0o50666, 0o100, 0o51000, 0o51377, 0, 0, 0, 0, 0o2004, 0o1404]),
               "027-S3ISGT": _Img(0, sgt)}
        tb = (("MCTAB", "044-S3IDPIT", 4, "MPPTA"),)
        et = ets(imt, kbt, "006-S3FS", tb, "027-S3ISGT") if ets else None
        check("entry_table_starts: a slot whose page table holds only this segment over the address is a start",
              et is not None and sorted(et[0]) == [0o50666, 0o51377] and et[0][0o50666].startswith("MCTAB slot 000")
              and "PIT 4" in et[0][0o50666])
        check("entry_table_starts: below the segment, or on another page table, is not proved",
              et is not None and sorted(et[1]) == [0o100, 0o51000])
        et2 = ets(imt, kbt, "003-S3CP", tb, "027-S3ISGT") if ets else None
        check("entry_table_starts: another segment's slots are not its starts", et2 is not None and not et2[0])
        # probe_ops: only a line whose first element is an operation code is an instruction; "Constants are identical
        # to instructions except for not having an operation code as the first element of the expression" (ND-60.096.01
        # MAC User's Guide section 3.2.2.5). A bare name line (TTIFI in probe PK01, SPOP in FW01) is a constant word
        pod = os.path.join(work, "probe_ops")
        os.makedirs(pod, exist_ok=True)
        with open(os.path.join(pod, "X1.mac"), "w") as f:
            f.write("SPOP=3776\nTTIFI=*;0\nLDA    I      QQ\nJMP    *+1\nTTIFI\nSPOP\n)FILL\n")
        po = dr.probe_ops(pod, set(p.by_name))
        check("probe_ops: operation codes only, a bare name line is no instruction (%s)" % sorted(po),
              po == {"LDA", "JMP"})
        # an image with no segment number (the resident common code, load_images key "resident <file>") has no record
        # in the segment table image, so no slot can be "this segment alone there": every slot is refused, by name
        try:
            et3 = ets(imt, kbt, "resident SINTRAN-DATA_commoncode", tb, "027-S3ISGT") if ets else None
        except (ValueError, SystemExit):
            et3 = None
        check("entry_table_starts: an image that is no numbered segment takes no slot and refuses each one",
              et3 is not None and not et3[0] and sorted(et3[1]) == [0o100, 0o50666, 0o51000, 0o51377]
              and "no segment number" in et3[1][0o50666])
        try:
            if ets:
                ets(imt, kbt, "006-S3FS", (("NOTAB", "044-S3IDPIT", 4, "MPPTA"),), "027-S3ISGT")
            loud = False
        except SystemExit:
            loud = True
        check("entry_table_starts: a table no list names stops loudly", loud)
        check("start_proof: a SYMBOL-1-LIST name alone is no proof",
              sp is not None and sp(0o6, {}, et[0] if et else {}, set()) is None)
        ntn = getattr(dr, "not_taken_note", None)
        check("not_taken_note: MCTAB page table not proved, SYMBOL-1-LIST name only, else in no list",
              ntn is not None and ntn(0o50666, {0o50666}, {0o50666: "x"}) ==
              "% BROWSER START 050666: MCTAB entry, page table not proved, NOT TAKEN %"
              and ntn(0o100554, {0o100554}, {}) == "% BROWSER START 100554: SYMBOL-1-LIST name only, NOT TAKEN %"
              and ntn(0o60000, set(), {}) == "% BROWSER START 060000 NOT TAKEN: IN NO SYMBOL LIST, NOT REACHED BY THE "
              "PROVED WALK %")
        check("walk_entry_candidate: only a word the proved walk reaches",
              dr.walk_entry_candidate({lo: "code"}, lo, set()) is False if
              "proved" in dr.walk_entry_candidate.__code__.co_varnames else False)
        # P+1 (RADD AD1 DP) skips one word: the flow goes on two words further (U45 ITOFI "P+1; EXIT")
        reached13 = dr.flow(p, [0o146402, 0o146142, 0o170401, 0o146142], lo, lo + 3, {lo: "code"})
        check("P+1 skips the next word", dr.decode(p, 0o146402)[0] == "RADD AD1 DP" and reached13 == {lo, lo + 2, lo + 3})
        # a word that belongs to another routine (its start or its code: UECOM 050701 and UELOG 050726 lie inside
        # COMSB's span 050673..051024) is not this routine's: kind "other", and it splits the span into pieces
        rf = {"start": "001000", "decoded": True,
              "lines": [{"addr": "001000", "kind": "code", "label": "EN"}, {"addr": "001004", "kind": "code"},
                        {"addr": "001005", "kind": "code"}]}
        spf, _w = dr.routine_span(rf, {0o1002})
        check("a word of another routine is other, the gap words beside it stay this routine's",
              spf is not None and spf[2].get(0o1002) == "other" and spf[2].get(0o1001) == "not listed"
              and spf[2].get(0o1003) == "not listed")
        # a word this routine lists stays its own even when another routine starts there or lists it too (MRFI
        # 025-S3IRPIT 032072 falls through into MRFO at 032074; COMSB's far piece 050771.. is code of UELOG as well)
        spl, _w = dr.routine_span(rf, {0o1004})
        check("a listed word is never cut out", spl is not None and spl[2].get(0o1004) == "code")
        # a listed data word cut off from the code by words not listed (MRFI 025-S3IRPIT 032072: 031720, the address of
        # STA -174 at 032114) is an operand outside the span, not a part of it
        rd = {"start": "001000", "decoded": True,
              "lines": [{"addr": "000700", "kind": "data"}, {"addr": "001000", "kind": "code", "label": "EN"},
                        {"addr": "001001", "kind": "code"}]}
        spd, _w = dr.routine_span(rd)
        check("a far data operand is outside the span", spd is not None and spd[0] == 0o1000 and spd[1] == 0o1001)
        # a dense routine lists every word; a word its walk did not reach is "not reached" (sintran-browser kb_build.c),
        # the same as a word not listed: code only when the flow reaches it (XWFIL 006-S3FS 026435, the cell JMP I
        # reads, was printed as *STA L6)
        rn = {"start": "001000", "decoded": True,
              "lines": [{"addr": "001000", "kind": "code", "label": "EN"}, {"addr": "001001", "kind": "not reached"},
                        {"addr": "001002", "kind": "code"}]}
        spn, _w = dr.routine_span(rn)
        check("a word the browser did not reach is not listed", spn is not None and spn[2][0o1001] == "not listed")
        # JMP I *+1 (125001) then the cell: with the cell "not reached" it is a number, not the instruction it decodes to
        wn = [0o125001, 0o004400, 0o146142]
        tn, _n, _i = dr.words_to_mac(p, wn, 0o1000, 0o1002, 0o1000, spn[2] if spn else {}, {}, {}, ["EN"])
        check("the cell a JMP I reads is not printed as code", tn is not None and "STA ,B" not in tn)
        # two pieces: JMP to the second piece over a word of another routine; the second piece follows an origin line
        words11 = [0o124003, 0o170401, 0o0, 0o146142]
        kinds11 = {lo: "code", lo + 1: "not listed", lo + 2: "other", lo + 3: "code"}
        text11, _n, _i = dr.words_to_mac(p, words11, lo, lo + 3, lo, kinds11, {}, {}, ["EN"])
        # relative to the location, as the sources write it ("* *+40/", "*+5/"): the shifted assembly moves it too
        check("the second piece starts with an origin line *+1/", "\n*+1/\n" in text11)
        res11 = dr.assemble(mac, text11.replace("\f", ""), os.path.join(work, "r11"), "t", lo)
        check("the pieces assemble at their addresses and nothing at the other routine's word",
              res11 is not None and res11[0].get(lo) == 0o124003 and res11[0].get(lo + 3) == 0o146142
              and all(not (ad <= lo + 2 < ad + len(ws)) for _m, ad, ws, _s in res11[2]))
        # mac -L writes six words a row: the seventh pool word of a )FILL is on a row of its own without "file:line"
        # (026-S3IMPIT 033357), which kernel-match.py's parse_listing skips; the rows must hold it
        t7 = "\n              EN=*\n" + "".join("LDA (%o\n" % (v + 1) for v in range(7)) + "EXIT\n)FILL\n%\n)LINE\n%\n"
        res7p = dr.assemble(mac, t7, os.path.join(work, "r7p"), "t", lo)
        check("the seventh pool word is in the listing rows",
              res7p is not None and dr.assembled_addresses(res7p[2]) == set(range(lo, lo + 15)))
        # the proof compares each piece with the disk words at the same addresses
        kimg11 = {lo + i: w for i, w in enumerate(words11)}
        kimg11[lo + 2] = 0o777  # the other routine's word: never compared
        cw = dr.compare_words(res11, {}, kimg11, lo, 4, {}, kinds11) if res11 else {"equal": False}
        check("each piece is compared with the disk at its own address", cw["equal"])
        # (the image file is one run of words, the skipped word reads 0 there: the listing says what was assembled)
        check("assembled addresses from the listing",
              dr.assembled_addresses(res11[2]) == {lo, lo + 1, lo + 3})
        # a pool or pointer word outside the span (COMSB 051024 holds 003776 = SPOP, round 5 wrote "JMP I (SPOP"):
        # the operand stays *+32 so that no word moves, and the word's value or its one name follows as a comment, in
        # the literal form a source would write ("% (SPOP"); npl drops the comment, the words stay the same
        words12 = [0o125032, 0o044005, 0o146142]
        kinds12 = {lo: "code", lo + 1: "code", lo + 2: "code"}
        outw = {lo + 0o32: 0o3776, lo + 1 + 5: 0o3776}
        text12, _n, _i = dr.words_to_mac(p, words12, lo, lo + 2, lo, kinds12, {}, {0o3776: {"SPOP"}}, ["EN"],
                                         outside_words=outw)
        check("an indirect operand outside the span names its word in a comment", "\nJMP I *+32 % (SPOP\n" in text12)
        check("a load from outside the span shows the value, not a name", "\nLDA *+5 % (3776\n" in text12)
        text13, _n, _i = dr.words_to_mac(p, words12, lo, lo + 2, lo, kinds12, {}, {0o3776: {"SPOP", "XSPOP"}},
                                         ["EN"], outside_words=outw)
        check("a value with two names stays a number", "\nJMP I *+32 % (3776\n" in text13)
        res12 = dr.assemble(mac, text12.replace("\f", ""), os.path.join(work, "r12"), "t", lo)
        check("the comment does not change the words",
              res12 is not None and [res12[0].get(lo + i) for i in range(3)] == words12)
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
        # round 19: the caller's kinds decide what is code (reach_only_code): J06 TSTOW "L=:D; CALL ERRFATAL" as its
        # last line, then ERRFATAL's literal. The flow falls through the JPL into the literal, so without the caller's
        # kinds it was code (*STZ *-163) and the call *JPL I L1
        words14 = [0o146141, 0o135001, 0o000215]
        kinds14 = {lo: "code", lo + 1: "code", lo + 2: "data"}
        text14, _n, i14 = dr.words_to_mac(p, words14, lo, lo + 2, lo, kinds14, {}, {}, ["EN"], reach_only_code=True)
        check("the caller's data word after a call is the pool", "JPL I (215" in text14 and i14["pool"] == 1)
        # round 20: CALL FAR to a local label (our npl: JPL I (LAB, the literal holds the label's address in the
        # routine). The word the literal names is code (U41 SPLRE "CALL FAR STPOTTABLE": 122 words printed as numbers)
        words15 = [0o135004, 0o146142, 0o170401, 0o146142, lo + 2]
        reached15 = dr.flow(p, words15, lo, lo + 4, {lo: "code"})
        check("a call through a literal into the routine reaches its target", {lo + 2, lo + 3} <= reached15
              and lo + 4 not in reached15)
        kinds15 = {lo: "code", lo + 1: "code", lo + 2: "data", lo + 3: "data", lo + 4: "data"}
        text15, _n, _i = dr.words_to_mac(p, words15, lo, lo + 4, lo, kinds15, {}, {}, ["EN"])
        # round 20: "IF A=0 THEN" / "GO CC" / "ELSE" / "A:=1" / "FI" (our npl: JAF ,1, JMP CC, JMP ,2, ,1=*, SAA 1,
        # ,2=*): the ELSE jump after the GO is code, though no flow reaches it (U43 "GO CLBF" / "ELSE")
        jaf = [w for w in range(0o130000, 0o140000) if dr.decode(p, w)[0] == "JAF *+3"]
        words18 = [jaf[0] if jaf else 0, 0o124003, 0o124002, 0o170401, 0o146142]
        reached18 = dr.flow(p, words18, lo, lo + 4, {lo: "code"})
        check("the ELSE jump after a GO is code", bool(jaf) and reached18 == {lo, lo + 1, lo + 2, lo + 3, lo + 4})
        # the same after GO FAR, when the flow ends on a word already seen (U43 ST10L "GO TO10Q" / "ELSE", its words)
        words22 = [0o150401, 0o150006, 0o175325, 0o124003, 0o125016, 0o124014, 0o046005, 0o131002, 0o135013, 0o146135,
                   0o153523, 0o146175, 0o153527, 0o046006, 0o153522, 0o044005, 0o150306, 0o146142, 0o641, 0o215, 0o2000]
        reached22 = dr.flow(p, words22, lo, lo + 20, {lo: "code"})
        check("the ELSE jump after GO FAR is code", lo + 5 in reached22)
        # round 20: "GO CONT" / "A:=0=:CURMES; EXIT" / "CONT: ..." (J20 BYTGE): the statements after the GO are code
        words20 = [0o124003, 0o170401, 0o146142, 0o146142]
        reached20 = dr.flow(p, words20, lo, lo + 3, {lo: "code"})
        check("statements after a GO are code", reached20 == {lo, lo + 1, lo + 2, lo + 3})
        # ... but a word a reached instruction reads is not (a literal after the GO)
        words21 = [0o004002, 0o124003, 0o000005, 0o146142, 0o146142]
        reached21 = dr.flow(p, words21, lo, lo + 4, {lo: "code"})
        check("a word read after a GO stays data", lo + 2 not in reached21)
        # round 20: "P+X" then lines "CALL ID10; GO DDRIVER" (our npl: RADD SX DP, then JPL, JMP per line; U43 DDRIV)
        padx = [w for w in range(0o146000, 0o147000) if dr.decode(p, w)[0] == "RADD SX DP"]
        words19 = [padx[0] if padx else 0, 0o134004, 0o124003, 0o134002, 0o124001, 0o146142, 0o001000]
        reached19 = dr.flow(p, words19, lo, lo + 6, {lo: "code"})
        check("the call table after P+X is code", bool(padx) and {lo + 1, lo + 2, lo + 3, lo + 4, lo + 5} <= reached19)
        # round 20: a data word nothing reads, in a run of data words the routine reads or writes, is a local variable
        # too: it gets a label, so npl-rev declares it (the training units declare data among code with INTEGER 713
        # times and as a * number line 8 times; U43 "INTEGER SAVT, SAVA, SAVD": SAVD is read by nothing)
        words16 = [0o004002, 0o146142, 0o000000, 0o000000]
        kinds16 = {lo: "code", lo + 1: "code", lo + 2: "data", lo + 3: "data"}
        text16, _n, _i = dr.words_to_mac(p, words16, lo, lo + 3, lo, kinds16, {}, {}, ["EN"], use_pool=False)
        check("a data word beside a variable gets a label", text16.count("=*\n0") == 2)
        # a run of words nothing reads gets no data label (it is dead code after the jump, below: statements after a GO)
        words17 = [0o124003, 0o170401, 0o000007, 0o146142]
        text17, _n, _i = dr.words_to_mac(p, words17, lo, lo + 3, lo,
                                       {lo: "code", lo + 1: "data", lo + 2: "data", lo + 3: "code"}, {}, {}, ["EN"])
        check("a run nothing reads keeps no label", "\n7\n" in text17 and text17.count("=*") == 2)
        check("the local call target gets a label the literal names", "JPL I (,0001" in text15
              and ",0001=*\nSAA 1" in text15.replace("              ,0001", ",0001"))
        # merge_listed: one word listed by several browser routines. A routine whose walk read the word ("data") wins
        # over one whose walk did not reach it; a routine that reached it as code wins over both (006-S3FS 075634: five
        # routines list it "not reached", 075133 and 075115 list it "data"; the first one listed decided before, and
        # the word stayed a number)
        rsm = [{"lines": [{"addr": "001000", "kind": "not reached"}, {"addr": "001001", "kind": "data"}]},
               {"lines": [{"addr": "001000", "kind": "data"}, {"addr": "001001", "kind": "code"}]},
               {"lines": [{"addr": "001000", "kind": "not reached", "label": "XX"}]}]
        mg = dr.merge_listed(rsm)
        check("merge_listed: data wins over not reached", mg[0o1000]["kind"] == "data")
        check("merge_listed: code wins over data", mg[0o1001]["kind"] == "code")
        check("merge_listed: a label of another routine is kept", mg[0o1000].get("label") == "XX")
        # post_targets: a proved routine 001000-001001 (LDA *+3, EXIT) in a piece that runs to 001005: the LDA reads
        # 001003, after the span and inside the piece (006-S3FS UNLQ: LDA *+35 read D0020 after RBUS). A target past
        # the piece's end is another piece's word and does not count
        imgp = {0o1000: 0o044003, 0o1001: 0o146142, 0o1002: 0, 0o1003: 0o5, 0o1004: 0, 0o1005: 0}
        resp = {"span_first": "001000", "span_last": "001001"}
        lnp = [{"addr": "001000", "kind": "code"}, {"addr": "001001", "kind": "code"}]
        check("post_targets: the last word after the span the routine reads",
              dr.post_targets(p, imgp, resp, lnp, 0o1005) == 0o1003)
        check("post_targets: a target past the piece is not counted",
              dr.post_targets(p, imgp, resp, lnp, 0o1002) is None)
        # forward_join_end: FD01, the real 5TOERS (5P-P2-MON60, L07 026100-026113, npl-forward-data-references
        # 2026-12-21): STA 026102 and STX 026103 reach 026110 and 026107, data between two code runs of ONE SUBR. Cut
        # into pieces (routine 026100-026106, data 026107-026110, routine 026111-026113) the stores reach a later piece;
        # JPL I *+5 at 026106 reads the pool word 026113 (9FLER): the join runs through the last piece (index 2), the
        # whole real SUBR 026100-026113
        fdw = [0, 0o150401, 0o004006, 0o014004, 0o146145, 0o004373, 0o135005, 0, 0, 0o150402, 0o125366, 0o012325]
        fdimg = {0o26100 + i: w for i, w in enumerate(fdw)}
        fdpieces = [(0o26100, 0o26106, "routine"), (0o26107, 0o26110, "data"), (0o26111, 0o26113, "routine")]
        fdlisted = {x: {"addr": "%06o" % x, "kind": "code"} for x in range(0o26101, 0o26107)}
        fj = getattr(dr, "forward_join_end", None)
        check("forward_join_end: FD01 5TOERS joins through the data piece of its stores",
              fj is not None and fj(p, fdimg, fdpieces, 0, fdlisted) == 2)
        check("forward_join_end: a piece with no forward word joins nothing",
              fj is not None and fj(p, fdimg, fdpieces, 2, fdlisted) is None)
        if npl:
            # declare_walk_data: the text below compiled at 001000 gives SAA 1, EXIT, 153122, 5. The browser lists
            # 001002 as data (it becomes INTEGER Dn, as the real NPL-1896D writes it, probe DW02) and 001003 as not
            # reached (it stays a number: code or data is not known)
            import types
            na = types.SimpleNamespace(npl=npl, mac=mac, work=os.path.join(work, "wd"))
            src = "SUBR S\nS: A:=1\nEXIT\n*153122\n*5\nRBUS\n"
            img = {0o1000: 0o170401, 0o1001: 0o146142, 0o1002: 0o153122, 0o1003: 0o000005}
            lst = {0o1002: {"kind": "data"}, 0o1003: {"kind": "not reached"}}
            cnt = [0]

            def made_wd():
                cnt[0] += 1
                return "D%04o" % cnt[0]
            new, n = dr.declare_walk_data(na, src, 0o1000, 0o1003, img, lst, made_wd)
            check("declare_walk_data: the walk's data word becomes INTEGER, the other stays a number (%d)" % n,
                  n == 1 and "INTEGER D0001:=153122\n*5\n" in new)
            # a change that does not give the same words is not kept: the image says 001002 is 153123
            img2 = dict(img)
            img2[0o1002] = 0o153123
            same, n2 = dr.declare_walk_data(na, src, 0o1000, 0o1003, img2, lst, made_wd)
            check("declare_walk_data: a word that differs from the image is not declared", n2 == 0 and same == src)
            # alias_earlier_words: a P-relative word of an earlier declaration outside every SUBR is reached through a
            # local alias (real NPL-1896D, probes RM01 RM05 RN03): the declaration is split at the word, the SUBR gets
            # INTEGER [POINTER] L=NAME, the * line its statement. A forward one stays (the real MAC refuses a forward
            # alias, RM02).
            src3 = ("INTEGER ARRAY GA:=(1,2,3)\nSUBR S\nS:\n*STA *-2\n*LDA I *-2\n*LDA *+2\nEXIT\nRBUS\n"
                    "INTEGER GB:=4\n")
            r3 = dr.whole_line_addresses(na, src3, 0o1000, os.path.join(work, "al0"))
            img3 = {x: v[0] for x, v in r3[1].items()}
            cnt[0] = 0
            al = getattr(dr, "alias_earlier_words", None)
            new3, n3 = al(na, src3, 0o1000, 0o1007, img3, made_wd) if al else ("", 0)
            check("alias_earlier_words: two earlier words through aliases, the forward one stays (%d)" % n3,
                  n3 == 2 and "INTEGER GA:=1\nINTEGER D0001:=2\nINTEGER D0002:=3\n" in new3
                  and "SUBR S\nINTEGER D0003=D0001\nINTEGER POINTER D0004=D0002\n" in new3
                  and "\n".join(["S:", "A=:D0003", "A:=D0004", "*LDA *+2", ""]) in new3)
            # forward_literal_words: an indirect literal (n to a word of a LATER declaration outside every SUBR is the
            # name of that word, predeclared INTEGER G=? in front of the SUBR (real NPL-1896D RL07: A=:G, A*G, A-G give
            # STA I (G, MPY I (G, SUB I (G; RL04: A:=G, MIN G). The declaration is cut before and after the word, as an
            # ARRAY name is no word (RL01). Measured first on 006-S3FS FCSTA/INIQ (026000): STA I (165120 and 6 more.
            # An earlier declaration and an operation no probe measured (ADD) stay * lines.
            fl = getattr(dr, "forward_literal_words", None)
            tmpl = ("INTEGER ARRAY GZ:=(7,7)\nSUBR S\nS:\n*STA I (%o\n*MPY I (%o\n*SUB I (%o\n*ADD I (%o\n*LDA I (%o\n"
                    "EXIT\nRBUS\nINTEGER ARRAY GA:=(1,2,3,4)\n")
            r4 = dr.whole_line_addresses(na, tmpl % (0o1000, 0o1000, 0o1001, 0o1002, 0o1003), 0o1000,
                                         os.path.join(work, "fl0"))
            ga = r4[0][tmpl.count("\n")]  # the address of the last line, GA
            src4 = tmpl % (ga + 2, ga + 2, ga + 1, ga + 3, 0o1001)
            r4 = dr.whole_line_addresses(na, src4, 0o1000, os.path.join(work, "fl1"))
            img4 = {x: v[0] for x, v in r4[1].items()}
            cnt[0] = 0
            new4, n4 = fl(na, src4, 0o1000, ga + 3, img4, made_wd) if fl else ("", 0)
            check("forward_literal_words: STA/MPY/SUB I (n of a later declaration become A=:G, A*G, A-G (%d)" % n4,
                  n4 == 3 and "\nA=:D0001\nA*D0001\nA-D0002\n*ADD I (" in new4
                  and "INTEGER D0001=?\nINTEGER D0002=?\nSUBR S\n" in new4
                  and "INTEGER GA:=1\nINTEGER D0002:=2\nINTEGER D0001:=3\nINTEGER D0003:=4\n" in new4
                  and "*LDA I (1001" in new4 and "INTEGER ARRAY GZ:=(7,7)\n" in new4)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print("%d failed" % len(FAILS))
    return 1 if FAILS else 0


if __name__ == "__main__":
    sys.exit(main())
