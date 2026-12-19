#!/usr/bin/env python3
"""kernel-match.py - prove which routines of a carved SINTRAN image come from which NPL source lines.

    python3 -I tools/npl/kernel-match.py --npl NPL --mac MAC --kb KB.json --carve VERSION_DIR
            --units L:UNIT_DIR:SOURCE_DIR [--units J:UNIT_DIR:SOURCE_DIR ...]
            --work WORK_DIR -o OUT.json [--sample N SAMPLE.json] [--marks LIBRARY-MARKS.SYMB.TXT]
            [--symbols SYMBOL-1-LIST.SYMB.TXT --prelude integer|symbol|value]

Inputs:
  NPL, MAC      our NPL compiler and MAC assembler (src/npl/compiler, src/mac).
  KB.json       the sintran-browser file of one version (src/sintran-browser): its routine list
                (start address, names, segment) and its symbol list are used.
  VERSION_DIR   the carved version folder in NDInsight (tools/sintran-segment-carver/versions/
                K-VSX-500, L-VSX-500 or M-VSX-500): segments/<seg>.bin + .meta.json, resident/.
  --units V:UNIT_DIR:SOURCE_DIR  compilable units (Unn.npl or Jnn.npl, made by tools/npl/clean-unit.py
                and add-prelude.py) and the original files they were made from (the n-th file of
                SOURCE_DIR in name order is unit n). V names the source version (L = the s3vs-4
                listing, J = the version J generation). Each unit line is mapped back to its original
                line; when that map cannot be proved line by line, the unit is not used.

The rule (a routine is linked to source only when all of it holds):
  1. one of the routine's names in the version's symbol list (5 characters) is a label defined in a
     unit (the "symbol" column of `mac -L`);
  2. the words from that label up to the end of its SUBR ... RBUS block (the last word the block's
     lines emit, the literal pool after RBUS included) are compared with the image words from the
     routine's start address; every word must be equal, except
  3. a word that is an address in our assembly (it moves when the unit is assembled 10000B higher)
     may differ, and only when
       a. it points inside the compared range and the image word is the same place in the image
          (our word + (routine start - our label address)), or
       b. it points at a label of the unit whose name has exactly ONE value in the version's symbol
          lists, and the image word is that value.
     No other word may differ. Everything not proved this way is kind "none", with the reason.
"""
import argparse
import json
import os
import re
import subprocess
import sys

SHIFT = 0o10000  # the second assembly is placed this many words higher, to find the address words

ADDR_COL = re.compile(r'^"?[0-7]{6}( |$)')


# ---------------------------------------------------------------------------------------------
# Comparison of one routine (pure, unit tested)
# ---------------------------------------------------------------------------------------------

def compare_range(img0, img1, o, n, labels, kimg, start, syms):
    """Compare n words of our unit from our address o with the kernel image from start.

    img0/img1: our words (dict address -> word) assembled at origin 0 and at origin SHIFT.
    labels: name -> our address (origin 0). kimg: object with get(address) -> word or None.
    syms: name -> set of values in the version's symbol lists.
    Returns a dict: equal, words, relocated (list), first_difference, reason."""
    by_addr = {}
    for name, a in labels.items():
        by_addr.setdefault(a, []).append(name)
    delta = start - o
    relocated = []
    for i in range(n):
        w0 = img0.get(o + i, 0)
        w1 = img1.get(o + i + SHIFT, 0)
        k = kimg.get(start + i)
        if k is None:
            return {"equal": False, "words": n, "relocated": relocated, "first_difference": i,
                    "reason": "word %d (%06o) is outside the carved image" % (i, (start + i) & 0xFFFF)}
        is_addr = ((w1 - w0) & 0xFFFF) == SHIFT
        if not is_addr:
            if w0 == k:
                continue
            return {"equal": False, "words": n, "relocated": relocated, "first_difference": i,
                    "reason": "word %d at %06o: ours %06o, image %06o" % (i, (start + i) & 0xFFFF, w0, k)}
        # an address word
        if o <= w0 < o + n and ((w0 + delta) & 0xFFFF) == k:
            relocated.append({"offset": i, "target": "+%o in the range" % (w0 - o), "value": "%06o" % k})
            continue
        hit = None
        for name in by_addr.get(w0, []):
            vals = syms.get(name)
            if vals is not None and len(vals) == 1 and k in vals:
                hit = name
                break
        if hit is not None:
            relocated.append({"offset": i, "target": hit, "value": "%06o" % k})
            continue
        names = by_addr.get(w0, [])
        return {"equal": False, "words": n, "relocated": relocated, "first_difference": i,
                "reason": "word %d at %06o: address word to %s, image %06o does not resolve to it"
                          % (i, (start + i) & 0xFFFF, ",".join(names) or "an unnamed place", k)}
    return {"equal": True, "words": n, "relocated": relocated, "first_difference": None, "reason": None}


def clean_line(raw):
    """The text clean-unit.py makes of one original line, for comparison: parity bit off, CR off,
    the address column off, control characters off."""
    line = "".join(chr(ord(c) & 0x7F) for c in raw.rstrip("\r"))
    line = ADDR_COL.sub("", line)
    return "".join(c for c in line if ord(c) >= 0x20)


def _dropped(line):
    s = line.strip().upper()
    return s.startswith("@DEV") or s == "@EOF"


def align_unit(unitlines, origlines):
    """Map unit line numbers (1-based) to original line numbers (1-based), line by line.
    The unit is a prelude of INTEGER lines, then the original lines cleaned, with @DEV and @EOF
    lines left out. Returns the map, or None when no prelude length gives an exact walk."""
    ulines = ["".join(c for c in u if ord(c) >= 0x20) for u in unitlines]
    olines = [clean_line(x) for x in origlines]
    pmax = 0
    while pmax < len(ulines) and re.match(r"^INTEGER \S+$", ulines[pmax]):
        pmax += 1
    for p in range(pmax, -1, -1):
        m = {}
        j = 0
        ok = True
        for i in range(p, len(ulines)):
            while j < len(olines) and _dropped(olines[j]):
                j += 1
            if j >= len(olines) or olines[j] != ulines[i]:
                ok = False
                break
            m[i + 1] = j + 1
            j += 1
        if ok and all(_dropped(x) or x.strip() == "" for x in olines[j:]):
            return m
    return None


# ---------------------------------------------------------------------------------------------
# Inputs
# ---------------------------------------------------------------------------------------------

class Image:
    """A carved image: big-endian words placed at a load address."""

    def __init__(self, path, base):
        data = open(path, "rb").read()
        self.base = base
        self.words = [(data[i] << 8) | data[i + 1] for i in range(0, len(data) - 1, 2)]

    def get(self, addr):
        i = addr - self.base
        if 0 <= i < len(self.words):
            return self.words[i]
        return None


def load_images(carve):
    imgs = {}
    segdir = os.path.join(carve, "segments")
    for f in sorted(os.listdir(segdir)):
        if f.endswith(".meta.json"):
            stem = f[:-len(".meta.json")]
            meta = json.load(open(os.path.join(segdir, f)))
            binp = os.path.join(segdir, stem + ".bin")
            la = (meta.get("load_address") or {}).get("oct")
            if os.path.exists(binp) and isinstance(la, str):  # a segment without a load address is not used
                imgs[stem] = Image(binp, int(la, 8))
    resdir = os.path.join(carve, "resident")
    for f in sorted(os.listdir(resdir)):
        if f.endswith("DATA_commoncode.bin"):
            # base 0 (NDInsight tools/sintran-segment-carver/EXTRACTING-RESIDENT-CODE.md section 4)
            imgs["resident " + f[:-4]] = Image(os.path.join(resdir, f), 0)
    return imgs


def read_macimg(path, shift=0):
    data = open(path, "rb").read()
    if data[:6] != b"MACIMG":
        raise ValueError("not a MACIMG file: " + path)
    base = (data[6] << 8) | data[7]
    count = (data[8] << 8) | data[9]
    out = {}
    for i in range(count):
        p = 10 + 2 * i
        out[base + i] = (data[p] << 8) | data[p + 1]
    return out


def parse_listing(path):
    """Rows of `mac -L`: (mac line, address, [words], symbol)."""
    rows = []
    cols = None
    for line in open(path, encoding="latin-1"):
        line = line.rstrip("\n")
        if line.startswith("source "):
            cols = [line.index(h) for h in ("addr", "emitted", "ascii", "symbol", "statement")]
            continue
        if cols is None or not re.match(r"^\S+:\d+ ", line):
            continue
        src = line.split()[0]
        macline = int(src.rsplit(":", 1)[1])
        addr_s = line[cols[0]:cols[1]].strip()
        if not re.match(r"^[0-7]+$", addr_s):
            continue
        words = [int(w, 8) for w in line[cols[1]:cols[2]].split() if re.match(r"^[0-7]{6}$", w)]
        sym = line[cols[3]:cols[4]].strip()
        rows.append((macline, int(addr_s, 8), words, sym))
    return rows


MARK_LINE = re.compile(r"^[0-7]+/\^([A-Z0-9]+)")


def parse_marks(text):
    """Library marks of one version from NDInsight SINTRAN/NPL-SOURCE/SYMBOLS/<v>/LIBRARY-MARKS.SYMB.TXT.

    Each "LOC/^NAME" line is a symbol the system build referred at LOC without defining it - a
    library mark (ND-60.096.01 3.2.3.10: a mark is true when the symbol is in the undefined symbol
    table). 0.SIN-GEN.NPL refers them the same way ("175777/8SCSI; 8SCOD"), which is why the LOC
    column is 175777 and the words after it. Lines of another form ("PN016=0" definitions in M06,
    the blank first line, the "@" last line) are not marks. What the "^" itself stands for is not
    checked; every such line is read as one mark. Returns the names once each, in file order."""
    out = []
    seen = set()
    for raw in text.split("\n"):
        m = MARK_LINE.match(raw.strip())
        if m and m.group(1) not in seen:
            seen.add(m.group(1))
            out.append(m.group(1))
    return out


def mark_args(marks):
    """mac options that set the marks: one "-m NAME" each (src/mac main.c, mac_reference_mark)."""
    args = []
    for nm in marks:
        args += ["-m", nm]
    return args


SYMLIST_LINE = re.compile(r"^ *([A-Z0-9]{1,5})=([0-7]{1,6})$")


def parse_symbol_list(text):
    """Outside names of one version from NDInsight SINTRAN/NPL-SOURCE/SYMBOLS/<v>/SYMBOL-1-LIST.SYMB.TXT:
    lines "NAME=octal", the name right-aligned in 5 columns. Lines with a comma name (",ST=000007")
    are left out. A name listed with more than one value is left out: which one a unit meant is not
    known. The list does not say what kind of name it is (variable, displacement, constant)."""
    vals = {}
    dup = set()
    for raw in text.split("\n"):
        m = SYMLIST_LINE.match(raw.rstrip("\r"))
        if not m:
            continue
        nm, v = m.group(1), int(m.group(2), 8)
        if nm in vals and vals[nm] != v:
            dup.add(nm)
        vals.setdefault(nm, v)
    return {k: v for k, v in vals.items() if k not in dup}


PRELUDE_LINE = re.compile(r"^INTEGER (\S+)$")


def prelude_names(lines):
    """The stand-in names: the leading "INTEGER NAME" lines add-prelude.py put before the unit."""
    out = []
    for ln in lines:
        m = PRELUDE_LINE.match(ln.rstrip("\r"))
        if not m:
            break
        out.append(m.group(1))
    return out


def rewrite_prelude(lines, mode, values, marks):
    """The unit text to compile, one line for one line (the line map stays valid).

    Every mode: a stand-in for a library mark is dropped (left as an empty line). A mark is true
    only while the symbol is referred and NOT defined (ND-60.096.01 3.2.3.10); the stand-in
    "INTEGER NAME" defines it in our MAC text (NAME=*;0) and so would switch every mark off.
    mode "integer": the other stand-ins stay.
    mode "symbol":  a stand-in the version's symbol list has becomes "SYMBOL NAME=octal" (NPL
                    writes it to MAC as NAME=octal, the way the unit's own SYMBOL/DISP names come
                    out); the NPL code for a use then is the code for a constant.
    mode "value":   the NPL text is not changed; rewrite_mac gives the stand-in its value."""
    out = list(lines)
    for i, nm in enumerate(prelude_names(lines)):
        if nm in marks:
            out[i] = ""
        elif mode == "symbol" and nm in values:
            out[i] = "SYMBOL %s=%o" % (nm, values[nm])
    return out


def rewrite_mac(text, standins, values):
    """mode "value": our npl writes a stand-in INTEGER as the MAC line "NAME=*;0" (a word of the
    unit). For a stand-in the symbol list has, that line becomes "NAME=octal": the NPL code for
    each use stays the code for an INTEGER variable, and MAC puts the version's value into it, as
    it would for a variable another unit declared."""
    want = {nm for nm in standins if nm in values}
    out = []
    for ln in text.split("\n"):
        m = re.match(r"^([A-Z0-9]{1,5})=\*;0$", ln)
        if m and m.group(1) in want:
            ln = "%s=%o" % (m.group(1), values[m.group(1)])
        out.append(ln)
    return "\n".join(out)


def compile_unit(npl, mac, unit, work, marks=(), mode="integer", values=None):
    """Compile one unit with our npl and assemble it twice (origin 0 and SHIFT), with the version's
    library marks set and the stand-in prelude treated as MODE says (rewrite_prelude). The unit
    file itself is never changed: the text compiled is written into WORK. Returns a dict."""
    name = os.path.splitext(os.path.basename(unit))[0]
    d = os.path.join(work, name)
    os.makedirs(d, exist_ok=True)
    values = values or {}
    ulines = open(unit, encoding="latin-1").read().split("\n")
    src = os.path.join(d, name + ".npl")
    with open(src, "w", encoding="latin-1", newline="\n") as f:
        f.write("\n".join(rewrite_prelude(ulines, mode, values, set(marks))))
    macf, diag, mapf = (os.path.join(d, name + x) for x in (".mac", ".diag", ".map"))
    for p in (macf, diag, mapf):
        if os.path.exists(p):
            os.remove(p)
    subprocess.run([npl, src, macf, diag, mapf], stdin=subprocess.DEVNULL,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if not os.path.exists(macf):
        return None
    text = open(macf, encoding="latin-1").read()
    if mode == "value":
        text = rewrite_mac(text, prelude_names(ulines), values)
        with open(macf, "w", encoding="latin-1", newline="\n") as f:
            f.write(text)
    mac1 = os.path.join(d, name + ".shift.mac")
    with open(mac1, "w", encoding="latin-1", newline="\n") as f:
        f.write("%o/\n" % SHIFT + text)
    lst, img0p, img1p = (os.path.join(d, name + x) for x in (".lst", ".0.img", ".1.img"))
    for src, img, extra in ((macf, img0p, ["-L", lst]), (mac1, img1p, [])):
        subprocess.run([mac] + mark_args(marks) + extra + ["-o", img, src], stdin=subprocess.DEVNULL,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        if not os.path.exists(img):
            return None
    npl_of_mac = [int(x) for x in open(mapf).read().split()] if os.path.exists(mapf) else []
    rows = []
    for macline, addr, words, sym in parse_listing(lst):
        nl = npl_of_mac[macline - 1] if 0 < macline <= len(npl_of_mac) else 0
        rows.append((nl, addr, words, sym))
    labels = {}
    twice = set()
    for nl, addr, words, sym in rows:
        if sym and re.match(r"^[A-Z0-9]{1,5}$", sym):
            if sym in labels and labels[sym][0] != addr:
                twice.add(sym)
            labels.setdefault(sym, (addr, nl))
    return {"name": name, "rows": rows, "labels": labels, "twice": twice,
            "img0": read_macimg(img0p), "img1": read_macimg(img1p),
            "lines": ulines}


# ---------------------------------------------------------------------------------------------
# One routine
# ---------------------------------------------------------------------------------------------

def block_range(cu, label):
    """Our address range [o, o+n) of a label: to the last word its SUBR ... RBUS block emits."""
    o, nl = cu["labels"][label]
    rb = None
    for i in range(nl - 1, len(cu["lines"])):
        s = cu["lines"][i].strip().upper()
        if s.startswith("RBUS"):
            rb = i + 1
            break
    if rb is None:
        return None
    hi = None
    for rnl, addr, words, sym in cu["rows"]:
        if nl <= rnl <= rb and addr >= o and words:
            end = addr + len(words) - 1
            hi = end if hi is None or end > hi else hi
    if hi is None:
        return None
    return o, hi - o + 1


def try_candidate(cu, label, routine_start, kimg, syms):
    br = block_range(cu, label)
    if br is None:
        return None, ("label %s in %s: no RBUS after it, or its block emits no words in our assembly "
                      "(with the library marks given)" % (label, cu["name"]))
    o, n = br
    labels = {k: v[0] for k, v in cu["labels"].items() if k not in cu["twice"]}
    res = compare_range(cu["img0"], cu["img1"], o, n, labels, kimg, routine_start, syms)
    if not res["equal"]:
        return None, "label %s in %s (%d words): %s" % (label, cu["name"], n, res["reason"])
    if cu.get("linemap") is None:
        return None, "label %s in %s: words equal, but the unit's lines could not be mapped to the original file" % (label, cu["name"])
    delta = routine_start - o
    lines = {}
    for rnl, addr, words, sym in cu["rows"]:
        for k in range(len(words)):
            a = addr + k
            if o <= a < o + n and rnl in cu["linemap"]:
                lines.setdefault(cu["linemap"][rnl], set()).add((a + delta) & 0xFFFF)
    src = cu["src_lines"]
    out_lines = []
    for ln in sorted(lines):
        out_lines.append({"line": ln, "text": clean_line(src[ln - 1]).rstrip(),
                          "addresses": ["%06o" % a for a in sorted(lines[ln])]})
    return {
        "kind": "source",
        "file": cu["src_name"],
        "first_line": out_lines[0]["line"] if out_lines else None,
        "last_line": out_lines[-1]["line"] if out_lines else None,
        "source_version": cu["version"],
        "unit": cu["name"],
        "check": {"label": label, "words_compared": n, "words_equal": n - len(res["relocated"]),
                  "address_words": res["relocated"],
                  "how": "our npl+mac words from label %s to the end of its SUBR..RBUS block equal "
                         "the image words; address words allowed only as the rule says" % label},
        "lines": out_lines,
    }, None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--npl", required=True)
    ap.add_argument("--mac", required=True)
    ap.add_argument("--kb", required=True)
    ap.add_argument("--carve", required=True)
    ap.add_argument("--units", action="append", required=True)
    ap.add_argument("--work", required=True)
    ap.add_argument("-o", required=True)
    ap.add_argument("--sample", nargs=2, metavar=("N", "FILE"))
    ap.add_argument("--marks", help="the version's LIBRARY-MARKS.SYMB.TXT (NDInsight SINTRAN/NPL-SOURCE/"
                    "SYMBOLS/<v>); every mark in it is set for every unit's assembly")
    ap.add_argument("--symbols", help="the version's SYMBOL-1-LIST.SYMB.TXT (NDInsight SINTRAN/NPL-SOURCE/"
                    "SYMBOLS/<v>): values for the stand-in names (--prelude symbol or value)")
    ap.add_argument("--prelude", choices=("integer", "symbol", "value"), default="integer",
                    help="what a stand-in name becomes (rewrite_prelude); default integer")
    a = ap.parse_args()

    kb = json.load(open(a.kb))
    syms = {}
    for s in kb["symbols"]:
        for nm in s["names"]:
            syms.setdefault(nm["name"], set()).add(int(s["addr"], 8))
    imgs = load_images(a.carve)
    marks = parse_marks(open(a.marks, encoding="latin-1").read()) if a.marks else []
    values = parse_symbol_list(open(a.symbols, encoding="latin-1").read()) if a.symbols else {}
    compiled = {"units": 0, "no_diagnostics": 0}

    units = []
    for spec in a.units:
        ver, udir, sdir = spec.split(":", 2)
        srcs = sorted(f for f in os.listdir(sdir) if f.upper().endswith(".NPL"))
        ufiles = sorted(f for f in os.listdir(udir) if re.match(r"^[UJ]\d+\.npl$", f))
        for uf in ufiles:
            idx = int(re.sub(r"\D", "", uf)) - 1
            cu = compile_unit(a.npl, a.mac, os.path.join(udir, uf), os.path.join(a.work, ver), marks,
                              a.prelude, values)
            compiled["units"] += 1
            dg = os.path.join(a.work, ver, uf[:-4], uf[:-4] + ".diag")
            ndg = 0
            if os.path.exists(dg):
                ndg = sum(1 for ln in open(dg, encoding="latin-1") if ln.strip())
            compiled["diagnostic_lines"] = compiled.get("diagnostic_lines", 0) + ndg
            if cu is not None and ndg == 0:
                compiled["no_diagnostics"] += 1
            if cu is None:
                print("compile failed: %s" % uf, file=sys.stderr)
                continue
            cu["version"] = ver
            cu["linemap"] = None
            if 0 <= idx < len(srcs):
                raw = open(os.path.join(sdir, srcs[idx]), "rb").read().decode("latin-1").split("\n")
                if raw and raw[-1] == "":
                    raw.pop()
                ul = cu["lines"][:-1] if cu["lines"] and cu["lines"][-1] == "" else cu["lines"]
                cu["linemap"] = align_unit(ul, raw)
                cu["src_name"] = srcs[idx]
                cu["src_lines"] = raw
            print("%s -> %s: line map %s" % (uf, srcs[idx] if 0 <= idx < len(srcs) else "?",
                                             "proved" if cu["linemap"] else "FAILED"), file=sys.stderr)
            units.append(cu)

    out = []
    counts = {"routines": 0, "source": 0, "none_no_label": 0, "none_words_differ": 0,
              "none_other": 0}
    reasons = {}
    for r in kb["routines"]:
        counts["routines"] += 1
        names = [n["name"] for n in r.get("names", [])]
        entry = {"start": r["start"], "segment": r.get("segment"), "names": names}
        kimg = imgs.get(r.get("segment") or "")
        if kimg is None:
            entry.update({"kind": "none", "why": "routine's image not loaded (segment %s)" % r.get("segment")})
            counts["none_other"] += 1
            out.append(entry)
            continue
        start = int(r["start"], 8)
        proved, why = [], []
        for nm in names:
            for cu in units:
                # a label on a prelude line is a stand-in declaration, not source: not a candidate
                if (nm in cu["labels"] and nm not in cu["twice"]
                        and cu["linemap"] is not None and cu["labels"][nm][1] in cu["linemap"]):
                    res, w = try_candidate(cu, nm, start, kimg, syms)
                    if res:
                        proved.append(res)
                    else:
                        why.append(w)
        if proved:
            entry.update(proved[0])
            if len(proved) > 1:
                entry["also_proved"] = [{"file": p["file"], "source_version": p["source_version"],
                                         "first_line": p["first_line"], "last_line": p["last_line"]}
                                        for p in proved[1:]]
            counts["source"] += 1
        elif why:
            entry.update({"kind": "none", "why": "; ".join(why)})
            counts["none_words_differ"] += 1
            for w in why:
                key = re.sub(r"label \S+ in \S+ \(\d+ words\): ", "", w)
                key = re.sub(r"word \d+ at [0-7]+:.*", "a word differs", key)
                key = re.sub(r"label \S+ in \S+: ", "", key)
                reasons[key] = reasons.get(key, 0) + 1
        else:
            entry.update({"kind": "none", "why": "no label with any of the routine's names in the source"})
            counts["none_no_label"] += 1
        out.append(entry)

    doc = {"version": kb.get("version"), "generator": "tools/npl/kernel-match.py",
           "rule": __doc__.split("The rule")[1].strip(),
           "library_marks": {"file": os.path.basename(a.marks) if a.marks else None, "count": len(marks)},
           "prelude": {"mode": a.prelude, "symbol_list": os.path.basename(a.symbols) if a.symbols else None,
                       "names_with_one_value": len(values)},
           "units_compiled": compiled,
           "counts": counts,
           "reasons_when_a_label_was_found": reasons, "routines": out}
    with open(a.o, "w") as f:
        json.dump(doc, f, indent=1)
    print(json.dumps(counts), json.dumps(reasons), json.dumps(compiled), file=sys.stderr)
    if a.sample:
        n = int(a.sample[0])
        src = [e for e in out if e["kind"] == "source"]
        dif = [e for e in out if e["kind"] == "none" and e["why"].startswith("label")]
        nol = [e for e in out if e["kind"] == "none" and not e["why"].startswith("label")]
        pick = src[:n // 2]
        pick += dif[:(n - len(pick)) // 2 + (n - len(pick)) % 2]
        pick += nol[:n - len(pick)]
        pick += (src + dif)[len(pick):n] if len(pick) < n else []
        sdoc = dict(doc)
        sdoc["routines"] = pick[:n]
        sdoc["note"] = "sample: up to half linked routines, then routines whose label was found but the words differ, then routines with no label"
        with open(a.sample[1], "w") as f:
            json.dump(sdoc, f, indent=1)
    return 0


if __name__ == "__main__":
    sys.exit(main())
