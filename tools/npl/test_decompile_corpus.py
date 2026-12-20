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

if fails:
    print("%d failed" % fails)
    sys.exit(1)
print("passed")
