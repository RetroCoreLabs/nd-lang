#!/usr/bin/env python3
"""dis2mac.py - one routine of nd100_disasm.py output (NDInsight tools/boot-floppy/tools) -> MAC text
in the form our NPL compiler writes, so that npl-decomp.py can read it.

  python3 -I tools/npl-decomp/dis2mac.py DIS.txt SYMS.txt FIRST LAST POOL-END > OUT.mac

DIS.txt    lines "ADDR  WORD  TEXT ; target=ADDR" (all octal addresses)
SYMS.txt   NAME=octal lines (SINTRAN SYMBOLS/<version>/*.SYMB.TXT)
FIRST LAST octal addresses of the routine's first and last instruction
POOL-END   octal address of the last literal word after the routine

Feasibility prototype. What it does, and nothing more:
  - a P-relative operand whose target is in the literal pool (LAST+1 .. POOL-END) becomes a MAC
    literal: "(NAME" (or "I (NAME" when indirect), NAME = a symbol whose value is the pool word,
    else the octal value;
  - a P-relative operand whose target is inside the routine becomes a label L<octal address>;
  - "n,X" with a decimal displacement becomes ",X <octal n>";
  - "SKP Dy REL Sx" is written in the compiler's order "SKP Sx Dy REL";
  - every other instruction is written as the disassembler printed it (npl-decomp.py then keeps it
    as an inline MAC line).
The words of the literal pool are not written: the compiler's )FILL makes them again.
"""
import re
import sys


def main():
    dis, syms, first, last, pend = sys.argv[1], sys.argv[2], int(sys.argv[3], 8), int(sys.argv[4], 8), int(sys.argv[5], 8)
    byval = {}
    for l in open(syms, encoding="latin-1"):
        m = re.match(r"\s*([A-Z0-9]+)=([0-7]+)\s*$", l)
        if m:
            byval.setdefault(int(m.group(2), 8), []).append(m.group(1))
    words = {}
    ins = []
    for l in open(dis, encoding="latin-1"):
        m = re.match(r"([0-7]{6})\s+([0-7]{6})\s+(.*?)\s*(?:;\s*(.*))?$", l.rstrip())
        if not m:
            continue
        a, w = int(m.group(1), 8), int(m.group(2), 8)
        words[a] = w
        if first <= a <= last:
            ins.append((a, m.group(3), m.group(4) or ""))
    targets = set()
    for a, t, note in ins:
        m = re.search(r"target=([0-7]+)", note)
        if m and first <= int(m.group(1), 8) <= last + 1 and not (" I " in " " + t + " " or int(m.group(1), 8) > last and not t.startswith("J")):
            targets.add(int(m.group(1), 8))
    names = {}

    def name_of(v):
        n = sorted(byval.get(v, []))
        if len(n) > 1:
            sys.stderr.write("dis2mac: value %06o has %d names %s, first taken\n" % (v, len(n), " ".join(n)))
        return n[0] if n else "%o" % v

    out = [""]
    entry = name_of(first)
    out.append("              %s=*" % entry)
    for a, t, note in ins:
        if a in targets and a != first:
            out.append("              L%o=*" % a)
        tok = t.split()
        m = re.search(r"target=([0-7]+)", note)
        tgt = int(m.group(1), 8) if m else None
        if tgt is not None and "*" in t:
            ind = " I" if " I " in " " + t + " " else ""
            op = tok[0]
            if last < tgt <= pend and (tgt not in targets or not op.startswith("J")):
                line = "%-6s%s     (%s" % (op, ind, name_of(words[tgt]))
            elif tgt in targets:
                line = "%-14s%sL%o" % (op, ind and "I ", tgt) if ind else "%-14sL%o" % (op, tgt)
            else:
                line = t
            out.append(line)
            continue
        m = re.fullmatch(r"(\w+)\s+(-?\d+),X", t)
        if m:
            out.append("%-4s,X        %o" % (m.group(1), int(m.group(2)) & 0o177777))
            continue
        m = re.fullmatch(r"SKP\s+(D\w)\s+(\w+)\s+(S\w)", t)
        if m:
            out.append("SKP   %s  %s  %s" % (m.group(3), m.group(1), m.group(2)))
            continue
        # the disassembler prints COPY and EXIT as the register-add word they are encoded in
        m = re.fullmatch(r"RADD\s+CLD\s+(S\w)\s+(D\w)", t)
        if m:
            out.append("COPY  %s  %s" % (m.group(1), m.group(2)))
            continue
        if re.fullmatch(r"RADD\s+AD1\s+CLD\s+SL\s+DP", t):
            out.append("EXIT AD1")
            continue
        out.append(t)
    if last + 1 in targets:
        out.append("              L%o=*" % (last + 1))
    kills = sorted("L%o" % a for a in targets if a != first)
    out.append(")FILL")
    if kills:
        out.append(")KILL " + " ".join(kills))
    out += ["%", ")LINE", "%"]
    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
