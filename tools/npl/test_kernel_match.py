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
check("marks become mac -m options",
      km.mark_args(["8N500", "8SCSI"]) == ["-m", "8N500", "-m", "8SCSI"])

# SYMBOL-1-LIST.SYMB.TXT: CRLF lines "NAME=octal", the name right-aligned in 5 columns; lines with
# a comma name (",ST=000007") are register names, not outside names. A name with two values is not
# usable (the rule never takes a name with more than one value).
sl = " TODF=000142\r\nMIFLA=177770\r\n  ,ST=000007\r\nDUPLI=000001\r\nDUPLI=000002\r\n 5PIT=000005\r\n"
check("symbol list: right-aligned names, one value each, duplicates and comma names left out",
      km.parse_symbol_list(sl) == {"TODF": 0o142, "MIFLA": 0o177770, "5PIT": 0o5})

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
      and not macv_d)
check("value in MAC: a DOUBLE stand-in's word NAME=*;0;0 becomes NAME=octal",
      km.rewrite_mac("WIDEV=*;0;0\nX=*;0;0;0\n", ["WIDEV", "X"], {"WIDEV": 0o200}) == "WIDEV=200\nX=*;0;0;0\n")
check("routine ranges: SUBR to RBUS, 1-based, after the prelude",
      km.routine_ranges(["INTEGER A", "  SUBR F", "F: EXIT", "  RBUS", "SUBR G", "RBUS"], 1) == [(2, 4), (5, 6)])

sys.exit(1 if FAILS else 0)
