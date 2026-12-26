#!/usr/bin/env python3
"""disp_base.py - for every outside name whose L07 value is outside -128..127 (so not writable as DISP v), the base
register value the L07 image uses for it: value - signed displacement at every ",B" (and ",X") memory reference word
of the image where our listing has a use of the name.

  python3 -I disp_base.py --src <NDInsight>/SINTRAN/NPL-SOURCE/NPL --symdir <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/L07
                          --carve <NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500
                          --prelude ../npl-kernel-match-2026-12-19/prelude-L07.json
                          --symb <NDInsight>/SINTRAN/NPL-SOURCE/s3vs-4.symb
                          --npl NPL --mac MAC --work DIR --out RESULT.json [--only U30]

Nothing of the pipeline is copied: ../nd-source-all-units-2026-12-26/all_units.py run_unit does the compile, the
placing and the image rules. Two kernel-match functions are wrapped, in this process only:
  - image_decl: a "disp"/"pointer" kind whose value does not fit (kernel-match.disp_fits) gives "DISP d" with d the
    value's low 8 bits sign-extended, instead of no declaration. It keeps the word count of the statement (one memory
    reference word, as DISP v would) so the code after it stays in place. The same is done to such DISP lines of the
    generated prelude before the first compile;
  - image_kind: every call (one listing row whose MAC operand names exactly one outside name, kernel-match
    image_kinds) is recorded: address, our word, image word, list value. The calls of the last compile are measured.
Per use: the image word decoded (kernel-match._mri); ",B" (direct or I) and ",X" give base = value - signed
displacement. The source block of a name: the s3vs-4.symb declaration line whose address column is the list value
and that names it (kernel-match.canon5), and the BASE or DISP statement open at that line.
"""
import argparse
import importlib.util
import json
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


au = load(os.path.join(HERE, "..", "nd-source-all-units-2026-12-26", "all_units.py"), "all_units")
km, place = au.km, au.place

_fits = km.disp_fits
_image_decl = km.image_decl
_image_kind = km.image_kind
calls = []            # the image_kind calls of the current compile
DISP_LINE = re.compile(r"\bDISP ([0-7]+)\b")


def sext8(v):
    """The low 8 bits of V as a signed displacement, -128..127."""
    d = v & 0o377
    return d - 0o400 if d & 0o200 else d


def low_disp(v):
    return "%o" % (sext8(v) & 0xFFFF)


def wrapped_image_decl(kind, name, value, image):
    if kind in ("disp", "pointer") and not _fits(value):
        return _image_decl(kind, name, sext8(value) & 0xFFFF, image)
    return _image_decl(kind, name, value, image)


def wrapped_image_kind(ours, image, addr, value, cell):
    calls.append((addr, ours, image, value))
    return _image_kind(ours, image, addr, value, cell)


def wrapped_compile(*a, **k):
    del calls[:]
    return _compile(*a, **k)


_compile = place.compile_unit
km.image_decl = wrapped_image_decl
km.image_kind = wrapped_image_kind
place.compile_unit = wrapped_compile


def fit_prelude(lines):
    """The prelude LINES with every DISP v that does not fit replaced by its low 8 bits; returns (lines, count)."""
    out, n = [], 0
    for line in lines:
        def sub(m):
            nonlocal n
            v = int(m.group(1), 8)
            if _fits(v):
                return m.group(0)
            n += 1
            return "DISP " + low_disp(v)
        out.append(DISP_LINE.sub(sub, line))
    return out, n


SYMB_LINE = re.compile(r"^([0-7]{6}) {3}(.*)$")
HEAD = re.compile(r"(?:^|;)\s*(?:[0-9A-Z]+:\s*)*(BASE\s+[0-9A-Z]+|DISP\b[^;%]*)")
CLOSE = re.compile(r"(?:^|;)\s*(PSID|ESAB)\b")
DECL = re.compile(r"\b(?:INTEGER|DOUBLE|TRIPLE|REAL|BYTE)\b")


def symb_blocks(path):
    """{(canon5 name, address): (line number, declaration text, open block header text or None, header line)}
    from s3vs-4.symb. A header is a BASE or DISP statement; PSID, ESAB or a new @DEV file closes it."""
    out = {}
    stack = []        # open headers: BASE closes at ESAB, DISP at PSID (a DISP-PSID may sit inside a BASE-ESAB)
    for i, raw in enumerate(open(path, encoding="latin-1"), 1):
        m = SYMB_LINE.match(raw.rstrip("\n"))
        if not m:
            continue
        addr, text = int(m.group(1), 8), m.group(2)
        code = text.split("%")[0].upper()
        if code.lstrip().startswith("@"):
            stack = []
            continue
        h = HEAD.search(code)
        if h:
            stack.append((h.group(1).strip(), i))
        head = stack[-1] if stack else None
        if DECL.search(code):
            for nm in re.findall(r"[0-9A-Z]*[A-Z][0-9A-Z]*", code):
                rec = (i, text.strip(), head[0] if head else None, head[1] if head else None)
                out.setdefault((km.canon5(nm), addr), rec)
                out.setdefault((km.canon5(nm), None), []).append(rec)
        c = CLOSE.search(code)
        if c:
            want = "BASE" if c.group(1) == "ESAB" else "DISP"
            while stack:
                if stack.pop()[0].startswith(want):
                    break
    return out


def decode(w):
    """(mode text, signed displacement) of image word W, or (None, None) when it is no memory reference word."""
    r = km._mri(w)
    if r is None:
        return None, None
    mode = r[1]
    txt = ("I " if mode & km.MRI_I else "") + (",X" if mode & km.MRI_X else "") + (",B" if mode & km.MRI_B else "")
    return txt or "P", sext8(r[2])


def measure(unit_values, recs, blocks):
    """{name: {"value", "block", "uses": [...]}} for every name of UNIT_VALUES (name: value) from the recorded calls."""
    byval = {}
    for nm, v in unit_values.items():
        byval.setdefault(v, []).append(nm)
    out = {}
    for addr, ours, img, v in recs:
        nms = byval.get(v)
        if not nms:
            continue
        mode, d = decode(img)
        base = None
        if mode is not None and ("B" in mode or "X" in mode):
            base = (v - d) & 0xFFFF
        for nm in nms:
            e = out.setdefault(nm, {"value": "%06o" % v, "same_value": sorted(nms), "uses": []})
            e["uses"].append({"addr": "%06o" % addr, "ours": "%06o" % ours, "image": "%06o" % img,
                              "mode": mode, "disp": d, "base": None if base is None else "%06o" % base})
    for nm, e in out.items():
        b = blocks.get((nm, int(e["value"], 8)))
        if b is None:
            # declared at another address column (an alias "DOUBLE X=Y" sits one line on): the name's only
            # declaration in the file, when there is exactly one
            any_ = blocks.get((nm, None), [])
            b = any_[0] if len(any_) == 1 else None
        e["source"] = None if b is None else {"line": b[0], "decl": b[1], "block": b[2], "block_line": b[3]}
    return out


def main():
    ap = argparse.ArgumentParser()
    for a in ("src", "symdir", "carve", "prelude", "symb", "npl", "mac", "work", "out"):
        ap.add_argument("--" + a, required=True)
    ap.add_argument("--only", action="append")
    o = ap.parse_args()
    files = sorted(f for f in os.listdir(o.src) if f.upper().endswith(".NPL"))
    pre = json.load(open(o.prelude))["units"]
    values = place.version_values(km, o.symdir)
    marks = km.parse_marks(open(os.path.join(o.symdir, "LIBRARY-MARKS.SYMB.TXT"), encoding="latin-1").read())
    images = km.load_images(o.carve)
    blocks = symb_blocks(o.symb)
    results = []
    for i, f in enumerate(files, 1):
        key = "U%02d" % i
        if o.only and key not in o.only:
            continue
        names = [n for n in pre[key]["kinds"] if n in values and not _fits(values[n])]
        lines, nfit = fit_prelude(pre[key]["lines"])
        work = os.path.join(o.work, key)
        os.makedirs(work, exist_ok=True)
        r = au.run_unit(o, key, os.path.join(o.src, f), lines, pre[key]["kinds"], values, marks, images, work)
        last = r["rounds"][-1]["groups"] if r.get("rounds") else []
        m = measure({n: values[n] for n in names}, list(calls), blocks)
        results.append({"unit": key, "file": f, "prelude_disp_refitted": nfit, "error": r.get("error"),
                        "equal": sum(g.get("equal", 0) for g in last),
                        "compared": sum(g.get("compared", 0) for g in last),
                        "npl_errors": r["rounds"][-1]["npl_errors"] if r.get("rounds") else None,
                        "names": m})
        nb = sum(1 for e in m.values() for u in e["uses"] if u["base"])
        print("%s %-20s refit %d names-with-uses %d B/X uses %d" % (key, f, nfit, len(m), nb), flush=True)
    json.dump(results, open(o.out, "w"), indent=1)


if __name__ == "__main__":
    main()
