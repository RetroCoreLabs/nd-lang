#!/usr/bin/env python3
# test_decompile_corpus.py - unit tests of tools/npl/decompile-corpus.py (the words-to-NPL table mined from the SINTRAN
# units, docs/measurements/npl-decompile-corpus-2026-12-20.md). Needs nothing outside the repository.
# Run: python3 -I tools/npl/test_decompile_corpus.py
import importlib.util
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sp = importlib.util.spec_from_file_location("dc", os.path.join(HERE, "decompile-corpus.py"))
dc = importlib.util.module_from_spec(sp)
sp.loader.exec_module(dc)

fails = 0


def check(what, got, want):
    global fails
    if got != want:
        fails += 1
        print("FAIL %s: got %r, want %r" % (what, got, want))


# a source line without its % comment and with blanks made single; a % inside quotes stays
check("norm comment", dc.norm("        A:=7REJE; CALL CREMES   % GENERATE"), "A:=7REJE; CALL CREMES")
check("norm quote", dc.norm('  A:="%" '), 'A:="%"')
check("norm empty", dc.norm("   % only a comment"), "")

# statements: split at ; outside quotes; from a * to the end of the line is one statement
check("stmts", dc.statements("A:=1; T:=2; *IOF; LDA 3"), ["A:=1", "T:=2", "*IOF; LDA 3"])

# a MAC line made abstract: names and numbers become $1.., register letters after a comma stay
check("abstract", dc.abstract_mac(["LDA           FIELD,B", "STA           4,X"]),
      (("LDA $1,B", "STA $2,X"), ["FIELD", "4"]))
check("abstract label", dc.abstract_mac(["              5TOER=*", "IOF"]), (("$1=*", "IOF"), ["5TOER"]))
check("abstract same value", dc.abstract_mac(["LDA           X1", "STA           X1"]), (("LDA $1", "STA $1"), ["X1"]))

# the source line with the same tokens as placeholders; a name matches the MAC's first five characters
check("abstract src", dc.abstract_src("5TOERS: *IOF", ["5TOER"]), "$1: *IOF")
check("abstract src long", dc.abstract_src("A=:9FLRSIZE", ["9FLRS"]), "A=:$1")
check("abstract src keyword kept", dc.abstract_src("IF A=0 GO ZERO", ["ZERO"]), "IF A=0 GO $1")

# filling a template: a five-character name becomes the unit's full name when exactly one name has that start
check("fill", dc.fill("A=:$1", ["9FLRS"], {"9FLRS": ["9FLRSIZE"]}), "A=:9FLRSIZE")
check("fill ambiguous", dc.fill("A=:$1", ["9FLRS"], {"9FLRS": ["9FLRSIZE", "9FLRSX"]}), "A=:9FLRS")

# the table and the cut: the fewest * lines, then the most common source forms
table = dc.Table()
table.add(["LDA           FIELD,B"], "A:=B.FIELD")
table.add(["LDA           FIELD,B"], "A:=B.FIELD")
table.add(["LDA           FIELD,B"], "B.FIELD")
table.add(["LDA           FIELD,B", "STA           X1"], "A:=B.FIELD=:X1")
table.add(["STA           X1"], "A=:X1")
out = dc.decompile(table, ["LDA           F2,B", "STA           Y1", "IOF"], {})
check("decompile", out, ["A:=B.F2=:Y1", "*IOF"])
out = dc.decompile(table, ["LDA           F2,B"], {})
check("decompile most common", out, ["A:=B.F2"])

# the score: lines and statements equal in order, * share of the generated statements
s = dc.score(["A:=1; T:=2", "GO X"], ["A:=1; T:=2", "*JMP X"])
check("score", (s["lines_same"], s["lines"], s["stmts_same"], s["stmts"], s["star"], s["gen_stmts"]), (1, 2, 2, 3, 1, 3))

# ---- the words path (no names from the held-out unit's own text)
# decoded words made abstract by value: a P-relative operand by its target address, a number by its value
check("abstract words", dc.abstract_words(["LDA 4,B", "JMP *+3", "STA *-1"], [0o100, 0o101, 0o102]),
      (("LDA $1,B", "JMP $2", "STA $3"), [("n", 4), ("p", 0o104), ("p", 0o101)]))
check("abstract words same", dc.abstract_words(["JMP *+2", "JAZ *+1"], [0o10, 0o11]),
      (("JMP $1", "JAZ $1"), [("p", 0o12)]))
check("abstract words keep", dc.abstract_words(["COPY SL DA", "SAA 177770"], [0, 1]),
      (("COPY SL DA", "SAA $1"), [("n", 0o177770)]), )
# a training source line: its leading labels removed, a token whose value (the unit's own) is an operand value
check("strip label", dc.strip_labels("NOSPA: IF A<0 GO RETU"), "IF A<0 GO RETU")
check("src by value", dc.abstract_src_values("A:=B.CURMES; GO RETU", [("n", 4), ("p", 0o104)],
                                             {"CURME": 4, "RETU": 0o104}), "A:=B.$1; GO $2")
check("src by number", dc.abstract_src_values("T:=3", [("n", 3)], {}), "T:=$1")
# the held-out fill: a jump target as a made label, a number as a symbol-list name only when the name is the only one
check("fill words", dc.fill_words("A:=B.$1; GO $2", [("n", 4), ("p", 0o104)], {4: ["CURME"]}), "A:=B.CURME; GO L104")
check("fill words many", dc.fill_words("T:=$1", [("n", 4)], {4: ["CURME", "OTHER"]}), "T:=4")
# names masked: every name that is not an NPL word becomes N, for a score of structure apart from names
check("mask", dc.mask_names("NOSPA: IF A<0 GO RETU; CALL X1"), "N: IF A<0 GO N; CALL N")


# ---- round 13: operand roles (npl-decompile-corpus-2026-12-20.md, inventory)
# a bit number (the field divided by 10 octal) and a shift count are plain numbers, never a symbol-list name
check("abstract bit", dc.abstract_words(["BSET ZRO 70 DA", "SHA ZIN SHR 4"], [0, 1]),
      (("BSET ZRO $1 DA", "SHA ZIN SHR $2"), [("b", 7), ("b", 4)]))
check("fill bit", dc.fill_words("A BZERO $1", [("b", 5)], {5: ["5ALEC"]}), "A BZERO 5")
# an operand that reads a pool word is the literal, its value a number placeholder
check("abstract pool", dc.abstract_words(["LDT *+3"], [0o10], {0o13: 0o136000}), (("LDT ($1",), [("n", 0o136000)]))
# a pool word makes no line; a label only where a jump goes (LDT *+4 only reads word 4)
check("decompile pool and labels",
      dc.decompile_words(dc.WTable(), ["LDT *+4", "JMP *+2", "IOF", "EXIT", "136000"], [0, 1, 2, 3, 4], {},
                         {4: 0o136000}),
      [(0, "*LDT (136000"), (1, "*JMP *+2"), (2, "*IOF"), (3, "L3: *EXIT")])


# the skip return: JPL then JMP is CALL x; GO err, and the word after the JMP is code too. A stand-in decoder and flow:
# word 1 JPL, 2 JMP, 3 the code after it, 9 EXIT; flow follows a word to the next unless it is a JMP or EXIT
class StubDR:
    TEXT = {1: "JPL I *+10", 2: "JMP *+5", 3: "IOF", 9: "EXIT"}

    @staticmethod
    def decode(_p, w):
        return StubDR.TEXT.get(w, "%o" % w), None

    @staticmethod
    def flow(_p, words, lo, hi, kinds):
        seen, todo = set(), [a for a, k in kinds.items() if k == "code"]
        while todo:
            a = todo.pop()
            if a in seen or not lo <= a <= hi or kinds.get(a) == "other":
                continue
            seen.add(a)
            if StubDR.TEXT.get(words[a - lo], "").split(" ")[0] not in ("JMP", "EXIT"):
                todo.append(a + 1)
        return seen


dc.DR = StubDR
check("skip return", dc.code_kinds(None, [1, 2, 3, 9, 5], 0, 4, [0]),
      {0: "code", 1: "code", 2: "code", 3: "code", 4: "data"})
# round 17: a call with two error returns, CALL X; GO E1; GO E2 (J20 BM8OU "CALL BDTCH; GO OKRET; GO LASBY"): the word
# after the last JMP is reached too
check("skip return, two jumps", dc.code_kinds(None, [1, 2, 2, 3, 9, 5], 0, 5, [0]),
      {0: "code", 1: "code", 2: "code", 3: "code", 4: "code", 5: "data"})



# round 18: the word after a call, read through I by the routine and jumped to by nothing, is the literal pool: the
# routine called does not return there (J06 TSTOW "L=:D; CALL ERRFATAL", then ERRFATAL's literal)
class StubPac(StubDR):
    TEXT = {1: "COPY SL DD", 2: "JPL I *+1", 4: "JMP *-1"}
    INFO = {2: ("prel", 1, True, "JPL"), 4: ("prel", -1, False, "JMP")}
    jump8 = {}

    @staticmethod
    def decode(_p, w):
        return StubPac.TEXT.get(w, "%o" % w), StubPac.INFO.get(w)

    @staticmethod
    def flow(_p, words, lo, hi, kinds):
        seen, todo = set(), [a for a, k in kinds.items() if k == "code"]
        while todo:
            a = todo.pop()
            if a in seen or not lo <= a <= hi or kinds.get(a) == "other":
                continue
            seen.add(a)
            t, info = StubPac.decode(None, words[a - lo])
            if info and not info[2]:
                todo.append(a + info[1])
            if t.split(" ")[0] not in ("JMP", "EXIT"):
                todo.append(a + 1)
        return seen


dc.DR = StubPac
check("pool word after a call", dc.code_kinds(StubPac, [1, 2, 0o215], 0, 2, [0]), {0: "code", 1: "code", 2: "data"})
# the same word as a jump target stays code (a call that returns, then a loop back to it)
check("pool word after a call, jumped to", dc.code_kinds(StubPac, [1, 2, 0o215, 4], 0, 3, [0, 3]),
      {0: "code", 1: "code", 2: "code", 3: "code"})


# round 20: the word after CALL X; GO E that the routine reads through I is a literal, not the skip return's code (U43
# DDRIV ends with a table "CALL ID13; GO DDRIVER", then its literal pool)
class StubSkip(StubPac):
    TEXT = {1: "COPY SL DD", 5: "JPL I *+2", 6: "JMP *-2"}
    INFO = {5: ("prel", 2, True, "JPL"), 6: ("prel", -2, False, "JMP")}

    @staticmethod
    def decode(_p, w):
        return StubSkip.TEXT.get(w, "%o" % w), StubSkip.INFO.get(w)

    @staticmethod
    def flow(_p, words, lo, hi, kinds):
        seen, todo = set(), [a for a, k in kinds.items() if k == "code"]
        while todo:
            a = todo.pop()
            if a in seen or not lo <= a <= hi or kinds.get(a) == "other":
                continue
            seen.add(a)
            t, info = StubSkip.decode(None, words[a - lo])
            if info and not info[2]:
                todo.append(a + info[1])
            if t.split(" ")[0] not in ("JMP", "EXIT"):
                todo.append(a + 1)
        return seen


dc.DR = StubSkip
check("a literal after CALL X; GO E is no skip return", dc.code_kinds(StubSkip, [1, 5, 6, 0o215], 0, 3, [0]),
      {0: "code", 1: "code", 2: "code", 3: "data"})
dc.DR = StubDR


# a routine called through a pool word whose value has no symbol-list name gets a made name R<octal>; a value also
# read as data, or one with a name, does not
class StubDR2:
    @staticmethod
    def decode(_p, w):
        return {1: ("JPL I *+3", ("prel", 3, True, "JPL")), 2: ("LDA I *+3", ("prel", 3, True, "LDA"))}.get(
            w, ("%o" % w, None))


dc.DR = StubDR2
check("made call names", dc.made_call_names(None, {0: 1, 1: 2}, {3: 0o54, 4: 0o77}, {}), {0o54: {"R54"}})
check("made call names named", dc.made_call_names(None, {0: 1}, {3: 0o54}, {0o54: {"XRSTA"}}), {})
# several names for the value (a small number has many in the lists): which one is not known, so a made name
check("made call names many", dc.made_call_names(None, {0: 1}, {3: 0o54}, {0o54: {"XRSTA", "OTHER"}}), {0o54: {"R54"}})


# the literal pool: a word not reached as code that a code word only reads, also through I by a call (JPL I (X)
class StubDR3(StubDR):
    @staticmethod
    def decode(_p, w):
        return {1: ("JPL I *+3", ("prel", 3, True, "JPL")), 9: ("EXIT", None)}.get(w, ("%o" % w, None))

    @staticmethod
    def flow(_p, words, lo, hi, kinds):
        StubDR.TEXT = {1: "JPL I *+3", 9: "EXIT"}
        return StubDR.flow(_p, words, lo, hi, kinds)


class Perm:
    jump8 = {}


dc.DR = StubDR3
check("pool through a call", dc.literal_pool(Perm(), {0: 1, 1: 9, 3: 0o54}, [0]), {3: 0o54})

# round 14: a line with no word (label, FI) stands at the address of the next line with one, in its place (U43 TECHO
# printed "L3: / L4: / FI / L6:" at the top of the routine)
check("body addresses", dc.routine_body("SUBR EN\nEN:\nA:=1\nL3:\nFI\nB:=2\nRBUS\n", {3: 0o10, 6: 0o11}),
      [(0o10, "SUBR EN"), (0o10, "EN:"), (0o10, "A:=1"), (0o11, "L3:"), (0o11, "FI"), (0o11, "B:=2"), (0o11, "RBUS")])

# round 15: the real source column too. A source line with no word stands at the address of the next one with words
# (U43 GETBI printed "FI" and "SSCGETBIT:" above the routine's first word, TECHO its five closing FIs)
check("source lines placed", dict(dc.source_at([(None, "SUBR EN"), (0o10, "A:=1"), (None, "FI"), (None, "L2:"),
                                                (0o12, "B:=2"), (None, "RBUS")])),
      {0o10: ["SUBR EN", "A:=1"], 0o12: ["FI", "L2:", "B:=2", "RBUS"]})

# round 15: DISP field names mined from the training units. ECHOTAB (MAC ECHOT) is -11 through B in two units: named.
# DFLAG and DFLG2 are both -12 through B: not unique, no name. TINFO is 5 through X only.
mined = dc.mine_disp_names(
    {"U01": [{"src": "IF X:=ECHOTAB><0 THEN", "mac": ["LDX     ,B    ECHOT"]},
             {"src": "A:=DFLAG", "mac": ["LDA     ,B    DFLAG"]}, {"src": "T:=X.TINFO", "mac": ["LDT ,X        TINFO"]}],
     "U02": [{"src": "ECHOTAB=:X", "mac": ["LDX     ,B    ECHOT"]}, {"src": "A:=DFLG2", "mac": ["LDA     ,B    DFLG2"]}]},
    {"U01": {("all", "ECHOT"): [0o177767], ("all", "DFLAG"): [0o177766], ("all", "TINFO"): [5]},
     "U02": {("all", "ECHOT"): [0o177767], ("all", "DFLG2"): [0o177766]}})
check("DISP names mined", mined, {("B", 0o177767): "ECHOTAB", ("X", 5): "TINFO"})
check("DISP names used", dc.name_disps(
    "SUBR EN\nDISP 177767; INTEGER DM11; PSID\nDISP 177766; INTEGER DM12; PSID\nDISP 5; INTEGER D5; PSID\nEN:\n"
    "IF X:=DM11><0 THEN\nA:=DM12+X.D5\nFI\n", mined),
    ("SUBR EN\nDISP 177767; INTEGER ECHOTAB; PSID\nDISP 177766; INTEGER DM12; PSID\nDISP 5; INTEGER TINFO; PSID\nEN:\n"
     "IF X:=ECHOTAB><0 THEN\nA:=DM12+X.TINFO\nFI\n", 2))
# a mined name already in the text, or an offset used bare and through X with no one name for both: the made name stays
check("DISP names kept", dc.name_disps("DISP 5; INTEGER D5; PSID\nA:=D5+X.D5\nTINFO:\n", mined)[1], 0)


# round 16: a routine that makes no words is not scored (64 held-out SUBR X; RBUS), one with words and no entry is a miss
check("routine class", [dc.routine_class({}, []), dc.routine_class({0o10: 1}, []), dc.routine_class({0o10: 1}, [(0o10, "EN")])],
      ["no words", "no entry", "words"])

# round 16: a literal pool word our mac leaves out (the literal of a name the unit does not define; J07 GTRT JPL I (GET0,
# JMP I (RET) is filled with the name's one value in the symbol lists; a name with two values, or no name, stays a hole
class StubPrel:
    @staticmethod
    def decode(_p, w):
        return ("x", ("prel", w & 0o377, True, "JPL")) if w & 0o100000 else ("y", None)


dc.DR = StubPrel
check("literal holes", dc.literal_holes(None, {0o105: 0o100004, 0o106: 0o100004, 0o107: 0o100004, 0o110: 1}, 0o105, 0o113,
                                         {0o105: "JPL    I     (GET0", 0o106: "LDA    I     (TWO", 0o107: "JMP    I     (RET"},
                                         {"GET0": {0o4711}, "TWO": {1, 2}, "RET": {0o5000}}),
      {0o111: 0o4711, 0o113: 0o5000})
# round 18: a direct read of a literal our mac leaves out (LDA (NAME, the literal is NAME's address) is filled the same way
class StubDirect:
    @staticmethod
    def decode(_p, w):
        return ("x", ("prel", w & 0o377, False, "LDA")) if w & 0o40000 else ("y", None)


dc.DR = StubDirect
check("literal holes, direct read", dc.literal_holes(None, {0o105: 0o40004, 0o106: 1}, 0o105, 0o111,
                                                     {0o105: "LDA           (MILLF"}, {"MILLF": {0o3412}}),
      {0o111: 0o3412})
# round 21: a literal written as an octal number holds that number (U41 SGMTY LDT (377, AND (17 in a )FILL pool our mac
# lists without words because a name in the same pool is not defined)
check("literal holes, a number", dc.literal_holes(None, {0o105: 0o40004, 0o106: 1}, 0o105, 0o111,
                                                  {0o105: "LDT           (377"}, {}),
      {0o111: 0o377})
dc.DR = StubPrel
# round 23: our mac's listing now has a word for every )FILL cell (src/mac mac_cmd.c cmd_fill); the cell of a name the
# unit does not define holds no linked value in one unit's assembly, so it is taken out and literal_holes fills it from
# the symbol lists as before. A name the unit defines (CLODA) and a number literal stay words
check("outside literals", dc.outside_literals(None, {0o105: 0o100004, 0o106: 0o100004, 0o107: 0o100004, 0o110: 1,
                                                     0o111: 0, 0o112: 0o1721, 0o113: 7},
                                              {0o105: "JPL    I     (GET0", 0o106: "JPL    I     (CLODA",
                                               0o107: "LDA    I     (7"}, {"CLODA"}),
      {0o111})

# round 16: one datafield kind per routine. The training routines whose B fields cover all of a routine's B offsets
# must all give the same names; none, or two that differ, name nothing
fams = [{0o177767: "ECHOTAB", 0o177766: "DFLAG", 3: "HDEV"}, {0o177767: "ECHOTAB", 0o177766: "DFLAG"},
        {3: "PORTN", 0o177766: "XFLAG"}]
check("family names", [dc.family_names([0o177767, 0o177766], fams), dc.family_names([3], fams),
                       dc.family_names([0o177766], fams), dc.family_names([0o777], fams)],
      [{("B", 0o177766): "DFLAG", ("B", 0o177767): "ECHOTAB"}, {}, {}, {}])
# round 18: the datafield B points to, from the words that load B. XSGRT=:B is LDA (4530, COPY SA DB; X:=FOO:=:B is
# LDX I (FOO, SWAP SB DX; T:=DEDFA:=:B reads a field of the old B. The entry's B and B at a jump target (word 3, the
# JMP at 10 goes there) are unknown
TXT = {1: ("LDA *+20", ("prel", 0o20, False, "LDA")), 2: ("COPY SA DB", None), 3: ("LDA 5,B", None),
       4: ("LDX I *+20", ("prel", 0o20, True, "LDX")), 5: ("SWAP SB DX", None), 6: ("STA -11,B", None),
       7: ("LDT 3,B", None), 8: ("SWAP SB DT", None), 9: ("LDA ,B", None), 10: ("JMP *-7", ("prel", -7, False, "JMP")),
       11: ("LDX 4,B", None), 12: ("LDA 2,X", None)}
uses = dc.b_uses(lambda w: TXT[w], {k: k for k in range(1, 13)} | {0o21: 0o4530, 0o24: 0o1234},
                 set(range(1, 13)), {0o21})
F3 = ("F", ("G", 0o1234), 3)
check("B loads", uses, [(3, "B", None, 5), (6, "B", ("G", 0o1234), 0o177767), (7, "B", ("G", 0o1234), 3),
                        (9, "B", F3, 0), (11, "B", F3, 4), (12, "X", ("F", F3, 4), 2)])
check("B load names", dc.bkey_names([(1, "B", ("V", 1), 5), (2, "B", ("V", 1), 5), (3, "B", None, 6),
                                     (4, "B", ("G", 2), 7), (5, "B", ("G", 3), 7), (6, "X", ("G", 2), 7)],
                                    {("B", ("V", 1), 5): {"HDEV": 3}, ("B", ("G", 2), 7): {"A1": 1},
                                     ("B", ("G", 3), 7): {"A2": 1}, ("B", ("V", 1), 6): {"X": 1},
                                     ("X", ("G", 2), 7): {"TINFO": 2}}),
      {("B", 5): "HDEV", ("X", 7): "TINFO"})
check("B load fields", dict(dc.bkey_fields([(1, "B", ("V", 1), 5), (2, "B", None, 5)], {1: "HDEV", 2: "PORTN"})),
      {("B", ("V", 1), 5): {"HDEV": 1}})
check("bare DISP offsets", dc.bare_disp_offsets("DISP 177767; INTEGER DM11; PSID\nDISP 5; INTEGER D5; PSID\nA:=DM11+X.D5\n"),
      [0o177767])
# round 17: in the side files an address row holds only lines whose own first word it is; a line with no word stands on
# a row with no address above it (U41 "SUBR CLRBMAP" sat on 000035 056025, U42 "SUBR PUTPOOL" on 000013)
check("side rows", dc.side_rows([0o35, 0o36], {0o35: 0o56025, 0o36: 0o173400},
                                [(None, "SUBR CLRBMAP"), (None, "CLRBMAP:"), (0o35, "X:=X.RTDLGADDR"), (None, "RBUS")],
                                [(None, "SUBR CLRBM"), (0o35, "X:=X.D25"), (0o36, "*AAX 0"), (None, "RBUS")]),
      ["%-6s %-6s  %-50.50s | %s" % ("", "", "SUBR CLRBMAP", "SUBR CLRBM"),
       "%-6s %-6s  %-50.50s | %s" % ("", "", "CLRBMAP:", ""),
       "000035 056025  %-50.50s | %s" % ("X:=X.RTDLGADDR", "X:=X.D25"),
       "000036 173400  %-50.50s | %s" % ("", "*AAX 0"),
       "%-6s %-6s  %-50.50s | %s" % ("", "", "RBUS", "RBUS")])
# round 17: a call target whose value has several symbol-list names takes the one the training units call (L07 GET0=374
# shares the value with VDCSE, 7WHO, ER237: U41 MCALL printed CALL 374); two called names or none: no name
called = dc.mine_called_names(["CALL GET0; X:=ZTREG", "IF A=0 GO FAR SINALTPIT", "A:=ER237 % CALL VDCSE"])
check("called names", sorted(called), ["GET0", "SINAL"])
check("fill call name", [dc.fill_words("CALL $1", [("n", 0o374)], {0o374: ["7WHO", "ER237", "GET0", "VDCSE"]}, called),
                         dc.fill_words("T:=$1", [("n", 0o374)], {0o374: ["7WHO", "GET0"]}, called),
                         dc.fill_words("CALL $1", [("n", 0o4116)], {0o4116: ["ALTOF", "SINAL"]}, {"ALTOF", "SINAL"})],
      ["CALL GET0", "T:=374", "CALL 4116"])
_dr, dc.DR = dc.DR, StubDR2
check("made call names called", dc.made_call_names(None, {0: 1}, {3: 0o374}, {0o374: {"GET0", "ER237"}}, {"GET0"}),
      {0o374: {"GET0"}})
# round 22: the long form of a five-character name, from the training sources: only one long form, and the five
# characters never a whole name there (SNDBU -> SNDBUF; GETPO has GETPOOL and GETPOS: not known; ABCDE is also a name)
check("long names mined", dc.mine_long_names(["CALL SNDBUF; A:=GETPOOL", "GETPOS:=1 % SNDBUX in a comment",
                                              'T:="LONGNAME"', "ABCDEF:=ABCDE"]), {"SNDBU": "SNDBUF"})
check("long names layout", dc.layout('*SNDBU=132\nSUBR BDTOU\nBDTOU:\nCALL SNDBU\nA:="SNDBU"\n*JPL I (SNDBU\nRBUS',
                                     {"long"}, {"SNDBU": "SNDBUF", "BDTOU": "BDTOUT"}),
      '*SNDBU=132\nSUBR BDTOUT\nBDTOUT:\nCALL SNDBUF\nA:="SNDBU"\n*JPL I (SNDBU\nRBUS')
# round 22: "split": a store into memory and a new load of A written as two statements (training units: 479 times
# "...=:V" then a statement loading A, 108 times "=:V:=" in one chain); after a store into a register the chain stays
# (234 against 142), and a chain in another register stays (not counted)
check("split after a memory store",
      dc.layout("A=:CTTYP:=TDBTPT+2=:TDBTPT:=REMSIZ-2=:REMSIZ\nA=:X:=X.D20=:B\nT:=D=:WBMASK:=5\n*STA V:=4\n"
                'IF A=0 THEN A=:V:=4 FI\nA:="AB"=:V:=X.D2', {"split"}),
      "A=:CTTYP\nA:=TDBTPT+2=:TDBTPT\nA:=REMSIZ-2=:REMSIZ\nA=:X:=X.D20=:B\nT:=D=:WBMASK:=5\n*STA V:=4\n"
      'IF A=0 THEN A=:V:=4 FI\nA:="AB"=:V\nA:=X.D2')
# round 22: "xload": a statement or condition that loads a field through X or B starts with it (training units: 223
# statements and 221 conditions, against 1 with A:= written; U43 "IF X.NLINK >< 0 THEN CALL ERRFATAL FI")
check("xload", dc.layout("IF A:=X.D5><0 THEN CALL ERRFATAL FI\nA:=B.D2=:T\nT:=X.D3\nA:=X.D4(X)\nIF T<A AND A:=X.D6=0 THEN",
                         {"xload"}),
      "IF X.D5><0 THEN CALL ERRFATAL FI\nB.D2=:T\nT:=X.D3\nA:=X.D4(X)\nIF T<A AND X.D6=0 THEN")
# round 22: "ifelse": IF c THEN x ELSE y FI on one line when it is at most 48 characters, with no * line and at most
# two statements (training units: 37 one-line and 17 five-line IFs of that shape; longer or with a * line: 40 five-line,
# 12 one-line)
check("ifelse", dc.layout("IF D BIT 0 THEN\nA/\\377\nELSE\nA SHZ -10\nFI\nIF D BIT 0 THEN\n*IOF\nELSE\nA:=1\nFI\n"
                          "IF D BIT 0 THEN\nA:=REMSIZ-TDBTPT=:REMSIZ\nELSE\nA:=TDBTPT+REMSIZ=:TDBTPT\nFI", {"ifelse"}),
      "IF D BIT 0 THEN A/\\377 ELSE A SHZ -10 FI\nIF D BIT 0 THEN\n*IOF\nELSE\nA:=1\nFI\n"
      "IF D BIT 0 THEN\nA:=REMSIZ-TDBTPT=:REMSIZ\nELSE\nA:=TDBTPT+REMSIZ=:TDBTPT\nFI")
# round 22: a call whose value is the entry of another routine of the same image gets that routine's name (U42 BDTOU
# "CALL SNDBUF": JPL I to 132, the entry of SUBR SNDBUF in the same unit); before the made R<n> name
check("made call names unit entry", dc.made_call_names(None, {0: 1}, {3: 0o132}, {}, frozenset(), {0o132: "SNDBU"}),
      {0o132: {"SNDBU"}})
check("made call names unit entry, one list name first",
      dc.made_call_names(None, {0: 1}, {3: 0o132}, {0o132: {"XRSTA"}}, frozenset(), {0o132: "SNDBU"}), {})
dc.DR = _dr
# round 17: why a routine with code made no words. Our mac's mark condition: '-' NOT, '+' OR, blank AND, left to right
check("eval mark", [dc.eval_mark("-8RSEG -8N500", {"8RSEG", "8N500"}), dc.eval_mark("8MT1+8MT2", {"8MT2"}),
                    dc.eval_mark("MODIN", set()), dc.eval_mark("-8PACL", set())], [False, True, False, True])
check("mark section", [dc.mark_section(['"8PACL', "A", '"-8PACL', "B", '"', "C"], k, {"8PACL"}) for k in (2, 4, 6)],
      [None, "-8PACL", None])
check("dropped marks", dc.dropped_marks("\r\n175777/^8ABAT\r\n175777/^ 8MT1\r\n175777/^ CAMA\r\n"), {"8MT1", "CAMA"})
# round 19: a variable read or written through a literal whose value has not exactly one name in the symbol lists
# (J06 MLVULOC "A=:AREG:=MLVSAV", MLVSAV at the unit's own address 6: LDA I (6). Our npl: a global INTEGER G declared
# outside the SUBR is "LDA I (G" (OPND_FORM global scalar). The value gets G<octal value>, an outside variable; only
# for a value no call or jump goes through, at most five characters
_dr, dc.DR = dc.DR, StubDR2
check("made data names", dc.made_data_names(None, {0: 1, 1: 2}, {3: 0o54, 4: 0o6}, {}), {0o6: {"G6"}})
check("made data names named", dc.made_data_names(None, {1: 2}, {4: 0o6}, {0o6: {"MLVSA"}}), {})
check("made data names many", dc.made_data_names(None, {1: 2}, {4: 0o6}, {0o6: {"A", "B"}}), {0o6: {"G6"}})
check("made data names long", dc.made_data_names(None, {1: 2}, {4: 0o123456}, {}), {})
check("made data names also called", dc.made_data_names(None, {0: 1, 1: 2}, {3: 0o6, 4: 0o6}, {}), {})
dc.DR = _dr

# round 20: the source layout (training units: a label with its statement 3846 to 273 alone; IF with one statement
# on one line 629 to 77; INTEGER V with no value 713 to 49 with one)
TXT = "SUBR ST10L\nST10L:\n*IOF\nIF A:=X.D5><0 THEN\nCALL ERRFA\nFI\nL3:\nFI\nINTEGER L1:=0\nRBUS"
check("layout: label and statement", dc.layout(TXT, {"label"}).split("\n")[1], "ST10L: *IOF")
check("layout: a label before FI stays alone", "\nL3:\nFI\n" in dc.layout(TXT, {"label"}), True)
check("layout: IF with one statement on one line", dc.layout(TXT, {"if1"}).split("\n")[3],
      "IF A:=X.D5><0 THEN CALL ERRFA FI")
check("layout: INTEGER V:=0 is INTEGER V", "\nINTEGER L1\n" in dc.layout(TXT, {"int0"}), True)
check("layout: a * line is never pulled into an IF", dc.layout("IF A=0 THEN\n*IOF\nFI", {"if1"}),
      "IF A=0 THEN\n*IOF\nFI")

# round 21: four more layout forms, counted in the 40 training units: DO WHILE on one line 152 to 9; a statement or a
# condition that starts with the name it loads 1295 and 918 to 37 and 3 with A:= written; R2=:R1 398 to R1:=R2 8;
# a run of 2 to 4 * instructions on one line 190 to 41
check("layout: DO and WHILE on one line", dc.layout("DO\nWHILE A><0\nA-1\nOD", {"dowhile"}),
      "DO WHILE A><0\nA-1\nOD")
check("layout: a load starts with the name", dc.layout("A:=D20\nA:=X.D7=:L\nA:=T\nA:=5\nA:=\"L2\"", {"aload"}),
      "D20\nA:=X.D7=:L\nA:=T\nA:=5\nA:=\"L2\"")
check("layout: a condition starts with the name", dc.layout("IF A:=D14=0 AND A:=L1><3 THEN", {"aload"}),
      "IF D14=0 AND L1><3 THEN")
check("layout: a load after THEN starts with the name", dc.layout("IF K THEN A:=G0 FI", {"aload"}),
      "IF K THEN G0 FI")
check("layout: a register copy is a store", dc.layout("X:=D\nA:=T+1\nIF K THEN X:=B FI", {"rstore"}),
      "D=:X\nA:=T+1\nIF K THEN B=:X FI")
check("layout: 2 to 4 * instructions on one line",
      dc.layout("*MST PID\n*MST PIE\nA:=1\n*IOF\nL3:\n*ION\n*A1\n*A2\n*A3\n*A4\n*A5", {"star4"}),
      "*MST PID; MST PIE\nA:=1\n*IOF\nL3:\n*ION\n*A1\n*A2\n*A3\n*A4\n*A5")
check("layout: a * data or )FILL line is not joined", dc.layout("*)FILL\n*IOF\n*\"X\"\n*ION", {"star4"}),
      "*)FILL\n*IOF\n*\"X\"\n*ION")
check("layout: a * word our npl writes is not joined", dc.layout("*IOF\n*STF L1\n*LDATX\n*ION", {"star4"}),
      "*IOF\n*STF L1\n*LDATX; ION")
check("layout: a * number line is data, not joined", dc.layout("*44432\n*50100", {"star4"}), "*44432\n*50100")
# round 23: A+n or A-n and then an IF that tests A is one condition (training units 29 joined, 7 split; our npl: both give
# AAA 1, JAP and AAA 177775, SKP DA UEQ, JMP). Only A was measured
check("layout: A+n joins the IF that tests A", dc.layout("A+1\nIF A<0 THEN\nB:=A\nFI\nA-N5\nIF A=0 GO L3\nT+1\nIF T<0 GO L3",
                                                         {"ifexpr"}),
      "IF A+1<0 THEN\nB:=A\nFI\nIF A-N5=0 GO L3\nT+1\nIF T<0 GO L3")
check("layout: A+n not joined to an IF on another register", dc.layout("A+1\nIF X<0 GO L3", {"ifexpr"}),
      "A+1\nIF X<0 GO L3")
if fails:
    print("%d failed" % fails)
    sys.exit(1)
print("passed")
