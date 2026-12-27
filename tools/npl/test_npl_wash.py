#!/usr/bin/env python3
"""Unit tests for tools/npl/npl-wash.py (ND's NPL source washed, and our decompiled NPL text compared with it).

    python3 -I tools/npl/test_npl_wash.py

Small made-up listing lines in the form of the s3vs-4 NPL files (six-digit address column, CR LF line ends), no
NDInsight files needed. Exit 0 when every case passes.
"""
import importlib.util
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("npl_wash", os.path.join(HERE, "npl-wash.py"))
nw = importlib.util.module_from_spec(spec)
spec.loader.exec_module(nw)

FAILS = []


def check(name, cond):
    if not cond:
        FAILS.append(name)
        print("FAIL", name)
    else:
        print("ok  ", name)


# Lines as they stand in NPL/RP-P2-MONCALLS.NPL (address column, % comments, blank runs, CR LF).
SRC = (b"076223   @DEV (S-S-L)RP-P2-MONCALLS:NPL\r\n"
       b"076223   %======== CX - RPIT ========\r\n"
       b"076223   SUBR PLREE,FINDINDEX\r\n"
       b"106045\r\n"
       b"106045   INTEGER CLIST:=SEGN,SEGN\r\n"
       b"106055   PLREE: CALL FINDINDEX;GO FAR RETU\r\n"
       b"106057          A:=ZXREG     % COMMENT; WITH A SEMICOLON\r\n"
       b"106060          *1BANK                 % MAC COMMENT\r\n"
       b"106102             WHILE A >< ##'              %\r\n"
       b"106103          T:=##%;A:=1\r\n"
       b"106104          FINDINDEX: X:=:L; *EXIT\r\n"
       b"106106   RBUS\r\n")


def main():
    lines = nw.read_source_bytes(SRC)
    w = nw.wash(lines)
    check("address column, comments and blank lines go", w[0] == "@DEV (S-S-L)RP-P2-MONCALLS:NPL"
          and not any("%" in x and "#%" not in x for x in w) and "" not in w)
    check("one statement per line, label on a line of its own",
          w[1:8] == ["SUBR PLREE,FINDINDEX", "INTEGER CLIST:=SEGN,SEGN", "PLREE:", "CALL FINDINDEX",
                     "GO FAR RETU", "A:=ZXREG", "*1BANK"])
    check("a ' after ## is a character, not a quote", w[8] == "WHILE A >< ##'")
    check("a % after ## is a character constant, not a comment; ; after it splits",
          w[9:11] == ["T:=##%", "A:=1"])
    check("a * after a label runs to the end of the line", w[11:14] == ["FINDINDEX:", "X:=:L", "*EXIT"])
    check("parity bit is taken off", nw.wash(nw.read_source_bytes(b"\xb0\xb0\xb0\xb0\xb0\xb0   A:=1\r\n")) == ["A:=1"])

    # IP-P2-1.NPL (U06) 881-888, 896-906: the UIOX call's printed expansion is not source
    mx = (b"047207  )MCDEF UIOX  $FUNIX\r\n\r\n        LDT   HDEV ,B\r\n        AAT  $FUNIX\r\n\r\n        IOXT\r\n"
          b"\r\n]\r\n047215          UIOX  RSTAT\r\n\r\n047215\r\n047215          LDT   HDEV ,B\r\n"
          b"047216          AAT   RSTAT\r\n047216\r\n047217          IOXT\r\n047220\r\n047220\r\n"
          b"047220          STA   USTAT ,B\r\n")
    check("a macro call's printed expansion is washed away, the definition and the call kept",
          nw.wash(nw.read_source_bytes(mx)) == [")MCDEF UIOX $FUNIX", "LDT HDEV ,B", "AAT $FUNIX", "IOXT", "]",
                                                "UIOX RSTAT", "STA USTAT ,B"])

    toks = nw.tokens("T:=##%;A:=:L")
    check("tokens keep ##% and :=: whole", toks == ["T", ":=", "##%", ";", "A", ":=:", "L"])

    src = nw.routines(w)
    check("source routines are the SUBR entries", sorted(src) == ["FINDI", "PLREE"])
    check("a routine runs to the next entry label", src["PLREE"][0]["stmts"] ==
          ["CALL FINDINDEX", "GO FAR RETU", "A:=ZXREG", "*1BANK", "WHILE A >< ##'", "T:=##%", "A:=1"])
    check("the last routine ends at RBUS", src["FINDI"][0]["stmts"] == ["X:=:L", "*EXIT"])

    ours = nw.wash(["SUBR PLREE,S1001,FINDI", "PLREE: CALL FINDI", "GO FAR RETU", "S1001: A:=ZXREG",
                    "INTEGER ARRAY S1002:=(1,2,3)", "*1BANK", "FINDI: X:=:L", "*EXIT", "RBUS"])
    rows = nw.compare(src, nw.routines(ours, names=set(src)))
    by = {r["name"]: r for r in rows}
    check("our label not in the source stays inside the routine before it", "S1001" not in by
          and by["PLREE"]["ours_array_lines"] == 1 and by["PLREE"]["src_array_lines"] == 0)
    check("star lines counted in both", by["PLREE"]["ours_star_lines"] == 1 and by["PLREE"]["src_star_lines"] == 1
          and by["FINDI"]["ours_star_lines"] == 1)
    check("same routine has similarity 1", by["FINDI"]["similarity"] == 1.0)
    long = nw.routines(nw.wash(["SUBR FINDINDEX", "FINDINDEX: CALL ZXREGISTER", "RBUS"]))
    short = nw.routines(nw.wash(["SUBR FINDI", "FINDI: CALL ZXREG", "RBUS"]), names=set(long))
    check("a long name and its five characters count as the same token",
          nw.compare(long, short)[0]["similarity"] == 1.0)
    check("different routine has similarity under 1", by["PLREE"]["similarity"] < 1.0)
    check("name agreement: ZXREG and RETU found, FINDINDEX by five characters",
          by["PLREE"]["names_found"] == by["PLREE"]["names_total"] and by["PLREE"]["names_total"] >= 3)

    if FAILS:
        print("%d FAILED" % len(FAILS))
        return 1
    print("all passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
