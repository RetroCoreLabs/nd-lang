#!/usr/bin/env python3
"""Unit tests for tools/npl/kernel-match.py (the NPL-source-to-kernel-routine matcher).

    python3 -I tools/npl/test_kernel_match.py

Small made-up cases, no NDInsight files and no compiler needed: a "compiled unit" given as two
word images (assembled at origin 0 and at origin 10000B), a label table, and a "kernel image".
Exit 0 when every case passes.
"""
import importlib.util
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("kernel_match", os.path.join(HERE, "kernel-match.py"))
km = importlib.util.module_from_spec(spec)
spec.loader.exec_module(km)

FAILS = []


def check(name, cond):
    if not cond:
        FAILS.append(name)
        print("FAIL", name)
    else:
        print("ok  ", name)


SHIFT = km.SHIFT  # second assembly is placed this many words higher


def unit(words0, relocs):
    """Two images of the same made-up unit: words0 at origin 0, and the same words at origin SHIFT,
    where the words at the offsets in relocs are addresses and move by SHIFT."""
    img0 = {i: w for i, w in enumerate(words0)}
    img1 = {}
    for i, w in enumerate(words0):
        img1[i + SHIFT] = (w + SHIFT) & 0xFFFF if i in relocs else w
    return img0, img1


# Made-up unit: label FOO at 0, 4 words: LDA I (lit ; JMP *+1 ; EXIT ; lit word = address of BAR.
# BAR is a stand-in INTEGER at our address 3 (the literal word itself is at 3, the variable at 4).
WORDS = [0o044402, 0o124001, 0o146142, 0o000004, 0o000000]
LABELS = {"FOO": 0, "BAR": 4}
SYMS = {"FOO": {0o1000}, "BAR": {0o5555}}


def kernel(words, at=0o1000):
    return {at + i: w for i, w in enumerate(words)}


img0, img1 = unit(WORDS, {3})
ok = km.compare_range(img0, img1, 0, 4, LABELS, kernel([0o044402, 0o124001, 0o146142, 0o005555]),
                      0o1000, SYMS)
check("equal words, relocated literal resolves to the right symbol", ok["equal"] and ok["words"] == 4
      and ok["relocated"] == [{"offset": 3, "target": "BAR", "value": "005555"}])

bad = km.compare_range(img0, img1, 0, 4, LABELS, kernel([0o044402, 0o124002, 0o146142, 0o005555]),
                       0o1000, SYMS)
check("one plain word differs: no match", not bad["equal"] and bad["first_difference"] == 1)

wrong = km.compare_range(img0, img1, 0, 4, LABELS, kernel([0o044402, 0o124001, 0o146142, 0o005556]),
                         0o1000, SYMS)
check("relocated literal resolves to the wrong value: no match", not wrong["equal"])

# A plain (not relocated) word may never differ, even by the routine's shift.
img0b, img1b = unit(WORDS, set())
plain = km.compare_range(img0b, img1b, 0, 4, LABELS, kernel([0o044402, 0o124001, 0o146142, 0o001004]),
                         0o1000, SYMS)
check("plain word equal to target+shift is still a difference", not plain["equal"])

# A relocated word pointing inside the compared range moves with the routine.
WORDS2 = [0o124001, 0o000002, 0o146142]
img0c, img1c = unit(WORDS2, {1})
inside = km.compare_range(img0c, img1c, 0, 3, {"FOO": 0}, kernel([0o124001, 0o001002, 0o146142]),
                          0o1000, SYMS)
check("relocated word inside the range moves with the routine", inside["equal"])

# Symbol with two values in the lists: not allowed.
amb = km.compare_range(img0, img1, 0, 4, LABELS, kernel([0o044402, 0o124001, 0o146142, 0o005555]),
                       0o1000, {"FOO": {0o1000}, "BAR": {0o5555, 0o6666}})
check("symbol with two values in the lists: no match", not amb["equal"])

# Word outside the carved image: no match.
short = km.compare_range(img0, img1, 0, 4, LABELS, kernel([0o044402, 0o124001]), 0o1000, SYMS)
check("range runs past the carved image: no match", not short["equal"])

# Source-line alignment: unit = prelude + cleaned lines; @DEV dropped; address column taken off.
orig = ["140627   SUBR FOO", "140627   @DEV X", "140627   FOO:", "140630          EXIT", "140631   RBUS"]
unitlines = ["INTEGER BAR", "  SUBR FOO", "  FOO:", "         EXIT", "  RBUS"]
m = km.align_unit(unitlines, orig)
check("unit lines map to original lines past the prelude and a dropped @DEV",
      m == {2: 1, 3: 3, 4: 4, 5: 5})
check("a changed line makes the map fail", km.align_unit(unitlines, orig[:3] + ["   XX", orig[4]]) is None)

# Library-marks file (NDInsight SINTRAN/NPL-SOURCE/SYMBOLS/<v>/LIBRARY-MARKS.SYMB.TXT): CRLF lines
# "LOC/^NAME" (some with a "%value" comment after), a blank first line, an "@" last line, and in M06
# "PNnnn=0" lines first. Every "^NAME" is a mark; a "NAME=value" line is a definition, not a mark.
text = ("\r\n175777/^MAGTP\r\n175777/^8ECBR\r\n176000/^8SCSI   %000004\r\n176001/^8SCS1   %100000\r\n"
        "176000/^8SCSI   %000004\r\n@\r\n")
check("marks file: every ^NAME once, in file order",
      km.parse_marks(text) == ["MAGTP", "8ECBR", "8SCSI", "8SCS1"])
check("marks file: PNnnn=0 definition lines are not marks",
      km.parse_marks("PN016=0\r\nPN053=0\r\n175777/^8N500\r\n") == ["8N500"])
# K05 and L07 write a 4-character name right-aligned in 5 columns ("175777/^ 8MT1"; every 4-character
# name in those two files has the blank, every 5-character name has none; M06 has no blanks). Same mark.
check("marks file: a 4-character name right-aligned after ^ is a mark",
      km.parse_marks("175777/^ 8MT1\r\n175777/^8ECBR\r\n175777/^ 8MT1\r\n") == ["8MT1", "8ECBR"])
check("marks become mac -m options",
      km.mark_args(["8N500", "8SCSI"]) == ["-m", "8N500", "-m", "8SCSI"])

# SYMBOL-1-LIST.SYMB.TXT: CRLF lines "NAME=octal", the name right-aligned in 5 columns; lines with
# a comma name (",ST=000007") are register names, not outside names. A name with two values is not
# usable (the rule never takes a name with more than one value).
sl = " TODF=000142\r\nMIFLA=177770\r\n  ,ST=000007\r\nDUPLI=000001\r\nDUPLI=000002\r\n 5PIT=000005\r\n"
check("symbol list: right-aligned names, one value each, duplicates and comma names left out",
      km.parse_symbol_list(sl) == {"TODF": 0o142, "MIFLA": 0o177770, "5PIT": 0o5})

# The version's other symbol lists (parse_symbol_lists): they only add. The first list(s) (BASE, read as
# parse_symbol_list reads them) keep every value they give, even when an extra list gives the name another value
# (logged as a clash). A name with no value in the base lists, and not listed there at all, takes a value from the
# extra lists only when it has exactly one value across them; the file it came from is kept.
l1 = " TODF=000142\r\nXRTAC=013552\r\n DUP=000001\r\n DUP=000002\r\n  ,ST=000007\r\n"
l2 = "   SLOCK=023706\r\n TODF=000143\r\n DUP=000003\r\n TWO=000005\r\n@\r\n"
l3 = " SLOCK=023706\r\n TWO=000006\r\n"
base, extra, src, clashes = km.parse_symbol_lists([("SYMBOL-1-LIST.SYMB.TXT", l1), ("SYMBOL-2-LIST.SYMB.TXT", l2),
                                                   ("XMSG-SYMBOL-LIST.SYMB.TXT", l3)], 1)
check("symbol lists: the base list's values are kept as they are (TODF keeps 142 though list 2 says 143)",
      base == {"TODF": 0o142, "XRTAC": 0o13552})
check("symbol lists: a name new in the extra lists with one value is added, with its first file",
      extra == {"SLOCK": 0o23706} and src == {"SLOCK": "SYMBOL-2-LIST.SYMB.TXT"})
check("symbol lists: clashes are logged, never taken away: TODF (base kept), TWO (two extra values, none), "
      "DUP (two values in the base list, not filled from the extras)",
      sorted(clashes) == ["DUP", "TODF", "TWO"]
      and clashes["TODF"] == {"000142": ["SYMBOL-1-LIST.SYMB.TXT"], "000143": ["SYMBOL-2-LIST.SYMB.TXT"]})

# Prelude rewriting: the leading "INTEGER NAME" lines are the stand-ins (add-prelude.py). The line
# count never changes, so the unit's line map stays the same.
UNIT = ["INTEGER TODF", "INTEGER 8SCSI", "INTEGER NOVAL", "  SUBR FOO", "  INTEGER LOCAL"]
VALS = {"TODF": 0o142, "LOCAL": 0o7}
check("stand-in names: only the leading INTEGER lines",
      km.prelude_names(UNIT) == ["TODF", "8SCSI", "NOVAL"])
check("integer mode: a mark loses its stand-in (it must stay undefined), the rest unchanged",
      km.rewrite_prelude(UNIT, "integer", VALS, {"8SCSI"}) ==
      ["INTEGER TODF", "", "INTEGER NOVAL", "  SUBR FOO", "  INTEGER LOCAL"])
check("symbol mode: a listed stand-in becomes SYMBOL NAME=octal, unlisted stays INTEGER",
      km.rewrite_prelude(UNIT, "symbol", VALS, set()) ==
      ["SYMBOL TODF=142", "INTEGER 8SCSI", "INTEGER NOVAL", "  SUBR FOO", "  INTEGER LOCAL"])
check("value mode: the NPL text keeps the INTEGER stand-in",
      km.rewrite_prelude(UNIT, "value", VALS, set()) == UNIT)
MAC = "TODF=*;0\nNOVAL=*;0\nLOCAL=*;0\n  LDA TODF\n"
check("value mode: a listed stand-in's word in the MAC text becomes NAME=octal, others unchanged",
      km.rewrite_mac(MAC, ["TODF", "NOVAL"], VALS) == "TODF=142\nNOVAL=*;0\nLOCAL=*;0\n  LDA TODF\n")


# Mode "uses": the kind of each stand-in from its uses. Tokens as npl --tokens gives them (line, col,
# end, class); the made-up unit has one stand-in line, then statements.
def toks(lines, spec):
    """spec: per line a list of (text, class); columns are found in the line text in order."""
    out = []
    for ln, items in spec.items():
        pos = 0
        for text, cls in items:
            c = lines[ln - 1].index(text, pos)
            out.append({"line": ln, "col": c, "end": c + len(text), "class": cls})
            pos = c + len(text)
    return out


SRC = ["INTEGER TYPRI", "INTEGER 5TERM", "IF X.TYPRING BIT 5TERM GO FAR OUTGO",
       "CALL OUTSI; A=:STORV; A:=READV", "AD:=WIDEV; AD=:X.WFLD; TAD:=FLT3"]
T = toks(SRC, {1: [("INTEGER", "word:type"), ("TYPRI", "name")],
               3: [("IF", "word:control"), ("X", "register"), (".", "operator"), ("TYPRING", "name"),
                   ("BIT", "word:operator"), ("5TERM", "name"), ("GO", "word:control"),
                   ("FAR", "word:control"), ("OUTGO", "name")],
               4: [("CALL", "word:control"), ("OUTSI", "name"), (";", "operator"), ("A", "register"),
                   ("=:", "operator"), ("STORV", "name"), (";", "operator"), ("A", "register"),
                   (":=", "operator"), ("READV", "name")],
               5: [("AD", "register"), (":=", "operator"), ("WIDEV", "name"), (";", "operator"),
                   ("AD", "register"), ("=:", "operator"), ("X", "register"), (".", "operator"),
                   ("WFLD", "name"), (";", "operator"), ("TAD", "register"), (":=", "operator"),
                   ("FLT3", "name")]})
U = km.name_uses(SRC, T, ["TYPRI", "5TERM", "OUTGO", "OUTSI", "STORV", "READV", "WIDEV", "WFLD", "FLT3"], 3)
check("uses: a name after a period is a field, only its first 5 letters count", U.get("TYPRI") == {"field": 1})
check("uses: the operand of BIT is a constant", U.get("5TERM") == {"const": 1})
check("uses: GO FAR NAME is a jump, CALL NAME a call",
      U.get("OUTGO") == {"go": 1} and U.get("OUTSI") == {"call": 1})
check("uses: after =: a store, after := a read",
      U.get("STORV") == {"store": 1} and U.get("READV") == {"read": 1})
check("uses: AD:= needs 2 words, TAD:= 3, AD=:X.FIELD gives the field 2 words",
      U.get("WIDEV") == {"read": 1, "words2": 1} and U.get("FLT3") == {"read": 1, "words3": 1}
      and U.get("WFLD") == {"field": 1, "words2": 1})

check("kind: a field, with a store and a read, is a DISP variable",
      km.choose_kind({"field": 2, "store": 1, "read": 1})[:2] == ("disp", None))
check("kind: a field that is also a bit number is a conflict",
      km.choose_kind({"field": 1, "const": 1})[0] == "conflict")
check("kind: called or jumped to only gets no declaration",
      km.choose_kind({"call": 2})[0] == "none" and km.choose_kind({"go": 1})[0] == "none")
check("kind: called and read is a conflict", km.choose_kind({"call": 1, "read": 1})[0] == "conflict")
check("kind: a bit number or shift count is a SYMBOL", km.choose_kind({"const": 1, "read": 1})[0] == "symbol")
check("kind: a constant that is stored into is a conflict",
      km.choose_kind({"const": 1, "store": 1})[0] == "conflict")
check("kind: AD and TAD on one name is a conflict", km.choose_kind({"words2": 1, "words3": 1})[0] == "conflict")
check("kind: store only and read only are not decided (store / read), with their width",
      km.choose_kind({"store": 1}) == ("store", None, 1)
      and km.choose_kind({"read": 1, "words2": 1}) == ("read", None, 2))

PL = ["INTEGER TYPRI", "INTEGER 5TERM", "INTEGER OUTSI", "INTEGER STORV", "INTEGER READV",
      "INTEGER WIDEV", "INTEGER WFLD", "INTEGER NOVAL", "INTEGER 8SCSI", "  SUBR FOO"]
USES = {"TYPRI": {"field": 1}, "5TERM": {"const": 1}, "OUTSI": {"call": 1}, "STORV": {"store": 1},
        "READV": {"read": 1}, "WIDEV": {"read": 1, "words2": 1}, "WFLD": {"field": 1, "words2": 1},
        "NOVAL": {"field": 1}}
VALS2 = {"TYPRI": 0o177770, "5TERM": 4, "STORV": 0o100, "READV": 0o7, "WIDEV": 0o200, "WFLD": 0o12}
lines, dec, macv = km.uses_prelude(PL, VALS2, {"8SCSI"}, USES)
check("uses prelude: one line per stand-in, each in the form its kind needs",
      lines == ["DISP 177770; INTEGER TYPRI; PSID", "SYMBOL 5TERM=4", "", "INTEGER STORV", "SYMBOL READV=7",
                "DOUBLE WIDEV", "DISP 12; DOUBLE WFLD; PSID", "INTEGER NOVAL", "", "  SUBR FOO"])
check("uses prelude: stored and wide globals get the list value in MAC, a name with no value is kept and said",
      macv == {"STORV", "WIDEV"} and "no value" in dec["NOVAL"][1] and dec["8SCSI"][0] == "mark")
lines_d, _, macv_d = km.uses_prelude(PL, VALS2, {"8SCSI"}, USES, "disp")
check("uses prelude, open_as disp: store and read names become DISP variables",
      lines_d[3] == "DISP 100; INTEGER STORV; PSID" and lines_d[4] == "DISP 7; INTEGER READV; PSID"
      # WIDEV's 200 does not fit a DISP (ILL. DISP, probe EDA200): a global with its list value (disp_or_global)
      and lines_d[5] == "DOUBLE WIDEV" and macv_d == {"WIDEV"})
check("value in MAC: a DOUBLE stand-in's word NAME=*;0;0 becomes NAME=octal",
      km.rewrite_mac("WIDEV=*;0;0\nX=*;0;0;0\n", ["WIDEV", "X"], {"WIDEV": 0o200}) == "WIDEV=200\nX=*;0;0;0\n")
check("routine ranges: SUBR to RBUS, 1-based, after the prelude",
      km.routine_ranges(["INTEGER A", "  SUBR F", "F: EXIT", "  RBUS", "SUBR G", "RBUS"], 1) == [(2, 4), (5, 6)])


# names on the right of a declaration, and array elements (measured on NPL-1896D 2026-12-20)
SRC3 = ["INTEGER XSEMS", "INTEGER D0", "  SUBR TST", "  DISP 0; INTEGER SG=D1, S2=D2; PSID",
        "  INTEGER MS=D0", "  DISP SYWA=SYUWA", "  INTEGER POINTER IW:=WNDN5*2+174000",
        "TST: XSEMS(7); CALL F(1); A:=B.SG", "  RBUS"]
T3 = toks(SRC3, {1: [("INTEGER", "word:type"), ("XSEMS", "name")],
                 2: [("INTEGER", "word:type"), ("D0", "name")],
                 3: [("SUBR", "word:declaration"), ("TST", "name")],
                 4: [("DISP", "word:declaration"), ("0", "number"), ("INTEGER", "word:type"), ("SG", "name"),
                     ("=", "operator"), ("D1", "name"), (",", "operator"), ("S2", "name"), ("=", "operator"),
                     ("D2", "name"), ("PSID", "word:declaration")],
                 5: [("INTEGER", "word:type"), ("MS", "name"), ("=", "operator"), ("D0", "name")],
                 6: [("DISP", "word:declaration"), ("SYWA", "name"), ("=", "operator"), ("SYUWA", "name")],
                 7: [("INTEGER", "word:type"), ("POINTER", "word:type"), ("IW", "name"), (":=", "operator"),
                     ("WNDN5", "name"), ("*", "operator"), ("2", "number"), ("+", "operator"),
                     ("174000", "number")],
                 8: [("TST", "name"), (":", "operator"), ("XSEMS", "name"), ("(", "operator"), ("7", "number"),
                     (")", "operator"), ("CALL", "word:control"), ("F", "name"), ("(", "operator"),
                     ("1", "number"), (")", "operator"), ("A", "register"), (":=", "operator"),
                     ("B", "register"), (".", "operator"), ("SG", "name")]})
check("missing: names right of a declaration that nothing declares, labels and declared names not",
      km.missing_names(SRC3, T3, ["XSEMS", "D0"], 3) == ["D1", "D2", "SYUWA", "WNDN5"])
U3 = km.name_uses(SRC3, T3, ["XSEMS", "D0", "D1", "SYUWA", "WNDN5", "F"], 3)
check("uses: NAME(...) is an index, CALL F(...) stays a call",
      U3.get("XSEMS") == {"index": 1} and U3.get("F") == {"call": 1})
check("uses: right of a typed declaration is an equate, of DISP or := a declaration constant",
      U3.get("D0") == {"equate": 1} and U3.get("D1") == {"equate": 1} and U3.get("SYUWA") == {"dconst": 1}
      and U3.get("WNDN5") == {"dconst": 1})
check("kind: an equate needs a DISP variable, a declaration constant a SYMBOL, an index an array",
      km.choose_kind({"equate": 1})[0] == "disp" and km.choose_kind({"dconst": 1})[0] == "symbol"
      and km.choose_kind({"index": 2, "words2": 1}) == ("array", None, 2)
      and km.choose_kind({"index": 1, "field": 1})[0] == "conflict")
V3 = {"XSEMS": 0o1234, "D0": 0o20, "D1": 0o21, "SYUWA": 0o27, "WNDN5": 0o760}
l3, d3, m3 = km.uses_prelude(SRC3, V3, set(), U3, "default", ["D1", "D2", "SYUWA", "WNDN5"])
check("uses prelude: an array stand-in, an equated stand-in, the missing names added to the last line",
      l3[0] == "INTEGER ARRAY XSEMS" and "XSEMS" in m3 and
      l3[1] == "DISP 20; INTEGER D0; PSID; DISP 21; INTEGER D1; PSID; SYMBOL SYUWA=27; SYMBOL WNDN5=760"
      and d3["D2"][0] == "missing unused" and "no value" in d3["D2"][1] and len(l3) == len(SRC3))


LONG = ["INTEGER A%d" % i for i in range(3)] + ["  SUBR T"]
VL = {"M%02d" % i: i for i in range(8)}
lL, dL, _ = km.uses_prelude(LONG, VL, set(), {"M%02d" % i: {"equate": 1} for i in range(8)}, "default",
                            sorted(VL))
check("uses prelude: added declarations keep every line at most 120 characters, spread upward, none lost",
      max(len(x) for x in lL) <= 120 and sum(x.count("PSID") for x in lL) == 8 and len(lL) == len(LONG)
      and not any(dL[n][1] for n in VL))


# widths: only the last name of a chain takes the register's width, a chained store takes it too; MIN stores
SRC4 = ["INTEGER RTREF", "  SUBR T", "T: AD:=RTREF.ACTSE; AD:=MEMAD=:CMADR; MIN ZPREG; A:=X.S1", "  RBUS"]
T4 = toks(SRC4, {3: [("T", "name"), (":", "operator"), ("AD", "register"), (":=", "operator"), ("RTREF", "name"),
                     (".", "operator"), ("ACTSE", "name"), ("AD", "register"), (":=", "operator"), ("MEMAD", "name"),
                     ("=:", "operator"), ("CMADR", "name"), ("MIN", "word:operator"), ("ZPREG", "name"),
                     ("A", "register"), (":=", "operator"), ("X", "register"), (".", "operator"), ("S1", "name")]})
U4 = km.name_uses(SRC4, T4, ["RTREF", "ACTSE", "MEMAD", "CMADR", "ZPREG", "S1"], 3)
check("uses: the head of a chain loaded by AD is one word, the field at its end two",
      U4.get("RTREF") == {"read": 1} and U4.get("ACTSE") == {"field": 1, "words2": 1})
check("uses: AD:=A=:B gives both names two words", U4.get("MEMAD") == {"read": 1, "words2": 1}
      and U4.get("CMADR") == {"store": 1, "words2": 1})
check("uses: MIN NAME is a store, A:= does not widen X.S1", U4.get("ZPREG") == {"store": 1}
      and U4.get("S1") == {"field": 1})


# @ICR: a declaration goes on over the line end after a comma; a stand-in the unit declares itself is dropped
SRC5 = ["INTEGER LBA", "INTEGER RSC", "   @ICR;", "   SYMBOL RSC=2,   % COND", "          LBA=3;", "   @CR;",
        "  SUBR T", "T: A:=LBA", "  RBUS"]
T5 = toks(SRC5, {3: [("@ICR;", "command")], 4: [("SYMBOL", "word:type"), ("RSC", "name"), ("=", "operator"),
                                                ("2", "number"), (",", "operator")],
                 5: [("LBA", "name"), ("=", "operator"), ("3", "number")], 6: [("@CR;", "command")],
                 7: [("SUBR", "word:declaration"), ("T", "name")],
                 8: [("T", "name"), (":", "operator"), ("A", "register"), (":=", "operator"), ("LBA", "name")]})
check("declared: under @ICR a declaration goes on after a comma at the line end",
      km.unit_declared(SRC5, T5, 3) == {"RSC", "LBA", "T"})
l5, d5, _ = km.uses_prelude(SRC5, {}, set(), {"LBA": {"read": 1}}, "default", None, {"RSC", "LBA", "T"})
check("uses prelude: a stand-in the unit declares itself is left out",
      l5[0] == "" and l5[1] == "" and d5["LBA"][0] == "declared")


# a name the unit uses in a statement that nothing declares (add-prelude.py missed it) is missing too; a
# name only jumped to or called is not
SRC6 = ["INTEGER XREG", "  SUBR SEGADM", "SEGADM: IF X=FIXCRT GO XCSEGS; CALL SUB1", "  RBUS"]
T6 = toks(SRC6, {2: [("SUBR", "word:declaration"), ("SEGADM", "name")],
                 3: [("SEGADM", "name"), (":", "operator"), ("IF", "word:control"), ("X", "register"),
                     ("=", "operator"), ("FIXCRT", "name"), ("GO", "word:control"), ("XCSEGS", "name"),
                     ("CALL", "word:control"), ("SUB1", "name")]})
check("missing: a name read in a statement and declared nowhere, not a jump or call target",
      km.missing_names(SRC6, T6, ["XREG"], 2) == ["FIXCR"])


# mac -L writes six words a row (src/mac/src/mac_stmt.c asm_list_flush, AL_WORDS_PER_ROW): a )FILL of eight
# literals gives one row with "file:line" and the first six words, then a row with no "file:line", only the address
# of its first word and the words. The rows are written here in the same printf forms as mac's.
def lst_row(pos, addr, words, label="", text=""):
    return "%-16s %06o  %-*s %-*s %-*s %s" % (pos, addr, 41, " ".join("%06o" % w for w in words), 14, "", 8,
                                                label, text)


import subprocess  # noqa: E402
import tempfile  # noqa: E402

LST = ["%-16s %-7s %-*s %-14s %-8s %s" % ("source", "addr", 41, "emitted words (octal)", "ascii", "symbol",
                                          "statement"),
       "%-16s %-7s %-*s %-14s %-8s %s" % ("-" * 16, "------", 41, "-" * 41, "-" * 14, "-" * 8, "-" * 9),
       lst_row("u.mac:3", 0o100, [0o044402], "FOO", "LDA I (BAR"),
       lst_row("u.mac:4", 0o101, [0o146142], "", "EXIT"),
       lst_row("u.mac:5", 0o102, [1, 2, 3, 4, 5, 6], "", ")FILL"),
       "%-16s %06o  %-*s %s" % ("", 0o110, 41, "000007 000010", ""),
       lst_row("u.mac:6", 0o112, [], "", ")LINE")]
with tempfile.TemporaryDirectory() as td:
    p = os.path.join(td, "u.lst")
    with open(p, "w", encoding="latin-1", newline="\n") as f:
        f.write("\n".join(LST) + "\n")
    rows = km.parse_listing(p, continued=True)
    rows_old = km.parse_listing(p)
words_of = {}
for ml, addr, words, _sym in rows:
    for k, w in enumerate(words):
        words_of[addr + k] = (ml, w)
check("listing: the words after the sixth of a )FILL row are read, at their own address, for its MAC line",
      words_of.get(0o110) == (5, 7) and words_of.get(0o111) == (5, 8) and words_of.get(0o107) == (5, 6)
      and len(words_of) == 10)
check("listing: without continued the continuation row is skipped (the form disk-reverse.py reads on top)",
      len(rows_old) == len(rows) - 1 and all(a != 0o110 for _m, a, _w, _s in rows_old))


# kinds from the other units: a name the unit's own uses leave undecided (read, store, unused) takes the one
# kind its uses in the other units need, read only where those units do not declare it themselves
EV = km.corpus_kinds({"U1": {"FOO": {"field": 1}, "BAR": {"store": 1}, "BAZ": {"field": 1}, "CON": {"const": 1}},
                      "U2": {"FOO": {"read": 2}, "BAZ": {"const": 1}, "CON": {"read": 1}, "QUX": {"read": 1}}})
check("corpus kinds: a field in one unit makes a DISP variable, a store a variable, a constant a SYMBOL",
      EV.get("FOO") == "disp" and EV.get("BAR") == "store" and EV.get("CON") == "symbol")
check("corpus kinds: a field in one unit and a constant in another decide nothing, nor reads alone",
      "BAZ" not in EV and "QUX" not in EV)
PC = ["INTEGER READV", "INTEGER STORV", "INTEGER RONLY", "INTEGER KONST", "  SUBR FOO"]
VC = {"READV": 0o7, "STORV": 0o100, "RONLY": 0o4004, "KONST": 3}
lc, dc, mc = km.uses_prelude(PC, VC, set(), {"READV": {"read": 1}, "STORV": {"store": 1}, "RONLY": {"read": 1},
                                             "KONST": {"store": 1}}, "default", None, None,
                             {"READV": "disp", "STORV": "disp", "RONLY": "store", "KONST": "symbol"})
PB = ["INTEGER RONLY", "INTEGER RSMAL", "  SUBR FOO"]
lb, _db, mb = km.uses_prelude(PB, {"RONLY": 0o4004, "RSMAL": 0o177763}, set(),
                              {"RONLY": {"read": 1}, "RSMAL": {"read": 1}}, "default", None, None,
                              {"RONLY": "store", "RSMAL": "store"})
check("uses prelude with corpus kinds: read here, stored elsewhere, value beyond a B displacement -> a global; "
      "a value that fits -128..127 (5CPUSTOPPED, -15: MIN -15,B in U20) -> unchanged",
      lb[:2] == ["INTEGER RONLY", "SYMBOL RSMAL=177763"] and mb == {"RONLY"})
check("uses prelude with corpus kinds: read or stored here, a field elsewhere -> DISP; read here, stored "
      "elsewhere (value 4004) -> a global; stored here, a constant elsewhere -> unchanged",
      lc[:4] == ["DISP 7; INTEGER READV; PSID", "DISP 100; INTEGER STORV; PSID", "INTEGER RONLY",
                 "INTEGER KONST"]
      and mc == {"RONLY", "KONST"} and dc["READV"][0] == "read" and "other units" in dc["READV"][1])


# names our mac leaves undefined (a name used only in a "*" MAC line gets no stand-in) get the list's value,
# except a mark, a name in a library-mark condition line and a name with no single value
MT = "IRR ALEVB DT\n\"8ABC -XYZ\nLDA ABC\n\"\nJMP NOVAL\n"
check("mac defines: undefined names with one list value, not marks or names in a mark condition",
      km.mac_defines(["ALEVB", "XYZ", "ABC", "NOVAL", "8DEF"], {"ALEVB": 0o10, "XYZ": 1, "ABC": 2, "8DEF": 3}, MT,
                     {"8DEF"}) == ["-d", "ALEVB=10", "-d", "ABC=2"])
check("mac defines: a name used in a literal (NAME stays undefined when another literal has its value (our mac "
      "would share a pool cell with it, the image of 5XACT in U20 does not)",
      km.mac_defines(["S500S", "ALEVB"], {"S500S": 0o13552, "ALEVB": 0o10},
                     "LDX  (S500S\nLDA  (13552\nIRR ALEVB DT\n", set()) == ["-d", "ALEVB=10"]
      and km.mac_defines(["S500S"], {"S500S": 0o13552, "K": 0o13552}, "LDX  (S500S\nLDA  (K\n", set()) == []
      and km.mac_defines(["S500S"], {"S500S": 0o13552}, "K=13552\nLDX  (S500S\nLDA  (K\n", set()) == [])
check("mac defines: a literal name whose value no other literal has gets its value (JMP I (RET)",
      km.mac_defines(["RET"], {"RET": 0o10341}, "JMP    I     (RET\nLDA  (377\n", set()) == ["-d", "RET=10341"])
# A name the unit's MAC text defines itself as a label ("NAME=*") gets no value from the other lists put on
# top of it (K05 U26 XONRE=* with XONRE=043447 from SYMBOL-2-LIST: the label went to the value line and every
# routine of U26 lost its label)
check("mac defines: a name the MAC text defines as NAME=* gets no value from the other lists; a base-list "
      "value is given as before",
      km.mac_defines(["XONRE", "RET"], {"XONRE": 0o43447, "RET": 0o10341},
                     "JPL    I     (XONRE\n              XONRE=*\nJMP RET\n", set(), {"XONRE"}) == ["-d", "RET=10341"]
      and km.mac_defines(["ERR"], {"ERR": 0o44045}, "  ERR=*\nJMP ERR\n", set(), {"XONRE"}) == ["-d", "ERR=44045"])
# A name the equal-value rule refused, used ONLY as a literal "(NAME", is given its value AFTER the unit (AFTER
# list), not refused. Measured on the real MAC (fifteenth run): two literal names with the same value share one pool
# cell when both are defined before their use, and get one cell each when they are defined after it; the L07 image
# keeps XRTAC and RTACT (both 013552) in two cells of 5XACT's pool. A name also used outside a literal stays refused.
AFT = []
check("mac defines: literal-only names with an equal value go to AFTER, a name also used outside a literal stays "
      "refused",
      km.mac_defines(["XRTAC", "RTACT", "BOTH", "ALEVB"],
                     {"XRTAC": 0o13552, "RTACT": 0o13552, "BOTH": 0o13552, "ALEVB": 0o10},
                     "JPL    I     (XRTAC\nJPL    I     (RTACT\nLDA  (BOTH\nIRR BOTH DT\nIRR ALEVB DT\n", set(), (),
                     AFT) == ["-d", "ALEVB=10"]
      and AFT == ["-d", "XRTAC=13552", "-d", "RTACT=13552"])
check("mac defines: without an AFTER list the equal-value rule refuses as before",
      km.mac_defines(["XRTAC", "RTACT"], {"XRTAC": 0o13552, "RTACT": 0o13552},
                     "JPL    I     (XRTAC\nJPL    I     (RTACT\n", set()) == [])
check("literal-only names: every use is (NAME",
      km.literal_only_names("JPL    I     (XRTAC\nLDA (XRTAC\nLDA (BOTH\nIRR BOTH DT\n") == {"XRTAC"})
# The AFTER values go on new lines after the unit's last RBUS (so after its last )FILL); the lines before it keep
# their numbers. Several values share a "*" line, split by ";", each line under 128 characters.
UL = ["INTEGER A", "  SUBR F", "F: EXIT", "  RBUS", "", "  *\"-8N500"]
NL, AT = km.lines_after_unit(UL, ["-d", "XRTAC=13552", "-d", "RTACT=13552"])
check("after the unit: new lines after the last RBUS, the lines before it unchanged",
      NL == UL[:4] + ["*XRTAC=13552; RTACT=13552"] + UL[4:] and AT == 4)
MANY = []
for i in range(40):
    MANY += ["-d", "N%03d=1" % i]
NL2, _ = km.lines_after_unit(UL, MANY)
check("after the unit: no line of 128 characters or more, every value written once",
      all(len(x) < 128 for x in NL2) and sum(x.count("=1") for x in NL2) == 40 and len(NL2) > len(UL) + 1)
check("after the unit: nothing to put, nothing changed", km.lines_after_unit(UL, []) == (UL, None))

# The values mac_defines gives go into the prelude lines themselves, as MAC text "*NAME=octal" (npl copies a "*" line
# to the MAC text unchanged, and declares no NPL name: a SYMBOL NAME changed the NPL code where the unit uses the name,
# U27 T:=DRIVE was LDT (DRIVE with mac -d and SAT 177777 with SYMBOL DRIVE). A reader of prelude-<v>.json then
# compiles the same words without the mac -d options (J06 BDOUT "*PION; POF; EXIT": with the prelude file alone *PION
# was 000000). "*" takes the rest of the line, so each line gets one "*" part at its end; the line count is kept.
# A line stays below 128 characters: npl (as the real NPL-1896D, npl.c "a line of 128 or more") reads a longer
# line's leftover as more text (M06 J09: three ERROR IN ELEMENT at column 128 when the lines were let grow).
# A value that fits on no line is returned, and stays a mac -d option.
check("prelude defines: each mac -d value becomes MAC text *NAME=octal at the end of a prelude line",
      km.prelude_with_defines(["INTEGER A", "", "SYMBOL B=5"], ["-d", "PION=150412", "-d", "STZTX=143305"])
      == (["INTEGER A; *PION=150412", "*STZTX=143305", "SYMBOL B=5"], []))
check("prelude defines: more values than lines share the line's * part",
      km.prelude_with_defines(["", ""], ["-d", "A=1", "-d", "B=2", "-d", "C=3"])
      == (["*A=1; C=3", "*B=2"], []))
check("prelude defines: none given, the prelude as it was",
      km.prelude_with_defines(["INTEGER A"], []) == (["INTEGER A"], []))
check("prelude defines: no line grows to 128 characters; what fits nowhere is left for mac -d",
      km.prelude_with_defines(["X" * 110, "Y" * 120], ["-d", "AB=12", "-d", "CD=1234", "-d", "EF=1"])
      == (["X" * 110 + "; *AB=12; CD=1234", "Y" * 120 + "; *EF=1"], [])
      and km.prelude_with_defines(["X" * 120], ["-d", "LONGN=123456", "-d", "E=1"])
      == (["X" * 120 + "; *E=1"], ["-d", "LONGN=123456"]))

# GO to a name outside the unit: declared as an entry with no body (measured QK07..QK11: JMP I (NAME)
PE = ["INTEGER RET", "INTEGER RETST", "INTEGER LOCAL", "INTEGER NOVAL"]
le, de, _ = km.uses_prelude(PE, {"RET": 0o10341, "LOCAL": 5}, set(),
                            {"RET": {"go": 2}, "RETST": {"go": 1}, "LOCAL": {"read": 1}, "NOVAL": {"go": 1}},
                            "default", None, None, None, None, {"RETST"})
check("uses prelude: a GO-only stand-in that is an entry elsewhere or has a list value -> SUBR NAME; RBUS; "
      "one with neither keeps no declaration",
      le == ["SUBR RET; RBUS", "SUBR RETST; RBUS", "SYMBOL LOCAL=5", ""] and de["RET"][0] == "entry")
le0, _, _ = km.uses_prelude(PE, {"RET": 0o10341}, set(), {"RET": {"go": 2}}, "default")
check("uses prelude: with entries off (no --corpus) a GO-only stand-in has no declaration, as before", le0[0] == "")
SRCE = ["SUBR A1, B2; INTEGER V", "SUBR C3", "A1: GO X"]
TE = toks(SRCE, {1: [("SUBR", "word:declaration"), ("A1", "name"), (",", "operator"), ("B2", "name"),
                     ("INTEGER", "word:type"), ("V", "name")],
                 2: [("SUBR", "word:declaration"), ("C3", "name")],
                 3: [("A1", "name"), (":", "operator"), ("GO", "word:control"), ("X", "name")]})
check("subr entries: the names after SUBR to the end of the statement",
      km.subr_entries(SRCE, TE, 1) == {"A1", "B2", "C3"})

# a name stored to through a quote must be a POINTER (measured on NPL-1896D, probes QK01..QK06): the
# quote after =:, after MIN, or at the end of a chain stored to; a read through a quote is not a store
SRCQ = ["INTEGER LRSA", "INTEGER RSRET",
        'A:=L+1=:X."LRSA"; T:=X."LRSA"=:L', 'A:=L=:"RSRET"; MIN "RSRET"; "OTHER"=:D; GO LRSA']
TQ = toks(SRCQ, {3: [("A", "register"), (":=", "operator"), ("L", "register"), ("+", "operator"),
                     ("1", "number"), ("=:", "operator"), ("X", "register"), (".", "operator"),
                     ('"LRSA"', "quote"), ("T", "register"), (":=", "operator"), ("X", "register"),
                     (".", "operator"), ('"LRSA"', "quote"), ("=:", "operator"), ("L", "register")],
                 4: [("A", "register"), (":=", "operator"), ("L", "register"), ("=:", "operator"),
                     ('"RSRET"', "quote"), ("MIN", "word:operator"), ('"RSRET"', "quote"),
                     ('"OTHER"', "quote"), ("=:", "operator"), ("D", "register"), ("GO", "word:control"),
                     ("LRSA", "name")]})
QS = km.quote_stores(SRCQ, TQ, 3)
check("quote stores: =:X.\"N\", =:\"N\" and MIN \"N\" are stores; T:=X.\"N\" and \"N\"=:D are not",
      QS == {"LRSA": 1, "RSRET": 2})
check("quoted pointers: stored here or in another unit, not declared, value -128..127",
      km.quoted_pointers(QS, {"RSRET"}, {"FAR1", "BIG"}, {"LRSA": 0o21, "RSRET": 0o57, "FAR1": 0o177760,
                                                           "BIG": 0o4004}) == ["FAR1", "LRSA"])
lq, dq, _ = km.uses_prelude(SRCQ, {"LRSA": 0o21, "RSRET": 0o57}, set(), {"LRSA": {"go": 1}, "RSRET": {"read": 1}},
                            "default", None, None, None, ["LRSA", "RSRET"])
check("uses prelude: a quoted pointer whose plain uses are only GO -> DISP INTEGER POINTER; one also read plainly "
      "keeps its own kind (a plain read of a pointer goes through it)",
      lq[:2] == ["DISP 21; INTEGER POINTER LRSA; PSID", "SYMBOL RSRET=57"] and dq["LRSA"][0] == "quoted pointer")

# a stand-in that names a MAC instruction or register word and has no use in the NPL text: add-prelude.py took it
# from a MAC line after a label ("REDOM: *PON"), the real source does not declare it. Measured on NPL-1896D and
# the real MAC (ND-100 oracle, 2026-12-20): "INTEGER PON" then "*PON" is "PON=*;0" and "PON" in MAC text, and
# the real MAC answers ILL. MNEMONIC PON; with no declaration "*PON" is the word 150410. So the line is left out.
PM = ["INTEGER PON", "INTEGER IOF", "INTEGER ONE", "INTEGER ALEVB", "INTEGER WAIT"]
lm, dm, mm = km.uses_prelude(PM, {"ONE": 0o1, "ALEVB": 0o10}, set(), {"WAIT": {"read": 1}}, "default",
                             macwords={"PON", "IOF", "ONE", "WAIT"})
check("uses prelude: a MAC word with no use in the NPL text gets no stand-in; one used in the NPL text, "
      "or a name that is not a MAC word, keeps its kind",
      lm == ["", "", "", "SYMBOL ALEVB=10", "INTEGER WAIT"] and dm["PON"][0] == "mac word" and not mm)
lm0, _, _ = km.uses_prelude(PM, {"ONE": 0o1, "ALEVB": 0o10}, set(), {}, "default")
check("uses prelude: with no MAC word list the stand-ins stay as before", lm0[0] == "INTEGER PON")
check("mac words: the permanent symbols of mac --grammar",
      km.parse_mac_words('{"permanentSymbols": [{"text": "PON", "value": "150410", "class": "plain"}, '
                         '{"text": "LDA", "value": "044000", "class": "mri"}]}') == {"PON", "LDA"})

# The version J listings (NDInsight SINTRAN/NPL-SOURCE-2/NPL) put a quote in front of the address column on the line
# after a MAC line with a quote in it ('"072733   *98END=*', 12-EX-MRES-SINA.NPL line 40); NPL-CLEAN, which the J units
# are made from, kept that quote as text (' *98END=*' became '" *98END=*'), and our npl then never sees the MAC
# line 98END=*. A quote with no address after it is source text and stays ('"8STRN -CXCPU' in a macro body).
LQ = ['072706   RBUS', '072731   *"-8XMSG', '"072731   ', '"072733   *98END=*', '"8STRN -CXCPU', '"072733']
check("listing quotes: a quote in front of a six-digit address column is a listing mark, not source",
      km.listing_quote_lines(LQ) == {3, 4, 6})
UQ = ["INTEGER 98END", " RBUS", ' *"-8XMSG', '"', '" *98END=*', '"8STRN -CXCPU', '"']
check("listing quotes: the quote is taken off the unit lines that map to such a listing line, nothing else",
      km.strip_listing_quotes(UQ, {2: 1, 3: 2, 4: 3, 5: 4, 6: 5, 7: 6}, {3, 4, 6})
      == ["INTEGER 98END", " RBUS", ' *"-8XMSG', '', ' *98END=*', '"8STRN -CXCPU', ''])
# Two lines carry two or three quotes ('""065352' in 09-CDR2.NPL, '"""131435' in 24-SYMBOLIC-DEBUGGER.NPL); the
# carving session measured that every such mark follows a *" library-mark line or a command line, never meaning
# the line is skipped (24 line 2407 '"131235 INTEGER ARRAY X2S01(200)': the next address is 131435, so it was
# assembled). All leading quotes of such a line are listing marks.
check("listing quotes: two or three quotes in front of the address column are all listing marks",
      km.listing_quote_lines(['""065352   *X=1', '"""131435   Y']) == {1, 2}
      and km.strip_listing_quotes(['"" *X=1', '""" Y'], {1: 1, 2: 2}, {1, 2}) == [' *X=1', ' Y'])
# NPL-CLEAN left the address column on exactly those two lines ('""065352' is J09 line 69, '"""131435' J24 line
# 2803, both blank lines): the address goes with the quotes, or our npl reads 065352 as NPL text.
check("listing quotes: an address column NPL-CLEAN left after two or three quotes goes too",
      km.strip_listing_quotes(['""065352', '"""131435'], {1: 1, 2: 2}, {1, 2}) == ['', ''])

# The listings never print the "@" that ends an @MAC block. Measured over the 25 J listings and the 45 s3vs-4
# listings (09-CDR2, 13-MRES-SINI, 24-SYMBOLIC-DEBUGGER; MP-P2-2, PH-P2-MEMTOF ...): a block with lines in it
# ends with a ")9SLPL" line (column 0, or after the address and two blanks, the MAC-text form), and the line after
# it is NPL text again (address and three blanks). A block whose first printed line is already NPL text is empty
# (09-CDR2 line 64, RP-P2-MSYSU lines 712 and 754: the code after it has addresses, so it was compiled as NPL).
ML = ['065352   @MAC', '""065352   ', '', '065352   *"8MT1',                      # 1-4: empty block
      '112736   %', '112736   @MAC', '', ')9SCLC', '112736  PTABL=*', '113004         JMP I (TRTPU',
      '113007  )9RCLC', ')9SLPL', '113007   *"',                                     # 5-13: ends at line 12
      '036335   @MAC', '', '036335  "SLP1;   SLD1', '036364  )9RCLC', '036364  )9SLPL', '036364   %==',  # 14-19
      '134317   @MAC', '134317', '134317   % LOCAL ROUTINE',                         # 20-22: empty (bare line)
      '117613   *)9SLPL', '131435   @MAC', '', ')9SCLC', '131435  X=1']             # 23-27: no end printed
ME = km.mac_block_ends(ML)
check("@MAC ends: empty block after the @MAC line, else at the )9SLPL line; a block with no )9SLPL has none",
      [(b["start"], b["end"]) for b in ME] == [(1, 1), (6, 12), (14, 18), (20, 20), (24, None)])
check("@MAC ends: a '*)9SLPL' NPL line (three blanks) is not a block end", ME[4]["end"] is None)
MU = [" @MAC", "", "", ' *"8MT1', " @MAC", ")9SCLC", "X=1", ")9SLPL", ' *"']
NEW, ADDED = km.add_mac_ends(MU, {1: 1, 2: 2, 3: 3, 4: 4, 5: 6, 6: 8, 7: 9, 8: 12, 9: 13},
                             [{"start": 1, "end": 1}, {"start": 6, "end": 12}])
check("@MAC ends: an '@' line goes after the unit line of each end, and the unit lines are named",
      NEW == [" @MAC", "@", "", "", ' *"8MT1', " @MAC", ")9SCLC", "X=1", ")9SLPL", "@", ' *"'] and ADDED == [1, 8])
check("@MAC ends: compiled line numbers map back to unit lines, the added lines to none",
      km.work_to_unit_lines(11, [1, 8]) == {1: 1, 3: 2, 4: 3, 5: 4, 6: 5, 7: 6, 8: 7, 9: 8, 11: 9})
# A unit that is the listing itself (s3vs-4 NPL-SOURCE/NPL, what all_units.py compiles): the "@" goes in after the
# ")9SLPL" line. Real lines, IP-P2-1.NPL (U06) 1643-1647: the block opened at line 806 ends at 1645 ")9SLPL", and
# 1646 is NPL text (address, three blanks). A block with no end printed stays open and is named.
UL = ['050135   SUBR ND852', '050135   @MAC', '050135  )9RCLC', ')9SLPL', '050135   RBUS', '050135   *"',
      '131435   @MAC', ')9SCLC']
UNEW, UADDED, UOPEN = km.listing_mac_ends(UL)
check("@MAC ends in a listing unit: '@' after the )9SLPL line, before the NPL line; an open block is named",
      UNEW == UL[:4] + ["@"] + UL[4:] and UADDED == [4] and UOPEN == [7])

# @LIB names the build took (listing_lib_names): a plain "@LIB N" region whose listing address goes on proves N true,
# a "@LIB N-," region whose address goes on proves it false; both seen proves nothing; a name met in the unit's code
# is left to the compiler. Real shapes: MP-P2-2.NPL (U15) "@LIB OLD" with no @ELIB, addresses 070624 -> 070636;
# RP-P2-MON-ADP.NPL (U36) "@LIB CXCPU" 123541 -> 123544 and "@LIB CXCPU-," 123544 -> 123545.
LL = ['070613   MPRINT: *IOF', '070624   @LIB OLD', '070624          CALL CSBUWINDOW', '070636   @LIB OLD',
      '070636   OUT:   -1=:TMR', '123541   @LIB CXCPU', '123541               *IOF', '123544   @ELIB',
      '123544   @LIB CXCPU-,', '123544               GO RETXIT', '123545   @LIB SEEN', '123545   X:=1',
      '123546   @ELIB', '123546   CALL SEEN  % OLD IN A COMMENT', '123547   @LIB EMPTY', '123547   % NOTHING',
      '123547   @ELIB', '123547   @LIB NOT-,', '123547   @ELIB', '123550   @DEV 1']
LT, LWHY = km.listing_lib_names(LL)
check("listing_lib_names: OLD true; CXCPU both ways, SEEN met in the code, EMPTY and NOT no words: not defined",
      LT == ["OLD"] and LWHY["CXCPU"].startswith("both") and LWHY["SEEN"].startswith("met")
      and LWHY["EMPTY"].startswith("no words") and LWHY["NOT"].startswith("no words"))

# MAC library-mark lines the build took (listing_mark_names): a *"EXPR line after which the listing address goes on
# (to the next *" line) shows EXPR was true; an EXPR of AND terms only then gives every term: NAME a mark, -NAME not a
# mark. No words proves nothing (an empty region); a "+" term proves no single name; a name given both ways proves
# nothing. Real shape: 5P-P2-MON60.NPL (U02) *"8N500 8F5UD -8MTRA at 026250, the next mark line at 026304
MKL = ['026000   *"8N500', '026000          INTEGER A', '026250   *"8N500 8F5UD -8MTRA', '026250   A:=L=:5FUDLREG',
       '026304   *"8N500+8SIBA', '026310   *"CC -DD', '026311   *"DD', '026312   *"QQ-RR', '026313   *"RR',
       '026314   *"EE', '026314   *"', '026320   *"8N500; 60  ;"', '026321   *"']
MON, MOFF, MWHY = km.listing_mark_names(MKL)
check("listing_mark_names: 8N500 8F5UD CC QQ marks, 8MTRA not; a + region and an empty region prove nothing; DD and "
      "RR given both ways prove nothing",
      MON == ["8N500", "8F5UD", "CC", "QQ"] and MOFF == ["8MTRA"] and MWHY["DD"].startswith("both")
      and MWHY["RR"].startswith("both") and MWHY["8SIBA"].startswith("only")
      and MWHY["EE"].startswith("no words") and "60" not in MWHY)
check("unit_marks: the version's marks with the listing's proved ones put right, file order kept",
      km.unit_marks(["8N500", "8MTRA", "8F5UD"], ["8N500", "NEW"], ["8MTRA"]) == ["8N500", "8F5UD", "NEW"])

# The evidence from every unit for mode uses --corpus (corpus_of): unit_uses results in, the corpus kinds of the
# names each unit does not declare (corpus_kinds), and the quote-stored names and SUBR entries of all units joined.
# prelude_entry: what prelude-<v>.json holds for a compiled unit (its prelude lines and the first part of each kind).
CU = {"U1": (["A"], [], {}, {}, {"A": {"store": 1}}, {"Q1": 1}, {"E1"}),
      "U2": (["A"], [], {}, {}, {"A": {"field": 1}}, {"Q2": 1}, {"E2"})}
CK, CQ, CE = km.corpus_of(CU.values())
check("corpus_of: corpus kinds over all units, quote stores and entries joined",
      CK == km.corpus_kinds({k: v[4] for k, v in CU.items()}) and CQ == {"Q1", "Q2"} and CE == {"E1", "E2"})
check("prelude_entry: prelude lines and the kind of each decided name",
      km.prelude_entry({"prelude": ["INTEGER A"], "decided": {"A": ("store", "why")}})
      == {"lines": ["INTEGER A"], "kinds": {"A": "store"}})

# A MAC line "EXPR/" sets the location counter. When EXPR names a stand-in that has no value (our npl wrote it as
# NAME=*;0, a word of the unit itself), the words after it are assembled over words already there, and the image
# holds the later word at each such address. Those addresses are named, with the line and the name.
MT = ["98END=*;0", "1;2;3;4", "98END/", "7;6", "*-1/", "5", "Q=*", "OK/"]
ROWS = [(1, 0, [0], "98END"), (2, 1, [1, 2, 3, 4], ""), (3, 5, [], ""), (4, 0, [7, 6], ""), (5, 2, [], ""),
        (6, 1, [5], ""), (7, 2, [], "Q"), (8, 2, [], "")]
OW = km.standin_overwrites(ROWS, MT, {"98END"})
check("stand-in overwrites: the addresses written again after 'NAME/' with a stand-in that has no value",
      sorted(OW) == [0, 1] and OW[0] == (3, "98END/", ["98END"]))
check("stand-in overwrites: a '*-1/' rewrite (the sources do that on purpose) is not one",
      km.standin_overwrites([(1, 0, [1, 2], ""), (2, 2, [], ""), (3, 1, [5], "")], ["1;2", "*-1/", "5"],
                            {"98END"}) == {})

# The RT-loader area file (MACM-AREA:DATA blocks 64-127, NDInsight EXTRACTING-RESIDENT-CODE.md) holds two things
# (release manual ND-860230-6 section 8.1): disk block 100B, the error messages loaded at 30000B, and from disk block
# 137B, 41B pages, the RT-loader loaded at 30000B. The image is the RT-loader alone: file page 37B (block 137B - 100B)
# onwards, 41B pages, base 030000. Its key does not start with "resident " (that is the common code under it).
with tempfile.TemporaryDirectory() as td:
    os.makedirs(os.path.join(td, "segments"))
    os.makedirs(os.path.join(td, "resident"))
    rt = bytearray(64 * 2048)
    rt[0:2] = b"\x00\x01"                     # file page 0: the error messages copy
    rt[0o37 * 2048:0o37 * 2048 + 2] = b"\x12\x34"   # file page 37B: the RT-loader's first word
    rt[(0o37 + 0o41) * 2048 - 2:(0o37 + 0o41) * 2048] = b"\x56\x78"  # its last word
    open(os.path.join(td, "resident", "MACM-AREA-DATA_rtloader.bin"), "wb").write(bytes(rt))
    open(os.path.join(td, "resident", "SINTRAN-DATA_commoncode.bin"), "wb").write(bytes(4))
    RI = km.load_images(td)
rl = RI.get("rtloader MACM-AREA-DATA_rtloader")
check("load images: the RT-loader area is file pages 37B.. (disk block 137B), 41B pages, at 030000",
      rl is not None and rl.base == 0o30000 and len(rl.words) == 0o41 * 1024 and rl.get(0o30000) == 0x1234
      and rl.get(0o30000 + 0o41 * 1024 - 1) == 0x5678)
check("load images: the RT-loader is not keyed as resident common code; the common code keeps its key",
      [k for k in RI if k.startswith("resident ")] == ["resident SINTRAN-DATA_commoncode"])

# The declaration of an outside name from one image word (image_kind): the image instruction has the same operation
# as ours but another address mode, and the image itself confirms the value. Words from XC-P2-1 (U43) on L07
# (docs/measurements/nd-source-pilot2-2026-12-26/xc-p2-1-edits.txt); encodings from our mac (STZ 1 = 000001,
# LDA ,B 1 = 044401, LDA I 1 = 045001, LDA ,X 1 = 046001, JMP 1 = 124001, JPL 1 = 134001).
NOCELL = lambda a: None
check("image kind: STZ I *+105 ours, STZ -20,B in the image, value 177760 -> a DISP field",
      km.image_kind(0o001105, 0o000760, 0o26127, 0o177760, NOCELL) == "disp")
check("image kind: a B-relative image word whose displacement is not the value's low 8 bits decides nothing",
      km.image_kind(0o001105, 0o000760, 0o26127, 0o177761, NOCELL) is None)
CELLS = {0o26330 + 0o112: 0o4241, 0o26463 + 5: 0o33542}
check("image kind: LDA *+112 ours, LDA I *+112 in the image, the cell holds the value -> a global variable",
      km.image_kind(0o044112, 0o045112, 0o26330, 0o4241, CELLS.get) == "global")
check("image kind: the same, but the image cell does not hold the value -> nothing",
      km.image_kind(0o044112, 0o045112, 0o26330, 0o4242, CELLS.get) is None)
check("image kind: JMP *+n ours, JMP I *+5 in the image, the cell holds the value -> an entry (SUBR NAME; RBUS)",
      km.image_kind(0o124012, 0o125005, 0o26463, 0o33542, CELLS.get) == "entry")
check("image kind: JPL I *+n ours, JPL I 13,B in the image, value 13 -> a DISP pointer",
      km.image_kind(0o135026, 0o135413, 0o27111, 0o13, NOCELL) == "pointer")
check("image kind: the same address mode with another displacement (the code moved) decides nothing",
      km.image_kind(0o050055, 0o050054, 0o26160, 0o430, NOCELL) is None)
check("image kind: another operation decides nothing",
      km.image_kind(0o044760, 0o000760, 0o26127, 0o177760, NOCELL) is None)
check("image kind: a word that is not a memory reference instruction (SAA 24 = 170424) decides nothing",
      km.image_kind(0o170424, 0o170425, 0o26127, 0o25, NOCELL) is None)
check("image kind: an X-relative image word decides nothing (the name is not the whole address)",
      km.image_kind(0o044401, 0o046001, 0o26127, 0o1, NOCELL) is None)
check("image declaration: the text for each kind, LDD/STD give DOUBLE",
      km.image_decl("disp", "NCBRK", 0o177760, 0o000760) == "DISP 177760; INTEGER NCBRK; PSID"
      and km.image_decl("pointer", "DODMA", 0o13, 0o135413) == "DISP 13; INTEGER POINTER DODMA; PSID"
      and km.image_decl("entry", "WT10", 0o33542, 0o125005) == "SUBR WT10; RBUS"
      and km.image_decl("global", "CURMA", 0o4241, 0o045112) == "INTEGER CURMA"
      and km.image_decl("disp", "DW", 0o5, 0o024405) == "DISP 5; DOUBLE DW; PSID")
# width_kind through a cell: our LDA I (NAME (an INTEGER global) where the image has LDD I through a cell holding the
# value, the same mode. L07 U20 (MP-P2-N500 line 776, "5HISTART; A=:CAAT") at 135314: ours 045037, image 025037, the
# cell 135353 holds 110062 (5HIST in SYMBOL-2-LIST); ND's build listing has 5HIST as a two-word MAC cell
# ("5HIST, 0;0", s3vs-4.symb line 10510). The real NPL writes LDD I (CD for a global DOUBLE CD (probe EDA400B).
WCELL = {0o135353: 0o110062}.get
check("width kind: LDA I (NAME ours, LDD I in the image through a cell holding the value -> a global, DOUBLE",
      km.width_kind(0o045037, 0o025037, 0o110062, 0o135314, WCELL) == "global"
      and km.image_decl("global", "5HIST", 0o110062, 0o025037) == "DOUBLE 5HIST")
check("width kind: the same words, the cell does not hold the value, or no cell reader given -> nothing",
      km.width_kind(0o045037, 0o025037, 0o110063, 0o135314, WCELL) is None
      and km.width_kind(0o045037, 0o025037, 0o110062) is None)
IKW, _ICW, _IWW = km.image_kinds([(1, 0o135314, [0o045037], "")], ["LDA    I     (5HIST"], {"5HIST"},
                                 {"5HIST": 0o110062}, {0o135314: 0o025037, 0o135353: 0o110062}.get)
check("image kinds: 5HIST read through its LDD I cell is a global", IKW.get("5HIST") == "global")
# image_kinds: every listed instruction whose MAC operand names exactly one outside name
IROWS = [(1, 0o26127, [0o001105], ""), (2, 0o26140, [0o001074], ""), (3, 0o26330, [0o044112], ""),
         (4, 0o26400, [0o044112], ""), (5, 0o26500, [0o001105], "")]
IMAC = ["STZ I (NCBRK", "STZ I (NCBRK", "LDA (CURMA", "LDA (AB+CD", "STZ I (QQ"]
IIMG = {0o26127: 0o000760, 0o26140: 0o000760, 0o26330: 0o045112, 0o26442: 0o4241, 0o26400: 0o045112,
        0o26500: 0o000760}
IK, ICONF, _IW = km.image_kinds(IROWS, IMAC, {"NCBRK", "CURMA", "AB", "CD", "QQ"},
                           {"NCBRK": 0o177760, "CURMA": 0o4241, "AB": 1, "CD": 2, "QQ": 0o177760}, IIMG.get)
check("image kinds: one kind a name from its words; two names in one operand decide nothing",
      IK.get("NCBRK") == "disp" and IK.get("CURMA") == "global" and "AB" not in IK and "CD" not in IK)
IK2, ICONF2, _IW2 = km.image_kinds([(1, 0o26500, [0o000105], ""), (2, 0o26600, [0o000105], "")], ["STZ (QQ"] * 2,
                             {"QQ"}, {"QQ": 0o177760}, {0o26500: 0o001001, 0o26501: 0o177760, 0o26600: 0o000760}.get)
check("image kinds: a name whose words give two kinds is left out and reported", "QQ" not in IK2 and "QQ" in ICONF2)
# the operation and address mode of ours from the MAC text: "JMP WT10" with WT10 a SYMBOL 33542 does not fit the
# 8-bit displacement, so our word is 124000 + 33542 = 157542 (not a JMP word); the image JMP I *+5 still decides
IK3, _C3, IW3 = km.image_kinds([(1, 0o26463, [0o157542], "")], ["JMP           WT10"], {"WT10"}, {"WT10": 0o33542},
                               {0o26463: 0o125005, 0o26470: 0o33542}.get)
check("image kinds: the operation and mode of ours come from the MAC text (JMP WT10, word 157542) -> an entry",
      IK3.get("WT10") == "entry" and IW3.get("WT10") == 0o125005)
# a SYMBOL is written as its value: "LDA (4241"; the name is the one outside name of the NPL line with that value
LN = {1: {"CURMA", "X1"}, 2: {"CURMA", "C2"}}
IK4, _C4, _W4 = km.image_kinds([(1, 0o26330, [0o044112], "")], ["LDA          (4241"], {"CURMA", "X1"},
                               {"CURMA": 0o4241, "X1": 7}, {0o26330: 0o045112, 0o26442: 0o4241}.get, LN)
check("image kinds: a literal operand is the outside name of its NPL line with that value -> a global variable",
      IK4.get("CURMA") == "global")
IK5, _C5, _W5 = km.image_kinds([(2, 0o26330, [0o044112], "")], ["", "LDA          (4241"], {"CURMA", "C2"},
                               {"CURMA": 0o4241, "C2": 0o4241}, {0o26330: 0o045112, 0o26442: 0o4241}.get, LN)
check("image kinds: two outside names of the line with the literal's value decide nothing", IK5 == {})
# apply_decls: the declaration of a name in the prelude lines replaced, or added when no line declares it
PL = ["SYMBOL 58BIT=5; *DODMA=13", "INTEGER NCBRK", "DISP 4; INTEGER PS; PSID; SUBR WT10; RBUS", "SYMBOL WT11=1", ""]
NPL_, NOT = km.apply_decls(PL, {"DODMA": "DISP 13; INTEGER POINTER DODMA; PSID", "NCBRK": "DISP 177760; INTEGER NCBRK; PSID",
                                "PS": "INTEGER PS", "WT10": "INTEGER WT10", "NEW": "SUBR NEW; RBUS"})
check("apply decls: a MAC value part, a whole line, a DISP triple and a SUBR pair replaced; a new name added",
      NPL_[0] == "SYMBOL 58BIT=5; DISP 13; INTEGER POINTER DODMA; PSID"
      and NPL_[1] == "DISP 177760; INTEGER NCBRK; PSID" and NPL_[2] == "INTEGER PS; INTEGER WT10"
      and NPL_[3] == "SYMBOL WT11=1" and "SUBR NEW; RBUS" in NPL_[4] and NOT == [])

# the six kind rules at a refused statement (README "General rules" of nd-source-errors-2026-12-26): the source form
# of the name at the statement our npl refused, and the image words where that statement's code sits
check("refused form: quoted after a period, quoted store target, unquoted after a period, store, bit, add, call",
      km.refused_form('IF X."TRNSF" = "SMAGT" THEN', "TRNSF") == "quoted_field"
      and km.refused_form('FI; "CINDADDR"+2=:"CINDADDR"', "CINDA") == "quoted_store"
      and km.refused_form("IF X.NHDLC=0 AND X.SYNHDLC=0 GO FAR NXHDLC", "NHDLC") == "field"
      and km.refused_form("RBSIR=:SCNIH", "SCNIH") == "store"
      and km.refused_form("5TSTATUS BONE 5RWRAP =: 5TSTATUS", "5RWRA") == "bit"
      and km.refused_form("X:=CSAVX+TBLVERSATEC", "TBLVE") == "add"
      and km.refused_form("CALL TRNSF; GO ERROR", "TRNSF") == "call"
      and km.refused_form("A:=B", "TRNSF") is None)
W = lambda *ws: [(0o1000 + i, w) for i, w in enumerate(ws)]
check("refused kind: each form confirmed by an image word with the value's displacement (or bit number)",
      km.refused_kind("quoted_field", 0o177766, W(0o046366, 0o050035), NOCELL) == ("pointer", 0o046366)
      and km.refused_kind("quoted_store", 0o13, W(0o044600, 0o004413), NOCELL) == ("pointer", 0o004413)
      and km.refused_kind("field", 0o2, W(0o174200, 0o046002), NOCELL) == ("disp", 0o046002)
      and km.refused_kind("store", 0o177701, W(0o024252, 0o020701, 0o124056), NOCELL) == ("disp", 0o020701)
      and km.refused_kind("bit", 0o17, W(0o045115, 0o174375), NOCELL) == ("symbol", 0o174375)
      and km.refused_kind("add", 0o7, W(0o173407), NOCELL) == ("symbol", 0o173407)
      and km.refused_kind("call", 0o177766, W(0o135766), NOCELL) == ("pointer", 0o135766))
check("refused kind: no image word with the value decides nothing",
      km.refused_kind("field", 0o3, W(0o046002), NOCELL) is None
      and km.refused_kind("bit", 0o16, W(0o174375), NOCELL) is None
      and km.refused_kind("quoted_field", 0o177766, W(0o044366), NOCELL) is None
      and km.refused_kind("call", 0o177766, W(0o134366), NOCELL) is None)
check("image decl: a DISP value outside -128..127 gives no declaration (the real NPL refuses it: ILL. DISP)",
      km.image_decl("pointer", "CINDA", 0o170343, 0o004743) is None
      and km.image_decl("disp", "Q", 0o177577, 0o000777) is None
      and km.image_decl("disp", "Q", 0o177600, 0o000600) == "DISP 177600; INTEGER Q; PSID"
      and km.image_decl("symbol", "RW", 0o17, 0o174375) == "SYMBOL RW=17")
RSRC = ["X.SUSDP=:SCCDP; X.SUSBC=:SCCBC", "A:=L=:\"CLINK\"", "XIOBUTAB=:\"CINDADDR\"", "X:=CSAVX+TBLVERSATEC"]
RPL = ["DISP 177723; DOUBLE SCCDP; PSID; DISP 7; INTEGER SUSDP; PSID", "INTEGER E1700; *CLINK=13", "INTEGER CINDA", "INTEGER TBLVE"]
RV = {"SCCDP": 0o177723, "SUSDP": 0o7, "SUSBC": 0o11, "SCCBC": 0o177725, "CLINK": 0o13, "CINDA": 0o170343,
      "TBLVE": 0o7, "CSAVX": 0o170376}
RREC = [{"line": 1, "classic": "ERROR, ILL. OPERATION  -SCCDP-", "element": "SCCDP"},
        {"line": 2, "classic": "ERROR, ILL. OPERATION  -CLINK-", "element": "CLINK"},
        {"line": 3, "classic": "ERROR, ILL. OPERATION  -CINDA-", "element": "CINDA"},
        {"line": 4, "classic": "ERROR, ILL. OPERATION  -TBLVE-", "element": "TBLVE"}]
RAT = {1: W(0o026007, 0o020723, 0o026011), 2: W(0o146145, 0o004413), 3: W(0o044600, 0o004743), 4: W(0o173407)}
RD, RC = km.refused_decls(RREC, RSRC, RPL, RV, lambda r: (RAT.get(r["line"]), NOCELL))
check("refused decls: the other operand of another width (SUSDP), a MAC-only name (rule 5), DISP range kept, SYMBOL",
      RD == {"SUSDP": "DISP 7; DOUBLE SUSDP; PSID", "CLINK": "DISP 13; INTEGER POINTER CLINK; PSID",
             "TBLVE": "SYMBOL TBLVE=7"} and RC == {})
RPL2, _NR = km.apply_decls(RPL, RD)
check("refused decls into the prelude: the MAC-only part replaced by the NPL declaration",
      RPL2[1] == "INTEGER E1700; DISP 13; INTEGER POINTER CLINK; PSID" and RPL2[3] == "SYMBOL TBLVE=7")
LONG = ["INTEGER " + ", ".join("N%03d" % i for i in range(14)) + "; INTEGER QQ; INTEGER Z1", "INTEGER Z2"]
LPL, LNR = km.apply_decls(LONG, {"QQ": "DISP 177760; DOUBLE POINTER QQ; PSID; INTEGER LONGNAME"})
check("apply decls: a replaced line longer than %d characters is split at a ';' (NPL takes a declaration over two "
      "lines, probe EA04)" % km.PRELUDE_LINE_MAX,
      len(LONG[0]) <= km.PRELUDE_LINE_MAX and max(len(x) for x in LPL) <= km.PRELUDE_LINE_MAX and LNR == []
      and sum(x.count("PSID") for x in LPL) == 1
      and [p.strip() for x in LPL for p in x.split(";") if p.strip()] ==
      [p.strip() for x in [LONG[0].replace("INTEGER QQ", "DISP 177760; DOUBLE POINTER QQ; PSID; INTEGER LONGNAME"),
                           LONG[1]] for p in x.split(";") if p.strip()])

# base fields: names whose value does not fit a DISP, used ,B / ,X (docs/measurements/nd-source-disp-base-2026-12-26)
BV = {"CINDA": 0o170343, "XIOBU": 0o170401, "SBFIE": 0o170400, "PERR": 0o4655, "ACTLV": 0o4656, "B14": 0o5055,
      "LONE": 0o160010, "NOSYM": 0o150010, "NOSY2": 0o150011, "IPTR": 0o170410, "SMALL": 0o12}
check("image base: LDA ,B 343 of 170343 is base 170400", km.image_base(0o044743, 0o170343) == (0o170400, "disp"))
check("image base: STA ,X 200 of 4655 is base 5055", km.image_base(0o006200, 0o4655) == (0o5055, "disp"))
check("image base: LDA I ,B is a pointer", km.image_base(0o045410, 0o170410) == (0o170400, "pointer"))
check("image base: ,X I and P-relative give nothing",
      km.image_base(0o047010, 0o170410) is None and km.image_base(0o044010, 0o170410) is None)
# the image's own load of the base (base_loaded): LDA (v then COPY SA DB for ,B (U30: 042671, 044503 ... in the
# resident image), LDX (v for ,X (U14: LDX (B14 at 054527, 4 words before STA ,X PERR); P-relative cells hold v
LIMG = {0o100: 0o044010, 0o101: 0o146153, 0o110: 0o170400,          # LDA (170400; COPY SA DB
        0o200: 0o054010, 0o210: 0o005055,                            # LDX (5055
        0o300: 0o044010, 0o301: 0o000000, 0o310: 0o170400,          # LDA (170400, no COPY after it
        0o400: 0o054010, 0o401: 0o146142, 0o410: 0o005055}          # LDX (5055; EXIT
for _a in range(0o102, 0o110):
    LIMG.setdefault(_a, 0o000000)
for _a in list(range(0o201, 0o210)) + list(range(0o302, 0o310)) + list(range(0o402, 0o410)):
    LIMG.setdefault(_a, 0o000000)
LG = LIMG.get
check("base loaded: LDA (v then COPY SA DB before a ,B use", km.base_loaded(LG, 0o105, 0o170400, 0o044743))
check("base loaded: LDX (v before a ,X use", km.base_loaded(LG, 0o205, 0o5055, 0o006200))
check("base loaded: the register of the use counts (LDX (v is no B load)", not km.base_loaded(LG, 0o205, 0o5055, 0o044743))
check("base loaded: LDA (v with no COPY SA DB is no B load", not km.base_loaded(LG, 0o305, 0o170400, 0o044743))
check("base loaded: an EXIT between the load and the use ends the routine", not km.base_loaded(LG, 0o405, 0o5055, 0o006200))
check("base loaded: another value in the cell is no load", not km.base_loaded(LG, 0o105, 0o170377, 0o044743))
BU = [("CINDA", 0o105, 0o044743, LG), ("CINDA", 0o106, 0o004743, LG), ("XIOBU", 0o107, 0o044401, LG),
      ("PERR", 0o205, 0o006200, LG), ("ACTLV", 0o206, 0o046201, LG), ("IPTR", 0o104, 0o045410, LG),
      ("LONE", 0o306, 0o044410, LG), ("NOSYM", 0o307, 0o044410, LG), ("NOSY2", 0o307, 0o044411, LG)]
BD, BC, BB, BK = km.base_decls(BU, BV)
check("base decls: the names of a loaded base get DISP value-base, a pointer DISP d INTEGER POINTER",
      BD == {"CINDA": "DISP 177743; INTEGER CINDA; PSID", "XIOBU": "DISP 1; INTEGER XIOBU; PSID",
             "IPTR": "DISP 10; INTEGER POINTER IPTR; PSID", "PERR": "DISP 177600; INTEGER PERR; PSID",
             "ACTLV": "DISP 177601; INTEGER ACTLV; PSID"} and BC == {})
check("base decls: a base the image does not load is no evidence, even given by 2 names with a list symbol",
      0o150000 not in BB and 0o160000 not in BB and "LONE" not in BD and "NOSYM" not in BD and "NOSY2" not in BD)
check("base decls: both checks reported for every candidate base",
      BK[0o170400] == (True, ["SBFIE"]) and BK[0o5055] == (True, ["B14"]) and BK[0o150000] == (False, []))
BV1 = dict(BV, NOSYM=0o5054)
BD1, _BC1, BB1, _BK1 = km.base_decls([("PERR", 0o205, 0o006200, LG)], BV1)
check("base decls: one name on a loaded base with a list symbol is enough (U14 PERR on B14)",
      BD1 == {"PERR": "DISP 177600; INTEGER PERR; PSID"} and BB1 == {0o5055: ["PERR"]})
BD3, _BC3, BB3, BK3 = km.base_decls([("PERR", 0o205, 0o006200, LG)], {"PERR": 0o4655})
check("base decls: a loaded base no list symbol has is not taken", BD3 == {} and BB3 == {} and BK3[0o5055] == (True, []))
BD2, BC2, _BB2, _BK2 = km.base_decls(BU + [("XIOBU", 0o107, 0o045401, LG)], BV)
# direct ,B and through I ,B on one base is one DISP INTEGER POINTER: real NPL writes the pointer's word ,B direct
# ("LRSA"=:D is LDA ,B LRSA) and a use through it I ,B (probe QK04), so the two uses agree (merge_decls)
check("base decls: a name used both direct and through I on its base is a DISP INTEGER POINTER",
      "XIOBU" not in BC2 and BD2["XIOBU"] == "DISP 1; INTEGER POINTER XIOBU; PSID")
BD5, BC5, _BB5, _BK5 = km.base_decls(BU + [("XIOBU", 0o107, 0o024401, LG)], BV)
check("base decls: a name used as an INTEGER and a DOUBLE on its base is a conflict", "XIOBU" in BC5 and "XIOBU" not in BD5)
BL = km.listing_base_uses([(1, 0o100, [0o044000], ""), (2, 0o101, [0o044000], ""), (3, 0o102, [0o044000], "")],
                          ["LDA          CINDA", "STA          XIOBU", "LDA          SMALL"],
                          {"CINDA", "XIOBU", "SMALL"}, BV, {0o100: 0o044743, 0o101: 0o044401, 0o102: 0o044412}.get)
check("listing base uses: same operation only, values that fit a DISP left out",
      [u[:3] for u in BL] == [("CINDA", 0o100, 0o044743)])
BR = km.refused_base_uses([{"line": 1, "classic": "ERROR IN EXPR.", "element": "PERR"}], ["X:=B14; A=:X.PERR"], BV,
                          lambda r: ([(0o200, 0o044012), (0o201, 0o006200)], LG))
check("refused base uses: a name after a period gets every word of its statement, with its address and image",
      BR == [("PERR", 0o200, 0o044012, LG), ("PERR", 0o201, 0o006200, LG)])

# a quoted name stored to or used after a period ("CINDADDR"+2=:"CINDADDR", L07 U30 line 1379; CINDA 170343 on the
# base 170400) is a pointer: real NPL refuses a quoted DISP INTEGER that is stored to (ILL. OPERATION, probe QK03) and
# writes a DISP INTEGER POINTER's word ,B direct (QK04). Its ,B direct use in the listing then says nothing against it
BRQ = km.refused_base_uses([{"line": 1, "classic": "ERROR, ILL. OPERATION", "element": "CINDA"}],
                           ['FI; "CINDADDR"+2=:"CINDADDR"'], BV, lambda r: ([(0o106, 0o004743)], LG))
check("refused base uses: a quoted name stored to is a use as a pointer",
      BRQ == [("CINDA", 0o106, 0o004743, LG, "pointer")])
BDQ, BCQ, _b, _k = km.base_decls([("CINDA", 0o105, 0o044743, LG)] + BRQ, BV)
check("base decls: a quoted pointer use and a ,B direct use of one name -> DISP d INTEGER POINTER",
      BDQ == {"CINDA": "DISP 177743; INTEGER POINTER CINDA; PSID"} and BCQ == {})
# a name that stands only between quotes on its NPL line: real NPL-1896D writes "DV" of a DISP INTEGER as its value
# (X:="DV" is LDX (DV, probe QX01 of the 2026-12-27 U30 section) and "DV" of a DISP INTEGER POINTER as the pointer's
# own word ,B direct (LDX ,B DV, QX03). So an image ,B direct word on a quoted use is a pointer, whatever our word is.
# L07 U30 X:="CINDADDR": with CINDA a DISP INTEGER ours is LDX (CINDA, the image LDX ,B -35 (054743); with CINDA a
# DISP INTEGER POINTER both are LDX ,B -35. Read as "disp", the two rounds asked for each other's form for ever.
check("quoted only: a name that stands only between quotes on the line",
      km.quoted_only('X:="CINDADDR"; *POF; LDD ,X; PON', "CINDA") and km.quoted_only('FI; "CINDADDR"+2=:"CINDADDR"', "CINDA")
      and not km.quoted_only("A:=CINDADDR", "CINDA") and not km.quoted_only('X:="CINDADDR"; A:=CINDADDR', "CINDA")
      and not km.quoted_only('X:="ICINDADDR"', "CINDA") and not km.quoted_only("A:=B", "CINDA"))
QIMG = {0o100: 0o054743, 0o102: 0o177743}.get
QIK, _qc, _qw = km.image_kinds([(1, 0o100, [0o054002], "")], ["LDX          (CINDA"], {"CINDA"}, {"CINDA": 0o177743},
                               QIMG, None, {1: {"CINDA"}})
QIK0, _qc0, _qw0 = km.image_kinds([(1, 0o100, [0o054002], "")], ["LDX          (CINDA"], {"CINDA"}, {"CINDA": 0o177743},
                                  QIMG)
check("image kinds: a quoted use whose image word is ,B direct is a pointer; the same word on a plain use a DISP",
      QIK == {"CINDA": "pointer"} and QIK0 == {"CINDA": "disp"})
QLG = {**LIMG, 0o105: 0o054743}.get   # the base load of LIMG, LDX ,B -35
BLQ = km.listing_base_uses([(1, 0o105, [0o054743], "")], ["LDX     ,B    CINDA"], {"CINDA"}, BV, QLG, None,
                           {1: {"CINDA"}})
check("listing base uses: a quoted use whose image word is ,B direct is a use as a pointer",
      BLQ == [("CINDA", 0o105, 0o054743, QLG, "pointer")])
BDP, BCP, _b, _k = km.base_decls(BLQ, BV)
check("base decls: quoted ,B direct uses alone (the pointer's own word, ours equal to the image) -> the pointer",
      BDP == {"CINDA": "DISP 177743; INTEGER POINTER CINDA; PSID"} and BCP == {})

# a quoted sum of a SYMBOL and a name in no list added to a register: real NPL takes "N1-N2" of two SYMBOLs as one
# argument (T+"BRRSR-BRRDR" is AAT 1, probe NQ06) and refuses an INTEGER in it (ILL. OPERATION, NQ01). L07 U19 line
# 276 T+"RDCR-WDCR" (WDCR 17, RDCR in no list): the image has AAT -1 there, so RDCR is the SYMBOL 17 - 1 = 16
QR = [{"line": 1, "classic": "ERROR, ILL. OPERATION", "element": "WDCR"}]
QV = {"WDCR": 0o17}
QD = km.quoted_sum_decls(QR, ['T+"RDCR-WDCR"; X:=-20;*EXR ST'], QV,
                         lambda r: ([(0o104115, 0o173377), (0o104116, 0o171760)], None))
QD2 = km.quoted_sum_decls(QR, ['A-"WDCR+RDCR"'], QV, lambda r: ([(0o100, 0o172403)], None))
QD3 = km.quoted_sum_decls(QR, ['T+"RDCR-WDCR"'], QV, lambda r: ([(0o100, 0o172777)], None))
QD4 = km.quoted_sum_decls(QR, ['T+"RDCR-WDCR"'], dict(QV, RDCR=0o16), lambda r: ([(0o100, 0o173377)], None))
check("quoted sum: the image's AAx argument for R+\"U-K\" gives the name in no list U = arg + K as a SYMBOL; "
      "R-\"K+U\" -> U = -arg - K; another register's word or two known names decide nothing",
      QD == ({"RDCR": "SYMBOL RDCR=16"}, {}) and QD2 == ({"RDCR": "SYMBOL RDCR=177756"}, {})
      and QD3 == ({}, {}) and QD4 == ({}, {}))

# a declaration never follows a "*" MAC part on its line: NPL reads the rest of the line after "*" as MAC text
# (nd-source-segment-060-2026-12-26: "ILL. OPERATION -5ACTI-" when _add_line put a SUBR after "*ID13=33666")
SPL = ["SYMBOL WNDBF=757; *ID13=33666"]
SPL2, SNR = km.apply_decls(SPL, {"5ACTI": "SUBR 5ACTI; RBUS"})
check("apply decls: a new declaration goes before the line's MAC part, never after it",
      SPL2 == ["SYMBOL WNDBF=757; SUBR 5ACTI; RBUS; *ID13=33666"] and SNR == [])
SPL3, _SNR3 = km.apply_decls(["*ID13=33666; *QPFRH=5"], {"QPFRH": "DISP 5; INTEGER QPFRH; PSID"})
check("apply decls: a MAC part replaced by an NPL declaration moves before the MAC parts left on the line",
      SPL3 == ["DISP 5; INTEGER QPFRH; PSID; *ID13=33666"])
SPL4 = ["INTEGER A1; *B=2"]
check("add line: the text goes in before the first MAC part",
      km._add_line(SPL4, 1, "INTEGER C1") and SPL4 == ["INTEGER A1; INTEGER C1; *B=2"])

# the listing's source column is "%-16s ": a longer "file:line" pushes the rest of the row right
# (src/mac/src/mac_stmt.c asm_list_flush; seen with unit-seg.symb:1000)
LST2 = LST[:2] + [lst_row("unit-seg.symb:999", 0o762, [0o044026], "", "LDA    (777"),
                  lst_row("unit-seg.symb:1000", 0o763, [], "L499", "=*"),
                  lst_row("unit-seg.symb:1001", 0o763, [1, 2, 3, 4, 5, 6], "", ")FILL"),
                  "%-16s %06o  %-*s %s" % ("", 0o771, 41, "000007", "")]
with tempfile.TemporaryDirectory() as td:
    p = os.path.join(td, "u.lst")
    with open(p, "w", encoding="latin-1", newline="\n") as f:
        f.write("\n".join(LST2) + "\n")
    rows2 = km.parse_listing(p, continued=True)
check("listing: rows whose file:line is longer than the 16-wide source column are read, with words and symbol",
      rows2 == [(999, 0o762, [0o044026], ""), (1000, 0o763, [], "L499"), (1001, 0o763, [1, 2, 3, 4, 5, 6], ""),
                (1001, 0o771, [7], "")])

# a name an array is placed on (INTEGER ARRAY 9CLOC=9CLO0, MAC "9CLOC=9CLO0") whose value does not fit a DISP: the image
# word ADD ,X I *+5 goes through a cell holding the list value 004127 (L07 027406, U44): a global, INTEGER 9CLO0
EQ_ML = ["9CLOC=9CLO0", "ADD          ,X I     (9CLOC"]
EQ_IMG = {0o27400: 0o063005, 0o27405: 0o4127}
EK, _EC, EW = km.image_kinds([(2, 0o27400, [0o063005], "")], EQ_ML, {"9CLO0"}, {"9CLO0": 0o4127}, EQ_IMG.get)
check("image kinds: a name a MAC equate places a local on, its ,X I cell holding a value too big for a DISP -> global",
      EK == {"9CLO0": "global"} and km.image_decl("global", "9CLO0", 0o4127, EW["9CLO0"]) == "INTEGER 9CLO0")
EK2, _EC2, _EW2 = km.image_kinds([(2, 0o27400, [0o063005], "")], EQ_ML, {"9CLO0"}, {"9CLO0": 0o7},
                                 {0o27400: 0o063005, 0o27405: 0o7}.get)
EK3, _EC3, _EW3 = km.image_kinds([(2, 0o27400, [0o063005], "")], EQ_ML, {"9CLO0"}, {"9CLO0": 0o4127},
                                 {0o27400: 0o063005, 0o27405: 0o4130}.get)
check("image kinds: the same use decides nothing when the value fits a DISP or the cell holds another value",
      EK2 == {} and EK3 == {})
EK4, _EC4, _EW4 = km.image_kinds([(1, 0o27400, [0o063005], "")], ["ADD          ,X I     (XRARR"], {"XRARR"},
                                 {"XRARR": 0o4127}, EQ_IMG.get)
check("current decl: the whole DISP triple, so INTEGER 9CLO0 is not taken as already declared",
      km.current_decl(["SYMBOL A=1; DISP 4127; INTEGER 9CLO0; PSID"], "9CLO0") == "DISP 4127; INTEGER 9CLO0; PSID"
      and km.current_decl(["INTEGER 9CLO0"], "9CLO0") == "INTEGER 9CLO0" and km.current_decl(["INTEGER B"], "Q") is None)
check("image kinds: the name's own array (no MAC equate) is not made a global by its ,X I cell (U21 XRARR)", EK4 == {})

# docs/measurements/nd-source-shifts-2026-12-26 "Causes, grouped": four declarations the image word decides.
# (1) the wrong width: our LDA/STA ,X NAME (NAME a DISP INTEGER) where the image has LDD/STD (or LDF/STF) with the same
# mode and displacement = the value (L07 U12 MEMAD, 15: LDD/STD 13,X; U11 ABAD3)
WI = {0o20000: 0o026015, 0o20001: 0o022015, 0o20002: 0o036015, 0o20003: 0o026014, 0o20004: 0o046015}
def wk(ml, word, at, value=0o15):
    return km.image_kinds([(1, at, [word], "")], [ml], {"MEMAD"}, {"MEMAD": value}, WI.get)
WK1, _c, WW1 = wk("LDA ,X        MEMAD", 0o046015, 0o20000)
WK2, _c, WW2 = wk("STA ,X        MEMAD", 0o006015, 0o20001)
WK3, _c, WW3 = wk("LDA ,X        MEMAD", 0o046015, 0o20002)
check("image kinds: our LDA/STA ,X against the image's LDD/STD/LDF with the same displacement -> DISP of that width",
      WK1 == WK2 == WK3 == {"MEMAD": "disp"}
      and km.image_decl("disp", "MEMAD", 0o15, WW1["MEMAD"]) == "DISP 15; DOUBLE MEMAD; PSID"
      and km.image_decl("disp", "MEMAD", 0o15, WW2["MEMAD"]) == "DISP 15; DOUBLE MEMAD; PSID"
      and km.image_decl("disp", "MEMAD", 0o15, WW3["MEMAD"]) == "DISP 15; REAL MEMAD; PSID")
check("image kinds: the wide image word decides nothing with another displacement, or when the widths agree",
      wk("LDA ,X        MEMAD", 0o046015, 0o20003)[0] == {} and wk("LDA ,X        MEMAD", 0o046015, 0o20004)[0] == {}
      and wk("STA ,X        MEMAD", 0o006015, 0o20000)[0] == {})
# (2) a B-relative array: our LDX ,X I (PUNDF (a global INTEGER ARRAY through its cell) where the image has
# LDX ,X ,B with displacement = the value (L07 U12 056442, PUNDF 42; real NPL probe SH03 writes LDX ,X ,B PUNDF)
AK, _c, AW = km.image_kinds([(1, 0o21000, [0o057005], "")], ["LDX ,X I     (PUNDF"], {"PUNDF"}, {"PUNDF": 0o42},
                            {0o21000: 0o056442}.get)
AK2, _c, _w = km.image_kinds([(1, 0o21000, [0o057005], "")], ["LDX ,X I     (PUNDF"], {"PUNDF"}, {"PUNDF": 0o43},
                             {0o21000: 0o056442}.get)
check("image kinds: our ,X I (NAME against the image's ,X ,B with displacement = value -> DISP INTEGER ARRAY",
      AK == {"PUNDF": "disparray"} and AK2 == {}
      and km.image_decl("disparray", "PUNDF", 0o42, AW["PUNDF"]) == "DISP 42; INTEGER ARRAY PUNDF; PSID"
      and km.image_decl("disparray", "PUNDF", 0o42, 0o026442) is None
      and km.image_decl("disparray", "PUNDF", 0o400, 0o056400) is None)
# (3) a SYMBOL the image adds through a cell: our AAA 105 where the image has ADD *+3 and the cell holds 105 (L07 U39
# SWPIN; real NPL writes A:=X+"QQ" as ADD (QQ for a DISP name, AAA 3 for a SYMBOL: probes SH07, SH08)
SK, _c, SW = km.image_kinds([(1, 0o22000, [0o172505], "")], ["AAA           105"], {"SWPIN"}, {"SWPIN": 0o105},
                            {0o22000: 0o060003, 0o22003: 0o105}.get, {1: {"SWPIN"}})
SK2, _c, _w = km.image_kinds([(1, 0o22000, [0o172505], "")], ["AAA           105"], {"SWPIN"}, {"SWPIN": 0o105},
                             {0o22000: 0o060003, 0o22003: 0o104}.get, {1: {"SWPIN"}})
check("image kinds: our AAA v against the image's ADD through a cell holding v -> DISP v; INTEGER",
      SK == {"SWPIN": "disp"} and SK2 == {}
      and km.image_decl("disp", "SWPIN", 0o105, SW["SWPIN"]) == "DISP 105; INTEGER SWPIN; PSID")
# (4) a SYMBOL used B-relative: our SAA/SAT v where the image has LDA/LDT v,B (L07 U21 MPRFU 20, U42 TDTAF 15)
BK, _c, BW = km.image_kinds([(1, 0o23000, [0o170420], ""), (2, 0o23001, [0o171415], "")],
                            ["SAA           20", "SAT           15"], {"MPRFU", "TDTAF"},
                            {"MPRFU": 0o20, "TDTAF": 0o15}, {0o23000: 0o044420, 0o23001: 0o050415}.get,
                            {1: {"MPRFU"}, 2: {"TDTAF"}})
BK2, _c, _w = km.image_kinds([(1, 0o23000, [0o170420], "")], ["SAA           20"], {"MPRFU"}, {"MPRFU": 0o20},
                             {0o23000: 0o050420}.get, {1: {"MPRFU"}})
BK3, BC3, _w = km.image_kinds([(1, 0o23000, [0o170420], ""), (2, 0o23002, [0o170420], "")],
                              ["SAA           20", "SAA           20"], {"MPRFU"}, {"MPRFU": 0o20},
                              {0o23000: 0o044420, 0o23002: 0o170420}.get, {1: {"MPRFU"}, 2: {"MPRFU"}})
check("image kinds: our SAA/SAT v against the image's LDA/LDT v,B -> DISP v; INTEGER; another operation decides "
      "nothing, and a use the image writes as our SAA v too says nothing (the value may be a constant: U16 RTRES)",
      BK == {"MPRFU": "disp", "TDTAF": "disp"} and BK2 == {} and BK3 == {"MPRFU": "disp"} and BC3 == {}
      and km.image_decl("disp", "TDTAF", 0o15, BW["TDTAF"]) == "DISP 15; INTEGER TDTAF; PSID")
# (4b) a SYMBOL the image loads through a cell: our SAA v where the image has LDA *+d and the cell holds v (L07 U06
# 044104 "LP5MF"-"MFUNC"+B=:B, LDA 044033, cell 044137 = 177766; real NPL-1896D writes "LP5MF" as SAA 177766 for a
# SYMBOL and LDA (LP5MF for an INTEGER or a DISP, probes QS01..QS08, nd-source-all-units-2026-12-26.md)
LK, _c, LW = km.image_kinds([(1, 0o44104, [0o170766], "")], ["SAA           177766"], {"LP5MF"},
                            {"LP5MF": 0o177766}, {0o44104: 0o044033, 0o44137: 0o177766}.get, {1: {"LP5MF"}})
LK2, _c, _w = km.image_kinds([(1, 0o44104, [0o170766], "")], ["SAA           177766"], {"LP5MF"},
                             {"LP5MF": 0o177766}, {0o44104: 0o044033, 0o44137: 0o177765}.get, {1: {"LP5MF"}})
check("image kinds: our SAA v against the image's LDA through a cell holding v -> DISP v; INTEGER; another cell "
      "value decides nothing",
      LK == {"LP5MF": "disp"} and LK2 == {}
      and km.image_decl("disp", "LP5MF", 0o177766, LW["LP5MF"]) == "DISP 177766; INTEGER LP5MF; PSID")
# (4c) a SYMBOL the image loads indirect through a cell holding v: a global INTEGER at address v (L07 U31 033556
# "LGCOLDSTART; CALL LOGPH", ours SAA 73, L07 LDA I through cell 033657 = 000073; real NPL-1896D writes a bare global
# INTEGER G as LDA I (G and SYMBOL G=73 as SAA 73, probes KR01, KR02)
GK, _c, GW = km.image_kinds([(1, 0o33556, [0o170473], "")], ["SAA           73"], {"LGCOL"}, {"LGCOL": 0o73},
                            {0o33556: 0o045101, 0o33657: 0o73}.get, {1: {"LGCOL"}})
GK2, _c, _w = km.image_kinds([(1, 0o33556, [0o170473], "")], ["SAA           73"], {"LGCOL"}, {"LGCOL": 0o73},
                             {0o33556: 0o045101, 0o33657: 0o74}.get, {1: {"LGCOL"}})
check("image kinds: our SAA v against the image's LDA I through a cell holding v -> a global INTEGER; another cell "
      "value decides nothing",
      GK == {"LGCOL": "global"} and GK2 == {} and km.image_decl("global", "LGCOL", 0o73, GW["LGCOL"]) == "INTEGER LGCOL")
# (4d) a quoted sum of SYMBOLs the image adds through a cell holding the sum: not all of them are SYMBOLs (L07 U39
# 131316 X500DF+"X5BACTIVEQ-X5NACTIVEQ"=:MSQLINK, ours AAA 20, L07 ADD through cell 131444 = 000020; real NPL-1896D
# writes W+"V1-V2" as AAA 20 when both are SYMBOLs and ADD (V1-V2 when either or both are DISP, probes KR04..KR07)
check("quoted terms: each quoted text of outside names joined by + and -, with its signs; other quoted texts none",
      km.quoted_terms('X500DF+"X5BACTIVEQ-X5NACTIVEQ"=:MSQLINK', {"X5BAC", "X5NAC", "X500D"})
      == [((1, "X5BAC"), (-1, "X5NAC"))]
      and km.quoted_terms('A+"X5BACTIVEQ-7"', {"X5BAC"}) == [] and km.quoted_terms('A:="X5BAC"', {"X5BAC"}) == [])
QSUMS = {1: [((1, "X5BAC"), (-1, "X5NAC"))]}
QV = {"X5BAC": 0o22, "X5NAC": 0o2}
SK, _c, SW = km.image_kinds([(1, 0o131316, [0o172420], "")], ["AAA           20"], {"X5BAC", "X5NAC"}, QV,
                            {0o131316: 0o060126, 0o131444: 0o20}.get, {1: {"X5BAC", "X5NAC"}}, quoted_sums=QSUMS)
SK2, _c, _w = km.image_kinds([(1, 0o131316, [0o172420], "")], ["AAA           20"], {"X5BAC", "X5NAC"}, QV,
                             {0o131316: 0o060126, 0o131444: 0o21}.get, {1: {"X5BAC", "X5NAC"}}, quoted_sums=QSUMS)
check("image kinds: our AAA v of a quoted sum against the image's ADD through a cell holding v -> every name of the "
      "sum DISP; another cell value decides nothing",
      SK == {"X5BAC": "disp", "X5NAC": "disp"} and SK2 == {}
      and km.image_decl("disp", "X5BAC", 0o22, SW["X5BAC"]) == "DISP 22; INTEGER X5BAC; PSID")
# (4e) a field read is not confirmed by a store word: L07 U30 "IF CSVXX.HDLCSELECTION=0 GO CLHDLC", the words where
# our npl's refused statement would sit hold STD ,X (another statement's), which made HDLCS a DOUBLE against its
# LDA ,X at "X.HDLCSELECTION=:L"; real NPL-1896D: IF CSVXX.HDLCS=0 is LDA ,X HDLCS, 0=:X.HDLCS is STZ ,X HDLCS for
# DISP 0; INTEGER HDLCS (probes KR09, KR11), and refuses INTEGER HDLCS there (ERROR IN EXPR., KR10)
check("refused form: a field stored to (=:X.N) is field_store, a field read is field",
      km.refused_form("0=:X.HDLCSELECTION", "HDLCS") == "field_store"
      and km.refused_form("IF CSVXX.HDLCSELECTION=0 GO CLHDLC", "HDLCS") == "field"
      and km.refused_form("X.HDLCSELECTION=:L", "HDLCS") == "field")
check("refused kind: a field read takes only a word that is no store, a field stored to only a store",
      km.refused_kind("field", 0, W(0o150404, 0o022000, 0o150410), NOCELL) is None
      and km.refused_kind("field", 0, W(0o022000, 0o046000), NOCELL) == ("disp", 0o046000)
      and km.refused_kind("field_store", 0, W(0o046000, 0o002000), NOCELL) == ("disp", 0o002000))

# (5) a global INTEGER the image uses as a SYMBOL: our ADD I (LPTBS (through the cell holding its address) where the
# image has AAA 20 and LPTBS's list value is 20 (L07 U30 043620, docs/measurements/nd-source-remaining-2026-12-27): the
# reverse of (3)/(4); real NPL writes a bare SYMBOL as its value in the argument instruction (probes K28, SH08)
YK, _c, YW = km.image_kinds([(1, 0o43620, [0o061005], "")], ["ADD    I     (LPTBS"], {"LPTBS"}, {"LPTBS": 0o20},
                            {0o43620: 0o172420}.get)
YK2, _c, _w = km.image_kinds([(1, 0o43620, [0o061005], "")], ["ADD    I     (LPTBS"], {"LPTBS"}, {"LPTBS": 0o21},
                             {0o43620: 0o172420}.get)
YK3, _c, _w = km.image_kinds([(1, 0o43620, [0o045005], "")], ["LDA    I     (LPTBS"], {"LPTBS"}, {"LPTBS": 0o20},
                             {0o43620: 0o170420}.get)
YK4, _c, _w = km.image_kinds([(1, 0o43620, [0o061005], "")], ["ADD    I     (LPTBS"], {"LPTBS"}, {"LPTBS": 0o20},
                             {0o43620: 0o170420}.get)
check("image kinds: our ADD/LDA through a global's cell against the image's AAA/SAA v, v = the value -> SYMBOL; "
      "another value or another argument operation decides nothing",
      YK == {"LPTBS": "symbol"} and YK2 == {} and YK3 == {"LPTBS": "symbol"} and YK4 == {}
      and km.image_decl("symbol", "LPTBS", 0o20, YW["LPTBS"]) == "SYMBOL LPTBS=20")

# a DISP INTEGER POINTER is loaded or stored as a word ",B" direct ("LRSA"=:D is LDA ,B LRSA, real NPL probe QK04) and
# used through ("I ,B", X."LRSA"): both forms of one name are one pointer (L07 U06 TRNSF, -12: JPL I -12,B and
# LDA -12,B), never a DISP INTEGER; a DOUBLE or another value is a real conflict
PT = "DISP 177766; INTEGER POINTER TRNSF; PSID"
check("merge decls: DISP INTEGER and DISP INTEGER POINTER of one value -> the pointer; other pairs -> None",
      km.merge_decls({PT, "DISP 177766; INTEGER TRNSF; PSID"}) == PT and km.merge_decls({PT}) == PT
      and km.merge_decls({PT, "DISP 177766; DOUBLE TRNSF; PSID"}) is None
      and km.merge_decls({PT, "DISP 177765; INTEGER TRNSF; PSID"}) is None
      and km.merge_decls({"INTEGER TRNSF", "SYMBOL TRNSF=177766"}) is None)
PK, PC, PW = km.image_kinds([(1, 0o44026, [0o135000], ""), (2, 0o44030, [0o044000], "")],
                            ["JPL    I     TRNSF", "LDA          TRNSF"], {"TRNSF"}, {"TRNSF": 0o177766},
                            {0o44026: 0o135766, 0o44030: 0o044766}.get)
check("image kinds: a name the image uses through I ,B and loads ,B direct is a DISP INTEGER POINTER",
      PK == {"TRNSF": "pointer"} and PC == {} and PW["TRNSF"] == 0o135766)

# the image words of a refused statement are read where our words before it stand in the image: our code before the
# statement can be some words longer or shorter (L07 U30 line 1103 X.SWHDEV=:HDEV: our words before are one word later
# than the image's, so LDA 4,X sits one word before our end). P-relative words differ only in the displacement there
OURS = {0o42553: 0o124002, 0o42554: 0o135063, 0o42555: 0o004355, 0o42556: 0o055055, 0o42557: 0o057061}
IMG = {0o42552: 0o124002, 0o42553: 0o135064, 0o42554: 0o004355, 0o42555: 0o055057, 0o42556: 0o057062,
       0o42557: 0o046004, 0o42560: 0o004775}
check("statement shift: our 4 words before END found 1 word earlier in the image (P-relative displacements free)",
      km.statement_shift(OURS, IMG.get, 0o42560) == -1)
check("statement shift: no place within reach -> 0; equal place -> 0",
      km.statement_shift(OURS, {}.get, 0o42560) == 0
      and km.statement_shift(OURS, {a + 0: w for a, w in OURS.items()}.get, 0o42560) == 0)
check("statement shift: a ,B word with another displacement is no match",
      km.statement_shift({0o100: 0o044405, 0o101: 0o044406, 0o102: 0o044407, 0o103: 0o044410},
                         {0o101: 0o044405, 0o102: 0o044406, 0o103: 0o044407, 0o104: 0o044411}.get, 0o104) == 0)

# the words the build wrote for each line, from ND's listing (listing_line_words): the line's address to the next
# address. Real shape: 5P-P2-MON60.NPL (U02) line 941 "A:=0; AD SH 12=:DBUSTART" at 027111, the next line 027116;
# a dropped @DEV line, a comment line and a form feed that strip.py leaves empty, a comment after code, a line with no
# address (to the next one that has), a jump back (U33 line 762) gives None
LWL = ['027100   @DEV (S-S-L)5P-P2-MON60:NPL', '027100   %====', '\x0c', '027104   A=:5FBUM60=:D   % A COMMENT',
       '027111   A:=0; AD SH 12=:DBUSTART', '@DEV 1', '027116   ', '027116   X:=1', '027120   Y:=2', '027117   Z:=3',
       '027121   W:=4']
check("listing line words: 5 words for the refused line, 0 for an empty one, None after a jump back or at the end",
      km.listing_line_words(LWL, ["", "", "A=:5FBUM60=:D", "A:=0; AD SH 12=:DBUSTART", "", "X:=1", "Y:=2", "Z:=3",
                                  "W:=4", "NOT THERE"]) == [4, None, 5, 5, 0, 2, None, 2, None, None])

# a label group that one label alone places (its distance no second label gives) is checked against the words: at the
# distance of the group before it, does it have more equal words? L07 U11's local CHSEN has the value of U12's CHSEN,
# 1/407 equal there and in step at the group before's distance (docs/measurements/nd-source-shifts-2026-12-26)
LG = [(0o64144, ["SCMAG"]), (0o65602, ["CHSEN"]), (0o64150, ["A", "B"]), (0o64151, ["C"])]
LEQ = {(1, 0o65602): 1, (1, 0o64144): 400, (3, 0o64151): 20, (3, 0o64150): 20}
check("lone groups: a one-label group takes the distance before it when that has more equal words; two labels "
      "or a tie keep their own",
      km.place_lone_groups(LG, lambda i, d: LEQ.get((i, d), 0)) == [0o64144, 0o64144, 0o64150, 0o64151])
# the group after it counts too. Real numbers, L07 U13 (IP-P2-SEGADM.NPL, last round of all_units 2026-12-27): the
# local ERR after SEGIN/LRU has another program's value (055027: 1 equal word in 27), 1 at SEGIN's distance 034073
# and 25 at the distance of the group after it, GETLA/GETXS/SEGSO (034101). L07 U30 (PH-P2-OPPSTART.NPL): PL021 0 of
# 140 at its own 041630, 1 at PL020's 041420, 49 at PL022's 041673
LG2 = [(0o34073, ["SEGIN", "LRU"]), (0o55027, ["ERR"]), (0o34101, ["GETLA", "GETXS", "SEGSO"]),
       (0o41420, ["PL020"]), (0o41630, ["PL021"]), (0o41673, ["PL022"])]
LEQ2 = {(1, 0o55027): 1, (1, 0o34073): 1, (1, 0o34101): 25, (3, 0o41420): 30,
        (4, 0o41630): 0, (4, 0o41420): 1, (4, 0o41673): 49, (5, 0o41673): 44}
check("lone groups: a one-label group takes the distance of the group after it when that has the most equal words "
      "(U13 ERR, U30 PL021)",
      km.place_lone_groups(LG2, lambda i, d: LEQ2.get((i, d), 0)) == [0o34073, 0o34101, 0o34101, 0o41420, 0o41673,
                                                                       0o41673])
# a group whose label's own word is equal at its own distance keeps it: L07 U39 (RP-P2-N500.NPL) 5SWRT, first
# round, 25 of 91 equal at its own 126622 (its value is right: 2020 of 2021 after the image rules declare SWPIN),
# 65 at the next group's 126623 (our text is one word short before the SWPIN fix)
LG3 = [(0o126622, ["5SWRT"]), (0o126623, ["NNT30", "N500S"])]
LEQ3 = {(0, 0o126622): 25, (0, 0o126623): 65}
check("lone groups: the label's own word equal at its own distance keeps the own distance (U39 5SWRT)",
      km.place_lone_groups(LG3, lambda i, d: LEQ3.get((i, d), 0), lambda i, d: d == 0o126622)
      == [0o126622, 0o126623])
# L07 U35 (RP-P2-CONFG.NPL): one label, MNCFG, after all our 135 words (our mac leaves out the text after the open
# *"-8F5UD). MNCFG is 125047 in ND's listing, 125205 in L07 (k 136); the unit's first line with words is 124305 in
# the listing, so its first word is at 124443 in 016-S3SRPIT. Measured (all_units --only U35): 25 equal at MNCFG's own
# distance 124776 (044-S3IDPIT, zeros), 27 at 124443 (016-S3SRPIT).
check("listing distance: the first word where the listing puts its line, moved by the label's k (U35)",
      km.listing_distance(0o124305, 0o125047, 0o125205, 0) == 0o124443
      and km.listing_distance(None, 0o125047, 0o125205, 0) is None)
LEQ5 = {(0, 0o124776): 25, (0, 0o124443): 27}
check("lone groups: a MORE candidate with more equal words wins; without it the own distance stays (U35)",
      km.place_lone_groups([(0o124776, ["MNCFG"])], lambda i, d: LEQ5.get((i, d), 0), None, {0: [0o124443]})
      == [0o124443]
      and km.place_lone_groups([(0o124776, ["MNCFG"])], lambda i, d: LEQ5.get((i, d), 0)) == [0o124776])
LLA = ["124305   @DEV (S-S-L)RP-P2-CONFG:NPL", "124305   SUBR MNCFG", "124305   *\"8VSX0", "124312   *\"-8VSX0",
       "125047   MNCFG:  CALL GET4                                   % GET PARAMETERS."]
check("listing line addresses: each unit line's listing address, found as listing_line_words finds it",
      km.listing_line_addresses(LLA, ["SUBR MNCFG", "*\"-8VSX0", "MNCFG:  CALL GET4", "NOT THERE"])
      == [0o124305, 0o124312, 0o125047, None]
      and km.listing_line_words(LLA, ["SUBR MNCFG", "*\"-8VSX0"]) == [0, 0o535])
# a name only MAC text uses, with two list values: L07 U24 "JPL I (XRTEN" at 077657 (listing) in an @MAC block,
# XRTEN 021361 in SYMBOL-2-LIST and 177611 in XMSG-SYMBOL-LIST; 017-S3SMPIT 100057 JPL I through 100110 = 021361
check("clash values: a MAC-only name confirmed by the cell of its JPL I (U24 XRTEN)",
      km.clash_values([(1, 0o100057, [0o135031], "")], ["JPL    I     (XRTEN"], {"XRTEN"}, {},
                      {"XRTEN": {"021361": ["SYMBOL-2-LIST"], "177611": ["XMSG-SYMBOL-LIST"]}},
                      {0o100057: 0o135031, 0o100110: 0o021361}.get) == {"XRTEN": 0o021361})

# a label whose L07 value is another program's symbol of the same name, found by ND's listing (listing_labels,
# listing_fit_values). Real lines and values: MP-P2-TERM-DRIV.NPL (U26), the L07 lists: TWRIT 055613 -> 055771 and
# DHIST 055625 -> 056003 (k 156), WR500 055756 -> 105454 (N500-SYMBOLS), DELAY 056553 -> 176302 (N500-SYMBOLS),
# PRCHA 057102 -> 057260 (k 156); CDELAY is defined twice in U26 (056551, 060473), so it is left out; "NWR500=?"
# and a ":=" store are no labels. PH-P2-RESTART.NPL (U31): CLADV 032516 -> 035231 (FILSYS-SYMBOLS), SETPT and
# MNINI k 0.
FTL = ["055460   INTEGER ARRAY NWR500=?", "055613   TWRITE:CALL SDFWI", "055625   DHIST: 0/\\0; 0/\\0",
       "055756   WR500: 100=:WRCH", "056551   CDELAY: MIN CBHOL; 0/\\0", "056553   DELAY: CALL RSOUT; GO DRETU",
       "057102   PRCHA: T:=HDEV+DDW; *IOXT", "060473   CDELAY:", "060500   X:=1"]
FTV = {"TWRIT": 0o55771, "DHIST": 0o56003, "WR500": 0o105454, "DELAY": 0o176302, "PRCHA": 0o57260, "CDELA": 0o1}
FTLAB = km.listing_labels(FTL)
check("listing labels: one address per label defined once; NWR500=? and the twice-defined CDELAY left out",
      FTLAB == {"TWRIT": 0o55613, "DHIST": 0o55625, "WR500": 0o55756, "DELAY": 0o56553, "PRCHA": 0o57102})
check("label fit: WR500 and DELAY, other programs' symbols next to each other, placed by the listing + 156",
      km.listing_fit_values(FTLAB, FTV) == {"WR500": 0o56134, "DELAY": 0o56731})
check("label fit: U31 CLADV placed at its listing address (k 0 of SETPT and MNINI)",
      km.listing_fit_values({"CLADV": 0o32516, "SETPT": 0o33272, "MNINI": 0o34631},
                            {"CLADV": 0o35231, "SETPT": 0o33272, "MNINI": 0o34631}) == {"CLADV": 0o32516})
check("label fit: a k between two other k's is left as it is; two labels that disagree, or one label, are left",
      km.listing_fit_values({"A": 0o100, "B": 0o200, "C": 0o300, "D": 0o400, "E": 0o500},
                            {"A": 0o110, "B": 0o210, "C": 0o350, "D": 0o420, "E": 0o520}) == {}
      and km.listing_fit_values({"A": 0o100, "B": 0o200}, {"A": 0o110, "B": 0o250}) == {}
      and km.listing_fit_values({"A": 0o100}, {"A": 0o7777}) == {})

# mac -o image files (src/mac/src/mac.h): "MACIM2" with a 4-byte count holds all 65,536 words (B46); the first
# form "MACIMG" with a 2-byte count is still read
FULL = b"".join((((a * 7) ^ 0x5A5A) & 0xFFFF).to_bytes(2, "big") for a in range(65536))
with tempfile.TemporaryDirectory() as td:
    p2 = os.path.join(td, "full.img")
    with open(p2, "wb") as f:
        f.write(b"MACIM2" + (0).to_bytes(2, "big") + (65536).to_bytes(4, "big") + FULL)
    p1 = os.path.join(td, "old.img")
    with open(p1, "wb") as f:
        f.write(b"MACIMG" + (0o1000).to_bytes(2, "big") + (2).to_bytes(2, "big") + b"\x00\x01\x80\x02")
    full = km.read_macimg(p2)
    old = km.read_macimg(p1)
check("image file: MACIM2 reads all 65,536 words; MACIMG (2-byte count) still reads",
      len(full) == 65536 and full[0] == 0x5A5A and full[0xFFFF] == ((0xFFFF * 7) ^ 0x5A5A) & 0xFFFF
      and old == {0o1000: 1, 0o1001: 0x8002})

# A macro call's printed expansion (listing_macro_expansions): under a call of a macro the unit defines with )MCDEF,
# ND's listing prints an empty line with no address, then the macro's body lines with the parameters put in, each with
# an address, then one empty line with an address (where the "]" line was). Those lines are listing, not source: kept,
# our mac writes the macro's words twice (docs/measurements/nd-source-drift-2026-12-27 row 1). Real lines:
# IP-P2-1.NPL (U06) 881-888 and 896-906, UIOX defined at 047207 and called at 047215; PH-P2-CONFG-TAB.NPL (U28)
# 102-112, 0XXCC called in the one-line mark form "8C1X2; 0XXCC, and a second call with no expansion printed. The last
# call (made up) is followed by a line that is not the body: it is named, nothing is taken away.
MXL = ['047207  )MCDEF UIOX  $FUNIX', '', '        LDT   HDEV ,B', '        AAT  $FUNIX', '', '        IOXT', '', ']',
       '047207  %', '047214          2BANK', '047215          UIOX  RSTAT', '', '047215',
       '047215          LDT   HDEV ,B', '047216          AAT   RSTAT', '047216', '047217          IOXT', '047220',
       '047220', '047220          STA   USTAT ,B       % SAVE IN DATA FIELD',
       '036274  )MCDEF 0XXCC', '0ZZZX=0XXXX+1;)KILL 0XXXX;0XXXX=0ZZZX;)KILL 0ZZZX', ']', '036274  0XXXX=0',
       '036274  "8C1X2; 0XXCC    % X21 #1.', '', '036274  0ZZZX=0XXXX+1;)KILL 0XXXX;0XXXX=0ZZZX;)KILL 0ZZZX', '036274',
       '036274  "8C2X2; 0XXCC    % X21 #2.', '036274  "8C3X2; 0XXCC', '', '036274  OTHER TEXT', '036274']
MXD, MXBAD = km.listing_macro_expansions(MXL)
check("macro expansions: the empty unaddressed line, the body lines and the closing empty line under each call; "
      "the definition and the calls kept; a call followed by other text named",
      MXD == list(range(12, 20)) + [26, 27, 28] and MXBAD == [30])
with tempfile.TemporaryDirectory() as td:
    mp = os.path.join(td, "U.NPL")
    with open(mp, "wb") as f:
        f.write("\r\n".join(MXL[:20]).encode("latin-1"))
    mout = subprocess.run([sys.executable, "-I", os.path.join(HERE, "clean-unit.py"), mp], capture_output=True,
                          text=True).stdout.split("\n")
check("clean-unit.py: the call UIOX RSTAT and the definition kept, the printed LDT/AAT/IOXT lines empty, one line "
      "for one line",
      len(mout) == 21 and mout[10].strip() == "UIOX  RSTAT" and mout[11:19] == [""] * 8
      and mout[19].strip().startswith("STA") and mout[2].strip() == "LDT   HDEV ,B")

# A stand-in rewritten to "NAME=octal" at the top (rewrite_mac) is defined before its use; in the real build a name of
# another unit is not defined yet there. L07 U30 045077: LSMPT and LSIPT (both 63, SYMBOL-2-LIST) are LDX (LSMPT and
# LDX (LSIPT only; ND's listing defines them in the generation text after U30 (s3vs-4.symb line 79744, U30 at 20409),
# and the L07 pool has a cell for each, while ours shared one and every later cell of the pool sat 1-3 words early.
# The same rule as mac_defines' AFTER (fifteenth run): literal-only names whose value another literal has.
LT = ("LSMPT=63\nLSIPT=63\nOTHER=5\nONE=7\n  LDX (LSMPT\n  LDX (LSIPT\n  LDA (OTHER\n  LDA (5\n  LDA OTHER\n"
      "  LDA (ONE\n)FILL\n")
LV = {"LSMPT": 0o63, "LSIPT": 0o63, "OTHER": 5, "ONE": 7}
check("late stand-ins: literal-only stand-ins whose value another literal has; not one also used outside a literal, "
      "not one whose value is its own",
      km.late_stand_ins(LT, ["LSMPT", "LSIPT", "OTHER", "ONE"], LV) == ["LSIPT", "LSMPT"])
check("define after: the NAME=octal lines of the late names become empty lines, the definitions go after the last line",
      km.define_after(LT, ["LSIPT", "LSMPT"]) ==
      "\n\nOTHER=5\nONE=7\n  LDX (LSMPT\n  LDX (LSIPT\n  LDA (OTHER\n  LDA (5\n  LDA OTHER\n  LDA (ONE\n)FILL\n"
      "LSMPT=63\nLSIPT=63\n"
      and km.define_after(LT, []) == LT)
# Which names ND's build defines after a unit: the build listing (s3vs-4.symb). Lines as in it: U30's @DEV line at
# 019630, its use of LSMPT, the generation text's definitions; "A=:X" is a store and "X:=" an assignment, not
# definitions; a label "PM164:" is one; a "%" comment is not read.
BL = ["041352   @DEV (S-S-L)PH-P2-OPPSTART:NPL", "045011             X:=\"LSMPT\"; CALL FAR CRWDISC  % LSIPT=1",
      "114271   PM164: A=:PISEG:=\"PIMPA\"", "000000  MSMPT=SGMAD;LSMPT=63;)KILL SGMAD"]
check("build definitions: the first line where the listing defines each name; stores and comments are not",
      km.build_definition_lines(BL) == {"PM164": 2, "MSMPT": 3, "LSMPT": 3}
      and km.build_unit_line(BL, "PH-P2-OPPSTART") == 0 and km.build_unit_line(BL, "NONE") is None)
# For the measurements (pool_cells.py): where ND's listing defines the names of NPL declarations, and its @EOF
# chains. The harness does not use the chains for late stand-ins: L07 U30's 0NX21 (chain 4) shares a cell with
# TBLX2 at 054166, so "before but in another chain = not defined at the use" has a measured exception. L07 U33 (RP-P2-1, 016-S3SRPIT) 072563..072606: B5TU1/BD5TU,
# BCD1T/BCDTI, CCBPT/DCCBP are declared in DP-P2-VARIABLES (s3vs-4.symb lines 476-479, a chain of its own ending at
# @EOF line 675) and L07 has a cell for each name. L07 U20 (MP-P2-N500) 136500/136507: 9BBHD and 9FSTR, both 031441,
# "9BBHD=*" / "9FSTR=*" in the MAC text after DP's @EOF (lines 3136, 3138), a cell each. U21's 5FHPR/D5FHP, declared
# in MP-P2-PERF-DATA before MP-P2-PERF-CODE in the same chain, share one cell: not late. A name the listing does not
# define (U40's PISEG) is not late. The NPL declarations count: INTEGER/DOUBLE lists, "=" aliases, "(n)" arrays and
# ":=" values are read for the names, an initial value's names are not.
BLC = ["010773   @DEV (S-S-L)DP-P2-VARIABLES:NPL",
       "011054   INTEGER B1COUNT,BCINDX,B5TU1,B5TU2,BCD1TI,BCD2TI",
       "011062   DOUBLE BD5TUSE=B5TU1,BCDTINT=BCD1TI",
       "011072   INTEGER ARRAY POINTER RFRES:=(RFSTB,QQQQQ),X2NEW:=0,5LHPR(201)",
       "012071   @EOF",
       "034165  9BBHD=*          % LOWER ADDR",
       "034165  9FSTR=*",
       "066341   @DEV (S-S-L)RP-P2-1:NPL",
       "072520          AD=:BD5TUSED",
       "135063   @EOF",
       "111651   @DEV (S-S-L)MP-P2-PERF-DATA:NPL",
       "115567   INTEGER 5FHPR,5LHPR(201)",
       "115771   DOUBLE  D5FHPR=5FHPR",
       "116075   @DEV (S-S-L)MP-P2-PERF-CODE:NPL",
       "132147   @DEV (S-S-L)MP-P2-N500:NPL",
       "153541  MAX12=*-ITB12",
       "153214   @EOF",
       "% @EOF"]
BLCD = km.build_definition_lines(BLC, npl_declarations=True)
BLCE = km.build_eof_lines(BLC)
check("build definitions: the names of NPL INTEGER/DOUBLE declarations, not an initial value's names",
      all(BLCD.get(n) == 1 for n in ("B1COU", "BCIND", "B5TU1", "B5TU2", "BCD1T", "BCD2T"))
      and BLCD.get("BD5TU") == 2 and BLCD.get("BCDTI") == 2 and BLCD.get("RFRES") == 3
      and BLCD.get("X2NEW") == 3 and BLCD.get("5LHPR") == 3 and "RFSTB" not in BLCD and "QQQQQ" not in BLCD
      and "ARRAY" not in BLCD and BLCD.get("5FHPR") == 11 and BLCD.get("D5FHP") == 12)
check("build @EOF lines: the 0-based @EOF command lines, not a % comment", BLCE == [4, 9, 16])
# lines_in_groups: the NPL line of each listing row (unit.map: MAC line ml is nplof[ml - 2]) goes to the group whose
# origin-0 range holds the row's address, by the group's index; a row outside every range is in none. L07 U30 line
# 3075 (X.DMVDFLOGNO) lost its group when the groups were made a second time and matched by their labels.
LGROWS = [(2, 0o100, [1], ""), (3, 0o101, [2], ""), (4, 0o105, [3], ""), (5, 0o120, [4], "")]
check("lines in groups: each row's NPL line in the group whose range holds its address; outside: none",
      km.lines_in_groups(LGROWS, [(0o100, 0o104), (0o104, 0o110)], [10, 11, 3075, 12]) == {10: 0, 11: 0, 3075: 1})
check("define after: with AFTER the definitions go after that line (0-based), not at the end",
      km.define_after("A=63\n  LDX (A\n)FILL\n\"8X\nSKIPPED\n", ["A"], 2) == "\n  LDX (A\n)FILL\nA=63\n\"8X\nSKIPPED\n")
check("stand-in MAC names: the NAME=*;0 lines npl writes for a stand-in INTEGER, not a label or a value line",
      km.standin_mac_names("LSMPT=*;0\nWIDEV=*;0;0\nLAB=*\nK=5\n  LDA (LSMPT\n") == ["LSMPT", "WIDEV"])
# literal_cells: L07 U20 136371 LDT (9FSTR. The image word is 050116, its cell 136507 holds 031441 (9FSTR's value);
# ours shares 9BBHD's cell at 136500 (050107). A second use whose image cell holds another word is left out.
LCV = {"9FSTR": 0o31441, "9ESTR": 0o33315}
LCROWS = [(5, 0o136371, [0o050107], ""), (6, 0o136374, [0o050110], "")]
LCMAC = ["", "", "", "", "  LDT (9FSTR", "  LDT (9ESTR"]
LCIMG = {0o136371: 0o050116, 0o136507: 0o031441, 0o136374: 0o050114, 0o136510: 0o000000}
check("literal cells: our cell and the image cell of one literal use; an image cell with another word is left out",
      km.literal_cells(LCROWS, LCMAC, LCIMG.get, 0o136000, 0o137000, LCV) == [("9FSTR", 0o136371, 0o136500, 0o136507)])
# shift_location_sets: L07 U03 (CC-P2-COMMON) sets its location by "*P2CCC/" with P2CCC=17307 from the lists, so an
# ORIGIN/ line in front did not move its words: every group was compared at 017307 + its own offset (XISWT 0 of 91
# at distance 230, 59 of 91 with the words moved). Moved: a sum of numbers and names the text does not place.
SLT = "P2CCC=17307\nP2CCC/\n              GETDA=*\nLDA    I     (RTREF\n"
check("location sets: an EXPR/ of a value name moves by the distance",
      km.shift_location_sets(SLT, 0o230) == (SLT.replace("P2CCC/", "P2CCC+230/"), []))
check("location sets: distance 0 leaves the text as it is", km.shift_location_sets(SLT, 0) == (SLT, []))
# L07 U05 "*MTNKD/0;0;0;2;0;0;MTNUC": MTNKD is the unit's own place, it moves with the text; "*0/" (L07 U03, npl's
# ARRAY(0)) is relative to the location; a number moves (L07 U01 "-1/").
SLU = "MTNKD=*;0;0;0\nMTNKD/0;0;0;2;0;0;MTNUC\n*0/\n-1/\n"
check("location sets: a name of the text's own place and a * expression stay; a number moves",
      km.shift_location_sets(SLU, 0o10) == ("MTNKD=*;0;0;0\nMTNKD/0;0;0;2;0;0;MTNUC\n*0/\n-1+10/\n", []))
# L07 U13 (IP-P2-SEGADM) "*-1@-12+1@12/" goes to the next 2000 (ND's listing: 032157 -> 034000; real FMAC-1408D
# 1@-12+1@12 = 002000, tests/mac/macro XM25/XM26). A shift is not a sum: placed D further on, the set still goes to
# the same 2000, so the words after it did not move by D (every U13 group after SRNG3 compared 13 words off, 180 of
# 2871). Moved: the EXPR is worked out on the location D words back, then D is added: "*-D-1@-12+1@12+D/" (MAC
# works left to right, so "*-D" is the first term).
check("location sets: a * expression with a shift is worked out D back, then moved by D",
      km.shift_location_sets("*-1@-12+1@12/\nSRNG3=*\n", 0o32013)
      == ("*-32013-1@-12+1@12+32013/\nSRNG3=*\n", []))
check("location sets: a * expression with no shift stays (it moves with the location)",
      km.shift_location_sets("*+4/\n", 0o32013) == ("*+4/\n", []))
check("location sets: a name the text gives another value is left and named",
      km.shift_location_sets("DCAD=CADR\nDCAD/\n", 0o10) == ("DCAD=CADR\nDCAD/\n", [(1, "DCAD/")]))
# only_zero_words: L07 U24's PILER group, 004-S3RTL holds only 000000 over it; 017-S3SMPIT holds the code
check("only zero words: a range of 000000 holds no program; a word not 0 or no word at all is not that",
      km.only_zero_words({0o77704: 0, 0o77705: 0}.get, 0o77704, 0o77710)
      and not km.only_zero_words({0o77704: 0, 0o77705: 0o146145}.get, 0o77704, 0o77710)
      and not km.only_zero_words({}.get, 0o77704, 0o77710))
# inert_marks: L07 U35 (RP-P2-CONFG) lines 141-144, our npl's MAC text; 016-S3SRPIT holds the words of both regions
U35M = '"8F5UD\n170000\n"-8F5UD\n40100\n"P1; SAA 1 ;"\n'
check("inert marks: a line that is only a library mark becomes empty; a mark with a ';' on its line stays",
      km.inert_marks(U35M) == ('\n170000\n\n40100\n"P1; SAA 1 ;"\n', 2))
# inert_marks: L07 U28 (PH-P2-CONFG-TAB) MAC lines 280-311, shortened. '"SLP22; SLD22' is a test with a ';' (kept) whose
# region the bare '"' closes: that '"' stays, or everything after it is left out (120/120 with every '"' emptied).
# A '"EXPR' line that follows a kept open test closes it in MAC (probe NK02), so it becomes a bare '"'.
U28M = '"8LP3+8DLP3\n177777\n"SLP1;   SLD1\n"SLP22;  SLD22 % X\n"\n177777\n"SLP2; SLD2\n"8DMVC\n1\n"\n-1\n'
check("inert marks: a '\"' that closes a kept test stays; a mark line after a kept test becomes '\"'",
      km.inert_marks(U28M) == ('\n177777\n"SLP1;   SLD1\n"SLP22;  SLD22 % X\n"\n177777\n"SLP2; SLD2\n"\n1\n\n-1\n',
                               3))
# local_place: L07 U24 (MP-P2-PIOC-DRIV), one group placed by PILER. Our words 100250-100257 (COPY DX SD; NXXTB@3
# LDATX; SKP SL DA EQL; JMP *+21; STT ,B MCURB; STX ,B LCURB; NXLB@3 LDATX; STA I (PIXLB) stand in 017-S3SMPIT 30
# words on, at 100300-100307, where the last is STA ,B 43 (004443): PIXLB is a DISP 43 there, which the group's
# distance (shift 0, the image's pool words 000050 ... there) cannot see.
LPWORDS = [0o146117, 0o143350, 0o140045, 0o124021, 0o010437, 0o014440, 0o143360]
LPO = {**{0o100250 + k: w for k, w in enumerate(LPWORDS)}, 0o100257: 0o005021}
LPI = {**{0o100300 + k: w for k, w in enumerate(LPWORDS)}, 0o100307: 0o004443,
       **{0o100250 + k: w for k, w in enumerate([0o50, 0o43, 0o41, 0o42, 0o44, 0o46, 0o101066, 0o044436])}}
LPW = km.local_place(LPO, LPI.get)
check("local place: our STA I (PIXLB is read 30 words on, where the image has STA ,B 43: a DISP",
      LPW(0o100257) == 0o100307 and km.image_kind(0o005021, LPI.get(LPW(0o100257)), LPW(0o100257), 0o43, LPI.get)
      == "disp")
check("local place: words that stand at their own address keep shift 0",
      km.local_shifts(LPO, LPO.get) == {a: 0 for a in LPO})
# the first word after the image's extra words: L07 U15 (MP-P2-2), 017-S3SMPIT 072202-072234. After STT ,B 14MON
# (072206) the image has 16 words of source ND's listing lacks, then the "8DIR block: LDX I (MCLGF (055042, its cell
# 072271 holds 005234), JXZ, LDX I (CMCLG ... Ours has LDX (5234 (054040, MCLGF a SYMBOL in the prelude) right after
# the STT. The 4 words before it stand at shift 0, where the image word is 146151; its own operation stands 16 on.
LSI = {0o072200 + k: w for k, w in enumerate([
    0o124077, 0o150003, 0o150001, 0o135062, 0o054062, 0o144476, 0o010607, 0o146151,
    0o150004, 0o070056, 0o156575, 0o171006, 0o141065, 0o124010, 0o171012, 0o143065,
    0o124005, 0o004601, 0o170401, 0o004602, 0o125044, 0o146115, 0o050607, 0o055042,
    0o133024, 0o055041, 0o171377, 0o142067, 0o124004])}
LSI[0o072271] = 0o005234
LSO = {**{a: LSI[a] for a in range(0o072202, 0o072207)},
       **{0o072207 + k: w for k, w in enumerate([0o054040, 0o133024, 0o055037, 0o171377, 0o142067, 0o124004])}}
LSS = km.local_shifts(LSO, LSI.get)
check("local shifts: the word after the image's extra words takes the shift its own operation stands at (U15 MCLGF)",
      LSS[0o072206] == 0 and LSS[0o072207] == 0o20 and LSS[0o072210] == 0o20
      and km.image_kind(0o054040, LSI[0o072227], 0o072227, 0o5234, LSI.get) == "global")
# clash_values: L07 U30 (PH-P2-OPPSTART). CSGNO is 170404 in SYMBOL-2-LIST and 000002 in N500-SYMBOLS, so the lists
# give it no value. Our STA I (CSGNO at 050664 is STA ,B 4 (004404) in the resident image: 170404 (base 170400)
# fits that word, 2 does not. A name both candidates fit, or neither, gets none.
CVROW = [(1, 0o050664, [0o005101], "")]
CVML = ["STA    I     (CSGNO"]
CVIMG = {0o050664: 0o004404}.get
CVCL = {"CSGNO": {"000002": ["N500-SYMBOLS"], "170404": ["SYMBOL-2-LIST"]}}
check("clash values: CSGNO takes 170404, the value its ,B 4 image word confirms",
      km.clash_values(CVROW, CVML, {"CSGNO"}, {}, CVCL, CVIMG) == {"CSGNO": 0o170404})
check("clash values: no candidate confirmed (both end in other low bits), or a name with a value: none",
      km.clash_values(CVROW, CVML, {"CSGNO"}, {}, {"CSGNO": {"000002": [], "170405": []}}, CVIMG) == {}
      and km.clash_values(CVROW, CVML, {"CSGNO"}, {"CSGNO": 0o2}, CVCL, CVIMG) == {})
check("clash values: two candidates with the same low 8 bits both confirmed: none",
      km.clash_values(CVROW, CVML, {"CSGNO"}, {}, {"CSGNO": {"000004": [], "170404": []}}, CVIMG) == {})

# read_symbol_lists: the one reader of a version's list files, used by kernel-match's callers and by
# docs/measurements/nd-source-pilot2-2026-12-26/place.py symbol_lists. Made-up lists in a temporary folder: the lists
# that exist, in the order asked, a missing one left out; place.symbol_lists gives parse_symbol_lists of them.
import tempfile

_pspec = importlib.util.spec_from_file_location(
    "place", os.path.join(HERE, "..", "..", "docs", "measurements", "nd-source-pilot2-2026-12-26", "place.py"))
place = importlib.util.module_from_spec(_pspec)
_pspec.loader.exec_module(place)
with tempfile.TemporaryDirectory() as sd:
    for nm, text in (("SYMBOL-1-LIST", " TODF=142\r\n"), ("N500-SYMBOLS", "CSGNO=2\r\nSLOCK=23706\r\n"),
                     ("XMSG-SYMBOL-LIST", " TODF=143\r\n")):
        with open(os.path.join(sd, nm + ".SYMB.TXT"), "w", encoding="latin-1", newline="") as f:
            f.write(text)
    rl = km.read_symbol_lists(sd, place.LISTS)
    check("read symbol lists: the lists that exist, in LISTS order, a missing list left out (text read with universal line ends)",
          [n for n, _t in rl] == ["SYMBOL-1-LIST", "N500-SYMBOLS", "XMSG-SYMBOL-LIST"]
          and rl[1][1] == "CSGNO=2\nSLOCK=23706\n")
    check("place.symbol_lists reads through read_symbol_lists: the same base and extra values",
          place.symbol_lists(km, sd) == km.parse_symbol_lists(rl, 1)[:2]
          == ({"TODF": 0o142}, {"CSGNO": 0o2, "SLOCK": 0o23706}))
# LocalImage: L07 U36 (RP-P2-MON-ADP), group 0 placed by MNADP. Our GTSEG (`A:="FREDS"+"BFIELD".BPIUSIX`, refused
# while BPIUS had no DISP) is at 124403; in 016-S3SRPIT it is at 124424, 21 words on, after the `@LIB CXCPU` code
# L07 holds and ours not. statement_shift looks SHIFT_REACH (8) words each way, so at our own address it found
# nothing and read STA/JMP words; through the view it stands at 0 and reads LDA (FREDS, LDX (144200, ADD ,X -21.
LIO = dict(zip(range(0o124365, 0o124407), [
    0o004421, 0o170404, 0o004420, 0o000422, 0o001021, 0o044021, 0o146035, 0o153315, 0o125017, 0o124004,
    0o143050, 0o124002, 0o135014, 0o125014, 0o044014, 0o054014, 0o004411, 0o125010]))
LII = dict(zip(range(0o124400, 0o124431), [
    0o125031, 0o045031, 0o131002, 0o135030, 0o045030, 0o130013, 0o004421, 0o170404,
    0o004420, 0o000422, 0o001022, 0o044022, 0o146035, 0o153315, 0o125020, 0o124004,
    0o143050, 0o124002, 0o135015, 0o125015, 0o044015, 0o054015, 0o062357, 0o004411, 0o125010]))
LIV = km.LocalImage(LII.get, km.local_shifts(LIO, LII.get))
check("local image: our GTSEG at 124403 is the image's 124424; through the view the refused statement is at shift 0",
      LIV.at(0o124403) == 0o124424 and km.statement_shift(LIO, LIV.get, 0o124403) == 0
      and LIV.start_of(0o124403) == 0o124424 and km.statement_shift(LIO, LII.get, 0o124403) == 0
      and [LIV.get(0o124403 + k) for k in range(3)] == [0o044015, 0o054015, 0o062357])
check("local image: place() is local_place (own shift, 0 off our words); at() takes the shift of the word below",
      LIV.place(0o124403) == km.local_place(LIO, LII.get)(0o124403) == 0o124424
      and LIV.place(0o130000) == 0o130000 and LIV.at(0o124410) == 0o124431 and LIV.at(0o124000) == 0o124000)
# L07 U38 (RP-P2-MSYSU) line 134 `IF "BFIELD".PASSTYPE=0 THEN`, refused while PASST had no DISP: our words before it
# (MSYSU from 132567) stand in 016-S3SRPIT at their own address, and the image has the statement at 132604 (LDX
# (144200, LDA ,X -141). Our words after it are 2 short, and in the run the view had moved 2 there (at(132604) was
# 132606; the shifts are given here as the run had them). Nothing fits there (our JAZ jumps 5, the image's 15), so
# the plain rule's own address is read: the view's shift (2) is within the plain search's reach, and through the view
# a false fit stood at 132606.
MSO = dict(zip(range(0o132567, 0o132610), [
    0o135000, 0o170404, 0o150307, 0o054422, 0o135000, 0o004423, 0o054422, 0o170400, 0o135000, 0o170777,
    0o004425, 0o045000, 0o131005, 0o054000, 0o044000, 0o004412, 0o125000]))
MSI = dict(zip(range(0o132567, 0o132612), [
    0o135145, 0o170404, 0o150307, 0o054422, 0o135142, 0o004423, 0o054422, 0o170400, 0o135137, 0o170777,
    0o004425, 0o045135, 0o131015, 0o054134, 0o046237, 0o131404, 0o044132, 0o004412, 0o125131]))
MSV = km.LocalImage(MSI.get, {a: (2 if a >= 0o132604 else 0) for a in MSO})
MSX = km.statement_shift(MSO, MSV.get, 0o132604)
check("statement shift through a view: a view shift within reach is not searched; our own address (U38 line 134)",
      MSV.at(0o132604) == 0o132606 and MSV.start_of(0o132604 + MSX) == 0o132604
      and km.statement_shift(MSO, MSI.get, 0o132604) == 0)
# disp_decl: the prelude's DISP is written only for a value that fits (U36: BPIUS 144157 and BC1SE 144061, BFIELD
# fields; the real NPL-1896D answers ILL. DISP and makes each a cell NAME=*;0, two words before MNADP in ours);
# otherwise the stand-in is a global whose MAC word is the list value (disp_or_global), no cell
check("disp decl: a value outside -128..127 gives no DISP text; one inside gives it",
      km.disp_decl(0o144157, "INTEGER", "BPIUS") is None
      and km.disp_decl(0o177757, "INTEGER", "BPIUS") == "DISP 177757; INTEGER BPIUS; PSID")
lDN, dDN, mDN = km.uses_prelude(["INTEGER BC1SE", "INTEGER PASST"], {"BC1SE": 0o144061, "PASST": 0o177637},
                              set(), {"BC1SE": {"read": 1}, "PASST": {"read": 1}}, "default",
                              corpus={"BC1SE": "disp", "PASST": "disp"})
check("uses prelude: a DISP form whose list value does not fit is a global with the list value, and said",
      lDN == ["INTEGER BC1SE", "DISP 177637; INTEGER PASST; PSID"] and mDN == {"BC1SE"}
      and km.DISP_NOT_FIT in dDN["BC1SE"][1])
sys.exit(1 if FAILS else 0)
