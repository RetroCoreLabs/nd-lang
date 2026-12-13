#!/usr/bin/env python3
"""gen-lengths.py - write src/planc/be-nd500/jumps_forms.inc: the opcode length and the operand classes
of every typed word and register word of src/planc/fe/asm500_words.inc, found by ASSEMBLING the forms
with nd500-as (WSL side: nd500-as and nd500-dump on the PATH).

    python3 tools/oracle/gen-lengths.py > src/planc/be-nd500/jumps_forms.inc

For each word and each letter it takes the word allows (the tables of asm500_words.inc) it assembles
the line with the operands all names (five bytes each) and reads the length of two copies and of four
copies (nd500-as rounds the text up to an even length), which gives the opcode length. Then for each
operand place it puts the constants $5, $200 and $40000 in place of the name: if the assembler
refuses a constant the place is class D (a place that is written to or an address), else the lengths
of $200 and $40000 give the class: 2 and 2 B, 3 and 3 H, 3 and 5 W. Where the class is the letter's
own for every letter it is written T (the type of the instruction). The rows that the file
jumps.c has by hand were reproduced by this method before it was used for new ones. A word that
nd500-as does not know (WHOLE, PLCCN, REXT, AREMB ...) gets no row, and a line with it stops the
compiler with the line in the message, as for every line of unknown length.
"""
import collections
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
WORDS = os.path.join(HERE, "..", "..", "src", "planc", "fe", "asm500_words.inc")
src = open(WORDS).read()
typed = re.findall(r'\{"(\w+)", ([A-Za-z0-9_| ]+), (\d+), (\d+)\}',
                   src.split("a5_register_words[]")[0])
regw = re.findall(r'\{"(\w+)", ([A-Za-z0-9_| ]+), (\d+), (\d+)\}',
                  src.split("a5_register_words[]")[1].split("a5_plain_words")[0])
LET = {"A5L_W": "w", "A5L_H": "h", "A5L_BY": "by", "A5L_F": "f", "A5L_D": "d"}
COL = {"by": 1, "h": 2, "w": 3, "f": 4, "d": 5}
OWN = {"by": "B", "h": "H", "w": "W", "f": "W", "d": "W"}
TMP = tempfile.mkdtemp()
CACHE = {}


def length(line):
    if line in CACHE:
        return CACHE[line]

    def size(copies):
        with open(TMP + "/t.s", "w") as f:
            f.write("        .text\n" + ("        %s\n" % line) * copies)
        r = subprocess.run(["nd500-as", TMP + "/t.s", "-o", TMP + "/t.o"],
                           capture_output=True, text=True)
        if r.returncode != 0:
            return None
        d = subprocess.run(["nd500-dump", "-h", TMP + "/t.o"], capture_output=True,
                           text=True).stdout
        return int(re.search(r"Text size:\s+(\d+)", d).group(1))

    a, b = size(4), size(2)
    CACHE[line] = None if a is None or b is None else (a - b) // 2
    return CACHE[line]


def operand_class(prefix, k, j):
    names = ["zz"] * k

    def build(op):
        ops = list(names)
        ops[j] = op
        return "%s %s" % (prefix, ",".join(ops))

    base = length(build("zz"))
    if base is None:
        return "?"
    if length(build("$5")) is None:
        return "D"
    c200, c40000 = length(build("$200")), length(build("$40000"))
    if c200 is None or c40000 is None:
        return "D"
    return {(2, 2): "B", (3, 3): "H", (3, 5): "W"}.get((c200 - base + 5, c40000 - base + 5), "?")


def row(kind, word, mask, lo, hi):
    if word.startswith("LOOP"):
        return None
    k = int(lo) if int(lo) > 0 else int(hi)
    cols = [0] * 6
    classes = {}
    for lt in mask.replace(" ", "").split("|"):
        letter = LET[lt]
        pre = "%s %s" % (letter, word.lower()) if kind == "T" else "%s1 %s" % (letter, word.lower())
        if k == 0:
            n = length(pre)
            if n is not None:
                cols[COL[letter]] = n
                classes[letter] = ""
            continue
        n = length("%s %s" % (pre, ",".join(["zz"] * k)))
        if n is None:
            continue
        cols[COL[letter]] = n - 5 * k
        classes[letter] = "".join(operand_class(pre, k, j) for j in range(k))
    if not any(cols):
        return None
    noreg = ""
    for j in range(k):
        refused = False
        for lt in mask.replace(" ", "").split("|"):
            letter = LET[lt]
            if letter not in classes:
                continue
            pre = "%s %s" % (letter, word.lower()) if kind == "T" else "%s1 %s" % (letter, word.lower())
            ops = ["zz"] * k
            ops[j] = "r2"
            if length("%s %s" % (pre, ",".join(ops))) is None:
                refused = True
        noreg += "x" if refused else "."
    width = max(len(v) for v in classes.values())
    final = ""
    for j in range(width):
        seen = set((l, v[j]) for l, v in classes.items() if j < len(v))
        vals = set(c for _, c in seen)
        if len(vals) == 1:
            final += vals.pop()
        elif all(c == OWN[l] for l, c in seen):
            final += "T"
        else:
            final += "?"
    return cols, final, classes, noreg


out = []
out.append("/*")
out.append(" * jumps_forms.inc - generated by tools/oracle/gen-lengths.py from nd500-as; do not edit.")
out.append(" * Opcode lengths and operand classes of the words of src/planc/fe/asm500_words.inc, as the form")
out.append(" * table of jumps.c (BI, BY, H, W, F, D; 0: no such form or nd500-as does not know it).")
out.append(" * Looked up behind the hand-made rows of jumps.c, which win.")
out.append(" */")
for name, items, kinds in (("generated_typed_forms", typed, "T"), ("generated_register_forms", regw, "R")):
    out.append("static const form %s[] = {" % name)
    for word, mask, lo, hi in items:
        if kinds == "R" and word in ("AND", "OR", "XOR"):
            continue
        r = row(kinds, word, mask, lo, hi)
        if r is None:
            continue
        cols, final, classes, noreg = r
        out.append('    {"%s", {%s}, "%s", "%s"}, /* %s */' % (
            word.lower(), ", ".join(str(c) for c in cols), final, noreg,
            " ".join("%s:%s" % kv for kv in classes.items())))
    out.append("};")
print("\n".join(out))
