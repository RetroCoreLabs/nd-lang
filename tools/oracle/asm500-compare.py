#!/usr/bin/env python3
"""Compare the bytes of instruction forms: the real ND-500 Assembler 2.15 against nd500-as.

    tools/oracle/asm500-compare.py [FORMS] [--keep DIR]

FORMS is tools/oracle/asm500-forms.txt by default: one case a line, REAL | OURS (see its head).
Lines that start with '<' declare data on both sides (at the start of the data area), '>' adds
program text after the last case on both sides, '^' is a line for the real side only (IMPORT).

The real side: every case goes into one module, run through tools/oracle/asm500-oracle.sh with
LIST GENERATED-CODE (ASM500_CODE=1); the bytes of each line are read from the listing (octal; a
3-digit field is one byte, a 6-digit field two, an 11-digit field four). The nd500-as side: each
case is assembled alone with nd500-as (ND500_AS, default the pcc-nd500 build in
~/repos/ragge/pcc-nd500/bin) and its text bytes are read from the a.out file (32-byte header, the
text size big-endian at byte 4).

The words the linker fills in: both sides are also compared as NRF. The real assembler's NRF and
`ndlink --emit-nrf` of each nd500-as object are printed with `ndlink --dump-nrf` (NDLINK, default
`ndlink` on PATH; give the one in the build, <build>/src/ndtools/ndlink/ndlink); each case is cut out of the program area and written
as its bytes with every filled-in word shown as [D place] (a data address), [P @+n] (a program
address n bytes into the case), [P NAME] (a '>' label), or [REF NAME] / [DRF NAME] (an outside
name). A case is EQUAL when the two are the same; otherwise NRF DIFFER, with both.

Prints one line a case: EQUAL, DIFFER (both byte strings), or REAL ERROR (the listing's message).
Exit 0 when every case is equal, 1 when one differs or the real assembler refused one, 2 when a
tool is missing (NOT RUN, never a pass).
"""
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))


DECLS = []   # '<' lines: (real, ours) data declarations
TAIL = []    # '>' lines: (real, ours) program text after the cases
REALHEAD = []  # '^' lines: real side only


def parse_forms(path):
    cases = []
    with open(path) as f:
        for line in f:
            line = line.rstrip("\n")
            if not line.strip() or line.lstrip().startswith("#"):
                continue
            if line[0] == "^":
                REALHEAD.append(line[1:].strip())
                continue
            real, ours = line.split("|")
            if line[0] in "<>":
                (DECLS if line[0] == "<" else TAIL).append((real[1:].strip(), ours.strip()))
                continue
            cases.append((real.strip(), ours.strip()))
    return cases


def split_side(text):
    return [p.strip() for p in text.split(";") if p.strip()]


def real_source(cases):
    # MONX is monitor call 0 (segment 37B, NDInsight ASSEMBLER-500-GUIDE.md section 3).
    lines = ["MODULE FORMS", "  MAIN START", "MONX: EQU 37B9 + 0B"]
    lines += ["  " + h for h in REALHEAD]
    lines += [r for r, _ in DECLS]
    lines.append("STK: STACK FIXED")
    for off in range(20, 64, 4):
        lines.append("V%d: W DATA 0" % off)
    lines.append("ENDSTACK")
    lines.append("START: W1 CLR")
    for n, (real, _) in enumerate(cases):
        lab = "L%d" % n
        for ins in split_side(real):
            ins = ins.replace("@", lab)
            # A label written as "L5: ..." stays on the line; the case number goes in a comment.
            pad = "" if re.match(r"^L\d+:", ins) else "  "
            lines.append("%s%s %% CASE %d" % (pad, ins, n))
    lines += [r for r, _ in TAIL]
    lines.append("ENDMODULE")
    return "\r\n".join(lines) + "\r\n"


def field_bytes(tok):
    """One octal field of the listing as bytes: 3 digits one byte, 6 two, 11 four."""
    if re.match(r"^[A-Z#][A-Z0-9#_-]*$", tok):
        # An outside name in the place of an address (IMPORT): the listing prints the name
        # for the four bytes the linker fills in. Its value is read from the NRF.
        return bytes(4)
    v = int(tok, 8)
    width = {3: 1, 6: 2, 11: 4}.get(len(tok))
    if width is None:
        raise ValueError("listing field of %d digits: %s" % (len(tok), tok))
    return v.to_bytes(width, "big")


def read_listing(path, ncases):
    """Bytes per case and errors per case, from the LIST GENERATED-CODE listing."""
    raw = open(path, "rb").read()
    text = bytes(b & 0x7F for b in raw).decode("ascii", "replace")
    text = text.replace("\r\n", "\n").replace("\r", "\n")
    got = {n: b"" for n in range(ncases)}
    err = {}
    start = {}   # case -> program address of its first line
    labels = {}  # program address -> name, for the labels of the '>' lines
    tail_names = set(r.split(":")[0].strip() for r, _ in TAIL if ":" in r)
    cur = None
    for line in text.split("\n"):
        if line.startswith("****"):
            if cur is not None:
                err.setdefault(cur, line.split(":", 1)[-1].strip())
            continue
        if re.match(r"^\s{0,4}\d+ ", line):
            # A numbered source line (the line number ends by column 5; a line of more bytes
            # starts far to the right). The source text starts at column 50.
            src = line[50:] if len(line) > 50 else ""
            cm = re.search(r"% CASE (\d+)", src)
            cur = int(cm.group(1)) if cm else None
            am = re.match(r"^\s*\d+ P ([0-7]{11})", line)
            if am and cur is not None and cur not in start:
                start[cur] = int(am.group(1), 8)
            lm = re.match(r"^\s*([A-Z0-9]+):", src)
            if am and lm and lm.group(1) in tail_names:
                labels[int(am.group(1), 8)] = lm.group(1)
            fields = line[18:50].split() if len(line) > 18 else []
            if cur is not None:
                for t in fields:
                    got[cur] += field_bytes(t)
        elif cur is not None and re.match(r"^\s+[0-7]{3}", line) and len(line.strip()) < 40:
            # A continuation line: more bytes of the line above.
            for t in line.split():
                got[cur] += field_bytes(t)
        elif line.startswith("GLOBAL SYMBOLS"):
            cur = None
        # Anything else (a page head: form feed, "ND-500 ASSEMBLER 2.15 ...", "MODULE FORMS.",
        # blank lines) is skipped and keeps the line it falls in: the bytes of one source line
        # can go on after a page head.
    return got, err, start, labels


def nrf_image(ndlink, path):
    """The program area of an NRF file from `ndlink --dump-nrf`: place -> (text, length)."""
    r = subprocess.run([ndlink, "--dump-nrf", path], stdin=subprocess.DEVNULL,
                       capture_output=True, text=True)
    if r.returncode != 0:
        return None, (r.stdout.strip().split("\n") or [""])[-1] + r.stderr.strip()
    img = {}
    mis = ""
    for line in r.stdout.split("\n"):
        f = line.split()
        if not f:
            continue
        if f[0] == "MIS":
            mis = "MIS " + f[1] + " "
            continue
        if f[0] != "P" or len(f) < 3:
            continue
        pos = int(f[1], 16)
        if f[2] == "BYTES":
            for i, b in enumerate(f[3:]):
                img[pos + i] = ("%03o" % int(b, 16), 1)
        elif f[2] == "ADI":
            # ADI adds into bytes loaded before (after FMO went back to them): into a
            # filled-in address, or into plain bytes.
            add = int("".join(f[3:]), 16)
            if pos in img and isinstance(img[pos][0], tuple):
                k, area, target = img[pos][0]
                img[pos] = ((k, area, (target + add) & 0xFFFFFFFF), img[pos][1])
            else:
                n = len(f) - 3
                old = 0
                for i in range(n):
                    old = old * 256 + (int(img[pos + i][0], 8) if pos + i in img else 0)
                v = (old + add) % (1 << (8 * n))
                for i in range(n):
                    img[pos + i] = ("%03o" % ((v >> (8 * (n - 1 - i))) & 0xFF), 1)
        elif f[2] == "ADDR":
            img[pos] = (("ADDR", f[3], int(f[4], 16)), 4)
        else:
            # REF / DRF / LRF NAME +addend nbytes
            img[pos] = (mis + "%s %s%s" % (f[2], f[3], "" if f[4] == "+0" else f[4]),
                        int(f[5]))
            mis = ""
    return img, None


def render(img, lo, hi, labels):
    """The case [lo, hi) of a program image as text, filled-in words in brackets."""
    out = []
    p = lo
    while p < hi:
        if p not in img:
            out.append("??")
            p += 1
            continue
        item, n = img[p]
        if isinstance(item, tuple):
            _, area, target = item
            if area == "P" and lo <= target < hi:
                item = "P @+%d" % (target - lo)
            elif area == "P" and target in labels:
                item = "P " + labels[target]
            else:
                item = "%s %x" % (area, target)
        out.append(item if n == 1 else "[%s]" % item)
        p += n
    return " ".join(out) if out else "(none)"


def ours_bytes(asm, work, n, ours):
    src = os.path.join(work, "c%d.s" % n)
    obj = os.path.join(work, "c%d.o" % n)
    with open(src, "w") as f:
        if DECLS:
            f.write("\t.data\n")
            for _, d in DECLS:
                f.write("%s\n" % d)
        f.write("\t.text\n")
        for ins in split_side(ours):
            ins = ins.replace("@", "Lc")
            if ":" in ins and ins.split(":")[0] == "Lc":
                f.write("Lc:\n\t%s\n" % ins.split(":", 1)[1].strip())
            else:
                f.write("\t%s\n" % ins)
        # nd500-as rounds the text up to an even length; two marker bytes after the case show
        # where the case ends.
        f.write("\t.byte 0xab, 0xcd\n")
        for _, t in TAIL:
            f.write("%s\n" % t)
    r = subprocess.run([asm, "-L", "-o", obj, src], stdin=subprocess.DEVNULL,
                       capture_output=True, text=True)
    if r.returncode != 0 or not os.path.exists(obj):
        return None, (r.stderr or r.stdout).strip().replace("\n", " ")
    data = open(obj, "rb").read()
    size = int.from_bytes(data[4:8], "big")
    text = data[32:32 + size]
    end = text.rfind(b"\xab\xcd")
    if end < 0:
        return None, "the end marker is not in the text"
    return text[:end], None


def ours_nrf(ndlink, work, n, length):
    """The case of nd500-as object c<n>.o as NRF text, and the labels of the '>' lines."""
    obj = os.path.join(work, "c%d.o" % n)
    nrf = os.path.join(work, "c%d.nrf" % n)
    r = subprocess.run([ndlink, "--emit-nrf", "-o", nrf, obj], stdin=subprocess.DEVNULL,
                       capture_output=True, text=True)
    if r.returncode != 0:
        return None, "emit-nrf: " + (r.stderr or r.stdout).strip()
    img, e = nrf_image(ndlink, nrf)
    if img is None:
        return None, "dump-nrf: " + e
    labels = {}
    tl = [t.split(":")[0].strip() for _, t in TAIL if ":" in t]
    if tl:
        # The first '>' label sits right after the two marker bytes.
        real_name = TAIL[0][0].split(":")[0].strip()
        labels[length + 2] = real_name
    return render(img, 0, length, labels), None


def octal(b):
    return " ".join("%03o" % x for x in b) if b else "(none)"


def main():
    args = sys.argv[1:]
    keep = None
    if "--keep" in args:
        i = args.index("--keep")
        keep = args[i + 1]
        del args[i:i + 2]
    forms = args[0] if args else os.path.join(HERE, "asm500-forms.txt")
    asm = os.environ.get("ND500_AS",
                         os.path.expanduser("~/repos/ragge/pcc-nd500/bin/nd500-as"))
    if not os.access(asm, os.X_OK):
        print("NOT RUN: nd500-as not found at %s (set ND500_AS)" % asm)
        return 2
    cases = parse_forms(forms)
    ndlink = os.environ.get("NDLINK", "ndlink")
    work = keep or tempfile.mkdtemp(prefix="asm500-compare-")
    os.makedirs(work, exist_ok=True)
    try:
        src = os.path.join(work, "FORMS.SYMB")
        with open(src, "w", newline="") as f:
            f.write(real_source(cases))
        out = os.path.join(work, "out")
        env = dict(os.environ, ASM500_CODE="1")
        r = subprocess.run([os.path.join(HERE, "asm500-oracle.sh"), src, out],
                           stdin=subprocess.DEVNULL, env=env)
        if r.returncode == 2:
            print("NOT RUN: asm500-oracle.sh could not run the real assembler")
            return 2
        lst = os.path.join(out, "FORMS.LIST")
        if not os.path.exists(lst):
            print("the real assembler wrote no listing (see %s/console.txt)" % out)
            return 1
        real, err, start, labels = read_listing(lst, len(cases))
        rimg, rerr = nrf_image(ndlink, os.path.join(out, "FORMS.NRF"))
        if rimg is None:
            print("NOT RUN: the real NRF could not be dumped: %s" % rerr)
            return 2
        bad = 0
        for n, (rsrc, osrc) in enumerate(cases):
            ob, oerr = ours_bytes(asm, work, n, osrc)
            if n in err:
                print("REAL ERROR | %s | %s" % (rsrc, err[n]))
                bad += 1
            elif oerr is not None:
                print("OURS ERROR | %s | %s" % (osrc, oerr))
                bad += 1
            elif real[n] == ob or n in start:
                lo = start.get(n, 0)
                rn = render(rimg, lo, lo + len(real[n]), labels)
                on, nerr = ours_nrf(ndlink, work, n, len(ob))
                if nerr is not None:
                    print("OURS ERROR | %s | %s" % (osrc, nerr))
                    bad += 1
                elif rn == on:
                    # What the linker is told to load is the same, bytes and filled-in
                    # words (the listing and the a.out text may show a filled-in word
                    # differently before it is filled in).
                    print("EQUAL      | %s | %s" % (rsrc, rn))
                else:
                    print("NRF DIFFER | %s | real %s | nd500-as %s" % (rsrc, rn, on))
                    bad += 1
            else:
                print("DIFFER     | %s | real %s | nd500-as %s" % (rsrc, octal(real[n]), octal(ob)))
                bad += 1
        print("%d cases, %d not equal" % (len(cases), bad))
        return 1 if bad else 0
    finally:
        if keep is None:
            subprocess.run(["rm", "-rf", work])


if __name__ == "__main__":
    sys.exit(main())
