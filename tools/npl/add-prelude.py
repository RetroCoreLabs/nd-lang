#!/usr/bin/env python3
"""add-prelude.py - make a cleaned SINTRAN unit compilable on its own.

  python -I tools/npl/add-prelude.py IN.npl > OUT.npl

The SINTRAN units were compiled in one session and use names that other units declare. To use a
unit as a test of the compiler without that session, every name the unit uses but does not
declare, label or define is declared first as `INTEGER NAME`. The result is not the SINTRAN
code: it is an input that both the real compiler and ours read, and that makes them go through
the unit's statements. The text the real compiler writes for it is the golden file.

A name counts as defined when it is a register, a reserved word, a label (NAME followed by a
colon), or stands in a line that holds a declaration word (INTEGER DOUBLE TRIPLE REAL SYMBOL SUBR
DATA DISP BASE POINTER ARRAY). Comments (%), inline MAC lines (*), commands (@) and @MAC blocks
are not looked at.
"""
import re
import sys

RESERVED = set("""INTEG DOUBL TRIPL REAL ARRAY POINT SYMBO DATA BASE ESAB DISP PSID SUBR RBUS GO CALL IF THEN ELSE FI
WHILE AND OR FOR STEP TO DO OD EXIT EXITA FAR XOR MIN BONE BZERO SHZ SH SHR SHL GOSW BIT NBIT
A X T B L D P AD TAD K Z Q O C M""".split())
DECL = set("INTEG DOUBL TRIPL REAL SYMBO SUBR DATA DISP BASE POINT ARRAY".split())
ID = re.compile(r"[A-Z0-9]+")


def strip_text(line):
    """code part of a line: no comment, no strings, no character constants"""
    out = []
    i = 0
    while i < len(line):
        c = line[i]
        if c == "%":
            break
        if c == "*" and (not "".join(out).strip() or "".join(out).rstrip().endswith(";")):
            break          # an inline MAC statement: the rest of the line is MAC text
        if c == "'":
            j = line.find("'", i + 1)
            i = len(line) if j < 0 else j + 1
            continue
        if c == "#":
            i += 3 if line[i + 1:i + 2] == "#" else 3
            continue
        if c == '"':
            j = line.find('"', i + 1)
            out.append(" " + line[i + 1:j if j > 0 else len(line)].replace("+", " ").replace("-", " ") + " ")
            i = len(line) if j < 0 else j + 1
            continue
        out.append(c)
        i += 1
    return "".join(out)


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: add-prelude.py IN.npl")
    with open(sys.argv[1], "r", newline="") as f:
        text = f.read()
    lines = text.split("\n")
    used = []
    defined = set()
    in_mac = False
    for raw in lines:
        s = raw.strip()
        if in_mac:
            if s == "@":
                in_mac = False
            continue
        if s.startswith("*") or s.startswith("@"):
            if s.upper().startswith("@MAC"):
                in_mac = True
            continue
        code = strip_text(raw).upper()
        toks = [(m.group(0), m.start(), m.end()) for m in ID.finditer(code)]
        names = []
        for t, a, b in toks:
            if not re.search("[A-Z]", t):
                continue
            n = t[:5]
            if n in RESERVED:
                continue
            names.append((n, a, b))
        decl_line = any(t[:5] in DECL for t, a, b in toks)
        for n, a, b in names:
            rest = code[b:].lstrip()
            if rest.startswith(":") and not rest.startswith(":="):
                defined.add(n)
            elif decl_line:
                defined.add(n)
            else:
                if n not in used:
                    used.append(n)
    pre = []
    for n in used:
        if n not in defined:
            pre.append("INTEGER " + n)
    sys.stdout.write("\n".join(pre) + ("\n" if pre else "") + text)


main()
