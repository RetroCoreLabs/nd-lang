#!/usr/bin/env python3
"""disk-reverse.py - NPL from the WORDS of a carved SINTRAN routine (plan-npl-mac-editor.md, Reverse NPL step 3).

    python3 -I tools/npl/disk-reverse.py --npl NPL --mac MAC --npl-rev NPL_REV --kb KB.json --carve VERSION_DIR
            --match MATCH.json --work WORK_DIR -o OUT.json [--pick N] [--linked] [--routine START ...]

Inputs:
  NPL, MAC, NPL_REV  our NPL compiler, MAC assembler and npl-rev (src/npl/compiler, src/mac, src/npl/reverse).
  KB.json            the sintran-browser file of one version (src/sintran-browser): the routine list (start, names,
                     segment, and the browser's own decoding: the words it reached as code, the words it marked as data,
                     and per word the symbol-list label) and the version's symbol lists.
  VERSION_DIR        the carved version folder in NDInsight (tools/sintran-segment-carver/versions/<V>-VSX-500); the
                     images are read by kernel-match.py's load_images.
  MATCH.json         kernel-match.py's file of the same version: which routines are linked to source.

Per routine, three steps:
  1. Words -> MAC text (words_to_mac). The routine's span is from the lowest to the highest word the browser decoded
     for it (code and data); every word in it is written. The instruction text comes from our MAC assembler's own
     permanent symbol table (`mac --grammar`), never from a table typed here: an instruction group is the table's
     symbols of one class, and the field names (S/D registers, conditions, shift modes) are the table's symbols too.
     A word whose text our mac does not assemble back to the same word is written as an octal data word; the unit
     test assembles all 65536 words this way and needs every one equal. Jumps and P-relative operands inside the
     span get labels; the browser's data words at the end of the span that the code reads through P-relative
     operands are the literal pool, written as MAC literals "(X" (the forward compiler's )FILL makes them again).
     A literal that is an address inside the span is the label there; an indirect literal (I, JPL) whose value has
     exactly one name in all the version's symbol lists gets that name (an outside line NAME=value); anything else
     is the octal number. Labels inside the span: the browser's symbol label of that word, else Ln.
  2. MAC text -> NPL: npl-rev --words (no compiler marks; the jump shapes are read from the code alone, what is not
     read is a `*` line).
  3. The proof: the NPL text is compiled with our npl and assembled with our mac at the routine's own span start,
     and every word of the span is compared with the image (kernel-match.py compare_range, assembled twice to find
     the address words; an address word may differ only as that rule allows). Only routines that pass carry NPL
     text in the output; the others are refused by name with the first difference.
Nothing is guessed: what a step cannot do is a refusal with its reason.
"""
import argparse
import bisect
import importlib.util
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
_spec = importlib.util.spec_from_file_location("kernel_match", os.path.join(HERE, "kernel-match.py"))
km = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(km)

SPAN_MAX = 1500  # a span longer than this is refused (a shared pool far away, not one routine)


# ---------------------------------------------------------------------------------------------
# The permanent symbol table of our mac
# ---------------------------------------------------------------------------------------------

class Perm:
    """Our mac's permanent symbols (mac --grammar), grouped the way the decoder reads them."""

    def __init__(self, entries):
        # entries: [(name, value, class)] in table order
        self.entries = entries
        self.by_name = {n: v for n, v, c in entries}
        self.mri = {}
        self.jump8 = {}
        self.arg8 = {}
        for n, v, c in entries:
            # the first name of a value wins (the table lists LDR before LDF, STR before STF); the names the NPL
            # compiler writes (MEM_MN in npl.c: LDF, STF) are preferred where the table has two
            if c == "mri":
                if v not in self.mri or n in ("LDF", "STF"):
                    self.mri[v] = n
            elif c == "jump8":
                self.jump8.setdefault(v, n)
            elif c == "arg8":
                self.arg8.setdefault(v, n)
        # register fields, conditions, shift modes, bit-operation kinds: the table's names (value -> name)
        self.sreg = {self.by_name[n]: n for n in ("SD", "SP", "SB", "SL", "SA", "ST", "SX")}
        self.dreg = {self.by_name[n]: n for n in ("DD", "DP", "DB", "DL", "DA", "DT", "DX")}
        self.cond = {self.by_name[n]: n for n in ("EQL", "GEQ", "GRE", "MGRE", "UEQ", "LSS", "LST", "MLST")}
        self.shmode = {self.by_name[n]: n for n in ("ROT", "ZIN", "LIN")}
        self.bkind = {self.by_name[n]: n for n in ("ZRO", "ONE", "BCM", "BAC")}
        # whole-word names (EXIT, IOF, ION, POF, PON ...): a plain symbol whose value is a full instruction
        self.whole = {}
        for n, v, c in entries:
            if c == "plain" and v >= 0o140000:
                self.whole.setdefault(v, n)


def load_perm(mac):
    g = subprocess.run([mac, "--grammar"], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, check=True)
    doc = json.loads(g.stdout.decode("latin-1"))
    return Perm([(e["text"], int(e["value"], 8), e["class"]) for e in doc["permanentSymbols"]])


# ---------------------------------------------------------------------------------------------
# One word -> MAC text
# ---------------------------------------------------------------------------------------------

def signed8(b):
    return b - 0o400 if b & 0o200 else b


def rel_text(d):
    """a P-relative displacement as MAC text when no label is given"""
    return "*+%o" % d if d >= 0 else "*-%o" % -d


def regs_text(p, w):
    s, d = w & 0o70, w & 0o7
    out = []
    if s:
        out.append(p.sreg[s])
    if d:
        out.append(p.dreg[d])
    return out


# The physical-memory words 1433t0 + 10*d (ND-06.014.2A section 3.3.10.1: type t in bits 0-2, 0..6, displacement d
# in bits 3-5). The real MAC has none of these names built in (measured on the oracle: with no definition its BRF holds
# each as an undefined symbol; with NAME=value lines its BRF equals ours byte for byte). The SINTRAN symbol lists of
# L07 define them, two names for most values (STZTX and XZSTZ = 143305); the names below are the ones the 142 NPL
# sources write (LDATX 658, STATX 536, LDDTX 259, STDTX 232, STZTX 162, LDXTX 126; every XZ name 0; LDBTX 0 uses, the
# only name of 143303). The field is written as its octal value, as the sources do ("*STZTX 10", "*STDTX 20").
TX_NAMES = {0: "LDATX", 1: "LDXTX", 2: "LDDTX", 3: "LDBTX", 4: "STATX", 5: "STZTX", 6: "STDTX"}
TX_VALUE = {nm: 0o143300 + t for t, nm in TX_NAMES.items()}
# the reserved words of our npl (src/npl/compiler/npl.c WORDS, five characters each, a name is compared on its first five).
# A name that is one of them cannot name a declaration: "INTEGER ARRAY DATA:=(...)" gave no word from our npl (006-S3FS
# 054400, whole text 2026-12-21)
NPL_WORDS = {"INTEG", "DOUBL", "TRIPL", "REAL", "ARRAY", "POINT", "SYMBO", "DATA", "BASE", "ESAB", "DISP", "PSID",
             "SUBR", "RBUS", "GO", "CALL", "IF", "THEN", "ELSE", "FI", "WHILE", "AND", "OR", "FOR", "STEP", "TO", "DO",
             "OD", "EXIT", "EXITA", "FAR", "XOR", "MIN", "BONE", "BZERO", "SHZ", "SH", "SHR", "SHL", "GOSW", "BIT",
             "NBIT"}


def decode(p, w, prel=None):
    """MAC text of word w. prel(kind, d, indirect) gives the operand text of a P-relative operand with displacement d
    (kind "mri" or "jump"), or None for the *+d form. Returns (text, info): info = ("prel", d, indirect, mnemonic) for
    a P-relative operand, else None. The text is a candidate: the caller proves it by assembling."""
    if w & 0o177700 == 0o143300 and w & 7 in TX_NAMES:
        nm = TX_NAMES[w & 7]
        return (nm if w & 0o70 == 0 else "%s %o" % (nm, w & 0o70)), None
    hi = w & 0o174000
    if hi in p.mri:
        mn = p.mri[hi]
        x, i, b = w & 0o2000, w & 0o1000, w & 0o400
        d = signed8(w & 0o377)
        if not x and not b:
            op = prel("mri", d, bool(i), mn) if prel else None
            op = op or rel_text(d)
            return ("%s I %s" % (mn, op) if i else "%s %s" % (mn, op)), ("prel", d, bool(i), mn)
        parts = [mn]
        if i:
            parts.append("I")
        # a zero displacement as the sources write it, ",X" (RP-P2-MSYSU.NPL "*LDA ,X")
        if b and not x:
            parts.append(",B" if d == 0 else "%s,B" % ("%o" % d if d >= 0 else "-%o" % -d))
        elif x and i and not b:
            # I ,X is "((P)+D)+(X)": the real MAC reads a number here as an address and makes it P-relative, so
            # "LDX I 30,X" is RANGE EXCEEDED away from address 0; *+D is the same word (tests/mac/range RA01, RB15)
            parts.append("%s,X" % rel_text(d))
        elif x and not b:
            parts.append(",X" if d == 0 else "%s,X" % ("%o" % d if d >= 0 else "-%o" % -d))
        else:
            parts += [",B", ",X", "%o" % d if d >= 0 else "-%o" % -d]
        return " ".join(parts), None
    h8 = w & 0o177400
    if h8 in p.jump8:
        d = signed8(w & 0o377)
        op = prel("jump", d, False, p.jump8[h8]) if prel else None
        return "%s %s" % (p.jump8[h8], op or rel_text(d)), ("prel", d, False, p.jump8[h8])
    if h8 in p.arg8:
        # the argument as the signed byte it is (SAT -1, not SAT 377: npl-rev reads SAx n as x:=n, and the compiler
        # writes x:=377 as a literal load, not as SAx)
        v = signed8(w & 0o377)
        return ("%s %o" % (p.arg8[h8], v) if v >= 0 else "%s -%o" % (p.arg8[h8], -v)), None
    if w in p.whole and not 0o150000 <= w <= 0o150377:  # TRA..MST with register 0: below
        return p.whole[w], None
    # register operations: SWAP, RAND, REXO, RORA (0144000-0145777), RADD and its forms (0146000-0147777)
    if 0o144000 <= w <= 0o147777:
        if w >= 0o146000:
            mods = w & 0o1700
            names = {0: "RADD", p.by_name["CLD"]: "COPY", p.by_name["CM2"]: "RSUB"}
            if mods in names:
                head = [names[mods]]
            elif mods & p.by_name["CLD"] and not mods & p.by_name["CM1"]:
                head = ["COPY"] + [n for n in ("AD1", "ADC") if mods & p.by_name[n]]
                if (p.by_name["CLD"] | sum(p.by_name[n] for n in head[1:])) != mods:
                    return "%o" % w, None
            else:
                head = ["RADD"]
                rest = mods
                for n in ("ADC", "CM2", "AD1", "CM1", "CLD"):
                    v = p.by_name[n]
                    if rest & v == v:
                        head.append(n)
                        rest &= ~v
                if rest:
                    return "%o" % w, None
            return " ".join(head + regs_text(p, w)), None
        base = w & 0o177400
        names = {p.by_name[n]: n for n in ("SWAP", "RAND", "REXO", "RORA")}
        head = [names[base]]
        rest = w & 0o300
        if rest & p.by_name["CLD"]:
            head.append("CLD")
            rest &= ~p.by_name["CLD"]
        if rest & p.by_name["CM1"]:
            head.append("CM1")
            rest &= ~p.by_name["CM1"]
        return " ".join(head + regs_text(p, w)), None
    # SKP: condition (bits 8-10) and S, D registers; bits 6-7 zero (the other values are EXR, RMPY, ... below)
    if 0o140000 <= w <= 0o143777 and not w & 0o300:
        return " ".join(["SKP"] + regs_text(p, w) + [p.cond[w & 0o3400]]), None
    # shifts: SHT, SHD, SHA, SAD (bits 7-8), mode ROT/ZIN/LIN (bits 9-10), a 7-bit count (SHR: the count is negative)
    if 0o154000 <= w <= 0o157777:
        names = {p.by_name[n]: n for n in ("SHT", "SHD", "SHA", "SAD")}
        head = [names[w & 0o154600]]
        if w & 0o3000:
            head.append(p.shmode[w & 0o3000])
        c = w & 0o177
        if c & 0o100:
            head += ["SHR", "%o" % (0o200 - c)]
        else:
            head.append("%o" % c)
        return " ".join(head), None
    # bit operations: BSET/BSKP with a kind (bits 7-8), the others by their base; bit number field and D register
    if w >= 0o174000:
        if w < 0o176000:
            head = ["BSET" if w < 0o175000 else "BSKP", p.bkind[w & 0o600]]
        else:
            names = {p.by_name[n]: n for n in ("BSTC", "BSTA", "BLDC", "BLDA", "BANC", "BAND", "BORC", "BORA")}
            head = [names[w & 0o177600]]
        return " ".join(head + ["%o" % (w & 0o170)] + ([p.dreg[w & 7]] if w & 7 else [])), None
    # TRA/TRR/MCL/MST and an internal register (bits 0-3): the register by the name the SINTRAN NPL sources write with
    # that instruction (counted in NDInsight SINTRAN/NPL-SOURCE: TRA IIC 92, STS 21, PGS 19, PEA 14, PVL 12, PID 6,
    # PES 6, PIE 5; TRR PCR 80, IIE 43, PIE 16, PID 14; MST PID 139, PIE 121; MCL PIE 61, PID 10), the value from our
    # mac's table; a register with no such name as its number (TRR 0, TRR 10 as the sources write TRR 10)
    if 0o150000 <= w <= 0o150377 and not w & 0o60:
        regs = {"TRA": ("IIC", "STS", "PGS", "PEA", "PVL", "PID", "PES", "PIE"),
                "TRR": ("PCR", "IIE", "PIE", "PID"), "MST": ("PID", "PIE"), "MCL": ("PIE", "PID")}
        for mn, rn in regs.items():
            if w & 0o177700 == p.by_name[mn]:
                f = w & 0o17
                for n in rn:
                    if p.by_name.get(n) == f:
                        return "%s %s" % (mn, n), None
                return "%s %o" % (mn, f), None
    # EXR with a source register (bits 3-5) and nothing else: the register by name, as the sources and nd100-dis write
    # it (U43 GETBIT "*EXR SD" is 140610; before this it came out as EXR 10)
    if "EXR" in p.by_name and w & 0o177700 == p.by_name["EXR"] and not w & 7 and w & 0o70:
        return "EXR %s" % p.sreg[w & 0o70], None
    # anything else with an instruction base in the table (IOX, MON, TRA, TRR, MST, MCL, EXR, RMPY, ...): the largest
    # base not above the word, and the rest as a number
    best = None
    for n, v, c in p.entries:
        if c == "plain" and 0o140000 <= v <= w and (best is None or v > best[1]):
            best = (n, v)
    if best is not None and w - best[1] < 0o4000:
        r = w - best[1]
        return ("%s %o" % (best[0], r) if r else best[0]), None
    return "%o" % w, None


# ---------------------------------------------------------------------------------------------
# Assembling with our mac
# ---------------------------------------------------------------------------------------------

def assemble(mac, text, work, name, origin):
    """Assemble MAC text at origin (two runs: at origin and origin + SHIFT). Returns (img0, img1, listing rows) or None."""
    os.makedirs(work, exist_ok=True)
    out = []
    for k, org in enumerate((origin, origin + km.SHIFT)):
        src = os.path.join(work, "%s.%d.mac" % (name, k))
        img = os.path.join(work, "%s.%d.img" % (name, k))
        lst = os.path.join(work, "%s.%d.lst" % (name, k))
        with open(src, "w", encoding="latin-1", newline="\n") as f:
            f.write("%o/\n" % (org & 0xFFFF) + text)
        if os.path.exists(img):
            os.remove(img)
        subprocess.run([mac, "-L", lst, "-o", img, src], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL)
        if not os.path.exists(img):
            return None
        out.append(km.read_macimg(img))
        if k == 0:
            out.append(listing_rows(lst))
    return out[0], out[2], out[1]


def listing_rows(path):
    """kernel-match.py parse_listing, and the rows it skips: mac -L writes six words a row, and the words after them
    (a )FILL of seven or more literals, 026-S3IMPIT 033357) are on rows of their own with an address but no
    "file:line"; such a row belongs to the MAC line of the row before it"""
    rows = km.parse_listing(path)
    cols = None
    extra = []
    last = None
    for line in open(path, encoding="latin-1"):
        line = line.rstrip(chr(10))
        if line.startswith("source "):
            cols = [line.index(h) for h in ("addr", "emitted", "ascii")]
            continue
        if cols is None:
            continue
        if re.match(r"^\S+:\d+ ", line):
            last = int(line.split()[0].rsplit(":", 1)[1])
            continue
        addr_s = line[cols[0]:cols[1]].strip()
        words = [int(w, 8) for w in line[cols[1]:cols[2]].split() if re.match(r"^[0-7]{6}$", w)]
        if last is not None and re.match(r"^[0-7]+$", addr_s) and words:
            extra.append((last, int(addr_s, 8), words, ""))
    return rows + extra


def check_table(p, mac, work):
    """Every 16-bit word written with decode (P-relative operands as *+d) and assembled by our mac: returns the words
    that do not come back the same (empty when the whole table round trips)."""
    # the TX names are SINTRAN symbols, not MAC's: defined in front, as words_to_mac does (a definition adds no word)
    lines = ["%s=%o" % (nm, v) for nm, v in sorted(TX_VALUE.items())]
    for w in range(0x10000):
        lines.append(decode(p, w)[0])
    text = "\n".join(lines) + "\n"
    res = assemble(mac, text, work, "table", 0)
    if res is None:
        return list(range(0x10000))
    # the image file's word count is 16 bits and 65536 words wrap it to 0: the listing gives every word
    got = {}
    for _macline, addr, words, _sym in res[2]:
        for k, v in enumerate(words):
            got[(addr + k) & 0xFFFF] = v
    return [w for w in range(0x10000) if got.get(w) != w]


# ---------------------------------------------------------------------------------------------
# One routine: words -> MAC text
# ---------------------------------------------------------------------------------------------

NAME_RE = re.compile(r"^(?=.*[A-Z])[A-Z0-9]{1,5}$")


def routine_span(r, foreign=None):
    """(lo, hi, kinds, labels) from the browser's own decoding. The span runs from the lowest to the highest word the
    browser marked as code, widened over the listed words that touch it (the literal pool after the code, words before
    the entry); a listed data word cut off from it by words not listed is an operand outside the span (MRFI 025-S3IRPIT
    032072: 031720 is only the address of STA -174 at 032114), like any other address outside it.
    The browser lists only the words its code walk reaches (COMSB 006-S3FS 050673 is JMP 105 -> 051000, the words
    between are jumped over): those are read from the carve with the kind "not listed", code only when the flow of
    words_to_mac reaches them, else data.
    foreign: the words that belong to another routine of the image (its start, or a word it lists as code; COMSB's span
    holds UECOM 050701 and UELOG 050726): a word of the gaps among them is kind "other", not part of this routine. They cut the span into pieces; a piece
    that holds no code word this routine lists is "other" too. A routine with no lines is refused."""
    if not r.get("decoded") or not r.get("lines"):
        return None, "the browser listed no word of the routine"
    kinds, labels = {}, {}
    for ln in r.get("lines", []):
        a = int(ln["addr"], 8)
        # a "dense" routine lists every word of its span; a word its walk did not reach has the kind "not reached"
        # (src/sintran-browser kb_build.c). It is the same as a word not listed: code only when the flow reaches it.
        # Before, is_code took it as code from the entry on (XWFIL 006-S3FS 026435-026443, the cells JMP I and LDA I
        # read, printed as *STA L6, *RAND SA ...)
        kinds[a] = "not listed" if ln["kind"] == "not reached" else ln["kind"]
        if ln.get("label"):
            labels[a] = ln["label"].split()
    code = [a for a, k in kinds.items() if k == "code"]
    if not code:
        return None, "the browser marked no word as code"
    lo, hi = min(code), max(code)
    while lo - 1 in kinds:
        lo -= 1
    while hi + 1 in kinds:
        hi += 1
    if hi - lo + 1 > SPAN_MAX:
        return None, "span %06o-%06o is longer than %d words" % (lo, hi, SPAN_MAX)
    for a in list(kinds):
        if not lo <= a <= hi:
            del kinds[a]
            labels.pop(a, None)
    start = int(r["start"], 8)
    for a in range(lo, hi + 1):
        # only a word this routine does not list can be another routine's: a listed word stays its own also when
        # another routine starts there or lists it too (MRFI falls through into MRFO at 032074)
        if foreign and a in foreign and a != start and a not in kinds:
            kinds[a] = "other"
        else:
            kinds.setdefault(a, "not listed")
    # the pieces between the other routines' words: one without a code word of this routine is not this routine's
    a = lo
    while a <= hi:
        if kinds[a] == "other":
            a += 1
            continue
        b = a
        while b + 1 <= hi and kinds[b + 1] != "other":
            b += 1
        if not any(kinds[x] == "code" for x in range(a, b + 1)):
            for x in range(a, b + 1):
                kinds[x] = "other"
        a = b + 1
    for a in list(labels):
        if kinds.get(a) == "other":
            del labels[a]
    own = [a for a in range(lo, hi + 1) if kinds[a] != "other"]
    return (min(own), max(own), {a: kinds[a] for a in range(min(own), max(own) + 1)}, labels), None


def value_names(kb):
    """value -> the names the version's symbol lists give it"""
    out = {}
    for s in kb["symbols"]:
        for nm in s["names"]:
            out.setdefault(int(s["addr"], 8), set()).add(nm["name"])
    return out


def flow(p, words, lo, hi, kinds, dp_jump=True):
    """The words reached as code from the browser's code words of the span: a jump's target, the next word after any
    word that can go on (not after JMP or EXIT), both next words after a skip (SKP, BSKP). Also words before the entry
    and words the browser marked data, when a jump or flow of the span reaches them (PACK 006-S3FS 057374 ends
    JMP 057350, back before its entry)."""
    seen = set()
    todo = [a for a in range(lo, hi + 1) if kinds.get(a) == "code"]
    while todo:
        a = todo.pop()
        # a word of another routine is not followed: the flow leaves this routine there
        if a in seen or not lo <= a <= hi or kinds.get(a) == "other":
            if not todo:
                todo = more_code(p, words, lo, hi, kinds, seen, dp_jump)
            continue
        seen.add(a)
        text, info = decode(p, words[a - lo])
        mn = text.split(" ")[0]
        nxt = []
        if info:
            _k, d, ind, imn = info
            if not ind:
                nxt.append(a + d)
            elif imn in ("JPL", "JMP") and lo <= a + d <= hi and kinds.get(a + d) != "other":
                # round 20: CALL FAR LAB / GO FAR LAB to a label of this routine (our npl: JPL I (LAB, JMP I (LAB; the
                # literal holds LAB's address). The word the literal names is code (U41 SPLRE "CALL FAR STPOTTABLE"
                # left STPOTTABLE, MBCLBITS and ESPLRE unreached: 122 words printed as numbers)
                v = words[a + d - lo]
                if lo <= v <= hi and kinds.get(v) != "other":
                    nxt.append(v)
            # a call whose next word is listed data does not go on there: the called code does not return to L
            # (CALL RET then the literal pool, 006-S3FS 026556; WALK_DATA_OVER_CODE)
            if imn != "JMP" and not (imn == "JPL" and kinds.get(a + 1) == "data"):
                nxt.append(a + 1)
        elif mn == "EXIT":
            pass
        elif mn in ("SKP", "BSKP"):
            nxt += [a + 1, a + 2]
        else:
            # round 18: a register operation into P is a jump, nothing falls through: EXIT AD1 (EXITA, COPY AD1 SL DP,
            # our npl writes it for EXITA) and COPY SA DP. U41 CBERS printed the literal pool after EXITA as code
            # (*STZ *+55). RADD Sr DP (GOSW) reaches its JMP words below. dp_jump=False: the round 17 flow (the
            # words-to-NPL table's literal pools, decompile-corpus.py, were measured worse with it)
            if not (dp_jump and text.split()[-1] == "DP" and mn in ("RADD", "COPY", "RSUB", "SWAP", "RAND", "REXO", "RORA")):
                nxt.append(a + 1)
            elif text == "RADD AD1 DP":
                # P+1 (our npl: "P+1" is RADD AD1 DP): the word after it is skipped (U45 ITOFI "P+1; EXIT" at its entry)
                nxt.append(a + 2)
            # RADD <S r> DP, a computed jump: r GOSW L1,L2,.. (our npl: RADD ST DP, then one JMP <label> per label,
            # expr.inc:888, stmt.inc:1753-1874). Every direct JMP word right after it is reached, not only the first.
            # round 20: P+X with a table of calls after it (our npl writes "P+X" as RADD SX DP and each "CALL ID10; GO
            # DDRIVER" of the lines after it as JPL, JMP; U43 DDRIV): every JPL and JMP word of the table is reached
            _t1, inf1 = decode(p, words[a + 1 - lo]) if lo <= a + 1 <= hi else (None, None)
            if mn == "RADD" and text.split()[-1] == "DP" and text != "RADD AD1 DP" and inf1 and inf1[3] == "JPL":
                k = a + 1
                while lo <= k <= hi:
                    _t, inf = decode(p, words[k - lo])
                    if not inf or inf[3] not in ("JPL", "JMP"):
                        break
                    nxt.append(k)
                    k += 1
            if mn == "RADD" and text.split()[-1] == "DP":
                k = a + 1
                while lo <= k <= hi:
                    _t, inf = decode(p, words[k - lo])
                    if not inf or inf[3] != "JMP" or inf[2]:
                        break
                    nxt.append(k)
                    k += 1
        # an MRI operand that is not a jump reads its target: not code
        if info and info[3] not in ("JMP", "JPL") and info[3] not in p.jump8.values():
            nxt = [a + 1]
        todo += [t for t in nxt if lo <= t <= hi and t not in seen]
        if not todo:
            todo = more_code(p, words, lo, hi, kinds, seen, dp_jump)
    return seen


def more_code(p, words, lo, hi, kinds, seen, dp_jump):
    """round 20: when the flow has run out, the code words no flow reaches: ELSE's jump after a GO, then the
    statements after a GO (the second only with dp_jump, the grammar path's flow)"""
    found = else_after_go(p, words, lo, hi, kinds, seen)
    if not found and dp_jump:
        found = dead_after_go(p, words, lo, hi, kinds, seen)
    return found


def dead_after_go(p, words, lo, hi, kinds, seen):
    """round 20: statements after a GO that nothing jumps to (dead code in the source, J20/U42 BYTGE "MIN REMBYT; GO
    CONT" / "A:=0=:CURMES; EXIT"; J11 NACCO "GO SUITE; MIN X.S1; 0/\\0"). Our npl writes them as they stand, so they are
    code, though no flow reaches them. The words: a reached JMP or EXIT, then at most 8 words that no reached
    instruction reads or jumps into, the last an EXIT or a direct JMP. Returns the first word of each such run."""
    touched = set()
    for a in seen:
        _t, info = decode(p, words[a - lo])
        if info:
            touched.add(a + info[1])
    found = []
    for a in sorted(seen):
        t, info = decode(p, words[a - lo])
        if not ((info and info[3] == "JMP") or t == "EXIT") or a + 1 in seen:
            continue
        k = a + 1
        while k <= hi and k - a <= 8 and k not in seen and k not in touched and kinds.get(k) != "other":
            tk, ik = decode(p, words[k - lo])
            if tk == "EXIT" or (ik and ik[3] == "JMP" and not ik[2]):
                found.append(a + 1)
                break
            k += 1
    return found


def else_after_go(p, words, lo, hi, kinds, seen):
    """round 20: the ELSE jump after a GO. Our npl leaves out ELSE's JMP ,el only when the GO is on the same line as the
    ELSE; with ELSE on the next line it is written (measured: "IF A=0 THEN" / "GO CC" / "ELSE" / "A:=1" / "FI" gives
    JAF ,1, JMP CC, JMP ,2, ,1=*, SAA 1, ,2=*; U43 "GO CLBF" / "ELSE"). Nothing reaches that JMP. The words: an
    unconditional jump that is reached, then a direct forward JMP that is not, and a reached word after it that a
    reached jump goes to (the IF's false label). Returns the JMP words found."""
    jumped_to = set()
    for a in seen:
        _t, info = decode(p, words[a - lo])
        if info and not info[2] and (info[3] in ("JMP", "JPL") or info[3] in p.jump8.values()):
            jumped_to.add(a + info[1])
    found = []
    for a in sorted(seen):
        b = a + 1
        if b in seen or not lo <= b <= hi or b + 1 not in seen or b + 1 not in jumped_to or kinds.get(b) == "other":
            continue
        _t, info = decode(p, words[a - lo])
        if not info or info[3] != "JMP":
            continue
        _t, ib = decode(p, words[b - lo])
        if ib and ib[3] == "JMP" and not ib[2] and ib[1] > 1:
            found.append(b)
    return found


def words_to_mac(p, words, lo, hi, start, kinds, labels, vnames, entry_names, use_pool=True, routine_names=None,
                 outside_words=None, reach_only_code=False, globals_ok=True, forbid=None, text_entries=None,
                 pointer_entries=None):
    """MAC text of the words lo..hi in the form npl-rev --words reads. Returns (text, outside line count, info).
    text_entries (whole-segment mode): {address: SUBR name} of every routine entry of the whole text. An indirect
    literal of a JPL or JMP whose value is such an entry is that name, also when the SUBR comes later in the text: real
    NPL-1896D writes CALL AA / GO FAR AA as JPL I (AA / JMP I (AA to the entries of an earlier (LQ06) or a later (LQ07)
    SUBR AA,AB, no )KILL, 0 errors.
    forbid (whole-segment mode): names the routine must not use for a value, because the whole text defines them only
    AFTER this routine. A name used before its definition assembles to other words in the whole text than in the
    routine's own proof, where an outside line defines it in front (measured on our mac, 006-S3FS 2026-12-21: WBFBL's
    (TSTWP and (47365 are one pool word when TSTWP=47365 is defined in front, two when TSTWP is a later SUBR name, so
    every later word moved one address). Such a value is written as its number.
    globals_ok=False (whole-segment mode): no outside variable declarations (INTEGER NAME in front of the routine,
    one word each); in one text for the whole segment those words would be extra words.
    reach_only_code: the caller's kinds are complete and decide what is code (decompile-corpus.py code_kinds, which
    knows the literal after a call that does not return); the flow here then reaches no word they call data."""
    n = hi - lo + 1
    reached = flow(p, words, lo, hi, kinds)
    if reach_only_code:
        reached = {a for a in reached if kinds.get(a) == "code"}

    def is_code(a):
        if kinds.get(a) == "other":
            return False
        return a in reached or (a >= start and kinds.get(a) not in ("data", "not listed"))

    # the P-relative operands
    prel = {}
    for a in range(lo, hi + 1):
        if not is_code(a):
            continue
        _t, info = decode(p, words[a - lo])
        if info:
            prel[a] = a + info[1]
    # the literal pool: the browser's data words at the end of the span that only P-relative operands of the span read
    refs = {}
    for a, t in prel.items():
        refs.setdefault(t, []).append(a)
    pool = set()
    a = hi
    while use_pool and a > start and kinds.get(a) == "data" and a in refs and a not in reached:
        pool.add(a)
        a -= 1
    # JPL I / JMP I through the next word, which only that instruction reads and the browser did not reach as code:
    # one line "JPL I *1; NAME" with the address the word holds, as the sources write it (MP-P2-PERF-SAMP.NPL
    # "*JPL I *1; XENDX")
    through = {}
    for a, t in prel.items():
        _t, info = decode(p, words[a - lo])
        if (info[2] and info[1] == 1 and info[3] in ("JPL", "JMP") and t <= hi and refs.get(t) == [a]
                and kinds.get(t) not in ("code", "other") and t not in pool):
            through[a] = words[t - lo]
    # ... but a JMP whose word holds a value with no name in the span stays JMP I to a labelled data word: an INTEGER
    # POINTER local, GO Ln (real NPL-1896D, probe JI01 in the 006-S3FS folder, probes-round20: INTEGER POINTER QQ=?;
    # GO QQ; INTEGER POINTER QQ:=173551 is JMP I QQ, QQ=*, 173551; TUSRT 006-S3FS)
    for a in list(through):
        v = through[a]
        if decode(p, words[a - lo])[1][3] == "JMP" and not lo <= v <= hi:
            del through[a]
    skip = {a + 1 for a in through}
    # names of the words that are jumped to or read inside the span (not the pool)
    names, used = {}, set(entry_names)
    for nm in entry_names:
        names.setdefault(start, nm)
    anon = 0
    targets = set(t for t in prel.values() if t not in skip) | set(v for v in through.values() if lo <= v <= hi)
    # round 20: the code a CALL FAR / GO FAR through a pool literal goes to gets a label; the literal names it
    # (operand: "lo <= v <= hi and v in names")
    for a, t in prel.items():
        _t, info = decode(p, words[a - lo])
        if info[2] and info[3] in ("JPL", "JMP") and t in pool and lo <= words[t - lo] <= hi and words[t - lo] in reached:
            targets.add(words[t - lo])
    for t in sorted(targets):
        if lo <= t <= hi and t not in pool and t not in names and kinds.get(t) != "other":
            nm = None
            for cand in labels.get(t, []):
                if NAME_RE.match(cand) and cand not in used:
                    nm = cand
                    break
            if nm is None:
                anon += 1
                if anon > 0o7777:
                    return None, 0, "more than 7777B labels"
                nm = ",%04o" % anon
            names[t] = nm
            used.add(nm)
    # every other label the browser has inside the span is printed too, also when nothing in the span reaches it: a
    # second entry point (WDATA commoncode 003527, QFIX at 003533) needs its own line for a breakpoint; a label line
    # (NAME=*) adds no word
    for t in sorted(labels):
        if lo <= t <= hi and t not in pool and t not in skip and t not in names and kinds.get(t) != "other":
            for cand in labels[t]:
                if NAME_RE.match(cand) and cand not in used:
                    names[t] = cand
                    used.add(cand)
                    break
    # round 20: a run of data words (not code, not the pool) in which the routine reads or writes a word (a P-relative
    # operand of an instruction that is not a jump) is the routine's local variables: every word of the run gets a
    # label, so npl-rev declares each one (INTEGER; the training units declare data among code with INTEGER 713 times
    # and as a * number line 8 times; U43 "INTEGER SAVT, SAVA, SAVD", SAVD read by nothing). A run nothing reads stays
    # as numbers: dead code after a jump (J20 "GO CONT" then "A:=0=:CURMES; EXIT") is not data.
    data_refs = set()
    for a, t in prel.items():
        _t, info = decode(p, words[a - lo])
        if info[3] not in ("JMP", "JPL") and info[3] not in p.jump8.values():
            data_refs.add(t)
    a = lo
    while a <= hi:
        if is_code(a) or a in pool or a in skip or kinds.get(a) == "other":
            a += 1
            continue
        run = []
        while a <= hi and not (is_code(a) or a in pool or a in skip or kinds.get(a) == "other"):
            run.append(a)
            a += 1
        if any(x in data_refs for x in run):
            for x in run:
                if x not in names:
                    anon += 1
                    if anon > 0o7777:
                        return None, 0, "more than 7777B labels"
                    names[x] = ",%04o" % anon
                    used.add(names[x])
    outside = {}
    globs = {}
    forbid = forbid or set()

    pool_lit = {}

    def pool_text(t, kind, ind, mn):
        """the literal text of pool word t, chosen for the reader (kind, ind, mn)"""
        if True:
            v = words[t - lo]
            rn = (routine_names or {}).get(v)
            if rn in forbid:
                rn = None
            one = next(iter(vnames[v])) if len(vnames.get(v, ())) == 1 else None
            if one in forbid:
                one = None
            te = (text_entries or {}).get(v)
            if lo <= v <= hi and v in names:
                lit = names[v]
            elif ind and mn in ("JPL", "JMP") and te and NAME_RE.match(te) and te not in used and (
                    outside.get(te, v) == v):
                # an entry of the whole text, earlier or later (LQ06, LQ07): CALL NAME / GO FAR NAME
                outside[te] = v
                lit = te
            elif globals_ok and ind and kind == "mri" and mn not in ("JPL", "JMP") and one and NAME_RE.match(one) and (
                    one in globs or (one not in used and one not in outside)):
                # a variable read or written through a literal (LDA I (ACTMP): an outside variable declaration, so that
                # npl-rev reads A:=ACTMP; the literal is then an address word of our assembly, allowed by the
                # matcher's rule 3b because the name has one value in the symbol lists)
                globs[one] = v
                lit = one
            elif one and one in globs:
                lit = one
            elif (ind or kind == "jump") and rn and NAME_RE.match(rn) and rn not in used:
                # the start of a routine the browser decoded in this image or the resident code, by its name
                outside[rn] = v
                lit = rn
            elif (ind or kind == "jump") and one:
                nm = one
                if NAME_RE.match(nm) and nm not in used:
                    outside[nm] = v
                    lit = nm
                else:
                    lit = "%o" % v
            else:
                lit = "%o" % v
            return "(" + lit

    # one pool word has ONE literal text for all its readers. MAC keeps an absolute number and a relocatable name with
    # the same value as two cells (FMAC-1408D, measured: src/mac mac_expr.c literal_intern), so two texts for one word
    # ("JPL I (TSTWP" and "STZ (47365", WBFBL 050545 and 050560, both reading 050564) fold into one cell only while
    # the name is an absolute outside line; in the whole segment TSTWP is a label and they were two cells, one word too
    # many (measured 2026-12-21). The text is chosen for the reader that may name it (indirect or jump) first, then by
    # address.
    for t in sorted(pool):
        rd = []
        for a in refs.get(t, []):
            # the reader's operand as decode passes it to operand(): (kind, displacement, indirect, mnemonic)
            got = []
            decode(p, words[a - lo], lambda kind, d, ind, mn, got=got: got.append((kind, ind, mn)))
            knd, ind, mn = got[0]
            rd.append((0 if (ind or knd == "jump") else 1, a, knd, ind, mn))
        if rd:
            _pr, _a, knd, ind, mn = min(rd)
            pool_lit[t] = pool_text(t, knd, ind, mn)

    def operand(a, kind, d, ind, mn):
        t = a + d
        if t in pool:
            return pool_lit[t] if t in pool_lit else pool_text(t, kind, ind, mn)
        if t in names:
            return names[t]
        return None

    def code_pointer_name(t, v):
        """round 22, hand check A: the name of data word t (value v) when every reader of it in the span is a JPL I or
        JMP I through its label (CALL Ln / GO Ln: the word holds the address of code) and v, outside the span, has a
        name: the whole text's entry there, else the routine the browser names there, else its one list name, chosen
        as for a literal (pool_text). npl-rev then writes INTEGER POINTER Ln:=NAME (real NPL-1896D NA01: the word NAME;
        RUSPW L4..L7 = SPUSH, RUSER, RUSEB, SPOP). A word also read as data, or with no reader, keeps its number."""
        rd = refs.get(t, [])
        if not rd or lo <= v <= hi:
            return None
        for a in rd:
            got = []
            decode(p, words[a - lo], lambda kind, d, ind, mn, got=got: got.append((kind, ind, mn)))
            if not got or not got[0][1] or got[0][2] not in ("JPL", "JMP"):
                return None
        # only the whole text's entries outside the segment or at the START of a routine piece (pointer_entries; None:
        # all of text_entries). An entry inside a piece may label a word that its own SUBR declares as data (MDEAB 061057: SUBR MDEAB,IDEAB with
        # INTEGER IDEAB:=21124), which npl kills at RBUS: INTEGER POINTER L20:=IDEAB assembled to 000000 (measured
        # 2026-12-21 on the whole text, 006-S3FS 074430 and 161360)
        te = ((text_entries or {}) if pointer_entries is None else pointer_entries).get(v)
        rn = (routine_names or {}).get(v)
        one = next(iter(vnames[v])) if len(vnames.get(v, ())) == 1 else None
        for nm in (te, None if rn in forbid else rn, None if one in forbid else one):
            if nm and NAME_RE.match(nm) and nm not in used and outside.get(nm, v) == v:
                outside[nm] = v
                return nm
        return None

    body = []
    for a in range(lo, hi + 1):
        if kinds.get(a) == "other":
            continue
        if a > lo and kinds.get(a - 1) == "other":
            # the next piece of this routine after words of another one: an origin line relative to the location, as
            # the SINTRAN sources write it ("* *+40/", "*+5/"), so the assembly at origin + SHIFT moves it as well
            gap = 0
            while kinds.get(a - 1 - gap) == "other":
                gap += 1
            body.append("*+%o/" % gap)
        if a in pool or a in skip:
            continue
        w = words[a - lo]
        nm = names.get(a)
        is_data = not is_code(a)
        if is_data:
            if nm and not nm.startswith(","):
                body.append("%s=*" % nm)
            elif nm:
                body.append("              %s=*" % nm)
            body.append(code_pointer_name(a, w) or "%o" % w)
            continue
        if nm:
            body.append("              %s=*" % nm)
        if a in through:
            v = through[a]
            body.append("%s I *1; %s" % (decode(p, w)[1][3], names.get(v, "%o" % v)))
            continue
        text, info = decode(p, w, lambda kind, d, ind, mn, a=a: operand(a, kind, d, ind, mn))
        if info and outside_words is not None:
            # a word read through a P-relative operand outside this routine's words (COMSB 051024 = 003776 = SPOP): the
            # operand stays *+d, since a literal (SPOP would put a new pool word inside the span; the word's value, or
            # its one name when the word is used as an address (indirect), follows as a comment in the literal form a
            # source writes ("% (SPOP"). npl drops the comment, the words stay the same. A direct jump reads no word.
            _k, d, ind, imn = info
            t = a + d
            if (not lo <= t <= hi or kinds.get(t) == "other") and (ind or _k != "jump"):
                v = outside_words.get(t)
                if v is not None:
                    rn = (routine_names or {}).get(v)
                    one = next(iter(vnames[v])) if len(vnames.get(v, ())) == 1 else None
                    if one in forbid:
                        one = None
                    if rn in forbid:
                        rn = None
                    if ind and one and NAME_RE.match(one):
                        lit = one
                    elif ind and rn and NAME_RE.match(rn):
                        lit = rn
                    else:
                        lit = "%o" % v
                    text += " % (" + lit
        tx = text.split(" ")[0]
        if tx in TX_VALUE:
            # the name is a symbol of SINTRAN's lists, not of MAC: an outside line NAME=value
            outside[tx] = TX_VALUE[tx]
        body.append(text)
    lines = [""] + ["%s=*;0" % k for k in sorted(globs)] + ["%s=%o" % (k, v) for k, v in sorted(outside.items())] + body
    lines += [")FILL", "%", ")LINE", "%", "\f"]
    return "\n".join(lines), len(outside) + len(globs), {"pool": len(pool), "labels": len(names), "anonymous": anon,
                                                       "globals": globs}


# ---------------------------------------------------------------------------------------------
# Closeness (the measure of tests/npl/test_nplrev_units.c: statements without comments, longest common subsequence)
# ---------------------------------------------------------------------------------------------

def norm_one(s):
    out, q, blank = [], None, False
    for c in s:
        if c in "\r\f":
            continue
        if not q and c == "%":
            break
        if q and c == q:
            q = None
        elif not q and c in "'\"":
            q = c
        if c in " \t":
            blank = True
            continue
        if blank and out:
            out.append(" ")
        blank = False
        out.append(c)
    return "".join(out)


def statements(line):
    """one source line as statements: split at ; outside quotes, a label NAME: on its own, a * to the end of the line"""
    p = norm_one(line)
    out = []
    while p:
        p = p.lstrip(" ")
        if not p:
            break
        if p[0] == "*":
            out.append(p)
            break
        m = re.match(r"^([A-Z0-9.]+):(?!=)", p)
        if m:
            out.append(m.group(1) + ":")
            p = p[m.end():]
            continue
        q, e = None, 0
        while e < len(p) and (q or p[e] != ";"):
            if q and p[e] == q:
                q = None
            elif not q and p[e] in "'\"":
                q = p[e]
            e += 1
        if p[:e].rstrip(" "):
            out.append(p[:e].rstrip(" "))
        p = p[e + 1:]
    return out


def lcs(a, b):
    prev = [0] * (len(b) + 1)
    for x in a:
        cur = [0]
        for j, y in enumerate(b):
            cur.append(prev[j] + 1 if x == y else max(prev[j + 1], cur[j]))
        prev = cur
    return prev[-1]


# ---------------------------------------------------------------------------------------------
# One routine, the three steps
# ---------------------------------------------------------------------------------------------

def star_share(npl_text):
    """the share of the SUBR's statement lines that are * lines (the *NAME=value lines before the SUBR not counted)"""
    inside, total, star = False, 0, 0
    for ln in npl_text.split("\n"):
        if ln.startswith("SUBR "):
            inside = True
            continue
        if not inside or not ln or ln == "RBUS":
            continue
        total += 1
        star += ln.startswith("*")
    return (star / total) if total else 0.0, star, total


def assembled_addresses(rows):
    """the addresses our mac assembled a word at, from the listing rows (the image file is one run of words and reads 0
    where nothing was assembled)"""
    out = set()
    for _ml, addr, words, _sym in rows:
        for k in range(len(words)):
            out.add((addr + k) & 0xFFFF)
    return out


def compare_words(res, globs, kimg, lo, n, syms, kinds=None):
    """kernel-match.py compare_range over each piece of the span (the runs of words not of kind "other"); the outside
    variables are labels of our assembly (from the listing) whose names have the values syms gives"""
    img0, img1, rows = res
    labels = {}
    for _ml, addr, _w, sym in rows:
        if sym in globs:
            labels[sym] = addr
    kinds = kinds or {}
    out = {"equal": True, "reason": "", "relocated": []}
    a = lo
    while a < lo + n:
        if kinds.get(a) == "other":
            a += 1
            continue
        b = a
        while b + 1 < lo + n and kinds.get(b + 1) != "other":
            b += 1
        # our word at a+i against the disk word at a+i (compare_range's start is the disk address of the first word)
        c = km.compare_range(img0, img1, a, b - a + 1, labels, kimg, a, syms)
        out["relocated"] += c["relocated"]
        if not c["equal"]:
            return c
        a = b + 1
    return out


def own_words_only(rows, lo, hi, kinds):
    """None when our assembly put a word at every word of this routine's pieces and at no other address from lo on
    (the outside variables lie before lo); else the reason"""
    got = {x for x in assembled_addresses(rows) if x >= lo}
    want = {x for x in range(lo, hi + 1) if kinds.get(x) != "other"}
    if got == want:
        return None
    extra, missing = sorted(got - want), sorted(want - got)
    return "our words %s" % ("at %06o, not of this routine" % extra[0] if extra else "miss %06o" % missing[0])


def do_routine(a, p, r, kimg, vnames, work, routine_names=None, syms=None, foreign=None, globals_ok=True, entries=None,
               made_name="RV1", forbid=None, text_entries=None, pointer_entries=None, reach_only_code=False):
    """entries: the SUBR names (the first is the routine's own); made_name: the name of a routine with none;
    forbid: names not to use for a value (words_to_mac)"""
    start = int(r["start"], 8)
    sp, why = routine_span(r, foreign)
    out = {"segment": r.get("segment"), "start": r["start"],
           "names": [n["name"] for n in r.get("names", [])]}
    if sp is None:
        out.update({"status": "refused", "reason": "span: " + why})
        return out
    lo, hi, kinds, labels = sp
    words = []
    for ad in range(lo, hi + 1):
        w = kimg.get(ad)
        if w is None and kinds.get(ad) == "other":
            # a word of another routine: not read, never written, never compared (None stays None)
            words.append(None)
            continue
        if w is None:
            out.update({"status": "refused", "reason": "span: word %06o is outside the carved image" % ad})
            return out
        words.append(w)
    out.update({"span_first": "%06o" % lo, "span_last": "%06o" % hi, "words": len(words)})
    entry = list(entries) if entries else [n for n in out["names"] if NAME_RE.match(n)]
    if not entry:
        # no name in the symbol lists: the made-up name npl-rev gives a routine (RV1, reverse-npl.md section 3)
        entry = [made_name]
        out["name_made_up"] = made_name
    tag = r["start"] + "-" + re.sub(r"[^A-Za-z0-9]", "_", r.get("segment") or "")
    d = os.path.join(work, tag)
    os.makedirs(d, exist_ok=True)
    # step 1 proof: the MAC text itself assembles to the span's words. With the literal pool first; when our mac's
    # )FILL does not give the pool words back in that order, again with the pool words as labelled data words
    why = None
    for use_pool in (True, False):
        text, nout, info = words_to_mac(p, words, lo, hi, start, kinds, labels, vnames, entry[:1], use_pool,
                                        routine_names, kimg, globals_ok=globals_ok, forbid=forbid,
                                        text_entries=text_entries, pointer_entries=pointer_entries,
                                        reach_only_code=reach_only_code)
        if text is None:
            why = "words to MAC: " + info
            continue
        # the outside variables take one word each in front of the span in our assembly
        org = lo - len(info["globals"])
        res = assemble(a.mac, text.replace(chr(12), ""), d, "words", org)
        if res is None:
            why = "words to MAC: our mac wrote no image"
            continue
        cmp = compare_words(res, info["globals"], kimg, lo, len(words), syms, kinds)
        ow = own_words_only(res[2], lo, hi, kinds)
        if not cmp["equal"] or ow:
            why = "words to MAC: the MAC text assembles to other words (%s)" % (cmp["reason"] if not cmp["equal"]
                                                                                  else ow)
            continue
        why = None
        out["literal_pool"] = use_pool
        break
    if why:
        out.update({"status": "refused", "reason": why})
        return out
    macf = os.path.join(d, "disk.mac")
    with open(macf, "w", encoding="latin-1", newline="\n") as f:
        f.write(text)
    nplf = os.path.join(d, "disk.npl")
    rv = subprocess.run([a.npl_rev, "--words", "--outside", str(nout), "--names", ",".join(entry), macf, nplf],
                        stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if rv.returncode != 0:
        msg = rv.stderr.decode("latin-1").strip().split("\n")[0]
        out.update({"status": "refused", "reason": "npl-rev: " + msg.replace("npl-rev: refused, ", "")})
        return out
    npl_text = open(nplf, encoding="latin-1").read()
    # step 3: compile, assemble at the span's start, compare every word (kernel-match.py compare_range)
    src = os.path.join(d, "again.npl")
    with open(src, "w", encoding="latin-1", newline="\n") as f:
        f.write(npl_text + "@EOF\n")
    m2 = os.path.join(d, "again.mac")
    subprocess.run([a.npl, src, m2, os.path.join(d, "again.diag"), os.path.join(d, "again.map")],
                   stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if not os.path.exists(m2):
        out.update({"status": "refused", "reason": "proof: our npl wrote no MAC text"})
        return out
    res = assemble(a.mac, open(m2, encoding="latin-1").read(), d, "again", org)
    if res is None:
        out.update({"status": "refused", "reason": "proof: our mac wrote no image"})
        return out
    img0, img1, rows = res
    cmp = compare_words(res, info["globals"], kimg, lo, len(words), syms, kinds)
    if not cmp["equal"]:
        out.update({"status": "refused", "reason": "proof: " + cmp["reason"]})
        return out
    ow = own_words_only(rows, lo, hi, kinds)
    if ow:
        out.update({"status": "refused", "reason": "proof: " + ow})
        return out
    share, nstar, ntot = star_share(npl_text)
    out.update({"status": "npl" if nstar == 0 else "npl with * lines", "npl": npl_text,
                "star_share": round(share, 4), "star_lines": nstar, "statement_lines": ntot,
                "address_words": cmp["relocated"], "labels": info["labels"], "anonymous_labels": info["anonymous"],
                "pool_words": info["pool"]})
    mapf = os.path.join(d, "again.map")
    npl_of_mac = [int(x) for x in open(mapf).read().split()] if os.path.exists(mapf) else []
    # assemble put one line ("org/") in front of again.mac, so listing line k is again.mac line k-1
    mac_lines = ["%o/" % (org & 0xFFFF)] + open(m2, encoding="latin-1").read().split(chr(10))
    # who reads each word: the P-relative operands of the words (proved equal to the disk words above)
    readers = {}
    for x in range(lo, hi + 1):
        if words[x - lo] is None:
            continue
        inf = decode(p, words[x - lo])[1]
        if inf:
            readers.setdefault(x + inf[1], []).append(x)
    out["lines"] = line_addresses(npl_text, rows, [0] + npl_of_mac, lo, hi, mac_lines, readers)
    return out


def line_addresses(npl_text, rows, npl_of_mac, lo, hi, mac_lines=None, pool_users=None):
    """per NPL line the addresses of the words it compiles to, in the form of match-*.json "lines" (kernel-match.py
    try_candidate): {"line", "text", "addresses": 6-digit octal}. rows are our mac's listing rows (MAC line, address,
    words, symbol), npl_of_mac the NPL line of each MAC line (npl's map file); only words lo..hi (the span) count.
    mac_lines are the texts of the MAC lines (listing line k is mac_lines[k-1]), pool_users maps a literal pool cell to
    the addresses of the words that read it: the pool words come from the )FILL MAC line, which npl's map gives to the
    line before it (RBUS, which writes no word of its own); they go to the lines of their readers instead, and a cell
    nothing reads gets an entry of its own with "line" null"""
    src = npl_text.split(chr(10))
    lines = {}
    owner = {}
    pool = []
    for macline, addr, words, _sym in rows:
        mt = mac_lines[macline - 1].strip() if mac_lines and 0 < macline <= len(mac_lines) else ""
        if mt.startswith(")FILL"):
            pool += [addr + k for k in range(len(words)) if lo <= addr + k <= hi]
            continue
        nl = npl_of_mac[macline - 1] if 0 < macline <= len(npl_of_mac) else 0
        if not 0 < nl <= len(src):
            continue
        if not words and _sym and lo <= addr <= hi:
            # a label line (NAME=*) has no word: it stands for the address of the next one (a breakpoint on QFIX)
            lines.setdefault(nl, set()).add(addr)
        for k in range(len(words)):
            if lo <= addr + k <= hi:
                lines.setdefault(nl, set()).add(addr + k)
                # the line whose own word this is (a label line at the same address has no word)
                owner.setdefault(addr + k, nl)
    alone = []
    for c in pool:
        users = [owner[u] for u in (pool_users or {}).get(c, []) if u in owner]
        if users:
            for ln in users:
                lines[ln].add(c)
        else:
            alone.append(c)
    out = [{"line": ln, "text": src[ln - 1].rstrip(), "addresses": ["%06o" % x for x in sorted(lines[ln])]}
           for ln in sorted(lines)]
    out += [{"line": None, "text": "literal pool word", "addresses": ["%06o" % c]} for c in alone]
    return out


def pick_unlinked(cands, n):
    """n routines spread over the image: about 3/5 from the resident common code and the rest from the four segments
    with the most candidates, each group taken at even steps over its routines in address order"""
    groups = {}
    for r in cands:
        groups.setdefault(r.get("segment") or "", []).append(r)
    res_key = [k for k in groups if k.startswith("resident")]
    segs = sorted((k for k in groups if not k.startswith("resident")), key=lambda k: (-len(groups[k]), k))[:4]
    want = [(k, n * 3 // 5) for k in res_key[:1]]
    rest = n - sum(c for _k, c in want)
    for i, k in enumerate(segs):
        want.append((k, rest // len(segs) + (1 if i < rest % len(segs) else 0)))
    out = []
    for k, c in want:
        g = sorted(groups[k], key=lambda r: int(r["start"], 8))
        for i in range(c):
            out.append(g[i * len(g) // c])
    return out


# ---------------------------------------------------------------------------------------------
# Whole segment: one NPL text for every word of a segment, in address order
# ---------------------------------------------------------------------------------------------

DATA_PER_LINE = 12  # values per declaration line: our npl (as the real NPL-1896D) reads at most 126 characters a
#                     line ("***** TOO LONG INPUT LINE", npl.c), and a value list cannot go on to the next line
#                     (measured: "ERROR IN DATA EXPR" on the line after an open list)


def segment_does_not_fit(seg_lo, n):
    """None when n words from seg_lo fit in the 64K-word address space (000000-177777); else the reason. An image past
    177777 has words no address of one text can hold (L07 075-S3SXROU: meta.json base 120000 and 40,960 words, its
    027-S3ISGT record LOGADR 000100, first page 0)."""
    if seg_lo + n - 1 > 0o177777:
        return "%d words from %06o pass 177777: the base does not place the image" % (n, seg_lo)
    return None


def segment_content_end(seg_lo, words):
    """The address of the segment's last word that is not 0. A segment of zero words only (L07 011-S3ERRL, 020-S3SDT5,
    021-S3NMS5, 040-S3FUDRT, 043-S3PATCH, the carved .bin files) has no such word: the whole segment is the zero tail,
    and the end is seg_lo - 1."""
    for i in range(len(words) - 1, -1, -1):
        if words[i]:
            return seg_lo + i
    return seg_lo - 1


def segment_map(seg_lo, seg_hi, content_end, starts, listed, sym_addrs):
    """The segment cut into pieces, every address seg_lo..seg_hi in exactly one: [(lo, hi, kind)], kind "routine"
    (lo is a routine start of the browser) or "data". A piece starts at seg_lo, at every routine start, at every
    symbol-list address no routine lists (a word a routine lists is its own label, WDISK inside RDISK), and after
    content_end (the zero words at the end of the segment). A symbol-list address inside those zero words also starts
    a piece, so the word carries its list name (L07 003-S3CP 144140-144143 FILER, ENTER, LEAVE, OUTTE: values in
    SYMBOL-1-LIST and in the segment's own list)."""
    bounds = {seg_lo}
    bounds |= {a for a in starts if seg_lo <= a <= seg_hi}
    bounds |= {a for a in sym_addrs if seg_lo <= a <= seg_hi and a not in listed}
    if content_end < seg_hi:
        bounds.add(content_end + 1)
    bs = sorted(bounds)
    out = []
    for i, lo in enumerate(bs):
        hi = bs[i + 1] - 1 if i + 1 < len(bs) else seg_hi
        out.append((lo, hi, "routine" if lo in starts else "data"))
    return out


def data_lines(name, words, made):
    """NPL declarations that give exactly these words in place: INTEGER NAME:=w for one word, else INTEGER ARRAY
    NAME:=(...) lines of DATA_PER_LINE values; a line after the first takes the next name made(). Values octal."""
    out = []
    for i in range(0, len(words), DATA_PER_LINE):
        part = words[i:i + DATA_PER_LINE]
        nm = name if i == 0 else made()
        if len(part) == 1:
            out.append("INTEGER %s:=%o" % (nm, part[0]))
        else:
            out.append("INTEGER ARRAY %s:=(%s)" % (nm, ",".join("%o" % w for w in part)))
    return out


def is_location_line(ln):
    """a MAC location line in the NPL text: "*+5/", "* *+40/", "*26000/" (a "*" line), or "26000/" alone; an NPL
    statement such as "0/\\0" (npl-rev, 006-S3FS) is not one"""
    return re.match(r"^\*?\s*(\*[+-]?[0-7]*|[0-7]+)/\s*$", ln) is not None


OUTSIDE_RE = re.compile(r"^\*([A-Z0-9]+)=([0-7]+)$")


def merge_outside(texts, defined, kills=None, later=None):
    """The outside lines (*NAME=value before a SUBR) of every routine text, kept in front of that routine's SUBR: npl
    writes )KILL NAME at RBUS for a name a GO FAR reaches (measured: SPOP), so one line at the top serves only the
    first routine. A name the whole text defines itself (a SUBR name or a declaration) is left out: MAC refuses a
    later definition of it ("ALREADY DEFINED", measured). Returns (lines per text, clashes): a clash is a name with
    two values, or defined in the text at another address.
    kills: per text the names npl kills at its RBUS. A line is written only where its name is not defined at that
    point: MAC refuses a second definition also with the same value ("ALREADY DEFINED MOFTY", measured).
    later: per text the names the whole text defines after it. Such a name keeps its line when npl kills it at this
    RBUS: a literal or GO FAR to a name not yet defined is killed there and assembles as 000000 (measured: UNLQ,
    026102); the kill also clears the line, so the later definition is no second one."""
    seen, clashes, out = {}, [], []
    live = set()
    for i, t in enumerate(texts):
        out.append([])
        for ln in t:
            m = OUTSIDE_RE.match(ln)
            if not m:
                continue
            nm, v = m.group(1), int(m.group(2), 8)
            if nm in defined:
                if defined[nm] is not None and defined[nm] != v:
                    clashes.append((nm, v, defined[nm]))
                if not (later is not None and kills is not None and nm in later[i] and nm in kills[i]):
                    continue
            if nm in seen and seen[nm] != v:
                clashes.append((nm, v, seen[nm]))
            seen.setdefault(nm, v)
            if kills is not None and nm in live:
                continue
            live.add(nm)
            out[-1].append(ln)
        if kills is not None:
            live -= kills[i]
    return out, clashes


def read_kills(path):
    """every name of the )KILL lines of an npl MAC text (one line may name several: ")KILL D14 DD0")"""
    out = set()
    for ln in open(path, encoding="latin-1"):
        if ln.startswith(")KILL "):
            out.update(ln.split()[1:])
    return out


def subr_list_end(ls, i):
    """the index of the last line of the SUBR list that starts at line i: a list longer than one line goes on while a
    line ends with a comma, and its @CR; line follows (npl-rev subr_over_lines, RP-P2-MONCALLS.NPL 3162-3165)"""
    j = i
    while j + 1 < len(ls) and _code(ls[j]).endswith(","):
        j += 1
    if j > i and j + 1 < len(ls) and _code(ls[j + 1]) == "@CR;":
        j += 1
    return j


def subr_list_head(ls, i):
    """the line in front of which a line goes to stand in front of the SUBR at line i: its @ICR line, if it has one"""
    return i - 1 if i > 0 and _code(ls[i - 1]) == "@ICR" else i


def subr_list_names(ls, i):
    """the names of the SUBR at line i (ls[i] starts with "SUBR "), over all its lines"""
    j = subr_list_end(ls, i)
    parts = [_code(ls[k]) for k in range(i, j + 1) if _code(ls[k]) != "@CR;"]
    return [x.strip() for x in " ".join(parts)[5:].rstrip(";").split(",") if x.strip()]


def split_routine_text(npl_text):
    """(outside lines, SUBR..RBUS lines) of one routine's NPL text"""
    lines = npl_text.rstrip("\n").split("\n")
    k = next(i for i, ln in enumerate(lines) if ln.startswith("SUBR"))
    # a SUBR list over lines starts with its @ICR line (npl-rev subr_over_lines): that line goes with the SUBR
    if k and lines[k - 1] == "@ICR":
        k -= 1
    return [ln for ln in lines[:k] if ln.strip()], lines[k:]


def read_symbols(path):
    """address -> names of a carved segment's symbol list ("26000B  FCSTA(FILSYS-SYMBOLS) / ...")"""
    out = {}
    for line in open(path, encoding="latin-1"):
        m = re.match(r"\s*([0-7]+)B\s+(.*)", line)
        if m:
            out[int(m.group(1), 8)] = [x.split("(")[0].strip() for x in m.group(2).split("/")]
    return out


# the names npl-rev gives a routine's DISP fields (src/npl/reverse/nplrev.c disp_name and its callers): D<n> / DM<n>
# INTEGER, DD / TD DOUBLE / TRIPLE, Q INTEGER POINTER, QD / QT DOUBLE / TRIPLE POINTER, ED / ET DOUBLE / TRIPLE
# ARRAY, E INTEGER ARRAY; n the displacement in octal, M for minus
DISP_NAME_RE = re.compile(r"^(D|DD|TD|Q|QD|QT|ED|ET|E)M?[0-7]{1,3}$")


def file_stem(seg):
    """The file name stem of the segment's .npl and .json: the segment key with each run of blanks as one '-'.
    kernel-match.py load_images keys the resident common code "resident " + the file stem, and a blank in a file name
    has to be quoted in every command that names it (resident SINTRAN-DATA_commoncode, 2026-12-23)."""
    return re.sub(r"\s+", "-", seg.strip())


def piece_name(names_here, used, counts=None):
    """The name of a data piece from the symbol list's names at its address: the one name there, if it is a NAME_RE
    name not used yet and not one of the TX instruction names. LDATX..STDTX (143300-143306) are instruction words
    (ND-06.014.2A section 3.3.10.1) that the L07 symbol list carries with those values; 143300 lies inside 006-S3FS,
    so the map cut a piece there. Naming that piece LDATX made `*LDATX 30` at 026017 (FCSTA) a forward use of a label
    defined at 143300: our mac then assembled 143312, the disk has 143330 (measured 2026-12-21). Nor a name of
    npl-rev's DISP form (DISP_NAME_RE): L07 resident 000020-000022 are D1, D2, D3 in the symbol list, and a SUBR's
    "DISP 3; INTEGER D3; PSID" after INTEGER D3:=42645 is ERROR IN DECL -D3- in our npl (161 errors in the resident
    text, measured 2026-12-23). Such a name is left out of the address's names before the choice, so it never stops
    another name there being picked (003-S3CP: DBCOU and 5MSFL share their addresses with names of that form; counted
    as candidates they made the choice None and the text other, measured 2026-12-23). None: no name."""
    names_here = [n for n in names_here if not DISP_NAME_RE.match(n)]
    ns = [n for n in names_here if NAME_RE.match(n) and n not in used and n not in TX_VALUE
          and n[:5] not in NPL_WORDS]
    if len(names_here) == 1:
        return ns[0] if ns else None
    # several names (hand check D: 054330 SDATA / SPOOD): the one the real sources use most (counts:
    # source_use_counts); a tie or no use keeps no name
    return pick_by_count(ns, counts) if counts and len(ns) == len(names_here) else None


def stdi_pool_value(words, lo):
    """The value of the pool word an STD I *+d first word stores through (None when the first word is not STD I *+d,
    021000-021377, or the pool word is outside the words)"""
    w = words[0] if words else None
    if w is None or (w & 0o177400) != 0o021000:
        return None
    d = w & 0o377
    d = d - 256 if d > 127 else d
    return words[d] if 0 <= d < len(words) else None


def code_candidate(p, words, lo, start_ops, push_values=frozenset()):
    """A piece the browser never walked is tried as a routine when its first word's instruction is one that a browser
    routine of the segment starts with (start_ops, measured on the image) and the flow from that word reaches an EXIT
    (146142). 006-S3FS 131654-173565: no browser routine lists it, but its 253 symbol-list addresses start with STD 96,
    BSET 37 ... as the segment's browser routines do (STD 83, BSET 54); measured 2026-12-21. The proof of the routine
    (recompiled to its words) still decides; a piece that fails it stays data."""
    if not words or words[0] is None:
        return False
    first = decode(p, words[0])[0].split()
    if not first or first[0] not in start_ops:
        return False
    # the routines that start with STD I store through the segment's push word and return through GO FAR SPOP, not
    # EXIT (RUSER 053246): an STD I entry through a pool word of the value the browser routines' entries use
    if stdi_pool_value(words, lo) in push_values:
        return True
    hi = lo + len(words) - 1
    reached = flow(p, words, lo, hi, {lo: "code"})
    return any(words[x - lo] == 0o146142 for x in reached if lo <= x <= hi)


# Tables of entry addresses (round 38 of the 006-S3FS README): (name in the symbol lists, carved image that holds it,
# words). MCTAB: "Address of routine containing the actual monitor call code. 1 word per monitor call entry. MCTAB
# resides on DPIT. The monitor call number is index in the table." (ND-820023-1 SINTRAN III-VSX System Documentation,
# table line 2219; ND-60.128.5 section DEFINE-USER-MONITOR-CALL, "MCTAB (address of monitor call code, 1 word per
# entry)"). L07 SYMBOL-1-LIST: MCTAB=005620 (line 3780), MPPTA=006220 (line 3756), the next table, 0400 words on; the
# MON number is the 8-bit operand of MON, so 0400 slots. 044-S3IDPIT is the carved DPIT image (its meta.json:
# "Image of DPIT", load address 4000).
# The page table of a slot (round 38b): MPPTA, "PIT where the routine found in MCTAB is located. 1 byte per monitor
# call entry" (ND-820023-1 line 2220); byte s is in word MPPTA + s/2, the left byte for an even s. That order: LBYT
# reads word (T) + (X)/2, "If the X register is even (X0 = 0), the byte is in the left part of the word" (ND-06.014.2A
# ND-100 Reference Manual, NDInsight Reference-Manuals, lines 4580-4584); and SWAPP in the L07 carve 026-S3IMPIT
# (.asm lines 133-162) reads MPPTA with the call number as X: 032144 LDD I 31 (D = 004205 MONNO), 032154 LDT 22
# (T = 006220 MPPTA), 032155 COPY SD DX, 032156 LBYT, then the byte goes to PCR (032171 TRR PCR). Which segment is on
# that page table: the segment table image 027-S3ISGT ("Image of segment table", load address 0), 8 words per segment,
# segment n at 8n; word 2 LOGADR is "Page table No | First Logical Page", word 3 SEGLENGTH in pages (ND-820023-1
# section "segment table entry", lines 2729-2750). The split, page table in bits 6-11 and first page in bits 0-5, is
# checked on the carve: it gives the PIT column of ND-820023-1 section 2.5 for segments 3, 4, 5, 6, 7, 22, 23, 35,
# 42, 47, 51 (S3FS: LOGADR 000413, PIT 4, page 013 = 026000, as its load address). A slot is a start of SEG only when
# exactly one segment of the image with pages lies on that page table over the address, and that segment is SEG.
# What the RT loader or SEGADM put on the page table later is not in the image; this rule reads the image only.
ENTRY_TABLES = (("MCTAB", "044-S3IDPIT", 0o400, "MPPTA"),)
SEGMENT_TABLE_IMAGE = "027-S3ISGT"


def entry_table_starts(imgs, kb, seg, tables=ENTRY_TABLES, segtable=SEGMENT_TABLE_IMAGE):
    """(taken, refused): address -> "TAB slot nnn, PIT p, segment sss alone there" for each slot whose page table
    holds segment SEG (seg is "006-S3FS", its number the first three octal digits) and no other segment over the
    address; refused: address -> why, for the other slots. A table the symbol lists do not name, or words not in the
    carve, stop the tool: no start is taken from a table that is not there."""
    where = {}
    for s in kb["symbols"]:
        for n in s["names"]:
            where.setdefault(n["name"], set()).add(int(s["addr"], 8))

    def one(name):
        addrs = where.get(name)
        if not addrs or len(addrs) != 1:
            raise SystemExit("entry table %s: the symbol lists give %s, not one address" % (name, sorted(addrs or [])))
        return next(iter(addrs))

    def word(img, x, what):
        w = img.get(x)
        if w is None:
            raise SystemExit("%s: word %06o is not in the carve" % (what, x))
        return w
    st = imgs.get(segtable)
    if st is None:
        raise SystemExit("no carved segment table image %s" % segtable)
    on_pit = {}
    for n in range(len(st.words) // 8):
        logadr, length = st.words[8 * n + 2], st.words[8 * n + 3]
        if length:
            lo = (logadr & 0o77) << 10
            on_pit.setdefault((logadr >> 6) & 0o77, []).append((n, lo, lo + (length << 10) - 1))
    # the segment number is the name's first three octal digits (the carve's file names, "006-S3FS"). An image with no
    # such number (load_images names the resident common code "resident <file>") has no record in the segment table
    # image, so no slot can be "this segment alone there": each slot is refused, saying so
    me = int(seg[:3], 8) if re.match(r"^[0-7]{3}-", seg) else None
    taken, refused = {}, {}
    for name, iname, nwords, pname in tables:
        base, pbase = one(name), one(pname)
        img = imgs.get(iname)
        if img is None:
            raise SystemExit("entry table %s: no carved image %s" % (name, iname))
        for i in range(nwords):
            x = word(img, base + i, name)
            pw = word(img, pbase + i // 2, pname)
            pit = (pw >> 8) if i % 2 == 0 else pw & 0o377
            segs = [n for n, lo, hi in on_pit.get(pit, []) if lo <= x <= hi]
            if me is None:
                refused[x] = "%s slot %03o, PIT %o (%s): %s has no segment number, so no segment table record" % (
                    name, i, pit, pname, seg)
            elif segs == [me]:
                why = "%s slot %03o, PIT %o (%s), segment %03o alone there" % (name, i, pit, pname, me)
                taken[x] = taken[x] + "; " + why if x in taken else why
            else:
                refused[x] = "%s slot %03o, PIT %o (%s): segments over %06o there %s" % (
                    name, i, pit, pname, x, ",".join("%03o" % n for n in segs) or "none")
    for x in taken:
        refused.pop(x, None)
    return taken, refused


def equal_word_segments(carve, imgs, seg):
    """the segments whose carved words and base equal SEG's, SEG itself first: the .bin files compared byte for byte
    and the load addresses (load_images) compared, never the names. L07: 017-S3SMPIT and 026-S3IMPIT, both at 032000
    (cmp equal, measured 2026-12-22); the browser files 231 routines under 026 and none under 017"""
    me = imgs.get(seg)
    segdir = os.path.join(carve, "segments")
    mine = os.path.join(segdir, seg + ".bin")
    if me is None or not os.path.exists(mine):
        return [seg]
    data = open(mine, "rb").read()
    out = [seg]
    for name in sorted(imgs):
        other = os.path.join(segdir, name + ".bin")
        if name == seg or imgs[name].base != me.base or not os.path.exists(other):
            continue
        if os.path.getsize(other) == len(data) and open(other, "rb").read() == data:
            out.append(name)
    return out


def start_proof(x, segsym, tables, proved):
    """why x is a proved routine start (rounds 37 and 38 of the 006-S3FS README), or None: (a) the segment's own symbol
    list names it; (b) a word of an entry-address table holds it (TABLES from entry_table_starts: MCTAB); (c) the
    proved walk (segment-walk.py proved_code: no cell value, no open path) reaches it as code. A SYMBOL-1-LIST name
    alone is none of these: that list also holds plain numbers (SGSTA=000006, 2IOUT=000035)."""
    if x in segsym:
        return "segment symbol list"
    if x in tables:
        return tables[x]
    if proved is not None and x in proved:
        return "proved walk"
    return None


def not_taken_note(x, sym1, refused):
    """the line at the head of the piece that holds a browser start not taken (rounds 37 and 38). REFUSED: the
    entry-table slots whose page table does not prove this segment (entry_table_starts)"""
    if x in refused:
        return "%% BROWSER START %06o: MCTAB entry, page table not proved, NOT TAKEN %%" % x
    if x in sym1:
        return "%% BROWSER START %06o: SYMBOL-1-LIST name only, NOT TAKEN %%" % x
    return "%% BROWSER START %06o NOT TAKEN: IN NO SYMBOL LIST, NOT REACHED BY THE PROVED WALK %%" % x


def keep_proved_code(listed, proved, starts):
    """in place: a word listed as code that the proved walk does not reach and that is no taken start becomes data
    (round 37 of the 006-S3FS README: the browser's code, P+1 after every call and the cells' carved values, is a
    guess). Returns how many words changed."""
    n = 0
    for x, ln in listed.items():
        if ln.get("kind") == "code" and x not in proved and x not in starts:
            listed[x] = dict(ln, kind="data")
            n += 1
    return n


def walk_entry_candidate(walk_cls, lo, proved=None):
    """A symbol-list piece is tried as a routine also when our walk (segment-walk.py, --walk) reaches its first word
    as code. 003-S3CP has no browser routine, so code_candidate's start_ops is empty there and only the walk finds
    routines (19, all proved, 2026-12-22). The proof of the routine still decides; a piece that fails stays data."""
    if proved is not None:
        # round 37: only the proved walk's code (no cell value) makes a candidate
        return lo in proved and walk_cls.get(lo) == "code"
    return walk_cls.get(lo) == "code"


def probe_ops(folder, opcodes):
    """The instructions the real NPL writes, measured: the first word of every line of the probe goldens (the MAC text
    the real NPL-1896D wrote for tests/npl/probes, which our npl matches), when that word is an operation code.
    OPCODES: the names of MAC's permanent symbols (load_perm, mac --grammar). "Constants are identical to instructions
    except for not having an operation code as the first element of the expression" (ND-60.096.01 MAC User's Guide
    section 3.2.2.5), so a line holding a bare name (TTIFI in probe PK01, SPOP in FW01) is a constant word, not an
    instruction. Before this rule such names were counted: 59 with the PK probes, of them 9 names (measured
    2026-12-23)"""
    ops = set()
    if folder and os.path.isdir(folder):
        for fn in sorted(os.listdir(folder)):
            if fn.endswith(".mac"):
                for ln in open(os.path.join(folder, fn), encoding="latin-1"):
                    t = ln.split()
                    if t and re.match(r"^[A-Z]{2,5}$", t[0]) and t[0] in opcodes:
                        ops.add(t[0])
    return ops


# the reasons of a P-relative *+d line to a word of another piece, measured on the real NPL-1896D and MAC (round 5,
# probes SF01, SF02, FE01-FE11): a GO to a later SUBR alone ends in )KILL and the real MAC leaves the word unfilled; a
# CALL keeping it alive adds words; a GO to an earlier SUBR is JMP I (X, a pool word, not a P-relative word
PREL_FORWARD_JMP = "jump into a later piece: GO alone is killed at RBUS, word unfilled (FE02 FE04)"
PREL_BACKWARD_JMP = "jump into an earlier piece: NPL writes JMP I (X (SF01 FE06)"
PREL_OTHER = "P-relative to a word of another piece: no NPL form measured"
# measured 2026-12-21 on the real NPL-1896D and MAC (probes-round12 of the 006-S3FS measurement folder): a name used
# before its declaration is ILL. OPERATION (RL03); a name predeclared =? outside every SUBR is reached only through a
# literal I (NAME (RL04); a local alias L=NAME of a later name is refused by the real MAC, ILL. USE OF COMMAND (RM02);
# a local NAME=? is killed at RBUS and its newest reference is never filled (RL06, the MAC )KILL rule)
PREL_FORWARD_OTHER = "word of a later piece: NPL has no direct form (RL03 RL04 RL06; MAC refuses a forward alias, RM02)"
# an earlier word: only a declaration outside every SUBR can be named, through a local alias (RM01 RN03,
# alias_earlier_words); a name of another SUBR is killed at its RBUS: ILL. OPERATION (RN04), an alias DOUBLE DEF (RM03)
PREL_BACKWARD_OTHER = ("word of an earlier piece that is no declaration outside every SUBR, or an instruction no alias "
                       "probe holds: names of a SUBR are killed at RBUS (RN04 RM03)")


# the reasons of an instruction the real NPL-1896D has no form for (measured 2026-12-21, probes RG01-RG07 in the
# 006-S3FS measurement folder, probes-round11; SC01, SD02-SD05 in probes-round4)
NOFORM_LABEL = "reads or writes a code label: NPL ILL. OPERATION (RG03 RG04)"
NOFORM_INDEXED = "indexed pointer: NPL ILL. STATEMENT (SD02-SD05)"
NOFORM_X_POINTER = "DISP pointer through X: NPL ILL. OPERATION (SC01)"
NOFORM_ZERO = "r:=0 is COPY Dr in NPL, not SAr 0 (RG01)"
NOFORM_SKP_A = "a test of A against 0 is JAZ JAN JAP JAF in NPL; SKP DA only before JMP I (entry (RG02 RG07 RJ01)"
NOFORM_OWN_ENTRY = "direct jump to an entry of its own SUBR: NPL writes JMP I (entry (RJ01 RJ02)"
NOFORM_ONE_SKIP = "skip over one word that is no jump: NPL writes BSKP and JMP (RG06)"
NOFORM_SKP_TARGET = ("the word after the skip is also a jump target (a label or an IF's end): NPL writes a test and "
                     "its jump as one statement, SKP then JMP (SK01-SK08)")
NOFORM_SKIPS_STAR = "skips a * line: NPL writes a test only with the jump it skips (IF .. GO, SB01 SE01)"
NOFORM_DOUBLE_ON_INTEGER = "LDD/STD on a local INTEGER: AD=:L, AD:=L are NPL ILL. OPERATION (RP01)"
# real NPL-1896D, probes ST05-ST08 in probes-round16: on INTEGER POINTER QP=? (a local), AD=:"QP", AD:="QP" and AD=:QP
# are ILL. OPERATION -QP-; A=:"QP" is STA QP (a one-word store has a form, a two-word one has none)
NOFORM_DOUBLE_ON_POINTER = ("LDD/STD on a local INTEGER POINTER: AD=:\"L\", AD:=\"L\", AD=:L are NPL ILL. OPERATION "
                            "(ST05-ST07)")
# instructions with no NPL element: each written as a statement is ILL. ELEM on the real NPL-1896D (probes-round16:
# MO01 "MON 2" -MON-, IO01 ION -,ION-, IO02 IOF -,IOF-, BY01 SBYT, BY02 LBYT); the real kernel sources write them as MAC
# lines (5P-P2-MON60: "PM104"; *MON 2, 5TOERS: *IOF)
NOFORM_ELEM = {op: "%s: no NPL element (%s as a statement is ILL. ELEM, %s); the real sources write *%s" % (op, op, pr, op)
               for op, pr in (("MON", "MO01"), ("ION", "IO01"), ("IOF", "IO02"), ("SBYT", "BY01"), ("LBYT", "BY02"),
                              # round 18, probes-round18 RI01-RI17: the instruction as a statement is ILL. ELEM (the
                              # name, or ",NAME" for one NPL reads after a register). The real sources (NDInsight
                              # SINTRAN/NPL-SOURCE) write them in MAC lines (*RDIV, "*...; RDIV ST"; the uses
                              # without a * seen were later statements of a * line, not every one checked)
                              ("RDIV", "RI01"), ("RMPY", "RI02"), ("STATX", "RI03"), ("LDATX", "RI04"),
                              ("LDDTX", "RI05"), ("STDTX", "RI06"), ("MST", "RI07"), ("MCL", "RI08"), ("EXR", "RI09"),
                              ("IRW", "RI10"), ("BLDA", "RI11"), ("BLDC", "RI12"), ("BSTA", "RI13"), ("LRB", "RI16"),
                              ("SRB", "RI17"))}
# BORA, BORC: ILL. ELEM as a statement too (RI14, RI15); how the real sources write them is not measured
NOFORM_ELEM.update({op: "%s: no NPL element (%s as a statement is ILL. ELEM, %s)" % (op, op, pr)
                    for op, pr in (("BORA", "RI14"), ("BORC", "RI15"))})
# REXO: ILL. ELEM as a statement (RI18), but the real NPL writes REXO for XOR (unit U08: IF A SHZ -17 XOR T BIT 0 gives
# REXO ST DA); the XOR form of REXO CLD SD DT is not measured
NOFORM_ELEM["REXO"] = ("REXO: ILL. ELEM as a statement (RI18); NPL writes REXO for XOR (U08), the XOR form of this "
                       "line is not measured")
NOFORM_OUTSIDE_VAR = "variable outside the segment: NPL declares it (a word), *NAME=v is ILL. OPERATION (RK01 RK02)"
NOFORM_BSET_BAC = ("BSET BAC / BCM: no NPL element (BS02 T BCM 3: ILL. ELEM -,BCM-); the real NPL-1896D writes BCM only in "
                   "its fixed text BSET BCM 170 DT, BAC never (mnemonic table, docs/npl/language.md)")
NOFORM_RADD_NO_SOURCE = ("RADD AD1 Dr with no source: real NPL-1896D X+0+1 (RA04, RA05), but our npl writes RADD Dr, "
                         "AAr 1 for it")
# round 19, probes SN01-SN37 in probes-round19 of the 006-S3FS measurement folder (real NPL-1896D). Two kinds: the NPL
# forms tried for the instruction give other words or are errors (no form found, which is not proof that none exists),
# and tests that NPL does write as IF .. GO, which npl-rev does not write in these places yet.
NOFORM_R19 = {
    "SKP": "bare SKP: no NPL element (SKP as a statement is ILL. ELEM -,SKP-, SN19)",
    "JPL ,X": ("call through X: CALL X, CALL 0,X, CALL X.0, CALL FAR X, CALL (X), CALL @X are ERROR IN JUMP (SN07 "
               "SN21 SN34 XC01 XC02 XC03); the real source writes *JPL ,X (IF X:=URESTART><0 THEN; *JPL ,X)"),
    "SWAP CLD": ("SWAP CLD SA DD: D:=:A is SWAP SA DD (SN08), A:=:D SWAP SD DA (XS01), AD:=A and A:=:\"0\" ILL. "
                 "OPERATION (SN09 XS02), D:=A; A:=0 and A=:D; A:=0 two words (SN22 XS03); no form found"),
    "COPY SA DA": "COPY SA DA: A:=A gives no word in NPL (RJ05); A=:A gives it (XA01), npl-rev writes that",
    "RADD CM1": ("RADD CM1 Dr: A-1, A:=A-1, A+-1 are AAA -1 (SN16 XM01 XM02), A+0-1 is RADD DA then AAA -1 (SN28), "
                 "A-\"0\"-1 AAA 0 then AAA -1 (XM03); NPL writes r-1 as one RADD only for D and L (SN36); no form found"),
    "RADD CM1 CLD": ("RADD CM1 CLD ST DD: D:=T-1 is two words (SN17), D:=T+0-1, D:=0+T-1, D:=0-T-1 three (SN29 SN24 "
                     "XN02), D:=-T-1 and D:=-T; D-1 ILL. OPERATION -D- (XN01 XN03); no form found"),
    "RADD ADC CM1 CLD": ("RADD ADC CM1 CLD SA DA: A:=A+C-1 and A:=A+0+C-1 are two words (SN18 SN30), A:=A-1+C and "
                         "A:=0-A-1+C ILL. OPERATION -C- (SN31 XN05), A:=-A-1+C and A:=-A+C-1 ILL. OPERATION -A- "
                         "(XN04 XN06); no form found"),
    "BSKP ONE C": ("a jump when C is 0: IF C GO is BSKP ZRO SSC (SN26), IF C=0 and IF C><1 are ILL. ELEM -C- (SN27 "
                   "XK02), IF NOT C ERROR IN IF -NOT- (SN20), IF C NBIT 0 ILL. ELEM -NBIT- (XK03), IF C THEN ELSE GO "
                   "L FI writes three jumps (XK01); no form found"),
    "IF BIT GO": ("NPL writes this test and its jump as IF r BIT n GO / NBIT (SN01, also through an INTEGER POINTER); "
                  "npl-rev does not write it here yet"),
    "IF GO FAR": "NPL writes this test and its jump as IF A=0 / A=T GO FAR (SN02 SN03); npl-rev does not write it yet",
    "IF D GO": "NPL writes this test and its jump as IF D=0 GO (SN25); npl-rev does not write it here yet",
    "JNC": ("JNC: NPL writes it only as the end of FOR X:=-n DO .. OD (our npl stmt.inc, measured Y121 Y125); "
            "npl-rev has no FOR"),
}


def noform_r19(t, nxt):
    """the round-19 reason of instruction t (its words) before the line nxt, or None (NOFORM_R19)"""
    ops = t[1:]
    n = (nxt or "").strip()
    if t == ["SKP"]:
        return NOFORM_R19["SKP"]
    if t == ["JPL", ",X"]:
        return NOFORM_R19["JPL ,X"]
    if t[0] == "SWAP" and ops[:1] == ["CLD"]:
        return NOFORM_R19["SWAP CLD"]
    if t == ["COPY", "SA", "DA"]:
        return NOFORM_R19["COPY SA DA"]
    if t[0] == "RADD" and len(ops) == 2 and ops[0] == "CM1" and ops[1] in ("DA", "DT", "DX", "DB"):
        return NOFORM_R19["RADD CM1"]
    if t[0] == "RADD" and ops[:2] == ["CM1", "CLD"]:
        return NOFORM_R19["RADD CM1 CLD"]
    if t[0] == "RADD" and ops[:3] == ["ADC", "CM1", "CLD"]:
        return NOFORM_R19["RADD ADC CM1 CLD"]
    if t == ["BSKP", "ONE", "60"] and n.startswith("GO "):
        return NOFORM_R19["BSKP ONE C"]
    if t[0] == "BSKP" and len(ops) == 3 and ops[0] in ("ONE", "ZRO") and n.startswith("GO "):
        return NOFORM_R19["IF BIT GO"]
    if t[0] == "SKP" and ops[-1:] == ["UEQ"] and ops[:-1] in (["DA"], ["ST", "DA"]) and n.startswith("GO FAR "):
        return NOFORM_R19["IF GO FAR"]
    if t == ["SKP", "DD", "UEQ"] and n.startswith("GO "):
        return NOFORM_R19["IF D GO"]
    if t[0] == "JNC":
        return NOFORM_R19["JNC"]
    return None


JUMPS_DIRECT = ("JMP", "JPL", "JAZ", "JAF", "JAN", "JAP", "JPC", "JNC", "JXZ", "JXN")


# --join-forward: a routine piece is joined with at most this many later pieces
JOIN_MAX = 8


def forward_join_end(p, kimg, pieces, k, listed):
    """The index of the last piece that a code word of routine piece k reaches P-relative past its own end (pieces:
    (lo, hi, kind) in address order; listed: the words' lines, kind "code" is code), or None. In the real kernel
    sources such a word is always inside the same SUBR..RBUS: a pool at RBUS or at a *)FILL line, or a local declared
    =? at the top and defined at its word (npl-forward-data-references-2026-12-21, FD01-FD04; 5TOERS 026100-026113).
    A piece that reaches more than JOIN_MAX pieces on gives None."""
    lo, hi, kind = pieces[k]
    if kind != "routine":
        return None
    far = None
    for x in range(lo, hi + 1):
        if (listed.get(x) or {}).get("kind") != "code" or kimg.get(x) is None:
            continue
        info = decode(p, kimg.get(x))[1]
        if info and x + info[1] > hi:
            far = max(far or 0, x + info[1])
    if far is None:
        return None
    for m in range(k + 1, min(len(pieces), k + 1 + JOIN_MAX)):
        if pieces[m][0] <= far <= pieces[m][1]:
            return m
    return None


def join_forward_pieces(a, p, kimg, seg, pieces, by_start, listed, segsym, vnames, syms):
    """--join-forward: each routine piece whose code reaches a later piece (forward_join_end) is tried as ONE routine
    with the pieces up to that one: their words in one SUBR, the other routine pieces' names as more entry points
    (their labels), the data pieces' words not listed (the flow decides; a run the code reads becomes local
    declarations, npl-rev writes a forward one NAME=? at the top as the real 5TOERS does, FD01). Kept only when the
    joined routine is proved and has fewer * lines than its parts proved alone. Returns (pieces, joins)."""
    work = os.path.join(a.work, "j")

    def try_routine(lo, hi):
        r = by_start[lo]
        lines = [segment_label(listed[x], segsym) for x in range(lo, hi + 1) if x in listed]
        r2 = {"start": r["start"], "names": r.get("names", []), "segment": seg, "decoded": True, "lines": lines}
        # the entries as the segment loop makes them: the routine's own name, then every symbol-list label inside
        # (106043 SETTF joined had 23 and npl-rev refused its SUBR line, over 126 characters: measured 2026-12-21)
        # a routine with no name gets a made-up one in the segment loop (RVn); RV1 here, only for this proof
        ents = [n["name"] for n in r.get("names", []) if NAME_RE.match(n["name"])][:1] or ["RV1"]
        for x in range(lo + 1, hi + 1):
            for nm in (listed.get(x, {}).get("label") or "").split():
                if NAME_RE.match(nm) and nm not in ents and nm in segsym.get(x, []):
                    ents.append(nm)
                    break
        # one work folder per span: the joined proof and the proofs of its parts alone start at the same address,
        # and each keeps its own files for reading afterwards
        res = do_routine(a, p, r2, kimg, vnames, os.path.join(work, "%06o-%06o" % (lo, hi)), None, syms, None,
                         globals_ok=False, entries=ents, reach_only_code=True)
        if "npl" not in res:
            why[0] = res.get("reason")
            return None
        return res

    out, joins, refused, k = [], [], [], 0
    why = [None]
    while k < len(pieces):
        m = forward_join_end(p, kimg, pieces, k, listed)
        if m is not None and all(pieces[j][2] in ("routine", "data") for j in range(k, m + 1)):
            lo, hi = pieces[k][0], pieces[m][1]
            why[0] = None
            joined = try_routine(lo, hi)
            jwhy = why[0]
            alone = 0
            for j in range(k, m + 1):
                if pieces[j][2] == "routine":
                    rj = try_routine(pieces[j][0], pieces[j][1])
                    alone = None if rj is None or alone is None else alone + rj["star_lines"]
            if joined is not None and alone is not None and joined["star_lines"] < alone:
                joins.append({"first": "%06o" % lo, "last": "%06o" % hi, "pieces": m - k + 1,
                              "star_lines_alone": alone, "star_lines_joined": joined["star_lines"]})
                out.append((lo, hi, "routine"))
                k = m + 1
                continue
            refused.append({"first": "%06o" % lo, "last": "%06o" % hi, "pieces": m - k + 1,
                            "why": "joined not proved: %s" % (jwhy or "no name") if joined is None else "a part alone not proved"
                            if alone is None else "%d * lines joined, %d alone" % (joined["star_lines"], alone)})
        out.append(pieces[k])
        k += 1
    join_forward_pieces.refused = refused
    return out, joins


CALL_USE_RE = r"(?:CALL\s+|GO\s+FAR\s+|JPL\s+I\s+\(|JMP\s+I\s+\()(%s)(?![A-Z0-9])"


# folders under --sources that hold no real source: NDInsight SINTRAN/kernel-browser holds the kernel browser's data and
# its decompiled NPL (npl/<ver>/*.json, made from the carved words, partly by these tools). Read as a source, a text
# made by this tool counted its own names: L07 025-S3IRPIT 215 was ERRFA in one run and ER126 in the next, with the
# same tools, as that folder changed (2026-12-23)
NOT_SOURCE_DIRS = ("kernel-browser",)


def source_walk(root):
    """(folder, file names) under root in a fixed order, without the NOT_SOURCE_DIRS folders"""
    for d, sub, files in os.walk(root):
        sub[:] = sorted(x for x in sub if x not in NOT_SOURCE_DIRS)
        yield d, sorted(files)


def source_call_counts(root, names):
    """name -> how often the real sources under root write it as the target of a call or far jump (CALL NAME,
    GO FAR NAME, JPL I (NAME, JMP I (NAME), for the names given"""
    counts = {n: 0 for n in names}
    if not names:
        return counts
    alt = "|".join(sorted((re.escape(n) for n in names), key=len, reverse=True))
    rx = re.compile(CALL_USE_RE % alt)
    for d, files in source_walk(root):
        for fn in files:
            try:
                txt = open(os.path.join(d, fn), encoding="latin-1").read()
            except OSError:
                continue
            for m in rx.finditer(txt):
                counts[m.group(1)] += 1
    return counts


def source_use_counts(root, names):
    """name -> how often the real sources under root write it at all (any use, a whole word), for the names given"""
    counts = {n: 0 for n in names}
    if not names:
        return counts
    alt = "|".join(sorted((re.escape(n) for n in names), key=len, reverse=True))
    rx = re.compile(r"(?<![A-Z0-9])(%s)(?![A-Z0-9])" % alt)
    for d, files in source_walk(root):
        for fn in files:
            if not fn.upper().endswith(".NPL"):
                continue
            try:
                txt = open(os.path.join(d, fn), encoding="latin-1").read()
            except OSError:
                continue
            for m in rx.finditer(txt):
                counts[m.group(1)] += 1
    return counts


INNER_LIT_RE = re.compile(r"^\*([A-Z]+) I \(([0-7]+)( .*)?$")


def name_inner_literals(lines, picks):
    """(lines, outside lines): every * line "*MN I (octal" whose value has a name in picks (a word inside another SUBR,
    read or written through a literal, hand check B) names it, and one outside line per name goes in front of the text.
    MAC folds an absolute name and the same number into one pool word, so the words stay (FMAC, see words_to_mac)."""
    out, top, done = [], [], set()
    for ln in lines:
        m = INNER_LIT_RE.match(ln)
        v = int(m.group(2), 8) if m else None
        if m and m.group(1) not in ("JPL", "JMP") and v in picks:
            nm = picks[v]
            ln = "*%s I (%s%s" % (m.group(1), nm, m.group(3) or "")
            if nm not in done:
                done.add(nm)
                top.append("*%s=%o %% outside value" % (nm, v))
        out.append(ln)
    return out, top


REASON_KEEP = 20  # a reason of this many characters or fewer stays in the text as it is ("word as number")


def code_reasons(lines):
    """Round 23 (H, step 1): the reason of a * line (its comment, after the first " % ") is written in the text as a
    short code R1, R2, ... when it is longer than REASON_KEEP characters; the full text is in the returned table
    {code: reason}, which goes into the json. Codes are given by the number of lines, most first, ties by the text.
    A long line read by the real NPL-1896D is cut at 128 characters and the rest read as a line of its own
    (probes-round23 LL03 LL04 LL11 LL12): with the codes no line of the text reaches 128."""
    def reason(ln):
        if star_line(ln) is None or " % " not in ln:
            return None
        r = ln.split(" % ", 1)[1]
        return r if len(r) > REASON_KEEP else None
    n = {}
    for ln in lines:
        r = reason(ln)
        if r is not None:
            n[r] = n.get(r, 0) + 1
    code = {r: "R%d" % (k + 1) for k, (r, _c) in enumerate(sorted(n.items(), key=lambda kv: (-kv[1], kv[0])))}
    out = []
    for ln in lines:
        r = reason(ln)
        out.append(ln if r is None else ln.split(" % ", 1)[0] + " % " + code[r])
    return out, {c: r for r, c in sorted(code.items(), key=lambda kv: int(kv[1][1:]))}


def note_literal_names(lines, notes):
    """Round 23, J: a * line "*MN I (octal" whose value is in notes (several list names, none picked: no use in the
    real sources, 146274 = CUSER or XSTZ) keeps the number and gets the names in its comment, in front of the reason
    code ("% CUSER or XSTZ, R3"). Runs after code_reasons."""
    out = []
    for ln in lines:
        m = INNER_LIT_RE.match(ln)
        v = int(m.group(2), 8) if m else None
        if m and v in notes:
            code, sep, why = ln.partition(" % ")
            ln = code + " % " + notes[v] + (", " + why if sep else "")
        out.append(ln)
    return out


def pick_by_count(names, counts):
    """the one name of names with the most uses in counts; None when the most is 0 or two names share it

    A CHOICE, NOT A PROOF (Ronny, 2026-12-24): when several list names share one address, the name the real
    sources use most is taken. Nothing in the words proves that this is the name the source line wrote; it is
    the most likely one by use count. The other rule (one name with two addresses names neither,
    drop_names_with_two_addresses) is a proof rule; this one is kept as a choice on purpose."""
    best = sorted(((counts.get(n, 0), n) for n in names), reverse=True)
    if not best or best[0][0] == 0 or (len(best) > 1 and best[1][0] == best[0][0]):
        return None
    return best[0][1] if NAME_RE.match(best[0][1]) else None


def syms_in_segment(syms, lo, hi):
    """the names whose value in the symbol lists lies inside lo..hi"""
    return {n for n, vs in syms.items() if any(lo <= v <= hi for v in vs)}


LIT_ABSOLUTE = ("indirect to a word with no declaration in this text: AD=:NAME, A:=NAME, AD=:\"NAME\" are NPL "
                "ILL. OPERATION for an outside *NAME=v (LQ02 LQ04)")
LIT_OTHER_SUBR = ("word inside another SUBR, no entry there: names of a SUBR are killed at RBUS (RN04 RM03); "
                  "*NAME=v is ILL. OPERATION (LQ02 LQ04)")
LIT_IN_ARRAY = "word inside a data declaration: the declared form (RL01 RL04) needs the declaration cut at the word; open"
LIT_CALL_DATA = "call or far jump to a word the text declares as data: CALL / GO FAR of a data name (LC01 LC02)"
LIT_TIE = "value with several names, the real sources call none of them more than the others: which name is not known"
LIT_NO_NAME = "value with no name in the symbol lists: NPL CALL / GO FAR needs a name (LQ01 LQ03)"
LIT_DIRECT = ("direct literal: A:=\"n\" is SAA n (LQ01); the pool form A:=\"NAME\" needs a name, and the words do "
              "not say the number is one (%s in the symbol lists) (LQ01 LQ05)")


def literal_reason(t, v, where, nnames):
    """the reason of a * line whose operand is a literal number (n: its value v): where is "out" (outside the
    segment), "data" (inside a data piece of the text), "entry" (a routine's entry) or "inside" (inside a routine, no
    entry); nnames the count of names the symbol lists give v"""
    ind = "I" in t[1:]
    if not ind:
        return LIT_DIRECT % ("no name" if nnames == 0 else "1 name" if nnames == 1 else "%d names" % nnames)
    if t[0] in ("JPL", "JMP"):
        if where == "data":
            return LIT_CALL_DATA
        if where == "inside":
            return LIT_OTHER_SUBR
        return LIT_TIE if nnames > 1 else LIT_NO_NAME
    if where == "data":
        return LIT_IN_ARRAY
    if where == "inside":
        return LIT_OTHER_SUBR
    return LIT_ABSOLUTE


def noform_reason(t, labels, nxt, subrs=None, ints=None, iptrs=None):
    """the measured no-form reason of an instruction (t: its words), or None. labels: the code labels of the SUBR it
    stands in (a line NAME:); nxt: the next line of the text; subrs: (the SUBR names defined before this SUBR's end,
    every SUBR name of the text)"""
    ops = t[1:]
    if subrs and t[0] == "JMP" and len(ops) == 1 and ops[0] in subrs[1] and labels and ops[0] in labels:
        return NOFORM_OWN_ENTRY
    if subrs and t[0] == "JMP" and len(ops) == 1 and ops[0] in subrs[1] and not (labels and ops[0] in labels):
        # a direct GO to another SUBR's name: earlier gives JMP I (X (SF01), later is killed at RBUS (FE02, FE04)
        return PREL_BACKWARD_JMP if ops[0] in subrs[0] else PREL_FORWARD_JMP
    # ints: the names the SUBR declares INTEGER (not DOUBLE); real NPL-1896D, RP01 in probes-round12
    if ints and t[0] in ("LDD", "STD") and len(ops) == 1 and ops[0] in ints:
        return NOFORM_DOUBLE_ON_INTEGER
    # iptrs: the names the SUBR declares INTEGER POINTER
    if iptrs and t[0] in ("LDD", "STD") and len(ops) == 1 and ops[0] in iptrs:
        return NOFORM_DOUBLE_ON_POINTER
    if "I" in ops and ",B" in ops and ",X" in ops:
        return NOFORM_INDEXED
    if "I" in ops and re.match(r"^-?[0-7]*,X$", ops[-1]):
        return NOFORM_X_POINTER
    if labels and ops and ops[-1] in labels and (t[0] not in JUMPS_DIRECT or "I" in ops):
        return NOFORM_LABEL
    # a name may start with a digit (3FINR): INTEGER 3FINR, A=:3FINR is STA I (3FINR on the real NPL (SN14)
    if "I" in ops and re.match(r"^\((?![0-7]+$)[A-Z0-9]+$", ops[-1]) and t[0] not in ("JPL", "JMP"):
        return NOFORM_OUTSIDE_VAR
    if t[0] in ("BSET", "BSKP") and ops and ops[0] in ("BAC", "BCM"):
        return NOFORM_BSET_BAC
    r19 = noform_r19(t, nxt)
    if r19:
        return r19
    if t[0] == "RADD" and ops[:1] == ["AD1"] and len(ops) == 2 and ops[1] in ("DA", "DT", "DX"):
        return NOFORM_RADD_NO_SOURCE
    if t[0] in ("SAA", "SAT", "SAX") and ops == ["0"]:
        return NOFORM_ZERO
    if t[0] == "SKP" and len(ops) == 2 and ops[0] == "DA" and nxt is not None and not nxt.startswith("*") and             not nxt.startswith("GO FAR"):
        return NOFORM_SKP_A
    if t[0] in ("SKP", "BSKP") and nxt is not None and nxt.startswith("*"):
        return NOFORM_SKIPS_STAR
    if t[0] == "BSKP" and nxt is not None and not re.match(r"^(\*?JMP|GO) ", nxt.strip()):
        return NOFORM_ONE_SKIP
    if t[0] == "SKP" and nxt is not None and (nxt.strip() in ("FI", "ELSE") or re.match(r"^[A-Z0-9]+:\s*$", nxt)):
        return NOFORM_SKP_TARGET
    return None


def star_reason(line, ops, labels=None, nxt=None, subrs=None, ints=None, iptrs=None):
    """Why a * line of the whole text is not NPL, by kind: an outside NAME=value line; a word written as a number; an
    instruction whose operand is a literal number with no name, or a P-relative *+d to a word with no label; an
    instruction no probe output of the real NPL holds (ops, probe_ops); else an instruction the real NPL writes for which
    npl-rev has no statement yet."""
    body = line[1:].split("%")[0].strip()
    if OUTSIDE_RE.match(line):
        return "outside value"
    t = body.split()
    if not t or re.match(r"^[0-7]+$", t[0]):
        return "word as number"
    if any(re.match(r"^\([0-7]+$", x) for x in t[1:]):
        return "literal, no name"
    if any(re.match(r"^\*[+-][0-7]+$", x) for x in t[1:]):
        # a word inside the routine's own span always gets a label (words_to_mac), and words after the span that the
        # routine reads are taken into it (post_targets), so a *+d left here names a word of another piece
        if t[0] == "JMP" and len(t) == 2:
            return PREL_FORWARD_JMP if t[1].startswith("*+") else PREL_BACKWARD_JMP
        return PREL_FORWARD_OTHER if any(x.startswith("*+") for x in t[1:]) else PREL_BACKWARD_OTHER
    if t[0] in NOFORM_ELEM:
        return NOFORM_ELEM[t[0]]
    if t[0] not in ops:
        return "%s in no probe output" % t[0]
    return noform_reason(t, labels, nxt, subrs, ints, iptrs) or "no npl-rev statement yet"


def drop_names_with_two_addresses(segsym):
    """(the list without them, {name: [addresses]}): a name the segment's own symbol list gives two or more addresses
    names none of them. K05's SYMBOL-1-LIST and SYMBOL-2-LIST give 9ERR 013261 and 013361, 9ERRA 013253 and 013352,
    9FLEA 013326 and 013404, 9FLER 013333 and 013412, FYLLI 013451 and 013673, NW9ER 013555 and 013672, FMCOM, CHMEM and
    NSTOP, every pair inside the resident common code. An NPL text defines a name once; with both, the second was a
    label inside another routine: DOUBLE DEF -9ERR- (K05 resident, 2026-12-23). Nothing in the words or the lists shows
    which address the name is right for (both lists are the version's own, both values are in the placed range), so
    neither keeps it and both words get the names any unnamed word gets. Addresses outside the segment are not in the
    list (segment-symbols.py writes the placed range only), so a name inside once and outside once keeps its name."""
    where = {}
    for x, ns in segsym.items():
        for n in ns:
            where.setdefault(n, set()).add(x)
    two = {n: sorted(v) for n, v in where.items() if len(v) > 1}
    if not two:
        return segsym, {}
    out = {}
    for x, ns in segsym.items():
        keep = [n for n in ns if n not in two]
        if keep:
            out[x] = keep
    return out, two


def segment_label(ln, segsym):
    """A browser line with only the label names the segment's own symbol list has at that address. The browser labels
    a word with a name of any symbol list whose value is that address: 006-S3FS 107442 carries RUSER (025-S3IRPIT's
    value), while 006-S3FS's own list has RUSER at 053246, a SUBR of the whole text; the label inside 500WD was a second
    definition ("DOUBLE DEF -RUSER-", whole text 2026-12-21)."""
    here = segsym.get(int(ln["addr"], 8), [])
    if not ln.get("label"):
        # hand check D: a word the segment's own list names gets that name as its label (LEAVE 054624, ISTCK 054724
        # inside routines); a label line adds no word
        names = [n for n in here if NAME_RE.match(n)]
        return dict(ln, label=" ".join(names)) if names else ln
    keep = [n for n in ln["label"].split() if n in here]
    out = dict(ln)
    if keep:
        out["label"] = " ".join(keep)
    else:
        out.pop("label")
    return out


def unlabelled_entries(text, names):
    """The names of `names` that label no line of the npl text: a label is a name and ':' at the start of a line,
    one or more of them in front of the statement (NAME: or NAME1: NAME2: ...)."""
    labels = set()
    for ln in text.split("\n"):
        m = re.match(r"\s*((?:[A-Z0-9]+:\s*)+)", ln)
        if m:
            labels.update(re.findall(r"([A-Z0-9]+):", m.group(1)))
    return [n for n in names if n not in labels]


def inner_entry_names(lo, hi, listed, segsym, used, entries):
    """(address, name) of the symbol-list labels inside the routine piece lo..hi that become SUBR names: npl kills a
    label at RBUS (measured), so another routine reaches it only as a SUBR name. The label is read as the text writes
    it (segment_label), not from the raw line: a piece joined in front of a piece that is a routine only by the walk
    (no browser line) holds that piece's start with an empty label, and segment_label names it from the symbol list.
    Read raw, GNAMT 050223 (and GBUFS, MSTMP, GNNAM, CLCOM, ECLCO, WRMSG, INPER) was a label and no SUBR name, an
    earlier routine's outside line *GNAMT=50223 was kept, and our mac gave ALREADY DEFINED (006-S3FS, 2026-12-22)."""
    out, taken = [], set(entries)
    for x in range(lo + 1, hi + 1):
        if x not in listed:
            continue
        for nm in (segment_label(listed[x], segsym).get("label") or "").split():
            if NAME_RE.match(nm) and nm not in used and nm not in taken and nm in segsym.get(x, []):
                out.append((x, nm))
                taken.add(nm)
                break
    return out


def whole_line_addresses(a, text, origin, d):
    """npl text line (1 based) -> the first address its words take, the text compiled by our npl and assembled by our
    mac at origin (npl --map, mac -S -n); with the assembled words {address: [words]} and the npl error count. None
    when a step fails. A text that fills the MAC name table (B45) is compiled with its outside names killed after their
    last use (kill_after_last_use), the line numbers given back as lines of `text`."""
    r, full = compile_line_addresses(a, text, origin, d)
    if not full:
        return r
    killed, _n, r = fit_name_table(a, text, origin, d)
    if r is None:
        return None
    old, back, i = text.split("\n"), {}, 0
    for k, ln in enumerate(killed.split("\n")):
        if i < len(old) and ln == old[i]:
            back[k + 1] = i + 1
            i += 1
    return {back[n]: x for n, x in r[0].items() if n in back}, r[1], r[2]


def fit_name_table(a, text, origin, d):
    """B45: a text that fills the real MAC's name table. First its outside names are killed after the RBUS that follows
    their last use; when our mac still prints TABLE FULL / LOCAL, the names after the last RBUS too (top=True). Returns
    (text, names killed, the compile_line_addresses result of that text)."""
    killed, n = kill_after_last_use(text)
    r, full = compile_line_addresses(a, killed, origin, d)
    if full:
        killed, n = kill_after_last_use(text, top=True)
        r, _full = compile_line_addresses(a, killed, origin, d)
    return killed, n, r


def compile_line_addresses(a, text, origin, d):
    """whole_line_addresses for the text as it is: (the result or None, whether our mac printed TABLE FULL / LOCAL)"""
    os.makedirs(d, exist_ok=True)
    src = os.path.join(d, "lines.npl")
    with open(src, "w", encoding="latin-1", newline="\n") as f:
        f.write(text.rstrip("\n") + "\n@EOF\n")
    m1, dg, mp = (os.path.join(d, x) for x in ("lines.mac", "lines.diag", "lines.map"))
    subprocess.run([a.npl, "--map=" + mp, src, m1, dg], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                   stderr=subprocess.DEVNULL)
    if not (os.path.exists(m1) and os.path.exists(mp) and os.path.exists(dg)):
        return None, False
    mm = re.search(r"(\d+) ERRORS? DETECTED", open(dg, encoding="latin-1").read())
    errs = int(mm.group(1)) if mm else None
    om, mp2, sm, img, lst = (os.path.join(d, x) for x in ("lines.o.mac", "lines.o.map", "lines.srcmap",
                                                          "lines.img", "lines.lst"))
    # the origin line in front of the MAC text: one more MAC line, so the line map gets one more entry in front
    with open(om, "w", encoding="latin-1", newline="\n") as f:
        f.write("%o/\n" % origin + open(m1, encoding="latin-1").read())
    with open(mp2, "w", encoding="latin-1", newline="\n") as f:
        f.write("0\n" + open(mp, encoding="latin-1").read())
    rv = subprocess.run([a.mac, "-S", sm, "-n", src, mp2, "-L", lst, "-o", img, om], stdin=subprocess.DEVNULL,
                        stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    full = "TABLE FULL / LOCAL" in rv.stdout.decode("latin-1")
    if rv.returncode != 0 or not os.path.exists(sm) or not os.path.exists(lst):
        return None, full
    l2a = {}
    for ln in open(sm, encoding="latin-1"):
        m = re.match(r".*:(\d+)\s*->\s*([0-7]+)\s*$", ln)
        if m:
            l2a.setdefault(int(m.group(1)), int(m.group(2), 8))
    got = {}
    for _ml, ad, ws, _s in listing_rows(lst):
        for k, v in enumerate(ws):
            got.setdefault(ad + k, []).append(v)
    return (l2a, got, errs), full


# Hand check F (round 22): the layout of the real SINTRAN sources, measured on the 70 listing files of NDInsight SINTRAN
# NPL-SOURCE/NPL and NPL-SOURCE-2/NPL (README section 22): SUBR 1013 of 1015 and RBUS 1000 of 1007 at column 0,
# declarations at column 0 (2269 of 2592); a statement at column 7 (14,145 of 21,190 at the outer level) and 3 more for
# each THEN/DO level (10, 13, 16, 19, 22, 25, 28 the most common at levels 1-7); FI/OD/ELSE at the level of their IF; a
# label at column 0 (4804 of 4826), with its statement on the same line (4180 of 4826), the statement at the column it
# would have alone (column 7: 2309 times, the most common); a comment after code most often at column 49 (3003 times).
# A * line inside a SUBR is indented like a statement (1897 of 3101 such lines are indented; 1204 at column 0), also
# after a label ("MTP03: *JMP I *1; MTP00", MP-P2-TERM-DRIV); an outside line *NAME=value in front of a SUBR stays at
# column 0. Readers of the text find a * line with star_line. A line is never made 128
# characters or longer: our npl and the real NPL read at most 127 (src/npl/compiler/npl.c, measured U02 U06).
LAYOUT_STMT, LAYOUT_STEP, LAYOUT_COMMENT, LAYOUT_MAX = 7, 3, 49, 127
LAYOUT_COL0 = re.compile(r"^(SUBR|RBUS|INTEGER|DOUBLE|TRIPLE|BYTE|REAL|DISP|PSID)\b")


def star_line(ln):
    """the * line in a line of the laid-out text (after a label and blanks: layout_text), or None"""
    m = re.match(r"^(?:[A-Z0-9]+:)?\s*(\*.*)$", ln)
    return m.group(1) if m else None


def layout_split(ln):
    """(code, comment) of a line: the comment from the first % outside quotes, or None"""
    q = None
    for i, c in enumerate(ln):
        if q:
            if c == q:
                q = None
        elif c in "'\"":
            q = c
        elif c == "%":
            return ln[:i].rstrip(), ln[i:]
    return ln.rstrip(), None


# Round 24: the routine prologue as the real sources write it, the MAC macros of NPL-SOURCE-2 05-SSCOM.NPL, line for
# line. Measured on the real NPL-1896D and the real MAC (probes-round24 MF01, MG05-MG08, MH03, MH10): the )MCDEF lines
# as * lines are copied to the MAC text as they are; "*DATA n" then "LABEL: *FENTR" is the five words STD I (ASTCK;
# COPY SL DA; COPY SB DD; SAB n+1; JPL I (SPUSH, and the two literals go to the next )FILL in the order of first use.
# DATA kills A first, so it may follow another DATA with no FLEAV between (MH10); SDATA (A=6) may not (MG03, ALREADY
# DEFINED A), so DATA is written for every prologue.
MACRO_DEFS = ["*)MCDEF DATA $PAR",
              "*)KILL A; A=$PAR +1; ]",
              "*)MCDEF FENTR",
              "*STD I (ASTCK; COPY SL DA; COPY SB DD; SAB A; JPL I (SPUSH; ]"]
FLEAV_DEFS = ["*)MCDEF FLEAV",
              "*SAA -A; JMP I (SPOP; )KILL A; ]"]
FENTR_NOTE = "% FENTR of 05-SSCOM"
ASTCK_VALUE = 0o147417


def _code(ln):
    """the statement part of a line: no comment, no blanks at either end"""
    return ln.split("%")[0].strip()


def spop_kept_defined(ls):
    """Round 25: NPL kills SPOP at the RBUS of a SUBR with a GO FAR SPOP (MN02's MAC text ends in )KILL SPOP); a pool
    word INTEGER POINTER Lx:=SPOP does not kill it (taking it as a kill gave ALREADY DEFINED SPOP after SOUTB in the
    round-25 text). A FLEAV names SPOP only inside a * line, so after a SUBR whose every GO FAR SPOP is a FLEAV the
    MAC symbol SPOP stays defined, and the next *SPOP=3776 in front of a later SUBR would be ALREADY DEFINED SPOP.
    That line is dropped while SPOP is still defined with the same value (it makes no word); a SUBR with a
    GO FAR SPOP kills it again at its RBUS. Returns the lines."""
    out, alive, in_subr, names = [], None, False, False
    for ln in ls:
        code = _code(ln)
        m = re.match(r"^\*SPOP=([0-7]+)$", code)
        if m and not in_subr:
            if alive == m.group(1):
                continue
            alive = m.group(1)
        elif code.startswith("SUBR "):
            in_subr, names = True, False
        elif code == "RBUS":
            if names:
                alive = None
            in_subr = False
        elif in_subr and not code.startswith("*") and re.search(r"\bGO FAR SPOP\b", code):
            names = True
        out.append(ln)
    return out


def macro_prologues(text, skip=()):
    """Round 24 (task 1): each routine prologue npl-rev writes, in the two shapes the text holds, as "*DATA n-1" and
    "*FENTR" (MACRO_DEFS, once at the top). Shape 1, the literal form: [L:] *STD I (ASTCK / A:=L / B=:D:=n /
    CALL SPUSH; the literals stay the same two in the same order. Shape 2, the pool form: [L:] AD=:Lx / A:=L /
    B=:D:=n / CALL Ly, where the SUBR declares DOUBLE POINTER Lx:=ASTCK's value and on the next line INTEGER POINTER
    Ly:=SPUSH, and names Lx and Ly nowhere else: that pair becomes *)FILL, which puts the two literals of the FENTRs in
    front of it there (MG07 = MG08). The words are proved by the caller's whole compile. Returns (text, count)."""
    ls = text.split("\n")
    out_count = 0
    fleav_count = [0]
    # SUBR ranges
    i = 0
    res = list(ls)
    while i < len(res):
        if not res[i].startswith("SUBR ") or res[i] in skip:
            i += 1
            continue
        j = i + 1
        while j < len(res) and res[j] != "RBUS":
            j += 1
        sub = list(range(i, j))
        # the pool pairs of this SUBR
        pairs = {}
        for k in sub:
            m = re.match(r"^DOUBLE POINTER (L\d+):=(-?\d+|ASTCK)$", _code(res[k]))
            if m and k + 1 < j:
                v = m.group(2)
                val = ASTCK_VALUE if v == "ASTCK" else int(v, 8) & 0xFFFF
                m2 = re.match(r"^INTEGER POINTER (L\d+):=SPUSH$", _code(res[k + 1]))
                if val == ASTCK_VALUE and m2:
                    pairs[(m.group(1), m2.group(1))] = k
        changes = {}
        used_pairs = set()
        pro_pair = {}
        for k in sub:
            if k + 3 >= j:
                break
            c0 = _code(res[k])
            ml = re.match(r"^(?:([A-Z0-9]+):\s*)?(.*)$", c0)
            lab, st0 = ml.group(1), ml.group(2)
            if _code(res[k + 1]) != "A:=L" or _code(res[k + 3]) == "":
                continue
            mb = re.match(r"^B=:D:=([0-7]+)$", _code(res[k + 2]))
            if not mb or int(mb.group(1), 8) < 1:
                continue
            c3 = _code(res[k + 3])
            pair = None
            if st0 == "*STD I (ASTCK" and c3 == "CALL SPUSH":
                pass
            else:
                ma = re.match(r"^AD=:(L\d+)$", st0)
                mc = re.match(r"^CALL (L\d+)$", c3)
                if not (ma and mc and (ma.group(1), mc.group(1)) in pairs):
                    continue
                pair = (ma.group(1), mc.group(1))
            if any(x in changes for x in range(k, k + 4)):
                continue
            ind = re.match(r"^(\s*)", res[k + 1]).group(1)
            head = (lab + ":").ljust(len(ind)) if lab else ind
            changes[k] = ind + "*DATA %o" % (int(mb.group(1), 8) - 1)
            changes[k + 1] = head + "*FENTR"
            changes[k + 2] = None
            changes[k + 3] = None
            if pair:
                used_pairs.add(pair)
                pro_pair[k] = pair
        # a pair is taken only when its names are used by the prologues alone
        for pair in list(used_pairs):
            names = set(pair)
            k0 = pairs[pair]
            bad = False
            for k in sub:
                if k in (k0, k0 + 1) or changes.get(k, "") is None or k in changes:
                    continue
                code = _code(res[k])
                if re.match(r"^(INTEGER|DOUBLE) POINTER .*=\?", code):
                    continue
                if names & set(re.findall(r"[A-Z0-9]+", code)):
                    bad = True
                    break
            if bad:
                used_pairs.discard(pair)
        for k, pair in pro_pair.items():
            if pair not in used_pairs:
                for x in range(k, k + 4):
                    changes.pop(x, None)
        if not changes:
            i = j + 1
            continue
        # round 25 (probes-round25, real NPL-1896D and real MAC). N: the one exit "A:=w; GO FAR SPOP" (SAA -n, w its
        # 16-bit word) of a *DATA's stretch (to the next *DATA or RBUS) with n = that DATA's frame is *FLEAV (SAA -A; JMP I (SPOP: MN01 = MN02, a
        # DATA after a FLEAV is no error); a label stays (MN03). A stretch with two such exits keeps both: FLEAV kills A,
        # and the sources write one FLEAV per routine, the other exits jump to it (24-SYMBOLIC-DEBUGGER PT3FUSER
        # GO FAR NSGSX, RMAGT), which would be other words here.
        # M: *DATA names the frame's last field, as the sources do (24-SYMBOLIC-DEBUGGER "*DATA FUBU2", "*DATA ERRCO",
        # each the last field of the DISP 0 block of the frame), when the SUBR declares an INTEGER field at DISP n-1
        # (MD01 = MD02: the DISP field is a MAC symbol before the DATA line, A = field + 1).
        fields = {}
        for k in sub:
            mf = re.match(r"^DISP ([0-7]+); INTEGER ([A-Z][A-Z0-9]*); PSID$", _code(res[k]))
            if mf:
                fields.setdefault(int(mf.group(1), 8), mf.group(2))
        data_at = sorted(k for k, v in changes.items() if v is not None and _code(v).startswith("*DATA "))
        for n_d, kd in enumerate(data_at):
            v = int(_code(changes[kd]).split()[1], 8)
            end = data_at[n_d + 1] if n_d + 1 < len(data_at) else j
            exits = []
            for k in range(kd + 1, end):
                if k in changes:
                    continue
                # npl-rev writes SAA -n as A:=w, w the 16-bit word (177600..177777 for n = 200..1); the frame size n is
                # the word's two's complement
                me = re.match(r"^(?:([A-Z0-9]+):\s*)?A:=(1776[0-7][0-7]|1777[0-7][0-7]); GO FAR SPOP$", _code(res[k]))
                if me:
                    exits.append((k, me.group(1), 0o200000 - int(me.group(2), 8)))
            if len(exits) == 1 and exits[0][2] == v + 1:
                k, lab, _n = exits[0]
                ind = re.match(r"^(\s*)", changes[kd]).group(1)
                changes[k] = ((lab + ":").ljust(len(ind)) if lab else ind) + "*FLEAV"
                fleav_count[0] += 1
            if v in fields:
                changes[kd] = re.match(r"^(\s*)", changes[kd]).group(1) + "*DATA " + fields[v]
        gone = set()
        for pair in sorted(used_pairs):
            k0 = pairs[pair]
            changes[k0] = "       *)FILL"
            changes[k0 + 1] = None
            gone |= set(pair)
        # the =? predeclarations of the names of every pair taken, all at once (one line may hold names of two pairs)
        for k in sub:
            code = _code(res[k])
            mp = re.match(r"^((?:INTEGER|DOUBLE) POINTER )(.*)$", code)
            if mp and "=?" in code and k not in changes:
                items = [x.strip() for x in mp.group(2).split(",")]
                keep = [x for x in items if x.split("=")[0] not in gone]
                if len(keep) != len(items):
                    changes[k] = (mp.group(1) + ",".join(keep)) if keep else None
        out_count += sum(1 for v in changes.values() if v is not None and v.endswith("*FENTR"))
        for k, v in changes.items():
            res[k] = v
        i = j + 1
    res = [ln for ln in res if ln is not None]
    if fleav_count[0]:
        res = spop_kept_defined(res)
    if out_count:
        res = MACRO_DEFS + (FLEAV_DEFS if fleav_count[0] else []) + res
    return "\n".join(res), out_count


def pool_far_literals(text, heads, lit_nums=None):
    """Round 25 (task 3): in each SUBR whose line is in heads, every GO FAR NAME of a statement becomes GO Lz, and
    INTEGER POINTER Lz:=NAME is put where NAME's literal lands: in front of the next *)FILL line, else in front of
    RBUS (NPL's literals go to the next )FILL, the one of RBUS last; MG06, MG08). One word per name and place, in the
    order of first use; the new names Lz=? are declared on a line after the SUBR line. GO Lz through an INTEGER
    POINTER is the same JMP I as GO FAR NAME through its literal cell (the pool form npl-rev writes, "GO L7" with
    INTEGER POINTER L7:=SPOP). Then no literal of a GO FAR waits at a *)FILL that macro_prologues puts in place of the
    pool pair (SOUTB: GO FAR SPOP moved the words). The words are proved by the caller."""
    ls = text.split("\n")
    out = []
    i = 0
    while i < len(ls):
        if ls[i] not in heads or not ls[i].startswith("SUBR "):
            out.append(ls[i])
            i += 1
            continue
        j = i + 1
        while j < len(ls) and ls[j] != "RBUS":
            j += 1
        body = ls[i + 1:j]
        nums = [int(x, 8) for x in re.findall(r"\bL([0-7]+)\b", "\n".join(body))]
        nxt = [max(nums) + 1 if nums else 1]
        # round 26: the names whose CALL is no literal: the SUBR's labels that are not its entries (CALL of an own
        # entry is JPL I (entry, RJ01) and the names it declares
        entries = set(subr_list_names(ls, i))
        own = set()
        for ln in body:
            own |= set(re.findall(r"^([A-Z][A-Z0-9]*):(?!=)", _code(ln))) - entries
            # a name the SUBR declares (DISP 10; INTEGER POINTER Q10: CALL Q10 is JPL I,B Q10, no literal)
            md = re.match(r"^(?:DISP [0-7]+; )?(?:INTEGER|DOUBLE|TRIPLE|BYTE|REAL)\b(.*)$", _code(ln))
            if md:
                own |= set(re.findall(r"\b([A-Z][A-Z0-9]*)\b", md.group(1)))
        groups = []  # [(landing index in body, {(kind, value): Lz})] in order; kind "P" pointer, "I" plain INTEGER
        cur = {}
        rewritten = []

        def pool(kind, v):
            if (kind, v) not in cur:
                cur[(kind, v)] = "L%o" % nxt[0]
                nxt[0] += 1
            return cur[(kind, v)]

        def value(v):
            # a number as npl-rev writes a pool word: the full 16-bit octal word, never with a minus sign (owner ruling
            # 2026-12-22: the value may not be signed)
            return v

        for k, ln in enumerate(body):
            code = _code(ln)
            if code == "*)FILL":
                if cur:
                    groups.append((k, cur))
                cur = {}
                rewritten.append(ln)
                continue
            # round 26: a * line whose one literal waits at the *)FILL: *JPL I (v is CALL Lz, *JMP I (v GO Lz (an
            # INTEGER POINTER Lz:=v, JPL I Lz / JMP I Lz), *LDX (v is X:=Lz with INTEGER Lz:=v (LDX Lz); measured on
            # our npl (round-26 README), the words are proved by the caller's compile
            # *LDA I (v, *STA I (v, *ADD I (v, *LDT I (v, *STT I (v, *LDX I (v, *STX I (v are A:=Lz, A=:Lz, A+Lz,
            # T:=Lz, T=:Lz, X:=Lz, X=:Lz through INTEGER POINTER Lz:=v (our npl: LDA I L5 .. STX I L5)
            ms = re.match(r"^((?:[A-Z0-9]+:)?\s*)\*(JPL I|JMP I|LDX|LDA I|STA I|ADD I|LDT I|STT I|LDX I|STX I) "
                          r"\(([A-Z0-9]+)$", code)
            if ms:
                head = re.match(r"^((?:[A-Z0-9]+:)?\s*)", ln).group(1)
                op, v = ms.group(2), value(ms.group(3))
                deref = {"LDA I": "A:=", "STA I": "A=:", "ADD I": "A+", "LDT I": "T:=", "STT I": "T=:",
                         "LDX I": "X:=", "STX I": "X=:"}
                if op == "LDX":
                    rewritten.append(head + "X:=" + pool("I", v))
                elif op in deref:
                    rewritten.append(head + deref[op] + pool("P", v))
                else:
                    rewritten.append(head + ("CALL " if op == "JPL I" else "GO ") + pool("P", v))
                continue
            # round 26: lit_nums {SUBR line: {statement: [numbers]}}, measured from our npl's MAC text: each number our
            # npl put out as a literal on that statement ("AND (377", "LDT (147715") is INTEGER Lz:=n, its first
            # place on the line after its label (the key is the statement without its label)
            lab_len = len(re.match(r"^(\s*(?:[A-Z0-9]+:(?!=))?\s*)", ln).group(1))
            stmt = _code(ln[lab_len:])
            measured = ((lit_nums or {}).get(ls[i]) or {}).get(stmt) if not stmt.startswith("*") else None
            if measured:
                for v in measured:
                    pm = re.search(r"(?<![A-Z0-9.])%s(?![A-Z0-9])" % re.escape(v), ln[lab_len:])
                    if pm:
                        p0, p1 = lab_len + pm.start(), lab_len + pm.end()
                        ln = ln[:p0] + pool("I", value(v)) + ln[p1:]
                code = _code(ln)
            if code.startswith("*") or not re.search(r"\b(GO FAR|CALL) [A-Z][A-Z0-9]*\b", code):
                rewritten.append(ln)
                continue

            def sub(m):
                if m.group(1) == "CALL" and (m.group(2) in own or re.match(r"^L[0-7]+$", m.group(2))):
                    return m.group(0)
                return ("GO " if m.group(1) == "GO FAR" else "CALL ") + pool("P", m.group(2))

            rewritten.append(re.sub(r"\b(GO FAR|CALL) ([A-Z][A-Z0-9]*)\b", sub, ln))
        if cur:
            groups.append((len(body), cur))
        if not groups:
            out.extend(ls[i:j + 1])
            i = j + 1
            continue
        at = {k: g for k, g in groups}
        names = [z for _k, g in groups for kv, z in g.items() if kv[0] == "P"]
        plain = [z for _k, g in groups for kv, z in g.items() if kv[0] == "I"]
        out.append(ls[i])
        # at most 8 names a line, as npl-rev writes them (a line of 128 characters or more is TOO LONG INPUT LINE)
        for b in range(0, len(names), 8):
            out.append("INTEGER POINTER " + ",".join(z + "=?" for z in names[b:b + 8]))
        for b in range(0, len(plain), 8):
            out.append("INTEGER " + ",".join(z + "=?" for z in plain[b:b + 8]))
        for k in range(len(rewritten) + 1):
            if k in at:
                for (kind, nm), z in at[k].items():
                    out.append(("INTEGER POINTER %s:=%s" if kind == "P" else "INTEGER %s:=%s") % (z, nm))
            if k < len(rewritten):
                out.append(rewritten[k])
        out.append("RBUS") if j < len(ls) else None
        i = j + 1
    return "\n".join(out)


# Round 26 (task 2): a DO..OD whose body holds a label that a GO outside the loop names (TUSRT: L3, L4 and L5 inside
# the loop, reached from the code after OD) is written with labels instead: DO is a label on the loop's first
# statement, OD is GO to it (OD is the jump back to the DO), WHILE c is IF not-c GO to a label on the statement after
# OD. Only the conditions whose opposite is one NPL relation are taken: = and ><, >= and <, BIT and NBIT; others
# (>>=, >, <=, ...) keep the DO..OD. The words are proved by open_loops_proved.
LOOP_NOT = {"><": "=", "=": "><", ">=": "<", "<": ">=", " BIT ": " NBIT ", " NBIT ": " BIT "}


def _loop_not(cond):
    """the opposite of a WHILE condition, or None when it is not one of LOOP_NOT's relations"""
    m = cond.replace(":=", "\x01\x02").replace("=:", "\x03\x04")
    hits = [(x.start(), x.group(0)) for x in re.finditer(r">>=|<<=|>>|<<|><|>=|<=| NBIT | BIT |=|<|>", m)]
    if len(hits) != 1 or hits[0][1] not in LOOP_NOT:
        return None
    p, op = hits[0]
    m = m[:p] + LOOP_NOT[op] + m[p + len(op):]
    return m.replace("\x01\x02", ":=").replace("\x03\x04", "=:")


def open_loops(text, skip=()):
    """Every innermost DO..OD of a SUBR not in skip whose body holds a label named by a GO outside the loop, written
    as labels and GO (see LOOP_NOT). Returns (text, loops changed, SUBR lines changed)."""
    ls = text.split("\n")
    out, n, heads = [], 0, []
    i = 0
    while i < len(ls):
        if not ls[i].startswith("SUBR ") or ls[i] in skip:
            out.append(ls[i])
            i += 1
            continue
        j = i
        while j < len(ls) and ls[j] != "RBUS":
            j += 1
        sub = ls[i:j]
        changed = False
        for _rep in range(16):
            codes = [_code(x) for x in sub]
            bare = [re.sub(r"^[A-Z0-9]+:(?!=)\s*", "", c) for c in codes]
            labs = [(re.match(r"^([A-Z0-9]+):(?!=)", c) or [None, None])[1] for c in codes]
            found = None
            st = []
            for k, c in enumerate(bare):
                if c == "DO":
                    st.append(k)
                elif c == "OD" and st:
                    s = st.pop()
                    if any(bare[x] == "DO" or bare[x].endswith(" DO") for x in range(s + 1, k)):
                        continue
                    inner = {labs[x] for x in range(s + 1, k) if labs[x]}
                    outer = set()
                    for x in list(range(0, s + 1)) + list(range(k, len(sub))):
                        outer |= set(re.findall(r"\bGO ([A-Z0-9]+)\b", codes[x])) if not codes[x].startswith("*") else set()
                    if not (inner & outer) or labs[s] or labs[k] or s + 1 >= k:
                        continue
                    whiles = [x for x in range(s + 1, k) if bare[x].startswith("WHILE ")]
                    if any(_loop_not(bare[x][6:]) is None for x in whiles):
                        continue
                    if LAYOUT_COL0.match(bare[s + 1]) or (whiles and (k + 1 >= len(sub) or not bare[k + 1]
                                                                       or LAYOUT_COL0.match(bare[k + 1]))):
                        continue
                    found = (s, k, whiles)
                    break
                elif c.endswith(" DO"):
                    st.append(k)
            if found is None:
                break
            s, k, whiles = found
            nums = [int(x, 8) for x in re.findall(r"\bL([0-7]+)\b", "\n".join(sub))]
            nxt = max(nums) + 1 if nums else 1
            # a new label stands on a line of its own, as in the text before layout_text (which joins it to the
            # statement after it): the top label in place of the DO line, the end label after the OD line
            top = labs[s + 1]
            sub[s] = None
            if top is None:
                top = "L%o" % nxt
                nxt += 1
                sub[s] = top + ":"
            od = "GO " + top
            if whiles:
                end = labs[k + 1]
                if end is None:
                    end = "L%o" % nxt
                    od += "\n" + end + ":"
                for x in whiles:
                    sub[x] = "IF " + _loop_not(bare[x][6:]) + " GO " + end
            sub[k] = od
            sub = [y for x in sub if x is not None for y in x.split("\n")]
            n += 1
            changed = True
        if changed:
            heads.append(ls[i])
        out.extend(sub)
        i = j
    return "\n".join(out), n, heads


def name_pointer_words(text, line_addr, vnames, counts=None):
    """Round 26, item O: each INTEGER POINTER Lx:=number of a SUBR that the SUBR reads only by CALL Lx / GO Lx (the
    word holds the address of code, as for code_pointer_name), whose value has exactly one list name (vnames, NAME_RE)
    that the text defines where every SUBR sees it, at that value: an entry on a SUBR line whose label line takes that
    address (line_addr: text line, 1 based -> first address), or an outside line *NAME=value. Such a word is written
    INTEGER POINTER Lx:=NAME. A name only a label inside some SUBR is killed at its RBUS, and an entry its own SUBR
    declares as data assembled to 000000 (MDEAB IDEAB, round 22), so those are not taken. The words are proved by the
    caller. Returns (text, {reason: count}).
    Round 27 (with counts, source_use_counts of the names): a value with several list names takes the one the real
    sources use most (pick_by_count, the rule of the literals, hand check B); when the text does not define that name
    where every SUBR sees it and does not use it otherwise, it is returned in outside {name: value} for one outside
    line *NAME=value (add_outside_lines). A tie or no use keeps the number with all the names in the comment
    ("% CUSER or XSTZ", as note_literal_names). Then the result is (text, reasons, outside)."""
    ls = text.split("\n")
    where = {}
    entries = set()
    for k, ln in enumerate(ls):
        if ln.startswith("SUBR "):
            entries |= set(subr_list_names(ls, k))
    for k, ln in enumerate(ls):
        c = _code(ln)
        mo = re.match(r"^\*([A-Z][A-Z0-9]*)=([0-7]+)$", c)
        if mo:
            where.setdefault(mo.group(1), set()).add(int(mo.group(2), 8))
            continue
        ml = re.match(r"^([A-Z][A-Z0-9]*):(?!=)", c)
        if ml and ml.group(1) in entries and (k + 1) in line_addr:
            where.setdefault(ml.group(1), set()).add(line_addr[k + 1])
    reasons = {}
    outside = {}

    def count(r):
        reasons[r] = reasons.get(r, 0) + 1

    i = 0
    while i < len(ls):
        if not ls[i].startswith("SUBR "):
            i += 1
            continue
        j = i
        while j < len(ls) and ls[j] != "RBUS":
            j += 1
        codes = [_code(x) for x in ls[i:j]]
        for k in range(i, j):
            m = re.match(r"^INTEGER POINTER (L[0-7]+):=(-?[0-7]+)$", codes[k - i])
            if not m:
                continue
            lx, v = m.group(1), int(m.group(2), 8) & 0xFFFF
            uses = [c for x, c in enumerate(codes) if x != k - i and not LAYOUT_COL0.match(c)
                    and re.search(r"\b%s\b" % lx, c)]
            if not uses:
                count("no reader")
                continue
            if any(re.search(r"\b%s\b" % lx, re.sub(r"\b(CALL|GO) %s\b" % lx, "", c)) for c in uses):
                count("read as data")
                continue
            ns = sorted(n for n in vnames.get(v, ()) if NAME_RE.match(n))
            if not ns:
                count("no list name")
                continue
            if len(ns) > 1:
                if counts is None:
                    count("several list names")
                    continue
                pk = pick_by_count(ns, counts)
                if pk is None:
                    code, sep, why = ls[k].partition(" % ")
                    ls[k] = code.rstrip().ljust(49) + "% " + " or ".join(ns) + (", " + why if sep else "")
                    count("several list names, a tie or no use (names in the comment)")
                    continue
                if where.get(pk) != {v}:
                    if where.get(pk) or pk in outside or re.search(r"(?<![A-Z0-9])%s(?![A-Z0-9])" % pk, text):
                        if outside.get(pk) != v:
                            count("several list names, the name used is taken otherwise in the text")
                            continue
                    outside[pk] = v
                ls[k] = ls[k].replace(":=" + m.group(2), ":=" + pk, 1)
                count("several list names, named by use in the real sources")
                continue
            if where.get(ns[0]) != {v}:
                count("list name not defined where the SUBR sees it")
                continue
            ls[k] = ls[k].replace(":=" + m.group(2), ":=" + ns[0], 1)
            count("named")
        i = j + 1
    if counts is None:
        return "\n".join(ls), reasons
    return "\n".join(ls), reasons, outside


def outside_line_index(ls):
    """the index after the last outside line "*NAME=v % outside value" of the head (the lines before the first SUBR
    or declaration), else after the macro lines of the head"""
    at = 0
    for k, ln in enumerate(ls):
        if LAYOUT_COL0.match(ln):
            break
        if ln.startswith("*"):
            at = k + 1
    return at


def add_outside_lines(text, outside):
    """text with one line *NAME=value (column 49: % outside value) for each name of outside, in name order, after
    the outside lines of the head (outside_line_index)"""
    if not outside:
        return text
    ls = text.split("\n")
    at = outside_line_index(ls)
    new = [("*%s=%o" % (n, outside[n])).ljust(49) + "% outside value" for n in sorted(outside)]
    return "\n".join(ls[:at] + new + ls[at:])


def name_pointer_words_proved(a, text, seg_lo, kimg, vnames, counts=None):
    """name_pointer_words, proved: line addresses from a compile of text, then the named text compiled; a SUBR with a
    line whose words differ gets its numbers back (at most 8 rounds). Returns (text, reasons). With counts (round
    27) the names picked for values with several list names are taken too, and their outside lines
    (add_outside_lines) go in front; the comparison of lines is made on the text without those lines."""
    d = os.path.join(a.work, "ptrnames")
    rl = whole_line_addresses(a, text, seg_lo, d)
    if rl is None:
        return text, {}
    la = rl[0]
    if counts is None:
        new, reasons = name_pointer_words(text, la, vnames)
        outside = {}
    else:
        new, reasons, outside = name_pointer_words(text, la, vnames, counts)
    several = "several list names, named by use in the real sources"
    for _round in range(8):
        if new == text:
            return text, reasons
        nl, ol = new.split("\n"), text.split("\n")
        if len(nl) != len(ol):
            return text, {}
        # the outside lines only for names some line still uses
        used = {n: v for n, v in outside.items() if any(nl[k] != ol[k] and re.search(r":=%s\b" % n, nl[k])
                                                        for k in range(len(nl)))}
        full = add_outside_lines(new, used)
        shift = len(used)
        at = outside_line_index(nl)
        r2 = whole_line_addresses(a, full, seg_lo, d)
        if r2 is None:
            return text, {}
        got = r2[1]
        lp = listing_line_pairs(os.path.join(d, "lines.lst"), os.path.join(d, "lines.o.map"))
        bad = {ln for ln, x in lp if got.get(x) != [kimg.get(x)]}
        if not bad and r2[2] == 0:
            return full, reasons
        heads = set()
        for ln in bad:
            k = ln - 1
            if k >= at + shift:
                k -= shift
            elif k >= at:
                return text, {}  # an outside line's own word: not expected
            k = min(k, len(nl) - 1)
            while k >= 0 and not nl[k].startswith("SUBR "):
                k -= 1
            heads.add(k)
        if not heads:
            return text, {}
        # the SUBRs with a word that differs: their lines back as they were, the count moved to a reason
        for k in heads:
            j = k
            while j < len(nl) and nl[j] != "RBUS":
                if nl[j] != ol[j]:
                    m = re.match(r"^INTEGER POINTER L[0-7]+:=(-?[0-7]+)$", _code(ol[j]))
                    nm = len([n for n in vnames.get(int(m.group(1), 8) & 0xFFFF, ()) if NAME_RE.match(n)]) if m else 0
                    key = several if nm > 1 and reasons.get(several) else "named"
                    if " or " in nl[j] and _code(nl[j]) == _code(ol[j]):
                        key = None  # a comment only: no word changes
                    if key:
                        reasons[key] -= 1
                        reasons[key + ", words differ in the whole text"] = reasons.get(
                            key + ", words differ in the whole text", 0) + 1
                    nl[j] = ol[j]
                j += 1
        new = "\n".join(nl)
    return text, {}


def loop_entry_counts(text):
    """(DO..OD loops, loops whose body holds a label named by a GO outside the loop) of the whole text"""
    ls = text.split("\n")
    total = entered = 0
    i = 0
    while i < len(ls):
        if not ls[i].startswith("SUBR "):
            i += 1
            continue
        j = i
        while j < len(ls) and ls[j] != "RBUS":
            j += 1
        codes = [_code(x) for x in ls[i:j]]
        bare = [re.sub(r"^[A-Z0-9]+:(?!=)\s*", "", c) for c in codes]
        st = []
        for k, c in enumerate(bare):
            if c == "DO" or c.endswith(" DO"):
                st.append(k)
            elif c == "OD" and st:
                s0 = st.pop()
                total += 1
                inner = {m.group(1) for x in range(s0 + 1, k) for m in [re.match(r"^([A-Z0-9]+):(?!=)", codes[x])] if m}
                outer = set()
                for x in list(range(0, s0 + 1)) + list(range(k, len(codes))):
                    if not codes[x].startswith("*"):
                        outer |= set(re.findall(r"\bGO ([A-Z0-9]+)\b", codes[x]))
                if inner & outer:
                    entered += 1
        i = j + 1
    return total, entered


def open_loops_proved(a, text, seg_lo, kimg):
    """open_loops, proved: the text compiled, a SUBR with a line whose words differ from the carve keeps its DO..OD
    (at most 8 rounds). Returns (text, loops changed, SUBR lines kept, SUBR lines changed)."""
    d = os.path.join(a.work, "loops")
    skip = set()
    for _round in range(8):
        new, n, heads = open_loops(text, skip)
        if n == 0:
            return text, 0, sorted(skip), []
        rl = whole_line_addresses(a, new, seg_lo, d)
        if rl is None:
            return text, 0, sorted(skip | set(heads)), []
        got = rl[1]
        lp = listing_line_pairs(os.path.join(d, "lines.lst"), os.path.join(d, "lines.o.map"))
        nl = new.split("\n")
        bad = set()
        for ln, x in lp:
            if got.get(x) != [kimg.get(x)]:
                k = min(ln - 1, len(nl) - 1)
                while k >= 0 and not nl[k].startswith("SUBR "):
                    k -= 1
                if k >= 0 and nl[k] in heads:
                    bad.add(nl[k])
        if rl[2] == 0 and not bad and all(got.get(x) == [kimg.get(x)] for _ln, x in lp):
            return new, n, sorted(skip), heads
        if not bad:
            return text, 0, sorted(skip | set(heads)), []
        skip |= bad
    return text, 0, sorted(skip), []


def macro_prologues_proved(a, text, seg_lo, kimg):
    """macro_prologues, proved: the text is compiled (whole_line_addresses, listing_line_pairs); every SUBR with a
    line whose words differ from the carve keeps npl-rev's prologue, and the rest is made again, until no word
    differs (at most 8 rounds a phase; after that no prologue is changed). A *)FILL in place of the pool pair also
    puts out any other literal still waiting there (SOUTB: GO FAR SPOP), so such a SUBR moves its words and is
    refused. Phase 2 (round 25, task 3): each SUBR refused in phase 1 is tried again with its GO FAR literals as pool
    words (pool_far_literals); one whose words still differ gets its phase-1 text back and keeps npl-rev's prologue.
    Returns (text, prologues written, SUBR lines refused, SUBR lines whose GO FAR went to pool words)."""
    d = os.path.join(a.work, "fentr")

    def phase(src, skip, conv=frozenset()):
        # returns (text, count, skip), or ("back", heads) when a SUBR of conv has words that differ, or None
        for _round in range(8):
            new, n = macro_prologues(src, skip)
            if n == 0:
                return None
            rl = whole_line_addresses(a, new, seg_lo, d)
            if rl is None:
                return None
            got = rl[1]
            lp = listing_line_pairs(os.path.join(d, "lines.lst"), os.path.join(d, "lines.o.map"))
            bad = {ln for ln, x in lp if got.get(x) != [kimg.get(x)]}
            nl = new.split("\n")
            if not bad:
                return new, n, skip
            before = len(skip)
            heads = set()
            for ln in bad:
                k = min(ln - 1, len(nl) - 1)
                while k >= 0 and not nl[k].startswith("SUBR "):
                    k -= 1
                if k >= 0:
                    heads.add(nl[k])
            if heads & conv:
                return "back", heads & conv
            skip |= heads
            if len(skip) == before:
                return None
        return None

    r1 = phase(text, set())
    if r1 is None:
        return text, 0, [], []
    new, n, skip1 = r1
    def converted(conv, lit=None, fixed=frozenset()):
        # phase 2/3: the SUBRs of conv through pool words; a converted SUBR (not in fixed) whose words still differ
        # goes back to its phase-1 text and stays refused. Returns (result of phase, conv) or None
        for _try in range(16):
            if not conv:
                return None
            r2 = phase(pool_far_literals(text, conv, lit), set(skip1 - conv), frozenset(conv - fixed))
            if r2 is None:
                return None
            if r2[0] == "back":
                conv = conv - r2[1]
                continue
            return r2, conv
        return None

    conv0 = {h for h in skip1 if pool_far_literals(text, {h}) != text}
    got2 = converted(conv0)
    if got2 is None:
        return new, n, sorted(skip1), []
    (new, n, skip2), conv = got2
    # phase 3 (round 26): the SUBRs still refused, with the numbers our npl put out as literals on their statements
    # (measured from the MAC text of the phase-2 compile, which is still in d) through pool words too
    lit = measured_number_literals(d, set(skip2))
    conv3 = {h for h in skip2 if pool_far_literals(text, conv | {h}, lit) != pool_far_literals(text, conv | {h})}
    if conv3:
        got3 = converted(conv | conv3, lit, frozenset(conv))
        if got3 is not None:
            (new, n, skip2), conv = got3
    return new, n, sorted(skip2), sorted(conv)


def measured_number_literals(d, heads):
    """{SUBR line: {statement without its label: [numbers]}} for the SUBRs of heads in the last compile in d
    (lines.npl, lines.mac, lines.map: one npl line per MAC line): each MAC line "OP (n" with n a number, of a
    statement that is no * line. The numbers our npl put out as literals (AND (377, LDT (147715, LDA (43334)."""
    try:
        npl = open(os.path.join(d, "lines.npl"), encoding="latin-1").read().split("\n")
        mac = open(os.path.join(d, "lines.mac"), encoding="latin-1").read().split("\n")
        mp = [int(x) for x in open(os.path.join(d, "lines.map"), encoding="latin-1").read().split()]
    except OSError:
        return {}
    owner, cur = [], None
    for ln in npl:
        if ln.startswith("SUBR "):
            cur = ln
        owner.append(cur)
        if ln == "RBUS":
            cur = None
    out = {}
    for k in range(min(len(mac), len(mp))):
        m = re.match(r"^[A-Z]+\s+(?:[A-Z,]+\s+)?\((-?[0-7]+)\s*$", mac[k].strip())
        if not m or not (1 <= mp[k] <= len(npl)):
            continue
        h = owner[mp[k] - 1]
        if h not in heads:
            continue
        ln = npl[mp[k] - 1]
        stmt = _code(re.sub(r"^\s*[A-Z0-9]+:(?!=)", "", ln))
        if stmt.startswith("*") or not stmt:
            continue
        out.setdefault(h, {}).setdefault(stmt, []).append(m.group(1))
    return out


# B45: the real MAC (FMAC-1408D) holds 3584 names: each definition not killed and each )MCDEF takes a place, and the
# 3585th prints TABLE FULL / LOCAL and ends the assembly (tests/mac/range TJ01..TJ06, TL01..TL05). A name declared
# outside every SUBR is never in a KILL list the NPL writes, so a large segment text fills the table (025-S3IRPIT at
# 146504). The real NPL passes a "*)KILL NAME..." line on to MAC as it is (tests/npl/probes NK01, NK02), and a killed
# name gives its place back. KILL_NAMES: names on one such line, as the KILL lists the NPL writes.
KILL_NAMES = 8
KILL_DECL_RE = re.compile(r"^(INTEGER|DOUBLE|TRIPLE|REAL|BYTE)\b((?:\s+(?:ARRAY|POINTER))*)\s+(.*)$")


def decl_names(code):
    """the names a declaration line outside a SUBR declares ("INTEGER A:=1,B=?", "INTEGER ARRAY D:=(0,0)"), or []"""
    m = KILL_DECL_RE.match(code)
    if not m:
        return []
    names, depth, part = [], 0, ""
    for ch in m.group(3) + ",":
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
        if ch == "," and depth == 0:
            nm = re.match(r"\s*([A-Z][A-Z0-9]*)", part)
            if nm:
                names.append(nm.group(1))
            part = ""
        else:
            part += ch
    return names


def kill_after_last_use(text, top=False):
    """Every name declared outside every SUBR is killed by a *)KILL line after the first RBUS at or after the last line
    that names it. The words do not change: the literals of the SUBR went out at its )FILL, before the KILL (NK01).
    A name with no RBUS after its last line stays, unless `top`: then every name whose last line is outside every SUBR
    is killed after the line where the eighth of such names has had its last use, eight to a line in the order they
    were declared, and fewer than eight at the end of the text stay; a name last named inside a SUBR still goes after
    that SUBR's RBUS (a data text with no SUBR, 102-S3SXMFI; 3,700 data lines between two SUBRs in 077-S3XROU fill
    the table before the next RBUS; the real NPL passes a *)KILL line between two
    declarations on, and the real MAC takes it with the same words, tests/npl/probes NK03). A name that is also a MAC
    permanent symbol (INTEGER DA:=124000 in the L07 resident, written ",DA=*") may be killed too: the real MAC keeps
    the permanent value after the )KILL (tests/mac/range PK01..PK05). Returns (text, names killed)."""
    ls = text.split("\n")
    inside, declared, last, rbus, outside = False, [], {}, [], set()
    for k, ln in enumerate(ls):
        code, _com = layout_split(ln)
        code = re.sub(r"'[^']*'|\"[^\"]*\"", " ", code or "")
        head = code.strip()
        if head.startswith("SUBR"):
            inside = True
        elif head == "RBUS":
            inside = False
            rbus.append(k)
        elif not inside:
            declared += decl_names(head)
        if not inside and head != "RBUS":
            outside.add(k)
        for n in re.findall(r"[A-Z][A-Z0-9]*", code):
            last[n] = k
    at, tail, order = {}, {}, {}
    for n in dict.fromkeys(declared):
        order[n] = len(order)
        j = bisect.bisect_left(rbus, last[n])
        if top and last[n] in outside:
            tail.setdefault(last[n], []).append(n)
        elif j < len(rbus):
            at.setdefault(rbus[j], []).append(n)
    pending = []
    for k in range(len(ls)):
        pending += tail.get(k, [])
        if len(pending) >= KILL_NAMES:
            pending.sort(key=order.get)
            while len(pending) >= KILL_NAMES:
                at.setdefault(k, []).extend(pending[:KILL_NAMES])
                pending = pending[KILL_NAMES:]
    out = []
    for k, ln in enumerate(ls):
        out.append(ln)
        names = at.get(k, [])
        for s in range(0, len(names), KILL_NAMES):
            out.append("*)KILL " + " ".join(names[s:s + KILL_NAMES]))
    return "\n".join(out), sum(len(v) for v in at.values())


def layout_text(text):
    """The text in the layout of the real sources (see LAYOUT_STMT above). Only blanks change, so the words do not."""
    out, depth, label = [], 0, None
    in_subr = False

    def put(ln):
        code, com = layout_split(ln)
        if com is not None and code:
            pad = code + " " * max(1, LAYOUT_COMMENT - len(code))
            ln = pad + com if len(pad + com) <= LAYOUT_MAX else code + " " + com
        out.append(ln)

    cont = False
    for ln0 in text.split("\n"):
        ln = ln0.strip()
        code, _com = layout_split(ln)
        # a SUBR list over lines (npl-rev subr_over_lines): @ICR, the SUBR line, its continuation lines and @CR; stay
        # as npl-rev wrote them, the layout of the real sources (RP-P2-MONCALLS.NPL 3162-3165)
        if cont or code in ("@ICR", "@CR;") or (code.startswith("SUBR") and code.endswith(",")):
            cont = code.endswith(",")
            if code.startswith("SUBR"):
                in_subr, depth = True, 0
            if label is not None:
                out.append(label)
                label = None
            out.append(ln0)
            continue
        if label is not None:
            ordinary = (in_subr and code and not LAYOUT_COL0.match(code)
                        and not re.match(r"^[A-Z0-9]+:$", code))
            if not ordinary:
                out.append(label)
                label = None
        if not in_subr or not code or code.startswith("%"):
            if code.startswith("SUBR"):
                in_subr, depth = True, 0
            put(ln if ln else ln0)
            continue
        if code.startswith("RBUS"):
            in_subr, depth = False, 0
            put(ln)
            continue
        if LAYOUT_COL0.match(code):
            put(ln)
            continue
        if re.match(r"^[A-Z0-9]+:$", code) and _com is None:
            label = code
            continue
        d = depth - 1 if re.match(r"^(FI|OD|ELSE|ELSIF)\b", code) else depth
        col = LAYOUT_STMT + LAYOUT_STEP * max(d, 0)
        if label is not None:
            lead = label + " " * max(1, col - len(label))
            label = None
        else:
            lead = " " * col
        cand = lead + ln
        if len(cand) > LAYOUT_MAX:
            # too long laid out (or already too long, a * line with its reason): the line as it was, its label alone
            # in front. A label joined to a line of 128 or more characters moved the cut at 127 and gave ERROR IN
            # ELEMENT in our npl (whole text, 45 places, measured 2026-12-21)
            if lead.strip():
                out.append(lead.strip())
            out.append(ln0)
        else:
            put(cand)
        for k in ([] if code.startswith("*") else re.findall(r"\"[^\"]*\"|'[^']*'|\b(?:THEN|DO|FI|OD)\b", code)):
            if k in ("THEN", "DO"):
                depth += 1
            elif k in ("FI", "OD"):
                depth = max(depth - 1, 0)
    if label is not None:
        out.append(label)
    return "\n".join(out)


def json_lines(lines, l2a):
    """Hand check E (round 22): every line of the text that writes words, with the first address its words take, in
    the form of the browser's lines ("addr" six octal digits). lines: the text's lines; l2a: whole_line_addresses'
    map (1-based line -> first address). A line with no entry in the map (SUBR, RBUS, a declaration of no word) is
    left out."""
    out = []
    for i, ln in enumerate(lines):
        x = l2a.get(i + 1)
        if x is not None:
            out.append({"line": i + 1, "addr": "%06o" % x, "text": ln})
    return out


def srcmap_pairs(path):
    """Every (npl line, address) pair of a mac -S source map (whole_line_addresses' lines.srcmap): mac writes one entry
    for every word a MAC line writes, mapped back to the npl line through npl --map."""
    out = []
    for ln in open(path, encoding="latin-1"):
        m = re.match(r".*:(\d+)\s*->\s*([0-7]+)\s*$", ln)
        if m:
            out.append((int(m.group(1)), int(m.group(2), 8)))
    return out


def listing_line_pairs(lst, omap):
    """Every (npl line, address) pair of a mac -L listing: each row's words belong to its MAC line, and that MAC line to
    the npl line the line map given to mac names (omap, one npl line per MAC line, 1 based). The rows after the first of
    a )FILL of more than six literals are listing_rows' extra rows, of the same MAC line. mac -S is not enough: for a
    )FILL line it maps only the first word (measured round 23: 327 words of 006-S3FS in no line of lines.srcmap)."""
    nl = [int(x) for x in open(omap, encoding="latin-1").read().split()]
    out = []
    for ml, ad, ws, _src in listing_rows(lst):
        if 1 <= ml <= len(nl):
            for k in range(len(ws)):
                out.append((nl[ml - 1], ad + k))
    return sorted(out)


def line_word_check(pairs, got, kimg, jl):
    """Hand check L (round 23): each text line's own words against the carve, not only the whole segment. pairs:
    srcmap_pairs of the whole text; got: the assembled words {address: [words]}; kimg: the carve; jl: json_lines.
    A mismatch is a word that differs from the carve at its address, a line whose words are not one run from its
    json address (or whose first word is not at it), a json line that writes no word in the map, or an address that
    two lines write. Returns {"lines", "words", "mismatches"} (each mismatch {"line", "addr", "why"})."""
    by_line = {}
    owner = {}
    bad = []
    for ln, x in pairs:
        by_line.setdefault(ln, []).append(x)
    for e in jl:
        ln = e["line"]
        xs = sorted(set(by_line.get(ln, [])))
        if not xs:
            bad.append({"line": ln, "addr": e["addr"], "why": "no word in the source map"})
            continue
        if "%06o" % xs[0] != e["addr"]:
            bad.append({"line": ln, "addr": "%06o" % xs[0], "why": "first address %06o, json %s" % (xs[0], e["addr"])})
        elif xs != list(range(xs[0], xs[0] + len(xs))):
            bad.append({"line": ln, "addr": "%06o" % xs[0], "why": "words not one run"})
        for x in xs:
            if x in owner:
                bad.append({"line": ln, "addr": "%06o" % x, "why": "address also written by line %d" % owner[x]})
                continue
            owner[x] = ln
            g = got.get(x)
            if g is None or len(g) != 1 or g[0] != kimg.get(x):
                bad.append({"line": ln, "addr": "%06o" % x, "why": "word: ours %s, carve %s" % (
                    "none" if g is None else " ".join("%06o" % v for v in g),
                    "none" if kimg.get(x) is None else "%06o" % kimg.get(x))})
    return {"lines": len(jl), "words": len(owner), "mismatches": bad}


def declare_walk_data(a, text, seg_lo, seg_hi, kimg, listed, made):
    """A word inside a routine written as a number ("*153122") becomes INTEGER Dn:=153122 where the browser's walk lists
    it as data (a pointer cell an I instruction reads through, a variable read or written). Measured on the real
    NPL-1896D (tests/npl/probes DW01-DW03): INTEGER W1:=153122 between statements of a SUBR writes W1=* and the word
    in place, also after EXIT, 0 errors. A word the walk did not reach, or reached as code, stays a number: whether it
    is code or data is not known. Kept only when the whole text still gives every word of the segment and npl reports
    no error; else the text is returned as it was. Returns (text, words declared)."""
    d = os.path.join(a.work, "walkdata")
    r = whole_line_addresses(a, text.rstrip("\n"), seg_lo, d)
    if r is None:
        return text, 0
    l2a, _got, _e = r
    lines = text.split("\n")
    n = 0
    for i, ln in enumerate(lines):
        m = re.match(r"^\*([0-7]+)$", ln)
        x = l2a.get(i + 1)
        if not m or x is None or kimg.get(x) != int(m.group(1), 8):
            continue
        if (listed.get(x) or {}).get("kind") != "data":
            continue
        lines[i] = "INTEGER %s:=%s" % (made(), m.group(1))
        n += 1
    if n == 0:
        return text, 0
    new = "\n".join(lines)
    r2 = whole_line_addresses(a, new.rstrip("\n"), seg_lo, d)
    if r2 is None or r2[2] != 0:
        return text, 0
    got = r2[1]
    for x in range(seg_lo, seg_hi + 1):
        g = got.get(x)
        if g is None or len(g) != 1 or g[0] != kimg.get(x):
            return text, 0
    return new, n


# A P-relative instruction to a word of an EARLIER piece that is declared outside every SUBR: NPL writes it direct when
# the SUBR declares a local alias of that name (measured 2026-12-21 on the real NPL-1896D, probes RM01 RM05 RN03 in
# the 006-S3FS measurement folder, probes-round12; the real MAC assembles them with 0 diagnostics). "INTEGER L=G"
# writes "L=G" in front of the SUBR, "A:=L" is "LDA L", and RBUS writes ")KILL L". A name declared outside every SUBR
# without an alias is reached only through a literal ("LDA I (G", RL01 RL02 RL04). Only the statements seen in those
# probes are used: opcode (with I or not) -> the statement, %s the alias name.
ALIAS_INTEGER = {"LDA": "A:=%s", "STA": "A=:%s", "STZ": "0=:%s", "MIN": "MIN %s"}
ALIAS_POINTER = {"LDA": "A:=%s", "STA": "A=:%s", "STZ": "0=:%s", "STT": "T=:%s", "LDX": "X:=%s", "ADD": "A+%s",
                 "AND": "A/\\%s", "MPY": "A*%s", "JPL": "CALL %s"}
DECL_RE = re.compile(r"^INTEGER (ARRAY )?([A-Z0-9]+):=\(?([0-7,-]+)\)?$")


def alias_statement(line):
    """(statement with %s for the alias, pointer?, distance back) of a "*OP *-d" or "*OP I *-d" line whose form a
    probe measured, else None"""
    m = re.match(r"^\*([A-Z]+)( I)? \*-([0-7]+)\s*(%.*)?$", line)
    if not m:
        return None
    table = ALIAS_POINTER if m.group(2) else ALIAS_INTEGER
    st = table.get(m.group(1))
    if st is None:
        return None
    return st, bool(m.group(2)), int(m.group(3), 8)


POINTER_NUM_RE = re.compile(r"^INTEGER POINTER ([A-Z0-9]+):=(-?[0-7]+)$")


def name_data_pointers(lines, l2a):
    """Round 23, I: "INTEGER POINTER Ln:=number" inside a SUBR whose number (octal, 16 bits) is the first word of a
    declaration outside every SUBR (DECL_RE, earlier or later in the text) is written "INTEGER POINTER Ln:=NAME".
    Measured on the real NPL-1896D (probes-round23 FP02): INTEGER POINTER L2:=FCCLD with INTEGER ARRAY FCCLD:=(1,2)
    after RBUS gives 0 errors and the word FCCLD, the same word. (FP01: INTEGER FCCLD=? in front is DOUBLE DEF;
    FP03: INTEGER ARRAY FCCLD=? in front is accepted; neither is needed.) lines: the text's lines; l2a: 1-based line
    -> first address (whole_line_addresses). Returns (lines, pointers named)."""
    starts, depth = {}, 0
    for i, ln in enumerate(lines):
        if ln.startswith("SUBR "):
            depth = 1
        elif ln == "RBUS":
            depth = 0
        elif depth == 0:
            m = DECL_RE.match(ln)
            if m and l2a.get(i + 1) is not None:
                starts.setdefault(l2a[i + 1], m.group(2))
    out, n, depth = [], 0, 0
    for ln in lines:
        if ln.startswith("SUBR "):
            depth = 1
        elif ln == "RBUS":
            depth = 0
        m = POINTER_NUM_RE.match(ln) if depth else None
        if m:
            v = int(m.group(2), 8) & 0o177777
            if v in starts:
                ln = "INTEGER POINTER %s:=%s" % (m.group(1), starts[v])
                n += 1
        out.append(ln)
    return out, n


def name_data_pointers_text(a, text, seg_lo, seg_hi, kimg):
    """name_data_pointers on the whole text, kept only when the whole text still gives every word of the segment and
    npl reports no error; else the text as it was. Returns (text, pointers named)."""
    d = os.path.join(a.work, "datapointers")
    r = whole_line_addresses(a, text.rstrip("\n"), seg_lo, d)
    if r is None:
        return text, 0
    old = text.split("\n")
    lines, n = name_data_pointers(old, r[0])
    # A name our npl kills at the RBUS of a SUBR that uses it (GNAMT, GDNMT, GVERS, INPER in 006-S3FS, measured round
    # 23; the real NPL-1896D keeps the name in FP04 and FP05, so the fault is our npl's) assembles to 000000 in every
    # later use: each pointer whose word then differs goes back to its number, with every other pointer of that name
    # (up to four tries)
    for _try in range(4):
        if n == 0:
            return text, 0
        new = "\n".join(lines)
        r2 = whole_line_addresses(a, new.rstrip("\n"), seg_lo, d)
        if r2 is None or r2[2] != 0:
            return text, 0
        bad = set()
        for x in range(seg_lo, seg_hi + 1):
            g = r2[1].get(x)
            if g is None or len(g) != 1 or g[0] != kimg.get(x):
                bad.add(x)
        if not bad:
            return new, n
        names = set()
        for ln_no, x in r2[0].items():
            m = re.match(r"^INTEGER POINTER [A-Z0-9]+:=([A-Z][A-Z0-9]*)$", lines[ln_no - 1])
            if x in bad and m and lines[ln_no - 1] != old[ln_no - 1]:
                names.add(m.group(1))
        if not names:
            return text, 0
        for i, ln in enumerate(lines):
            m = re.match(r"^INTEGER POINTER [A-Z0-9]+:=([A-Z][A-Z0-9]*)$", ln)
            if m and m.group(1) in names and ln != old[i]:
                lines[i] = old[i]
                n -= 1
    return text, 0


def alias_earlier_words(a, text, seg_lo, seg_hi, kimg, made):
    """Every "*OP *-d" line inside a SUBR whose target is a word of a declaration outside every SUBR (earlier in the
    text) becomes a statement through a local alias (ALIAS_INTEGER, ALIAS_POINTER): the declaration is split so the
    target word starts one of its own, and the SUBR gets "INTEGER L=NAME" or "INTEGER POINTER L=NAME" after its SUBR
    line. Kept only when the whole text still gives every word of the segment and npl reports no error; else the text
    is returned as it was. Returns (text, lines made statements)."""
    d = os.path.join(a.work, "alias")
    r = whole_line_addresses(a, text.rstrip("\n"), seg_lo, d)
    if r is None:
        return text, 0
    l2a = r[0]
    lines = text.split("\n")
    subr_of, cur = [None] * len(lines), None
    for i, ln in enumerate(lines):
        if ln.startswith("SUBR "):
            cur = i
        subr_of[i] = cur
        if ln == "RBUS":
            cur = None
    # the outside declarations by first address: (address, line index, name, words)
    decls = []
    for i, ln in enumerate(lines):
        m = DECL_RE.match(ln)
        if m and subr_of[i] is None and l2a.get(i + 1) is not None:
            decls.append((l2a[i + 1], i, m.group(2), [int(v, 8) & 0xFFFF for v in m.group(3).split(",")]))
    decls.sort()
    starts = [x[0] for x in decls]
    splits = {}          # declaration line -> {word index: name}
    uses = []            # (line, SUBR line, statement, pointer?, decl line, word index)
    for i, ln in enumerate(lines):
        if subr_of[i] is None or not ln.startswith("*"):
            continue
        st = alias_statement(ln)
        x = l2a.get(i + 1)
        if st is None or x is None:
            continue
        t = x - st[2]
        k = bisect.bisect_right(starts, t) - 1
        if k < 0:
            continue
        ad, j, nm, ws = decls[k]
        if not ad <= t < ad + len(ws) or j > i:
            continue
        idx = t - ad
        sp = splits.setdefault(j, {0: nm})
        if idx not in sp:
            sp[idx] = made()
        uses.append((i, subr_of[i], st[0], st[1], j, idx))
    if not uses:
        return text, 0
    new = list(lines)
    adds = {}
    for i, s, stmt, ptr, j, idx in uses:
        al = made()
        new[i] = stmt % al
        adds.setdefault(s, []).append("INTEGER %s%s=%s" % ("POINTER " if ptr else "", al, splits[j][idx]))
    for j, sp in splits.items():
        ws = decls[[x[1] for x in decls].index(j)][3]
        cuts = sorted(sp)
        out = []
        for n, c in enumerate(cuts):
            part = ws[c:cuts[n + 1] if n + 1 < len(cuts) else len(ws)]
            out += data_lines(sp[c], part, made)
        new[j] = "\n".join(out)
    for s, al in adds.items():
        # after the SUBR's whole list (a list over lines ends at its @CR; line, subr_list_end)
        e = subr_list_end(lines, s)
        new[e] = new[e] + "\n" + "\n".join(al)
    res = "\n".join(new)
    r2 = whole_line_addresses(a, res.rstrip("\n"), seg_lo, d)
    if r2 is None or r2[2] != 0:
        return text, 0
    got = r2[1]
    for x in range(seg_lo, seg_hi + 1):
        g = got.get(x)
        if g is None or len(g) != 1 or g[0] != kimg.get(x):
            return text, 0
    return res, len(uses)


# An indirect literal "OP I (n" inside a SUBR whose n is a word of a LATER declaration outside every SUBR: NPL writes it
# with the name of that word when the name is predeclared "INTEGER G=?" outside every SUBR in front of it (measured
# 2026-12-21 on the real NPL-1896D: RL07 in probes-round15, A=:G / A*G / A-G give STA I (G, MPY I (G, SUB I (G; RL04 in
# probes-round12, A:=G / MIN G give LDA I (G, MIN I (G). An ARRAY name stands for no word (A:=GA is ILL. ELEM, RL01), so
# the declaration is cut before AND after the word: it becomes a one-word INTEGER G:=v. Only the statements seen in
# those probes are used.
FORWARD_LITERAL = {"LDA": "A:=%s", "STA": "A=:%s", "MIN": "MIN %s", "MPY": "A*%s", "SUB": "A-%s"}


def forward_literal_words(a, text, seg_lo, seg_hi, kimg, made):
    """Every "*OP I (n" line inside a SUBR (OP in FORWARD_LITERAL) whose n is a word of a declaration outside every
    SUBR later in the text becomes the statement with that word's name: the declaration is cut so the word is one
    INTEGER of its own, and "INTEGER NAME=?" is written in front of the first SUBR that uses it. Kept only when the
    whole text still gives every word of the segment and npl reports no error; else the text is returned as it was.
    Returns (text, lines made statements)."""
    d = os.path.join(a.work, "forward-literal")
    r = whole_line_addresses(a, text.rstrip("\n"), seg_lo, d)
    if r is None:
        return text, 0
    l2a = r[0]
    lines = text.split("\n")
    subr_of, cur = [None] * len(lines), None
    for i, ln in enumerate(lines):
        if ln.startswith("SUBR "):
            cur = i
        subr_of[i] = cur
        if ln == "RBUS":
            cur = None
    decls = []
    for i, ln in enumerate(lines):
        m = DECL_RE.match(ln)
        if m and subr_of[i] is None and l2a.get(i + 1) is not None:
            decls.append((l2a[i + 1], i, m.group(2), [int(v, 8) & 0xFFFF for v in m.group(3).split(",")]))
    decls.sort()
    starts = [x[0] for x in decls]
    splits = {}          # declaration line -> {word index: name}
    uses = []            # (line, SUBR line, statement, decl line, word index)
    for i, ln in enumerate(lines):
        if subr_of[i] is None:
            continue
        m = re.match(r"^\*([A-Z]+) I \(([0-7]+)\s*(%.*)?$", ln)
        if not m or m.group(1) not in FORWARD_LITERAL:
            continue
        t = int(m.group(2), 8)
        k = bisect.bisect_right(starts, t) - 1
        if k < 0:
            continue
        ad, j, nm, ws = decls[k]
        if not ad <= t < ad + len(ws) or j < i:
            continue
        idx = t - ad
        sp = splits.setdefault(j, {0: nm})
        if idx not in sp:
            sp[idx] = made()
        uses.append((i, subr_of[i], FORWARD_LITERAL[m.group(1)], j, idx))
    if not uses:
        return text, 0
    # the cut after each used word (a one-word INTEGER), made after the names of the used words
    for j, sp in splits.items():
        ws = decls[[x[1] for x in decls].index(j)][3]
        for idx in sorted({u[4] for u in uses if u[3] == j}):
            if idx + 1 < len(ws) and idx + 1 not in sp:
                sp[idx + 1] = made()
    new = list(lines)
    pre = {}             # SUBR line -> names predeclared in front of it
    done = set()
    for i, s, stmt, j, idx in uses:
        nm = splits[j][idx]
        new[i] = stmt % nm
        if nm not in done:
            done.add(nm)
            pre.setdefault(s, []).append("INTEGER %s=?" % nm)
    for j, sp in splits.items():
        ws = decls[[x[1] for x in decls].index(j)][3]
        cuts = sorted(sp)
        out = []
        for n, c in enumerate(cuts):
            part = ws[c:cuts[n + 1] if n + 1 < len(cuts) else len(ws)]
            out += data_lines(sp[c], part, made)
        new[j] = "\n".join(out)
    for s, ps in pre.items():
        # in front of the SUBR's @ICR line, if it has one (subr_list_head)
        h = subr_list_head(lines, s)
        new[h] = "\n".join(ps) + "\n" + new[h]
    res = "\n".join(new)
    r2 = whole_line_addresses(a, res.rstrip("\n"), seg_lo, d)
    if r2 is None or r2[2] != 0:
        return text, 0
    got = r2[1]
    for x in range(seg_lo, seg_hi + 1):
        g = got.get(x)
        if g is None or len(g) != 1 or g[0] != kimg.get(x):
            return text, 0
    return res, len(uses)


def post_targets(p, kimg, res, lines, piece_hi):
    """The last word after a proved routine's span, inside its own piece (up to piece_hi), that a P-relative operand of
    one of the routine's code lines reads, writes or jumps to; None when there is none. A target in another piece is
    another SUBR's word and is not counted (round 5: such a word has no NPL name in this SUBR)."""
    slo, shi = int(res["span_first"], 8), int(res["span_last"], 8)
    best = None
    for ln in lines:
        x = int(ln["addr"], 8)
        if ln.get("kind") != "code" or not slo <= x <= shi:
            continue
        w = kimg.get(x)
        if w is None:
            continue
        info = decode(p, w)[1]
        if not info:
            continue
        t = x + info[1]
        if shi < t <= piece_hi and (best is None or t > best):
            best = t
    return best


LISTED_RANK = {"code": 2, "data": 1}

# --walk: a word the browser lists as code that our walk reads as data and reaches as code only by assuming that a
# called routine returns (class "both if calls return"), or never reaches as code (class "data"), is data in the
# routine's lines. The browser goes on at P+1 after every call; the code after CALL RET (resident 010341, which sets
# level 20's P with IRW 20 DP and never returns to L) is the routine's literal pool: 006-S3FS 026557-026571 after
# JPL I (RET at 026556, read by LDA/LDT/STZ/JPL I of 026446; the real sources end a routine with CALL RET then RBUS,
# RP-P2-PIOC 114056, 25-PIT3-PIT0-CODE 131504). The same for the text after CALL OUTRC, which the walk reads as data
# (segment-walk.py text_end until round 33 of the 006-S3FS README, which took it out: it rested on the framed return; WHEFI 125231-125243), also where the word was
# "not listed" (only inline text there: every walk data word as data broke the pools of 3,015 * lines, measured).
# A routine whose proof fails with these lines falls back to listed0.
WALK_DATA_OVER_CODE = ("data", "both if calls return")


def apply_walk(listed, listed_walk, walk_cls, walk_text, code_cls, seg_lo, seg_hi, proved=None):
    """the walk's classes into the routine lines (listed) and the data lines (listed_walk), in place: a walk code word
    is code; a word listed code that the walk classes WALK_DATA_OVER_CODE, or a "not listed" word of inline text
    (walk_text), is data; a walk data word not listed code or data is data in listed_walk"""
    for x, c in walk_cls.items():
        if not seg_lo <= x <= seg_hi:
            continue
        if c in code_cls and (proved is None or x in proved) and (listed.get(x) or {}).get("kind") != "code":
            old = listed.get(x) or {"addr": "%06o" % x, "label": ""}
            listed[x] = dict(old, kind="code")
        elif (c in WALK_DATA_OVER_CODE and (listed.get(x) or {}).get("kind") == "code") or (
                x in walk_text and (listed.get(x) or {}).get("kind") == "not listed"):
            listed[x] = dict(listed[x], kind="data")
        if c == "data" and (listed_walk.get(x) or {}).get("kind") not in ("code", "data"):
            old = listed_walk.get(x) or {"addr": "%06o" % x, "label": ""}
            listed_walk[x] = dict(old, kind="data")

def merge_listed(rs):
    """address -> one browser line, from every routine that lists the word. A routine whose walk reached the word as
    code wins; else one whose walk read it as data; else the first that lists it. A label from any of them is kept.
    Before, only code won and the first routine decided otherwise: 006-S3FS 075634, 075641, 076770 and 100125 are
    listed "not reached" by the first routine and "data" by another (075133, 075115, 075555, 076651, 100116), so
    declare_walk_data left them numbers (4 of the 106 data words, round 5)."""
    listed = {}
    for r in rs:
        for ln in r["lines"]:
            x = int(ln["addr"], 8)
            old = listed.get(x)
            if old is None or LISTED_RANK.get(ln["kind"], 0) > LISTED_RANK.get(old["kind"], 0):
                if old is not None and old.get("label") and not ln.get("label"):
                    ln = dict(ln, label=old["label"])
                listed[x] = ln
            elif ln.get("label") and not old.get("label"):
                listed[x] = dict(old, label=ln["label"])
    return listed


def made_name(n):
    """the n-th made-up declaration name (n from 1): D0001..D7777, then E0000..E7777, F0000.. and so on. Our npl compares
    a name on its first five characters, so a sixth digit (D10000) would name D1000 again (003-S3CP, 140 DOUBLE DEF).
    The letters stop before L and R, which start the made-up labels (L%o) and routine names (R%d, RV%o)."""
    letters = "DEFGHIJK"
    k = n >> 12
    if k >= len(letters):
        raise ValueError("made_name: more than %d made-up names" % (len(letters) << 12))
    return "%s%04o" % (letters[k], n & 0o7777)


def whole_segment(a, p, kb):
    seg = a.segment
    imgs = km.load_images(a.carve)
    kimg = imgs.get(seg)
    if kimg is None:
        print("segment %s: no image" % seg, file=sys.stderr)
        return 1
    seg_lo, seg_hi = kimg.base, kimg.base + len(kimg.words) - 1
    why = segment_does_not_fit(seg_lo, len(kimg.words))
    if why:
        print("segment %s: %s" % (seg, why), file=sys.stderr)
        return 1
    content_end = segment_content_end(seg_lo, kimg.words)
    vnames = value_names(kb)
    syms = {}
    for v, ns in vnames.items():
        for nm in ns:
            syms.setdefault(nm, set()).add(v)
    segsym = read_symbols(a.symbols)
    segsym, two_places = drop_names_with_two_addresses(segsym)
    # round 37 of the 006-S3FS README: only proved starts, and only the proved walk's words as code. proved: the code
    # words of segment-walk.py's proved walk (proved_code: no pointer cell's carved value, no EXR value, entries a list
    # names); without --walk nothing is proved code but a taken start itself
    # sym1: only to say why a start is not taken (round 38: a SYMBOL-1-LIST name alone proves no start)
    sym1 = {int(s["addr"], 8) for s in kb["symbols"] if any(n.get("file") == "SYMBOL-1-LIST" for n in s["names"])}
    tables, tables_refused = entry_table_starts(imgs, kb, seg)
    proved = set()
    if getattr(a, "walk", None):
        pc = json.load(open(a.walk)).get("proved_code")
        if pc is None:
            print("--walk %s has no proved_code: make it again with segment-walk.py" % a.walk, file=sys.stderr)
            return 1
        proved = {int(x, 8) for x in pc}
    rs, not_taken, start_proofs = [], {}, {}
    # the browser routines of every segment whose carved words and base equal this one's (equal_word_segments; 017
    # and 026 have the same words at 032000, the browser files its routines under 026 only), each still taken only
    # through start_proof. Taken as routines of this segment
    same = equal_word_segments(a.carve, imgs, seg)
    for r in kb["routines"]:
        if r.get("segment") not in same or not r.get("lines"):
            continue
        if r.get("segment") != seg:
            r = dict(r, segment=seg)
        why = start_proof(int(r["start"], 8), segsym, tables, proved)
        if why:
            rs.append(r)
            start_proofs["%06o" % int(r["start"], 8)] = why
        else:
            not_taken[int(r["start"], 8)] = r.get("page_table_source") or "browser routine"
    by_start = {int(r["start"], 8): r for r in rs}
    listed = {}
    for r in rs:
        for ln in r["lines"]:
            x = int(ln["addr"], 8)
            old = listed.get(x)
            if old is None or (ln["kind"] == "code" and old["kind"] != "code"):
                listed[x] = ln
            elif ln.get("label") and not old.get("label"):
                listed[x] = dict(old, label=ln["label"])
    # for declare_walk_data only (merge_listed): the routines' own lines stay as above. Used for the routine texts too,
    # the data-wins rule turned local variables of other routines into pool literals (BLDN's L1-L10, 3 more * lines,
    # measured 2026-12-21)
    listed_walk = merge_listed(rs)
    # browser code the proved walk does not reach is data in the routine lines (keep_proved_code)
    browser_lines = {x: ln.get("kind") for x, ln in listed.items()}
    demoted = keep_proved_code(listed, proved, set(by_start))
    pieces =segment_map(seg_lo, seg_hi, content_end, set(by_start), set(listed), set(segsym))
    # data pieces with a symbol-list name that look like routines (code_candidate) are tried as routines: the browser's
    # walk did not reach them. Their lines: the entry as code, every other word "not listed" (flow decides)
    start_ops = set()
    for x in by_start:
        w = kimg.get(x)
        if w is not None and decode(p, w)[0]:
            start_ops.add(decode(p, w)[0].split()[0])
    push_values = set()
    for x in by_start:
        ws0 = [kimg.get(y) for y in range(x, x + 256)]
        v = stdi_pool_value(ws0, x)
        if v is not None:
            push_values.add(v)
    tried = set()
    walk_first, by_walk = {}, set()
    if getattr(a, "walk", None):
        walk_first = {int(k, 8): v for k, v in json.load(open(a.walk))["class"].items()}
    for k, (lo, hi, kind) in enumerate(pieces):
        if kind == "routine" or lo not in segsym:
            continue
        nm = piece_name(segsym[lo], set())
        ws = [kimg.get(x) for x in range(lo, hi + 1)]
        by_cc = nm and code_candidate(p, ws, lo, start_ops, push_values)
        if not by_cc and nm and walk_entry_candidate(walk_first, lo, proved):
            by_walk.add(lo)
        if by_cc or lo in by_walk:
            by_start[lo] = {"start": "%06o" % lo, "names": [{"name": nm}], "segment": seg, "decoded": True,
                            "lines": []}
            for x in range(lo, hi + 1):
                listed.setdefault(x, {"addr": "%06o" % x, "kind": "code" if x == lo else "not listed", "label": ""})
            pieces[k] = (lo, hi, "routine")
            tried.add(lo)
    # our own walk (tools/npl/segment-walk.py, --walk): a word it reaches as code is code in the routine's lines; a
    # word it reads or writes as data is data for declare_walk_data. The routine lines keep their data words as the
    # browser has them (a data kind there changes how words_to_mac reads pools and locals, see listed_walk above).
    # listed0: the lines without the walk, used again for a routine whose proof fails with the walk's code
    listed0 = dict(listed)
    walk_cls = {}
    if getattr(a, "walk", None):
        wdoc = json.load(open(a.walk))
        walk_cls = {int(k, 8): v for k, v in wdoc["class"].items()}
        walk_text = {int(k, 8) for k, v in wdoc.get("data_reason", {}).items() if v.startswith("inline text")}
        apply_walk(listed, listed_walk, walk_cls, walk_text, set(a.walk_code.split(",")), seg_lo, seg_hi, proved)
    # the browser's spans that the map cuts (the browser listed words past the next piece's start)
    cut = []
    for r in rs:
        st = int(r["start"], 8)
        pc = next(pc for pc in pieces if pc[0] <= st <= pc[1])
        out_of = [int(ln["addr"], 8) for ln in r["lines"] if not pc[0] <= int(ln["addr"], 8) <= pc[1]]
        if out_of:
            cut.append({"start": r["start"], "names": [n["name"] for n in r.get("names", [])],
                        "piece": "%06o-%06o" % (pc[0], pc[1]), "words_listed_outside": len(out_of)})
    joins, join_refused = [], []
    if getattr(a, "join_forward", False):
        # again until no join is added: a joined piece can reach further pieces with the code of its later parts
        while True:
            pieces, more = join_forward_pieces(a, p, kimg, seg, pieces, by_start, listed, segsym, vnames, syms)
            joins += more
            join_refused = getattr(join_forward_pieces, "refused", [])
            if not more:
                break
    all_names = set(syms)
    counter = [0]

    def made():
        while True:
            counter[0] += 1
            nm = made_name(counter[0])
            if nm not in all_names:
                return nm

    used = set()

    many_names = {n for ns in segsym.values() if len(ns) > 1 for n in ns}
    name_counts = source_use_counts(a.sources, many_names) if getattr(a, "sources", None) else None

    def one_name(x):
        return piece_name(segsym.get(x, []), used, name_counts)

    rnames_seg = {}
    for x in kb["routines"]:
        sg = x.get("segment") or ""
        nms = [n["name"] for n in x.get("names", [])]
        if (sg in same or sg.startswith("resident")) and len(nms) == 1 and NAME_RE.match(nms[0]):
            rnames_seg.setdefault(int(x["start"], 8), nms[0])
    # the names of every piece first (SUBR names of a routine, the name of a data piece), so that each routine is
    # proved without the names the whole text defines only after it (words_to_mac forbid): in its own proof such a name
    # is defined in front by an outside line, in the whole text it is a forward use and assembles to other words
    made_r = [0]
    piece_names = []
    # address -> SUBR name of every routine entry of the whole text (words_to_mac text_entries, LQ06 LQ07)
    entry_at = {}
    for lo, hi, kind in pieces:
        if kind == "routine":
            r = by_start[lo]
            own = [n["name"] for n in r.get("names", []) if NAME_RE.match(n["name"]) and n["name"] not in used]
            entries = own[:1]
            # the other symbol-list labels inside the piece are SUBR names too: npl kills a label at RBUS (measured),
            # so another routine reaches it only as a SUBR name
            for x, nm in inner_entry_names(lo, hi, listed, segsym, used, entries):
                entries.append(nm)
                entry_at.setdefault(x, nm)
            made_up = None
            if not entries:
                made_r[0] += 1
                entries = ["RV%o" % made_r[0]]
                made_up = entries[0]
            entry_at.setdefault(lo, entries[0])
            used.update(entries)
            piece_names.append((entries, made_up))
        else:
            nm = one_name(lo)
            from_list = nm is not None
            if nm is None:
                nm = made()
            used.add(nm)
            piece_names.append(([nm], "symbol list" if from_list else "made"))
    # a value outside the segment with two or more names in the symbol lists (SPUSH 003752 is EMCOM and SPUSH): the
    # name the real sources write as a call or far jump to it (source_call_counts), when one name has more such uses
    # than every other; a tie stays the number. CALL NAME with an outside *NAME=v is the measured form (LQ01)
    if getattr(a, "sources", None):
        many = {v: ns for v, ns in vnames.items() if len(ns) > 1 and not seg_lo <= v <= seg_hi}
        counts = source_call_counts(a.sources, {n for ns in many.values() for n in ns})
        inseg = syms_in_segment(syms, seg_lo, seg_hi)
        for v, ns in many.items():
            pick = pick_by_count(ns, counts)
            if pick and pick not in used and pick not in inseg:
                entry_at.setdefault(v, pick)
    # names defined at piece k or later
    after = [set() for _ in range(len(pieces) + 1)]
    for k in range(len(pieces) - 1, -1, -1):
        after[k] = after[k + 1] | set(piece_names[k][0])
    blocks, results, kills = [], [], []
    defined = {}
    # names the whole text declares as data (data pieces, and routines written as their words): another routine may
    # not reach them as a routine. RV11 (051552) proved alone with "*RBLOC=35531" in front and CALL RBLOC; in the whole
    # text RBLOC (035531) failed and is INTEGER ARRAY RBLOC, so npl gave "ERROR IN JUMP" and dropped a word (measured
    # 2026-12-21)
    as_data = {piece_names[k][0][0] for k in range(len(pieces)) if pieces[k][2] != "routine"}
    piece_lo = {lo for lo, _hi, kind in pieces if kind == "routine"}
    for k, (lo, hi, kind) in enumerate(pieces):
        words = [kimg.get(x) for x in range(lo, hi + 1)]
        e = {"first": "%06o" % lo, "last": "%06o" % hi, "words": hi - lo + 1, "kind": kind}
        if kind == "routine":
            r = by_start[lo]
            entries, made_up = piece_names[k]
            if made_up:
                e["name_made_up"] = made_up
            # an inner name that labels no line of the routine's text is no SUBR name: the word it names became a
            # word our npl writes (a pool word after EXIT, a word of an INTEGER ARRAY), so the name would be in the
            # SUBR list with no label and every literal naming it would assemble to 0, with no npl error (L07
            # resident: RTREF 004007, LAMIH 004376, SYLDT 004377, 7 words, 2026-12-23). The routine is proved again
            # without it, and the other routines write its address as they write any address with no label
            no_label = []
            while True:
                lines = [segment_label(listed[x], segsym) for x in range(lo, hi + 1) if x in listed]
                r2 = {"start": r["start"], "names": r.get("names", []), "segment": seg, "decoded": True, "lines": lines}
                res = do_routine(a, p, r2, kimg, vnames, os.path.join(a.work, "w"), rnames_seg, syms, None,
                                 globals_ok=False, entries=entries, forbid=after[k + 1] | as_data,
                                 text_entries={x: n for x, n in entry_at.items() if n not in as_data},
                                 pointer_entries={x: n for x, n in entry_at.items() if n not in as_data and (x in piece_lo or not seg_lo <= x <= seg_hi)}, reach_only_code=True)
                walk_here = sum(1 for x in range(lo, hi + 1) if x in listed and listed[x] is not listed0.get(x))
                if walk_here and "npl" not in res:
                    # the walk's code words do not give a proved routine: the routine as it was, and the reason kept
                    e["walk_not_used"] = res.get("reason")
                    lines = [segment_label(listed0[x], segsym) for x in range(lo, hi + 1) if x in listed0]
                    r2 = dict(r2, lines=lines)
                    res = do_routine(a, p, r2, kimg, vnames, os.path.join(a.work, "w"), rnames_seg, syms, None,
                                     globals_ok=False, entries=entries, forbid=after[k + 1] | as_data,
                                 text_entries={x: n for x, n in entry_at.items() if n not in as_data},
                                 pointer_entries={x: n for x, n in entry_at.items() if n not in as_data and (x in piece_lo or not seg_lo <= x <= seg_hi)}, reach_only_code=True)
                elif walk_here:
                    e["walk_code_words"] = walk_here
                if "npl" in res:
                    # the routine's own words after its span, up to the last one a P-relative operand of the routine reads
                    # or jumps to (the pool and local words the browser did not list: UNLQ's LDA *+35, SUB I *+34, JMP I
                    # *+23 read 026103-026105, which were INTEGER ARRAY D0020 after RBUS, so each read was a * line). Taken
                    # into the routine's lines (kind data where our walk reads them as data, else not listed: the flow
                    # decides), so that words_to_mac names them inside the SUBR; kept only when the routine is still proved
                    ext = post_targets(p, kimg, res, lines, hi)
                    if ext:
                        shi = int(res["span_last"], 8)
                        more = [{"addr": "%06o" % x, "label": "",
                                 "kind": "data" if walk_cls.get(x) in ("data", "both") else "not listed"}
                                for x in range(shi + 1, ext + 1) if x not in listed]
                        res2 = do_routine(a, p, dict(r2, lines=lines + more), kimg, vnames, os.path.join(a.work, "w"),
                                          rnames_seg, syms, None, globals_ok=False, entries=entries,
                                          forbid=after[k + 1] | as_data,
                                          text_entries={x: n for x, n in entry_at.items() if n not in as_data},
                                 pointer_entries={x: n for x, n in entry_at.items() if n not in as_data and (x in piece_lo or not seg_lo <= x <= seg_hi)}, reach_only_code=True)
                        # kept only with fewer * lines: words after the span that nothing reads stay numbers inside the
                        # SUBR (* lines), where outside it they were a declaration (RV12 051644: 125 words, 122 more *
                        # lines, measured 2026-12-21)
                        if "npl" in res2 and res2["star_lines"] < res["star_lines"]:
                            res = res2
                            e["words_after_span_taken"] = ext - shi
                        else:
                            e["words_after_span_not_taken"] = res2.get("reason") or "%d * lines, %d before" % (
                                res2.get("star_lines", 0), res.get("star_lines", 0))
                gone = unlabelled_entries(res["npl"], entries[1:]) if "npl" in res else []
                if not gone:
                    break
                no_label += gone
                entries = [n for n in entries if n not in gone]
                piece_names[k] = (entries, made_up)
                for x in [x for x, n in entry_at.items() if n in gone]:
                    del entry_at[x]
                for key in ("walk_not_used", "walk_code_words", "words_after_span_taken",
                            "words_after_span_not_taken"):
                    e.pop(key, None)
            if no_label:
                e["entries_without_label"] = no_label
            e["names"] = entries
            if lo in tried:
                e["found_by"] = ("walk_entry_candidate (no browser routine; the walk reaches the first word as code)"
                                 if lo in by_walk else "code_candidate (no browser routine)")
            if "npl" in res:
                outs, body = split_routine_text(res["npl"])
                slo, shi = int(res["span_first"], 8), int(res["span_last"], 8)
                pre = list(range(lo, slo))
                post = list(range(shi + 1, hi + 1))
                blk = []
                if pre:
                    blk += data_lines(made(), [kimg.get(x) for x in pre], made)
                blk += body
                if post:
                    blk += data_lines(made(), [kimg.get(x) for x in post], made)
                defined[entries[0]] = lo
                e.update({"status": res["status"], "span": "%s-%s" % (res["span_first"], res["span_last"]),
                          "data_words_around": len(pre) + len(post)})
                # the names our npl kills at this routine's RBUS (its )KILL lines, from the routine's own proof)
                kf = os.path.join(a.work, "w", r["start"] + "-" + re.sub(r"[^A-Za-z0-9]", "_", seg), "again.mac")
                kills.append(read_kills(kf) if os.path.exists(kf) else set())
                blocks.append((outs, blk))
            elif lo in tried:
                # a piece tried as a routine (code_candidate) that is not proved stays a data piece
                nm = entries[0]
                e.update({"kind": "data", "name_from": "symbol list", "status": "data",
                          "tried_as_code": res.get("reason")})
                defined[nm] = lo
                as_data.update(entries)
                kills.append(set())
                blocks.append(([], data_lines(nm, words, made)))
            else:
                # not proved: not hidden, written as its words with the reason, and counted as failing
                nm = entries[0]
                defined[nm] = lo
                as_data.update(entries)
                e.update({"status": "failing", "reason": res.get("reason")})
                kills.append(set())
                blocks.append(([], ["% ROUTINE NOT PROVED, WRITTEN AS ITS WORDS: " +
                                    re.sub(r"[%]", "", res.get("reason") or "")[:80] + " %"]
                               + data_lines(nm, words, made)))
        else:
            nm = piece_names[k][0][0]
            e["name_from"] = piece_names[k][1]
            defined[nm] = lo
            e["status"] = "data"
            kills.append(set())
            # browser starts inside this piece that are not taken (round 37): the reason stays next to the words
            nt = [x for x in sorted(not_taken) if lo <= x <= hi]
            note = []
            if nt:
                e["starts_not_taken"] = {"%06o" % x: not_taken[x] for x in nt}
                note = [not_taken_note(x, sym1, tables_refused) for x in nt]
            blocks.append(([], note + data_lines(nm, words, made)))
        if kind == "routine" and e.get("status") in ("npl", "npl with * lines"):
            nd = sum(1 for x in range(lo, hi + 1) if browser_lines.get(x) == "code" and x not in proved
                     and x not in by_start)
            nt = [x for x in sorted(not_taken) if lo <= x <= hi]
            if nd or nt:
                # browser code words the proved walk does not reach: data or * lines in this SUBR (round 37); browser
                # starts inside the piece that are not taken are among them
                outs_b, blk_b = blocks[-1]
                note = []
                if nd:
                    e["browser_code_not_proved"] = nd
                    note.append("%% %d WORDS THE BROWSER LISTS AS CODE ARE DATA HERE: THE PROVED WALK DOES NOT "
                                "REACH THEM %%" % nd)
                if nt:
                    e["starts_not_taken"] = {"%06o" % x: not_taken[x] for x in nt}
                    # one line per start: our npl reads at most 126 characters of a line (DATA_PER_LINE)
                    note += [not_taken_note(x, sym1, tables_refused) for x in nt]
                blocks[-1] = (outs_b, note + blk_b)
        results.append(e)
    # every SUBR name is defined at its own label: its address from the routine texts is not known here, so a name a
    # routine text lists as an outside line and the whole text declares is dropped (checked by the word comparison)
    for _o, blk in blocks:
        for i, ln in enumerate(blk):
            if ln.startswith("SUBR "):
                for nm in subr_list_names(blk, i):
                    defined.setdefault(nm, None)
    # per block the names defined after it (declarations and SUBR names of the later blocks)
    later, acc = [], set()
    for _o, blk in reversed(blocks):
        later.append(set(acc))
        for i, ln in enumerate(blk):
            if ln.startswith("SUBR "):
                acc |= set(subr_list_names(blk, i))
                continue
            m = re.match(r"^INTEGER (?:ARRAY )?([A-Z0-9]+):=", ln)
            if m:
                acc |= {x.strip() for x in m.group(1).split(",")}
    later.reverse()
    outs, clashes = merge_outside([o for o, _b in blocks], {k: v for k, v in defined.items()}, kills, later)
    clashes = [c for c in clashes if c[2] is not None]
    text = "\n".join(ln for o, (_o, b) in zip(outs, blocks) for ln in o + b) + "\n"
    text, walk_data_decl = declare_walk_data(a, text, seg_lo, seg_hi, kimg, listed_walk, made)
    text, alias_lines = alias_earlier_words(a, text, seg_lo, seg_hi, kimg, made)
    text, forward_literal_lines = forward_literal_words(a, text, seg_lo, seg_hi, kimg, made)
    text, data_pointer_names = name_data_pointers_text(a, text, seg_lo, seg_hi, kimg)
    # every * line gets its reason (star_reason) as a comment at its end; the proof below compiles this text
    ops = probe_ops(a.probes, set(p.by_name))
    star_reasons = {}
    tl = []
    # the code labels of each SUBR (a line NAME:), for noform_reason
    all_lines = text.split("\n")
    sub_labels, cur = [None] * len(all_lines), None
    sub_ints, cur_ints = [set()] * len(all_lines), set()
    sub_iptrs, cur_iptrs = [set()] * len(all_lines), set()
    for i, ln in enumerate(all_lines):
        if ln.startswith("SUBR "):
            cur = set()
            cur_ints = set()
            cur_iptrs = set()
            j = i + 1
            while j < len(all_lines) and all_lines[j] != "RBUS":
                m = re.match(r"^([A-Z0-9]+):\s*$", all_lines[j])
                if m:
                    cur.add(m.group(1))
                mi = re.match(r"^INTEGER (?!ARRAY|POINTER)(.*)$", all_lines[j])
                if mi:
                    for x in mi.group(1).split(","):
                        cur_ints.add(re.split(r"[:=]", x.strip())[0])
                mp = re.match(r"^INTEGER POINTER (.*)$", all_lines[j])
                if mp:
                    for x in mp.group(1).split(","):
                        cur_iptrs.add(re.split(r"[:=]", x.strip())[0])
                j += 1
        elif ln == "RBUS":
            cur = None
            cur_ints = set()
            cur_iptrs = set()
        sub_labels[i] = cur
        sub_ints[i] = cur_ints
        sub_iptrs[i] = cur_iptrs
    # the SUBR names: all of them, and those of the SUBRs up to the current one (a GO to an earlier SUBR, SF01)
    subr_all, subr_seen = set(), set()
    for i, ln in enumerate(all_lines):
        if ln.startswith("SUBR "):
            subr_all |= set(subr_list_names(all_lines, i))
    for i, ln in enumerate(all_lines):
        if ln.startswith("SUBR "):
            # the current SUBR's own names are no other SUBR's: they stay out of both sets' use (labels below)
            subr_seen |= set(subr_list_names(all_lines, i))
        if ln.startswith("*"):
            why = star_reason(ln, ops, sub_labels[i], all_lines[i + 1] if i + 1 < len(all_lines) else None,
                              (subr_seen, subr_all), sub_ints[i], sub_iptrs[i])
            if why == "literal, no name":
                tk = ln[1:].split("%")[0].split()
                lv = int(tk[-1][1:], 8)
                lwhere = "out"
                for (plo, phi, _pk), pe in zip(pieces, results):
                    if plo <= lv <= phi:
                        lwhere = ("data" if pe.get("kind") != "routine" or pe.get("status") in ("failing", "data")
                                  else "entry" if lv in entry_at else "inside")
                        break
                why = literal_reason(tk, lv, lwhere, len(vnames.get(lv, ())))
            star_reasons[why] = star_reasons.get(why, 0) + 1
            ln = ln + (" " if "%" in ln else " % ") + why
        tl.append(ln)
    # hand check B: a * line through a literal to a word inside another SUBR (STD I (147417) takes the name the real
    # sources write most for that value (ASTCK: NPL-SOURCE-2 "STD I (ASTCK; COPY SL DA; ..."); a tie or no use keeps
    # the number. The line stays a * line with its reason (LQ02 LQ04)
    if getattr(a, "sources", None):
        toks = set(re.findall(r"[A-Z0-9]+", "\n".join(tl)))
        cand = {}
        for ln in tl:
            m = INNER_LIT_RE.match(ln)
            if m and m.group(1) not in ("JPL", "JMP") and LIT_OTHER_SUBR in ln:
                v = int(m.group(2), 8)
                cand[v] = {n for n in vnames.get(v, ()) if n not in toks and NAME_RE.match(n)}
        counts = source_use_counts(a.sources, {n for ns in cand.values() for n in ns})
        picks = {v: pk for v, ns in cand.items() for pk in [pick_by_count(ns, counts)] if pk}
        tl, top = name_inner_literals(tl, picks)
        tl = top + tl
        if top:
            star_reasons["outside value"] = star_reasons.get("outside value", 0) + len(top)
        # J: a value with several list names and no pick keeps its number, the names go into the comment
        notes = {v: " or ".join(sorted(n for n in vnames.get(v, ()) if NAME_RE.match(n))) for v in cand if v not in picks}
        notes = {v: t for v, t in notes.items() if " or " in t}
    else:
        notes = {}
    # H: a long reason is a short code in the text, its full text in the json (code_reasons); after hand check B,
    # which reads the reason of a line
    tl, reason_codes = code_reasons(tl)
    tl = note_literal_names(tl, notes)
    text = "\n".join(tl)
    os.makedirs(a.out_dir, exist_ok=True)
    # round 26: a DO..OD entered from outside its body as labels and GO (open_loops); proved by its own compile, on
    # the text before the layout (layout_text is made once, below)
    loops_total, loops_entered = loop_entry_counts(text)
    text, loops_opened, loops_kept, _loop_heads = open_loops_proved(a, text, seg_lo, kimg)
    _lt, loops_entered_after = loop_entry_counts(text)
    # hand check F: the layout of the real sources (layout_text); the proof below compiles this text
    text = layout_text(text)
    # round 24: the prologues as the real sources' macro *FENTR (macro_prologues); the proof below compiles this text
    text, fentr_lines, fentr_refused, fentr_far = macro_prologues_proved(a, text, seg_lo, kimg)
    # round 26, item O: pool pointer words read only by CALL / GO by their one list name (name_pointer_words)
    # round 27: a value with several list names by the name the real sources use most (the counts of the literals)
    many = {n for v, ns in vnames.items() for n in ns if len([x for x in ns if NAME_RE.match(x)]) > 1}
    ptr_counts = source_use_counts(a.sources, many) if getattr(a, "sources", None) else None
    text, ptr_reasons = name_pointer_words_proved(a, text, seg_lo, kimg, vnames, ptr_counts)
    # B45: a text that fills the real MAC's name table gets its outside names killed after their last use; the proof
    # below compiles this text
    killed = 0
    if compile_line_addresses(a, text.rstrip("\n"), seg_lo, os.path.join(a.work, "table"))[1]:
        text, killed, _r = fit_name_table(a, text.rstrip("\n"), seg_lo, os.path.join(a.work, "table"))
        text += "\n"
    nplf = os.path.join(a.out_dir, file_stem(seg) + ".npl")
    with open(nplf, "w", encoding="latin-1", newline="\n") as f:
        f.write(text)
    # the proof: the whole text compiled by our npl, assembled by our mac at the segment's start, every word compared
    d = os.path.join(a.work, "whole")
    os.makedirs(d, exist_ok=True)
    src = os.path.join(d, "whole.npl")
    with open(src, "w", encoding="latin-1", newline="\n") as f:
        f.write(text + "@EOF\n")
    m2 = os.path.join(d, "whole.mac")
    diag = os.path.join(d, "whole.diag")
    subprocess.run([a.npl, src, m2, diag], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                   stderr=subprocess.DEVNULL)
    proof = {"npl_errors": None, "mac_ok": False, "words_equal": 0, "words_differ": 0, "first_differences": []}
    if os.path.exists(diag):
        dt = open(diag, encoding="latin-1").read()
        mm = re.search(r"(\d+) ERRORS? DETECTED", dt)
        proof["npl_errors"] = int(mm.group(1)) if mm else None
        proof["npl_first_errors"] = [ln for ln in dt.split("\n") if "ERROR" in ln][:20]
    if os.path.exists(m2):
        macsrc = os.path.join(d, "whole.o.mac")
        with open(macsrc, "w", encoding="latin-1", newline="\n") as f:
            f.write("%o/\n" % seg_lo + open(m2, encoding="latin-1").read())
        img = os.path.join(d, "whole.img")
        lst = os.path.join(d, "whole.lst")
        rv = subprocess.run([a.mac, "-L", lst, "-o", img, macsrc], stdin=subprocess.DEVNULL,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        # without the work folder's path: the file goes into the repository
        proof["mac_messages"] = [ln.replace(macsrc, "whole.mac") for ln in
                                 rv.stdout.decode("latin-1").strip().split("\n")[:20]]
        if os.path.exists(lst):
            got = {}
            for _ml, ad, ws, _s in listing_rows(lst):
                for k, v in enumerate(ws):
                    got.setdefault(ad + k, []).append(v)
            proof["mac_ok"] = rv.returncode == 0
            for x in range(seg_lo, seg_hi + 1):
                g = got.get(x)
                if g is not None and len(g) == 1 and g[0] == kimg.get(x):
                    proof["words_equal"] += 1
                else:
                    proof["words_differ"] += 1
                    if len(proof["first_differences"]) < 40:
                        proof["first_differences"].append("%06o disk %06o ours %s" % (
                            x, kimg.get(x), "none" if g is None else " ".join("%06o" % v for v in g)))
            proof["words_outside_segment"] = sum(1 for x in got if not seg_lo <= x <= seg_hi)
    # the counts against the bar
    star = {}
    for ln in text.split("\n"):
        ln = star_line(ln)
        if ln is not None:
            k = "outside NAME=value" if OUTSIDE_RE.match(ln) else ln[1:].split()[0] if ln[1:].split() else "*"
            star[k] = star.get(k, 0) + 1
    data_decl_words = sum(e["words"] for e in results if e["status"] in ("data", "failing"))
    data_decl_words += sum(e.get("data_words_around", 0) for e in results)
    counts = {
        "pieces": len(pieces),
        "routines": sum(1 for e in results if e["kind"] == "routine"),
        "routines proved": sum(1 for e in results if e["status"] in ("npl", "npl with * lines")),
        "routines all NPL": sum(1 for e in results if e["status"] == "npl"),
        "routines failing (written as words)": sum(1 for e in results if e["status"] == "failing"),
        "data pieces": sum(1 for e in results if e["kind"] == "data"),
        "data pieces named from the symbol list": sum(1 for e in results if e.get("name_from") == "symbol list"),
        "words as declarations": data_decl_words + walk_data_decl,
        "words as declarations inside routines (browser walk: data)": walk_data_decl,
        "lines reaching an earlier piece through a local alias": alias_lines,
        "lines naming a word of a later declaration (INTEGER G=? in front, RL07)": forward_literal_lines,
        "pointers to a declaration outside every SUBR by its name (FP02)": data_pointer_names,
        "pieces joined into one SUBR (--join-forward)": sum(j["pieces"] for j in joins), "joins": len(joins),
        "location lines": sum(1 for ln in text.split("\n") if is_location_line(ln)),
        "gaps": 0, "overlaps": 0,
        "browser spans cut by the map": len(cut),
        "browser routines also of the segments with equal words and base": same[1:],
        "star lines": sum(v for k, v in star.items()),
        "names killed after their last use (*)KILL, the real MAC table of 3584 names)": killed,
        "prologues as *FENTR (05-SSCOM macro)": fentr_lines,
        "SUBRs whose prologues stay (a *FENTR there moved a word)": len(fentr_refused),
        "SUBRs whose literals went to pool words for *FENTR (pool_far_literals)": len(fentr_far),
        "DO..OD loops": loops_total,
        "DO..OD loops entered from outside their body (before open_loops)": loops_entered,
        "DO..OD loops written as labels and GO (open_loops)": loops_opened,
        "DO..OD loops still entered from outside their body": loops_entered_after,
        "pool pointer words INTEGER POINTER Lx:=number before name_pointer_words, by result": dict(sorted(ptr_reasons.items())),
        "outside name clashes": len(clashes),
        "browser starts not taken (no list name, not reached by the proved walk)": len(not_taken),
        "browser starts not taken resting on a SYMBOL-1-LIST name only": sum(1 for x in not_taken if x in sym1
                                                                              and x not in tables_refused),
        "browser starts not taken: MCTAB entry, page table not proved": sum(1 for x in not_taken
                                                                            if x in tables_refused),
        "browser starts taken, by rule": {k: sum(1 for v in start_proofs.values()
                                                 if (v.split(" slot")[0] if " slot" in v else v) == k)
                                          for k in sorted({v.split(" slot")[0] if " slot" in v else v
                                                           for v in start_proofs.values()})},
        "browser code words written as data (not reached by the proved walk)": demoted,
        "proved walk code words": len(proved),
    }
    doc = {"segment": seg, "first": "%06o" % seg_lo, "last": "%06o" % seg_hi, "content_end": "%06o" % content_end if content_end >= seg_lo else None,
           "generator": "tools/npl/disk-reverse.py --segment", "counts": counts, "star_lines_by_reason": dict(sorted(star_reasons.items(), key=lambda kv: -kv[1])),
           "probe_ops_measured": len(ops), "star_lines_by_kind": dict(
               sorted(star.items(), key=lambda kv: -kv[1])), "proof": proof, "clashes": clashes,
           "browser_spans_cut": cut, "start_proofs": dict(sorted(start_proofs.items())), "joins": joins, "joins_refused": join_refused, "pieces": results}
    # hand check E: each line's first address (json_lines), from the whole text's line map
    rl = whole_line_addresses(a, text.rstrip("\n"), seg_lo, os.path.join(a.work, "jsonlines"))
    doc["lines"] = json_lines(text.rstrip("\n").split("\n"), rl[0]) if rl is not None else None
    # H: the reasons by code, and each * line's full reason in its json line
    doc["reason_codes"] = reason_codes
    for e in doc["lines"] or []:
        mc = re.search(r"(?: % |, )(R\d+)$", e["text"])
        if mc and star_line(e["text"]) is not None and mc.group(1) in reason_codes:
            e["reason"] = reason_codes[mc.group(1)]
    # hand check L: each line's own words against the carve at its json address (line_word_check)
    if rl is not None:
        jd = os.path.join(a.work, "jsonlines")
        lp = listing_line_pairs(os.path.join(jd, "lines.lst"), os.path.join(jd, "lines.o.map"))
        sp = srcmap_pairs(os.path.join(jd, "lines.srcmap"))
        lc = line_word_check(sorted(set(lp) | set(sp)), rl[1], kimg, doc["lines"])
        owned = lc["words"]
        doc["line_check"] = {"lines": lc["lines"], "words": owned,
                             "segment words in no line": (seg_hi - seg_lo + 1) - owned,
                             "source map pairs not in the listing": len(set(sp) - set(lp)),
                             "mismatches": len(lc["mismatches"]),
                             "first_mismatches": lc["mismatches"][:40]}
        print(json.dumps({k: v for k, v in doc["line_check"].items() if k != "first_mismatches"}), file=sys.stderr)
    if two_places:
        # named only when there is one, so a text without such a name writes what it wrote (drop_names_with_two_addresses)
        doc["list names with two addresses (no name at either)"] = {n: ["%06o" % x for x in v]
                                                                    for n, v in sorted(two_places.items())}
    with open(os.path.join(a.out_dir, file_stem(seg) + ".json"), "w") as f:
        json.dump(doc, f, indent=1)
    print(json.dumps(counts), json.dumps({k: v for k, v in proof.items() if k != "first_differences"}),
          file=sys.stderr)
    return 0


def main():
    ap = argparse.ArgumentParser()
    for opt in ("--npl", "--mac", "--npl-rev", "--kb", "--carve", "--work"):
        ap.add_argument(opt, required=True)
    ap.add_argument("--match", help="kernel-match.py's file (not with --segment)")
    ap.add_argument("-o", help="the output JSON (not with --segment)")
    ap.add_argument("--segment", help="one NPL text for the whole segment SEG (e.g. 006-S3FS), in address order")
    ap.add_argument("--symbols", help="with --segment: the segment's symbol list (<seg>.symbols.txt)")
    ap.add_argument("--probes", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tests",
                                                     "npl", "probes"),
                    help="with --segment: the real NPL's probe outputs (*.mac), for the * line reasons")
    ap.add_argument("--sources", help="with --segment: the real NPL sources (a folder); a value with several names "
                    "takes the name they call most (source_call_counts)")
    ap.add_argument("--walk", help="with --segment: tools/npl/segment-walk.py's file of the segment")
    ap.add_argument("--walk-code", default="code", help="with --walk: the walk classes taken as code (comma list)")
    ap.add_argument("--join-forward", action="store_true", help="with --segment: join a routine piece with the later "
                    "pieces its code reaches into one SUBR (join_forward_pieces)")
    ap.add_argument("--join-max", type=int, default=JOIN_MAX, help="with --join-forward: the most later pieces one "
                    "routine piece is joined with (default %d)" % JOIN_MAX)
    ap.add_argument("--out-dir", help="with --segment: where SEG.npl, SEG.json and SEG-map.txt are written")
    ap.add_argument("--pick", type=int, default=50)
    ap.add_argument("--all", action="store_true", help="every routine of the browser file that is not linked to source "
                    "(instead of --pick); a routine whose image is not loaded is refused by name")
    ap.add_argument("--check-table", action="store_true", help="assemble all 65536 words first; stop if one differs")
    a = ap.parse_args()
    globals()["JOIN_MAX"] = a.join_max
    p = load_perm(a.mac)
    if a.check_table:
        bad = check_table(p, a.mac, os.path.join(a.work, "table"))
        if bad:
            print("decode table: %d words do not come back, first %06o" % (len(bad), bad[0]), file=sys.stderr)
            return 1
    kb = json.load(open(a.kb))
    if a.segment:
        return whole_segment(a, p, kb)
    if not a.match or not a.o:
        ap.error("--match and -o are needed without --segment")
    match = json.load(open(a.match))
    imgs = km.load_images(a.carve)
    vnames = value_names(kb)
    syms = {}
    for v, ns in vnames.items():
        for nm in ns:
            syms.setdefault(nm, set()).add(v)
    linked = {(m["segment"], m["start"]): m for m in match["routines"] if m.get("kind") == "source"}
    byk = {(r.get("segment"), r["start"]): r for r in kb["routines"]}
    cands = [r for r in kb["routines"] if (r.get("segment"), r["start"]) not in linked and
             imgs.get(r.get("segment") or "") is not None and routine_span(r)[0] is not None]
    if a.all:
        picked = [r for r in kb["routines"] if (r.get("segment"), r["start"]) not in linked]
    else:
        picked = pick_unlinked(cands, a.pick)

    def rnames(seg):
        """start -> name of the routines the browser decoded in this image and in the resident code, only for a routine
        with exactly one name (4076 has TABLE and ALTON: which one a source wrote is not known), and a start with two
        different names is left out"""
        out, bad = {}, set()
        for x in kb["routines"]:
            sg = x.get("segment") or ""
            if sg != seg and not sg.startswith("resident"):
                continue
            nms = [n["name"] for n in x.get("names", [])]
            v = int(x["start"], 8)
            if len(nms) != 1 or not NAME_RE.match(nms[0]):
                if nms:
                    bad.add(v)
                continue
            nm = nms[0]
            if v in out and out[v] != nm:
                bad.add(v)
            out.setdefault(v, nm)
        return {k: v for k, v in out.items() if k not in bad}

    rcache = {}
    # the words of the other routines of each image: their starts and the words they list as code (UECOM 050701 and
    # UELOG 050726 inside COMSB's span); and the addresses with a symbol-list name in that segment's range
    # (kb "symbols": segments_in_range). A data word another routine lists is not counted: two routines can read
    # the same data word.
    seg_owner = {}
    for x in kb["routines"]:
        sg = x.get("segment") or ""
        st = int(x["start"], 8)
        seg_owner.setdefault(sg, {}).setdefault(st, set()).add(st)
        for ln in x.get("lines", []):
            if ln.get("kind") == "code":
                seg_owner[sg].setdefault(st, set()).add(int(ln["addr"], 8))
    sym_at = {}
    for sy in kb.get("symbols", []):
        if sy.get("names"):
            for sg in sy.get("segments_in_range") or []:
                sym_at.setdefault(sg, set()).add(int(sy["addr"], 8))
    fcache = {}

    def cut_count(r, so):
        """how many words of r's span (without the other routines) are cut out by a symbol name alone"""
        sp0, _w = routine_span(r, foreign_of(r)[0])
        if sp0 is None:
            return 0
        return sum(1 for x in range(sp0[0], sp0[1] + 1) if x in so and sp0[2].get(x) != "other")

    def foreign_of(r):
        """(the words of the other routines in r's image, the gap words with a symbol name only) for r"""
        sg = r.get("segment") or ""
        st = int(r["start"], 8)
        key = (sg, st)
        if key not in fcache:
            f = set()
            for ost, ws in seg_owner.get(sg, {}).items():
                if ost != st:
                    f |= ws
            listed = {int(ln["addr"], 8) for ln in r.get("lines", [])}
            symonly = {x for x in sym_at.get(sg, set()) if x not in listed and x != st} - f
            fcache[key] = (f, symonly)
        return fcache[key]

    def rn(seg):
        if seg not in rcache:
            rcache[seg] = rnames(seg)
        return rcache[seg]

    results, linked_res = [], []
    for r in picked:
        kimg = imgs.get(r.get("segment") or "")
        if kimg is None:
            e = {"segment": r.get("segment"), "start": r["start"], "names": [n["name"] for n in r.get("names", [])],
                 "status": "refused", "reason": "image: the routine's image is not loaded (segment %s)" % r.get("segment")}
        else:
            f, so = foreign_of(r)
            e = do_routine(a, p, r, kimg, vnames, os.path.join(a.work, "r"), rn(r["segment"]), syms, f | so)
            e["cut_by_symbol_only"] = cut_count(r, so)
        e["kind"] = "generated-disk"
        results.append(e)
    for key, m in sorted(linked.items(), key=lambda kv: (kv[0][0], kv[0][1])):
        r = byk.get(key)
        if r is None:
            continue
        f, so = foreign_of(r)
        e = do_routine(a, p, r, imgs[r["segment"]], vnames, os.path.join(a.work, "r"), rn(r["segment"]),
                       syms, f | so)
        e["cut_by_symbol_only"] = cut_count(r, so)
        e["kind"] = "generated-disk"
        e["source"] = {"file": m["file"], "unit": m["unit"], "first_line": m["first_line"],
                       "last_line": m["last_line"]}
        orig = [st for ln in m["lines"] for st in statements(ln["text"])]
        if "npl" in e:
            gen = [st for ln in e["npl"].split("\n") for st in statements(ln)
                   if not ln.startswith("SUBR") and ln != "RBUS" and not re.match(r"^\*[A-Z0-9]+=[0-7]+$", ln)]
            same = lcs(orig, gen)
            e["closeness"] = {"original_statements": len(orig), "unchanged": same}
        else:
            e["closeness"] = {"original_statements": len(orig), "unchanged": 0}
        linked_res.append(e)

    def counts(rs):
        c = {"routines": len(rs), "npl": 0, "npl with * lines": 0, "refused": 0}
        for e in rs:
            c[e["status"]] += 1
        return c

    reasons = {}
    for e in results + linked_res:
        if e["status"] == "refused":
            k = e["reason"].split(":")[0]
            reasons[k] = reasons.get(k, 0) + 1
    doc = {"version": kb.get("version"), "generator": "tools/npl/disk-reverse.py", "kind": "generated-disk",
           "how": __doc__.split("Per routine, three steps:")[1].strip(),
           "pick": ("every routine of the browser file not linked to source" if a.all
                    else pick_unlinked.__doc__.strip()),
           "counts": {"unlinked": counts(results), "linked": counts(linked_res)},
           "refusals_by_step": reasons,
           "routines": results, "linked_routines": linked_res}
    with open(a.o, "w") as f:
        json.dump(doc, f, indent=1)
    print(json.dumps(doc["counts"]), json.dumps(reasons), file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
