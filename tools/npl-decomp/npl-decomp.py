#!/usr/bin/env python3
r"""npl-decomp.py - a small prototype: MAC text as our NPL compiler (src/npl/compiler) writes it -> NPL text.

  python3 -I tools/npl-decomp/npl-decomp.py IN.mac [SYMS] > OUT.npl
  python3 -I tools/npl-decomp/npl-decomp.py --safe IN.mac [SYMS] > OUT.npl

Feasibility prototype only (docs/measurements/npl-to-mac-patterns-2026-12-12.md). Every MAC line
that matches a pattern measured on our compiler becomes an NPL statement; every other line becomes
an inline MAC line (`*` + the line, which the compiler copies out unchanged), so the output always
compiles. The check is the round trip: compile the output again and compare the MAC text.

--safe   no IF / DO structures: the compiler's own numbered labels (,0001 ...) and the jumps to
         them stay inline MAC lines. Used when the structured output does not round-trip.
SYMS     optional NAME=octal-address lines; given names are only reported (a disassembly of real
         bytes would need them to name addresses; the MAC text of our compiler already has names).

Patterns (all measured with our compiler, 2026-12-12):
  V=*;0  INTEGER V      V=*;0;0 DOUBLE    V=*;0;0;0 TRIPLE    V=* + *n/  INTEGER ARRAY V(n)
  LDA V / LDA I (G / LDA (V / LDA (n      A:=V / A:=G (global) / A:="V" / A:=n
  STA, STT, STX, STD; LDT, LDX, LDD       =: and := for T X AD
  SAA n / SAT / SAX ; COPY DA            A:=n ; A:=0
  AAA n / AAT / AAX                      A+n / A-n
  ADD SUB MPY AND ORA                    A+ A- A* A/\ A\/
  COPY Sx Dy  y:=x      COPY Dy Sx  x=:y    SWAP Sx Dy  y:=:x
  RADD RSUB RAND RORA REXO Sx Dy         y+x y-x y/\x y\/x y XOR x
  SHA|SHT|SHD|SAD [ZIN|ROT|LIN] [SHR] n  r SHZ|SH|SHR|SHL [-]n
  BSET ONE|ZRO Dy n0                     y BONE n / y BZERO n
  MIN V, EXIT, EXIT AD1, JMP L, JMP I (L, JPL I (S       MIN V, EXIT, EXITA, GO L, GO FAR L, CALL S
  JAF/JAZ/JAP/JAN ,n ... ,n=*            IF A=0 / A><0 / A<0 / A>=0 THEN ... FI
  SKP Sx Dy rel; JMP ,n ... ,n=*         IF y rel x THEN ... FI
  cond jump to L, then ,n=*              IF c GO L
  ,k=* ... JMP ,k  ,k+1=*                DO ... OD ; a cond jump to ,k+1 inside is WHILE
"""
import re
import sys

REG_S = {"SA": "A", "ST": "T", "SD": "D", "SX": "X", "SB": "B", "SL": "L", "SP": "P"}
REG_D = {"DA": "A", "DT": "T", "DD": "D", "DX": "X", "DB": "B", "DL": "L", "DP": "P"}
LOAD = {"LDA": "A", "LDT": "T", "LDX": "X", "LDD": "AD"}
STORE = {"STA": "A", "STT": "T", "STX": "X", "STD": "AD"}
SETI = {"SAA": "A", "SAT": "T", "SAX": "X"}
ADDI = {"AAA": "A", "AAT": "T", "AAX": "X"}
AOP = {"ADD": "+", "SUB": "-", "MPY": "*", "AND": "/\\", "ORA": "\\/"}
ROP = {"RADD": "+", "RSUB": "-", "RAND": "/\\", "RORA": "\\/", "REXO": " XOR "}
SHREG = {"SHA": "A", "SHT": "T", "SHD": "D", "SAD": "AD"}
SHKIND = {"ZIN": "SHZ", "ROT": "SHR", "LIN": "SHL", None: "SH"}
REL = {"LST": "<", "GRE": ">=", "EQL": "=", "UEQ": "><", "MLST": "<<", "MGRE": ">>="}
MIRROR = {"<": ">", ">=": "<=", "=": "=", "><": "><", "<<": ">>", ">>=": "<<="}
NEG = {"LST": "GRE", "GRE": "LST", "EQL": "UEQ", "UEQ": "EQL", "MLST": "MGRE", "MGRE": "MLST"}
JA_THEN = {"JAF": "A=0", "JAZ": "A><0", "JAP": "A<0", "JAN": "A>=0"}   # skip the body
JA_GO = {"JAZ": "A=0", "JAF": "A><0", "JAN": "A<0", "JAP": "A>=0"}     # jump when true
NAME = re.compile(r"^,?[A-Z0-9]+$")
NUMLAB = re.compile(r"^,([0-7]{4})$")


def plain(n):
    """A MAC name back to the NPL name: names that are MAC words carry a comma in front."""
    return n[1:] if n.startswith(",") and not NUMLAB.match(n) else n


def num(s):
    """An octal MAC number as NPL text, a word above 177600 as a negative number."""
    v = int(s, 8)
    return "-" + format(0o200000 - v, "o") if v >= 0o177600 else format(v, "o")


def is_num(s):
    return re.fullmatch(r"[0-7]+", s) is not None


class Ctx:
    def __init__(self):
        self.glob = set()     # names declared outside a SUBR (INTEGER/DOUBLE/TRIPLE)
        self.loc = set()      # this routine's locals
        self.arrays = set()
        self.labels = set()   # labels written with NAME:


def operand(tok, rest, c, allow_const):
    """The NPL operand for the address part of a memory instruction, or None."""
    if rest == ["I"] and tok.startswith("("):
        n = plain(tok[1:])
        return n if n in c.glob else None
    if rest:
        return None
    if tok.startswith("("):
        t = tok[1:]
        if is_num(t) and allow_const:
            return num(t)
        n = plain(t)
        if n in c.loc or n in c.glob:
            return '"' + n + '"'
        return None
    n = plain(tok)
    return n if n in c.loc else None


def stmt(line, c):
    """One MAC line -> one NPL statement, or None."""
    t = line.split()
    if not t:
        return None
    op = t[0]
    if line.startswith(" ") and len(t) == 1 and t[0].endswith("=*"):
        return None
    if op == "EXIT":
        return {1: "EXIT", 2: "EXITA" if t[1:] == ["AD1"] else None}.get(len(t))
    if op in LOAD or op in STORE or op in AOP or op in ("MIN", "STZ"):
        if len(t) < 2:
            return None
        if t[1] == ",X" and len(t) >= 3:   # LDA ,X I (AR  = array element through X
            if t[2:3] == ["I"] and len(t) == 4 and plain(t[3][1:]) in c.arrays and op in ("LDA", "STA"):
                return ("A:=%s(X)" if op == "LDA" else "A=:%s(X)") % plain(t[3][1:])
            return None
        v = operand(t[-1], t[1:-1], c, op in ("LDA", "AND", "ORA", "ADD", "SUB"))
        if v is None:
            return None
        if op in LOAD:
            return "%s:=%s" % (LOAD[op], v)
        if op in STORE:
            return "%s=:%s" % (STORE[op], v) if not v.startswith('"') else None
        if op == "MIN":
            return "MIN " + v if not v.startswith('"') else None
        if op == "STZ":
            return "0=:" + v if not v.startswith('"') else None
        return "A%s%s" % (AOP[op], v)
    if op in SETI and len(t) == 2 and is_num(t[1]):
        return "%s:=%s" % (SETI[op], num(t[1]))
    if op in ADDI and len(t) == 2 and is_num(t[1]):
        v = num(t[1])
        return ADDI[op] + (v if v.startswith("-") else "+" + v)
    if op == "COPY" and len(t) == 2 and t[1] in REG_D:
        return REG_D[t[1]] + ":=0"
    if op == "COPY" and len(t) == 4 and t[1:] == ["DA", "SA", "CM1"]:
        return "A-,"
    if op in ("COPY", "SWAP") and len(t) == 3:
        a, b = t[1], t[2]
        if a in REG_S and b in REG_D:
            return "%s%s%s" % (REG_D[b], ":=" if op == "COPY" else ":=:", REG_S[a])
        if op == "COPY" and a in REG_D and b in REG_S:
            return "%s=:%s" % (REG_S[b], REG_D[a])
        return None
    if op in ROP and len(t) == 3 and t[1] in REG_S and t[2] in REG_D:
        return "%s%s%s" % (REG_D[t[2]], ROP[op], REG_S[t[1]])
    if op in SHREG:
        f = t[1:]
        kind = None
        if f and f[0] in ("ZIN", "ROT", "LIN"):
            kind = f.pop(0)
        neg = False
        if f and f[0] == "SHR":
            neg = True
            f.pop(0)
        if len(f) == 1 and is_num(f[0]):
            return "%s %s %s%s" % (SHREG[op], SHKIND[kind], "-" if neg else "", f[0])
        return None
    if op == "BSET" and len(t) == 4 and t[1] in ("ONE", "ZRO") and t[2] in REG_D and re.fullmatch(r"[0-7]?0", t[3]):
        return "%s %s %s" % (REG_D[t[2]], "BONE" if t[1] == "ONE" else "BZERO", t[3][:-1] or "0")
    if op == "JMP" and len(t) == 2 and NAME.match(t[1]) and not NUMLAB.match(t[1]):
        n = plain(t[1])
        return "GO " + n if (n in c.labels or n in c.loc) else None
    if op == "JMP" and t[1:2] == ["I"] and len(t) == 3 and t[2].startswith("("):
        n = plain(t[2][1:])
        return "GO FAR " + n if n in c.labels else None
    if op == "JPL" and t[1:2] == ["I"] and len(t) == 3 and t[2].startswith("("):
        return None if is_num(t[2][1:]) else "CALL " + plain(t[2][1:])
    return None


def cond_of(line, then_form):
    """A conditional jump/skip line -> (NPL condition text, target or None, needs following JMP)."""
    t = line.split()
    if not t:
        return None
    if t[0] in JA_THEN and len(t) == 2:
        return (JA_THEN if then_form else JA_GO)[t[0]], t[1], False
    if t[0] == "SKP" and t[-1] in REL:
        rel = t[-1] if then_form else NEG[t[-1]]
        mid = t[1:-1]
        s = [REG_S[x] for x in mid if x in REG_S]
        d = [REG_D[x] for x in mid if x in REG_D]
        if len(mid) != len(s) + len(d) or len(s) > 1 or len(d) > 1:
            return None
        x = s[0] if s else "0"
        y = d[0] if d else "0"
        r = REL[rel]
        if x == "A" or y == "0":        # the NPL form starts with a register
            x, y, r = y, x, MIRROR[r]
        if y == "0":
            return None
        return "%s%s%s" % (y, r, x), None, True
    if t[0] == "BSKP" and len(t) == 4 and t[2] in REG_D and t[1] in ("ONE", "ZRO") and re.fullmatch(r"[0-7]?0", t[3]):
        one = (t[1] == "ONE") == then_form
        return "%s %s %s" % (REG_D[t[2]], "BIT" if one else "NBIT", t[3][:-1] or "0"), None, True
    return None


class Fail(Exception):
    pass


def structure(lines, c, out, label_prefix):
    """Structured statements for one routine body (no )FILL). Mirrors the compiler's label counter."""
    nxt = [1]
    jumps = {}
    for i, l in enumerate(lines):
        t = l.split()
        if len(t) == 2 and t[0] == "JMP" and NUMLAB.match(t[1]):
            jumps.setdefault(t[1], []).append(i)

    def labno(l):
        t = l.split()
        if len(t) == 1 and t[0].endswith("=*") and NUMLAB.match(t[0][:-2]):
            return int(t[0][1:-2], 8)
        return None

    def lab(k):
        return ",%04o" % k

    def emit(s):
        out.append(label_prefix.pop() + s if label_prefix else s)

    def cond_at(i, then_form):
        """Condition starting at line i: returns (text, target, next index)."""
        r = cond_of(lines[i], then_form)
        if r is None:
            return None
        text, target, needs = r
        if needs:
            if i + 1 >= len(lines):
                return None
            t = lines[i + 1].split()
            if len(t) != 2 or t[0] != "JMP":
                return None
            target = t[1]
            return text, target, i + 2
        return text, target, i + 1

    def block(i, stop):
        """Parse until a line that is the label ,stop (not consumed) or the end."""
        while i < len(lines):
            l = lines[i]
            k = labno(l)
            if k is not None and stop is not None and k == stop:
                return i
            if k is not None and k == nxt[0] and lab(k) in jumps and jumps[lab(k)][-1] > i:
                # DO ... OD: start label k, exit label k+1
                nxt[0] += 2
                emit("DO")
                j = block(i + 1, k + 1)
                # the body ended with JMP ,k just before ,k+1=*
                if not out or out[-1] != "*" + "JMP           " + lab(k):
                    if not (j < len(lines) and j - 1 >= 0 and lines[j - 1].split() == ["JMP", lab(k)]):
                        raise Fail("DO without back jump")
                if out[-1].split() == ["GO", lab(k)] or out[-1] == "*" + lines[j - 1]:
                    out.pop()
                emit("OD")
                i = j + 1
                continue
            # conditions: WHILE (inside DO, target = stop), IF THEN, IF GO
            for then_form in (True, False):
                r = cond_at(i, then_form)
                if r is None:
                    continue
                text, target, j = r
                if then_form and stop is not None and target == lab(stop):
                    emit("WHILE " + text)
                    i = j
                    break
                if then_form and target == lab(nxt[0]):
                    k = nxt[0]
                    nxt[0] += 1
                    emit("IF %s THEN" % text)
                    j = block(j, k)
                    if j >= len(lines):
                        raise Fail("IF without end label")
                    last = out[-1].split() if out else []
                    if last[:1] == ["*JMP"] and len(last) == 2 and last[1] == lab(nxt[0]):
                        m = nxt[0]
                        nxt[0] += 1
                        out.pop()
                        emit("ELSE")
                        j = block(j + 1, m)
                        if j >= len(lines):
                            raise Fail("ELSE without end label")
                    elif last[:1] == ["GO"] and any(labno(x) == nxt[0] for x in lines[j + 1:]):
                        m = nxt[0]
                        nxt[0] += 1
                        out[-1] += " ELSE"   # measured: GO and ELSE on one line, else a JMP is written
                        j = block(j + 1, m)
                    emit("FI")
                    i = j + 1
                    break
                if not then_form and target and not NUMLAB.match(target) and j < len(lines) \
                        and labno(lines[j]) == nxt[0] and plain(target) in c.labels:
                    nxt[0] += 1
                    emit("IF %s GO %s" % (text, plain(target)))
                    i = j + 1
                    break
            else:
                s = stmt(l, c)
                if s is not None:
                    emit(s)
                elif l.split() and l.split()[0] == "JMP" and len(l.split()) == 2 and NUMLAB.match(l.split()[1]):
                    out.append("*" + l)      # kept so DO / ELSE can see it; checked by the caller
                elif re.search(r",[0-7]{4}\b", l):
                    raise Fail("no pattern: " + l.strip())
                else:
                    out.append("*" + l)      # inline MAC line
                i += 1
        return i

    block(0, None)
    for s in out:
        if s.startswith("*JMP") and NUMLAB.match(s.split()[-1]):
            raise Fail("numbered jump left")


def flat(lines, c, out, label_prefix):
    """Safe mode: one MAC line at a time; numbered labels and jumps to them stay MAC."""
    for l in lines:
        s = None if re.search(r",[0-7]{4}\b", l) else stmt(l, c)
        if s is None:
            s = "*" + l
        if label_prefix:
            s = label_prefix.pop() + s
        out.append(s)


def decompile(mac, safe):
    lines = mac.split("\n")
    if lines and lines[-1] in ("", "\f"):
        lines.pop()      # the page end the compiler writes after @EOF
    c = Ctx()
    out = []
    stats = {"npl": 0, "mac": 0}
    # routine regions: up to each )FILL, with the )KILL lines after it
    i = 0
    while i < len(lines):
        j = i
        while j < len(lines) and lines[j] != ")FILL":
            j += 1
        if j >= len(lines):        # the tail: @EOF writes % )LINE %
            tail = lines[i:]
            if tail[-3:] == ["%", ")LINE", "%"]:
                for l in tail[:-3]:
                    out.append("*" + l)
                out.append("@EOF")
            else:
                for l in tail:
                    out.append("*" + l)
            break
        k = j + 1
        kills = []
        while k < len(lines) and lines[k].startswith(")KILL"):
            kills.append(lines[k])
            k += 1
        named = set()
        numbered = []
        for kl in kills:
            ws = kl.split()[1:]
            if ws and all(NUMLAB.match(w) for w in ws):
                numbered.append(kl)
            else:
                named.update(plain(w) for w in ws)
        region = lines[i:j]
        # global declarations at the front of the region, before the first local, label or code line
        p = 0
        while p < len(region):
            m = re.fullmatch(r"(,?[A-Z0-9]+)=\*((?:;0){1,3})", region[p])
            if m and plain(m.group(1)) not in named:
                n = plain(m.group(1))
                out.append({1: "INTEGER ", 2: "DOUBLE ", 3: "TRIPLE "}[len(m.group(2)) // 2] + n)
                c.glob.add(n)
                p += 1
                continue
            if region[p] == "" and p == 0 and i == 0:
                p += 1              # the empty first line: the compiler always writes it
                continue
            break
        body = region[p:]
        entries = []
        for l in body:
            t = l.split()
            if l.startswith(" ") and len(t) == 1 and t[0].endswith("=*") and not NUMLAB.match(t[0][:-2]):
                n = plain(t[0][:-2])
                if n not in named:
                    entries.append(n)
        out.append("SUBR " + (", ".join(entries) if entries else "ZZDEC"))
        c.loc = set()
        c.arrays = set()
        c.labels = set(named) | set(entries)
        code = []
        q = 0
        while q < len(body):     # local declarations
            m = re.fullmatch(r"(,?[A-Z0-9]+)=\*((?:;0){1,3})", body[q])
            if m and plain(m.group(1)) in named:
                n = plain(m.group(1))
                out.append({1: "INTEGER ", 2: "DOUBLE ", 3: "TRIPLE "}[len(m.group(2)) // 2] + n)
                c.loc.add(n)
                c.labels.discard(n)
                q += 1
                continue
            m = re.fullmatch(r"(,?[A-Z0-9]+)=\*", body[q])
            if m and q + 1 < len(body) and re.fullmatch(r"\*([0-7]+)/", body[q + 1]) and plain(m.group(1)) in named:
                n = plain(m.group(1))
                out.append("INTEGER ARRAY %s(%s)" % (n, body[q + 1][1:-1]))
                c.loc.add(n)
                c.arrays.add(n)
                c.labels.discard(n)
                q += 2
                continue
            break
        rest = body[q:]
        # labels: NAME=* (indented) lines become NAME: in front of the next statement
        pending = []
        seq = []
        for l in rest:
            t = l.split()
            if l.startswith(" ") and len(t) == 1 and t[0].endswith("=*") and not NUMLAB.match(t[0][:-2]):
                pending.append(plain(t[0][:-2]) + ": ")
                continue
            seq.append(("".join(pending), l))
            pending = []
        routine = []
        safe_here = safe
        if safe:
            for pre, l in seq:
                flat([l], c, routine, [pre] if pre else [])
        else:
            # structured: run the parser over the lines; labels are carried as prefixes
            text = [l for _, l in seq]
            pres = {idx: pre for idx, (pre, _) in enumerate(seq) if pre}
            # labels in front of a line the parser may fold: keep them only before plain lines
            body_out = []
            # simple approach: split at named labels; each piece parsed with a fresh view of the counter
            try:
                structure_with_labels(text, pres, c, body_out)
                routine = body_out
            except Fail as e:
                sys.stderr.write("npl-decomp: routine %s: structured form failed (%s), flat form used\n"
                                 % (",".join(entries) or "?", e))
                safe_here = True
                for pre, l in seq:
                    flat([l], c, routine, [pre] if pre else [])
        if pending:              # labels right before )FILL
            routine.append("".join(pending) + "*")
            # NOTE: writes an empty MAC line; the round trip shows it
        out.extend(routine)
        out.append("RBUS")
        for kl in numbered:
            if safe_here:
                out.append("*" + kl)   # in the structured form the compiler writes these itself
        i = k
    for s in out:
        if s.startswith("*") or re.match(r"^[A-Z0-9]+: \*", s):
            stats["mac"] += 1
        elif s not in ("SUBR ZZDEC",):
            stats["npl"] += 1
    return "\n".join(out) + "\n", stats


def structure_with_labels(text, pres, c, out):
    """Run structure() over the routine; a named label is put in front of the statement made from its line."""
    # Labels are kept by marking the line: the parser emits statements in line order, so a label is
    # attached when the line it stood before starts a statement. The marker list is consumed in order.
    marks = []

    class Out(list):
        pass

    res = []
    # run line by line with label prefixes: give structure() the lines, and put labels back after
    idx_out = []
    lines = list(text)
    # cheap version: labels are only supported when the line they stand before maps alone
    tmp = []
    structure(lines, c, tmp, [])
    # map back: re-run per line to find which output entry each labelled line made
    if pres:
        # count statements made before each labelled line by parsing prefixes
        for idx, pre in sorted(pres.items(), reverse=True):
            before = []
            try:
                structure_prefix(lines[:idx], c, before)
            except Fail:
                raise Fail("label inside a structure")
            pos = len(before)
            if pos > len(tmp):
                raise Fail("label position")
            if pos == len(tmp):
                tmp.append(pre + "*")
            else:
                tmp[pos] = pre + tmp[pos]
    out.extend(tmp)


def structure_prefix(lines, c, out):
    """structure() over a prefix of the routine; open structures at the end are not allowed."""
    structure(lines, c, out, [])


def main():
    args = sys.argv[1:]
    safe = False
    if args and args[0] == "--safe":
        safe = True
        args = args[1:]
    if not args:
        sys.exit("usage: npl-decomp.py [--safe] IN.mac [SYMS]")
    mac = open(args[0], encoding="latin-1").read()
    text, st = decompile(mac, safe)
    sys.stdout.write(text)
    sys.stderr.write("npl-decomp: %d NPL lines, %d inline MAC lines\n" % (st["npl"], st["mac"]))


if __name__ == "__main__":
    main()
